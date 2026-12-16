#pragma once
/* screen_final.h — Victory animation (Blaster.flc) + post-anim text modal.
 *
 * FILE.ASM:118-183   — 385-frame FLC (First_Frame_Fli + 417-33 Next_Frame_Fli).
 * HISCORE.ASM:5-83   — Display_score_from_final: FLC → final_text → table.
 */

#include "screen_manager.h"
#include "animation.h"
#include "input_frame.h"
#include "assets.h"
#include "game.h"
#include "hiscore.h"
#include "screen_hiscore.h"

/* FinalAssets.phase */
enum {
    FINAL_PHASE_ANIM  = 0,
    FINAL_PHASE_MODAL = 1,
};

typedef struct {
    Animation final_anim;   /* Blaster.flc — 385 frames. */
    int       phase;        /* 0 = anim playing, 1 = modal text panel */
    int       modal_timer;  /* frames since modal began (HISCORE.ASM:46). */
    int       loaded;
} FinalAssets;

/* Load victory animation (385 PNG frames). */
void final_assets_load(FinalAssets *assets);

/* Unload victory animation. */
void final_assets_unload(FinalAssets *assets);

/* Bind the shared font sheet so the modal text renders. */
void final_bind_font(Assets *game_assets);

/* Advance the FLC / modal state machine. */
void final_update(ScreenState *state, FinalAssets *assets, const FrameInput *input,
                  HiscoreScreenState *hs, Hiscores *scores, int score, int level);

/* Draw the animation layer. */
void final_draw(FinalAssets *assets);

/* Draw the post-animation modal text panel.
 * Must be called AFTER final_draw and BEFORE EndDrawing — it needs
 * access to the solo/coop vs duel game context. */
void final_draw_modal(FinalAssets *assets, ScreenState *state, Game *game);

/* Duel game-over panel (HISCORE.ASM:106-141). No FLC, no hiscore table. */
void final_draw_dual_gameover(Game *game);
