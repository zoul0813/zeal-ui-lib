#include "zeal_ui.h"

static uint8_t clip(uint16_t limit, int16_t *start, uint16_t *size)
{
    uint16_t room;
    if (*start < 0) {
        uint16_t skip = 0u - (uint16_t)*start;
        if (*size <= skip) return 0;
        *size -= skip;
        *start = 0;
    }
    if ((uint16_t)*start >= limit) return 0;
    room = limit - *start;
    if (*size > room) *size = room;
    return *size != 0;
}

void zui_fill(const zui *ui, zui_rect r, uint8_t color)
{
    if (clip(ui->layout->width, &r.x, &r.w) && clip(ui->layout->height, &r.y, &r.h))
        ui->renderer->fill(ui->target, r.x, r.y, r.w, r.h, color);
}

/* Return a drawable far edge, allowing for the signed origin and unsigned
 * extent without overflow. An invisible negative edge needs no line either. */
static uint8_t far_edge(uint16_t limit, int16_t *start, uint16_t delta)
{
    if (*start < 0) {
        uint16_t skip = 0u - (uint16_t)*start;
        if (delta < skip) return 0;
        delta -= skip;
        *start = 0;
    }
    if ((uint16_t)*start >= limit || delta >= limit - *start) return 0;
    *start += delta;
    return 1;
}

void zui_frame(const zui *ui, zui_rect r, uint8_t color)
{
    int16_t edge;
    uint16_t extent;
    if (!r.w || !r.h) return;
    if (ui->renderer->frame && r.x >= 0 && r.y >= 0 &&
        r.x < ui->layout->width && r.y < ui->layout->height &&
        r.w <= ui->layout->width - r.x && r.h <= ui->layout->height - r.y) {
        ui->renderer->frame(ui->target,r.x,r.y,r.w,r.h,color);
        return;
    }
    /* Clip each original edge; never add a new edge at a viewport boundary. */
    extent = r.h;
    r.h = 1;
    zui_fill(ui,r,color);
    edge = r.y;
    if (far_edge(ui->layout->height,&r.y,extent-1)) zui_fill(ui,r,color);
    r.y = edge;
    r.h = extent;
    extent = r.w;
    r.w = 1;
    zui_fill(ui,r,color);
    if (far_edge(ui->layout->width,&r.x,extent-1)) zui_fill(ui,r,color);
}
