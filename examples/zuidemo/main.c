#include <stdint.h>
#include <string.h>
#include <zos_sys.h>
#include <zos_vfs.h>
#include <zos_keyboard.h>
#include <zos_video.h>
#include <zvb_gfx.h>
#include <zvb_hardware.h>
#include "zeal_ui.h"
#include "zeal_ui_form.h"
#include "zeal_ui_suite.h"

static const __sfr __banked __at(0xf0) read_page;
static __sfr __at(0xf0) page0;
#define BITMAP (VID_MEM_TILESET_ADDR >> 14)
#define VIDEO (VID_MEM_PHYS_ADDR_START >> 14)

static uint8_t os, narrow;
enum { WORKSPACE, MENU, PATH_FORM, OPTIONS_FORM };
uint8_t demo_state;
static uint8_t selected, shift;
static char path[25] = "sample.zts", draft[25];
enum { INCLUDE_PALETTE, DEPTH, BANK };
static uint8_t options[] = {1, 0, 0}, draft_options[sizeof options];
static const char *const depths[] = {"4 BPP", "8 BPP"};
static const char *const banks[] = {"BANK 0", "BANK 1", "BANK 2"};
static const zui_form_field fields[] = {
    {ZUI_FORM_CHECKBOX, "INCLUDE PALETTE", 0, 0, 0, 0, &draft_options[INCLUDE_PALETTE]},
    {ZUI_FORM_RADIO, "DEPTH", 0, 0, depths, 2, &draft_options[DEPTH]},
    {ZUI_FORM_SELECT, "PALETTE BANK", 0, 0, banks, 3, &draft_options[BANK]}
};
static zui_form options_form = {
    {0, 16, 232, 172}, "TILESET OPTIONS", "TAB NEXT  ENTER OK  ESC CANCEL",
    fields, sizeof fields / sizeof fields[0]
};
static zui_text_dialog path_dialog;
static const zui_form *active_form;
static zui_form_state form_state;
static uint8_t row[320];
static uint8_t pointer_under[64], pointer_visible;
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

static const zui_renderer renderer = {fill, span, 0};
static void open_form(uint8_t form) {
    int16_t x = (ui.layout->width - options_form.area.w) / 2;
    if (form == PATH_FORM) {
        zui_rect area = {x, 50, 232, 94};
        strcpy(draft, path);
        zui_path_dialog_init(&path_dialog, &area, 0, "SAMPLE PATH", draft, sizeof draft);
        path_dialog.form.title = "EDIT SAMPLE PATH";
        active_form = &path_dialog.form;
    } else {
        memcpy(draft_options, options, sizeof options);
        options_form.area.x = x;
        active_form = &options_form;
    }
    memset(&form_state, 0, sizeof form_state);
    demo_state = form;
}

static void paint_overlay(void) {
    zui_rect menu;
    if (demo_state == MENU) {
        zui_menu_rect(&ui, &menu, 4, 116, 0, 1);
        zui_menu_row(&ui, menu, "EDIT PATH", "", 0, selected == 0);
        menu.y += ZUI_MENU_ROW_HEIGHT;
        zui_menu_row(&ui, menu, "SWITCH MODE", "M", 0, selected == 1);
        menu.y += ZUI_MENU_ROW_HEIGHT;
        zui_menu_row(&ui, menu, "OPTIONS", "", 0, selected == 2);
    } else if (demo_state >= PATH_FORM) {
        zui_form_draw(&ui, active_form, &form_state);
    }
}
static void paint_controls(const zui_rect *canvas, const uint8_t *c) {
    int16_t x = canvas->x + 12, y = canvas->y + 14;
    zui_rect active = {x, y+16, 64, 13}, idle = {x+72, y+16, 64, 13};
    zui_rect path_field = {x, y+65, 136, 13}, meter = {x, y+114, 136, 8};
    zui_fill(&ui, *canvas, c[ZUI_PANEL]);
    zui_frame(&ui, *canvas, c[ZUI_EDGE]);
    zui_label(&ui, x, y, "CONTROLS", c[ZUI_ACCENT], c[ZUI_PANEL]);
    zui_button(&ui, active, "ACTIVE", 1);
    zui_button(&ui, idle, "IDLE", 0);
    zui_label(&ui, x, y+52, "SAMPLE PATH", c[ZUI_WHITE], c[ZUI_PANEL]);
    zui_field(&ui, path_field, path, 21, 0);
    zui_label(&ui, x, y+101, "METER", c[ZUI_WHITE], c[ZUI_PANEL]);
    zui_meter(&ui, meter, 90, 0);
}

static void paint_palette(const zui_rect *panel, const uint8_t *c) {
    int16_t x = panel->x + 8, y = panel->y + 14;
    const char *palette_status = options[INCLUDE_PALETTE] ? "PAL ON" : "PAL OFF";
    zui_rect swatch = {x, y+16, 14, 14};
    zui_fill(&ui, *panel, c[ZUI_PANEL]);
    zui_frame(&ui, *panel, c[ZUI_EDGE]);
    zui_label(&ui, x, y, "PALETTE", c[ZUI_ACCENT], c[ZUI_PANEL]);
    for (uint8_t i = 0; i < ZUI_ROLES; ++i) {
        zui_swatch(&ui, swatch, c[i], 0, i == ZUI_ACCENT);
        swatch.x += 18;
        if (i == 2) {
            swatch.x = x;
            swatch.y += 18;
        }
    }
    zui_label(&ui, x, y+66, depths[options[DEPTH]], c[ZUI_WHITE], c[ZUI_PANEL]);
    zui_label(&ui, x, y+80, banks[options[BANK]], c[ZUI_WHITE], c[ZUI_PANEL]);
    zui_label(&ui, x, y+94, palette_status, c[ZUI_WHITE], c[ZUI_PANEL]);
}

static void paint(void) {
    const zui_layout *l = ui.layout;
    const uint8_t *c = ui.theme->index;
    zui_rect all = {0, 0, l->width, l->height};
    zui_fill(&ui, all, c[ZUI_BG]);
    zui_fill(&ui, l->header, c[ZUI_PANEL]);
    zui_status(&ui);
    zui_rect tab = {4, 0, 66, 11};
    zui_menu_tab(&ui, tab, "DEMO", demo_state == MENU);
    zui_label(&ui, 80, 2, "ZEAL UI SUITE", c[ZUI_ACCENT], c[ZUI_PANEL]);
    paint_controls(&l->canvas, c);
    paint_palette(&l->side, c);
    zui_label(&ui, 4, l->status.y, "F10 MENU  M MODE  R CURSOR  Q QUIT", c[ZUI_WHITE], c[ZUI_PANEL]);
    paint_overlay();
}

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

static void form_key(uint8_t key) {
    uint8_t event = ZUI_FORM_TYPE;
    switch (key) {
    case '\t': event = shift ? ZUI_FORM_PREV : ZUI_FORM_NEXT; break;
    case '\b': event = ZUI_FORM_BACKSPACE; break;
    case KB_DELETE: event = ZUI_FORM_CLEAR; break;
    case '\n': event = ZUI_FORM_ENTER; break;
    case KB_ESC: event = ZUI_FORM_ESCAPE; break;
    case KB_UP_ARROW: event = ZUI_FORM_UP; break;
    case KB_DOWN_ARROW: event = ZUI_FORM_DOWN; break;
    case KB_LEFT_ARROW: event = ZUI_FORM_LEFT; break;
    case KB_RIGHT_ARROW: event = ZUI_FORM_RIGHT; break;
    case ' ':
        if (active_form->fields[form_state.focus].kind != ZUI_FORM_TEXT) event = ZUI_FORM_TOGGLE;
        break;
    default: break;
    }
    uint8_t result = zui_form_key(active_form, &form_state, event, key);
    if (result == ZUI_FORM_ACCEPT) {
        if (demo_state == PATH_FORM) strcpy(path, draft);
        else memcpy(options, draft_options, sizeof options);
    }
    if (result == ZUI_FORM_ACCEPT || result == ZUI_FORM_CANCEL) {
        demo_state = WORKSPACE;
        paint();
    } else if (result == ZUI_FORM_FIELD_CHANGED)
        zui_form_draw_field(&ui, active_form, &form_state, form_state.focus);
    else if (result == ZUI_FORM_REDRAW)
        zui_form_draw(&ui, active_form, &form_state);
}

static void set_mode(void) {
    uint8_t border = 249;
    uint16_t border_rgb = 0;
    stride = narrow ? 256 : 320;
    gfx_enable_screen(0);
    gfx_initialize(narrow ? ZVB_CTRL_VID_MODE_BITMAP_256_MODE : ZVB_CTRL_VID_MODE_BITMAP_320_MODE, &gfx);
    zui_init(&ui, &zui_suite_theme, &renderer, 0, stride, narrow ? 240 : 200, row, sizeof(row));
    transfer(BITMAP+3,16383,&border,1,1);
    transfer(VIDEO, VID_MEM_PALETTE_OFFSET + zui_suite_theme.index[ZUI_BG]*2,
             (void *)zui_suite_theme.rgb565, sizeof(zui_suite_theme.rgb565), 1);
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
            if (key == KB_LEFT_SHIFT || key == KB_RIGHT_SHIFT) {
                uint8_t mask = key == KB_LEFT_SHIFT ? 1 : 2;
                if (released) shift &= ~mask;
                else shift |= mask;
                released = 0;
                continue;
            }
            if (released) { released = 0; continue; }
            if (key == 'r' && demo_state < PATH_FORM) { edge_pointer(); continue; }
            if (pointer_visible) edge_pointer();
            if (demo_state >= PATH_FORM) {
                form_key(key);
                continue;
            }
            if (demo_state == MENU && (key == KB_UP_ARROW || key == KB_DOWN_ARROW)) {
                selected = (selected + (key == KB_UP_ARROW ? 2 : 1)) % 3;
                paint();
                continue;
            }
            if (key == '\n' && demo_state == MENU) {
                if (selected == 1) { narrow ^= 1; demo_state = WORKSPACE; set_mode(); }
                else { open_form(selected == 0 ? PATH_FORM : OPTIONS_FORM); paint(); }
                continue;
            }
            if (key == KB_F10) { selected = 0; demo_state = MENU; paint(); }
            else if (key == KB_ESC) { demo_state = WORKSPACE; paint(); }
            else
            if (key == 'm') { narrow ^= 1; demo_state = WORKSPACE; set_mode(); }
            else if (key == 'q') running = 0;
        }
    }
    transfer(VIDEO,VID_MEM_PALETTE_OFFSET + 249*2,saved,sizeof(saved),1);
    ioctl(DEV_STDOUT, CMD_RESET_SCREEN, 0);
    ioctl(DEV_STDIN, KB_CMD_SET_MODE, (void *)KB_MODE_COOKED);
    return 0;
}
