/* Exercise the actual Android/mobile polling path without a window or JNI. */
#include "input_frame.h"
#include "mobile_controls.h"
#include <raylib.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int pc = 1, touch_count;
static bool held[512], pressed[512], mouse_held, mouse_pressed;
static Vector2 mouse, delta, touch;
int platform_is_play_games_pc(void) { return pc; }
int GetScreenWidth(void) { return 1920; }
int GetScreenHeight(void) { return 1080; }
Vector2 GetMousePosition(void) { return mouse; }
Vector2 GetMouseDelta(void) { return delta; }
int GetTouchPointCount(void) { return touch_count; }
Vector2 GetTouchPosition(int i) { (void)i; return touch; }
bool IsKeyDown(int key) { return held[key]; }
bool IsKeyPressed(int key) { return pressed[key]; }
bool IsMouseButtonPressed(int b) { return b == MOUSE_BUTTON_LEFT && mouse_pressed; }
bool IsMouseButtonDown(int b) { return b == MOUSE_BUTTON_LEFT && mouse_held; }
bool IsGamepadAvailable(int g) { (void)g; return false; }
bool IsGamepadButtonDown(int g, int b) { (void)g; (void)b; return false; }
bool IsGamepadButtonPressed(int g, int b) { (void)g; (void)b; return false; }
float GetGamepadAxisMovement(int g, int a) { (void)g; (void)a; return 0; }
float tilt_consume_x(void) { return 0.75f; }
bool CheckCollisionPointRec(Vector2 p, Rectangle r) {
    return p.x >= r.x && p.x <= r.x+r.width && p.y >= r.y && p.y <= r.y+r.height;
}

static FrameInput poll(int in_game, int p2_keyboard) {
    FrameInput f;
    mobile_controls_update();
    frame_input_poll(&f, 0, 1, 3, 3, 0, in_game, p2_keyboard);
    return f;
}

int main(void) {
    FrameInput f;
    assert(!input_touch_ui_active());
    mouse = (Vector2){960, 540}; delta = (Vector2){15, 0};
    f = poll(1, 0);
    assert(f.pointer_active && f.pointer_game_x == 320.0f);
    assert(!f.fire_pressed && !f.fire_held && f.tilt_x == 0);

    // Stationary mouse must not override keyboard movement.
    delta = (Vector2){0}; held[KEY_LEFT] = true;
    f = poll(1, 0);
    assert(f.move_left && !f.pointer_active);
    held[KEY_LEFT] = false;

    mouse_pressed = mouse_held = true;
    f = poll(1, 0);
    assert(f.click_pressed && f.fire_pressed && f.fire_held);
    f = poll(0, 0);
    assert(f.click_pressed && !f.fire_pressed && !f.fire_held);
    mouse_pressed = false;
    f = poll(1, 0);
    assert(!f.fire_pressed && f.fire_held);
    mouse_held = false;

    pressed[KEY_P] = true;
    assert(poll(1, 0).pause_pressed);
    pressed[KEY_P] = false; pressed[KEY_ESCAPE] = true;
    assert(poll(1, 0).pause_pressed);
    pressed[KEY_ESCAPE] = false;

    held[KEY_A] = true;
    assert(poll(1, 0).move_left);
    f = poll(1, 1);
    assert(!f.move_left);
    frame_input_poll_p2(&f, 1);
    assert(f.p2_left);
    held[KEY_A] = false;

    // PC never uses mobile hit zones, even if Android reports a touch point.
    touch_count = 1; touch = (Vector2){0, 1050};
    assert(!poll(1, 0).move_left);
    pc = 0;
    assert(input_touch_ui_active());
    f = poll(1, 0);
    assert(f.move_left && f.tilt_x == 0.75f);
    puts("PC and phone input tests passed");
    return 0;
}
