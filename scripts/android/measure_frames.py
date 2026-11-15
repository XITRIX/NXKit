#!/usr/bin/env python3
"""Measure the current NXKit surface's actual presentation intervals through ADB.

Open the desired screen first. --swipe samples while the gesture is still held,
so a later idle frame-rate reduction does not masquerade as animation pacing.
"""
import argparse
import collections
import json
import shlex
import statistics
import subprocess
import time


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', type=int, default=5037, help='ADB server port')
    parser.add_argument('--serial', help='ADB device serial')
    parser.add_argument('--package', default='org.nxkit.demo')
    parser.add_argument('--swipe', nargs=4, type=int, metavar=('X1', 'Y1', 'X2', 'Y2'))
    parser.add_argument('--duration-ms', type=int, default=6000)
    parser.add_argument('--sample-after', type=float, default=2.0)
    args = parser.parse_args()
    if args.swipe and (not 1 <= args.duration_ms <= 30000 or
                       not 0 < args.sample_after < args.duration_ms / 1000):
        parser.error('Sample during a gesture lasting between 1 and 30000 ms')
    base = ['adb', '-P', str(args.port)]
    if args.serial:
        base += ['-s', args.serial]

    def shell(command):
        return subprocess.check_output(base + ['shell', command], text=True, timeout=15)

    layers = [s for s in shell('dumpsys SurfaceFlinger --list').splitlines()
              if args.package in s and 'SurfaceView' in s]
    layer = next((s for s in layers if '(BLAST)' in s), layers[0] if layers else None)
    if not layer:
        raise SystemExit('No application SurfaceView; launch the Demo first')
    layer = layer.removeprefix('RequestedLayerState{').split(' parentId=')[0].rstrip('}')
    gesture = None
    try:
        if args.swipe:
            # Exclude the preceding idle gap, even if slow rendering cannot
            # fill SurfaceFlinger's entire sample ring during this gesture.
            shell('dumpsys SurfaceFlinger --latency-clear ' + shlex.quote(layer))
            command = 'input swipe ' + ' '.join(map(str, [*args.swipe, args.duration_ms]))
            gesture = subprocess.Popen(base + ['shell', command])
            time.sleep(args.sample_after)
        raw = shell('dumpsys SurfaceFlinger --latency ' + shlex.quote(layer))
        lines = raw.splitlines()
        times = []
        for line in lines[1:]:
            columns = line.split()
            if len(columns) == 3 and 0 < int(columns[1]) < 2**63 - 1:
                times.append(int(columns[1]))
        intervals = [(b - a) / 1e6 for a, b in zip(times, times[1:]) if b > a]
        if not intervals:
            raise SystemExit('No presentation samples; interact with the visible screen first')
        median = statistics.median(intervals)
        mean = statistics.mean(intervals)
        print(json.dumps({
            'layer': layer, 'interval_count': len(intervals),
            'display_period_ns': int(lines[0]),
            'median_present_interval_ms': median, 'median_fps': 1000 / median,
            'mean_present_interval_ms': mean, 'mean_fps': 1000 / mean,
            'interval_histogram_ms': dict(sorted(collections.Counter(round(t, 1)
                                                       for t in intervals).items())),
        }, indent=2))
    finally:
        if gesture:
            gesture.wait(timeout=args.duration_ms / 1000 + 5)


if __name__ == '__main__':
    main()
