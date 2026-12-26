#ifndef ZEAL_UI_H
#define ZEAL_UI_H

#include <stdint.h>

typedef struct { int16_t x, y; uint16_t w, h; } zui_rect;
enum { ZUI_BG, ZUI_PANEL, ZUI_EDGE, ZUI_WHITE, ZUI_ACCENT, ZUI_WARNING, ZUI_ROLES };
enum { ZUI_FONT_COLUMNS, ZUI_FONT_ROWS };
typedef struct {
    const uint8_t *columns; /* Glyph data: columns by default (LSB top), or rows (LSB right). */
    uint8_t first, last, fallback, width, height, advance, storage;
} zui_font;
typedef struct {
    uint16_t width, height;
    zui_rect header, canvas, rail, side, strip, status, modal;
} zui_layout;
typedef struct {
    uint8_t index[ZUI_ROLES];
    uint16_t rgb565[ZUI_ROLES];
    zui_font font;
    const zui_layout *layouts;
    uint8_t layout_count;
} zui_theme;
typedef struct {
    void (*fill)(void *, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t color);
    void (*write)(void *, uint16_t x, uint16_t y, const uint8_t *, uint16_t count);
    /* Optional in-bounds fast path; clipping always uses the fill operations. */
    void (*frame)(void *, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t color);
} zui_renderer;
typedef struct {
    const zui_theme *theme;
    const zui_layout *layout;
    const zui_renderer *renderer;
    void *target;
    uint8_t *row; /* caller-owned scratch: layout->width bytes */
} zui;

/* Returns zero on failure; do not draw with a context that failed initialization. */
uint8_t zui_init(zui *, const zui_theme *, const zui_renderer *, void *target,
                 uint16_t width, uint16_t height, uint8_t *row, uint16_t row_bytes);
uint8_t zui_hit(zui_rect r, int16_t x, int16_t y);
void zui_fill(const zui *, zui_rect, uint8_t color);
void zui_frame(const zui *, zui_rect, uint8_t color);
void zui_label(const zui *, int16_t x, int16_t y, const char *, uint8_t ink, uint8_t paper);
/* Fixed-width decimal display, modulo 1000, including leading zeroes. */
void zui_decimal3(const zui *, int16_t, int16_t, uint16_t, uint8_t ink, uint8_t paper);
void zui_button(const zui *, zui_rect, const char *text, uint8_t active);
void zui_dialog(const zui *, zui_rect, const char *title);
/* Selection: 0 for none, 1 for selected, 2 for focused. */
void zui_swatch(const zui *, zui_rect, uint8_t color, uint8_t checker, uint8_t selection);
void zui_field(const zui *, zui_rect, const char *, uint8_t visible_chars, uint8_t focused);
void zui_meter(const zui *, zui_rect, uint16_t amount, uint8_t focused);
void zui_heading(const zui *, zui_rect, int16_t x, int16_t y, uint8_t pitch,
                 const char *const *labels, uint8_t count);
/* Shared dropdown geometry for drawing, hit testing and restoring the canvas. */
#define ZUI_MENU_ROW_HEIGHT 12
void zui_menu_rect(const zui *, zui_rect *out, uint16_t anchor, uint16_t width,
                   uint8_t first_row, uint8_t rows);
/* Optional shortcut and check mark are NULL when not used. */
void zui_menu_row(const zui *, zui_rect, const char *label, const char *shortcut,
                  uint8_t checked, uint8_t selected);
void zui_menu_tab(const zui *, zui_rect, const char *label, uint8_t selected);
void zui_field_title(const zui *, int16_t x, int16_t y, const char *, uint8_t focused);
void zui_selection(const zui *, zui_rect, uint8_t selected);
void zui_status(const zui *);
/* Transfer a clipped block with an eight-byte buffer stride. */
typedef void (*zui_cursor_io)(void *, uint16_t x, uint16_t y, uint8_t w, uint8_t h,
                              uint8_t *pixels, uint8_t store);
/* The caller owns visibility and erases at the same coordinates before moving
   or altering covered pixels. A hide must follow a show at those coordinates. */
void zui_pointer8(const zui *, uint16_t x, uint16_t y, uint8_t show,
                  uint8_t backing[64], zui_cursor_io);
#endif
