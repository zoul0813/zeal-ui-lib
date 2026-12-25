# Zeal UI library — preview slice

The Zeal editor suite uses the sprite editor as its visual reference. Sprite
conversion must preserve native RGB pixels; font and tilemap may adopt the
shared look without altering controls, formats or capacity. See the approved
LAB-84 plan (revision 3).

The caller supplies the renderer (including VRAM mapping and stride), a
scanline buffer and a read-only theme. A missing theme or viewport variant
is an error. The core does not own VideoBoard or MMU state. The suite preset
will be a separate optional artifact pinned by all three editors. Native
layout targets are 256×240 mode 2 and 320×200 mode 3.

This is an early source slice, not a native preview or converted editor. Run
`sh tests/host.sh` for the renderer-contract check on a C99 host. Native
verification uses `zde --no-tty cmake` and the stock SDCC SDK.

### Native preview checkpoint (not a release)

Build the custom-theme Zeal OS demo with `zde --no-tty cmake`. Launch
`build/zuidemo.bin` from ZShell; `M` changes native bitmap mode, `F10` opens
the menu, `Enter` opens the dialog, `Esc` dismisses it, `R` toggles the
clipped edge marker, and `Q` returns to the shell. The marker is a demo
fixture, not a completed shared pointer or a physical mouse test.

From a workspace with `references/zeal-sprite-editor` at the frozen sprite
revision and `references/zeal-font-editor` at the frozen font revision:

```sh
(cd references/zeal-sprite-editor && zde --no-tty cmake)
python3 zeal-ui-lib/tests/preview/sprite_slice.py references/zeal-sprite-editor sprite-preview-check
(cd sprite-preview-check && zde --no-tty cmake)
(cd zeal-ui-lib && zde --no-tty cmake && sh tests/host.sh)
python3 zeal-ui-lib/tests/preview/sprite_frames.py references/zeal-sprite-editor sprite-preview-check evidence/sprite4 4
python3 zeal-ui-lib/tests/preview/sprite_frames.py references/zeal-sprite-editor sprite-preview-check evidence/sprite8 8
python3 zeal-ui-lib/tests/preview/demo_frames.py references/zeal-sprite-editor zeal-ui-lib/build evidence/demo
mkdir -p evidence/tf
python3 zeal-ui-lib/tests/preview/sprite_save_probe.py references/zeal-sprite-editor references/zeal-font-editor evidence/tf
```

The sprite slice uses the archive for text, frames, buttons and dialog
chrome while keeping app input, document and remaining render code intact.
This is not a full conversion or complete parity matrix. On this SDK the
SDCC linker expects the archive to be specified with explicit `-k` and
`-l` before the IHX output name; a bare archive argument there fails.
