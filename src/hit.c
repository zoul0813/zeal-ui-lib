#include "zeal_ui.h"

uint8_t zui_hit(zui_rect r, int16_t x, int16_t y)
{
    return x >= r.x && y >= r.y && (uint16_t)((int32_t)x - r.x) < r.w &&
           (uint16_t)((int32_t)y - r.y) < r.h;
}
