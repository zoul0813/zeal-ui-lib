#include <stdint.h>
#include <string.h>
#include <zos_sys.h>
#include <zos_vfs.h>
#include <zos_keyboard.h>
#include <zos_video.h>
#include <zvb_gfx.h>
#include <zvb_hardware.h>
#include "zeal_ui.h"

static const __sfr __banked __at(0xf0) read_page;
static __sfr __at(0xf0) page0;
#define BITMAP (VID_MEM_TILESET_ADDR >> 14)
#define VIDEO (VID_MEM_PHYS_ADDR_START >> 14)

static uint8_t os, narrow;
uint8_t demo_state;
#ifndef ZUI_MINIMAL
static uint8_t selected;
static char path[25] = "sample.zts", draft[25];
#endif
static uint8_t row[320];
#ifndef ZUI_MINIMAL
static uint8_t pointer_under[64], pointer_visible;
#endif
static uint16_t saved[7];
static uint16_t stride;
static gfx_context gfx;
static zui ui;

static void transfer(uint8_t page, uint16_t offset, void *buffer, uint16_t size, uint8_t store) {
    __asm__("di");
    page0 = page;
    if (store) memcpy((void *)offset, buffer, size);
    else memcpy(buffer, (void *)offset, size);
    page0 = os;
    __asm__("ei");
}

static void span(void *target, uint16_t x, uint16_t y, const uint8_t *data, uint16_t w) {
    uint16_t a = y * stride + x, offset = a & 16383, first = 16384 - offset;
    uint8_t page = BITMAP + (a >> 14);
    (void)target;
    if (w > first) {
        transfer(page++, offset, (void *)data, first, 1);
        data += first;
        w -= first;
        offset = 0;
    }
    transfer(page, offset, (void *)data, w, 1);
}

static void fill(void *target, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t color) {
    memset(row, color, w);
    while (h--) span(target, x, y++, row, w);
}

/* Reuse the bitmap data, not the suite preset or its colors/layout. */
static const uint8_t glyphs[][7] = {
#include "../src/glyph5x7.inc"
};
static const zui_layout layouts[] = {
  {256,240,{0,0,256,11},{24,12,160,160},{0,12,24,160},{184,12,72,160},{0,172,256,60},{0,232,256,8},{16,38,224,154}},
  {320,200,{0,0,320,11},{24,12,160,160},{0,12,24,160},{184,12,136,160},{0,172,320,20},{0,192,320,8},{24,23,272,154}}
};
static const zui_theme theme = {
  {249,250,251,252,253,254}, {0x0843,0x3a28,0x858e,0xffff,0xff00,0xf880},
  {&glyphs[0][0],' ','z','?',5,7,6,ZUI_FONT_ROWS}, layouts, 2
};
static const zui_renderer renderer = {fill, span, 0};
#ifndef ZUI_MINIMAL
static void paint_dialog(void) {
    const zui_rect *modal = &ui.layout->modal;
    static zui_rect field, ok, cancel;
    field.x = modal->x+12; field.y = modal->y+48;
    field.w = modal->w-24; field.h = 13;
    ok.x = field.x; ok.y = field.y+28; ok.w = 84; ok.h = 12;
    cancel.x = ok.x+94; cancel.y = ok.y; cancel.w = 88; cancel.h = 12;
    zui_dialog(&ui,*modal,"EDIT SAMPLE PATH");
    zui_field_title(&ui,field.x,field.y-10,"PATH (NOT WRITTEN TO DISK)",1);
    zui_field(&ui,field,draft,24,1);
    zui_button(&ui,ok,"OK [ENTER]",1);
    zui_button(&ui,cancel,"CANCEL [ESC]",0);
}
#endif
static void paint(void) {
    const zui_layout *l = ui.layout;
    const uint8_t *c = theme.index;
    zui_rect all = {0,0,l->width,l->height}, edge = {l->width-3,l->height-3,6,6};
    zui_rect menu = {4,12,84,12};
    uint8_t i;
    zui_fill(&ui, all, c[ZUI_BG]);
#ifndef ZUI_MINIMAL
    static const char *const headings[] = {"FILE", "DEMO"};
    zui_heading(&ui,l->header,4,2,48,headings,2);
#else
    zui_label(&ui, 4, 3, "MINIMAL", c[ZUI_WHITE], c[ZUI_PANEL]);
#endif
    zui_frame(&ui, l->canvas, c[ZUI_EDGE]);
    for (i=0; i<16; ++i) {
        zui_rect cell = {25 + i*9, 13 + i*9, 8,8};
        zui_fill(&ui, cell, c[ZUI_ACCENT]);
    }
    zui_frame(&ui, l->side, c[ZUI_EDGE]);
    zui_fill(&ui, l->strip, c[ZUI_PANEL]);
    zui_fill(&ui,l->status,c[ZUI_PANEL]);
    zui_label(&ui, 4, l->status.y, "F10 MENU  M MODE  R CURSOR  Q QUIT", c[ZUI_WHITE], c[ZUI_PANEL]);
    zui_fill(&ui, edge, c[ZUI_WARNING]);
#ifndef ZUI_MINIMAL
    for (i=0; i<5; ++i) {
        zui_rect swatch = {8+i*14,l->strip.y+3,12,12};
        zui_swatch(&ui, swatch, c[i+1], !i, i==2);
    }
    if (demo_state == 1) {
        zui_menu_rect(&ui,&menu,4,98,0,1);
        zui_menu_row(&ui,menu,"EDIT PATH",0,0,!selected);
        menu.y += ZUI_MENU_ROW_HEIGHT;
        zui_menu_row(&ui,menu,"SWITCH MODE",0,0,selected);
    } else if (demo_state == 2) {
        paint_dialog();
    }
#else
    zui_button(&ui, menu, "BUTTON", 1);
#endif
}

#ifndef ZUI_MINIMAL
static void cursor_transfer(void *target, uint16_t x, uint16_t y, uint8_t w, uint8_t h,
                            uint8_t *data, uint8_t store) {
    uint16_t a = y * stride + x;
    (void)target;
    while (h--) {
        uint16_t offset = a & 16383, first = 16384 - offset;
        uint8_t page = BITMAP + (a >> 14);
        if (w > first) {
            transfer(page,offset,data,first,store);
            transfer(page+1,0,data+first,w-first,store);
        } else transfer(page,offset,data,w,store);
        data += 8;
        a += stride;
    }
}

static void edge_pointer(void) {
    zui_pointer8(&ui, ui.layout->width - 3, ui.layout->height - 3,
                 !pointer_visible, pointer_under, cursor_transfer);
    pointer_visible ^= 1;
}
#endif

static void set_mode(void) {
    uint8_t border = 255;
    uint16_t border_rgb = 0xf81f;
    stride = narrow ? 256 : 320;
    gfx_enable_screen(0);
    gfx_initialize(narrow ? ZVB_CTRL_VID_MODE_BITMAP_256_MODE : ZVB_CTRL_VID_MODE_BITMAP_320_MODE, &gfx);
    zui_init(&ui, &theme, &renderer, 0, stride, narrow ? 240 : 200, row, sizeof(row));
    transfer(BITMAP+3,16383,&border,1,1);
    transfer(VIDEO,VID_MEM_PALETTE_OFFSET + 249*2,(void *)theme.rgb565,12,1);
    transfer(VIDEO,VID_MEM_PALETTE_OFFSET + 255*2,&border_rgb,2,1);
    paint();
    gfx_enable_screen(1);
}

void demo_ready(void) {
    /* A stable native emulator checkpoint at the start of each input poll. */
    __asm__("nop");
}
int main(void) {
    uint8_t key, released = 0, running = 1;
    os = read_page;
    if (ioctl(DEV_STDIN, KB_CMD_SET_MODE, (void *)(KB_MODE_RAW | KB_READ_NON_BLOCK))) return 1;
    transfer(VIDEO,VID_MEM_PALETTE_OFFSET + 249*2,saved,sizeof(saved),0);
    set_mode();
    while (running) {
        uint8_t keys[16], i;
        uint16_t size = sizeof(keys);
        demo_ready();
        if (read(DEV_STDIN,keys,&size)) continue;
        for (i=0; i<size; ++i) {
            key = keys[i];
            if (key == KB_RELEASED) { released = 1; continue; }
            if (released) { released = 0; continue; }
#ifndef ZUI_MINIMAL
            if (key == 'r' && demo_state != 2) { edge_pointer(); continue; }
            if (pointer_visible) edge_pointer();
#endif
#ifndef ZUI_MINIMAL
            if (demo_state == 2) {
                uint8_t n = strlen(draft);
                if (key == '\n') { strcpy(path,draft); demo_state = 0; }
                else if (key == KB_ESC) demo_state = 0;
                else if ((key == 8 || key == 127) && n) draft[n-1] = 0;
                else if (key >= 32 && key < 127 && n < sizeof(draft)-1) {
                    draft[n] = key; draft[n+1] = 0;
                }
                paint();
                continue;
            }
            if (demo_state == 1 && (key == KB_UP_ARROW || key == KB_DOWN_ARROW)) {
                selected ^= 1; paint(); continue;
            }
            if (key == '\n' && demo_state == 1) {
                if (selected) { narrow ^= 1; demo_state = 0; set_mode(); }
                else { strcpy(draft,path); demo_state = 2; paint(); }
                continue;
            }
            if (key == KB_F10) { selected = 0; demo_state = 1; paint(); }
            else if (key == KB_ESC) { demo_state = 0; paint(); }
            else
#endif
            if (key == 'm') { narrow ^= 1; demo_state = 0; set_mode(); }
            else if (key == 'q') running = 0;
        }
    }
    transfer(VIDEO,VID_MEM_PALETTE_OFFSET + 249*2,saved,sizeof(saved),1);
    ioctl(DEV_STDOUT, CMD_RESET_SCREEN, 0);
    ioctl(DEV_STDIN, KB_CMD_SET_MODE, (void *)KB_MODE_COOKED);
    return 0;
}
