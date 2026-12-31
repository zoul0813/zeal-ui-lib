# Build a UI with ZUI

![The suite-themed ZUI demo with buttons, a path field, a meter, and palette swatches](images/workspace-buttons.png)

This guide uses [the native examples](../examples/README.md). `zuidemo.bin`
uses the same theme as the editors. `zuimin.bin` shows how to supply your own
colors and layout. Run either from ZShell to see how the code appears on screen.

ZUI draws into a target you provide. Your app sets the video mode, uploads the
palette, reads input and decides what a button or menu item does. A renderer
bridges ZUI to your target. Its `fill` callback writes a solid rectangle and
its `write` callback writes one row of indexed pixels. The callbacks handle
the target's stride and any VRAM banking. The optional `frame` callback can
accelerate an in-bounds frame with the same pixels as the fill-based rendering.

## Build and link

With [Zeal Development Environment (ZDE)](https://github.com/zoul0813/zeal-dev-environment)
installed, install the SDKs from the Software Collection:

```sh
zde deps install zos zvb zui
```

ZDE exports the installed SDK root as `ZUI_PATH`. See [suite build commands](suite-build.md) for the editor apps.

After initializing the Zeal OS CMake toolchain, link the core and the
suite-theme component used in the first example:

```cmake
zos_use(zui)
find_package(ZUI CONFIG REQUIRED COMPONENTS SuiteTheme)
target_link_libraries(my_app PRIVATE ZUI::Core ZUI::SuiteTheme)
```

For your own theme, use `find_package(ZUI CONFIG REQUIRED)` and link only
`ZUI::Core`, as the [zuimin project](../examples/zuimin/) does.

## Draw your first controls

Start with the [renderer in zuimin](../examples/zuimin/main.c). Its `span`
callback writes one row of pixels to the VideoBoard, and `fill` uses it to
draw each row of a solid rectangle. The renderer passes `target` to both
callbacks. This example uses `0` because the callbacks write to the same
framebuffer.

```c
/* The complete example defines fill and span above this initializer. */
static const zui_renderer renderer = {fill, span, 0};
```

Give `zui_init` a theme, the renderer, the active bitmap dimensions, and a
scratch row at least as wide as the viewport. Keep the context, renderer,
and buffer alive while drawing.

```c
#include <zeal_ui_suite.h>

static zui ui;
static uint8_t row[320];
zui_rect panel = {24, 12, 160, 160};
zui_rect active = {36, 42, 64, 13};

if (!zui_init(&ui, &zui_suite_theme, &renderer, 0, 320, 200, row, sizeof row))
    return 1;

const uint8_t *color = ui.theme->index;
zui_fill(&ui, panel, color[ZUI_PANEL]);
zui_frame(&ui, panel, color[ZUI_EDGE]);
zui_button(&ui, active, "ACTIVE", 1);
```

Select 320×200 bitmap mode and upload the theme palette before drawing.
`zui_init` checks the layout and initializes the context. Mode selection
and palette uploads belong to the app. The final argument to `zui_button`
selects the highlighted style.
To make the button actionable, use `zui_hit(active, x, y)` on a click and
run your command when it returns true.

## Make a custom theme

![The core-only minimal example with its own palette, centered panel, and two button states](images/custom-theme.png)

`zuimin.bin` uses the same rendering approach and a different `zui_theme`. Start
with its [theme definition](../examples/zuimin/main.c), adjust `rgb565`, and
rebuild. `ZUI_FONT5X7` initializes the font field from the 5×7 asset in
`ZUI::Core`. Use it with your own palette and layouts, or supply your own
glyph data and font metrics. Referencing the built-in font does not link
the suite theme.

A `zui_theme` is read-only for the duration of use. It contains:

- `index[ZUI_ROLES]`: indexed-pixel values for background, panel, edge, white, accent and warning roles.
- `rgb565[ZUI_ROLES]`: corresponding RGB565 values for an application that chooses to upload or otherwise use them. The library itself does not upload a palette.
- `font`: glyph data and character range, fallback, glyph width/height, advance and packing orientation. Column-packed glyphs use `ZUI_FONT_COLUMNS` (least significant bit at top); row-packed glyphs use `ZUI_FONT_ROWS` (least significant bit at right). Font height is at most 8; row-packed width is at most 8.
- `layouts` and `layout_count`: exact viewport-specific geometry. `zui_init` selects by exact width and height; it does not scale or synthesize layouts.

The renderer must provide both `fill` and `write`; `frame` is optional. `target` is passed through unchanged to callbacks. The caller retains ownership of the target, renderer, theme and row buffer for every drawing call. Supply a scratch row with at least `width` bytes. Initialization rejects a missing theme/layout, renderer callback, row buffer, invalid font or a buffer smaller than the selected width. It also rejects dimensions above 320×240 and any viewport without an exact theme layout.

## Viewport, stride and bitmap modes

The suite demo supports 256×240 in mode 2 and 320×200 in mode 3. Pass the
active bitmap size to `zui_init`. The emulator's 320×240 captures also
include the monitor border where the viewport is smaller.

The library doesn't know physical row stride, pixel-memory base, bank/page boundaries or border storage. The app's renderer must map `(x,y)` with its actual stride and write across any bank/page boundary safely. In the preview, stride is 256 in mode 2 and 320 in mode 3. `zui_init` receives the active width/height and uses them to select a layout; it does not accept or calculate stride. The caller must update mode, stride, palette, target/banking setup and context when switching modes. Do not assume a 256-wide viewport is stored at a 320-byte stride or vice versa.

Text and widget clipping is against the active viewport; the library does not paint the monitor border. The application initializes border state and display palette as required by its selected mode.

## Add a dropdown

![The Demo dropdown with Edit Path, Switch Mode, and Options](images/menu.png)

The [demo](../examples/zuidemo/main.c) draws these rows with `zui_menu_rect`
and `zui_menu_row` from `zeal_ui.h`. Its `paint_overlay` function computes
the first row and draws the labels and shortcuts:

```c
zui_rect menu;
zui_menu_rect(&ui, &menu, 4, 116, 0, 1);
zui_menu_row(&ui, menu, "EDIT PATH", "", 0, selected == 0);
menu.y += ZUI_MENU_ROW_HEIGHT;
zui_menu_row(&ui, menu, "SWITCH MODE", "M", 0, selected == 1);
```

For an editor with multiple tabs, include `zeal_ui.h`, request `Dropdown`
in `find_package`, and link `ZUI::Core`. The shared dropdown helpers manage selection and hit
testing for you.

Declare the tabs and their item ranges in a `zui_dropdown_bar`. The item callback supplies a label, a command ID from 0 to 253, and optional shortcut and checked state. Call `zui_dropdown_tabs` when painting the workspace and `zui_dropdown_open` to open a tab. Keep one `zui_dropdown` per open menu.

Pass navigation events to `zui_dropdown_key` and pointer clicks to `zui_dropdown_click`. The library fits the dropdown to the viewport, wraps tab and row navigation, and repaints the old and new highlighted rows. Handle returned command IDs in the app. `ZUI_MENU_OPEN` keeps the menu active and `ZUI_MENU_CLOSED` dismisses it. The restore callback receives the exposed workspace rectangle on tab switch or close. Render the underlying document from current state within that area.

## Connect the mouse

On ZealOS, include `zeal_ui_mouse.h` and link `ZUI::Core` for the shared `#MOUS` adapter. Supply a cursor transfer callback for the same framebuffer as the renderer. Poll for movement and button changes in the app input loop. Hide the cursor before keyboard-triggered drawing and show it after handling mouse input. Keyboard input remains available when the device is missing.

## Open a form

![The Tileset Options form in the suite demo](images/options-form.png)

Once a menu item can run a command, give it a form to open. The
[forms guide](forms.md) shows the field descriptors and input loop behind
the screenshot. The [full example source](../examples/zuidemo/main.c) also shows
mode switching, palette restoration, and VRAM page handling.
