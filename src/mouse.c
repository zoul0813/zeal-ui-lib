#include "zeal_ui_mouse.h"

void zui_mouse_open(zui_mouse *mouse, const zui *ui, zui_cursor_io transfer)
{
    mouse->ui = ui;
    mouse->transfer = transfer;
    mouse->device = open(MOUSE_DEVICE_NAME, O_RDONLY);
    mouse->x = ui->layout->width / 2;
    mouse->y = ui->layout->height / 2;
    mouse->buttons = mouse->visible = 0;
}

void zui_mouse_hide(zui_mouse *mouse)
{
    if (!mouse->visible) return;
    zui_pointer8(mouse->ui, mouse->x, mouse->y, 0, mouse->backing, mouse->transfer);
    mouse->visible = 0;
}

void zui_mouse_show(zui_mouse *mouse)
{
    if (mouse->visible || mouse->device < 0) return;
    zui_pointer8(mouse->ui, mouse->x, mouse->y, 1, mouse->backing, mouse->transfer);
    mouse->visible = 1;
}

void zui_mouse_close(zui_mouse *mouse)
{
    zui_mouse_hide(mouse);
    if (mouse->device >= 0) close(mouse->device);
    mouse->device = -1;
    mouse->buttons = 0;
}

static uint16_t move(uint16_t position, int16_t delta, uint16_t size)
{
    if (delta < -(int16_t)position) return 0;
    if (delta >= (int16_t)(size - position)) return size - 1;
    return position + delta;
}

uint8_t zui_mouse_poll(zui_mouse *mouse)
{
    zos_mouse_state_t state;
    uint16_t size = sizeof(state);
    uint8_t buttons;
    if (mouse->device < 0) return 0;
    if (read(mouse->device, &state, &size) || size != sizeof(state)) {
        zui_mouse_close(mouse);
        return 0;
    }
    buttons = state.buttons.raw & (MOUSE_BTN_LEFT | MOUSE_BTN_RIGHT);
    if (!state.x_axis && !state.y_axis && buttons == mouse->buttons) return 0;
    zui_mouse_hide(mouse);
    mouse->x = move(mouse->x, state.x_axis, mouse->ui->layout->width);
    mouse->y = move(mouse->y, state.y_axis, mouse->ui->layout->height);
    mouse->buttons = buttons;
    return 1;
}
