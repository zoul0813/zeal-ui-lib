#include "zeal_ui_form.h"
#include <string.h>

void zui_text_form_draw_field(const zui *ui, const zui_text_form *form, uint8_t index,
                              uint8_t focused, uint8_t caption) {
    const zui_text_field *field = &form->fields[index];
    zui_rect row = {form->area.x + 11, form->area.y + 41 + index * 24, form->area.w - 22, 12};
    uint8_t columns = (row.w - 7) / ui->theme->font.advance;
    if (caption) zui_field_title(ui, row.x, row.y - 9, field->label, focused);
    zui_field(ui, row, field->text, columns, focused);
}

void zui_text_form_draw(const zui *ui, const zui_text_form *form, uint8_t focus) {
    zui_rect area;
    area = form->area;
    zui_dialog(ui, area, form->title);
    for (uint8_t i = 0; i < form->count; ++i)
        zui_text_form_draw_field(ui, form, i, i == focus, 1);
}

uint8_t zui_text_form_edit(char *text, uint16_t capacity, uint8_t key, char typed) {
    uint16_t length = strlen(text);
    if (key == ZUI_FORM_CLEAR && length) text[0] = 0;
    else if (key == ZUI_FORM_BACKSPACE && length) text[length - 1] = 0;
    else if (key == ZUI_FORM_TYPE && typed >= 32 && typed <= 126 && length + 1 < capacity) {
        text[length] = typed;
        text[length + 1] = 0;
    } else return ZUI_FORM_KEEP;
    return ZUI_FORM_FIELD_CHANGED;
}
