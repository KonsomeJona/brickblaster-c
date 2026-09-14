#include "screen_manager.h"

// MAIN.ASM:216, 643 - initial state
void screen_state_init(ScreenState *state) {
    if (!state) return;

    state->game_mode = STATE_INTRO_ORIGINAL;  /* main() picks the real first state */
    state->current_menu = 1;
    state->demo_flag = 0;
    state->demo_counter = 0;
    state->world = 0;
    state->nbs_player = 1;
    state->dual_flag = 0;
    state->control_p2 = 1;  /* default keyboard for P2 */
    state->difficulte = 2;  // Normal
    state->hiscore_mode = 0;
    state->hiscore_from_game = 0;
    state->quit_requested = 0;
    state->dev_test = 0;
    state->music_volume = 32;   /* FILE.ASM:815  User_Volume     db 32 */
    state->sfx_volume   = 64;   /* FILE.ASM:816  User_Volume_Sfx db 64 */
    state->drag_enabled = 1;   /* finger drag ON by default */
    state->tilt_enabled = 0;   /* tilt OFF by default */
#if defined(BRICKBLASTER_MOBILE)
    state->button_speed = 3;   /* phone buttons: Medium (x1.4), port addition */
#else
    /* Keys and D-pad: x1.0, so player 1 steps by speed_counter exactly like
     * player 2 (MOUSE.ASM:49-51, 70-72). It was 3 (x1.4) on every platform,
     * set nowhere else, which made player 1 silently faster. */
    state->button_speed = 2;
#endif
    state->tilt_speed   = 3;   /* tilt: Medium */
}

// MAIN.ASM:48-58, 142 - music switching based on state
int screen_desired_music(const ScreenState *state) {
    if (!state) return -1;

    MusicTrack desired = MUSIC_BLASTER;  // Default

    switch (state->game_mode) {
        case STATE_TITLE:
        case STATE_INTRO_ORIGINAL:
        case STATE_MENU:
            desired = MUSIC_BLASTER;
            break;
        case STATE_PLAYING:
        case STATE_READY_TO_PLAY:
        case STATE_READY_TO_PLAY_AGAIN:
            /* MAIN.ASM:85-105  @@demo never calls Load_Music (only @@play
             * does, MAIN.ASM:119-121): the attract demo keeps blaster.mod. */
            if (state->demo_flag) { desired = MUSIC_BLASTER; break; }
            /* The port's atoll world borrows the credits module, the only
             * track the campaign never plays. */
            desired = (state->world == 0) ? MUSIC_THELAST
                    : (state->world == 3) ? MUSIC_CREDIT : MUSIC_LODE;
            break;
        case STATE_GAME_OVER:
            /* HISCORE.ASM:124-126  Display_score, duel branch:
             * lea edx,Music_score / call Load_Music — rain.mod plays under
             * the final_dual panel. Solo/coop keep the world music until
             * the table (_Display_score, HISCORE.ASM:183-184). */
            if (state->dual_flag && state->nbs_player > 1) { desired = MUSIC_RAIN; break; }
            return -1;
        case STATE_HISCORE:
        case STATE_FINAL:
            desired = MUSIC_RAIN;
            break;
        case STATE_CREDITS:
            desired = MUSIC_CREDIT;
            break;
        default:
            return -1;  // No change
    }
    return (int)desired;
}

void screen_update_music(ScreenState *state, MusicManager *music) {
    if (!state || !music) return;
    int desired = screen_desired_music(state);
    if (desired < 0) return;
    music_manager_switch(music, (MusicTrack)desired);
}

static int in_game_screen(int m) {
    return m == STATE_READY_TO_PLAY || m == STATE_READY_TO_PLAY_AGAIN ||
           m == STATE_PLAYING || m == STATE_PAUSED || m == STATE_GAME_OVER;
}

int screen_shade_for_transition(int from, int to) {
    if (from == to) return 0;
    /* Start-up: the intro fades its own pictures (display_intro_2, MAIN.ASM:
     * 841-843); Android starts on the menu with no picture to fade. */
    if (from < 0) return 0;
    /* The editor is never shaded (MAIN.ASM:938-953 `cmp game_mode,EDIT`). */
    if (from == STATE_EDIT || to == STATE_EDIT) return 0;
    /* Board change: _next_level, MAIN.ASM:940-952 — Shade_Off, next_fond,
     * Shade_On. The demo shades too: only EDIT skips it. */
    if (to == STATE_NEW_PLAY) return SHADE_OUT | SHADE_IN;
    if (from == STATE_NEW_PLAY) return 0;   /* already shading */
    /* Duel over: Display_score @@exit (HISCORE.ASM:122-154) has no Shade_Off;
     * @@play_again then runs start_new_game, which ends in Shade_On
     * (MAIN.ASM:1026-1028). */
    if (from == STATE_GAME_OVER && in_game_screen(to)) return SHADE_IN;
    /* Inside a game (ready, play, pause, game over) nothing is shaded. */
    if (in_game_screen(from) && in_game_screen(to)) return 0;
    /* Victory text -> table: _display_score only has Shade_On
     * (HISCORE.ASM:197-199); final_text was shown with init_palette. */
    if (from == STATE_FINAL && to == STATE_HISCORE) return SHADE_IN;
    /* Credits: each GIF is faded by its own Shade_Off/Shade_On
     * (FILE.ASM:553-555, MAIN.ASM:872-883), which screen_credits.c plays as
     * its slide fades. Only the menu's picture is shaded out here. */
    if (to == STATE_CREDITS) return SHADE_OUT;
    /* Everything else is a Shade_Off of the old picture then a Shade_On of
     * the new one: get_menu (MAIN.ASM:224-258), new_game (981, 1028),
     * Display_score_from_menu (HISCORE.ASM:92-94, 197-199), Display_score
     * (114-120), load_final_anim (FILE.ASM:136-162). */
    return SHADE_OUT | SHADE_IN;
}

void shade_start(ShadeFx *s, int flags, int night) {
    if (!s || !flags) return;
    s->fade_in = (flags & SHADE_IN) ? 1 : 0;
    if (flags & SHADE_OUT) {
        s->phase = 1;
        /* DRAW.ASM:282-285  night on: start from copy 16, night off. */
        s->level = night ? SHADE_NIGHT - 1 : -1;
    } else {
        s->phase = 2;   /* straight to the dark live frame, then Shade_On */
        s->level = SHADE_STEPS - 1;
    }
}

int shade_step(ShadeFx *s) {
    if (!s || s->phase == 0) { if (s) s->level = 0; return 0; }
    if (s->phase == 1) {
        if (s->level < SHADE_STEPS - 1) { s->level++; return 1; }
        /* Shade_Off is over: the next screen is drawn while still dark. */
        s->phase = 2;
        if (!s->fade_in) { s->phase = 0; s->level = 0; return 0; }
        s->level = SHADE_STEPS - 1;
        return 0;
    }
    if (s->phase == 2) return 0;   /* the live frame, shown at copy 31 */
    /* phase 3: Shade_On, copies 30..0 (31 was the live frame). */
    if (s->level > 0) {
        s->level--;
        if (s->level == 0) s->phase = 0;
        return 1;
    }
    s->phase = 0;
    return 0;
}

void shade_end_live_frame(ShadeFx *s) {
    if (s && s->phase == 2) s->phase = 3;
}
