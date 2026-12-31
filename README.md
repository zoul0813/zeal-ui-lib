# Zeal UI Library

Draw buttons, menus, dialogs, and other controls in bitmap apps for the Zeal
8-bit Computer. Use the editor-suite theme or make your own theme with the
core's reusable 5×7 font.

![Zeal UI suite theme demo showing buttons, a path field, a meter, and palette swatches](docs/images/workspace-buttons.png)

## Install

With [Zeal Development Environment (ZDE)](https://github.com/zoul0813/zeal-dev-environment)
installed, install ZUI from the Software Collection:

```sh
zde deps install zui
```

## Try the examples

Build either [standalone project](examples/README.md) and run it on your Zeal.
`zuidemo.bin` explores the suite theme, menus, and forms. `zuimin.bin` draws
the same button widget with a custom palette and layout.

## Use ZUI in your app

Start with [drawing your first controls](docs/guide.md#draw-your-first-controls).
The guide explains how to link the SDK, supply a renderer, and use the theme.
See the [forms guide](docs/forms.md) for a path field and an options dialog
with runnable examples, or browse the [native screenshots](docs/screenshots.md).

The app sets the video mode, uploads the palette, and handles input. Pass
a target pointer if your renderer needs one, or `0` if it does not.

[Build the Zeal editors](docs/suite-build.md) for examples of apps using ZUI
as an installed dependency.

## Build the SDK

For work on the library itself, build and stage the SDK from the repository root:

```sh
zde exec sh -ec 'cmake -S . -B build && cmake --build build --target zui_sdk'
sh tests/host.sh
```

The staged SDK is in `build/sdk`. Configure with
`-DZUI_BUILD_SUITE_THEME=OFF` when you only need the core library. The
[zuimin project](examples/zuimin/) builds against a core-only SDK.

## License

[Apache License 2.0](LICENSE).
