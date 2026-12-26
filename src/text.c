#include "zeal_ui.h"

/* Packed 5x7 rows keep the hot renderer small on Z80. The glyph and colors
 * still come from the supplied theme. No VideoBoard assumptions. */
#ifdef __SDCC
static void emit_line5(uint8_t n, const uint8_t **glyph, uint8_t *dest,
                       uint8_t ink, uint8_t paper) __naked
{
    (void)n;(void)glyph;(void)dest;(void)ink;(void)paper;
    __asm
        push ix
        push de
        pop ix
        ld hl,#4
        add hl,sp
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld b,(hl)
        inc hl
        ld c,(hl)
    zui_emit_next:
        push af
        ld l,0(ix)
        ld h,1(ix)
        ld a,(hl)
        inc hl
        ld 0(ix),l
        ld 1(ix),h
        inc ix
        inc ix
        add a,a
        add a,a
        add a,a
        ld h,a
        .rept 5
        sla h
        ld a,c
        jr nc,.+3
        ld a,b
        ld (de),a
        inc de
        .endm
        ld a,c
        ld (de),a
        inc de
        pop af
        dec a
        jr nz,zui_emit_next
        pop ix
        pop hl
        pop bc
        pop bc
        jp (hl)
    __endasm;
}
#else
static void emit_line5(uint8_t n, const uint8_t **glyph, uint8_t *dest,
                       uint8_t ink, uint8_t paper)
{
    for (uint8_t i=0; i<n; ++i) {
        uint8_t bits = *glyph[i]++;
        for (uint8_t mask=16; mask; mask >>= 1) *dest++ = bits & mask ? ink : paper;
        *dest++ = paper;
    }
}
#endif

static void label5(const zui *ui, int16_t x, int16_t y, const char *text, uint8_t ink, uint8_t paper)
{
    const zui_font *f = &ui->theme->font;
    const uint8_t *glyph[53];
    uint8_t n = 0, line, max = (ui->layout->width - x)/6;
    while (*text && n < max) {
        uint8_t c = *text++;
        if (c < f->first || c > f->last) c = f->fallback;
        glyph[n++] = f->columns + (uint16_t)(c-f->first)*7;
    }
    if (n) {
        uint16_t bytes = (uint16_t)n * 6;
        for (line = 0; line < 7; ++line) {
            emit_line5(n,glyph,ui->row,ink,paper);
            ui->renderer->write(ui->target,x,y+line,ui->row,bytes);
        }
    }
}

void zui_label(const zui *ui, int16_t x, int16_t y, const char *text, uint8_t ink, uint8_t paper)
{
    const zui_font *font = &ui->theme->font;
    const int16_t width = ui->layout->width;
    const int16_t dest = x < 0 ? 0 : x;
    uint8_t line;
    if (!text || dest >= width || y >= (int16_t)ui->layout->height || y <= -(int16_t)font->height)
        return;
    if (x >= 0 && y >= 0 && y <= (int16_t)ui->layout->height - 7 &&
        font->storage == ZUI_FONT_ROWS && font->width == 5 && font->height == 7 && font->advance == 6) {
        label5(ui, x, y, text, ink, paper);
        return;
    }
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
            if (font->storage == ZUI_FONT_ROWS) {
                glyph = font->columns + (uint16_t)(c-font->first)*font->height;
            } else {
                glyph = font->columns + (uint16_t)(c-font->first)*font->width;
            }
            for (col = 0; col < font->advance; ++col, ++left) {
                if (left >= 0) {
                    uint8_t set = 0;
                    if (col < font->width) {
                        if (font->storage == ZUI_FONT_ROWS) set = glyph[line] & (1u << (font->width - 1 - col));
                        else set = glyph[col] & bit;
                    }
                    ui->row[n++] = set ? ink : paper;
                }
            }
        }
        if (n) ui->renderer->write(ui->target, dest, y + line, ui->row, n);
    }
}
