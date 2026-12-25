#include "zeal_ui.h"

void zui_dialog(const zui *ui, zui_rect r, const char *title)
{
    const uint8_t *c = ui->theme->index;
    zui_rect shadow = {r.x + 2, r.y + 2, r.w, r.h};
    zui_fill(ui, shadow, c[ZUI_BG]);
    zui_fill(ui, r, c[ZUI_PANEL]);
    zui_frame(ui, r, c[ZUI_ACCENT]);
    zui_label(ui, r.x + 11, r.y + 9, title, c[ZUI_ACCENT], c[ZUI_PANEL]);
}
