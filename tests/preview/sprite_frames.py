"""Capture matching sprite states; compare every RGB pixel, including borders."""
import os
from pathlib import Path
import runpy
import subprocess
import sys

baseline, candidate, evidence = [Path(arg).resolve() for arg in sys.argv[1:4]]
depth = int(sys.argv[4]) if len(sys.argv) > 4 else 8
assert depth in (4, 8)
evidence.mkdir(parents=True, exist_ok=True)
os.environ['ZSE_ROM'] = os.environ['ZEAL_OS_ROM']
fixtures = {
    'a.zts': bytes((i % 251) + 1 for i in range(depth * 32)) * 3,
    'a.ztp': b''.join(((i * 257) & 65535).to_bytes(2, 'little') for i in range(256)),
}
driver = Path(__file__).resolve().parents[1]/'rgbdiff.py'
names = ['workspace', 'menu', 'dialog', 'dismissed']
for label, root in [('baseline', baseline), ('candidate', candidate)]:
    session = runpy.run_path(str(root/'tests/check.py'))['session']
    cap = lambda stem: f':frame 1000000 {stem}.ppm'
    output = session(fixtures, ['ENTER', ('depth', depth), ('mode', 0), cap(names[0]),
        'F10', ('mode', 1), cap(names[1]), 'ENTER', ('mode', 7), cap(names[2]),
        'ESC', ('mode', 0), cap(names[3])], 'a.zts')
    for name in names:
        (evidence/f'{label}-{name}.ppm').write_bytes(output[f'{name}.ppm'])
for name in names:
    print(name, flush=True)
    subprocess.run([sys.executable, str(driver), str(evidence/f'baseline-{name}.ppm'),
                    str(evidence/f'candidate-{name}.ppm')], check=True)
