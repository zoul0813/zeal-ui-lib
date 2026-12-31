"""Create the disposable text and frame preview from the reference Sprite Editor checkout."""
import io
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile

base = 'a4e0008f5305c0b75b4d9faf1f4bdec25a7b7eab'
source, out = map(Path, sys.argv[1:])
source, out = source.resolve(), out.resolve()
lib = Path(__file__).resolve().parents[2]
assert not out.exists()
out.mkdir()
(out / "bin").mkdir()
with tarfile.open(fileobj=io.BytesIO(subprocess.check_output(
        ['git', '-C', str(source), 'archive', base]))) as archive:
    archive.extractall(out, filter='data')
shutil.copytree(lib, out/'zui', ignore=shutil.ignore_patterns('.git', 'build', 'bin', 'tests'))
cmake = out/'CMakeLists.txt'
cmake.write_text(cmake.read_text().replace('zos_add_outputs(zse)',
    'add_subdirectory(zui)\nadd_dependencies(zse zeal_ui)\ntarget_include_directories(zse PRIVATE zui/include)\ntarget_link_libraries(zse PRIVATE "-k ${CMAKE_CURRENT_BINARY_DIR}/zui" "-l zeal_ui.lib")\nzos_add_outputs(zse)'))
v = out/'src/video.c'
s = v.read_text()
start = s.index('void label(')
end = s.index('\n}', start) + 2
s = '#include "zeal_ui.h"\n' + s[:start] + '''static const zui_layout layout = {320, 200};
static const zui_theme preview_theme = {
  {250, 251, 252, 253, 254, 255},
  {0x10c5, 0x21a9, 0x42ae, 0xef9e, 0x46f7, 0xfe67},
  {&font[0][0], 32, 122, '?', 5, 7, 6, ZUI_FONT_COLUMNS}, &layout, 1
};
static zui ui;
static byte preview_row[320];
static void preview_fill(void *target, word x, word y, word w, word h, byte color) {
  (void)target;
  box(x, y, w, h, color);
}
static void preview_write(void *target, word x, word y, const byte *data, word w) {
  (void)target;
  span(x, y, (byte *)data, w, 1);
}
static const zui_renderer renderer = {preview_fill, preview_write};
void init_preview(void) {
  zui_init(&ui, &preview_theme, &renderer, 0, 320, 200, preview_row, sizeof(preview_row));
}
void label(word x, byte y, const char *s, byte ink, byte paper) {
  zui_label(&ui, x, y, s, ink, paper);
}
void preview_frame(word x, byte y, word w, byte h, byte c) {
  zui_rect r = {x, y, w, h};
  zui_frame(&ui, r, c);
}
void preview_button(word x, byte y, word w, const char *text, byte active) {
  zui_rect r = {x, y, w, 12};
  zui_button(&ui, r, text, active);
}
void preview_dialog(const char *title) {
  zui_rect r = {24, 23, 272, 154};
  zui_dialog(&ui, r, title);
}''' + s[end:]
s = s.replace('void init_memory(void) { os = read_page; }',
              'void init_preview(void);\nvoid init_memory(void) { os = read_page; init_preview(); }')
v.write_text(s)
u = out/'src/ui.c'
s = u.read_text()
start = s.index('static void frame(')
end = s.index('\n}', start) + 2
s = s[:start] + 'void preview_frame(word, byte, word, byte, byte);\n#define frame preview_frame' + s[end:]
start = s.index('static void button(')
end = s.index('\n}', start) + 2
s = s[:start] + ('void preview_button(word, byte, word, const char *, byte);\n'
                 '#define button preview_button') + s[end:]
start = s.index('  box(26, 25, 272, 154, BG);')
end = s.index('  if (mode == HELP)', start)
s = s[:start] + ('  preview_dialog(mode == HELP ? "KEYS" : mode == RGB ? "RGB565" : '
                 'mode == NOTICE ? "ZSE" : names[action]);\n') + s[end:]
s = s.replace('static void dialog(void)', 'void preview_dialog(const char *);\nstatic void dialog(void)')
u.write_text(s)
