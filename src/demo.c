/* demo.c — BrickBlaster demo / attract mode
 *
 * All logic derived from MAIN.ASM demo_flag behavior.
 *
 * MAIN.ASM key references:
 *   @@demo entry:          MAIN.ASM:85-105
 *   demo_move_x_player_1:  MAIN.ASM:5131-5144
 *   demo exit check:       MAIN.ASM:1159-1168
 *   demo ball init:        MAIN.ASM:2761-2771
 *   DELAI_DEMO:            Blaster.inc:420  = 800
 */

#include "demo.h"
#include "paddle.h"
#include "ball.h"
#include <string.h>  /* memset */

#include "raylib.h"  /* IsKeyDown, IsMouseButtonPressed, GetMouseDelta */

/* --------------------------------------------------------------------------
 * demo_update_paddle — MAIN.ASM:5131-5144 demo_move_x_player_1:
 *   cmp computer_flag,On / je @@ok
 *   cmp demo_flag,On     / jne @@ok
 *   mov eax,ball_1.sprite_pos_x
 *   mov ebx,cursor_1.sprite_size_x / shr ebx,1 / sub eax,ebx
 *   mov cursor_1.sprite_pos_x,eax
 * ball_1 is sprite slot 0, whatever its state: a ghost, a ball in the Kill
 * state or a dead one (its position stays where it went Off). The port
 * used to chase the first live non-ghost ball instead (C1). The clamp is
 * Refresh_Mouse's (MOUSE.ASM:55-68), i.e. paddle_clamp.
 * -------------------------------------------------------------------------- */
void demo_update_paddle(Game *g) {
    if (!g->demo_active) return;
    g->paddle.x = g->balls[0].x - g->paddle.w / 2;
    paddle_clamp(&g->paddle);
}

/* --------------------------------------------------------------------------
 * demo_move_x_player_2 — MAIN.ASM:5148-5166, the first call of
 * Refresh_Keyboard (MOUSE.ASM:29-30):
 *   cmp demo_flag,On / jne @@ok        ; human P2: keyboard as usual (clc)
 *   cmp nbs_player,2 / jne @@ok
 *   cmp game_mode,PLAYING / jne @@end  ; not playing: no move, no keyboard
 *   cursor_2.pos_x = ball_2.pos_x - cursor_2.size_x/2
 *   @@end: stc                         ; → @@limite, keyboard skipped
 * demo_flag is On both in the 2-player attract demo and against the
 * computer (MAIN.ASM:110-116), and there is no computer_flag test: the
 * computer's ship snaps under sprite slot 1 (ball_2) every frame, with no
 * speed limit. The port used to steer it with left/right key presses and a
 * dead zone, chasing any P2 ball (C2).
 * Returns 1 when it took over cursor_2 (the caller skips P2's own input).
 * -------------------------------------------------------------------------- */
int demo_move_x_player_2(Game *g) {
    if (!(g->demo_active || g->computer_p2)) return 0;
    if (g->game_mode <= 0) return 0;
    if (g->state == STATE_PLAYING) {
        g->paddle_2.x = g->balls[1].x - g->paddle_2.w / 2;
        paddle_clamp(&g->paddle_2);       /* @@limite */
    }
    return 1;
}

/* --------------------------------------------------------------------------
 * demo_check_activate
 *
 * Check if demo_timer has expired.
 *
 * MAIN.ASM:1165-1168:
 *   dec demo_counter
 *   cmp demo_counter,Off  ; Off = 0
 *   jne @@cont
 *   ret                   ; → back to intro (triggers @@demo)
 *
 * Returns 1 if game->demo_timer has just reached 0.
 * Returns 0 otherwise (timer still running or already 0).
 *
 * This is called in game_update() STEP 9 when demo_active == 1.
 * When it returns 1, caller should set game->state = STATE_MENU.
 * -------------------------------------------------------------------------- */
int demo_check_activate(Game *g) {
    if (!g->demo_active) return 0;

    /* MAIN.ASM:1165  dec demo_counter */
    g->demo_timer--;

    /* MAIN.ASM:1167  cmp demo_counter,Off jne @@cont */
    if (g->demo_timer <= 0) {
        /* MAIN.ASM:1168  ret → returns to intro loop → jmp intro → @@demo or new menu */
        g->demo_timer  = DELAI_DEMO;   /* reset for next demo run */
        g->demo_active = 0;
        return 1;
    }
    return 0;
}

/* --------------------------------------------------------------------------
 * demo_handle_ball_lost
 *
 * PORT DEVIATION (A7), kept: the 1999 attract demo loses lives like a real
 * game — detect_game_over_player_1 (MAIN.ASM:1088) and test_game_over
 * (MAIN.ASM:4666-4712) have no demo_flag test. The port restarts the board
 * without charging a life. The restart itself is the ASM one: start_game →
 * init_first_ball → rebuild_all → init_demo (MAIN.ASM:1032-1054), which
 * game_spawn_ball reproduces (20 balls in the attract demo, C1).
 * -------------------------------------------------------------------------- */
void demo_handle_ball_lost(Game *g) {
    if (!g->demo_active) return;
    game_spawn_ball(g);
    g->state = STATE_PLAYING;
}
