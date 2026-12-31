"""Capture and check the two native examples: demo_frames.py BUILD EVIDENCE."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

build, evidence = [Path(p).resolve() for p in sys.argv[1:]]
rom = Path(os.environ['ZEAL_OS_ROM']).resolve()
ready = 'until _demo_ready 100000000'

with tempfile.TemporaryDirectory() as td:
    root = Path(td)
    # Disposable ZealFS EEPROM with one startup script in block 2.
    image = bytearray(32768)
    image[:8] = bytes.fromhex('5a0210007d000007')
    image[224:256] = bytes.fromhex('806175746f657865632e7a730000000000020024000000202610060200170600')
    image[512:548] = b'set PATH=H:/bin,A:/\nexec H:/test.zs\n'
    (root/'eeprom.img').write_bytes(image)

    def run(app, events):
        shutil.copyfile(build/app/f'{app}.bin', root/f'{app}.bin')
        (root/'test.zs').write_text(f'H:/{app}.bin\n')
        script = ['run 8000000', ready]
        frames = []
        for event in events:
            if isinstance(event, tuple):
                name, value = event
                script.append(f'expect mem _{name} {value}')
            elif event.startswith('frame '):
                script.append(event)
                frames.append(event.split()[-1])
            else:
                for key in event.split():
                    for op in ('press', 'release'):
                        script.extend([f'{op} {key}', 'run 350000', ready])
        script.append('quit')
        result = subprocess.run(['zeal-headless', '--isolated', '--strict', '--console',
                                 '--rom', rom, '--eeprom', 'eeprom.img', '--hostfs', '.',
                                 '--map', build/app/f'{app}.map'], cwd=root,
                                input='\n'.join(script)+'\n', capture_output=True, text=True, timeout=45)
        assert result.returncode == 0, (result.stdout[-1800:], result.stderr)
        return {name: (root/name).read_bytes() for name in frames}

    events = []
    for mode in (3, 2):
        if mode == 2:
            events.append('M')
        for key, state in [('', 'workspace'), ('F10', 'menu'), ('ENTER', 'dialog'), ('ESC', 'dismissed'), ('R', 'marker'), ('R', 'restored')]:
            if key:
                events.append(key)
            events.append(('demo_state', {'workspace':0,'menu':1,'dialog':2,'dismissed':0,'marker':0,'restored':0}[state]))
            events.append(f'frame 1000000 mode{mode}-{state}.ppm')
        events += ['F10 UP ENTER', ('demo_state', 3), f'frame 1000000 mode{mode}-options.ppm',
                   'SPACE TAB RIGHT TAB SPACE DOWN', f'frame 1000000 mode{mode}-choices.ppm',
                   'ESC', ('demo_state', 3), 'ESC', ('demo_state', 0),
                   f'frame 1000000 mode{mode}-options-canceled.ppm']
    events += ['F10 UP ENTER SPACE TAB RIGHT TAB SPACE DOWN ENTER ENTER', ('demo_state', 0),
               'frame 1000000 mode2-options-accepted.ppm']
    output = run('zuidemo', events)
    output.update(run('zuimin', ['frame 1000000 mode3-custom-theme.ppm']))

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
            assert (rgb[i:i+3] == b'\0\0\0') == border, (name, x, y)
    (evidence/name).write_bytes(image)
for mode in (2, 3):
    images = [output[f'mode{mode}-{s}.ppm'] for s in ('workspace', 'menu', 'dialog', 'dismissed', 'marker', 'restored')]
    assert len(set(images[:3])) == 3 and images[0] == images[3]
    assert images[4] != images[0] and images[5] == images[0]
    assert output[f'mode{mode}-options-canceled.ppm'] == images[0]
    assert output[f'mode{mode}-choices.ppm'] != output[f'mode{mode}-options.ppm']
    print(f'Mode {mode}: native border, menus, forms, cancel and clipped cursor')
assert output['mode2-options-accepted.ppm'] != output['mode2-workspace.ppm']
assert output['mode3-custom-theme.ppm'] != output['mode3-workspace.ppm']
