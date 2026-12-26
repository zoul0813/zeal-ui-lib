#include "zeal_ui.h"

/* Heading text positions and commands belong to the consumer. */
void zui_heading(const zui *ui, zui_rect band, int16_t x, int16_t y,
                 uint8_t pitch, const char *const *labels, uint8_t count)
{
    const uint8_t *c = ui->theme->index;
    zui_fill(ui, band, c[ZUI_PANEL]);
    while (count--) {
        zui_label(ui, x, y, *labels++, c[ZUI_WHITE], c[ZUI_PANEL]);
        x += pitch;
    }
}

