"""Compare stock sprite bank-growth save on a private ZealFS TF image."""
import os
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile

sprite, font, evidence = [Path(p).resolve() for p in sys.argv[1:]]
sys.path.insert(0, str(font/'tests'))
from companions import shell
from tf_fixture import seed
from tf_read import extract

raw = bytes([1])*16384
expected = raw[:128]+bytes(128)+raw[128:]
with tempfile.TemporaryDirectory() as td:
    root = Path(td)
    rom, tf = root/'boot.img', root/'test.tf'
    subprocess.run(['zeal-stage', sprite/'bin/zse.bin', rom], check=True)
    seed(Path(os.environ['ZEAL_TF_BASE']), tf, {'a.zts': raw, 'a.ztp': bytes(32)})
    ready = 'until _poll 100000000'
    script = ['run 20000000', *shell('zse.bin t:/a.zts\n'), ready, 'expect mem _mode 7']
    for key in ('ENTER','INSERT','N','INSERT','Y','U','J','F2'):
        for event in ('press','release'):
            script += [f'{event} {key}', 'run 350000', ready]
    script += ['frame 1000000 sprite-baseline-tf-save.ppm']
    result = subprocess.run(['zeal-headless','--isolated','--rtc-start','946684800',
        '--strict','--format=jsonl','--rom',str(rom),'--tf',str(tf),'--map',str(sprite/'bin/zse.map')],
        cwd=evidence, input='\n'.join(script)+'\n', text=True, capture_output=True, timeout=90)
    if result.returncode:
        raise SystemExit(result.stdout.splitlines()[-4:])
    image = tf.read_bytes()
    new = extract(image, 'a.zts')
    print(f'Private TF save: expected {len(expected)} bytes, observed {len(new)}; exact={new == expected}')
    if new != expected:
        print('Original preserved in backup:', extract(image, 'a.bts') == raw)
        raise SystemExit(1)
