# Native screenshots

These are native Zeal emulator captures from the `zuidemo` application built from the LAB-84 engineering evidence archive. The selected mode-2 captures are 320×240 emulator frames: the active bitmap viewport is 256×240, with the remainder of the frame showing the monitor border. They show the demo's local custom theme, not the optional suite preset. The demo's `F10`/`Enter`/`Esc` interaction sequence produced the workspace, menu and dialog states; `R` toggled the clipped marker.

The original RGB PPMs were recorded under `results/demo/` in the LAB-84 native capture archive. To reproduce them, build the demo with ZDE and run the [native capture script](../tests/preview/demo_frames.py) against an unmodified `zoul0813/zeal-sprite-editor` checkout at `a4e0008f5305c0b75b4d9faf1f4bdec25a7b7eab`, using the pinned Zeal OS ROM (`ZEAL_OS_ROM`) and `zeal-headless` 2.0.0-rc2:

```sh
python3 tests/preview/demo_frames.py /path/to/unmodified-sprite-editor build captures
```

These PNGs are lossless conversions of those frames. Archive SHA-256: `391da75c8decc027a48cc3b838f833dd19bae6cfcf8adfc5ba1ae996c4902ae3`. The evidence log reports both mode 2 and mode 3 native captures with exact border, menu/dialog distinction, dismissal and marker restoration checks. Screenshots are illustrative UI states, not physical-hardware photographs.

## Workspace and buttons

![Native mode-2 demo workspace with top heading, framed central work area, side panel, lower swatches, status strip and an active button/menu item.](images/workspace-buttons.png)

Source frame: `results/demo/mode2-workspace.ppm`.

## Menu

![Native mode-2 demo with the dropdown menu open over the workspace.](images/menu.png)

Source frame: `results/demo/mode2-menu.ppm`.

## Dialog

![Native mode-2 demo with a centered dialog open over the workspace.](images/dialog.png)

Source frame: `results/demo/mode2-dialog.ppm`.

## Palette swatches and clipped edge marker

![Native mode-2 demo workspace showing the row of palette-role swatches and the clipped warning-color marker at the bottom-right edge.](images/palette-cursor.png)

Source frame: `results/demo/mode2-marker.ppm`.
