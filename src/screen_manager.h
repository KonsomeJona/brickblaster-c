#pragma once
/* screen_manager.h — Game state machine
 * MAIN.ASM:216, 643 - game_mode and current_menu
 */

#include "music_manager.h"

// MAIN.ASM:216, Blaster.inc:420-462
// Undefine old GameState enum values from constants.h to avoid conflicts
#ifdef STATE_READY_TO_PLAY
#undef STATE_READY_TO_PLAY
#undef STATE_PLAYING
#undef STATE_EDIT
#undef STATE_GAME_OVER
#undef STATE_READY_TO_PLAY_AGAIN
#undef STATE_NEW_PLAY
#undef STATE_MENU
#endif

typedef enum {
    STATE_TITLE = 1,
    STATE_READY_TO_PLAY = 2,
    STATE_PLAYING = 3,
    STATE_EDIT = 4,
    STATE_GAME_OVER = 5,
    STATE_READY_TO_PLAY_AGAIN = 6,
    STATE_NEW_PLAY = 7,
    STATE_MENU = 8,
    STATE_HISCORE = 9,
    STATE_CREDITS = 10,
    STATE_FINAL = 11,
    STATE_PAUSED = 12,
    STATE_INTRO_ORIGINAL = 13   /* FLI intro + 6 credit GIFs before menu */
} GameMode;

// MAIN.ASM:643
typedef struct {
    GameMode game_mode;
    int current_menu;          // 1-7
    int demo_flag;             // 0=off, 1=on
    int demo_counter;          // Counts to 800
    int world;                 // 0=space, 1=arcade, 3=atoll (WORLD_ATOLL, port)
    /* Where STATE_EDIT opens (port extension): edit_level 0 resumes the
     * editor where it was left when edit_world is the world it shows. */
    int edit_world;
    int edit_level;
    int nbs_player;            // 1 or 2
    int dual_flag;             // 0=coop, 1=vs
    int control_p2;            // 0=computer, 1=keyboard, 2=joystick (menu 3)
    int difficulte;            // 1=easy, 2=medium, 4=hard
    int hiscore_mode;          // 0=1P, 1=2P
    /* 1 when the hiscore table was reached from a finished game. MAIN.ASM:4689
     * sets game_mode = NEW_PLAY there, and @@play_again (MAIN.ASM:1194-1211)
     * jumps to start_new_game — a brand new game, never the menu. */
    int hiscore_from_game;
    int quit_requested;        // 1 = exit the main loop
    int dev_test;              // 1 = start in dev test mode (F9)
    int music_volume;          // FILE.ASM:815  User_Volume     — 0..64
    int sfx_volume;            // FILE.ASM:816  User_Volume_Sfx — 0..64
    int drag_enabled;          // 1=finger drag moves paddle, 0=off (default 1)
    int tilt_enabled;          // 1=accelerometer tilt moves paddle, 0=off (default 0)
    int button_speed;          // Pad button speed: 1=VeryLow..5=VeryHigh (default 2 = x1.0; 3 = x1.4 on phones)
    int tilt_speed;            // Tilt sensitivity: 1=VeryLow..5=VeryHigh (default 3=Med)
} ScreenState;

/* Initialize screen state */
void screen_state_init(ScreenState *state);

/* Track wanted for the current state (a MusicTrack), or -1 to keep the
 * one that is playing. */
int screen_desired_music(const ScreenState *state);

/* Update music based on current state */
void screen_update_music(ScreenState *state, MusicManager *music);

/* ---------------------------------------------------------------------------
 * Palette fades — DRAW.ASM:275-356 Shade_Off / Shade_On.
 *
 * init_shade (DRAW.ASM:218-237) builds 32 copies of the palette, copy k with
 * every 6-bit component lowered by 2*k (floored at 0). Shade_Off sets copies
 * 0..31, one per vsync; Shade_On sets 31..0. Both block the game: nothing but
 * the vsync (and calc_random in wait_synchro) runs while they play. The
 * port's assets are the 6-bit palette times 4, so copy k is a subtraction of
 * 8*k from each 8-bit channel (draw.c applies it to the whole picture).
 * Night (MAIN.ASM:6650-6658) is copy 16, and Shade_Off starts from 16 when
 * night is on (DRAW.ASM:282-285).
 * ------------------------------------------------------------------------- */
#define SHADE_OUT   1   /* Shade_Off over the picture that was on screen */
#define SHADE_IN    2   /* Shade_On over the first picture of the next one */
#define SHADE_STEPS 32  /* Shade_Len_32 = 256*3*32 (DRAW.ASM:361) */
#define SHADE_NIGHT 16  /* MAIN.ASM:6650  mov edi,256*3*16 */

/* Which fades the 1999 game plays when it goes from screen `from` to `to`
 * (SHADE_OUT | SHADE_IN, or 0). from = -1: the program has just started. */
int screen_shade_for_transition(int from, int to);

typedef struct {
    int phase;       /* 0 none, 1 Shade_Off, 2 hold (one live frame), 3 Shade_On */
    int level;       /* palette copy on screen, 0..31 */
    int fade_in;     /* Shade_On follows the live frame */
} ShadeFx;

/* Start the fades `flags` (SHADE_OUT/SHADE_IN). night = 1 if the night
 * palette was on screen. */
void shade_start(ShadeFx *s, int flags, int night);
/* Advance one frame. Returns 1 if the frame is a frozen fade frame (show the
 * last picture at s->level and run nothing else), 0 if the game runs this
 * frame; s->level is then the copy to show it with. */
int  shade_step(ShadeFx *s);
/* Call at the end of a live frame: the hold frame starts Shade_On. */
void shade_end_live_frame(ShadeFx *s);
