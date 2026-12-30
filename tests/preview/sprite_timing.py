"""Measure guest T-states from paint entry to the next completed poll."""
import json
import os
from pathlib import Path
import shutil
import statistics
import struct
import subprocess
import sys
import tempfile


def timing(root, depth, pointer=False):
    with tempfile.TemporaryDirectory() as directory:
        p = Path(directory)
        image = bytearray(32768)
        image[:8] = bytes.fromhex('5a0210007d000007')
        image[224:256] = bytes.fromhex('806175746f657865632e7a730000000000020024000000202610060200170600')
        image[512:548] = b'set PATH=H:/bin,A:/\nexec H:/test.zs\n'
        (p/'eeprom.img').write_bytes(image)
        shutil.copyfile(root/'bin/zse.bin', p/'zse.bin')
        (p/'test.zs').write_text('cd H:/\n./zse.bin a.zts\n')
        # Exercise maximum document capacity while profiling common actions.
        (p/'a.zts').write_bytes(bytes(range(256))*256)
        (p/'a.ztp').write_bytes(bytes(range(256))*2)
        if pointer:
            binfile=p/'zse.bin'
            data=binfile.read_bytes()
            assert data.count(b'#MOUS') == 1
            binfile.write_bytes(data.replace(b'#MOUS', b'm.bin'))
            (p/'m.bin').write_bytes(b''.join(struct.pack('<Bhh',0,dx,0) for dx in (1,1,-1,1)))
        ready = 'until _poll 100000000'
        commands = ['run 8000000',ready]
        stops = []
        if pointer:
            commands += ['until _zui_pointer8 100000000',ready]  # warm: draw before moving
            for _ in range(3):
                commands.append('until _zui_pointer8 100000000')
                stops.append(('pointer',len(commands)))
                commands.append(ready)
        else:
            keys = ['LEFT','ENTER'] if depth == 4 else ['ENTER']
            for key in keys:
                for event in ('press','release'):
                    commands += [f'{event} {key}','run 350000',ready]
            commands += [f'expect mem _depth {depth}', f'expect mem _count 0 {8//depth}', 'regs']
            addresses = range(0xf000,0xf800,256)
            guard = ' 0xa5'*256
            commands += [f'wb {addr:#x}'+guard for addr in addresses]
            for name, keys in [('move',['RIGHT','LEFT']),('edit',['SPACE','BACKSPACE']),('full',['G'])]:
                for key in keys:
                    commands += ['run 50000', f'press {key}', 'until _paint 3000000']
                    stops.append((name,len(commands)))
                    commands += [ready, f'release {key}', 'run 350000', ready]
            commands += [f'expect mem {addr:#x}'+guard for addr in addresses]
        result = subprocess.run(['zeal-headless','--isolated','--rtc-start','946684800','--format=jsonl',
            '--strict','--rom',os.environ['ZEAL_OS_ROM'],'--hostfs','.', '--eeprom','eeprom.img',
            '--map',str(root/'bin/zse.map')],cwd=p,text=True,input='\n'.join(commands)+'\n',
            capture_output=True,timeout=120,check=False)
        rows = [json.loads(line) for line in result.stdout.splitlines()]
        assert result.returncode == 0 and all(r['ok'] for r in rows), (rows[-3:], result.stderr)
        return {name: [rows[i]['data']['elapsed_tstates'] for tag,i in stops if tag==name]
                for name in dict(stops)}

baseline,candidate = map(lambda p: Path(p).resolve(),sys.argv[1:3])
for depth in (4,8):
    a,b = timing(baseline,depth),timing(candidate,depth)
    if depth == 4:
        a.update(timing(baseline,depth,pointer=True))
        b.update(timing(candidate,depth,pointer=True))
    for name in a:
        base,changed=statistics.median(a[name]),statistics.median(b[name])
        print(depth,name,base,changed,f'{(changed/base-1)*100:+.2f}%',a[name],b[name])
