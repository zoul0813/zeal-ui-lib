#include "zeal_ui.h"
#include <string.h>

void zui_field(const zui *ui, zui_rect r, const char *s, uint8_t max, uint8_t focus)
{
    const uint8_t *c = ui->theme->index;
    uint16_t n = strlen(s);
    int16_t x = r.x + 3, y = r.y + 3;
    zui_fill(ui, r, c[ZUI_BG]);
    if (n > max) { s += n - max; n = max; }
    zui_label(ui, x, y, s, c[ZUI_WHITE], c[ZUI_BG]);
    if (focus) {
        r.x = x + n * ui->theme->font.advance;
        r.y = y;
        r.w = 1;
        r.h = ui->theme->font.height;
        zui_fill(ui, r, c[ZUI_ACCENT]);
    }
}

void zui_meter(const zui *ui, zui_rect r, uint16_t amount, uint8_t focus)
{
    const uint8_t *c = ui->theme->index;
    zui_fill(ui, r, c[ZUI_BG]);
    if (amount < r.w) r.w = amount;
    zui_fill(ui, r, c[focus ? ZUI_WARNING : ZUI_ACCENT]);
}

void zui_field_title(const zui *ui, int16_t x, int16_t y, const char *label, uint8_t focused)
{
    const uint8_t *c = ui->theme->index;
    zui_label(ui, x, y, label, c[focused ? ZUI_WARNING : ZUI_WHITE], c[ZUI_PANEL]);
}
