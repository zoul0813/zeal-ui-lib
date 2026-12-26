# Zeal UI library

A small, renderer-agnostic C UI library for Zeal bitmap applications. The application owns the display mode, pixel memory, palette, MMU banking, input, document model and persistence. The library draws widgets into a caller-supplied target through renderer callbacks; it does not configure or own VideoBoard hardware.

The core archive is independent of the optional Zeal editor-suite theme. You choose and pass a `zui_theme` explicitly—there is no implicit global theme.

## Contents

- [`include/zeal_ui.h`](include/zeal_ui.h): public core API, theme/font/layout and renderer structures.
- [`include/zeal_ui_suite.h`](include/zeal_ui_suite.h): opt-in suite theme declaration.
- [`docs/guide.md`](docs/guide.md): integration, rendering contract and application responsibilities.
- [`docs/screenshots.md`](docs/screenshots.md): native preview screenshots and provenance.
- [`preview/main.c`](preview/main.c): standalone native demo; its colors and font are custom demo styling, not the suite preset.

## Build

From a clean Zeal Development Environment (ZDE) shell with the Zeal OS and VideoBoard SDKs installed and `ZOS_PATH`/`ZVB_SDK_PATH` configured:

```sh
zde --no-tty cmake
```

At the project root this configures `build/`, builds the `zeal_ui` and `zeal_ui_suite` static archives, and (for a standalone build) the native `zuidemo.bin` and `zuimin.bin` applications. A consumer should add this project as a CMake subdirectory or otherwise build its static library using the same configured SDCC toolchain; see [Build and link](docs/guide.md#build-and-link).

The host renderer contract test is independent of ZDE:

```sh
sh tests/host.sh
```

## Quick start

Include `zeal_ui.h`, provide a complete theme, a renderer with `fill` and `write` callbacks, an opaque target pointer, and a row scratch buffer at least as wide as the selected viewport. `zui_init` returns nonzero only when all inputs are valid and the theme contains an exact width/height layout. The actual API example and renderer obligations are in the [integration guide](docs/guide.md#minimal-integration-example).

## Native preview

Launch `build/zuidemo.bin` from ZShell. Press `M` to switch between the two supported bitmap viewports, `F10` to open the menu, `Enter` to open its dialog, `Esc` to dismiss, `R` to toggle a clipped edge marker, and `Q` to return to ZShell. `zuimin.bin` is a smaller custom-theme example. The preview sets its own palette and RGB565 colors; neither demo implicitly uses `zui_suite_theme`.

See the [native screenshots](docs/screenshots.md) for workspace/buttons, menu, dialog and palette-marker captures with their provenance.

[Build the complete editor suite from clean checkouts](docs/suite-build.md).
