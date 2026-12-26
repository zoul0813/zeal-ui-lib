#include "zeal_ui.h"

void zui_decimal3(const zui *ui, int16_t x, int16_t y, uint16_t n, uint8_t ink, uint8_t paper)
{
    char s[4];
    uint8_t i = 3;
    s[3] = '\0';
    do {
        s[--i] = '0' + n % 10;
        n /= 10;
    } while (i);
    zui_label(ui, x, y, s, ink, paper);
}
