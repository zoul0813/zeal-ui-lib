#!/usr/bin/env python3
"""Compare all pixels in unscaled RGB888 P6 frames; no masks or tolerance."""
import argparse
from pathlib import Path
import re
import sys


def read_ppm(path):
    data = path.read_bytes()
    # The headless writer emits raw P6; tolerate comments between header tokens.
    token = rb'(?:\s+|#[^\n]*\n)+'
    head = re.match(rb'P6' + token + rb'(\d+)' + token + rb'(\d+)' + token + rb'255(?:\r\n|[ \t\n\r])', data)
    if not head:
        raise ValueError(f'{path}: expected RGB888 P6')
    w, h = map(int, head.groups())
    pixels = data[head.end():]
    if w < 1 or h < 1 or len(pixels) != w * h * 3:
        raise ValueError(f'{path}: malformed RGB raster length')
    return (w, h), pixels


def diff(a, b):
    return sum(a[i:i+3] != b[i:i+3] for i in range(0, len(a), 3))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('candidate', type=Path)
    args = parser.parse_args()
    try:
        dims, a = read_ppm(args.baseline)
        candidate_dims, b = read_ppm(args.candidate)
        if dims != candidate_dims or dims != (320, 240):
            raise ValueError(f'expected two native 320×240 scanouts; got {dims} and {candidate_dims}')
    except (OSError, ValueError) as exc:
        print(exc, file=sys.stderr)
        return 2
    n = diff(a, b)
    print(f'{n} changed pixels / {dims[0] * dims[1]}')
    return int(n != 0)


if __name__ == '__main__':
    sys.exit(main())
