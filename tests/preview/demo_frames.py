"""Check unscaled borders, edge clipping, and dismissal in both native modes."""
import os
from pathlib import Path
import runpy
import shutil
import sys
import tempfile

sprite, build, evidence = [Path(p).resolve() for p in sys.argv[1:]]
os.environ['ZSE_ROM'] = os.environ['ZEAL_OS_ROM']
with tempfile.TemporaryDirectory() as td:
    root = Path(td)
    (root/'bin').mkdir()
    for ext in ('bin', 'map'):
        shutil.copyfile(build/f'zuidemo.{ext}', root/f'bin/zse.{ext}')
    session = runpy.run_path(str(sprite/'tests/check.py'))['session']
    session.__globals__.update(ROOT=root, READY='until _demo_ready 100000000')
    events = []
    for mode in (3, 2):
        if mode == 2:
            events.append('M')
        for key, state in [('', 'workspace'), ('F10', 'menu'), ('ENTER', 'dialog'), ('ESC', 'dismissed'), ('R', 'marker'), ('R', 'restored')]:
            if key:
                events.append(key)
            events.append(('demo_state', {'workspace':0,'menu':1,'dialog':2,'dismissed':0,'marker':0,'restored':0}[state]))
            events.append(f':frame 1000000 mode{mode}-{state}.ppm')
    output = session({}, events)

evidence.mkdir(parents=True, exist_ok=True)
for name, image in output.items():
    head, rgb = image.split(b'\n255\n', 1)
    assert head.split() == [b'P6', b'320', b'240'] and len(rgb) == 320*240*3
    mode = int(name[4])
    left, top, w, h = (32, 0, 256, 240) if mode == 2 else (0, 20, 320, 200)
    for y in range(240):
        for x in range(320):
            i = (320*y+x)*3
            border = not (left <= x < left+w and top <= y < top+h)
            assert (rgb[i:i+3] == b'\xff\x00\xff') == border, (name, x, y)
    assert rgb[((top+h-1)*320+left+w-1)*3:][:3] != rgb[(top*320+left)*3:][:3]
    (evidence/name).write_bytes(image)
for mode in (2, 3):
    images = [output[f'mode{mode}-{s}.ppm'] for s in ('workspace', 'menu', 'dialog', 'dismissed', 'marker', 'restored')]
    assert len(set(images[:3])) == 3 and images[0] == images[3]
    assert images[4] != images[0] and images[5] == images[0]
    print(f'Mode {mode}: exact native border, distinct menu and dialog, exact dismissal and marker restoration')
