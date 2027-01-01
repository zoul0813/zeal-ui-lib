#ifndef ZEAL_UI_KEYBOARD_H
#define ZEAL_UI_KEYBOARD_H

#include <stdint.h>

enum { ZUI_KEY_SHIFT = 0x03, ZUI_KEY_CTRL = 0x0c };

/* Zero-initialize once per ZealOS raw input stream. Keep the state across
 * reads and dialogs. Mask modifiers with ZUI_KEY_SHIFT or ZUI_KEY_CTRL. */
typedef struct {
    uint8_t modifiers, released, pending_release;
} zui_keyboard;

/* Feed each byte from ZealOS raw input. Returns zero for modifier bytes and
 * the release prefix, otherwise the key (including releases and repeats).
 * Keypad Enter is normalized to Enter. Check released on a nonzero return. */
uint8_t zui_keyboard_feed(zui_keyboard *keyboard, uint8_t raw);

/* Convert keypad digits and dot for numeric and text fields. */
uint8_t zui_keyboard_keypad(uint8_t key);

/* Translate a base key to printable ASCII using US Shift punctuation and
 * Shift XOR Caps Lock for letters. Returns zero for nonprinting keys. */
uint8_t zui_keyboard_text(const zui_keyboard *keyboard, uint8_t key);

#endif
