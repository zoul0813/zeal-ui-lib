"""Capture/verify both preview slices using real keyboard input and content."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

kind, build, examples, evidence = sys.argv[1:]
build, examples, evidence = map(lambda p: Path(p).resolve(), (build, examples, evidence))
evidence.mkdir(parents=True, exist_ok=True)
sys.path.insert(0, str(build/'tests'))

with tempfile.TemporaryDirectory() as directory:
    tmp = Path(directory)
    rom, media = tmp/'os.img', tmp/'fixture.tf'
    app = 'ztme' if kind == 'tilemap' else 'zfe'
    subprocess.run(['zeal-stage', str(build/f'bin/{app}.bin'), str(rom)], check=True)
    base = Path(os.environ['ZEAL_TF_BASE']).read_bytes()
    if kind == 'tilemap':
        from tf import TF
        volume = TF(base)
        for name in ('rocket.zts', 'rocket.ztp'):
            volume.write(0, name, (examples/name).read_bytes())
        media.write_bytes(volume.data)
        commands = ['info', 'run 20000000']

        def shell(s):
            for c in s:
                if c == ':':
                    commands.extend(('press SHIFT', 'run 350000', 'tap SEMICOLON',
                                     'run 350000', 'release SHIFT', 'run 350000'))
                else:
                    commands.extend(('tap '+{'/':'SLASH', '.':'PERIOD', ' ':'SPACE',
                        '\n':'ENTER'}.get(c, c.upper()), 'run 650000'))

        def key(k, limit=75_000_000):
            commands.extend((f'press {k}', 'until _dispatch_key 1500000',
                             f'until _poll {limit}', f'release {k}',
                             'run 350000', 'until _poll 1000000'))

        def string(s):
            for c in s:
                key({'.':'PERIOD'}.get(c, c.upper()))

        def snap(name):
            commands.append(f'frame 1000000 {name}.ppm')

        shell('cd t:/\na:/ztme.bin\n')
        commands.extend(('run 15000000', 'until _poll 1000000'))
        key('N'); string('rocket.zts'); key('TAB'); key('TAB')
        for value in ('16', '10', '4'):
            key('BACKSPACE')
            if value != '4': key('BACKSPACE')
            string(value)
            if value != '4': key('TAB')
        key('ENTER', 180_000_000)
        commands.append('expect mem _info 16 10 4 0')
        key('F3'); key('RIGHT'); key('ENTER')
        for move in ('RIGHT','RIGHT','DOWN','LEFT','LEFT','DOWN','RIGHT','RIGHT'):
            key('SPACE'); key(move)
        key('TAB'); key('SPACE')
        key('A'); string('yard.ztme'); key('ENTER', 150_000_000)
        commands.append('expect mem _dirty 0'); snap('workspace')
        key('F10'); key('DOWN'); snap('menu')
        key('ENTER'); commands.append('expect mem _mode 2'); snap('dialog')
        key('ESC'); commands.append('expect mem _mode 0'); snap('dismissed')
        script = '\n'.join(commands+['quit'])+'\n'
        (evidence/'input.commands').write_text(script)
        result = subprocess.run(['zeal-headless','--isolated','--rtc-start','946684800',
            '--format=jsonl','--strict','--rom',str(rom),'--tf',str(media),
            '--map',str(build/'bin/ztme.map')],input=script,text=True,cwd=evidence,
            capture_output=True,timeout=180)
        (evidence/'emulator.jsonl').write_text(result.stdout)
        if result.returncode:
            raise RuntimeError((result.stdout.splitlines()[-1:], result.stderr))
        assert all(json.loads(line)['ok'] for line in result.stdout.splitlines())
    elif kind in ('font', 'font-game'):
        from native_session import NativeSession
        media.write_bytes(base)
        with NativeSession(build, evidence, rom, media) as session:
            rows = []
            do = session.do
            def record(command):
                data = do(command)
                rows.append({'command': command, 'data': data})
                return data
            session.do = record
            try:
                session.boot()
                if kind == 'font-game':
                    session.key('DOWN', '_startup_choice', 1, 0)
                    session.key('ENTER', '_mode', 8, 0)
                    session.key('4', '_bits', 4, 1)
                    session.key('ENTER', '_mode', 1, 8)
                else:
                    session.key('ENTER', '_mode', 1, 0)
                session.key('RIGHT', '_cx', 1, 0)
                for stage, key, address, value, before in (
                    ('workspace', None, None, None, None),
                    ('menu', 'F10', '_mode', 5, 1),
                    ('dialog', 'ENTER', '_mode', 7, 5),
                    ('dismissed', 'ESC', '_mode', 1, 7),
                ):
                    if key: session.key(key, address, value, before)
                    if stage == 'menu':
                        session.key('DOWN', '_selection', 1, 0)
                        session.key('DOWN', '_selection', 2, 1)
                    record(f'frame 1000000 {stage}.ppm')
                    session.ready()  # Frame may stop inside a temporary MMU mapping.
            finally:
                (evidence/'emulator.jsonl').write_text(''.join(json.dumps(r)+'\n' for r in rows))
    else:
        raise ValueError(kind)

frames = [(evidence/f'{name}.ppm').read_bytes() for name in ('workspace','menu','dialog','dismissed')]
for frame in frames:
    header, rgb = frame.split(b'\n255\n', 1)
    assert header.split() == [b'P6', b'320', b'240'] and len(rgb) == 320*240*3
workspace = frames[0].split(b'\n255\n', 1)[1]
stride = 320 * 3
border = workspace[:3] * 320 * 20
for frame in frames:
    rgb = frame.split(b'\n255\n', 1)[1]
    assert rgb[:stride*20] == rgb[-stride*20:] == border
for frame, box in zip(frames[1:3], (((26,0,101,72),(8,17,314,177)) if kind == 'tilemap'
                                 else ((27,2,147,84),(20,54,302,156)))):
    rgb = frame.split(b'\n255\n', 1)[1]
    x0,y0,x1,y1 = box
    for i in range(0, len(rgb), 3):
        if rgb[i:i+3] != workspace[i:i+3]:
            x, y = i//3 % 320, i//stride - 20
            assert x0 <= x < x1 and y0 <= y < y1, (kind, box, x, y)
assert len(set(frames[:3])) == 3
assert frames[0] == frames[3], 'dismissal changed pixels'
print(f'{kind}: four native mode-3 frames; menu/dialog distinct; exact dismissal')
