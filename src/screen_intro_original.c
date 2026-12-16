/* screen_intro_original.c — Startup intro sequence (MAIN.ASM:50-57).
 *
 *   display_intro_2 File_Editor      → Media.gif (publisher splash)
 *   display_intro   File_Credit_B    → credit_b.gif (first credit letter)
 *
 * The animated `intro.flc` logo and credit_m/g/c/w/e letters are part of
 * the Credits menu (MAIN.ASM:146-190 @@credit, implemented in
 * screen_credits.c) and do NOT play at startup.
 *
 * A key or a click ends the wait of the picture on screen (or of credit_b
 * when typed during Media.gif's fade-out, see intro_original_update):
 * MAIN.ASM:53-57 calls display_intro_2 then display_intro without testing
 * the carry that wait_click returns, so the second picture always shows.
 *
 * The optional TakoHi publisher slide is appended under -DTAKOHI_BRANDING
 * (ON by default since the first release; README, GPL §5 notice).
 * It has no ASM counterpart — it's our own porter credit, and
 * -DTAKOHI_BRANDING=OFF gives the 1999 sequence.
 *
 * David feedback (2026-04-21): the previous implementation looped the
 * FLC frames + all six credits at startup; the FLC logo and the extra
 * credits now stay in the Credits menu where the ASM puts them.
 */

#include "screen_intro_original.h"
#include "assets.h"
#include "constants.h"
#include "input_gamepad.h"
#include <raylib.h>

void intro_original_assets_load(IntroOriginalAssets *a) {
    if (!a || a->loaded) return;

    a->media_splash = LoadTexture(ASSETS_BASE "title/media.png");
    a->credit_b     = LoadTexture(ASSETS_BASE "credits/credit_b.png");

#if defined(TAKOHI_BRANDING)
    /* TakoHi publisher logo (final slide before menu, porter credit).
     * Disabled when -DTAKOHI_BRANDING=0 for a strict 1999-parity build. */
    a->takohi_logo = assets_load_takohi_logo();
#else
    a->takohi_logo = (Texture2D){0};
#endif

    intro_original_reset(a);
    a->loaded = 1;
}

void intro_original_assets_unload(IntroOriginalAssets *a) {
    if (!a || !a->loaded) return;
    if (a->media_splash.id != 0) UnloadTexture(a->media_splash);
    if (a->credit_b.id     != 0) UnloadTexture(a->credit_b);
    if (a->takohi_logo.id  != 0) UnloadTexture(a->takohi_logo);
    a->loaded = 0;
}

void intro_original_reset(IntroOriginalAssets *a) {
    if (!a) return;
    a->phase = 0;
    a->timer = 0;
    a->skip  = 0;
    a->alpha = 0.0f;
}

static void goto_menu(ScreenState *state) {
    state->current_menu = 1;
    state->game_mode    = STATE_MENU;
}

/* Advance the fade-in / wait / fade-out timer of the current slide. A key or
 * click seen before the end of the wait cuts the wait short (wait_click);
 * the fades themselves read no input. Returns 1 when the slide is over.
 * The skip is consumed here, so a->skip still set when the slide ends was
 * armed during its fade-out. */
static int update_fade_slide(IntroOriginalAssets *a, int fade_in, int hold,
                             int fade_out) {
    if (a->skip && a->timer >= fade_in && a->timer < fade_in + hold) {
        a->timer = fade_in + hold;
        a->skip  = 0;
    }
    int t = a->timer;
    if (t < fade_in) {
        a->alpha = (float)t / (float)fade_in;
        return 0;
    }
    if (t < fade_in + hold) {
        a->alpha = 1.0f;
        return 0;
    }
    if (t < fade_in + hold + fade_out) {
        a->alpha = 1.0f - (float)(t - fade_in - hold) / (float)fade_out;
        return 0;
    }
    /* fade_out 0: the slide is faded out by the next screen's Shade_Off, so
     * its last picture stays at full strength for that fade to start from. */
    a->alpha = fade_out ? 0.0f : 1.0f;
    return 1;
}

static void next_phase(IntroOriginalAssets *a, int keep_skip) {
    a->phase++;
    a->timer = 0;
    a->skip  = keep_skip ? a->skip : 0;
    a->alpha = 0.0f;
}

void intro_original_update(ScreenState *state, IntroOriginalAssets *a,
                           const FrameInput *input) {
    if (!state || !a || !a->loaded) { goto_menu(state); return; }

    a->timer++;

    /* wait_click ends on a click or any key (MOUSE.ASM:368-387). Each
     * picture starts with wait_keyboard_release, but the fade-out of Media.gif
     * is the Shade_Off of credit_b's load_gif, which comes AFTER that release
     * (MAIN.ASM:868-870, FILE.ASM:549-555): a key typed during it ends
     * credit_b's wait. */
    if ((GetKeyPressed() != 0) || input->click_pressed ||
        gamepad_confirm() || gamepad_start() || gamepad_back())
        a->skip = 1;

    /* Phase 0 — Media Pocket publisher splash (MAIN.ASM:54 File_Editor). */
    if (a->phase == 0) {
        if (a->media_splash.id == 0 ||
            update_fade_slide(a, INTRO_ORIG_MEDIA_IN, INTRO_ORIG_MEDIA_HOLD,
                              INTRO_ORIG_FADE))
            next_phase(a, 1);
        return;
    }

    /* Phase 1 — first credit letter (MAIN.ASM:56 File_Credit_B).
     * display_Intro has no Shade_Off of its own (MAIN.ASM:862-892): credit_b
     * is faded out once, by get_menu's Shade_Off (MAIN.ASM:224-226), which
     * main.c plays on the way to the menu. Only when the TakoHi slide comes
     * between them does credit_b fade out here, as a GIF before the next. */
    if (a->phase == 1) {
        int takohi = (a->takohi_logo.id != 0);
        if (a->credit_b.id == 0 ||
            update_fade_slide(a, INTRO_ORIG_CREDIT_B_IN, INTRO_ORIG_CREDIT_B_HOLD,
                              takohi ? INTRO_ORIG_FADE : 0)) {
            if (takohi) next_phase(a, 0);
            else        goto_menu(state);   /* credit_b stays drawn */
        }
        return;
    }

    /* Phase 2 — TakoHi logo + URL (compile-time opt, porter credit). Its
     * fade-out is get_menu's Shade_Off, as for credit_b without it. */
    if (a->phase == 2) {
        if (a->takohi_logo.id == 0 ||
            update_fade_slide(a, INTRO_ORIG_TAKOHI_FADE, INTRO_ORIG_TAKOHI_HOLD, 0))
            goto_menu(state);   /* the slide stays drawn */
    }
}

static void draw_centered(Texture2D tex, unsigned char alpha) {
    if (tex.id == 0) return;

    float sx = (float)SCREEN_W / (float)tex.width;
    float sy = (float)SCREEN_H / (float)tex.height;
    float s  = (sx < sy) ? sx : sy;
    float w  = tex.width  * s;
    float h  = tex.height * s;
    float x  = (SCREEN_W - w) / 2.0f;
    float y  = (SCREEN_H - h) / 2.0f;
    Rectangle src = {0, 0, (float)tex.width, (float)tex.height};
    Rectangle dst = {x, y, w, h};
    DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 0.0f,
                   (Color){255, 255, 255, alpha});
}

void intro_original_draw(IntroOriginalAssets *a) {
    if (!a || !a->loaded) return;

    ClearBackground((Color){0, 0, 0, 255});

    unsigned char al = (unsigned char)(a->alpha * 255.0f);

    if (a->phase == 0) {
        draw_centered(a->media_splash, al);
    } else if (a->phase == 1) {
        draw_centered(a->credit_b, al);
    } else if (a->phase == 2) {
        /* TakoHi logo centred, scaled to 50% canvas width, + URL below */
        if (a->takohi_logo.id != 0) {
            float max_w = SCREEN_W * 0.5f;
            float sc = (a->takohi_logo.width > max_w)
                     ? max_w / (float)a->takohi_logo.width : 1.0f;
            float dw = a->takohi_logo.width  * sc;
            float dh = a->takohi_logo.height * sc;
            float lx = (SCREEN_W - dw) / 2.0f;
            float ly = (SCREEN_H - dh) / 2.0f - 30;
            Rectangle src = {0, 0, (float)a->takohi_logo.width,
                                    (float)a->takohi_logo.height};
            Rectangle dst = {lx, ly, dw, dh};
            DrawTexturePro(a->takohi_logo, src, dst, (Vector2){0, 0}, 0.0f,
                           (Color){255, 255, 255, al});

            /* URL below logo */
            const char *url = "www.takohi.me";
            int fs = 16;
            int tw = MeasureText(url, fs);
            DrawText(url, (SCREEN_W - tw) / 2, (int)(ly + dh + 20), fs,
                     (Color){180, 180, 200, al});
        }
    }
}
