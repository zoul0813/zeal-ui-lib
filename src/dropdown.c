#include "zeal_ui.h"
#include <string.h>

static void tab_rect(const zui_dropdown_bar *bar, uint8_t tab, zui_rect *r)
{
    *r = bar->ui->layout->header;
    r->x = bar->tabs[tab].x;
    r->w = bar->tabs[tab].width;
}

static void draw_tab(const zui_dropdown_bar *bar, uint8_t tab, uint8_t selected)
{
    zui_rect r;
    tab_rect(bar, tab, &r);
    zui_menu_tab(bar->ui, r, bar->tabs[tab].label, selected);
}

void zui_dropdown_tabs(const zui_dropdown_bar *bar)
{
    for (uint8_t i = 0; i < bar->count; ++i) draw_tab(bar, i, 0);
}

static void row_item(const zui_dropdown_bar *bar, const zui_dropdown *menu,
                     uint8_t row, zui_dropdown_item *item)
{
    bar->item(bar->tabs[menu->tab].first + row, item);
}

static void draw_row(const zui_dropdown_bar *bar, const zui_dropdown *menu, uint8_t row)
{
    zui_dropdown_item item;
    zui_rect r;
    r = menu->area;
    r.y += row * ZUI_MENU_ROW_HEIGHT;
    r.h = ZUI_MENU_ROW_HEIGHT;
    row_item(bar, menu, row, &item);
    zui_menu_row(bar->ui, r, item.label, item.shortcut, item.checked, row == menu->row);
}

void zui_dropdown_open(const zui_dropdown_bar *bar, zui_dropdown *menu, uint8_t tab)
{
    const zui_dropdown_tab *desc = bar->tabs + tab;
    uint16_t width = bar->min_width;
    uint8_t advance = bar->ui->theme->font.advance;
    menu->tab = tab;
    menu->row = 0;
    for (uint8_t i = 0; i < desc->count; ++i) {
        zui_dropdown_item item;
        uint16_t needed;
        row_item(bar, menu, i, &item);
        needed = 6 + advance * strlen(item.label);
        if (item.shortcut || item.checked) needed += 9;
        if (item.shortcut && *item.shortcut) needed += advance * (2 + strlen(item.shortcut));
        if (needed > width) width = needed;
    }
    zui_menu_rect(bar->ui, &menu->area, desc->x, width, 0, desc->count);
    draw_tab(bar, tab, 1);
    for (uint8_t i = 0; i < desc->count; ++i) draw_row(bar, menu, i);
}

static void close_menu(const zui_dropdown_bar *bar, const zui_dropdown *menu)
{
    draw_tab(bar, menu->tab, 0);
    bar->restore(&menu->area);
}

static uint8_t activate(const zui_dropdown_bar *bar, const zui_dropdown *menu, uint8_t row)
{
    zui_dropdown_item item;
    row_item(bar, menu, row, &item);
    close_menu(bar, menu);
    return item.command;
}

uint8_t zui_dropdown_key(const zui_dropdown_bar *bar, zui_dropdown *menu, uint8_t key)
{
    uint8_t last = bar->tabs[menu->tab].count - 1;
    switch (key) {
    case ZUI_MENU_CANCEL: close_menu(bar, menu); return ZUI_MENU_CLOSED;
    case ZUI_MENU_ACCEPT: return activate(bar, menu, menu->row);
    case ZUI_MENU_LEFT:
    case ZUI_MENU_RIGHT: {
        uint8_t tab = menu->tab;
        if (key == ZUI_MENU_LEFT) tab = tab ? tab - 1 : bar->count - 1;
        else if (++tab == bar->count) tab = 0;
        if (tab != menu->tab) {
            close_menu(bar, menu);
            zui_dropdown_open(bar, menu, tab);
        }
        break;
    }
    case ZUI_MENU_UP:
    case ZUI_MENU_DOWN: {
        uint8_t old = menu->row;
        if (key == ZUI_MENU_UP) menu->row = old ? old - 1 : last;
        else menu->row = old == last ? 0 : old + 1;
        if (old != menu->row) {
            draw_row(bar, menu, old);
            draw_row(bar, menu, menu->row);
        }
        break;
    }
    }
    return ZUI_MENU_OPEN;
}
