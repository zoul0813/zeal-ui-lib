#include "zeal_ui_suite.h"

/* Sprite-editor bitmap lettering at a4e0008, transposed to packed rows. */
static const uint8_t glyphs[][7] = {
#include "glyph5x7.inc"
};

static const zui_layout layouts[] = {
    {256,240,{0,0,256,11},{24,12,160,160},{0,12,24,160},{184,12,72,160},
        {0,172,256,60},{0,232,256,8},{16,38,224,154}},
    {320,200,{0,0,320,11},{24,12,160,160},{0,12,24,160},{184,12,136,160},
        {0,172,320,20},{0,192,320,8},{24,23,272,154}}
};

const zui_theme zui_suite_theme = {
    {250,251,252,253,254,255}, {0x10c5,0x21a9,0x42ae,0xef9e,0x46f7,0xfe67},
    {&glyphs[0][0],32,122,'?',5,7,6,ZUI_FONT_ROWS}, layouts, sizeof(layouts)/sizeof(layouts[0])
};
