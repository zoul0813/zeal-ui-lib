# Build a dialog form

A ZUI form draws a dialog and knows which field has focus. Your application
provides the values, translates keys into form events, and decides what to do
when the user accepts or cancels. The demo keeps its changes in memory.

Start with the [two examples](../examples/README.md). In `zuidemo.bin`, press
**F10** and choose **Edit Path** or **Options** to try the forms below. In your
own project, include `zeal_ui_form.h`, request `Forms` in
`find_package(ZUI CONFIG REQUIRED COMPONENTS Forms)`, and link `ZUI::Core`.
Add `DarkTheme` to
the component list and link `ZUI::DarkTheme` if you use the dark theme.

## Start with a path field

![The dark-themed Edit Sample Path dialog with sample.zts in its focused field](images/dialog.png)

Use `zui_path_dialog_init` to set up a one-field dialog. This is the setup
used by the demo. `ui` is the [initialized UI context](guide.md#draw-your-first-controls).
The rectangle is measured in pixels from the top left of the active viewport.

```c
#include <string.h>
#include <zeal_ui_form.h>

char path[25] = "sample.zts";
char draft[25];
zui_rect area = {44, 50, 232, 94};
zui_text_dialog dialog;
zui_form_state state = {0};

strcpy(draft, path);
zui_path_dialog_init(&dialog, &area, 0, "SAMPLE PATH", draft, sizeof draft);
dialog.form.title = "EDIT SAMPLE PATH";
zui_form_draw(&ui, &dialog.form, &state);
```

The third argument is `0` for Open or `1` for Save. The capacity includes
space for the terminating NUL. The form retains the case of the characters
it receives. Type into the draft, copy it to `path` on acceptance, and
discard it on cancellation. The app opens or saves the file after validation.

## Add a checkbox, radio buttons, and a select list

![Tileset Options showing an Include Palette checkbox, two depth choices, and a palette bank selector](images/options-form.png)

Each field descriptor points to storage owned by the app. This is the
Options form from the demo, with its position set for the 320×200 viewport.
The checkbox stores 0 or 1. The radio group and select list store zero-based
choice indices.

```c
uint8_t draft_palette = 1, draft_depth = 0, draft_bank = 0;
const char *const depths[] = {"4 BPP", "8 BPP"};
const char *const banks[] = {"BANK 0", "BANK 1", "BANK 2"};
const zui_form_field fields[] = {
    {ZUI_FORM_CHECKBOX, "INCLUDE PALETTE", 0, 0, 0, 0, &draft_palette},
    {ZUI_FORM_RADIO, "DEPTH", 0, 0, depths, 2, &draft_depth},
    {ZUI_FORM_SELECT, "PALETTE BANK", 0, 0, banks, 3, &draft_bank}
};
const zui_form form = {
    {44, 16, 232, 172}, "TILESET OPTIONS", "TAB NEXT  ENTER OK  ESC CANCEL",
    fields, sizeof fields / sizeof fields[0]
};
zui_form_state state = {0};

zui_form_draw(&ui, &form, &state);
```

The first field body starts 41 pixels below the top. Allow 24 pixels per
field, 12 extra pixels per additional radio choice, and 23 pixels at the
bottom for the hint. The demo leaves room for the three 12-pixel list rows
to open under the bank field. In a shorter dialog, the list can overlap
fields above it. Keep the descriptors, labels,
choice arrays, and storage alive until the form closes. In the demo,
the fields point to draft options. Only accepting the form changes the
values shown in the workspace.

## Connect keyboard input

![The palette bank select list open with Bank 1 highlighted](images/options-select.png)

On ZealOS, include `zeal_ui_keyboard.h` and keep a zero-initialized
`zui_keyboard` for each raw input stream. Pass each byte read from the keyboard
to `zui_keyboard_feed`. A nonzero result is a key. Check `released` before
sending a press to the form, and use `ZUI_KEY_SHIFT` to check for Shift+Tab. The adapter tracks
both modifier sides across reads and dialogs. Applications still choose
which shortcuts repeat and how held keys affect their tools.

To enter text, pass the key to `zui_keyboard_text`. It applies US Shift
punctuation, Shift and Caps Lock for letters, and translates keypad digits
and decimal point. ZealOS selects the base keyboard layout. For a numeric
field that accepts digits while Shift is held, use `zui_keyboard_keypad`
before checking the digit range.

Pass the resulting text and form events to `zui_form_key`. The library
handles focus and the open list. Other input sources can send these events
directly.

| Input | Form event | What happens |
|---|---|---|
| Tab / Shift+Tab | `ZUI_FORM_NEXT` / `ZUI_FORM_PREV` | Move focus |
| A printable character | `ZUI_FORM_TYPE` with the character | Add text to a text field |
| Backspace / Delete | `ZUI_FORM_BACKSPACE` / `ZUI_FORM_CLEAR` | Remove the last character or clear the text |
| Space on a checkbox or select field | `ZUI_FORM_TOGGLE` | Toggle the checkbox or open the list |
| Arrow keys | `ZUI_FORM_LEFT`, `ZUI_FORM_RIGHT`, `ZUI_FORM_UP`, `ZUI_FORM_DOWN` | Change the radio choice or browse the open list |
| Enter / Esc | `ZUI_FORM_ENTER` / `ZUI_FORM_ESCAPE` | Accept or dismiss an open list. With no list open, accept or cancel the form. |

Send Space as `ZUI_FORM_TYPE` when a text field has focus. In this example,
`event` is the translated form event and `typed` is the character for
`ZUI_FORM_TYPE` (use `0` for other events). For the path dialog, pass
`&dialog.form` in place of `&form`. Use the result to choose what to redraw:

```c
uint8_t result = zui_form_key(&form, &state, event, typed);
if (result == ZUI_FORM_FIELD_CHANGED)
    zui_form_draw_field(&ui, &form, &state, state.focus);
else if (result == ZUI_FORM_REDRAW)
    zui_form_draw(&ui, &form, &state);
```

Handle `ZUI_FORM_ACCEPT` by validating and applying the draft. On
`ZUI_FORM_CANCEL`, discard it. After either result, repaint the workspace
under the dialog. `ZUI_FORM_KEEP` needs no redraw.

For mouse input, `zui_form_field_at` gives the field at a viewport coordinate.
When focus changes between text fields, `zui_form_draw_focus` can redraw just
the old and new fields. For a smaller text-only build, use `zui_text_form` with
`zui_text_form_draw` and `zui_text_form_edit`.

See the [complete example](../examples/zuidemo/main.c) for mode setup, key translation,
draft storage, and redraws.
