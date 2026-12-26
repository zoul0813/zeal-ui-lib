#include "zeal_ui.h"
#include <string.h>

void zui_pointer8(const zui *ui, uint16_t x, uint16_t y, uint8_t show,
                  uint8_t backing[64], zui_cursor_io transfer)
{
    uint8_t i, j, w, h;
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
            for (i=0; i<w && i<=j; ++i)
                small[i]=c[!i || i==j || j==7 ? ZUI_BG : ZUI_WHITE];
            transfer(ui->target,x,y+j,w,1,small,1);
        }
        return;
    }
    row = ui->row;
    memcpy(row,backing,h << 3);
    for (j=0; j<h; ++j) {
        row[0] = c[ZUI_BG];
        for (i=1; i<w && i<j; ++i) row[i] = c[j==7 ? ZUI_BG : ZUI_WHITE];
        if (j<w) row[j] = c[ZUI_BG];
        row += 8;
    }
    transfer(ui->target,x,y,w,h,ui->row,1);
}
