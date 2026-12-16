#pragma once
/* input_frame.h — Platform-agnostic input state for one frame
 *
 * Filled once per frame by frame_input_poll() in input_frame.c,
 * then passed to game_update() as const FrameInput*.
 * game.c reads ONLY this struct — no raylib input calls, no platform ifdefs.
 */

typedef struct {
    /* Paddle movement — discrete direction (keyboard, D-pad, mobile buttons) */
    int   move_left;        /* 1 = left held this frame */
    int   move_right;       /* 1 = right held this frame */
    float stick_x;          /* -1.0..1.0 analog stick (gamepad), 0 in deadzone */
    float crown_delta;      /* Wear OS rotary encoder delta (0 on other platforms) */
    float tilt_x;           /* -1.0..1.0 accelerometer tilt (mobile TILT mode, 0 elsewhere) */
    float button_speed_mul; /* key/pad step multiplier: 0.6, 1.0 (default), 1.4 (phones), 2.0, 2.8 */
    float tilt_speed_mul;   /* tilt sensitivity multiplier (0.8=low, 1.5=med, 2.5=high) */

    /* Relative mouse (desktop builds) — MOUSE.ASM:229-233 reads the motion
     * counters (INT 33h AX=0Bh), not a position. game.c applies Mouse_Speed,
     * REVERSE and move_x (MOUSE.ASM:342-363, 234-236, 264-288) to these. */
    int   mouse_rel_active; /* 1 = the paddle follows mouse_mickeys_x */
    int   mouse_mickeys_x;  /* horizontal motion since last frame, in OS pixels
                             * (taken as mickeys — supposed 1:1) */

    /* Pointer (mouse/touch) — already in GAME coordinates (post-letterbox) */
    int   pointer_active;   /* 1 = pointer moved/touched this frame */
    float pointer_game_x;   /* game-space X (0..640), valid only if pointer_active */

    /* Fire (edge-triggered) */
    int   fire_pressed;     /* 1 = fire/launch was pressed this frame */

    /* Fire (level-triggered). read_click_player_1/2 (MOUSE.ASM:509-513) is
     * INT 33h AX=3 — "get button status", i.e. the button's CURRENT state, not
     * a press event. The duel option-transfer easter egg (MAIN.ASM:5655-5670)
     * tests that state, so it needs the held flag, while launching a ball
     * needs the edge above. */
    int   fire_held;        /* 1 = fire is held down right now */

    /* CTRL held. read_click (MOUSE.ASM:454-455) counts CTRL as a click:
     * it serves the ball (MAIN.ASM:5286) and, for player 2 on the
     * keyboard, fires (read_click_player_2, MOUSE.ASM:475-476). Player 1's
     * gun stays on the mouse button (read_click_player_1, MOUSE.ASM:506-511). */
    int   ctrl_held;

    /* Click (edge-triggered) — centralised mouse/touch click for menus */
    int   click_pressed;    /* 1 = left mouse button pressed this frame */

    /* Screen-space click/tap position (valid when click_pressed == 1).
     * On desktop: mouse position.  On web touch: last touch position. */
    float click_screen_x;
    float click_screen_y;

    /* Pause (edge-triggered) */
    int   pause_pressed;    /* 1 = pause toggle triggered this frame */

    /* Any input (for demo exit) */
    int   any_input;        /* 1 = any key/button/touch/mouse-move detected */

    /* Dev */
    int   dev_f9_pressed;   /* 1 = F9 pressed (dev test toggle, -DDEV_CHEATS=ON only) */

    /* Player 2 input (multiplayer).
     * Source chosen in menu 3 (ctrl player 2): computer/keyboard/joystick.
     * Filled by frame_input_poll_p2() when nbs_player > 1. */
    int   p2_left;          /* Q/A or gamepad1 left */
    int   p2_right;         /* D or gamepad1 right */
    float p2_stick_x;       /* gamepad1 stick */
    int   p2_fire;          /* CTRL, F or gamepad1 A (edge) */
    int   p2_fire_held;     /* same button, current state — see fire_held */
} FrameInput;

/* On-screen pause button — canvas coordinates (640x480), top-right margin
 * (play area ends at x=528; the fire circle starts at y=165, the score panel
 * ends at x=516 — this rect overlaps neither). Drawn by
 * draw_touch_pause_button() (screen_overlays.c), hit-tested in
 * frame_input_poll(), excluded from game-tap/drag in mobile_controls.c.
 * Only live when input_touch_ui_active() returns 1. */
#define PAUSE_BTN_X  546
#define PAUSE_BTN_Y   12
#define PAUSE_BTN_W   80
#define PAUSE_BTN_H   52

/* Runtime "touch UI" flag — decides whether on-screen pause/exit tap targets
 * exist. 1 on the Android mobile build (BRICKBLASTER_MOBILE, compile-time);
 * on web it latches to 1 the first time a real touch point is seen (the same
 * page is served to desktop and phone browsers, so a compile-time flag cannot
 * decide); 0 on desktop and Wear OS. */
int input_touch_ui_active(void);

/* Key/pad step multiplier for a ScreenState.button_speed level (1..5;
 * anything else falls back to Medium). Level 2, the desktop default, is x1.0:
 * player 1's keys then step by the paddle speed, like player 2's keys and the
 * single 1999 keyboard step speed_counter (MOUSE.ASM:49-51, 70-72, 77). Inline
 * so the headless tests (which do not build input_frame.c) check the table. */
static inline float input_button_speed_mul(int button_speed) {
    static const float tbl[] = { 0.6f, 1.0f, 1.4f, 2.0f, 2.8f };
    int bi = button_speed - 1;
    if (bi < 0 || bi > 4) bi = 2;  /* default Medium */
    return tbl[bi];
}

/* Poll all input sources and fill the FrameInput struct.
 * Must be called exactly once per frame, before game_update().
 *
 * drag_enabled: 1=finger drag moves paddle (mobile)
 * tilt_enabled: 1=accelerometer tilt moves paddle (mobile)
 * pause_button_hit: 1 if the pause button was tapped (computed by main.c)
 * in_game: 1 if in gameplay state (mouse click = fire); 0 during menus
 * p2_uses_keyboard: 1 when player 2 is on the keyboard (Q/A left, D right).
 *   P1's A/D aliases are then dropped, because A and D would otherwise
 *   drive both paddles at once. */
void frame_input_poll(FrameInput *out, int drag_enabled, int tilt_enabled,
                      int button_speed, int tilt_speed,
                      int pause_button_hit, int in_game,
                      int p2_uses_keyboard);

/* Poll P2 input based on control mode.
 * mode: 0=computer (zero input here; main.c calls demo_ai_player_2() after
 *       this to fill p2_* fields), 1=keyboard (Q/A, D, CTRL or F),
 *       2=joystick (gamepad 1 stick + A). */
void frame_input_poll_p2(FrameInput *out, int mode);

/* MOUSE.ASM:420-433 wait_keyboard_release + MAIN.ASM:266-270 wait_click loop.
 * Busy-wait (vsync-paced) until mouse button, all gamepad buttons, and the
 * common keys (space/enter/ctrl) are released. Used on screen transitions
 * after a button click so the incoming screen doesn't read the still-held
 * input as a fresh click. Mirrors ASM pattern at get_menu entry (:269). */
void input_wait_click_release(void);
