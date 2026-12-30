#include "zeal_ui_form.h"
#include <string.h>

enum { ROW = 12, INSET = 11, TOP = 41, BOTTOM = 23, MAX_OPTIONS = 5 };

static uint8_t visible_options(const zui_form *form) {
    uint16_t room = form->area.h > 37 ? form->area.h - 37 : 0;
    uint16_t rows = room / ROW;
    return rows > MAX_OPTIONS ? MAX_OPTIONS : rows;
}

static uint8_t field_rows(const zui_form_field *field) {
    return field->kind == ZUI_FORM_RADIO && field->choice_count ? field->choice_count : 1;
}

static void field_area(const zui_form *form, uint8_t index, zui_rect *out) {
    out->x = form->area.x + INSET;
    out->y = form->area.y + TOP;
    out->w = form->area.w - 2 * INSET;
    out->h = ROW;
    for (uint8_t i = 0; i < index; ++i)
        out->y += (1 + field_rows(&form->fields[i])) * ROW;
}

uint8_t zui_form_field_at(const zui_form *form, int16_t x, int16_t y) {
    for (uint8_t i = 0; i < form->count; ++i) {
        zui_rect area;
        field_area(form, i, &area);
        area.y -= 9;
        area.h = field_rows(&form->fields[i]) * ROW + 9;
        if (zui_hit(area, x, y)) return i;
    }
    return form->count;
}

static void draw_choices(const zui *ui, const zui_form *form, const zui_form_state *state,
                         const zui_form_field *field) {
    uint8_t rows = visible_options(form);
    int16_t bottom = form->area.y + form->area.h - BOTTOM;
    zui_rect row;
    field_area(form, state->focus, &row);
    if (rows > field->choice_count) rows = field->choice_count;
    row.y += ROW;
    if (row.y + rows * ROW > bottom) row.y = bottom - rows * ROW;
    for (uint8_t i = 0; i < rows && state->first + i < field->choice_count; ++i) {
        uint8_t choice = state->first + i;
        zui_menu_row(ui, row, field->choices[choice], 0,
                     choice == *field->value, choice == state->candidate);
        row.y += ROW;
    }
}

static void draw_field(const zui *ui, const zui_form *form, const zui_form_state *state,
                       uint8_t index, uint8_t caption) {
    const zui_form_field *field = &form->fields[index];
    const uint8_t *color = ui->theme->index;
    uint8_t focus = index == state->focus;
    zui_rect row;
    field_area(form, index, &row);
    if (caption && field->kind != ZUI_FORM_CHECKBOX)
        zui_field_title(ui, row.x, row.y - 9, field->label, focus);
    switch (field->kind) {
    case ZUI_FORM_TEXT: {
        uint8_t columns = (row.w - 7) / ui->theme->font.advance;
        zui_field(ui, row, field->text, columns, focus);
        break;
    }
    case ZUI_FORM_CHECKBOX:
        zui_menu_row(ui, row, field->label, *field->value ? "[X]" : "[ ]", 0, focus);
        break;
    case ZUI_FORM_RADIO:
        for (uint8_t i = 0; i < field->choice_count; ++i) {
            uint8_t selected = i == *field->value;
            zui_menu_row(ui, row, field->choices[i], selected ? "(*)" : "( )", 0,
                         focus && selected);
            row.y += ROW;
        }
        break;
    case ZUI_FORM_SELECT:
        zui_menu_row(ui, row, *field->value < field->choice_count ?
                     field->choices[*field->value] : "", "V", 0, focus);
        break;
    default:
        zui_fill(ui, row, color[ZUI_PANEL]);
        break;
    }
}

void zui_form_draw_field(const zui *ui, const zui_form *form, const zui_form_state *state,
                         uint8_t index) {
    if (index >= form->count) return;
    if (state->expanded && index == state->focus) draw_choices(ui, form, state, &form->fields[index]);
    else draw_field(ui, form, state, index, 0);
}

void zui_form_draw_focus(const zui *ui, const zui_form *form, const zui_form_state *state,
                         uint8_t previous) {
    if (previous == state->focus) return;
    if (previous < form->count) draw_field(ui, form, state, previous, 1);
    if (state->focus < form->count) draw_field(ui, form, state, state->focus, 1);
}

void zui_form_draw(const zui *ui, const zui_form *form, const zui_form_state *state) {
    const uint8_t *color = ui->theme->index;
    zui_rect area;
    area = form->area;
    zui_dialog(ui, area, form->title);
    for (uint8_t i = 0; i < form->count; ++i) draw_field(ui, form, state, i, 1);
    if (form->hint)
        zui_label(ui, form->area.x + INSET, form->area.y + form->area.h - BOTTOM,
                  form->hint, color[ZUI_WHITE], color[ZUI_PANEL]);
    if (state->expanded) draw_choices(ui, form, state, &form->fields[state->focus]);
}

static uint8_t select_key(const zui_form *form, zui_form_state *state,
                          const zui_form_field *field, uint8_t key) {
    uint8_t rows = visible_options(form);
    switch (key) {
    case ZUI_FORM_ENTER:
    case ZUI_FORM_TOGGLE:
        *field->value = state->candidate;
        /* fall through */
    case ZUI_FORM_ESCAPE:
        state->expanded = 0;
        return ZUI_FORM_REDRAW;
    case ZUI_FORM_UP:
        state->candidate = state->candidate ? state->candidate - 1 : field->choice_count - 1;
        break;
    case ZUI_FORM_DOWN:
        state->candidate = (state->candidate + 1) % field->choice_count;
        break;
    default: return ZUI_FORM_KEEP;
    }
    if (state->candidate < state->first) state->first = state->candidate;
    if (state->candidate >= state->first + rows) state->first = state->candidate - rows + 1;
    return ZUI_FORM_FIELD_CHANGED;
}

uint8_t zui_form_key(const zui_form *form, zui_form_state *state, uint8_t key, char typed) {
    const zui_form_field *field;
    if (!form->count) {
        if (key == ZUI_FORM_ENTER) return ZUI_FORM_ACCEPT;
        return key == ZUI_FORM_ESCAPE ? ZUI_FORM_CANCEL : ZUI_FORM_KEEP;
    }
    field = &form->fields[state->focus];
    if (state->expanded) return select_key(form, state, field, key);
    switch (key) {
    case ZUI_FORM_NEXT:
        state->focus = (state->focus + 1) % form->count;
        return ZUI_FORM_REDRAW;
    case ZUI_FORM_PREV:
        state->focus = state->focus ? state->focus - 1 : form->count - 1;
        return ZUI_FORM_REDRAW;
    case ZUI_FORM_ESCAPE: return ZUI_FORM_CANCEL;
    case ZUI_FORM_ENTER: return ZUI_FORM_ACCEPT;
    }
    if (field->kind == ZUI_FORM_TEXT)
        return zui_text_form_edit(field->text, field->capacity, key, typed);
    if (field->kind == ZUI_FORM_CHECKBOX && key == ZUI_FORM_TOGGLE) {
        *field->value = !*field->value;
        return ZUI_FORM_FIELD_CHANGED;
    }
    if (field->kind == ZUI_FORM_RADIO && field->choice_count) {
        if (key == ZUI_FORM_LEFT || key == ZUI_FORM_UP)
            *field->value = *field->value ? *field->value - 1 : field->choice_count - 1;
        else if (key == ZUI_FORM_RIGHT || key == ZUI_FORM_DOWN)
            *field->value = (*field->value + 1) % field->choice_count;
        else return ZUI_FORM_KEEP;
        return ZUI_FORM_FIELD_CHANGED;
    }
    if (field->kind == ZUI_FORM_SELECT && key == ZUI_FORM_TOGGLE &&
        field->choice_count && visible_options(form)) {
        state->candidate = *field->value < field->choice_count ? *field->value : 0;
        state->first = state->candidate >= visible_options(form) ?
                       state->candidate - visible_options(form) + 1 : 0;
        state->expanded = 1;
        return ZUI_FORM_FIELD_CHANGED;
    }
    return ZUI_FORM_KEEP;
}

void zui_text_dialog_init(zui_text_dialog *dialog, const zui_rect *area, const char *title,
                          const char *label, char *text, uint16_t capacity) {
    memset(dialog, 0, sizeof *dialog);
    dialog->field.kind = ZUI_FORM_TEXT;
    dialog->field.label = label;
    dialog->field.text = text;
    dialog->field.capacity = capacity;
    dialog->form.area = *area;
    dialog->form.title = title;
    dialog->form.hint = "ENTER OK   ESC CANCEL   DEL CLEAR";
    dialog->form.fields = &dialog->field;
    dialog->form.count = 1;
}

void zui_path_dialog_init(zui_text_dialog *dialog, const zui_rect *area, uint8_t saving,
                          const char *label, char *path, uint16_t capacity) {
    zui_text_dialog_init(dialog, area, saving ? "Save file" : "Open file", label, path, capacity);
}
