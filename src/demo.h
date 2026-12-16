#pragma once
/* demo.h — BrickBlaster demo / attract mode
 *
 * Implements the demo_flag behavior from MAIN.ASM.
 *
 * ============================================================================
 * ASM DEMO FLAG (MAIN.ASM:85-105  @@demo: / 1159-1168 demo exit check)
 * ============================================================================
 *
 * Demo entry (MAIN.ASM:85-105  @@demo:):
 *   mov eax,1; call get_random; inc eax
 *   mov nbs_player,eax              ; 1 or 2 random players
 *   mov eax,1; call get_random; add eax,'0'
 *   mov world,al                    ; random world 0 or 1
 *   mov game_mode,PLAYING
 *   mov demo_counter,DELAI_DEMO     ; = 800 (Blaster.inc:420)
 *   mov demo_flag,On
 *   call new_game
 *
 * Demo idle check (MAIN.ASM:1159-1168  step 9 in main: loop):
 *   cmp computer_flag,On je @@cont
 *   cmp demo_flag,On     jne @@cont
 *   cmp test_flag,On     je @@cont
 *   call read_click; jnz @@exit     ; any input exits demo
 *   dec demo_counter
 *   cmp demo_counter,Off jne @@cont
 *   ret                             ; → back to intro (STATE_MENU)
 *
 * Demo paddle AI (MAIN.ASM:5131-5144  demo_move_x_player_1):
 *   cmp computer_flag,On je @@ok
 *   cmp demo_flag,On     jne @@ok
 *   mov eax,ball_1.sprite_pos_x     ; ball top-left X
 *   mov ebx,cursor_1.sprite_size_x  ; paddle width
 *   shr ebx,1                       ; ebx = paddle_w / 2
 *   sub eax,ebx                     ; eax = ball.x - paddle_w/2
 *   mov cursor_1.sprite_pos_x,eax   ; set paddle X directly (no clamping here)
 *   ret
 *
 * Translation to C top-left coordinates (game.c uses top-left for both):
 *   paddle.x = ball.x - paddle.w / 2
 *   Then paddle_clamp() is applied afterward to keep paddle in play area.
 *
 * Demo balls: init_first_ball @@demo (MAIN.ASM:2761-2771, +3/-4) is
 * immediately overwritten by Init_Demo (MAIN.ASM:1492-1522, from
 * rebuild_all): every one of the 20 ball sprites is switched On with a
 * random speed and a random position (game.c init_demo_balls).
 *
 * Demo effects on game rules — deliberately almost none. The 1999 attract
 * mode is a real game: `demo_flag` is never read by FONTE.ASM (inc_score),
 * MOUSE.ASM or HISCORE.ASM, and never appears inside detect_prise_option or
 * test_game_over. It scores, collects powerups and applies them.
 * (An earlier DEMO_MODE_FIX.md claimed "no score counting" and "no powerup
 * effects"; neither has any basis in the ASM and both gates were removed.)
 * What genuinely differs:
 *   - Paddle driven by the AI (demo_move_x_player_1, MAIN.ASM:5131-5144)
 *   - Magnetic balls release on contact, with no click at all
 *     (MAIN.ASM:3269-3272 / 3288-3290  cmp demo_flag,On / je @@shoot_*)
 *   - Laser auto-fires on a delay counter (MAIN.ASM:1907-1920 @@auto_shoot)
 *   - Ball lost → board restarted without a life lost (PORT DEVIATION A7)
 *   - Any input → exit demo → return to menu
 *
 * ============================================================================
 * API
 * ============================================================================
 */

#include "game.h"

/*
 * demo_update_paddle — override paddle position with simple AI.
 *
 * Called each frame when game->demo_active == 1.
 * MAIN.ASM:5131-5144  demo_move_x_player_1:
 *   paddle.x = ball.x - paddle.w / 2
 *
 * Uses sprite slot 0 (ball_1) whatever its state, then clamps.
 * MOUSE.ASM:55-68  paddle clamp applied after every move.
 */
void demo_update_paddle(Game *g);

/*
 * demo_check_activate — check if demo should activate (called from menu idle).
 *
 * Returns 1 if demo_timer just expired and demo should start.
 * Returns 0 otherwise.
 *
 * Note: This is not used for the menu idle (handled in menu.c with idle_timer).
 * It is exposed here for external callers that want to trigger demo from
 * a custom idle counter (e.g., game screen idle).
 *
 * MAIN.ASM:282  general idle timer before demo starts.
 */
int demo_check_activate(Game *g);

/*
 * demo_handle_ball_lost — in demo mode, restart the board (game_spawn_ball,
 * i.e. init_demo) instead of losing a life.
 *
 * Skipping the life decrement is a PORT DEVIATION, not fidelity.
 * MAIN.ASM:1088 calls detect_game_over_player_1 unconditionally on every
 * frame, well before the demo block at MAIN.ASM:1157-1168, and test_game_over
 * (MAIN.ASM:4666-4712) carries no demo_flag or computer_flag guard anywhere.
 * The 1999 attract mode really does run out of balls and reach GAME_OVER,
 * from which NEW_PLAY restarts it. Respawning keeps the attract loop simple.
 */
void demo_handle_ball_lost(Game *g);

/*
 * demo_move_x_player_2 — MAIN.ASM:5148-5166. Player 2 in the 2-player
 * attract demo or against the computer: cursor_2 snaps under ball_2
 * (sprite slot 1) every frame in PLAYING. Returns 1 when P2's own input
 * must be ignored this frame.
 */
int demo_move_x_player_2(Game *g);
