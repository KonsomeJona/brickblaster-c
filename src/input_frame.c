/* input_frame.c — Platform-aware input polling
 *
 * Consolidates ALL platform-specific input into one file.
 * game.c reads only the FrameInput struct — zero #ifdefs, zero raylib calls.
 *
 * Call frame_input_poll() exactly once per frame, before game_update().
 */

#include "input_frame.h"
#include "letterbox.h"
#include "input_gamepad.h"
#include "constants.h"
#include <raylib.h>
#include <string.h>  /* memset */

#if defined(PLATFORM_ANDROID)
#include "input_wear.h"
#endif
#if defined(BRICKBLASTER_MOBILE)
#include "mobile_controls.h"
#include "input_tilt.h"
#endif

#if defined(UWP_BUILD)
/* Win32 GetCursorPos / ScreenToClient: drives pointer tracking even when
 * the window has lost focus (system popups, touch keyboard, focus assist,
 * tablet sleep — all kill GLFW's mouse_delta and would freeze the paddle
 * for the rest of the session).
 *
 * Forward-declare the two Win32 entry points rather than include
 * <windows.h>, which collides with raylib.h on ShowCursor, CloseWindow
 * and Rectangle. Matches the Win32 ABI (x86/x64 stdcall). */
#include <limits.h>
typedef struct { long x, y; } POINT_W32;
typedef void *HWND_W32;
__declspec(dllimport) int __stdcall GetCursorPos(POINT_W32 *lpPoint);
__declspec(dllimport) int __stdcall ScreenToClient(HWND_W32 hWnd, POINT_W32 *lpPoint);
#endif

/* Speed multiplier tables: index 0=VeryLow, 1=Low, 2=Med, 3=High, 4=VeryHigh */
static const float s_btn_speed[] = { 0.6f, 1.0f, 1.4f, 2.0f, 2.8f };
static const float s_tilt_speed[] = { 0.4f, 0.8f, 1.5f, 2.5f, 3.5f };

/* Web: latches to 1 on the first real touch point.  Only PLATFORM_WEB reads
 * it — on web, touch events come from real touchstart callbacks and are NOT
 * synthesized from the mouse, so a desktop-browser visitor never trips it.
 * (Desktop native ignores the latch entirely: raylib desktop mirrors the
 * mouse into the touch API, which would false-positive here.) */
static int s_web_touch_seen = 0;

/* Defined next to input_wait_click_release(), used by frame_input_poll(). */
static int debounce_input_held(void);

#if defined(PLATFORM_WEB)
/* Web debounce latch — set by input_wait_click_release(), consumed by
 * frame_input_poll(). See input_wait_click_release() for why the web build
 * cannot use the blocking loop. */
static int    s_debounce_active   = 0;
static double s_debounce_deadline = 0.0;
#endif

int input_touch_ui_active(void) {
#if defined(BRICKBLASTER_MOBILE)
    return 1;                  /* phone/fold build: always touch */
#elif defined(PLATFORM_WEB)
    return s_web_touch_seen;   /* runtime: same page serves desktop + mobile */
#else
    return 0;                  /* desktop, Wear OS: never */
#endif
}

void frame_input_poll(FrameInput *out, int drag_enabled, int tilt_enabled,
                      int button_speed, int tilt_speed,
                      int pause_button_hit, int in_game,
                      int p2_uses_keyboard)
{
    memset(out, 0, sizeof(*out));

    /* Speed multipliers from settings (1-5 → array index 0-4) */
    {
        int bi = button_speed - 1;
        int ti = tilt_speed - 1;
        if (bi < 0 || bi > 4) bi = 2;  /* default Medium */
        if (ti < 0 || ti > 4) ti = 2;
        out->button_speed_mul = s_btn_speed[bi];
        out->tilt_speed_mul   = s_tilt_speed[ti];
    }

    /* Cache raylib input queries that should only be read once per frame. */
    Vector2 mouse_delta = GetMouseDelta();
    int touch_count = GetTouchPointCount();

    /* First real touch → this visitor is on a touch device: enable the
     * on-screen pause button + pause-overlay tap zones from now on.
     * Updated unconditionally (avoids an unused-static warning off-web) but
     * only ever READ on PLATFORM_WEB — see input_touch_ui_active(). */
    if (touch_count > 0) s_web_touch_seen = 1;

#if defined(PLATFORM_WEB)
    /* Debounce in progress: report a fully idle frame so the click that
     * selected a menu item is not read again by the screen it opened.
     * `out` is already zeroed, so returning here IS the idle frame. */
    if (s_debounce_active) {
        if (debounce_input_held() && GetTime() < s_debounce_deadline) return;
        s_debounce_active = 0;
    }
#endif

    /* === Dev toggle ===
     * F9 test board (19 balls, an option per brick). Not in the 1999 game,
     * whose debug keys hang off Editor_Flag (MAIN.ASM:1108-1150): compiled
     * only with -DBB_DEV_CHEATS=ON, never in a release build. */
#if defined(BB_DEV_CHEATS)
    out->dev_f9_pressed = IsKeyPressed(KEY_F9);
#endif

    /* === Keyboard: directional ===
     * The arrows and A/D are a port convenience for P1 (the 1999 game drove
     * cursor_1 from the mouse only — MOUSE.ASM Refresh_Mouse); each press
     * steps by speed_counter, the 1999 keyboard step of P2 (button_speed 2 =
     * x1.0). A/D collide with the port's P2 keys (Q/A left, D right —
     * frame_input_poll_p2), so a single A press used to move BOTH paddles
     * left. Drop the aliases while P2 is on the keyboard; the arrow keys
     * and the mouse are unaffected. */
    if (IsKeyDown(KEY_LEFT)  || (!p2_uses_keyboard && IsKeyDown(KEY_A))) out->move_left  = 1;
    if (IsKeyDown(KEY_RIGHT) || (!p2_uses_keyboard && IsKeyDown(KEY_D))) out->move_right = 1;

    /* === Gamepad: directional + analog === */
    if (gamepad_left_held())  out->move_left  = 1;
    if (gamepad_right_held()) out->move_right = 1;
    out->stick_x = gamepad_stick_x();

    /* === Click: centralised left-button read (once per frame) === */
    {
        out->click_pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (out->click_pressed) {
            Vector2 mp = GetMousePosition();
            out->click_screen_x = mp.x;
            out->click_screen_y = mp.y;
        }
    }

    /* === CTRL: a click for read_click (MOUSE.ASM:454-455) === */
    out->ctrl_held = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    /* === Fire: keyboard + mouse + gamepad ===
     * Space is the port's fire key, kept on purpose (audit §6e, August 2026):
     * in 1999 Space started a new game (MAIN.ASM:1173-1181). */
    out->fire_pressed = IsKeyPressed(KEY_SPACE) || gamepad_confirm();
    out->fire_held    = IsKeyDown(KEY_SPACE) || gamepad_confirm_down();

#if defined(BRICKBLASTER_MOBILE)
    /* --- Mobile touch buttons --- */

    /* Directional: on-screen left/right buttons (always active) */
    if (mobile_left_down())  out->move_left  = 1;
    if (mobile_right_down()) out->move_right = 1;

    /* Fire: mobile fire button + game-area tap */
    if (mobile_fire_pressed()) out->fire_pressed = 1;
    if (mobile_game_tap_pressed()) out->fire_pressed = 1;

    /* Pointer snap (finger drag) */
    if (drag_enabled) {
        Letterbox lb = letterbox_get(GetScreenWidth(), GetScreenHeight());
        int tc = touch_count;
        for (int i = 0; i < tc; i++) {
            Vector2 tp = GetTouchPosition(i);
            Vector2 cp = letterbox_to_canvas(lb, tp);
            /* Skip touches outside the canvas area (letterbox/black bars) */
            if (cp.x < 0 || cp.x > SCREEN_W || cp.y < 0 || cp.y > SCREEN_H)
                continue;
            if (!mobile_controls_is_control_area(cp)) {
                /* Convert to game X coordinate */
                out->pointer_active = 1;
                out->pointer_game_x = cp.x;
                break;
            }
        }
    }

    /* Accelerometer tilt */
    if (tilt_enabled) {
        out->tilt_x = tilt_consume_x();
    }

#elif defined(PLATFORM_ANDROID)
    /* --- Wear OS crown --- */
    out->crown_delta = wear_consume_rotary_delta();
    if (wear_consume_crown_press()) out->fire_pressed = 1;

    /* Touch on Wear OS = pointer */
    if (touch_count > 0) {
        Vector2 tp = GetTouchPosition(0);
        Vector2 cp = letterbox_screen_to_canvas(tp);
        out->pointer_active = 1;
        out->pointer_game_x = cp.x;
    }

#else
    /* --- Desktop / Web --- */

    /* On web, touch events don't trigger IsMouseButtonPressed() because
     * raylib's touch handler calls preventDefault(), suppressing mouse
     * synthesis.  Edge-detect touch start (0→N transition) instead. */
    {
        static int prev_tc = 0;
        if (touch_count > 0 && prev_tc == 0) {
            Vector2 tp = GetTouchPosition(0);
            out->click_pressed = 1;
            out->click_screen_x = tp.x;
            out->click_screen_y = tp.y;
        }
        prev_tc = touch_count;
    }

    /* Mouse click = fire only during gameplay. */
    if (in_game && out->click_pressed)
        out->fire_pressed = 1;
    if (in_game && (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || touch_count > 0))
        out->fire_held = 1;

    /* Pointer: touch first, then mouse/stylus position. */
    if (touch_count > 0) {
        Vector2 tp = GetTouchPosition(0);
        Vector2 cp = letterbox_screen_to_canvas(tp);
        out->pointer_active = 1;
        out->pointer_game_x = cp.x;
    } else {
#if defined(UWP_BUILD)
        /* Read the OS cursor directly via Win32 — works even when our
         * window has lost focus (notifications, touch keyboard, etc.).
         * raylib's GetMouseDelta only fires on movement events delivered
         * to a focused window; once focus is lost the paddle freezes for
         * the rest of the session. We track our own previous cursor pos
         * so pointer_active still acts as an edge ("pointer moved this
         * frame") and doesn't override keyboard input when the cursor is
         * stationary inside the window. */
        static int prev_cx = INT_MIN, prev_cy = INT_MIN;
        POINT_W32 pt;
        if (GetCursorPos(&pt)) {
            HWND_W32 hwnd = (HWND_W32)GetWindowHandle();
            if (hwnd && ScreenToClient(hwnd, &pt)) {
                int win_w = GetScreenWidth();
                int win_h = GetScreenHeight();
                /* Clamp to window range instead of rejecting out-of-bounds:
                 * if the user overshoots the cursor past the window edge while
                 * driving the paddle to the side, the paddle should stay pegged
                 * to that edge instead of freezing at its last known position
                 * (which was the bug — pushing cursor past the right window
                 * edge left the paddle stuck at max_x for the rest of the
                 * cursor excursion). The Y guard keeps the cursor "near" the
                 * window vertically so a wildly off-screen cursor (e.g. on a
                 * different monitor) doesn't drive the paddle. */
                int cx = (int)pt.x, cy = (int)pt.y;
                if (cx < 0)       cx = 0;
                if (cx >= win_w)  cx = win_w - 1;
                if (cy >= -win_h && cy < 2 * win_h) {
                    if (cx != prev_cx || cy != prev_cy) {
                        Vector2 mp = { (float)cx, (float)cy };
                        Vector2 cp = letterbox_screen_to_canvas(mp);
                        out->pointer_active = 1;
                        out->pointer_game_x = cp.x;
                    }
                    prev_cx = cx;
                    prev_cy = cy;
                }
            }
        }
#elif defined(PLATFORM_WEB)
        /* Web: the mouse places the paddle by position (port addition —
         * relative motion would need the Pointer Lock API, which a browser
         * only grants after a click; README GPL §5 notice). */
        if (mouse_delta.x != 0.0f || mouse_delta.y != 0.0f) {
            Vector2 mp = { (float)GetMouseX(), (float)GetMouseY() };
            Vector2 cp = letterbox_screen_to_canvas(mp);
            out->pointer_active = 1;
            out->pointer_game_x = cp.x;
        }
#else
        /* Desktop: the 1999 paddle follows the mouse's motion counters
         * (MOUSE.ASM:229-233 INT 33h AX=0Bh), not its position. main.c
         * captures the cursor during play so the motion never stops at a
         * screen edge; game.c applies Mouse_Speed, REVERSE and move_x.
         * OS pixels are taken as mickeys (supposed 1:1, not measured on
         * the 1999 binary). Sub-pixel motion is carried to the next frame. */
        if (in_game) {
            static float acc = 0.0f;
            int m;
            acc += mouse_delta.x;
            m = (int)acc;
            acc -= (float)m;
            out->mouse_rel_active = 1;
            out->mouse_mickeys_x  = m;
        }
#endif
    }
#endif

    /* === On-screen pause button (runtime touch UI) ===
     * Canvas-space hit test of the centralized click/tap against the
     * PAUSE_BTN_* rect. Active only when the touch UI is on (Android mobile
     * build, or web after the first real touch) and during gameplay states.
     * A tap that lands on the button is the pause gesture — it must NOT
     * also launch the ball / fire the gun. (On the mobile build the tap is
     * additionally excluded from game-tap/drag by mobile_controls.c.) */
    int touch_pause_hit = 0;
    if (in_game && out->click_pressed && input_touch_ui_active()) {
        Vector2 cp = letterbox_screen_to_canvas(
            (Vector2){ out->click_screen_x, out->click_screen_y });
        if (cp.x >= PAUSE_BTN_X && cp.x < PAUSE_BTN_X + PAUSE_BTN_W &&
            cp.y >= PAUSE_BTN_Y && cp.y < PAUSE_BTN_Y + PAUSE_BTN_H) {
            touch_pause_hit  = 1;
            out->fire_pressed = 0;
        }
    }

    /* === Pause ===
     * `P` pauses (MAIN.ASM:1154-1155 key_p). ESC is not a pause key: in
     * 1999 it leaves the game for the menu (MAIN.ASM:1138-1139), which
     * main.c does on the PLAYING and ready screens. Gamepad Start and the
     * on-screen button are port additions. */
    out->pause_pressed = IsKeyPressed(KEY_P)
                      || gamepad_start() || pause_button_hit
                      || touch_pause_hit;

    /* P2 defaults — filled on demand by frame_input_poll_p2(). */
    out->p2_left = 0;
    out->p2_right = 0;
    out->p2_stick_x = 0.0f;
    out->p2_fire = 0;

    /* === Any input (for demo exit) === */
    out->any_input =
        out->move_left || out->move_right ||
        out->fire_pressed || out->pause_pressed || out->ctrl_held ||
        out->pointer_active || out->dev_f9_pressed ||
        (out->stick_x != 0.0f) ||
        (out->tilt_x != 0.0f) ||
        (out->crown_delta > 0.05f || out->crown_delta < -0.05f) ||
        IsKeyDown(KEY_SPACE) ||
        IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
        (mouse_delta.x != 0.0f || mouse_delta.y != 0.0f) ||
        (touch_count > 0) ||
        gamepad_any_input();
}

/* MOUSE.ASM:420-433 wait_keyboard_release + MAIN.ASM:266-270 wait_click loop.
 * ASM pattern:
 *   @@wait: call wait_synchro; call read_click; jnz @@wait
 *           call wait_keyboard_release
 * We spin on PollInputEvents + a 16ms pace (60Hz vsync equivalent) until
 * no input is currently held. Prevents a menu-button hold from being seen
 * as a fresh click by the next screen's read_click. */
#define DEBOUNCE_TIMEOUT_SEC 2.0   /* safety cap — match ASM max fade */

static int debounce_input_held(void) {
    return IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
           IsKeyDown(KEY_SPACE) ||
           IsKeyDown(KEY_ENTER) ||
           IsKeyDown(KEY_KP_ENTER) ||
           IsKeyDown(KEY_LEFT_CONTROL) ||
           IsKeyDown(KEY_RIGHT_CONTROL) ||
           gamepad_any_input();
}

void input_wait_click_release(void) {
#if defined(PLATFORM_WEB)
    /* Emscripten: this runs INSIDE the browser's requestAnimationFrame
     * callback, so spinning here can never see the release that ends the
     * wait — PollInputEvents() on web only copies previous=current and
     * samples gamepads (raylib platforms/rcore_web.c:551); mouseup/keyup
     * arrive as DOM callbacks that cannot fire while the wasm frame is on
     * the stack. And WaitTime() reaches nanosleep(), which without ASYNCIFY
     * is a busy spin. Every menu click therefore burned the full 2 s
     * timeout: the next screen appeared a beat late and the sound cut out
     * with it (miniaudio's web backend is a main-thread ScriptProcessorNode
     * holding ~43 ms of buffer — 2048 frames, from the low-latency 33 ms
     * default rounded up to a power of two: external/miniaudio.h:39838-39865,
     * node created at 40253).
     *
     * Same contract, non-blocking: latch, and let frame_input_poll() report
     * idle frames until the input is actually released or the cap expires. */
    s_debounce_active   = 1;
    s_debounce_deadline = GetTime() + DEBOUNCE_TIMEOUT_SEC;
#else
    double start = GetTime();
    for (;;) {
        PollInputEvents();
        if (!debounce_input_held()) break;
        if (GetTime() - start > DEBOUNCE_TIMEOUT_SEC) break;
        WaitTime(0.016);  /* ~60Hz pace — matches ASM wait_synchro */
    }
#endif
}

void frame_input_poll_p2(FrameInput *out, int mode) {
    if (!out) return;
    out->p2_left = 0; out->p2_right = 0;
    out->p2_stick_x = 0.0f; out->p2_fire = 0; out->p2_fire_held = 0;

    if (mode == 1) {          /* keyboard */
        /* Moves: Refresh_Keyboard tests the EOS symbols `left` / `right`
         * (MOUSE.ASM:35-46), whose scan codes live in the EOS library, not
         * in this source tree. Q/A and D are the port's choice (the arrows
         * stay player 1's), not a 1999 binding — README GPL §5 notice.
         * Fire: CTRL, as read_click_player_2 (MOUSE.ASM:475-476); F is a
         * port extra kept for keyboards where CTRL is awkward. */
        int ctrl_p = IsKeyPressed(KEY_LEFT_CONTROL) || IsKeyPressed(KEY_RIGHT_CONTROL);
        int ctrl_d = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        out->p2_left  = IsKeyDown(KEY_Q) || IsKeyDown(KEY_A);
        out->p2_right = IsKeyDown(KEY_D);
        out->p2_fire      = IsKeyPressed(KEY_F) || ctrl_p;
        out->p2_fire_held = IsKeyDown(KEY_F) || ctrl_d;
    } else if (mode == 2) {   /* joystick gamepad 1 */
        if (IsGamepadAvailable(1)) {
            out->p2_left  = IsGamepadButtonDown(1, GAMEPAD_BUTTON_LEFT_FACE_LEFT);
            out->p2_right = IsGamepadButtonDown(1, GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
            float sx = GetGamepadAxisMovement(1, GAMEPAD_AXIS_LEFT_X);
            if (sx > -GAMEPAD_DEADZONE && sx < GAMEPAD_DEADZONE) sx = 0.0f;
            out->p2_stick_x = sx;
            out->p2_fire      = IsGamepadButtonPressed(1, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
            out->p2_fire_held = IsGamepadButtonDown(1, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        }
    }
    /* mode 0 = computer: leave all zero here — game_update drives paddle_2
     * itself when Game.computer_p2 is set (demo.c:demo_move_x_player_2,
     * MAIN.ASM:5148-5166). */
}
