"""Export a standalone, offline frame viewer using the pairs from updates.py."""
import base64
import csv
import io
import json
from pathlib import Path
import subprocess
import sys
from PIL import Image


def extract(movie, numbers):
    cmd = ['ffmpeg', '-loglevel', 'error', '-i', movie, '-vf',
           'scale=440:956,crop=440:620:0:140,setpts=N', '-fps_mode', 'passthrough',
           '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-']
    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE)
    images = {}
    i = 0
    while data := proc.stdout.read(440*620*3):
        if i in numbers:
            output = io.BytesIO()
            Image.frombytes('RGB', (440, 620), data).save(output, 'WEBP', quality=92)
            images[i] = base64.b64encode(output.getvalue()).decode()
        i += 1
    if proc.wait() or numbers.difference(images):
        raise RuntimeError('Missing movie frames')
    return images


native, portable, folder = sys.argv[1:]
out = Path(folder)
with (out / 'frames.csv').open() as stream:
    pairs = list(csv.DictReader(stream))
images = {kit: extract(movie, {int(r[kit+'Frame']) for r in pairs})
          for kit, movie in [('UIKit', native), ('NXKit', portable)]}
template = Path(__file__).with_name('update_viewer.html').read_text()
(out / 'index.html').write_text(template.replace('/*PAIRS*/', json.dumps(pairs))
                              .replace('/*IMAGES*/', json.dumps(images)))
