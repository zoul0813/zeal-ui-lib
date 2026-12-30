#ifndef ZEAL_UI_FORM_H
#define ZEAL_UI_FORM_H

#include "zeal_ui.h"

enum { ZUI_FORM_TEXT, ZUI_FORM_CHECKBOX, ZUI_FORM_RADIO, ZUI_FORM_SELECT };

/* Text buffers include space for the terminator. Checkboxes store 0 or 1.
 * Radio and select fields store a zero-based choice index. */
typedef struct {
    uint8_t kind;
    const char *label;
    char *text;
    uint16_t capacity;
    const char *const *choices;
    uint8_t choice_count;
    uint8_t *value;
} zui_form_field;

typedef struct {
    zui_rect area;
    const char *title, *hint;
    const zui_form_field *fields;
    uint8_t count;
} zui_form;

typedef struct {
    uint8_t focus, expanded, candidate, first;
} zui_form_state;

enum { ZUI_FORM_NEXT, ZUI_FORM_PREV, ZUI_FORM_UP, ZUI_FORM_DOWN,
       ZUI_FORM_LEFT, ZUI_FORM_RIGHT, ZUI_FORM_TOGGLE, ZUI_FORM_ENTER,
       ZUI_FORM_ESCAPE, ZUI_FORM_TYPE, ZUI_FORM_BACKSPACE, ZUI_FORM_CLEAR };
enum { ZUI_FORM_KEEP, ZUI_FORM_FIELD_CHANGED, ZUI_FORM_REDRAW,
       ZUI_FORM_ACCEPT, ZUI_FORM_CANCEL };

/* Zero-initialize state before opening. Supply room for one 24-pixel row per
 * field and one additional 12-pixel row per extra radio option. The app owns
 * input mapping, storage, validation, and when to paint. */
void zui_form_draw(const zui *, const zui_form *, const zui_form_state *);
void zui_form_draw_field(const zui *, const zui_form *, const zui_form_state *, uint8_t index);
void zui_form_draw_focus(const zui *, const zui_form *, const zui_form_state *, uint8_t previous);
/* Returns the field index at a viewport position or form->count on a miss. */
uint8_t zui_form_field_at(const zui_form *, int16_t x, int16_t y);
uint8_t zui_form_key(const zui_form *, zui_form_state *, uint8_t key, char typed);

/* Text-only forms can link the dialog and field routines without choice-list controls. */
typedef struct {
    const char *label;
    char *text;
    uint16_t capacity;
} zui_text_field;

typedef struct {
    zui_rect area;
    const char *title;
    const zui_text_field *fields;
    uint8_t count;
} zui_text_form;

void zui_text_form_draw(const zui *, const zui_text_form *, uint8_t focus);
void zui_text_form_draw_field(const zui *, const zui_text_form *, uint8_t index,
                              uint8_t focused, uint8_t caption);
uint8_t zui_text_form_edit(char *text, uint16_t capacity, uint8_t key, char typed);

/* Initialize in place, then use the regular zui_form_* functions on form. */
typedef struct {
    zui_form form;
    zui_form_field field;
} zui_text_dialog;
void zui_text_dialog_init(zui_text_dialog *, const zui_rect *, const char *title,
                          const char *label, char *text, uint16_t capacity);
void zui_path_dialog_init(zui_text_dialog *, const zui_rect *, uint8_t saving,
                          const char *label, char *path, uint16_t capacity);

#endif
