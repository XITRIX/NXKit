#!/usr/bin/env python3
"""Embed optional ABI-checked Vulkan cache, effect catalog and pipeline keys."""
import argparse
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--directory', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    lines = ['#include <cstddef>', 'namespace NXKit::Internal {',
             'struct AndroidPipelineSeed { const char* name; const unsigned char* data; size_t size; };']
    records = []
    for i, name in enumerate(('pipeline.cache', 'runtime.effects', 'pipeline.keys')):
        path = args.directory / name
        data = path.read_bytes() if path.exists() else b''
        if len(data) > 32 * 1024 * 1024 + 88:
            raise ValueError('Android shader cache exceeds 32 MiB')
        values = [str(byte) for byte in data] or ['0']
        lines.append(f'static const unsigned char seed{i}[] = {{')
        lines += [','.join(values[n:n + 32]) + ',' for n in range(0, len(values), 32)]
        lines.append('};')
        records.append(f'{{"{name}", seed{i}, {len(data)}}}')
    lines += ['extern const AndroidPipelineSeed androidPipelineSeeds[] = {' + ','.join(records) + '};',
              'extern const size_t androidPipelineSeedCount = 3;', '}']
    output = '\n'.join(lines) + '\n'
    args.output.parent.mkdir(parents=True, exist_ok=True)
    if not args.output.exists() or args.output.read_text() != output:
        args.output.write_text(output)


if __name__ == '__main__':
    main()
