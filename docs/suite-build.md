# Clean suite build

## Software Collection setup

Install Zeal OS and the VideoBoard SDK in stock ZDE. The `zui` entry in
[`collection.yml` in the Software Collection](https://tmaster.local:13443/retro-lab/Zeal-Software-Collection/src/collection.yml)
specifies which ZUI SDK revision ZDE installs.

If the default catalog lacks a `zui` entry, use the LAN Collection branch
`feature/LAB-84-zui-catalog`. Copy its
`collection.yml` into the ZDE user-state directory where `deps.env` lives.
Skip `zde update` while using this catalog because it fetches the public
catalog. The installer needs access to the library URL in the selected catalog.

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

Use a private SDK build while editing the library and consumers together. Run
this from the directory that contains the four checkouts. The SDK install
stays in the library's build directory.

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
To build the complete suite, use fresh sibling checkouts `library`, `sprite`,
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
