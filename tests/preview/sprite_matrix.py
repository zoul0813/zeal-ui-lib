"""Compare unscaled native states for each depth, including the cursor report fixture."""
import hashlib
import os
from pathlib import Path
import runpy
import struct
import sys

baseline, candidate, evidence = [Path(arg).resolve() for arg in sys.argv[1:4]]
evidence.mkdir(parents=True, exist_ok=True)
os.environ['ZSE_ROM'] = os.environ['ZEAL_OS_ROM']


def compare(depth, tag, fixture, events, args='a.zts'):
    outputs = []
    for root in (baseline, candidate):
        session = runpy.run_path(str(root/'tests/check.py'))['session']
        outputs.append(session(fixture, events, args))
    for name, a in outputs[0].items():
        b = outputs[1][name]
        if a != b:
            for stage, data in (('baseline', a), ('candidate', b)):
                (evidence/f'{depth}-{tag}-{stage}-{name}').write_bytes(data)
            if name.endswith('.ppm'):
                raise AssertionError((depth, tag, name, sum(a[i:i+3] != b[i:i+3]
                    for i in range(len(a)-320*240*3,len(a),3))))
            raise AssertionError((depth, tag, name, 'serialized bytes differ'))
        if name.endswith('.ppm'):
            assert a.startswith(b'P6\n320 240\n255\n')
            print(depth, tag, name, '0/76800 changed RGB pixels', hashlib.sha256(a).hexdigest())
            (evidence/f'{depth}-{tag}-{name}').write_bytes(a)
    assert outputs[0].keys() == outputs[1].keys()
    return outputs[0]


def frame(name):
    return f':frame 1000000 {name}.ppm'


for depth in (4, 8):
    raw = bytes((i % 251) + 1 for i in range(depth * 32)) * 133
    colors = b''.join(((i * 257) & 65535).to_bytes(2, 'little') for i in range(256))
    fixture = {'a.zts': raw, 'a.ztp': colors}
    start = ['ENTER', ('depth', depth), ('mode', 0), ('count', 133, 0)]
    compare(depth, 'asset', fixture, [*start, frame('workspace'),
        'RIGHT', frame('selection'), 'BACKSPACE', ('dirty',1), frame('dirty'),
        'L SPACE RIGHT', frame('line-anchor'), 'ESC G', frame('grid'),
        'TAB', frame('swatch-focus'), 'RIGHT', frame('swatch-move'), 'ENTER',
        'F5', ('mode',3), frame('exact-palette'), 'ESC', ('mode',0), frame('return'),
        'F4', ('mode',5), frame('rgb-red'), 'DOWN RIGHT', frame('rgb-green'), 'ESC',
        'F3', ('mode',2), frame('browser-a'), 'PAGE_DOWN', frame('browser-b'),
        'LEFT', frame('browser-selection'), 'ESC', 'F1', ('mode',4), frame('help'), 'ESC',
        'Q', ('mode',8), frame('confirm'), 'ESC', 'INSERT', ('mode',8), frame('tile-confirm'), 'N'])
    menus = []
    for n in range(6):
        menus += [f'RIGHT' if n else 'F10', ('menu',n), frame(f'menu-{n}')]
    compare(depth, 'forms', fixture, [*start,*menus,'ESC',
        'N', ('mode',7), frame('new'), 'RIGHT UP', frame('new-options'), 'ESC',
        'O', ('mode',6), 'A PERIOD Z T S', frame('open-path'), 'TAB', frame('open-palette-focus'),
        'ENTER', ('mode',7), frame('open-depth'), 'ESC',
        'A', ('mode',6), frame('save-as'), 'TAB', frame('save-focus'), 'ESC',
        'O Z PERIOD Z T S ENTER ENTER', ('mode',9), frame('missing-file'), 'ESC'])

    # The headless CLI does not inject hardware mouse input. Use the stock
    # report driver (disposable binary redirects #MOUS to report file).
    moves = [(500,500),(-500,0),(0,-500),(500,0)]
    packets = b''.join(struct.pack('<Bhh',0,x,y)+bytes(5*128) for x,y in moves)
    cursor_events = []
    for n in range(4):
        cursor_events.extend([':until _pointer 100000000', ':until _poll 100000000',
            frame(f'edge-{n}')])
    cursor_events.extend([':until _pointer 100000000', ':until _poll 100000000', frame('restored')])
    cursor = compare(depth, 'cursor', {**fixture,'m.bin':packets}, cursor_events)
    # Report bytes may be delivered while the startup format modal is visible.
    plain = compare(depth, 'cursor-control', fixture, [frame('plain')])
    assert cursor['restored.ppm'] == plain['plain.ppm']
    assert all(cursor[f'edge-{n}.ppm'] != plain['plain.ppm'] for n in range(4))
