# Clean suite build

Use fresh sibling checkouts `library`, `sprite`, `tilemap`, `font` at the exact review heads recorded with the delivery. All three `UI-PIN` files must match the library checkout. Run the following from their parent, a disposable workspace mounted at `/src` by stock ZDE. The builder installs ZUI once to `library/sdk-build/sdk` and sets `ZUI_PATH` inside the container. It never copies the library into a consumer or fetches sources at configure/build time.

```sh
sh library/tools/build-suite.sh library sprite tilemap font
(cd library && sh tests/host.sh)
python3 library/tests/package_suite.py build suite.zip sprite tilemap font library evidence
python3 library/tests/package_suite.py check suite.zip sprite tilemap font library evidence
```

The build script compiles the standalone examples as external SDK consumers. `sprite/bin`, `tilemap/bin`, `font/bin` and `library/build` hold binaries and matching maps. The package checker runs the TF-root ZIP with private media and does not flash anything.

For an already provisioned SDK, build each editor with stock `zde --no-tty cmake`; ZDE must supply `ZUI_PATH` inside the build environment. The ZUI install contains `cmake/`, `include/` and `lib/`. The `zui_sdk` target creates this layout at `<build>/sdk`; `cmake --install <build> --prefix <path>` can also install it elsewhere. All editors request the optional suite component so that the same theme is selected explicitly. Custom-theme projects can use the core alone (see [guide](guide.md)). Record the SDCC version and installed Zeal OS/VideoBoard SDK revisions for reproducibility.
