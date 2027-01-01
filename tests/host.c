#include "zeal_ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct bitmap { uint16_t w, h, stride; uint8_t data[337 * 240]; };
static void fill(void *target, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t c)
{
    struct bitmap *b = target;
    assert(w && h && x + w <= b->w && y + h <= b->h);
    while (h--) memset(b->data + y++ * (size_t)b->stride + x, c, w);
}
static void write(void *target, uint16_t x, uint16_t y, const uint8_t *p, uint16_t w)
{
    struct bitmap *b = target;
    assert(w && x + w <= b->w && y < b->h);
    memcpy(b->data + y * (size_t)b->stride + x, p, w);
}
static void cursor_io(void *target, uint16_t x, uint16_t y, uint8_t w, uint8_t h,
                      uint8_t *data, uint8_t store)
{
    struct bitmap *b = target;
    assert(w && h && x + w <= b->w && y + h <= b->h);
    while (h--) {
        if (store) write(target,x,y,data,w);
        else memcpy(data,b->data+y*(size_t)b->stride+x,w);
        ++y;
        data+=8;
    }
}
static uint8_t pixel(const struct bitmap *b, uint16_t x, uint16_t y)
{
    return b->data[y * (size_t)b->stride + x];
}

static zui *menu_ui;
static unsigned restores;
static void restore(const zui_rect *r)
{
    ++restores;
    zui_fill(menu_ui, *r, 9);
}

static void item(uint8_t index, zui_dropdown_item *out)
{
    static const zui_dropdown_item items[] = {
        {"A", NULL, 17, 0}, {"AA", NULL, 42, 0}, {"AAA", "A", 90, 1}
    };
    *out = items[index];
}

static void check_dropdown(zui *ui, struct bitmap *b)
{
    const zui_dropdown_tab tabs[] = {{"A", 5, 12, 0, 2}, {"A", b->w-12, 12, 2, 1}};
    const zui_dropdown_bar bar = {ui, tabs, item, restore, 2, 20};
    zui_dropdown menu;
    menu_ui = ui;
    restores = 0;
    zui_fill(ui, (zui_rect){0, 0, b->w, b->h}, 9);
    zui_dropdown_tabs(&bar);
    assert(zui_dropdown_tab_at(&bar, 5, 1) == 0);
    assert(zui_dropdown_tab_at(&bar, 5, 11) == 0);
    assert(zui_dropdown_tab_at(&bar, 5, 12) == ZUI_MENU_CLOSED);
    zui_dropdown_open(&bar, &menu, 0);
    assert(pixel(b, 5, 13) == ui->theme->index[ZUI_ACCENT]);
    assert(zui_dropdown_key(&bar, &menu, ZUI_MENU_UP) == ZUI_MENU_OPEN);
    assert(restores == 0 && menu.row == 1);
    assert(pixel(b, 5, 13) == ui->theme->index[ZUI_EDGE]);
    assert(pixel(b, 5, 25) == ui->theme->index[ZUI_ACCENT]);
    assert(pixel(b, 5, 37) == 9);
    assert(zui_dropdown_key(&bar, &menu, ZUI_MENU_ACCEPT) == 42);
    assert(restores == 1 && pixel(b, 5, 25) == 9);

    zui_dropdown_open(&bar, &menu, 0);
    assert(zui_dropdown_click(&bar, &menu, b->w-1, 11) == ZUI_MENU_OPEN);
    assert(menu.tab == 1 && menu.row == 0);
    assert(restores == 2 && pixel(b, 5, 13) == 9);
    assert(menu.area.x + menu.area.w == b->w);
    assert(zui_dropdown_click(&bar, &menu, b->w-1, 13) == 90);
    assert(restores == 3 && pixel(b, b->w-1, 13) == 9);

    zui_dropdown_open(&bar, &menu, 0);
    assert(zui_dropdown_key(&bar, &menu, ZUI_MENU_LEFT) == ZUI_MENU_OPEN);
    assert(menu.tab == 1);
    assert(zui_dropdown_click(&bar, &menu, 0, 50) == ZUI_MENU_CLOSED);
    assert(restores == 5);
}

int main(void)
{
    static const zui_renderer renderer = { fill, write, NULL };
    static const uint8_t columns[] = { 3, 2 };
    static const zui_layout layouts[] = {{.width=256,.height=240,.header={0,0,256,11}},
                                         {.width=320,.height=200,.header={0,0,320,11}}};
    static const zui_theme theme = {
        .index = {0, 1, 2, 3, 4, 5},
        .font = { columns, 'A', 'A', 'A', 2, 2, 3, ZUI_FONT_COLUMNS }, .layouts = layouts, .layout_count = 2
    };
    struct bitmap b;
    uint8_t row[320];
    zui ui;
    for (unsigned i = 0; i < 2; ++i) {
        b.w = layouts[i].width;
        b.h = layouts[i].height;
        b.stride = b.w + 17;
        memset(b.data, 0, sizeof b.data);
        assert(!zui_init(&ui, NULL, &renderer, &b, b.w, b.h, row, sizeof row));
        assert(!zui_init(&ui, &theme, &renderer, &b, 300, 240, row, sizeof row));
        assert(!zui_init(&ui, &theme, &renderer, &b, b.w, b.h, row, b.w - 1));
        assert(zui_init(&ui, &theme, &renderer, &b, b.w, b.h, row, sizeof row));
        zui_fill(&ui, (zui_rect){-2,-1,4,4}, 4);
        assert(pixel(&b,0,2) == 4 && pixel(&b,2,2) == 0 && pixel(&b,0,3) == 0);
        zui_frame(&ui, (zui_rect){b.w-2,b.h-2,8,8}, 3);
        assert(pixel(&b,b.w-1,b.h-2) == 3 && pixel(&b,b.w-1,b.h-1) == 0);
        zui_label(&ui, -1, -1, "?", 5, 6);
        assert(pixel(&b,0,0) == 5 && pixel(&b,1,0) == 6);
        zui_label(&ui, b.w-3, b.h-1, "AA", 7, 8);
        assert(pixel(&b,b.w-3,b.h-1) == 7 && pixel(&b,b.w-1,b.h-1) == 8);
        assert(zui_hit((zui_rect){0,0,b.w,b.h}, b.w-1, b.h-1));
        assert(!zui_hit((zui_rect){0,0,b.w,b.h}, b.w, b.h-1));
        assert(!zui_hit((zui_rect){0,0,b.w,b.h}, b.w-1, b.h));
        uint8_t backup[64];
        zui_fill(&ui, (zui_rect){b.w-3,b.h-3,3,3}, 9);
        zui_pointer8(&ui, b.w-3, b.h-3, 1, backup, cursor_io);
        assert(pixel(&b,b.w-3,b.h-3) == 0 && pixel(&b,b.w-2,b.h-3) == 9);
        assert(pixel(&b,b.w-2,b.h-1) == 3 && pixel(&b,b.w-1,b.h-1) == 0);
        zui_pointer8(&ui, b.w-3, b.h-3, 0, backup, cursor_io);
        assert(pixel(&b,b.w-3,b.h-3) == 9 && pixel(&b,b.w-1,b.h-1) == 9);
        zui_pointer8(&ui, b.w, b.h, 1, backup, cursor_io);
        zui_fill(&ui, (zui_rect){20,20,8,8}, 9);
        zui_pointer8(&ui, 20, 20, 1, backup, cursor_io);
        assert(pixel(&b,21,22) == 3 && pixel(&b,24,26) == 3);
        assert(pixel(&b,20,27) == 9 && pixel(&b,24,27) == 0);
        zui_pointer8(&ui, 20, 20, 0, backup, cursor_io);
        assert(pixel(&b,24,27) == 9);
        check_dropdown(&ui, &b);
        for (unsigned y = 0; y < b.h; ++y)
            for (unsigned x = b.w; x < b.stride; ++x) assert(pixel(&b,x,y) == 0);
    }
    zui_theme builtin = theme;
    builtin.font = (zui_font)ZUI_FONT5X7;
    assert(zui_init(&ui, &builtin, &renderer, &b, b.w, b.h, row, sizeof row));
    zui_label(&ui, 0, 0, "{|}~?", 1, 0);
    for (unsigned glyph = 0; glyph < 4; ++glyph) {
        unsigned ink = 0, distinct = 0;
        for (unsigned y = 0; y < 7; ++y) {
            for (unsigned x = 0; x < 5; ++x) {
                uint8_t c = pixel(&b, 6 * glyph + x, y);
                ink += c != 0;
                distinct += c != pixel(&b, 24 + x, y);
            }
        }
        assert(ink && distinct);
    }
    puts("Host renderer checks passed for 256x240 and 320x200 (padded strides)");
}
