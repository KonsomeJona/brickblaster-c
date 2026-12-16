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
    state->button_speed = 3;   /* pad buttons: Medium */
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
            desired = (state->world == 0) ? MUSIC_THELAST : MUSIC_LODE;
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
