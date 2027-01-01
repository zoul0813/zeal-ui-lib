#include "zeal_ui_keyboard.h"
#include <assert.h>
#include <zos_keyboard.h>

static void release(zui_keyboard *keyboard, uint8_t key) {
    assert(!zui_keyboard_feed(keyboard, KB_RELEASED));
    zui_keyboard_feed(keyboard, key);
    assert(keyboard->released);
}

int main(void) {
    zui_keyboard keyboard = {0};
    assert(zui_keyboard_text(&keyboard, '`') == '`');
    assert(!zui_keyboard_feed(&keyboard, KB_LEFT_SHIFT));
    assert(!zui_keyboard_feed(&keyboard, KB_RIGHT_SHIFT));
    release(&keyboard, KB_LEFT_SHIFT);
    assert((keyboard.modifiers & ZUI_KEY_SHIFT) && zui_keyboard_text(&keyboard, '`') == '~');
    assert(zui_keyboard_text(&keyboard, '1') == '!');
    assert(zui_keyboard_text(&keyboard, KB_NUMPAD_1) == '1');
    release(&keyboard, KB_RIGHT_SHIFT);
    assert(!(keyboard.modifiers & ZUI_KEY_SHIFT));

    assert(!zui_keyboard_feed(&keyboard, KB_CAPS_LOCK));
    assert(!zui_keyboard_feed(&keyboard, KB_CAPS_LOCK));
    assert(zui_keyboard_text(&keyboard, 'a') == 'A');
    assert(zui_keyboard_text(&keyboard, '`') == '`');
    release(&keyboard, KB_CAPS_LOCK);
    zui_keyboard_feed(&keyboard, KB_LEFT_SHIFT);
    assert(zui_keyboard_text(&keyboard, 'a') == 'a');
    release(&keyboard, KB_LEFT_SHIFT);

    zui_keyboard_feed(&keyboard, KB_LEFT_CTRL);
    zui_keyboard_feed(&keyboard, KB_RIGHT_CTRL);
    release(&keyboard, KB_RIGHT_CTRL);
    assert((keyboard.modifiers & ZUI_KEY_CTRL));
    release(&keyboard, KB_LEFT_CTRL);
    assert(!(keyboard.modifiers & ZUI_KEY_CTRL));

    assert(zui_keyboard_feed(&keyboard, KB_NUMPAD_ENTER) == '\n');
    assert(!keyboard.released);
    assert(!zui_keyboard_feed(&keyboard, KB_RELEASED));
    assert(zui_keyboard_feed(&keyboard, KB_NUMPAD_ENTER) == '\n');
    assert(keyboard.released);
    assert(zui_keyboard_keypad(KB_NUMPAD_DOT) == '.');
    assert(!zui_keyboard_text(&keyboard, KB_LEFT_ARROW));
}
