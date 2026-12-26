#!/bin/sh
# Run from the parent of four clean sibling Git checkouts, using their names.
set -eu
[ "$#" -eq 4 ] || { echo 'usage: LIB/tools/build-suite.sh LIB SPRITE TILEMAP FONT' >&2; exit 2; }
for name do
    case "$name" in ''|.|..|*/*) echo "Use sibling checkout names: $name" >&2; exit 2;; esac
    [ "$(realpath "$name")" = "$PWD/$name" ] || { echo "Use real checkouts: $name" >&2; exit 2; }
    [ -z "$(git -C "$name" status --porcelain --untracked-files=no)" ] || { echo "Tracked files changed: $name" >&2; exit 1; }
    [ ! -e "$name/build" ] && [ ! -e "$name/zui" ] || { echo "Use a fresh checkout: $name" >&2; exit 1; }
done
lib=$1; shift
rev=$(git -C "$lib" rev-parse HEAD)
for app do
    pin=$(cat "$app/UI-PIN")
    [ "$pin" = "$rev" ] || { echo "$app: expected library $pin, checked out $rev" >&2; exit 1; }
done
zde --no-tty exec sh -ec '
    cd /src
    lib=$1; shift
    cmake -S "$lib" -B "$lib/sdk-build" -DZUI_BUILD_EXAMPLES=OFF
    cmake --build "$lib/sdk-build" --target zui_sdk
    export ZUI_PATH="$PWD/$lib/sdk-build/sdk"
    for app do
        cmake -S "$app" -B "$app/build"
        cmake --build "$app/build" --parallel 3
    done
    mkdir "$lib/installed-examples"
    cp "$lib/tests/installed/CMakeLists.txt" "$lib/preview/main.c" "$lib/installed-examples/"
    cmake -S "$lib/installed-examples" -B "$lib/build"
    cmake --build "$lib/build" --parallel 2
' sh "$lib" "$@"
