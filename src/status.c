#include "zeal_ui.h"

void zui_status(const zui *ui)
{
    zui_fill(ui, ui->layout->status, ui->theme->index[ZUI_PANEL]);
}
