#!/bin/sh
# Run from a fresh library checkout with the three editor checkout paths.
set -eu
[ "$#" -eq 3 ] || { echo 'usage: tools/build-suite.sh SPRITE TILEMAP FONT' >&2; exit 2; }
lib=$(git rev-parse --show-toplevel)
rev=$(git rev-parse HEAD)
for app do
    pin=$(cat "$app/UI-PIN")
    [ "$pin" = "$rev" ] || { echo "$app: expected library $pin, checked out $rev" >&2; exit 1; }
    [ ! -e "$app/zui" ] || { echo "$app/zui already exists; use a fresh checkout" >&2; exit 1; }
done
(cd "$lib" && zde --no-tty cmake)
for app do
    mkdir "$app/zui"
    git -C "$lib" archive --format=tar "$rev" | tar -xf - -C "$app/zui"
    (cd "$app" && zde --no-tty cmake)
done
