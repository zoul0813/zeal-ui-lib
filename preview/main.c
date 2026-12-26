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

/* The demo owns these four glyphs; unsupported characters map to D. */
static const uint8_t glyphs[] = {30,5,30,  31,21,10,  14,17,17,  31,17,14};
static const zui_layout layouts[] = {
  {256,240,{0,0,256,11},{24,12,160,160},{0,12,24,160},{184,12,72,160},{0,172,256,60},{0,232,256,8},{16,38,224,154}},
  {320,200,{0,0,320,11},{24,12,160,160},{0,12,24,160},{184,12,136,160},{0,172,320,20},{0,192,320,8},{24,23,272,154}}
};
static const zui_theme theme = {
  {249,250,251,252,253,254}, {0x0843,0x3a28,0x858e,0xffff,0xff00,0xf880},
  {glyphs,'A','D','D',3,5,5,ZUI_FONT_COLUMNS}, layouts, 2
};
static const zui_renderer renderer = {fill, span, 0};
static void paint(void) {
    const zui_layout *l = ui.layout;
    const uint8_t *c = theme.index;
    zui_rect all = {0,0,l->width,l->height}, edge = {l->width-3,l->height-3,6,6};
    zui_rect menu = {4,11,76,24};
    uint8_t i;
    zui_fill(&ui, all, c[ZUI_BG]);
#ifndef ZUI_MINIMAL
    static const char *const headings[] = {"ABC", "BAD"};
    zui_heading(&ui,l->header,4,3,24,headings,2);
#else
    zui_label(&ui, 4, 3, "ABCD", c[ZUI_WHITE], c[ZUI_PANEL]);
#endif
    zui_frame(&ui, l->canvas, c[ZUI_EDGE]);
    for (i=0; i<16; ++i) {
        zui_rect cell = {25 + i*9, 13 + i*9, 8,8};
        zui_fill(&ui, cell, c[ZUI_ACCENT]);
    }
    zui_frame(&ui, l->side, c[ZUI_EDGE]);
    zui_fill(&ui, l->strip, c[ZUI_PANEL]);
    zui_label(&ui, 4, l->status.y+1, "DCBA", c[ZUI_WHITE], c[ZUI_BG]);
    zui_fill(&ui, edge, c[ZUI_WARNING]);
#ifndef ZUI_MINIMAL
    for (i=0; i<5; ++i) {
        zui_rect swatch = {8+i*14,l->strip.y+3,12,12};
        zui_swatch(&ui, swatch, c[i+1], !i, i==2);
    }
    if (demo_state == 1) {
        zui_button(&ui, menu, "ABC", 1);
    } else if (demo_state == 2) {
        zui_dialog(&ui, l->modal, "BAD");
    }
#else
    zui_button(&ui, menu, "ABC", 1);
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
            if (key == 'r') { edge_pointer(); continue; }
            if (pointer_visible) edge_pointer();
#endif
            if (key == 'm') { narrow ^= 1; demo_state = 0; set_mode(); }
            else if (key == KB_F10) { demo_state = 1; paint(); }
            else if (key == '\n' && demo_state == 1) { demo_state = 2; paint(); }
            else if (key == KB_ESC) { demo_state = 0; paint(); }
            else if (key == 'q') running = 0;
        }
    }
    transfer(VIDEO,VID_MEM_PALETTE_OFFSET + 249*2,saved,sizeof(saved),1);
    ioctl(DEV_STDOUT, CMD_RESET_SCREEN, 0);
    ioctl(DEV_STDIN, KB_CMD_SET_MODE, (void *)KB_MODE_COOKED);
    return 0;
}
