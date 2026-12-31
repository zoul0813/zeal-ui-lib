"""Generate a disposable, native companion preview; not a full conversion."""
import io
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile

kind, sprite, source, out = sys.argv[1:]
sprite, source, out = map(Path, (sprite, source, out))
base, program, video, app = {
    'tilemap': ('3944d7182e82b76ae69bc9b6cc72cee11f8c6466', 'ztme', 'screen.c', 'main.c'),
    'font': ('e6765de92642b811aa39f1a7b136b398625ff819', 'zfe', 'video.c', 'main.c'),
}[kind]
lib = Path(__file__).resolve().parents[2]
out.mkdir()
(out / 'bin').mkdir(exist_ok=True)
with tarfile.open(fileobj=io.BytesIO(subprocess.check_output(
        ['git', '-C', str(source), 'archive', base]))) as archive:
    archive.extractall(out, filter='data')
shutil.copytree(lib, out/'zui', ignore=shutil.ignore_patterns('.git', 'build', 'bin', 'tests'))
sprite_video = subprocess.check_output(['git', '-C', str(sprite), 'show',
    'a4e0008f5305c0b75b4d9faf1f4bdec25a7b7eab:src/video.c'], text=True)
font = re.search(r'static const byte font\[\]\[5\] = .*?};', sprite_video, re.S)[0]
(out/'src/preview_ui.h').write_text('''#include "zeal_ui.h"
void preview_button(uint16_t x, uint8_t y, uint16_t w, const char *text, uint8_t active);
void preview_dialog(uint16_t x, uint8_t y, uint16_t w, uint8_t h, const char *title);
''')
cmake = out/'CMakeLists.txt'
cmake.write_text(cmake.read_text().replace(f'zos_add_outputs({program})',
    f'''add_subdirectory(zui)
add_dependencies({program} zeal_ui)
target_include_directories({program} PRIVATE zui/include)
target_link_libraries({program} PRIVATE "-k ${{CMAKE_CURRENT_BINARY_DIR}}/zui" "-l zeal_ui.lib")
zos_add_outputs({program})'''))

if kind == 'font':
    with cmake.open('a') as stream:
        stream.write('''\nadd_dependencies(filetest zeal_ui)
target_include_directories(filetest PRIVATE zui/include)
target_link_libraries(filetest PRIVATE "-k ${CMAKE_CURRENT_BINARY_DIR}/zui" "-l zeal_ui.lib")
''')

def replace_body(s, sig, body):
    x = s.index(sig)
    y = s.index('\n}', x) + 2
    return s[:x] + body + s[y:]

v = out/'src'/video
s = v.read_text()
if kind == 'tilemap':
    s = s.replace('    static const u16 ui[]={0x10c5,0x21a9,0x42ae,0xef9e,0x46f7,0xfe67};\n', '')
    s = s.replace('(void *)ui, sizeof(ui)', '(void *)preview_theme.rgb565, sizeof(preview_theme.rgb565)')
    s = s.replace('void screen_init(void) {', 'void screen_init(void) {\n    preview_init();')
    s = s[:s.index('// Same font, transposed')] + s[s.index('// Fast path for'):]
    color, rect, span = 'u8', 'rect', 'row(y * 320u + x, data, w);'
    scratch, setup = 'preview_row', 'static uint8_t preview_row[320];'
else:
    s = s.replace('    static const word theme[] = {0x10c5, 0x21a9, 0x42ae, 0xef9e, 0x46f7, 0xfe67};\n', '')
    s = s.replace('(void *)theme, sizeof(theme)', '(void *)preview_theme.rgb565, sizeof(preview_theme.rgb565)')
    s = s.replace('void video_start(void) {', 'void video_start(void) {\n    preview_init();')
    s = s[:s.index('/* Original 5x7 UI lettering.')] + s[s.index('char *decimal'):]
    color, rect, span = 'byte', 'box', 'span(x, y, data, w);'
    scratch, setup = 'line', ''
front = font.replace('const byte', 'const uint8_t') + '''
static const zui_layout layout = {320, 200};
static const zui_theme preview_theme = {
    {250,251,252,253,254,255}, {0x10c5,0x21a9,0x42ae,0xef9e,0x46f7,0xfe67},
    {&font[0][0],32,122,'?',5,7,6,ZUI_FONT_COLUMNS}, &layout,1
};
static void preview_init(void);
'''
s = '#include "preview_ui.h"\n' + front + s
s += f'''
{setup}
static zui ui;
static void adapter_fill(void *target, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t c) {{
    (void)target;
    {rect}(x, y, w, h, c);
}}
static void adapter_write(void *target, uint16_t x, uint16_t y, const uint8_t *data, uint16_t w) {{
    (void)target;
    {span}
}}
static const zui_renderer adapter = {{adapter_fill, adapter_write}};
static void preview_init(void) {{ zui_init(&ui, &preview_theme, &adapter, 0, 320, 200, {scratch}, 320); }}
void {'text' if kind == 'tilemap' else 'label'}(uint16_t x, uint8_t y, const char *s, {color} ink, {color} paper) {{
    zui_label(&ui, x, y, s, ink, paper);
}}
void preview_button(uint16_t x, uint8_t y, uint16_t w, const char *text, uint8_t active) {{
    zui_rect area = {{x, y, w, 12}};
    zui_button(&ui, area, text, active);
}}
void preview_dialog(uint16_t x, uint8_t y, uint16_t w, uint8_t h, const char *title) {{
    zui_rect area = {{x, y, w, h}};
    zui_dialog(&ui, area, title);
}}
'''
v.write_text(s)
u = out/'src'/app
s = '#include "preview_ui.h"\n' + u.read_text()
if kind == 'tilemap':
    s = replace_body(s, 'static void panel(', '''static void panel(u8 top,u8 height,const char *title) {
    preview_dialog(8,top,304,height,title);
}''')
    s = s.replace('rect(0,0,320,16,PANEL);', 'rect(0,0,320,11,PANEL);rect(0,11,320,5,BASE);')
    s = s.replace('rect(px,12,width,4,PANEL);', 'rect(px,12,width,4,BASE);')
    s = s.replace('rect(px,py+1,width,11,paper);rect(px,py,width,1,i==choice ? INK : PANEL);',
                  'preview_button(px,py,width,"",i==choice);')
else:
    s = s.replace('{7, 49, 91, 139, 199}', '{27, 69, 111, 159, 219}')
    s = s.replace('label(tab_x[tab] + 1, 5,', 'label(tab_x[tab] + 1, 2,')
    s = s.replace('    box(0, 0, 320, 18, PANEL);\n    for (byte i = 0; i < 5;',
                  '    box(0, 0, 320, 11, PANEL);\n    label(2, 2, "ZFE", MINT, PANEL);\n    for (byte i = 0; i < 5;')
    s = replace_body(s, 'static void frame(', '''static void frame(const char *title) {
    preview_dialog(20, 54, 280, 100, title);
}''')
    x = s.index('static void menu_row(')
    y = s.index('static void go(', x)
    s = s[:x] + '''static word menu_left(void) { return tab_x[menu] > 200 ? 200 : tab_x[menu]; }
static void menu_row(byte i) {
    preview_button(menu_left(), 12 + (i - menu_end[menu]) * 12, 120,
        menu_labels[i], i == selection);
}
static void menu_draw(void) {
    menu_tab(menu, 1);
    for (byte i = menu_end[menu]; i < menu_end[menu + 1]; ++i) menu_row(i);
}
static void menu_restore(void) { canvas(); }
''' + s[y:]
u.write_text(s)
