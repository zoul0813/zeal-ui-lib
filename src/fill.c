#include "zeal_ui.h"

static void fill(const zui *ui, int32_t x, int32_t y, uint16_t w, uint16_t h, uint8_t color)
{
    int32_t right = x + w, bottom = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (right > ui->layout->width) right = ui->layout->width;
    if (bottom > ui->layout->height) bottom = ui->layout->height;
    if (x < right && y < bottom)
        ui->renderer->fill(ui->target, x, y, right - x, bottom - y, color);
}

void zui_fill(const zui *ui, zui_rect r, uint8_t color)
{
    fill(ui, r.x, r.y, r.w, r.h, color);
}

void zui_frame(const zui *ui, zui_rect r, uint8_t color)
{
    if (!r.w || !r.h) return;
    /* Clip each original edge; never add a new edge at a viewport boundary. */
    fill(ui, r.x, r.y, r.w, 1, color);
    fill(ui, r.x, (int32_t)r.y + r.h - 1, r.w, 1, color);
    fill(ui, r.x, r.y, 1, r.h, color);
    fill(ui, (int32_t)r.x + r.w - 1, r.y, 1, r.h, color);
}
