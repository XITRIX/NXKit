#!/usr/bin/env python3
"""Apply the same builtin runtime-effect replay fix used by the Switch backend."""
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[2]
patch = root / 'scripts/switch/patches/skia-builtin-effect-replay.patch'
command = ['git', '-C', str(root / 'Submodules/skia'), 'apply']
if subprocess.run(command + ['--reverse', '--check', str(patch)], capture_output=True).returncode:
    subprocess.run(command + ['--check', str(patch)], check=True)
    subprocess.run(command + [str(patch)], check=True)
print('NXKit builtin runtime-effect replay patch is applied')
