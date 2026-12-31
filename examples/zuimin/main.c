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

static uint8_t os;
static uint8_t row[320];
static uint16_t saved[7];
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
    uint16_t a = y * 320u + x, offset = a & 16383, first = 16384 - offset;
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

/* Custom palette and layouts, with the optional built-in font from the core. */
static const zui_layout layouts[] = {
  {320,200,{0,0,320,11},{24,12,160,160},{0,12,24,160},{184,12,136,160},{0,172,320,20},{0,192,320,8},{24,23,272,154}}
};
static const zui_theme example_theme = {
  {249,250,251,252,253,254}, {0x2105,0x3949,0x61ed,0xff9c,0x9e4c,0xf64a},
  ZUI_FONT5X7, layouts, 1
};
static const zui_renderer renderer = {fill, span, 0};

static void paint(void) {
    const zui_layout *l = ui.layout;
    const uint8_t *c = ui.theme->index;
    zui_rect all = {0, 0, l->width, l->height};
    zui_fill(&ui, all, c[ZUI_BG]);
    zui_fill(&ui, l->header, c[ZUI_PANEL]);
    zui_status(&ui);
    zui_rect panel = {(l->width-160)/2, (l->height-68)/2, 160, 68};
    zui_rect active = {panel.x+12, panel.y+36, 68, 14};
    zui_rect idle = {panel.x+88, panel.y+36, 60, 14};
    zui_label(&ui, 4, 2, "ZEAL UI MINIMAL", c[ZUI_WHITE], c[ZUI_PANEL]);
    zui_fill(&ui, panel, c[ZUI_PANEL]);
    zui_frame(&ui, panel, c[ZUI_EDGE]);
    zui_label(&ui, panel.x+12, panel.y+14, "CUSTOM THEME", c[ZUI_ACCENT], c[ZUI_PANEL]);
    zui_button(&ui, active, "ACTIVE", 1);
    zui_button(&ui, idle, "IDLE", 0);
    zui_label(&ui, 4, l->status.y, "Q QUIT", c[ZUI_WHITE], c[ZUI_PANEL]);
}


static void set_mode(void) {
    uint8_t border = 255;
    uint16_t border_rgb = 0;
    gfx_enable_screen(0);
    gfx_initialize(ZVB_CTRL_VID_MODE_BITMAP_320_MODE, &gfx);
    zui_init(&ui, &example_theme, &renderer, 0, 320, 200, row, sizeof(row));
    transfer(BITMAP+3,16383,&border,1,1);
    transfer(VIDEO, VID_MEM_PALETTE_OFFSET + example_theme.index[ZUI_BG]*2,
             (void *)example_theme.rgb565, sizeof(example_theme.rgb565), 1);
    transfer(VIDEO, VID_MEM_PALETTE_OFFSET + border*2, &border_rgb, sizeof(border_rgb), 1);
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
            if (key == 'q') running = 0;
        }
    }
    transfer(VIDEO,VID_MEM_PALETTE_OFFSET + 249*2,saved,sizeof(saved),1);
    ioctl(DEV_STDOUT, CMD_RESET_SCREEN, 0);
    ioctl(DEV_STDIN, KB_CMD_SET_MODE, (void *)KB_MODE_COOKED);
    return 0;
}
