# Zeal UI library

The Zeal editor suite uses the sprite editor as its visual reference. Sprite
conversion must preserve native RGB pixels; font and tilemap may adopt the
shared look without altering controls, formats or capacity. See the approved
LAB-84 plan (revision 3).

The caller supplies the renderer (including VRAM mapping and stride), a
scanline buffer and a read-only theme. A missing theme or viewport variant
is an error. The core does not own VideoBoard or MMU state. The optional suite preset is a separate `zeal_ui_suite.lib` archive. Every
consumer explicitly passes a theme to `zui_init`, including the three editors. Native
layout targets are 256×240 mode 2 and 320×200 mode 3.

Run
`sh tests/host.sh` for the renderer-contract check on a C99 host. Native
verification uses `zde --no-tty cmake` and the stock SDCC SDK.

### Initial native preview checkpoint (use commit `5da9f9b`)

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

### Initial native companion previews (use commit `a13907e`)

Generate disposable native slices from the pinned references. These use the
same sprite bitmap lettering, RGB565 roles, buttons and modal frames. They
retain the original map/glyph rendering, fields and controls. The tilemap
retains its full 16-column workspace, and the font retains both grid sizes.
This is not the full conversion (app-owned labels, geometry, selection and
file operations remain; the suite theme is still duplicated in the preview
adapters, not yet pinned as a separate archive).

```sh
for app in tilemap font; do
  python3 zeal-ui-lib/tests/preview/companion_slice.py "$app" references/zeal-sprite-editor \
    "references/zeal-$app-editor" "$app-preview-ui"
  (cd "$app-preview-ui" && zde --no-tty cmake)
done
for kind in tilemap font font-game; do
  case "$kind" in tilemap) app=tilemap;; *) app=font;; esac
  python3 zeal-ui-lib/tests/preview/companion_frames.py "$kind" "$app-preview-ui" \
    references/zeal-sprite-editor/examples "evidence/$kind"
done
```

The mode-3 scenarios use the rocket tileset on private writable TF, the
current 8×12 VRAM font, and the 4bpp 16×16 starter font. They assert native
320×240 decodes, top and bottom borders, menu/dialog footprints and exact
workspace restoration after Esc. A native stable poll is required before
reading user symbols after frame capture: the emulator can stop at a frame
boundary with a VRAM window mapped over a user page.


### Integration and verification

- Include `zeal_ui.h`. Supply viewport variants, color indices/RGB565 values,
  a bitmap font, and a renderer with `fill` and `write` spans. The application
  owns bitmap mode, stride, palette uploads and banking. Use the renderer's
  optional `frame` only for an in-bounds fast path with identical output.
- Pass a caller-owned row buffer of at least `width` bytes. Calls are
  synchronous, not re-entrant. Cursor calls use a caller-owned 64-byte save
  block plus the idle row buffer; hide at the original position before any
  covered content changes. Theme glyphs may be column-packed (LSB at top)
  or row-packed (LSB at right). The underlying text function clips to the
  active viewport, not the monitor border.
- In an embedded CMake consumer specify `-k …/zui -l zeal_ui.lib` before the
  IHX output name with SDCC. Apps opting into the suite include
  `zeal_ui_suite.h`, also specify `-l zeal_ui_suite.lib`, and initialize with
  `&zui_suite_theme`. Set `LINK_DEPENDS` on both actual archives to relink
  on changes. The core and the demos never pull the preset implicitly.
- `zuimin.bin` is the minimal native custom-theme case; `zuidemo.bin` adds
  dropdown, dialog, swatches and the shared clipped cursor. `R` shows/hides
  the pointer at the right/bottom edge. Both select bitmap mode with `M`.
- The sprite conversion uses the pinned sprite baseline and a local patch;
  never push it to the personal reference repository. The original
  `tests/preview/sprite_frames.py`, plus `sprite_matrix.py` and
  `sprite_timing.py` in the same directory, take the baseline tree and the
  built converted tree. The matrix checks RGB only; document bytes are
  checked by the separate TF workflows.
