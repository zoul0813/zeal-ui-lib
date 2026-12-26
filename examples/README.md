# Standalone Zeal UI examples

Copy this entire directory to a new location. It is a complete Zeal OS CMake
project; it does not need the ZUI checkout, its internal headers or its theme
archive. `glyph5x7.inc` is local demo font data, included so the project can be
copied as-is. Install Zeal OS and the VideoBoard SDK in ZDE, then install `zui`
from the Software Collection:

```sh
zde --no-tty deps install zui
zde --no-tty cmake
```

The first command requires a catalog that contains `zui` (for LAB review, use
the Retro Lab candidate catalog). The project calls `zos_use(zui)` and links
`ZUI::Core` from the installed SDK. A core-only SDK works as well. The outputs
are `build/zuimin.bin` and `build/zuidemo.bin` with matching linker maps. The
minimal example draws a label and button; the full example also exercises a
menu, field, dialog, swatches and cursor. Run from ZShell. Press `M` to switch
bitmap mode, `F10` to open the full demo menu, `Esc` to cancel, `R` to toggle
the cursor in the full demo, and `Q` to exit.
