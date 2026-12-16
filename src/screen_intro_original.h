#pragma once
/* screen_intro_original.h — Startup intro sequence (MAIN.ASM:50-57).
 *
 * Plays two slides before dropping into the main menu:
 *   1. Media Pocket publisher splash — MAIN.ASM:54  File_Editor = Media.gif
 *      (shipped as assets/title/media.png).
 *   2. credit_b.png — MAIN.ASM:56  File_Credit_B (first credit letter).
 *
 * The animated `intro.flc` logo and the remaining credit letters
 * (m/g/c/w/e) are part of the Credits menu (MAIN.ASM:146-190 @@credit),
 * handled by screen_credits.c — they do NOT play at startup.
 */

#include "screen_manager.h"
#include "input_frame.h"
#include <raylib.h>

/* Frame counts of the 1999 sequence. Shade_On / Shade_Off fade the palette
 * in 32 vsyncs (DRAW.ASM:275-356); here they are alpha fades.
 *   Media.gif  display_intro_2 (MAIN.ASM:832-859): Shade_Off of the previous
 *              picture (_Load_Gif, FILE.ASM:553-555), Shade_On, then
 *              wait_click 200.
 *   credit_b   display_intro (MAIN.ASM:863-896): Shade_On of the last 32
 *              colours, 5 frames, Shade_On of the rest, then wait_click 150.
 * The fade-out of each picture is the Shade_Off that opens the next one
 * (the next GIF, or get_menu, MAIN.ASM:224-226). The last slide has no
 * fade-out here: get_menu's Shade_Off is played by main.c. */
#define INTRO_ORIG_FADE              32
#define INTRO_ORIG_MEDIA_IN          INTRO_ORIG_FADE
#define INTRO_ORIG_MEDIA_HOLD       200
#define INTRO_ORIG_CREDIT_B_IN      (INTRO_ORIG_FADE + 5 + INTRO_ORIG_FADE)
#define INTRO_ORIG_CREDIT_B_HOLD    150
/* TakoHi slide (port addition, -DTAKOHI_BRANDING). */
#define INTRO_ORIG_TAKOHI_FADE       20
#define INTRO_ORIG_TAKOHI_HOLD      120

typedef struct {
    Texture2D media_splash;    /* assets/title/media.png — Media Pocket publisher splash */
    Texture2D credit_b;        /* assets/credits/credit_b.png — first credit letter */
    Texture2D takohi_logo;     /* TakoHi logo shown as final slide (compile-time opt) */

    int       phase;           /* 0=media, 1=credit_b, 2=TakoHi */
    int       timer;           /* per-sub-step tick counter */
    int       skip;            /* key/click seen: end the wait of this slide */
    float     alpha;           /* fade-in/out alpha for current slide */

    int       loaded;
} IntroOriginalAssets;

void intro_original_assets_load(IntroOriginalAssets *assets);
void intro_original_assets_unload(IntroOriginalAssets *assets);
void intro_original_reset(IntroOriginalAssets *assets);
void intro_original_update(ScreenState *state, IntroOriginalAssets *assets,
                           const FrameInput *input);
void intro_original_draw(IntroOriginalAssets *assets);
