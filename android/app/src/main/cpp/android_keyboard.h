/* raylib 5.0's Android backend needs Android -> raylib key translation.
 * Kept separate from the backend patch so it can be tested headlessly. */
#ifndef BB_ANDROID_KEYBOARD_H
#define BB_ANDROID_KEYBOARD_H
#include <android/keycodes.h>
#include <android/input.h>
#include <raylib.h>

static int bb_android_key(int key)
{
    if (key >= AKEYCODE_A && key <= AKEYCODE_Z) return KEY_A + key - AKEYCODE_A;
    if (key >= AKEYCODE_0 && key <= AKEYCODE_9) return KEY_ZERO + key - AKEYCODE_0;
    if (key >= AKEYCODE_F1 && key <= AKEYCODE_F12) return KEY_F1 + key - AKEYCODE_F1;
    if (key >= AKEYCODE_NUMPAD_0 && key <= AKEYCODE_NUMPAD_9) return KEY_KP_0 + key - AKEYCODE_NUMPAD_0;
    switch (key) {
        case AKEYCODE_BACK: case AKEYCODE_ESCAPE: return KEY_ESCAPE;
        case AKEYCODE_DPAD_LEFT: return KEY_LEFT;
        case AKEYCODE_DPAD_RIGHT: return KEY_RIGHT;
        case AKEYCODE_DPAD_UP: return KEY_UP;
        case AKEYCODE_DPAD_DOWN: return KEY_DOWN;
        case AKEYCODE_SPACE: return KEY_SPACE;
        case AKEYCODE_ENTER: return KEY_ENTER;
        case AKEYCODE_DEL: return KEY_BACKSPACE;
        case AKEYCODE_FORWARD_DEL: return KEY_DELETE;
        case AKEYCODE_TAB: return KEY_TAB;
        case AKEYCODE_INSERT: return KEY_INSERT;
        case AKEYCODE_MOVE_HOME: return KEY_HOME;
        case AKEYCODE_MOVE_END: return KEY_END;
        case AKEYCODE_PAGE_UP: return KEY_PAGE_UP;
        case AKEYCODE_PAGE_DOWN: return KEY_PAGE_DOWN;
        case AKEYCODE_CTRL_LEFT: return KEY_LEFT_CONTROL;
        case AKEYCODE_CTRL_RIGHT: return KEY_RIGHT_CONTROL;
        case AKEYCODE_SHIFT_LEFT: return KEY_LEFT_SHIFT;
        case AKEYCODE_SHIFT_RIGHT: return KEY_RIGHT_SHIFT;
        case AKEYCODE_ALT_LEFT: return KEY_LEFT_ALT;
        case AKEYCODE_ALT_RIGHT: return KEY_RIGHT_ALT;
        case AKEYCODE_MINUS: return KEY_MINUS;
        case AKEYCODE_EQUALS: return KEY_EQUAL;
        case AKEYCODE_LEFT_BRACKET: return KEY_LEFT_BRACKET;
        case AKEYCODE_RIGHT_BRACKET: return KEY_RIGHT_BRACKET;
        case AKEYCODE_COMMA: return KEY_COMMA;
        case AKEYCODE_PERIOD: return KEY_PERIOD;
        case AKEYCODE_SEMICOLON: return KEY_SEMICOLON;
        case AKEYCODE_APOSTROPHE: return KEY_APOSTROPHE;
        case AKEYCODE_SLASH: return KEY_SLASH;
        case AKEYCODE_BACKSLASH: return KEY_BACKSLASH;
        case AKEYCODE_GRAVE: return KEY_GRAVE;
        case AKEYCODE_NUMPAD_ENTER: return KEY_KP_ENTER;
        case AKEYCODE_NUMPAD_ADD: return KEY_KP_ADD;
        case AKEYCODE_NUMPAD_SUBTRACT: return KEY_KP_SUBTRACT;
        case AKEYCODE_NUMPAD_MULTIPLY: return KEY_KP_MULTIPLY;
        case AKEYCODE_NUMPAD_DIVIDE: return KEY_KP_DIVIDE;
        case AKEYCODE_NUMPAD_DOT: return KEY_KP_DECIMAL;
        default: return KEY_NULL;
    }
}

static int bb_android_char(int key, int meta)
{
    if (meta & (AMETA_CTRL_ON | AMETA_ALT_ON | AMETA_META_ON)) return 0;
    if (key >= KEY_A && key <= KEY_Z)
        return ((!!(meta & AMETA_SHIFT_ON)) ^ (!!(meta & AMETA_CAPS_LOCK_ON))) ? key : key + ('a' - 'A');
    if (key >= KEY_ZERO && key <= KEY_NINE) return key;
    if (key >= KEY_KP_0 && key <= KEY_KP_9) return '0' + key - KEY_KP_0;
    if (key == KEY_SPACE || key == KEY_MINUS || key == KEY_PERIOD) return key;
    return 0;
}
#endif
