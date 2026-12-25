#include "zeal_ui.h"

void zui_label(const zui *ui, int16_t x, int16_t y, const char *text, uint8_t ink, uint8_t paper)
{
    const zui_font *font = &ui->theme->font;
    const int16_t width = ui->layout->width;
    const int16_t dest = x < 0 ? 0 : x;
    uint8_t line;
    if (!text || dest >= width || y >= (int16_t)ui->layout->height || y <= -(int16_t)font->height)
        return;
    for (line = 0; line < font->height && y + line < (int16_t)ui->layout->height; ++line) {
        const char *p = text;
        int16_t left = x, n = 0;
        uint8_t bit = 1u << line;
        if (y + line < 0) continue;
        /* Preserve sprite text semantics: only emit glyphs that fit on the right. */
        while (*p && left <= width - font->advance) {
            uint8_t c = *p++, col;
            const uint8_t *glyph;
            if (c < font->first || c > font->last) c = font->fallback;
            glyph = font->columns + (uint16_t)(c - font->first) * font->width;
            for (col = 0; col < font->advance; ++col, ++left) {
                if (left >= 0)
                    ui->row[n++] = col < font->width && (glyph[col] & bit) ? ink : paper;
            }
        }
        if (n) ui->renderer->write(ui->target, dest, y + line, ui->row, n);
    }
}
