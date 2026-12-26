#include "zeal_ui.h"

void zui_meter(const zui *ui, zui_rect r, uint16_t amount, uint8_t focus)
{
    const uint8_t *c = ui->theme->index;
    zui_fill(ui, r, c[ZUI_BG]);
    if (amount < r.w) r.w = amount;
    zui_fill(ui, r, c[focus ? ZUI_WARNING : ZUI_ACCENT]);
}

