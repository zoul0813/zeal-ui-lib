# Clean suite build

## Software Collection setup

Install Zeal OS and the VideoBoard SDK in stock ZDE. Use `zde --no-tty deps install zui` with a catalog that includes the matching SDK. The
unpublished review entry is in
[`retro-lab/Zeal-Software-Collection`](https://tmaster.local:13443/retro-lab/Zeal-Software-Collection/src/branch/feature/LAB-84-zui-catalog).
For review, use disposable ZDE state. From a Collection clone checked out at
the **exact review revision in the delivery record**, copy `collection.yml`
into that installation's user-state directory (where ZDE keeps `deps.env`).
Do not run `zde update` afterwards: it fetches the public catalog instead.
The installer must be able to fetch the catalog's pinned library URL.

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
`tilemap` and `font` at the exact delivery heads. Match the catalog's SDK pin,
the checked-out library revision and all three `UI-PIN` files. From the parent
workspace, with ZUI already installed as above:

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
