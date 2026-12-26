# Clean suite build

Use fresh sibling checkouts `library`, `sprite`, `tilemap`, `font` at the exact review heads recorded with the suite delivery. Do not use `main` or a floating dependency. All three `UI-PIN` values must match the library checkout. Install nothing in the build: the standard worker ZDE mounts the project at `/src` and supplies SDCC, Zeal OS startup/syscalls and the VideoBoard SDK. Record `sdcc --version` and the installed SDK `.paperclip-revision` files from ZDE for a reproducible run.

```sh
cd library
sh tools/build-suite.sh ../sprite ../tilemap ../font
sh tests/host.sh
cd ..
python3 library/tests/package_suite.py build suite.zip sprite tilemap font library evidence
python3 library/tests/package_suite.py check suite.zip sprite tilemap font library evidence
```

The builder exports the pinned library into each editor's ignored `zui/` directory before calling ZDE. It refuses existing `zui/` copies instead of silently mixing revisions. The package checker uses the worker's stock Zeal ROM, private TF fixtures and `zeal-headless`; it does not flash anything. `sprite/bin`, `tilemap/bin`, `font/bin` and `library/build` hold the resulting binaries and matching maps.
