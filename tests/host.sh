#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
"${CC:-gcc}" -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude \
    src/base.c src/hit.c src/fill.c src/text.c src/number.c src/cursor.c \
    src/button.c src/menu.c src/dropdown.c src/dropdown_pointer.c tests/host.c -o "$work/host"
"$work/host"
"${CC:-gcc}" -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude \
    src/hit.c src/fill.c src/text.c src/button.c src/menu.c src/field.c src/dialog.c src/form.c src/text_form.c \
    tests/form.c -o "$work/form"
"$work/form"
