#include "zeal_ui.h"

void zui_swatch(const zui *ui, zui_rect r, uint8_t color, uint8_t checker, uint8_t selection)
{
    const uint8_t *c = ui->theme->index;
    zui_fill(ui, r, checker ? c[ZUI_EDGE] : color);
    if (checker) {
        zui_rect q;
        q = r;
        q.w >>= 1;
        q.h >>= 1;
        zui_fill(ui, q, c[ZUI_PANEL]);
        q.x += q.w;
        q.y += q.h;
        q.w = r.w - q.w;
        q.h = r.h - q.h;
        zui_fill(ui, q, c[ZUI_PANEL]);
    }
    if (selection) {
        zui_frame(ui, r, c[selection == 1 ? ZUI_WHITE : ZUI_WARNING]);
        if (r.w > 2 && r.h > 2) {
            ++r.x; ++r.y; r.w -= 2; r.h -= 2;
            zui_frame(ui, r, c[ZUI_BG]);
        }
    }
}
