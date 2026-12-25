"""Measure every recorded presentation frame of the portrait fixture in points."""
import csv, subprocess, sys
from pathlib import Path
from PIL import Image

def measure(path):
    width = int(subprocess.check_output(['ffprobe','-v','error','-select_streams','v','-show_entries','stream=width','-of','csv=p=0',path]))//3
    times = subprocess.check_output(['ffprobe','-v','error','-select_streams','v','-show_entries','frame=best_effort_timestamp_time','-of','csv=p=0',path],text=True).splitlines()
    times = [float(t.split(',')[0]) for t in times if t.strip()]
    cmd = ['ffmpeg','-loglevel','error','-i',path,'-vf',f'crop=iw:1764:0:480,scale={width}:588,setpts=N','-fps_mode','passthrough','-pix_fmt','rgb24','-f','rawvideo','-']
    pipe = subprocess.Popen(cmd, stdout=subprocess.PIPE)
    for i,t in enumerate(times):
        data = pipe.stdout.read(width*588*3)
        frame = Image.frombytes('RGB',(width,588),data)
        centers = (50,150,222,276,388,528)
        # Ignore the simulator home screen, launch transition and test runner.
        # One row may move and one may still be returning to rest.
        if sum(max(frame.getpixel((width//2,y))) < 55 for y in centers) < 4:
            continue
        for row,(center,height) in enumerate(zip(centers,(100,100,44,64,160,120))):
            line = list(frame.crop((0,center,width,center+1)).getdata())
            ink = [x for x,pixel in enumerate(line) if max(pixel)<55]
            if ink and not 8 <= len(ink) <= 16: continue
            offset = round((ink[0]+ink[-1]+1-width)/2,1) if ink else None
            if offset is not None and abs(offset) < 1: continue
            colors = [x for x,(r,g,b) in enumerate(line) if abs(r-b)>45]
            x = colors[0] if colors else 0
            w = colors[-1]+1-x if colors else 0
            h = 0
            if w:
                for y in range(center-height//2,center+height//2):
                    r,g,b = frame.getpixel((x+min(w//2,25),y))
                    if abs(r-b)>45: h+=1
            if not w and offset is None: continue
            yield [row,i,t,offset,x,w,h], frame.crop((0,center-height//2,width,center+height//2))
    if pipe.wait(): raise RuntimeError('frame decode failed')

if __name__ == '__main__':
    for movie in sys.argv[1:]:
        with Path(movie).with_suffix('.csv').open('w') as stream:
            writer = csv.writer(stream)
            writer.writerow(['row','frame','seconds','dx','left','width','colorHeight'])
            for values, _ in measure(movie): writer.writerow(values)
