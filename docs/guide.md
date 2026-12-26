# Integration guide

## What the library does—and does not do

The core provides clipped drawing and reusable controls: fill/frame, bitmap-font labels, fixed-width decimal text, buttons, dialogs, swatches, fields, meters, headings, selections, status, hit testing and a clipped 8×8 cursor helper. It does not own a VideoBoard, set bitmap mode, upload a palette, handle keyboard/mouse input, manage the MMU or VRAM pages, load/save project files, or define editor workflows. Those remain application responsibilities.

The application supplies a `zui_renderer`, opaque target pointer, complete `zui_theme`, and caller-owned scratch row. Renderer `fill` draws a solid-color rectangle; `write` writes a horizontal sequence of indexed pixels. Both must honor the target's addressing and stride and provide any required VRAM banking. The optional `frame` callback is only a fast path for in-bounds frames with output identical to the fill-based behavior; clipping uses fill operations. Callbacks run synchronously, and a context must not be used concurrently or re-entrantly.

## Build and link

At the root of this repository, with the stock Zeal OS SDCC toolchain and VideoBoard SDK available:

```sh
zde --no-tty cmake
```

Install the ZUI SDK once and set `ZUI_PATH` inside ZDE to the installed root.
After initializing the Zeal OS CMake toolchain, a custom-theme app uses:

```cmake
zos_use(zui)
find_package(ZUI CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE ZUI::Core)
```

To use the optional suite preset explicitly, request `COMPONENTS SuiteTheme`
in `find_package` and link `ZUI::SuiteTheme` in addition to `ZUI::Core`.
The SDK can be built without the preset (`-DZUI_BUILD_SUITE_THEME=OFF`);
requesting it from a core-only install fails during configure. ZUI's
standalone examples supply their own theme and work without the preset.
See [Clean suite build](suite-build.md) for pinned review-build commands.

For an embedded build, use the same CMake dependency and ordered SDCC `-k` / `-l` options as the actual [standalone targets](../CMakeLists.txt). The editor projects apply the same pattern to both archives under `${CMAKE_CURRENT_BINARY_DIR}/zui`; keep `LINK_DEPENDS` on both archives. Do not pass a bare archive in place of the search/link pair: the pinned linker can interpret it as the output name. Follow [the clean suite build](suite-build.md) for the exact source pins and workflow.

The host check compiles selected core routines with GCC and checks renderer-contract behavior:

```sh
sh tests/host.sh
```

## Theme and renderer

A `zui_theme` is read-only for the duration of use. It contains:

- `index[ZUI_ROLES]`: indexed-pixel values for background, panel, edge, white, accent and warning roles.
- `rgb565[ZUI_ROLES]`: corresponding RGB565 values for an application that chooses to upload or otherwise use them. The library itself does not upload a palette.
- `font`: glyph data and character range, fallback, glyph width/height, advance and packing orientation. Column-packed glyphs use `ZUI_FONT_COLUMNS` (least significant bit at top); row-packed glyphs use `ZUI_FONT_ROWS` (least significant bit at right). Font height is at most 8; row-packed width is at most 8.
- `layouts` and `layout_count`: exact viewport-specific geometry. `zui_init` selects by exact width and height; it does not scale or synthesize layouts.

The renderer must provide both `fill` and `write`; `frame` is optional. `target` is passed through unchanged to callbacks. The caller retains ownership of the target, renderer, theme and row buffer for every drawing call. Supply a scratch row with at least `width` bytes. Initialization rejects a missing theme/layout, renderer callback, row buffer, invalid font or a buffer smaller than the selected width. It also rejects dimensions above 320×240 and any viewport without an exact theme layout.

## Viewport, stride and bitmap modes

The checked native preview uses two layouts: bitmap mode 2 at 256×240 and bitmap mode 3 at 320×200. The mode-2 image is narrower than the emulator's 320-pixel capture; the native capture includes horizontal border. Mode 3 has a 320-pixel active width and a 200-pixel active height; the capture includes the remaining vertical border. Pass active viewport dimensions to `zui_init`, not the full monitor/capture dimensions.

The library doesn't know physical row stride, pixel-memory base, bank/page boundaries or border storage. The app's renderer must map `(x,y)` with its actual stride and write across any bank/page boundary safely. In the preview, stride is 256 in mode 2 and 320 in mode 3. `zui_init` receives the active width/height and uses them to select a layout; it does not accept or calculate stride. The caller must update mode, stride, palette, target/banking setup and context when switching modes. Do not assume a 256-wide viewport is stored at a 320-byte stride or vice versa.

Text and widget clipping is against the active viewport; the library does not paint the monitor border. The application initializes border state and display palette as required by its selected mode.

## Optional Zeal suite preset

The suite preset is a separate static archive (`zeal_ui_suite.lib`) and header (`zeal_ui_suite.h`). The editors include that header, link both archives, and pass `&zui_suite_theme` as the second argument to `zui_init`. Initialization selects a viewport layout but **does not** set the graphics mode or upload the preset palette. The core and native demos never select the preset implicitly.

## Working SDCC examples

Both examples are build targets from the same [complete source](../preview/main.c), not host-only snippets or placeholder callbacks. `zuimin` uses only core drawing, labels and a button; `zuidemo` adds a dropdown, field, dialog, swatches and a clipped cursor. The difference is controlled by `ZUI_MINIMAL` in CMake. Use the source and the matching `.map` files in `build/` to see what actually links.

1. Start with `span`, `fill` and `transfer`: the example computes an address using the active stride and splits spans that cross a 16 KiB boundary. The program restores the mapped page before leaving `transfer`.
2. Read `theme`, `layouts` and `set_mode`: the demo supplies its own colors and layouts, shares the standalone glyph data without linking the suite preset, and initializes a context for the selected mode. Keep the roles in the palette slots listed in `theme.index`.
3. Read `paint` and `paint_dialog`: `zui_menu_rect` computes the same row geometry that can be used for redraw or hit tests; `zui_menu_row` owns the highlight and optional shortcut/check label. The app owns the current selection. Use `zui_field_title` and `zui_field` together to indicate focus. Draw dialog actions with `zui_button`; the app owns their meanings and key bindings.
4. Read `main` and `edge_pointer`: edit a draft string and commit it only on Enter. On cancel, the committed value is unchanged. A cursor must be hidden at the same coordinates before repainting or moving. Restore display, palette and keyboard state before returning to ZShell.

## Native demo

The CMake standalone build produces `zuidemo.bin` and `zuimin.bin`. The demo owns mode selection, renderer banking/stride, palette setup/restoration, keyboard input and ZShell return. `M` switches modes, `F10` opens the menu, Up/Down selects an item, Enter activates it, and Esc cancels. In Edit Path, type a short path, use Backspace to edit and Enter to keep the demo value in memory; it never writes files. `R` toggles the clipped cursor outside the field and `Q` returns to ZShell. The minimal demo excludes the optional interactive widgets and cursor. Neither demo links or initializes the suite preset; both define a local custom theme in `preview/main.c`.
