# Integration guide

## What the library does—and does not do

The core provides clipped drawing and reusable controls: fill/frame, bitmap-font labels, fixed-width decimal text, buttons, dialogs, swatches, fields, meters, headings, selections, status, hit testing and a clipped 8×8 cursor helper. It does not own a VideoBoard, set bitmap mode, upload a palette, handle keyboard/mouse input, manage the MMU or VRAM pages, load/save project files, or define editor workflows. Those remain application responsibilities.

The application supplies a `zui_renderer`, opaque target pointer, complete `zui_theme`, and caller-owned scratch row. Renderer `fill` draws a solid-color rectangle; `write` writes a horizontal sequence of indexed pixels. Both must honor the target's addressing and stride and provide any required VRAM banking. The optional `frame` callback is only a fast path for in-bounds frames with output identical to the fill-based behavior; clipping uses fill operations. Callbacks run synchronously, and a context must not be used concurrently or re-entrantly.

## Build and link

At the root of this repository, with the stock Zeal OS SDCC toolchain and VideoBoard SDK available:

```sh
zde --no-tty cmake
```

The root `CMakeLists.txt` builds two static archives, `zeal_ui` from the core sources and `zeal_ui_suite` from the optional preset. When configured as the top-level project it also finds `zvb_gfx` and builds `zuidemo` and `zuimin` native programs. When embedded (`add_subdirectory`), it uses the consumer's configured toolchain and does not add the standalone preview targets.

In an SDCC application, include the library headers and link `zeal_ui.lib`. The actual project preview links using `-k <build-directory> -l zeal_ui.lib` before the IHX output name; a bare archive argument is not interchangeable with this order on the documented SDK/linker. Set a link dependency on the archive so edits trigger relinking. For example, in the consumer's CMake configuration after adding this repository as `zui`:

```cmake
add_subdirectory(zui)
add_dependencies(my_app zeal_ui)
target_include_directories(my_app PRIVATE zui/include)
set(zui_archive_dir "${CMAKE_CURRENT_BINARY_DIR}/zui")
target_link_libraries(my_app PRIVATE "-k ${zui_archive_dir}" "-l zeal_ui.lib")
set_property(TARGET my_app APPEND PROPERTY LINK_DEPENDS
             "${zui_archive_dir}/zeal_ui.lib")
```

For a non-CMake SDCC link command, follow the repository's demonstrated explicit search path and archive options (`-k …/zui/build -l zeal_ui.lib`) before the IHX output name. Exact command-line details can vary with the consuming project's ZDE toolchain setup; verify the final map and output for that application.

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

The suite preset is a separate static archive (`zeal_ui_suite.lib`) and header (`zeal_ui_suite.h`). An application opts in by including the suite header, linking both archives, and passing `&zui_suite_theme` to `zui_init`:

```c
#include "zeal_ui_suite.h"
/* link zeal_ui.lib and zeal_ui_suite.lib */
zui_init(&ui, &zui_suite_theme, &renderer, target,
         width, height, row, sizeof row);
```

The core and native demos do not select the suite preset implicitly. The standalone demo’s theme and RGB565 colors in `preview/main.c` are custom demonstration styling, not evidence of the preset’s appearance. The preset and demo theme are distinct objects; only explicitly passing `zui_suite_theme` opts into suite styling.

## Minimal integration example

This example follows the actual public structures and `zui_init`/`zui_fill` signatures. The callbacks here are placeholders for application code that must implement real target storage, stride and banking; they are not a complete VideoBoard driver.

```c
#include <stdint.h>
#include "zeal_ui.h"

static uint8_t row[256];
static const uint8_t glyphs[] = { 0x1f, 0x11, 0x0e }; /* three columns */
static const zui_layout layouts[] = {
    {256, 240,
     {0,0,256,11}, {24,12,160,160}, {0,12,24,160}, {184,12,72,160},
     {0,172,256,60}, {0,232,256,8}, {16,38,224,154}}
};
static const zui_theme theme = {
    {249,250,251,252,253,254},
    {0x0843,0x3a28,0x858e,0xffff,0xff00,0xf880},
    {glyphs, 'A','A','A', 3,5,5, ZUI_FONT_COLUMNS},
    layouts, 1
};
static void app_fill(void *target, uint16_t x, uint16_t y,
                     uint16_t w, uint16_t h, uint8_t color) {
    /* Application: clip/check and fill using its target, stride and banking. */
}
static void app_write(void *target, uint16_t x, uint16_t y,
                      const uint8_t *pixels, uint16_t count) {
    /* Application: write indexed pixels using its target, stride and banking. */
}
static const zui_renderer renderer = { app_fill, app_write, 0 };

int draw_workspace(void *target) {
    zui ui;
    if (!zui_init(&ui, &theme, &renderer, target,
                  256, 240, row, sizeof row)) return 0;
    zui_fill(&ui, (zui_rect){0, 0, 256, 240}, theme.index[ZUI_BG]);
    zui_button(&ui, (zui_rect){4, 11, 76, 24}, "A", 1);
    return 1;
}
```

In production, make the theme's font character range and glyph bytes cover all labels being drawn, and write callbacks so UI clipping and target limits agree. Use the `zui_pointer8` API only when the app can store and restore the covered pixels with its own target/banking operations. The caller manages visibility, hides at the same coordinates before changing covered content, and supplies the required save block and callback.

## Native demo

The CMake standalone build produces `zuidemo.bin` and `zuimin.bin`. The demo owns mode selection, renderer banking/stride, palette setup/restoration, keyboard input and ZShell return. `M` switches modes, `F10` opens the menu, `Enter` opens its dialog, `Esc` dismisses, `R` toggles the edge marker and `Q` returns. The minimal demo excludes the optional interactive widgets and cursor. Neither demo links or initializes the suite preset; both define a local custom theme in `preview/main.c`.
