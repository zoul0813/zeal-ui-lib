#include "zeal_ui.h"
#include <string.h>

void zui_menu_rect(const zui *ui, zui_rect *out, uint16_t anchor, uint16_t width,
                   uint8_t first_row, uint8_t rows)
{
    uint16_t limit = ui->layout->width;
    if (width > limit) width = limit;
    out->x = anchor > limit - width ? limit - width : anchor;
    out->y = ui->layout->header.y + ui->layout->header.h + 1 + first_row * ZUI_MENU_ROW_HEIGHT;
    out->w = width;
    out->h = rows * ZUI_MENU_ROW_HEIGHT;
}

void zui_menu_row(const zui *ui, zui_rect r, const char *label, const char *shortcut,
                  uint8_t checked, uint8_t selected)
{
    const uint8_t *c = ui->theme->index;
    uint8_t ink = c[selected ? ZUI_BG : ZUI_WHITE];
    uint8_t paper = c[selected ? ZUI_ACCENT : ZUI_EDGE];
    if (!shortcut && !checked) {
        zui_button(ui, r, label, selected);
        return;
    }
    zui_button(ui, r, "", selected);
    if (checked) zui_label(ui, r.x+3, r.y+3, "*", ink, paper);
    zui_label(ui, r.x+11, r.y+3, label, ink, paper);
    if (shortcut && *shortcut)
        zui_label(ui, r.x+r.w-4-ui->theme->font.advance*strlen(shortcut), r.y+3, shortcut, ink, paper);
}

void zui_menu_tab(const zui *ui, zui_rect r, const char *label, uint8_t selected)
{
    const uint8_t *c = ui->theme->index;
    uint8_t paper = c[selected ? ZUI_ACCENT : ZUI_PANEL];
    zui_fill(ui, r, paper);
    zui_label(ui, r.x+2, r.y+2, label, c[selected ? ZUI_BG : ZUI_WHITE], paper);
}
