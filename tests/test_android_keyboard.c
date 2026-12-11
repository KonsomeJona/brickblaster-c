#include "android_keyboard.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    assert(bb_android_key(AKEYCODE_DPAD_LEFT) == KEY_LEFT);
    assert(bb_android_key(AKEYCODE_DPAD_RIGHT) == KEY_RIGHT);
    assert(bb_android_key(AKEYCODE_DPAD_UP) == KEY_UP);
    assert(bb_android_key(AKEYCODE_DPAD_DOWN) == KEY_DOWN);
    assert(bb_android_key(AKEYCODE_P) == KEY_P);
    assert(bb_android_key(AKEYCODE_SPACE) == KEY_SPACE);
    assert(bb_android_key(AKEYCODE_ESCAPE) == KEY_ESCAPE);
    assert(bb_android_key(AKEYCODE_BACK) == KEY_ESCAPE);
    assert(bb_android_key(AKEYCODE_ENTER) == KEY_ENTER);
    assert(bb_android_key(AKEYCODE_DEL) == KEY_BACKSPACE);
    assert(bb_android_key(AKEYCODE_F10) == KEY_F10);
    assert(bb_android_key(AKEYCODE_F11) == KEY_F11);
    assert(bb_android_key(AKEYCODE_CTRL_LEFT) == KEY_LEFT_CONTROL);
    assert(bb_android_key(AKEYCODE_INSERT) == KEY_INSERT);
    assert(bb_android_key(AKEYCODE_NUMPAD_ADD) == KEY_KP_ADD);
    assert(bb_android_key(AKEYCODE_PAGE_DOWN) == KEY_PAGE_DOWN);
    assert(bb_android_key(-1) == KEY_NULL);
    assert(bb_android_key(1000000) == KEY_NULL);
    assert(bb_android_key(AKEYCODE_VOLUME_UP) == KEY_NULL);
    assert(bb_android_char(bb_android_key(AKEYCODE_A), 0) == 'a');
    assert(bb_android_char(bb_android_key(AKEYCODE_Z), AMETA_SHIFT_ON) == 'Z');
    assert(bb_android_char(KEY_A, AMETA_CAPS_LOCK_ON) == 'A');
    assert(bb_android_char(KEY_A, AMETA_CAPS_LOCK_ON | AMETA_SHIFT_ON) == 'a');
    assert(bb_android_char(KEY_S, AMETA_CTRL_ON) == 0);
    assert(bb_android_char(KEY_LEFT, 0) == 0);
    assert(bb_android_char(KEY_SPACE, 0) == ' ');
    assert(bb_android_char(bb_android_key(AKEYCODE_9), 0) == '9');
    puts("Android keyboard translation tests passed");
    return 0;
}
