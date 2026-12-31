"""Build or smoke-test the TF-root ZIP with the pinned worker ROM/TF tooling."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('action', choices=('build','check'))
    cli.add_argument('zip', type=Path)
    cli.add_argument('sprite', type=Path)
    cli.add_argument('tilemap', type=Path)
    cli.add_argument('font', type=Path)
    cli.add_argument('lib', type=Path)
    cli.add_argument('evidence', type=Path)
    args = cli.parse_args()
    sprite,tilemap,font,lib,evidence = (getattr(args,k).resolve() for k in ('sprite','tilemap','font','lib','evidence'))
    sys.path.insert(0,str(font/'tests'))
    from companions import shell
    from tf_fixture import seed
    from tf_read import extract
    from native_session import NativeSession

    bins = {'zse.bin':sprite/'bin/zse.bin','ztme.bin':tilemap/'bin/ztme.bin',
            'zfe.bin':font/'bin/zfe.bin','zuidemo.bin':lib/'build/zuidemo.bin'}
    sample_paths = {
        'LICENSE': lib/'LICENSE',
        **{f'rocket.{ext}': sprite/'examples'/f'rocket.{ext}' for ext in ('zts', 'ztp')},
        **{f'demo.{ext}': tilemap/'examples'/f'demo.{ext}' for ext in ('zts', 'ztp')},
        'suite.ztme': tilemap/'examples/demo.ztme',
        **{f'arcade16.{ext}': font/'examples'/f'arcade16.{ext}'
           for ext in ('txt', 'zts', 'ztp')},
    }
    samples = {name: path.read_bytes() for name, path in sample_paths.items()}
    if args.action == 'build':
        entries = {**{k:p.read_bytes() for k,p in bins.items()}, **samples,
                   'README.txt':b'''Zeal editor suite - LAB-84\n\nCopy the files in this ZIP to a writable TF card's root. No firmware.\nUse the TF drive letter shown by ZShell (T: below is an example).\n\ncd t:/\n./zse.bin rocket.zts\n./ztme.bin suite.ztme\n./zfe.bin\n./zuidemo.bin\n\nSprite: Enter for 4bpp.
Tilemap: suite.ztme is the original demo.ztme; keep demo.zts and demo.ztp
next to it so the editor can resolve both links.
Font: choose Current VRAM Font, or open arcade16.zts as 1bpp with its
same-name palette. arcade16.txt is the editable starter source.\nFor sprite/tilemap use A (Save As) to leave the sample files unchanged.\nAll editors support F10 menus and Q to quit. Esc dismisses dialogs.\nDemo: M changes mode; F10 opens the menu, Up/Down selects, Enter activates.
Edit Path accepts text without writing any file. Esc cancels,\nR toggles the clipped cursor, and Q returns to ZShell.\n\nBack up original artwork. Leave ample space for saves and backups.\nDo not retry over a partial file. Use a new filename for recovery.\nThe pinned ROM can leave a partial file on a full TF; use private media\nfor tests. Manual physical display, keyboard and mouse are not verified.\n'''}
        with zipfile.ZipFile(args.zip,'x',compression=zipfile.ZIP_DEFLATED,compresslevel=9) as z:
            for name,data in sorted(entries.items()):
                info=zipfile.ZipInfo(name,(2026,12,25,0,0,0))
                z.writestr(info,data,compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
        return

    with zipfile.ZipFile(args.zip) as z:
        assert set(z.namelist()) == {*bins, *samples, 'README.txt'}
        assert z.testzip() is None
        entries = {name:z.read(name) for name in z.namelist()}
    for name, expected in samples.items():
        assert entries[name] == expected, name
    for app,path in bins.items():
        assert entries[app] == path.read_bytes(), app
    evidence.mkdir(parents=True,exist_ok=True)
    rom,base = (Path(os.environ[name]).resolve() for name in ('ZEAL_OS_ROM','ZEAL_TF_BASE'))
    with tempfile.TemporaryDirectory() as d:
        temp=Path(d)
        for app in bins:
            tf=temp/(app+'.tf')
            seed(base,tf,entries)
            args_map=bins[app].with_suffix('.map')
            if app == 'zfe.bin':
                with NativeSession(font,evidence,rom,tf) as session:
                    session.boot('T:/ZFE.BIN')
                    session.key('ENTER','_mode',1,0)
                    session.key('F10','_mode',5,1)
                    session.key('ESC','_mode',1,5)
                    session.key('SPACE','_pixels',1,0)
                    session.key('F2','_mode',7,1)
                    session.key('ENTER','_mode',1,7)
                    session.do('tap Q'); session.do('run 30000000')
                    f=session.do('frame 1000000 font-shell.ppm')
                    assert (f['width'],f['height']) == (640,480)
                saved=extract(tf.read_bytes(),'font000.f12')
                assert len(saved)==3072 and saved[780]==128
            else:
                ready='until '+('_demo_ready' if app=='zuidemo.bin' else '_poll')+' 100000000'
                arg={'zse.bin':' rocket.zts','ztme.bin':' suite.ztme','zuidemo.bin':''}[app]
                commands=['run 20000000',*shell(f'cd t:/\n./{app}{arg}\n'),ready]

                def key(k):
                    commands.extend((f'press {k}','run 350000',ready,f'release {k}','run 350000',ready))

                def string(s):
                    for c in s: key('PERIOD' if c=='.' else c.upper())

                if app == 'zse.bin':
                    commands.append('expect mem _mode 7'); key('ENTER')
                    commands.append('expect mem _depth 4'); key('F10');key('ESC');key('SPACE')
                    commands.append('expect mem _pixels 1'); key('F2'); commands.append('expect mem _dirty 0')
                    key('O'); string('rocket.zts'); key('ENTER'); key('ENTER')
                    commands.extend(('expect mem _mode 0','expect mem _pixels 1'))
                elif app == 'ztme.bin':
                    commands.extend(('expect mem _loaded 1', 'expect mem _info 12 8 4'))
                    key('F10');key('ESC')
                    key('F3');key('HOME');key('RIGHT');key('ENTER');key('SPACE')
                    commands.append('expect mem _dirty 1');key('F2');commands.append('expect mem _dirty 0')
                    key('O');string('suite.ztme');key('ENTER')
                    commands.extend(('expect mem _mode 0','expect mem _document 1'))
                else:
                    for mode in (3,2):
                        commands.append(f'frame 1000000 demo-mode{mode}-workspace.ppm')
                        key('F10');commands.append('expect mem _demo_state 1')
                        key('DOWN');key('UP');key('ENTER');commands.append('expect mem _demo_state 2')
                        key('A');commands.append(f'frame 1000000 demo-mode{mode}-field.ppm')
                        key('ESC');commands.append('expect mem _demo_state 0');key('R');key('R')
                        if mode == 3: key('M')
                commands += ['press Q','run 350000','release Q','run 40000000',f'frame 1000000 {app}-shell.ppm','quit']
                script='\n'.join(commands)+'\n'
                (evidence/(app+'.commands')).write_text(script)
                p=subprocess.run(['zeal-headless','--isolated','--rtc-start','946684800','--format=jsonl','--strict',
                    '--rom',str(rom),'--tf',str(tf),'--map',str(args_map)],cwd=evidence,input=script,
                    capture_output=True,text=True,timeout=100)
                (evidence/(app+'.jsonl')).write_text(p.stdout)
                rows=[json.loads(line) for line in p.stdout.splitlines()]
                assert p.returncode==0,(app,rows[-3:],p.stderr)
                frame=rows[-2]['data']
                assert (frame['width'],frame['height'])==(640,480),app
                if app=='zse.bin':
                    assert extract(tf.read_bytes(),'rocket.zts')==b'\x10'+entries['rocket.zts'][1:]
                if app=='ztme.bin':
                    assert extract(tf.read_bytes(),'suite.ztme')!=entries['suite.ztme']
            for name,data in entries.items():
                if (app,name) not in {('ztme.bin','suite.ztme'),('zse.bin','rocket.zts')}:
                    assert extract(tf.read_bytes(),name)==data,(app,name)
            print(f'PASS: ZIP bytes on a clean private TF; {app} and ZShell return',flush=True)
    print(f'{args.zip.stat().st_size} bytes, SHA-256 {hashlib.sha256(args.zip.read_bytes()).hexdigest()}')


if __name__ == '__main__': main()
