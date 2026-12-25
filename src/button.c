#include "zeal_ui.h"

void zui_button(const zui *ui, zui_rect r, const char *text, uint8_t active)
{
    const uint8_t *c = ui->theme->index;
    uint8_t bg = c[active ? ZUI_ACCENT : ZUI_EDGE];
    if (!r.w || !r.h) return;
    zui_fill(ui, r, bg);
    r.h = 1;
    zui_fill(ui, r, c[active ? ZUI_WHITE : ZUI_PANEL]);
    zui_label(ui, r.x + 3, r.y + 3, text, c[active ? ZUI_BG : ZUI_WHITE], bg);
}
