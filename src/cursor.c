#include "zeal_ui.h"
#include <string.h>

/* Arrow silhouette and light interior. The hotspot is the upper-left tip. */
static const uint8_t arrow[][2] = {
    {0x80, 0x00}, {0xc0, 0x00}, {0xe0, 0x40}, {0xf0, 0x60},
    {0xf8, 0x70}, {0xf8, 0x40}, {0xdc, 0x08}, {0x0c, 0x00}
};

static void cursor_row(uint8_t *row, uint8_t w, uint8_t y, const uint8_t *colors)
{
    uint8_t mask = 0x80;
    for (uint8_t x = 0; x < w; ++x, mask >>= 1)
        if (arrow[y][0] & mask)
            row[x] = colors[arrow[y][1] & mask ? ZUI_WHITE : ZUI_BG];
}

void zui_pointer8(const zui *ui, uint16_t x, uint16_t y, uint8_t show,
                  uint8_t backing[64], zui_cursor_io transfer)
{
    uint8_t j, w, h;
    uint8_t *row;
    const uint8_t *c = ui->theme->index;
    if (!transfer || x >= ui->layout->width || y >= ui->layout->height) return;
    w = ui->layout->width - x < 8 ? ui->layout->width - x : 8;
    h = ui->layout->height - y < 8 ? ui->layout->height - y : 8;
    if (!show) {
        transfer(ui->target,x,y,w,h,backing,1);
        return;
    }
    transfer(ui->target,x,y,w,h,backing,0);
    /* The normal renderer scanline is idle during a cursor operation. Use
     * its first 64 bytes for the blended block rather than another buffer. */
    if (ui->layout->width < 64) {
        /* Tiny viewports can provide less than 64 bytes of row scratch. */
        uint8_t small[8];
        for (j=0; j<h; ++j) {
            memcpy(small,backing+(j<<3),w);
            cursor_row(small,w,j,c);
            transfer(ui->target,x,y+j,w,1,small,1);
        }
        return;
    }
    row = ui->row;
    memcpy(row,backing,h << 3);
    for (j=0; j<h; ++j) {
        cursor_row(row,w,j,c);
        row += 8;
    }
    transfer(ui->target,x,y,w,h,ui->row,1);
}
