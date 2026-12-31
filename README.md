# Zeal UI library

A small, renderer-agnostic C UI library for Zeal bitmap applications. The application owns the display mode, pixel memory, palette, MMU banking, input, document model and persistence. The library draws widgets into a caller-supplied target through renderer callbacks; it does not configure or own VideoBoard hardware.

The core archive is independent of the optional Zeal editor-suite theme. You choose and pass a `zui_theme` explicitly—there is no implicit global theme.

## Contents

- [`include/zeal_ui.h`](include/zeal_ui.h): public core API, theme/font/layout and renderer structures.
- [`include/zeal_ui_suite.h`](include/zeal_ui_suite.h): opt-in suite theme declaration.
- [Dialog forms](docs/forms.md) covers Open and Save path dialogs, text, checkboxes, radio choices, and select lists.
- [`docs/guide.md`](docs/guide.md): integration, rendering contract and application responsibilities.
- [`docs/screenshots.md`](docs/screenshots.md): native preview screenshots and provenance.
- [`examples/`](examples/): standalone native demo; its colors and font are custom demo styling, not the suite preset.

## Install and use

In ZDE with the Zeal OS SDK installed, use a Software Collection catalog that
contains ZUI and run `zde --no-tty deps install zui`. ZDE supplies `ZUI_PATH` to
builds. Configure your app with `zos_use(zui)` and `find_package(ZUI CONFIG REQUIRED)`,
then link `ZUI::Core`. Request the `SuiteTheme` component and link `ZUI::SuiteTheme`
only if using that preset. See the [integration guide](docs/guide.md#build-and-link)
and the [LAN review setup](docs/suite-build.md#software-collection-setup).

## Build from source (SDK maintainers)

`zde --no-tty cmake` at the library root builds the SDK archives. To stage the
SDK using the same target as the Collection installer:

```sh
zde --no-tty exec sh -ec 'cmake -S . -B build && cmake --build build --target zui_sdk'
sh tests/host.sh
```

The SDK is staged to `build/sdk`. The [standalone examples](examples/README.md)
are separate CMake consumers; copy their directory out and build against an
installed SDK plus the VideoBoard SDK.

## Quick start

Include `zeal_ui.h`, provide a complete theme, a renderer with `fill` and `write` callbacks, an opaque target pointer, and a row scratch buffer at least as wide as the selected viewport. `zui_init` returns nonzero only when all inputs are valid and the theme contains an exact width/height layout. The actual API example and renderer obligations are in the [integration guide](docs/guide.md#minimal-integration-example).

## Native preview

From a built example project, launch `build/zuidemo.bin` from ZShell. Press `M` to switch between the two supported bitmap viewports, `F10` to open the menu, `Enter` to open its dialog, `Esc` to dismiss, `R` to toggle a clipped edge marker, and `Q` to return to ZShell. `zuimin.bin` is a smaller custom-theme example. The preview sets its own palette and RGB565 colors; neither demo implicitly uses `zui_suite_theme`.

See the [native screenshots](docs/screenshots.md) for workspace/buttons, menu, dialog and palette-marker captures with their provenance.

[Build the complete editor suite from clean checkouts](docs/suite-build.md).

## License

[Apache License 2.0](LICENSE).
