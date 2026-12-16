#pragma once
/* screen_credits.h — MAIN.ASM:139-203 @@credit: intro.flc (36
 * pre-converted frames), then the 5 credit GIFs m, g, c, w, e, and again
 * from intro.flc. A key or a click during a GIF's wait leaves to the menu;
 * the FLC reads no input (FILE.ASM:54-114). credit_b belongs to the
 * start-up sequence only (MAIN.ASM:56).
 */

#include "screen_manager.h"
#include "input_frame.h"
#include "animation.h"
#include <raylib.h>

#define CREDITS_SLIDE_COUNT   5
/* display_intro (MAIN.ASM:863-896): Shade_On of the last 32 colours,
 * 5 frames, Shade_On of the rest, then wait_click 150. The fade-out is the
 * Shade_Off that opens the next picture (_Load_Gif, FILE.ASM:553-555, or
 * load_intro_anim, FILE.ASM:67-70). */
#define CREDITS_FADE_IN_FRAMES  (32 + 5 + 32)
#define CREDITS_HOLD_FRAMES    150
#define CREDITS_FADE_OUT_FRAMES 32
#define CREDITS_INTRO_FRAMES 36   /* assets/intro/frame_0001..0036.png   */
#define CREDITS_INTRO_FPS    FLC_FPS   /* animation.h — 5 vsyncs/frame, 60/5 */

typedef enum {
    CREDITS_PHASE_INTRO  = 0,  /* playing intro.flc-equivalent PNG seq  */
    CREDITS_PHASE_SLIDES = 1,  /* cycling the 6 credit letters          */
} CreditsPhase;

typedef struct {
    Animation intro;
    Texture2D slides[CREDITS_SLIDE_COUNT];
    int       slide_count;
    int       current;
    int       timer;
    float     alpha;
    int       skip;      /* key/click seen during this GIF */
    int       loaded;
    CreditsPhase phase;
} CreditsAssets;

void credits_assets_load(CreditsAssets *assets);
void credits_assets_unload(CreditsAssets *assets);
void credits_reset(CreditsAssets *assets);
void credits_update(ScreenState *state, CreditsAssets *assets, const FrameInput *input);
void credits_draw(CreditsAssets *assets);
