# Clean suite build

## Software Collection setup

Install Zeal OS and the VideoBoard SDK in ZDE. If your Software Collection
provides `zui`, its catalog specifies which SDK revision ZDE installs. If your
catalog does not provide `zui`, [build the SDK from a GitHub checkout](#build-coordinated-changes-from-sibling-checkouts).

If your catalog provides `zui`, install and check the SDK with:

```sh
zde --no-tty deps install zui
zde --no-tty exec sh -ec 'test -s "$ZUI_PATH/cmake/zui-config.cmake" && test -s "$ZUI_PATH/lib/zeal_ui_suite.lib"'
```

ZDE automatically exports `ZUI_PATH`. The sprite, tilemap, and font editors
discover the SDK with `zos_use(zui)` and
`find_package(ZUI CONFIG REQUIRED COMPONENTS SuiteTheme Dropdown Forms)`.
There is no source copy or configure-time dependency fetch. Custom-theme
consumers use the core alone (see [guide](guide.md#build-and-link)).

## Build and package

### Build coordinated changes from sibling checkouts

Clone [Zeal UI Library](https://github.com/zoul0813/zeal-ui-lib) and the editors
you want to build as sibling directories. The SDK install stays in the
library's build directory.

- [Sprite Editor](https://github.com/zoul0813/zeal-sprite-editor)
- [Tilemap Editor](https://github.com/zoul0813/zeal-tilemap-editor)
- [Font Editor](https://github.com/zoul0813/zeal-font-editor)
- [Sound Editor](https://github.com/zoul0813/zeal-sound-editor)

Run this from the parent directory and adjust the loop to match your
checkouts. For Sound Editor, install the dependencies listed in its README
and add `zeal-sound-editor` to the loop.

```sh
zde --no-tty exec sh -ec '
    cmake -S zeal-ui-lib -B zeal-ui-lib/build/native
    cmake --build zeal-ui-lib/build/native --target zui_sdk
    export ZUI_PATH="$PWD/zeal-ui-lib/build/native/sdk"
    for app in zeal-sprite-editor zeal-tilemap-editor zeal-font-editor; do
        cmake -S "$app" -B "$app/build"
        cmake --build "$app/build"
    done
'
```

The editors require the `SuiteTheme`, `Dropdown`, and `Forms` SDK components.
Update the Collection entry when releasing a new SDK.

### Build a published revision

For an individual editor, run `zde --no-tty cmake` in its clean checkout.
To build the graphics editor ZIP, use fresh sibling checkouts `library`, `sprite`,
`tilemap` and `font`. The helper uses the installed SDK for all four
checkouts and takes the standalone example sources from `library/examples/`.
From the parent workspace, with ZUI already installed as above:

```sh
sh library/tools/build-suite.sh library sprite tilemap font
(cd library && sh tests/host.sh)
python3 library/tests/package_suite.py build suite.zip sprite tilemap font library evidence
python3 library/tests/package_suite.py check suite.zip sprite tilemap font library evidence
```

The helper builds the examples as installed-SDK consumers. For standalone
use, copy `library/examples/` to a workspace without the ZUI checkout and
run `zde --no-tty cmake` there. The suite helper places demo binaries/maps in
`library/build/` for packaging; editor binaries are in their `bin/` directories.
The package checker runs the TF-root ZIP with private media and does not flash
anything. Record the SDCC version and installed SDK revisions for reproducibility.
Build and distribute Sound Editor separately using its README.
