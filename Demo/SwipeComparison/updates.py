"""Measure and pair the UIKit and NXKit collection update recordings."""
import csv
import subprocess
import sys
from pathlib import Path

import numpy as np

# Marker index, measure ink instead of position for a stationary crossfade.
cases = [
    ('initial', 0, False),
    ('insert', 1, False), ('delete', 1, False), ('move', 1, False),
    ('reload', 6, True), ('reconfigure', 6, False), ('batch', 6, False),
    ('insertSection', 0, False), ('moveSection', 0, False),
    ('reloadSection', 9, True), ('deleteSection', 9, True),
    ('tap', 1, False), ('full', 1, False),
]


def frames(movie):
    times = subprocess.check_output([
        'ffprobe', '-v', 'error', '-select_streams', 'v', '-show_entries',
        'frame=best_effort_timestamp_time', '-of', 'csv=p=0', movie
    ], text=True).splitlines()
    cmd = ['ffmpeg', '-loglevel', 'error', '-i', movie, '-vf',
           'scale=440:956,setpts=N', '-fps_mode', 'passthrough',
           '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-']
    pipe = subprocess.Popen(cmd, stdout=subprocess.PIPE)
    starts = {}
    for i, line in enumerate(filter(str.strip, times)):
        t = float(line.split(',')[0])
        frame = np.frombuffer(pipe.stdout.read(440*956*3), dtype=np.uint8).reshape((956, 440, 3))
        cue = frame[116, 16:400:30, :]
        steps = np.where((cue[:, 2] > 185) & (cue[:, 0] < 60) & (cue[:, 1] < 90))[0]
        if len(steps) != 1:
            continue
        step = int(steps[0])
        if step and step-1 not in starts:
            continue
        dt = round((t-starts.setdefault(step, t))*1000)
        if dt < 0 or dt > 500:
            continue
        cols = frame[150:870, 60:380:34, :].max(axis=2)
        row = [step, dt, i]
        for col in cols.T:
            ink = 255-col
            points = np.where(ink > max(12, ink.max()*.65))[0]
            y = round(float(150.5+points.mean()), 1) if len(points) else ''
            row += [y, int(ink.max())]
        area = frame[245:415, :, :]
        ys, xs = np.where((area[:, :, 0] > 190) & (area[:, :, 1] < 155) & (area[:, :, 2] < 155))
        if len(xs) > 20:
            row += [int(xs.max()-xs.min()+1), int(ys.max()-ys.min()+1)]
        else:
            row += [0, 0]
        yield row, frame
    if pipe.wait():
        raise RuntimeError('frame decode failed')


def load(movie):
    data = {}
    with Path(movie).with_suffix('.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow(['step', 'ms', 'frame'] +
                        [f'{v}{i}' for i in range(10) for v in ('y', 'ink')] +
                        ['redWidth', 'redHeight'])
        for row, frame in frames(movie):
            crop = frame[230:422].copy() if row[0] >= 11 else None
            data.setdefault(row[0], []).append((row, crop))
            writer.writerow(row)
    return data


def closest(items, ms):
    return min(items, key=lambda pair: abs(pair[0][1]-ms))


def compare(native, portable, out):
    out.mkdir(exist_ok=True, parents=True)
    with (out / 'frames.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow(['action', 'UIKitFrame', 'NXKitFrame', 'UIKitMs', 'NXKitMs',
                         'unit', 'UIKit', 'NXKit', 'UIKitWidth', 'NXKitWidth',
                         'UIKitHeight', 'NXKitHeight'])
        for step, (name, marker, fade) in enumerate(cases[1:], 1):
            index = 3 + 2*marker + int(fade)
            errors = []
            for a, _ in native[step]:
                b, _ = closest(portable[step], a[1])
                if abs(a[1]-b[1]) > 12 or a[1] > 450:
                    continue
                writer.writerow([name, a[2], b[2], a[1], b[1], 'ink' if fade else 'pt',
                                 a[index], b[index], a[-2], b[-2], a[-1], b[-1]])
                if a[index] != '' and b[index] != '' and a[1] <= 300:
                    errors.append(abs(a[index]-b[index]))
            if len(errors) < 10:
                raise RuntimeError(f'Too few observable samples for {name}: {len(errors)}')
            print(f'{name:16} {len(errors):2} pairs, mean absolute error {np.mean(errors):.2f}')
    # Two columns per action, with the same requested time in each row.
    rows = []
    for t in (0, 33, 67, 100, 133, 167):
        line = []
        for step in (11, 12):
            for source in (native, portable):
                row, image = closest(source[step], t)
                if abs(row[1]-t) > 12:
                    raise RuntimeError(f'Missing swipe frame near {t} ms')
                line.append(np.pad(image, ((2, 2), (2, 2), (0, 0)), constant_values=224))
        rows.append(np.hstack(line))
    grid = np.vstack(rows)
    subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-f', 'rawvideo', '-pix_fmt',
                    'rgb24', '-s', f'{grid.shape[1]}x{grid.shape[0]}', '-i', '-',
                    '-frames:v', '1', str(out / 'swipes.png')], input=grid.tobytes(), check=True)


if __name__ == '__main__':
    a, b, output = sys.argv[1:]
    compare(load(a), load(b), Path(output))
