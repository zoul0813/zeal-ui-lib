#include "zeal_ui.h"

uint8_t zui_dropdown_tab_at(const zui_dropdown_bar *bar, int16_t x, int16_t y)
{
    const zui_rect *header = &bar->ui->layout->header;
    /* Include the divider below the tab labels. Menu rows start one pixel later. */
    if (x >= 0 && x < (int16_t)bar->ui->layout->width &&
        y >= header->y && y - header->y <= header->h) {
        for (uint8_t i = 0; i < bar->count; ++i) {
            const zui_dropdown_tab *tab = bar->tabs + i;
            if ((uint16_t)(x - tab->x) < tab->width) return i;
        }
    }
    return ZUI_MENU_CLOSED;
}

uint8_t zui_dropdown_click(const zui_dropdown_bar *bar, zui_dropdown *menu, int16_t x, int16_t y)
{
    uint8_t tab = zui_dropdown_tab_at(bar, x, y);
    if (tab != ZUI_MENU_CLOSED && tab != menu->tab) {
        zui_dropdown_key(bar, menu, ZUI_MENU_CANCEL);
        zui_dropdown_open(bar, menu, tab);
        return ZUI_MENU_OPEN;
    }
    if (zui_hit(menu->area, x, y)) {
        menu->row = (y - menu->area.y) / ZUI_MENU_ROW_HEIGHT;
        return zui_dropdown_key(bar, menu, ZUI_MENU_ACCEPT);
    }
    return zui_dropdown_key(bar, menu, ZUI_MENU_CANCEL);
}
