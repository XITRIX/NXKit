#!/usr/bin/env python3
"""Bake real Demo pipelines on an Android GPU, bundle them, and verify fresh replay.

Requires an authorized arm64 device and the Android build prerequisites. Runtime
effects are discovered on pass one, then registered for key capture on pass two.
The final pass ignores the device cache and validates the APK's embedded seeds.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import time

ROOT = Path(__file__).resolve().parents[2]
PROJECT = ROOT / 'Demo/android'
PACKAGE = 'org.nxkit.demo'
MAGICS = {'pipeline.cache': b'NXAVP001', 'runtime.effects': b'NXAVE001', 'pipeline.keys': b'NXAVK001'}


def checksum(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & ((1 << 64) - 1)
    return value


def validate(data, abi, magic):
    if not 88 < len(data) <= 32 * 1024 * 1024 + 88 or data[:8] != magic or data[8:72] != abi.encode():
        raise ValueError('Invalid or stale Android shader cache')
    if int.from_bytes(data[72:80], 'little') != len(data) - 88 or int.from_bytes(data[80:88], 'little') != checksum(data[88:]):
        raise ValueError('Android shader cache is truncated or corrupt')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--serial', required=True)
    parser.add_argument('--timeout', type=int, default=600, help='Maximum seconds per device pass')
    parser.add_argument('--extend-performance-replays', action='store_true',
                        help='Extend an existing baked seed with full-screen/navigation and lens replays; validate both fixture and replays')
    parser.add_argument('--skip-build', action='store_true', help='Use the current initial APK')
    parser.add_argument('--both-themes', action='store_true', help='Capture light and dark appearance, then restore system theme')
    args = parser.parse_args()
    sdk = Path(os.environ.get('ANDROID_HOME', Path.home() / 'Library/Android/sdk'))
    adb = shutil.which('adb') or str(sdk / 'platform-tools/adb')
    base = [adb, '-s', args.serial]

    def run(*command, **kwargs):
        return subprocess.run(list(map(str, command)), check=True, **kwargs)

    def build():
        run(PROJECT / 'gradlew', '-p', PROJECT, ':app:assembleDebug', '--console=plain')

    def configuration():
        paths = list((PROJECT / 'app/.cxx/Debug').glob('*/arm64-v8a/android-shader-abi.txt'))
        if not paths:
            raise RuntimeError('Build the Android Demo first')
        path = max(paths, key=lambda p: p.stat().st_mtime_ns)
        abi = path.read_text().strip()
        if not re.fullmatch('[0-9a-f]{64}', abi):
            raise ValueError('Invalid build shader ABI')
        inputs = dict(line.split('\t') for line in path.with_name('android-shader-inputs.txt').read_text().splitlines())
        return abi, Path(path.with_name('android-shader-seed-dir.txt').read_text().strip()), inputs

    if not args.skip_build:
        build()
    abi, output, frozen_inputs = configuration()
    output.mkdir(parents=True, exist_ok=True)
    (output / 'build-inputs.json').write_text(json.dumps(frozen_inputs, indent=2) + '\n')
    apk = PROJECT / 'app/build/outputs/apk/debug/app-debug.apk'

    def assert_frozen():
        paths = set(frozen_inputs)
        for folder in ('UIKitCore/include', 'UIKitCore/lib', 'UIKit/include', 'UIKit/lib',
                       'NXKit/include', 'NXKit/lib', 'Demo/app'):
            suffixes = ('.h', '.hpp') if folder.endswith('include') else ('.h', '.hpp', '.cpp')
            paths.update(str(p.resolve()) for p in (ROOT / folder).rglob('*') if p.suffix in suffixes)
        changed = []
        for name in sorted(paths):
            path = Path(name)
            digest = hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None
            if digest != frozen_inputs.get(name):
                changed.append(os.path.relpath(path, ROOT))
        if changed:
            raise RuntimeError('Sources changed during the bake; rerun after edits finish: ' + ', '.join(changed[:10]))

    def device_pass(name, mode):
        log = output / (name + '.log')
        print('Android shader pass:', name, flush=True)
        run(*base, 'shell', 'am', 'force-stop', PACKAGE)
        with log.open('w') as stream:
            reader = subprocess.Popen(base + ['logcat', '-v', 'threadtime', '-T', '1',
                                               'skia:D', 'SDL/APP:I', 'AndroidRuntime:E', 'libc:F', '*:S'],
                                      stdout=stream, stderr=subprocess.STDOUT)
            try:
                run(*base, 'shell', 'am', 'start', '-W', '-n', PACKAGE + '/.MainActivity',
                    '--es', 'nxkit.shader_mode', mode)
                deadline = time.monotonic() + args.timeout
                last_stage = ''
                while time.monotonic() < deadline:
                    text = log.read_text(errors='replace')
                    stages = re.findall(r'NXKIT_SHADER_BAKE_STAGE \d+/\d+', text)
                    if stages and stages[-1] != last_stage:
                        last_stage = stages[-1]
                        print(name + ': ' + last_stage, flush=True)
                    if 'Fatal signal' in text or 'FATAL EXCEPTION' in text:
                        raise RuntimeError('Android shader fixture crashed; see ' + str(log))
                    completed = text.rfind('NXKIT_SHADER_BAKE_COMPLETE')
                    shutdown = text.rfind('Android pipeline shutdown complete.')
                    if completed >= 0 and shutdown > completed:
                        matches = re.findall(r'pipeline checkpoint: runtime=(\d+) precompiled=(\d+) hits=(\d+) unkeyed=(\d+) effects=(\d+) keys=(\d+)', text[completed:shutdown])
                        if not matches:
                            raise RuntimeError('Fixture did not report pipeline statistics')
                        stats = dict(zip(('runtime', 'precompiled', 'hits', 'unkeyed', 'effects', 'keys'), map(int, matches[-1])))
                        print(name + ': ' + str(stats), flush=True)
                        return stats
                    time.sleep(.5)
                raise TimeoutError('Android shader fixture timed out; see ' + str(log))
            finally:
                reader.terminate()
                try:
                    reader.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    reader.kill(); reader.wait()

    def harvest():
        for name, magic in MAGICS.items():
            remote = f'cache/NXKit/Vulkan/{abi}/{name}'
            data = subprocess.check_output(base + ['exec-out', 'run-as', PACKAGE, 'cat', remote], timeout=30)
            validate(data, abi, magic)
            path = output / name
            temporary = path.with_suffix(path.suffix + '.tmp')
            temporary.write_bytes(data); temporary.replace(path)
            print(f'Captured {name}: {len(data):,} bytes', flush=True)

    original_theme = None
    if args.both_themes:
        original_theme = subprocess.check_output(base + ['shell', 'cmd', 'uimode', 'night'], text=True).strip().split()[-1]
        if original_theme not in ('yes', 'no', 'auto'):
            raise RuntimeError('Cannot safely restore this system theme mode; omit --both-themes')

    def themed_passes(label, mode):
        results = {}
        for theme in (('yes', 'no') if args.both_themes else (None,)):
            name = {'yes': 'dark', 'no': 'light', None: 'current'}[theme]
            if theme:
                run(*base, 'shell', 'cmd', 'uimode', 'night', theme)
            results[name] = device_pass(label + '-' + name, mode)
        return results

    def replay_passes(label, bundled=False):
        results = {}
        # Reuse the real run-loop harness, including its settled idle interval
        # so new pipelines are checkpointed before the next process starts.
        for theme in (('yes', 'no') if args.both_themes else (None,)):
            name = {'yes': 'dark', 'no': 'light', None: 'current'}[theme]
            if theme:
                run(*base, 'shell', 'cmd', 'uimode', 'night', theme)
            folder = output / (label + '-' + name)
            command = ['python3', ROOT / 'scripts/android/profile_rendering.py',
                       '--serial', args.serial, '--output', folder, '--modes', 'fullscreen', 'lens']
            socket = os.environ.get('ADB_SERVER_SOCKET', '')
            if socket.startswith('tcp:localhost:'):
                command += ['--port', socket.rsplit(':', 1)[1]]
            if bundled:
                command += ['--bundled-only']
            run(*command, stdout=subprocess.DEVNULL, timeout=2 * args.timeout)
            for mode in ('fullscreen', 'lens'):
                text = (folder / (mode + '.log')).read_text(errors='replace')
                matches = re.findall(r'pipeline checkpoint: runtime=(\d+) precompiled=(\d+) hits=(\d+) unkeyed=(\d+) effects=(\d+) keys=(\d+)', text)
                if not matches:
                    raise RuntimeError('Replay did not report pipeline statistics: ' + str(folder))
                stats = dict(zip(('runtime', 'precompiled', 'hits', 'unkeyed', 'effects', 'keys'), map(int, matches[-1])))
                results[name + '-' + mode] = stats
                print(label + '-' + name + '-' + mode + ': ' + str(stats), flush=True)
        return results

    if args.extend_performance_replays:
        # This mode deliberately extends an already verified fixture seed;
        # portable sources/keys retain their original append-only indices.
        previous = json.loads((output / 'manifest.json').read_text())
        if previous['shader_abi'] != abi or any(s['runtime'] or s['unkeyed'] for s in previous['bundled_validation'].values()):
            raise RuntimeError('Bake and verify the base fixture before extending it')
        rounds = []
        try:
            run(*base, 'install', '-r', apk)
            for attempt in range(4):
                results = replay_passes('replay-capture-' + str(attempt + 1))
                rounds.append(results)
                if all(not s['runtime'] and not s['unkeyed'] for s in results.values()):
                    break
            else:
                raise RuntimeError('Performance replay capture did not converge')
            assert_frozen()
            harvest()
            build()
            if configuration()[0] != abi:
                raise RuntimeError('Sources changed during replay capture')
            run(*base, 'install', '-r', apk)
            fixture = themed_passes('extended-bundled-validation', 'validate')
            validation = replay_passes('bundled-replay-validation', True)
            assert_frozen()
            if any(s['runtime'] or s['unkeyed'] for s in list(fixture.values()) + list(validation.values())):
                raise RuntimeError('Extended bundled validation created runtime pipelines; inspect replay logs')
        finally:
            if original_theme:
                run(*base, 'shell', 'cmd', 'uimode', 'night', original_theme)
        previous.update(apk_sha256=hashlib.sha256(apk.read_bytes()).hexdigest(),
                        bundled_validation=fixture, replay_capture_rounds=rounds,
                        bundled_replay_validation=validation)
        (output / 'manifest.json').write_text(json.dumps(previous, indent=2) + '\n')
        run(*base, 'shell', 'am', 'force-stop', PACKAGE)
        run(*base, 'shell', 'am', 'start', '-n', PACKAGE + '/.MainActivity')
        print('Verified extended APK:', apk, flush=True)
        return

    try:
        run(*base, 'install', '-r', apk)
        discovery = themed_passes('discover', 'bake')
        capture = themed_passes('capture', 'bake')
        capture_rounds = [capture]
        # Animated navigation can encounter different paint combinations as
        # frame timing changes. Keep harvesting until both appearances settle,
        # rather than packaging a still-growing set after one capture pass.
        stable_rounds = 0
        for attempt in range(1, 8):
            stable_rounds = stable_rounds + 1 if all(not stats['runtime'] and not stats['unkeyed'] for stats in capture.values()) else 0
            if stable_rounds >= 2:
                break
            capture = themed_passes(f'capture-{attempt + 1}', 'bake')
            capture_rounds.append(capture)
        if stable_rounds < 2:
            raise RuntimeError('Shader capture did not converge; inspect capture logs and extend the fixture')
        assert_frozen()
        harvest()
        build()
        if configuration()[0] != abi:
            raise RuntimeError('Sources changed during the bake; rerun with a stable working tree')
        run(*base, 'install', '-r', apk)
        validation = themed_passes('bundled-validation', 'validate')
        assert_frozen()
        if any(stats['runtime'] or stats['unkeyed'] for stats in validation.values()):
            raise RuntimeError('Bundled fixture created uncatalogued runtime pipelines; inspect validation log and extend capture')
    finally:
        if original_theme:
            run(*base, 'shell', 'cmd', 'uimode', 'night', original_theme)
    manifest = {'shader_abi': abi, 'device': args.serial, 'apk_sha256': hashlib.sha256(apk.read_bytes()).hexdigest(),
                'discovery': discovery, 'capture': capture, 'capture_rounds': capture_rounds, 'bundled_validation': validation,
                'coverage': 'Demo glass gallery, lens states, grouped stress, tabs, XML, full-screen glass, controls and animated menu navigation'}
    (output / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    run(*base, 'shell', 'am', 'force-stop', PACKAGE)
    run(*base, 'shell', 'am', 'start', '-n', PACKAGE + '/.MainActivity')
    print('Verified APK:', apk, '\nShader evidence:', output, flush=True)


if __name__ == '__main__':
    main()
