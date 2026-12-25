#ifndef ZEAL_UI_H
#define ZEAL_UI_H

#include <stdint.h>

typedef struct { int16_t x, y; uint16_t w, h; } zui_rect;
enum { ZUI_BG, ZUI_PANEL, ZUI_EDGE, ZUI_WHITE, ZUI_ACCENT, ZUI_WARNING, ZUI_ROLES };
typedef struct {
    const uint8_t *columns; /* width bytes per glyph, least significant bit at top */
    uint8_t first, last, fallback, width, height, advance;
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
void zui_button(const zui *, zui_rect, const char *text, uint8_t active);
void zui_dialog(const zui *, zui_rect, const char *title);
#endif
