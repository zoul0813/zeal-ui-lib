#include "zeal_ui.h"

void zui_selection(const zui *ui, zui_rect r, uint8_t selected)
{
    zui_frame(ui, r, ui->theme->index[selected ? ZUI_ACCENT : ZUI_BG]);
}
