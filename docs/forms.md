# Dialog forms

Include `zeal_ui_form.h` and request the `Forms` SDK component. The form draws the dialog, captions, controls, and keyboard hint with the current ZUI theme. The app supplies its values, maps input events, and handles validation and file I/O.

Use a `zui_form` with a rectangle and an array of `zui_form_field` descriptors. Each field uses caller-owned storage.

| Kind | Storage | Interaction |
| --- | --- | --- |
| `ZUI_FORM_TEXT` | A writable NUL-terminated buffer and its capacity | Type, Backspace, or Delete to clear |
| `ZUI_FORM_CHECKBOX` | A byte holding 0 or 1 | Space toggles the value |
| `ZUI_FORM_RADIO` | Choice labels and a byte holding the selected index | Arrows select a choice |
| `ZUI_FORM_SELECT` | Choice labels and a byte holding the selected index | Space opens the list. Up and Down browse. Enter applies. Escape dismisses the list. |

Initialize the form state to zero before drawing. Use Tab and Shift-Tab for focus. Enter accepts the form when the list is closed. Escape cancels the form when the list is closed. Bind Space as text for a text field and as Toggle for a checkbox or select list.

Pass semantic events to `zui_form_key`. A field change can be painted with `zui_form_draw_field`, and a focus change or closing a select list uses `zui_form_draw`. You can drain a batch of keys before painting. For an app that offers cancellation, use draft values so accepting the form is the point where changes are applied.

For text fields, `zui_form_draw_focus` redraws just the old and new focused fields and their captions. Use `zui_form_field_at` to map a pointer position to a field index.

An app that only has text fields can use `zui_text_form` with `zui_text_form_draw`,
`zui_text_form_draw_field`, and `zui_text_form_edit`. These entry points keep
choice-list code out of the linked binary.

## Open and save paths

`zui_path_dialog_init` fills in a one-field Open or Save form. The filename buffer retains the case of the characters sent to the form, and the app decides how to resolve paths and handle overwrite confirmation. Use `zui_text_dialog_init` for other one-field dialogs.

```c
#include <zeal_ui_form.h>

zui_text_dialog open_dialog;
zui_form_state state = {0};
zui_rect area = {22, 54, 276, 94};
char path[128] = "";

zui_path_dialog_init(&open_dialog, &area, 0, "Effect path", path, sizeof path);
zui_form_draw(&ui, &open_dialog.form, &state);

/* Map the platform's keys to ZUI_FORM_* events. */
if (zui_form_key(&open_dialog.form, &state, ZUI_FORM_TYPE, 'a') == ZUI_FORM_FIELD_CHANGED)
    zui_form_draw_field(&ui, &open_dialog.form, &state, state.focus);
```
