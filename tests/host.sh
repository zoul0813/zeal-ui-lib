#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
"${CC:-gcc}" -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude \
    src/base.c src/hit.c src/fill.c src/text.c src/font5x7.c src/number.c src/cursor.c \
    src/button.c src/menu.c src/dropdown.c src/dropdown_pointer.c tests/host.c -o "$work/host"
"$work/host"
"${CC:-gcc}" -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude \
    src/hit.c src/fill.c src/text.c src/button.c src/menu.c src/field.c src/dialog.c src/form.c src/text_form.c \
    tests/form.c -o "$work/form"
"$work/form"
if [ -n "${ZOS_PATH:-}" ]; then
    "${CC:-gcc}" -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude \
        -I"$ZOS_PATH/sdk/sdcc/include" src/keyboard.c tests/keyboard.c -o "$work/keyboard"
    "$work/keyboard"
else
    printf '%s\n' 'Keyboard adapter checks skipped (set ZOS_PATH to a ZealOS SDK checkout).'
fi
