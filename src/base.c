#include "zeal_ui.h"

uint8_t zui_init(zui *ui, const zui_theme *theme, const zui_renderer *renderer,
                 void *target, uint16_t width, uint16_t height, uint8_t *row, uint16_t row_bytes)
{
    const zui_font *font;
    uint8_t i;
    if (!ui) return 0;
    ui->layout = 0;
    if (!theme || !theme->layouts || !renderer || !renderer->fill || !renderer->write ||
        !width || !height || width > 320 || height > 240 || !row || row_bytes < width) return 0;
    font = &theme->font;
    if (!font->columns || !font->width || !font->height || font->height > 8 ||
        font->advance < font->width || font->fallback < font->first || font->fallback > font->last)
        return 0;
    for (i = 0; i < theme->layout_count; ++i) {
        if (theme->layouts[i].width == width && theme->layouts[i].height == height) {
            ui->layout = &theme->layouts[i];
            ui->theme = theme;
            ui->renderer = renderer;
            ui->target = target;
            ui->row = row;
            return 1;
        }
    }
    return 0;
}

uint8_t zui_hit(zui_rect r, int16_t x, int16_t y)
{
    return x >= r.x && y >= r.y && (uint16_t)((int32_t)x - r.x) < r.w &&
           (uint16_t)((int32_t)y - r.y) < r.h;
}
