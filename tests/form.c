#include "zeal_ui_form.h"
#include <assert.h>
#include <string.h>

int main(void) {
    char text[4] = "";
    uint8_t checked = 0, radio = 0, selected = 0;
    const char *const choices[] = {"One", "Two", "Three", "Four", "Five", "Six"};
    const zui_form_field fields[] = {
        {ZUI_FORM_TEXT, "Name", text, sizeof text, 0, 0, 0},
        {ZUI_FORM_CHECKBOX, "Enabled", 0, 0, 0, 0, &checked},
        {ZUI_FORM_RADIO, "Tone", 0, 0, choices, 2, &radio},
        {ZUI_FORM_SELECT, "Output", 0, 0, choices, 6, &selected}
    };
    const zui_form form = {{8, 8, 300, 180}, "Options", 0, fields, 4};
    zui_form_state state = {0};
    zui_text_dialog path_dialog;

    assert(zui_form_field_at(&form, 19, 40) == 0);
    assert(zui_form_field_at(&form, 19, 117) == 2);
    assert(zui_form_field_at(&form, 18, 40) == form.count);
    assert(zui_form_field_at(&form, 19, 62) == form.count);

    assert(zui_form_key(&form, &state, ZUI_FORM_TYPE, 'A') == ZUI_FORM_FIELD_CHANGED);
    assert(zui_form_key(&form, &state, ZUI_FORM_TYPE, 0) == ZUI_FORM_KEEP);
    assert(zui_text_form_edit(text, sizeof text, ZUI_FORM_TYPE, 0) == ZUI_FORM_KEEP);
    assert(zui_form_key(&form, &state, ZUI_FORM_TYPE, 'a') == ZUI_FORM_FIELD_CHANGED);
    assert(zui_form_key(&form, &state, ZUI_FORM_TYPE, 'e') == ZUI_FORM_FIELD_CHANGED);
    assert(zui_form_key(&form, &state, ZUI_FORM_TYPE, 'z') == ZUI_FORM_KEEP);
    assert(strcmp(text, "Aae") == 0);
    assert(zui_form_key(&form, &state, ZUI_FORM_BACKSPACE, 0) == ZUI_FORM_FIELD_CHANGED);
    assert(strcmp(text, "Aa") == 0);

    assert(zui_form_key(&form, &state, ZUI_FORM_NEXT, 0) == ZUI_FORM_REDRAW);
    assert(zui_form_key(&form, &state, ZUI_FORM_TOGGLE, 0) == ZUI_FORM_FIELD_CHANGED && checked);
    zui_form_key(&form, &state, ZUI_FORM_NEXT, 0);
    assert(zui_form_key(&form, &state, ZUI_FORM_RIGHT, 0) == ZUI_FORM_FIELD_CHANGED && radio == 1);
    zui_form_key(&form, &state, ZUI_FORM_NEXT, 0);
    assert(zui_form_key(&form, &state, ZUI_FORM_TOGGLE, 0) == ZUI_FORM_FIELD_CHANGED);
    assert(zui_form_key(&form, &state, ZUI_FORM_UP, 0) == ZUI_FORM_FIELD_CHANGED);
    assert(state.candidate == 5 && state.first && selected == 0);
    assert(zui_form_key(&form, &state, ZUI_FORM_ESCAPE, 0) == ZUI_FORM_REDRAW && selected == 0);
    zui_form_key(&form, &state, ZUI_FORM_TOGGLE, 0);
    zui_form_key(&form, &state, ZUI_FORM_UP, 0);
    assert(zui_form_key(&form, &state, ZUI_FORM_ENTER, 0) == ZUI_FORM_REDRAW && selected == 5);
    assert(zui_form_key(&form, &state, ZUI_FORM_ENTER, 0) == ZUI_FORM_ACCEPT);
    assert(zui_form_key(&form, &state, ZUI_FORM_ESCAPE, 0) == ZUI_FORM_CANCEL);
    zui_path_dialog_init(&path_dialog, &form.area, 1, "Path", text, sizeof text);
    assert(strcmp(path_dialog.form.title, "Save file") == 0);
    assert(path_dialog.form.count == 1 && path_dialog.form.fields[0].text == text);
    return 0;
}
