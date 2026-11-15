#!/usr/bin/env python3
"""Run the real fullscreen Demo and retain CPU/GPU and presentation measurements.

Diagnostic isolation modes are controls, never production quality settings.
GPU timestamps measure execution, not display FPS. SurfaceFlinger measures FPS.
"""
import argparse
import collections
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import statistics
import subprocess
import time


def distribution(values):
    values = sorted(values)
    return {'count': len(values), 'median': statistics.median(values),
            'p95': values[min(len(values) - 1, int(len(values) * .95))],
            'mean': statistics.mean(values)} if values else None


def summarize(log):
    phases = collections.defaultdict(lambda: collections.defaultdict(list))
    for line in log.splitlines():
        if 'NXKIT_ANDROID_FRAME ' in line or 'NXKIT_ANDROID_GPU ' in line:
            fields = dict(re.findall(r'(\w+)=([^\s]+)', line))
            phase = fields.get('phase', 'unknown')
            if 'gpu_ms' in fields and fields.get('success') != '1':
                continue
            for name, value in fields.items():
                if name.endswith('_ms'):
                    phases[phase][name].append(float(value))
    return {phase: {name: distribution(values) for name, values in metrics.items()}
            for phase, metrics in phases.items()}


def presentation(raw):
    rows = raw.splitlines()
    times = [int(parts[1]) for row in rows[1:] if len(parts := row.split()) == 3
             and 0 < int(parts[1]) < 2**63 - 1]
    intervals = [(b - a) / 1e6 for a, b in zip(times, times[1:]) if b > a]
    return {'intervals_ms': distribution(intervals),
            'mean_fps': 1000 / statistics.mean(intervals) if intervals else None,
            'histogram_ms': dict(sorted(collections.Counter(round(v, 1) for v in intervals).items()))}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--serial', required=True)
    parser.add_argument('--port', type=int, default=5037)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--modes', nargs='+', default=['fullscreen'],
                        choices=['fullscreen', 'no-glass', 'no-pockets', 'no-effects', 'lens'])
    parser.add_argument('--bundled-only', action='store_true', help='Ignore device shader caches and validate the APK seed')
    parser.add_argument('--clean', action='store_true', help='Presentation-only run without timestamp/CPU instrumentation')
    parser.add_argument('--gpu-passes', action='store_true', help='Sparse render-pass attribution; keep separate from clean timings')
    parser.add_argument('--intermediate', action='store_true', help='Force the original intermediate presentation path')
    parser.add_argument('--msaa', action='store_true', help='Compare the original internal MSAA path against default coverage AA')
    args = parser.parse_args()
    if args.clean and args.gpu_passes:
        parser.error('--clean and --gpu-passes are separate measurement modes')
    sdk = Path(os.environ.get('ANDROID_HOME', Path.home() / 'Library/Android/sdk'))
    base = [shutil.which('adb') or str(sdk / 'platform-tools/adb'), '-P', str(args.port), '-s', args.serial]
    args.output.mkdir(parents=True, exist_ok=True)

    def adb(*command):
        return subprocess.check_output(base + list(command), timeout=30)

    def wait_until(start, seconds):
        time.sleep(max(0, start + seconds - time.monotonic()))

    try:
        for mode in args.modes:
            print('Profiling:', mode, flush=True)
            adb('shell', 'am', 'force-stop', 'org.nxkit.demo')
            (args.output / f'{mode}-thermal-before.txt').write_bytes(adb('shell', 'dumpsys', 'thermalservice'))
            adb('shell', 'am', 'start', '-W', '-n', 'org.nxkit.demo/.MainActivity',
                '--es', 'nxkit.performance_mode', mode, '--ei', 'nxkit.performance_seconds', '12',
                '--ez', 'nxkit.bundled_only', 'true' if args.bundled_only else 'false',
                '--ez', 'nxkit.profile', 'false' if args.clean else 'true',
                '--ez', 'nxkit.gpu_passes', 'true' if args.gpu_passes else 'false',
                '--ez', 'nxkit.intermediate', 'true' if args.intermediate else 'false',
                '--ez', 'nxkit.msaa', 'true' if args.msaa else 'false')
            start = time.monotonic()
            pid = adb('shell', 'pidof', 'org.nxkit.demo').decode().strip()
            log_path = args.output / f'{mode}.log'
            with log_path.open('wb') as output:
                reader = subprocess.Popen(base + ['logcat', '--pid=' + pid, '-v', 'threadtime',
                                                  'SDL/APP:I', 'skia:D', 'AndroidRuntime:E', 'libc:F', '*:S'], stdout=output)
                try:
                    wait_until(start, 32)
                    layers = adb('shell', 'dumpsys', 'SurfaceFlinger', '--list').decode().splitlines()
                    layer = next(s for s in layers if 'org.nxkit.demo' in s and 'SurfaceView' in s and '(BLAST)' in s)
                    layer = layer.removeprefix('RequestedLayerState{').split(' parentId=')[0].rstrip('}')
                    adb('shell', 'dumpsys SurfaceFlinger --latency-clear ' + shlex.quote(layer))
                    wait_until(start, 40)
                    raw = adb('shell', 'dumpsys SurfaceFlinger --latency ' + shlex.quote(layer)).decode()
                    (args.output / f'{mode}-presentation.txt').write_text(raw)
                    # The lens replay uses its existing 60-second lifetime;
                    # include lowering and terminal idle before capture.
                    wait_until(start, 66 if mode == 'lens' else 46)
                    (args.output / f'{mode}.png').write_bytes(adb('exec-out', 'screencap', '-p'))
                finally:
                    reader.terminate()
                    try:
                        reader.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        reader.kill(); reader.wait()
            text = log_path.read_text(errors='replace')
            if 'Fatal signal' in text or 'FATAL EXCEPTION' in text:
                raise RuntimeError('Replay crashed: ' + str(log_path))
            summary = {'mode': mode, 'instrumented': not args.clean, 'gpu_passes': args.gpu_passes,
                       'intermediate_surface': args.intermediate, 'bundled_only': args.bundled_only,
                       'coverage_aa': not args.msaa,
                       'phases': summarize(text), 'presentation': presentation(raw)}
            if not args.clean and not summary['phases'].get('scroll-second', {}).get('gpu_ms') and mode != 'lens':
                raise RuntimeError('No completed second-scroll GPU samples: ' + str(log_path))
            if mode == 'lens' and not args.clean:
                for phase in ('lens-lift', 'lens-drag', 'lens-lower'):
                    if not summary['phases'].get(phase, {}).get('gpu_ms'):
                        raise RuntimeError('No completed ' + phase + ' GPU samples: ' + str(log_path))
            (args.output / f'{mode}.json').write_text(json.dumps(summary, indent=2) + '\n')
            (args.output / f'{mode}-thermal-after.txt').write_bytes(adb('shell', 'dumpsys', 'thermalservice'))
            print(json.dumps(summary), flush=True)
    finally:
        adb('shell', 'am', 'force-stop', 'org.nxkit.demo')
        adb('shell', 'am', 'start', '-n', 'org.nxkit.demo/.MainActivity')


if __name__ == '__main__':
    main()
