#ifndef ZEAL_UI_MOUSE_H
#define ZEAL_UI_MOUSE_H

#include "zeal_ui.h"
#include <zos_mouse.h>
#include <zos_vfs.h>

typedef struct {
    const zui *ui;
    zui_cursor_io transfer;
    uint16_t x, y;
    zos_dev_t device;
    uint8_t buttons, visible, backing[64];
} zui_mouse;

/* A missing ZealOS #MOUS device leaves the mouse idle. */
void zui_mouse_open(zui_mouse *, const zui *, zui_cursor_io);
/* On movement or button change, hides the old cursor and updates x/y/buttons. */
uint8_t zui_mouse_poll(zui_mouse *);
void zui_mouse_hide(zui_mouse *);
void zui_mouse_show(zui_mouse *);
void zui_mouse_close(zui_mouse *);
#endif
