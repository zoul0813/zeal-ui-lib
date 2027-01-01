#include "zeal_ui_keyboard.h"
#include <string.h>
#include <zos_keyboard.h>

enum { CAPS_LOCK = 0x10, CAPS_DOWN = 0x20 };

uint8_t zui_keyboard_feed(zui_keyboard *keyboard, uint8_t raw) {
    static const uint8_t masks[] = {1, 0, 4, 2, 0, 8};
    if (raw == KB_RELEASED) {
        keyboard->pending_release = 1;
        return 0;
    }
    uint8_t released = keyboard->pending_release;
    keyboard->pending_release = 0;
    keyboard->released = released;

    if (raw < KB_CAPS_LOCK || raw > KB_RIGHT_CTRL)
        return raw == KB_NUMPAD_ENTER ? '\n' : raw;

    uint8_t modifiers = keyboard->modifiers;
    if (raw == KB_CAPS_LOCK) {
        if (released) modifiers &= ~CAPS_DOWN;
        else if (!(modifiers & CAPS_DOWN)) modifiers = (modifiers ^ CAPS_LOCK) | CAPS_DOWN;
    } else {
        uint8_t mask = masks[raw - KB_LEFT_SHIFT];
        if (!mask) return raw;
        if (released) modifiers &= ~mask;
        else modifiers |= mask;
    }
    keyboard->modifiers = modifiers;
    return 0;
}

uint8_t zui_keyboard_keypad(uint8_t key) {
    if (key >= KB_NUMPAD_0 && key <= KB_NUMPAD_9) return '0' + key - KB_NUMPAD_0;
    return key == KB_NUMPAD_DOT ? '.' : key;
}

uint8_t zui_keyboard_text(const zui_keyboard *keyboard, uint8_t key) {
    static const char base[] = "0123456789`-=[]\\;',./";
    static const char shifted[] = ")!@#$%^&*(~_+{}|:\"<>?";
    if (key >= KB_NUMPAD_0 && key <= KB_NUMPAD_DOT) return zui_keyboard_keypad(key);
    if (key < ' ' || key > '~') return 0;
    uint8_t mods = keyboard->modifiers;
    if (key >= 'a' && key <= 'z')
        return (!!(mods & ZUI_KEY_SHIFT) != !!(mods & CAPS_LOCK)) ? key - ('a' - 'A') : key;
    if (mods & ZUI_KEY_SHIFT) {
        const char *match = strchr(base, key);
        if (match) return shifted[match - base];
    }
    return key;
}
