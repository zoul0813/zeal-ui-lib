# Clean suite build

## Software Collection setup

Install Zeal OS and the VideoBoard SDK in stock ZDE. Check
[`collection.yml` in the Software Collection](https://tmaster.local:13443/retro-lab/Zeal-Software-Collection/src/collection.yml)
for the `zui` entry and compare its SDK revision with the editor's `UI-PIN`.

If the default catalog does not have the matching entry, use the LAN review
catalog in disposable ZDE state. Check out the Collection at
`f50cd6425411af175fac5bab7bcdee8f61e87899` and copy `collection.yml` into the
ZDE user-state directory where `deps.env` lives. Skip `zde update` while using
this catalog because it fetches the public catalog. The installer needs access
to the library URL in the selected catalog.

```sh
zde --no-tty deps install zui
zde --no-tty exec sh -ec 'test -s "$ZUI_PATH/cmake/zui-config.cmake" && test -s "$ZUI_PATH/lib/zeal_ui_suite.lib"'
```

ZDE automatically exports `ZUI_PATH`. All editors discover the SDK with
`zos_use(zui)` and `find_package(ZUI CONFIG REQUIRED COMPONENTS SuiteTheme)`.
There is no source copy or configure-time dependency fetch. Custom-theme
consumers use the core alone (see [guide](guide.md#build-and-link)).

## Build and package

For an individual editor, run `zde --no-tty cmake` in its clean checkout.
To build the complete suite, use fresh sibling checkouts `library`, `sprite`,
`tilemap` and `font`. Use the editors' default branches and check out the
library at the SDK revision named in the catalog and all three `UI-PIN`
files. From the parent workspace, with ZUI already installed as above:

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
