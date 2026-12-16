/* screen_menu.c — Original BrickBlaster 7-screen menu.
 *
 * Reproduces the menu table from MAIN.ASM:6896-6942 and the layout from
 * Blaster.inc:23-105. All coordinates are in the 640x480 canvas.
 */

#include "screen_menu.h"
#include "asm_random.h"  /* 1999 generator — asm_get_random is 0..n INCLUSIVE */
#include "font.h"
#include "i18n.h"
#include "letterbox.h"
#include "input_frame.h"
#include "level.h"       /* WORLD_ATOLL */
#include <string.h>
#include <stdio.h>
#include <math.h>

#include "input_gamepad.h"
#if defined(BRICKBLASTER_MOBILE)
#include "mobile_controls.h"
#endif

/* --- Layout constants from Blaster.inc --- */
#define ICON_W           259    /* icon_menu_size_x */
#define ICON_H           260    /* icon_menu_size_y */
#define ICON_DST_X       189    /* icon_menu_pos_x  */
#define ICON_DST_Y       141    /* icon_menu_pos_y  */

#define CURSOR_W          14    /* cursor_menu_size_x */
#define CURSOR_H          18    /* cursor_menu_size_y */
#define CURSOR_SRC_X     526    /* cursor_menu_o      */
#define CURSOR_SRC_Y       0

/* Attract-mode idle timer — frames before triggering demo (Blaster.inc:415).
 * Iter 2 fix #13: alias the canonical DELAI_DATTENTE constant from constants.h. */
#define IDLE_TO_DEMO    DELAI_DATTENTE

/* Music VU meter — Blaster.inc:44-52.
 *   panel_music_pos    = (437, 454)
 *   panel_music_vu_pos = panel_music_pos + (5, 5) = (442, 459)
 *   panel_music_vu_size_y = 9 ; the bar's WIDTH is the volume itself. */
#define MUSIC_VU_X   442
#define MUSIC_VU_Y   459
#define MUSIC_VU_H     9
#define MUSIC_PANEL_X 437
#define MUSIC_PANEL_Y 454
#define MUSIC_PANEL_W  62

/* Source rects in MENU.png for the 7 menu icons (Blaster.inc:23-29). */
static const Rectangle ICON_SRC[7] = {
    /* icon_menu_1_o = 002+(640*49)  */ {  2,  49, ICON_W, ICON_H },
    /* icon_menu_2_o = 262+(640*49)  */ {262,  49, ICON_W, ICON_H },
    /* icon_menu_3_o = 002+(640*310) */ {  2, 310, ICON_W, ICON_H },
    /* icon_menu_4_o = 262+(640*310) */ {262, 310, ICON_W, ICON_H },
    /* icon_menu_5_o = 002+(640*571) */ {  2, 571, ICON_W, ICON_H },
    /* icon_menu_6_o = 262+(640*571) */ {262, 571, ICON_W, ICON_H },
    /* icon_menu_7_o = 002+(640*832) */ {  2, 832, ICON_W, ICON_H },
};

/* MAIN.ASM:518-545 display_menu_icon — current_menu (1..7) → icon index (0..6). */
static const int MENU_TO_ICON[8] = { 0, 0, 1, 2, 5, 3, 4, 6 };

/* The 4 button hit-rects in the icon (MAIN.ASM:6914-6917): pos_x, pos_y, end_x, end_y.
 * Indices: 0=a (TL), 1=b (TR), 2=c (BL), 3=d (BR). */
static const Rectangle BTN_RECT[4] = {
    { 192, 142, 317 - 192, 268 - 142 },   /* a */
    { 322, 142, 447 - 322, 268 - 142 },   /* b */
    { 192, 273, 317 - 192, 399 - 273 },   /* c */
    { 322, 273, 447 - 322, 399 - 273 },   /* d */
};

/* Port: the level editor has no slot in the 1999 menu table (EDITOR.ASM was
 * a separate entry), so the main menu gets a text button in the empty black
 * margin, bottom left, plus the E key. */
static const Rectangle EDITOR_BTN = { 2, 442, 108, 30 };

/* Per-menu, per-button localised label and title (current menu's context). */
static StringId menu_label(int menu, int btn) {
    /* menu 1 main: play/demo/misc/quit */
    static const StringId M1[4] = { STR_M_PLAY, STR_M_DEMO, STR_M_MISC, STR_M_QUIT };
    /* menu 2 players: solo/coop/dual/cancel */
    static const StringId M2[4] = { STR_M_ONE_PLAYER, STR_M_COOP, STR_M_DUAL, STR_M_CANCEL };
    /* menu 3 ctrl player 2: computer/keyboard/joystick/cancel */
    static const StringId M3[4] = { STR_M_COMPUTER, STR_M_KEYBOARD, STR_M_JOYSTICK, STR_M_CANCEL };
    /* menu 4 select world: space/arcade/-/cancel. The port fills the blank
     * slot c — left for the commented-out @@coin_coin world, MAIN.ASM:495-501
     * — with its own fourth world, atoll. */
    static const StringId M4[4] = { STR_M_SPACE, STR_M_ARCADE, STR_M_ATOLL, STR_M_CANCEL };
    /* menu 5 skill: easy/medium/hard/cancel */
    static const StringId M5[4] = { STR_M_EASY, STR_M_MEDIUM, STR_M_HARD, STR_M_CANCEL };
    /* menu 6 misc: hiscore/hiscore-coop/credits/cancel
     * constants.h:410-413 / MAIN.ASM:6913-6941 — slot b is Hiscore-Coop, not Editor.
     * The 1999 editor was never in a menu (key `e` in play with Editor_Flag = 1,
     * MAIN.ASM:1108-1111); the port does not offer it, see screen_editor.c. */
    static const StringId M6[4] = { STR_M_HISCORES, STR_M_HISCORES_COOP, STR_M_CREDITS, STR_M_CANCEL };
    /* menu 7 joystick: analogic/numeric/-/cancel */
    static const StringId M7[4] = { STR_M_ANALOGIC, STR_M_NUMERIC, STR_M_BLANK, STR_M_CANCEL };
    if (btn < 0 || btn > 3) return STR_M_BLANK;
    switch (menu) {
        case 1: return M1[btn]; case 2: return M2[btn]; case 3: return M3[btn];
        case 4: return M4[btn]; case 5: return M5[btn]; case 6: return M6[btn];
        case 7: return M7[btn]; default: return STR_M_BLANK;
    }
}
/* Leading spaces of each 22-character menu_text / menu_text_2 string in the
 * shipped Blaster_en.cfg, Blaster.cfg (FR) and Blaster_es.cfg, indexed
 * [language][menu-1][button][0 = label, 1 = title]. FONTE prints those
 * strings as they are (FONTE.ASM:240-275), padding included, so this is where
 * each word lands. Languages the 1999 game did not have centre by rule. */
static const unsigned char MENU_LEAD[3][7][4][2] = {
    /* EN */ {
        {{9,6}, {9,6}, {5,6}, {9,6}},
        {{6,7}, {3,7}, {3,7}, {8,7}},
        {{7,4}, {7,4}, {7,4}, {8,4}},
        {{8,5}, {8,5}, {0,5}, {8,5}},
        {{9,5}, {8,5}, {9,5}, {8,5}},
        {{5,4}, {3,4}, {7,4}, {8,4}},
        {{7,6}, {7,6}, {0,6}, {8,6}} },
    /* FR */ {
        {{8,4}, {9,4}, {8,4}, {7,4}},
        {{6,7}, {0,7}, {1,7}, {8,7}},
        {{6,2}, {8,2}, {7,2}, {8,2}},
        {{8,4}, {8,4}, {0,4}, {8,5}},
        {{8,6}, {8,6}, {6,6}, {8,6}},
        {{3,8}, {0,8}, {7,8}, {8,8}},
        {{5,7}, {6,7}, {0,7}, {8,7}} },
    /* ES */ {
        {{9,4}, {9,4}, {8,4}, {6,4}},
        {{6,7}, {0,7}, {0,7}, {8,7}},
        {{6,0}, {8,0}, {7,0}, {8,0}},
        {{8,4}, {8,4}, {0,4}, {8,4}},
        {{8,6}, {8,6}, {7,6}, {8,6}},
        {{3,7}, {0,7}, {7,7}, {8,7}},
        {{6,7}, {6,7}, {0,7}, {8,7}} }
};

static int menu_lang_slot(void) {
    switch (i18n_get_language()) {
        case LANG_EN: return 0;
        case LANG_FR: return 1;
        case LANG_ES: return 2;
        default:      return -1;
    }
}

/* x of a 22-character FONTE field starting at x0 that holds s. */
static int menu_text_x(int x0, const char *s, int menu, int btn, int which) {
    int slot = menu_lang_slot();
    int lead;
    if (slot >= 0 && menu >= 1 && menu <= 7 && btn >= 0 && btn <= 3) {
        lead = MENU_LEAD[slot][menu - 1][btn][which];
    } else {
        int n = (int)strlen(s);
        lead = (n < 22) ? (22 - n) / 2 : 0;
    }
    return x0 + lead * FONT_CHAR_W;
}

static StringId menu_title(int menu) {
    switch (menu) {
        case 1: return STR_M_TITLE_1; case 2: return STR_M_TITLE_2;
        case 3: return STR_M_TITLE_3; case 4: return STR_M_TITLE_4;
        case 5: return STR_M_TITLE_5; case 6: return STR_M_TITLE_6;
        case 7: return STR_M_TITLE_7; default: return STR_M_BLANK;
    }
}

/* menu_text_2 is stored per BUTTON. Every button of a menu carries that
 * menu's title, except "retour" of menu 4 in the French Blaster.cfg, which
 * reads "select world" (Blaster.cfg menu_text_4d). */
static const char *menu_button_title(int menu, int btn) {
    if (menu == 4 && btn == 3 && i18n_get_language() == LANG_FR)
        return "select world";
    return i18n(menu_title(menu));
}

/* --- Asset management --- */

void menu_assets_load(MenuAssets *m, Assets *game_assets) {
    if (!m) return;
    m->assets = game_assets;
    m->menu_bg = LoadTexture(ASSETS_BASE "sprites/Blaster.png");
    m->menu_bg_loaded = (m->menu_bg.id != 0);
    menu_enter(m);
    m->font_ready = 0;
    if (game_assets && game_assets->font_sheet_loaded) {
        font_init(&m->font, &game_assets->font_sheet);
        m->font_ready = 1;
    }
}

/* get_menu (MAIN.ASM:221-268), run on every return to the menu:
 * current_menu = 1 (MAIN.ASM:262), Init_Cursor_Menu puts the cursor at
 * (260,200) (MAIN.ASM:721-722), and the title strip starts empty — a title
 * only appears once a button has been pointed at (Print_menu, FONTE.ASM:243-275). */
void menu_enter(MenuAssets *m) {
    if (!m) return;
    m->hover_button  = -1;
    m->cursor_x      = 260;
    m->cursor_y      = 200;
    m->last_cursor_x = m->cursor_x;
    m->last_cursor_y = m->cursor_y;
    m->idle_frames   = 0;
    m->title_menu    = 0;
    m->title_btn     = -1;
    /* The pointer takes over only once it moves (see menu_handle_input). */
    Vector2 mp = GetMousePosition();
    m->last_mouse_x  = mp.x;
    m->last_mouse_y  = mp.y;
}

void menu_assets_unload(MenuAssets *m) {
    if (!m) return;
    if (m->menu_bg_loaded) { UnloadTexture(m->menu_bg); m->menu_bg_loaded = 0; }
}

/* Coord helpers: use shared letterbox.h. */
static Vector2 screen_to_canvas(int sx, int sy) {
    return letterbox_screen_to_canvas((Vector2){ (float)sx, (float)sy });
}

static int hit_test_button(int cx, int cy) {
    Vector2 p = { (float)cx, (float)cy };
    for (int i = 0; i < 4; i++) {
        if (CheckCollisionPointRec(p, BTN_RECT[i])) return i;
    }
    return -1;
}

/* --- Action handling --- */

/* Apply the action for (current_menu, button). Mirrors MAIN.ASM:328-440. */
static void menu_apply_action(ScreenState *state, int menu, int btn) {
    switch (menu) {
        case 1: /* main */
            switch (btn) {
                case 0: /* play — full flow through players/ctrl/world/skill */
                    state->demo_flag = 0;
                    state->current_menu = 2;  /* players screen */
                    break;
                case 1: /* demo — launch directly (MAIN.ASM:85-115).
                         * P1-ASM-15: MAIN.ASM:87-90 mov eax,1 / call
                         * get_random / inc eax — coin flip + 1 → {1,2},
                         * so the attract demo alternates solo/coop. */
                    state->demo_flag = 1;
                    state->nbs_player = asm_get_random(1) + 1;
                    state->dual_flag  = 0;
                    state->difficulte = 2;
                    /* MAIN.ASM:92-95  mov eax,1 / call get_random /
                     * add eax,'0' / mov world,al — coin flip → world 0/1. */
                    state->world = asm_get_random(1);
                    /* MAIN.ASM:99-101  demo entry skips the ready overlay:
                     *   mov game_mode,PLAYING
                     *   mov demo_counter,DELAI_DEMO
                     *   mov demo_flag,On
                     * The ball is launched with a fixed velocity by the
                     * game side (MAIN.ASM:2762-2764  sens_x=+3, sens_y=-4). */
                    state->game_mode = STATE_PLAYING;
                    break;
                case 2: state->current_menu = 6; break;   /* misc */
                case 3: state->quit_requested = 1; break;  /* quit */
            }
            break;
        case 2: /* players */
            switch (btn) {
                case 0: state->nbs_player = 1; state->dual_flag = 0;
                        state->current_menu = 4; break;                         /* solo */
                case 1: state->nbs_player = 2; state->dual_flag = 0;
                        state->current_menu = 3; break;                         /* coop */
                case 2: state->nbs_player = 2; state->dual_flag = 1;
                        state->current_menu = 3; break;                         /* dual */
                case 3: state->current_menu = 1; break;                         /* cancel */
            }
            break;
        case 3: /* ctrl player 2 — computer/keyboard/joystick */
            switch (btn) {
                case 0: state->control_p2 = 0; state->current_menu = 4; break; /* computer */
                case 1: state->control_p2 = 1; state->current_menu = 4; break; /* keyboard */
                case 2: state->control_p2 = 2; state->current_menu = 7; break; /* joystick */
                case 3: state->current_menu = 2; break;                        /* cancel */
            }
            break;
        case 4: /* select world */
            switch (btn) {
                case 0: state->world = 0; state->current_menu = 5; break;       /* space */
                case 1: state->world = 1; state->current_menu = 5; break;       /* arcade */
                case 2: state->world = WORLD_ATOLL; state->current_menu = 5; break; /* atoll (port) */
                case 3: state->current_menu = (state->nbs_player > 1) ? 3 : 2; break; /* cancel */
            }
            break;
        case 5: /* skill */
            switch (btn) {
                case 0: state->difficulte = 1; state->game_mode = STATE_READY_TO_PLAY; break;
                case 1: state->difficulte = 2; state->game_mode = STATE_READY_TO_PLAY; break;
                case 2: state->difficulte = 4; state->game_mode = STATE_READY_TO_PLAY; break;
                case 3: state->current_menu = 4; break;
            }
            break;
        case 6: /* miscellaneous */
            switch (btn) {
                case 0: state->hiscore_mode = 0; state->game_mode = STATE_HISCORE; break;
                /* constants.h:411 M_SCORE_2: slot b opens the coop hiscore table */
                case 1: state->hiscore_mode = 1; state->game_mode = STATE_HISCORE; break;
                case 2: state->game_mode = STATE_CREDITS; break;
                case 3: state->current_menu = 1; break;
            }
            break;
        case 7: /* joystick — analogic/numeric both confirm and return to world */
            switch (btn) {
                case 0: case 1: state->current_menu = 4; break;
                case 2: break;
                case 3: state->current_menu = 3; break;
            }
            break;
    }
}

/* --- Input --- */

void menu_handle_input(ScreenState *state, MenuAssets *m, AudioState *audio,
                       const FrameInput *input) {
    if (!state || !m) return;

    int menu = state->current_menu;
    if (menu < 1 || menu > 7) { state->current_menu = 1; menu = 1; }

#if !defined(PLATFORM_WEB) && !defined(PLATFORM_ANDROID)
    /* ESC quits the game from ANY menu page, as in 1999: get_menu turns a
     * click made with ESC down into m_quit (MAIN.ASM:328-332), which falls
     * through to `stc / ret` (MAIN.ASM:401-407) and intro jumps to @@exit
     * (MAIN.ASM:79-80). A browser tab or an Android app cannot be closed by
     * the game, so there ESC keeps the "back" below. */
    if (IsKeyPressed(KEY_ESCAPE)) {
        m->idle_frames = 0;
        state->quit_requested = 1;
        return;
    }
#endif
    /* Gamepad B (and ESC on web / Android) → cancel-equivalent (button d
     * when present); port addition for players without a mouse. */
    if (IsKeyPressed(KEY_ESCAPE) || gamepad_back()) {
        m->idle_frames = 0;
        if (menu == 1) state->quit_requested = 1;
        else menu_apply_action(state, menu, 3);
        return;
    }

    /* Mouse / touch position → hover button. */
    int touching = (GetTouchPointCount() > 0);
    Vector2 mp = touching ? GetTouchPosition(0) : GetMousePosition();
    Vector2 cp = screen_to_canvas((int)mp.x, (int)mp.y);
    int has_pointer = (cp.x >= 0 && cp.x < SCREEN_W && cp.y >= 0 && cp.y < SCREEN_H);
    /* The cursor keeps its (260,200) start until the mouse actually moves or
     * a finger touches, so the reset done by menu_enter is visible. */
    int pointer_moved = touching || input->click_pressed ||
                        mp.x != m->last_mouse_x || mp.y != m->last_mouse_y;
    if (!touching) { m->last_mouse_x = mp.x; m->last_mouse_y = mp.y; }
    if (has_pointer && pointer_moved) {
        m->cursor_x = (int)cp.x;
        m->cursor_y = (int)cp.y;
    }

    /* detect_button tests the cursor sprite's position itself
     * (MAIN.ASM:603-614), wherever it came from. */
    int hover = hit_test_button(m->cursor_x, m->cursor_y);

    /* Keyboard arrows / D-pad cycle the 2x2 grid. */
    int kb_changed = 0;
    int sel = (m->hover_button < 0) ? 0 : m->hover_button;
    if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A) || gamepad_left_pressed())  { sel ^= 1; kb_changed = 1; }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || gamepad_right_pressed()) { sel ^= 1; kb_changed = 1; }
    if (IsKeyPressed(KEY_UP)    || IsKeyPressed(KEY_W) || gamepad_up_pressed())    { sel ^= 2; kb_changed = 1; }
    if (IsKeyPressed(KEY_DOWN)  || IsKeyPressed(KEY_S) || gamepad_down_pressed())  { sel ^= 2; kb_changed = 1; }
    if (kb_changed) {
        m->hover_button = sel;
        m->idle_frames = 0;
        /* Move cursor visualisation to the centre of the selected quadrant. */
        Rectangle r = BTN_RECT[sel];
        m->cursor_x = (int)(r.x + r.width / 2);
        m->cursor_y = (int)(r.y + r.height / 2);
    } else {
        m->hover_button = hover;
    }
    /* Print_menu keeps the last title printed (FONTE.ASM:264-273): pointing
     * at no button clears the label, not the title. */
    if (m->hover_button >= 0) {
        m->title_menu = menu;
        m->title_btn  = m->hover_button;
    }

    if (menu == 1) {
        Vector2 cur = { (float)m->cursor_x, (float)m->cursor_y };
        int on_editor = has_pointer && CheckCollisionPointRec(cur, EDITOR_BTN);
        if (IsKeyPressed(KEY_E) || (input->click_pressed && on_editor)) {
            audio_play(audio, SFX_POWERUP_COLLECT);
            state->edit_world = state->world;   /* the world last played */
            state->edit_level = 0;              /* resume where editing stopped */
            state->game_mode  = STATE_EDIT;
            m->idle_frames    = 0;
            input_wait_click_release();
            return;
        }
    }

    /* Music VU meter drag — MAIN.ASM:649-689 detect_button_music, called from
     * the menu loop at MAIN.ASM:295. The hit zone is the 62 px trough grown by
     * 10 px above and below (MAIN.ASM:652-667), and the level is taken raw
     * from the cursor:
     *     mov eax,cursor_1.sprite_pos_x
     *     sub eax,panel_music_vu_pos_x
     *     mov user_volume,al / mov master_volume,al
     * The 1..64 clamp exists only for the bar's width, not for the stored
     * value. Returning carry skips the rest of the menu handling that frame. */
    {
        Rectangle vu_zone = { MUSIC_VU_X, MUSIC_VU_Y - 10,
                              MUSIC_PANEL_W, MUSIC_VU_H + 20 };
        Vector2 cp = { (float)m->cursor_x, (float)m->cursor_y };
        if (has_pointer && IsMouseButtonDown(MOUSE_LEFT_BUTTON) &&
            CheckCollisionPointRec(cp, vu_zone)) {
            int v = m->cursor_x - MUSIC_VU_X;
            if (v < 0)  v = 0;
            if (v > 64) v = 64;
            state->music_volume = v;
            m->idle_frames = 0;          /* MAIN.ASM:325-327  @@click re-arms */
            return;
        }
    }

    /* Idle counter. MAIN.ASM:569-583 detect_reset_ecx re-arms ONLY when the
     * cursor position actually changed:
     *     mov eax,cursor_1.sprite_pos_x / cmp eax,back_x / jne @@reset
     *     mov ebx,cursor_1.sprite_pos_y / cmp ebx,back_y / jne @@reset
     *     ret                       ; same position → keep counting
     * A pointer resting motionless ON a button does not re-arm anything —
     * the port used to reset on `hover >= 0`, which stalled the attract mode
     * indefinitely whenever the mouse happened to sit over a quadrant.
     * A click re-arms separately, via @@click (MAIN.ASM:325-327). */
    if (m->cursor_x != m->last_cursor_x || m->cursor_y != m->last_cursor_y) {
        m->last_cursor_x = m->cursor_x;
        m->last_cursor_y = m->cursor_y;
        m->idle_frames   = 0;
    } else if (input->click_pressed || kb_changed ||
               gamepad_confirm() || gamepad_start()) {
        m->idle_frames = 0;
    } else {
        m->idle_frames++;
    }

    /* P1-ASM-16: Auto-demo on idle, DELAI_DATTENTE=600 (Blaster.inc:415).
     * Runs in EVERY menu, not just menu 1: get_menu has a single wait loop
     * (MAIN.ASM:279-323) and every navigation jumps back to @@restart_menu →
     * @@again2, which re-arms ecx. Falling through to ecx == 0 exits with
     * `clc` (MAIN.ASM:321-323), and intro takes `jnc @@demo` (MAIN.ASM:67-68)
     * whatever submenu the player was sitting in. */
    if (m->idle_frames >= IDLE_TO_DEMO) {
        state->demo_flag  = 1;
        /* MAIN.ASM:313-317 — the timeout exit resets the session settings
         * before returning clc:
         *   mov difficulte,MEDIUM / mov control_2,COMPUTER
         *   mov nbs_player,1 / mov dual_flag,Off / mov coop_flag,Off
         * nbs_player is then re-drawn by @@demo below, per MAIN.ASM:87-95. */
        state->control_p2 = 0;   /* COMPUTER */
        /* Same draws as the demo button above — MAIN.ASM:87-95:
         * get_random(1)+1 for nbs_player, get_random(1) for world. */
        state->nbs_player = asm_get_random(1) + 1;
        state->dual_flag  = 0;
        state->difficulte = 2;
        state->world      = asm_get_random(1);
        /* MAIN.ASM:99-101  mov game_mode,PLAYING — demo starts in play
         * state directly, never on the "ready ?" overlay. */
        state->game_mode  = STATE_PLAYING;
        m->idle_frames    = 0;
        return;
    }

    /* Confirm: click on a quadrant, ENTER/SPACE on selected, gamepad A. */
    int confirm_keyboard =
        (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || gamepad_confirm());

    if (input->click_pressed) {
        int hit = hit_test_button(m->cursor_x, m->cursor_y);
        if (hit >= 0) {
            audio_play(audio, SFX_POWERUP_COLLECT);
            m->hover_button = hit;
            m->idle_frames = 0;
            menu_apply_action(state, menu, hit);
            /* MOUSE.ASM:420-433 / MAIN.ASM:266-270 — debounce: wait until
             * the click that selected this menu item is released before
             * the next screen reads read_click. Without this a held mouse
             * button bleeds into the next screen (e.g. demo exits frame 1). */
            input_wait_click_release();
            return;
        }
    } else if (confirm_keyboard && m->hover_button >= 0) {
        audio_play(audio, SFX_POWERUP_COLLECT);
        m->idle_frames = 0;
        menu_apply_action(state, menu, m->hover_button);
        input_wait_click_release();
        return;
    }
}

/* --- Drawing --- */

static void blit(Texture2D tex, Rectangle src, float dst_x, float dst_y, Color tint) {
    Rectangle dst = { dst_x, dst_y, src.width, src.height };
    DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 0.0f, tint);
}

void menu_draw(ScreenState *state, MenuAssets *m) {
    if (!state || !m) return;

    int menu = state->current_menu;
    if (menu < 1 || menu > 7) menu = 1;

    /* Clear canvas to black (Blaster.png has alpha=0 at edges). */
    ClearBackground((Color){0, 0, 0, 255});

    /* 1. Background — Blaster.png covers the full 640x480 canvas. */
    if (m->menu_bg_loaded) {
        Rectangle src = { 0, 0, (float)m->menu_bg.width, (float)m->menu_bg.height };
        blit(m->menu_bg, src, 0, 0, WHITE);
    }

    /* 1b. "Brick Blaster" logo (623x114) at (0, 0) — sourced from MENU.png
     * at (0, 1103). Blaster.inc:178-182 icon_logo_o/pos/size. */
    if (m->assets && m->assets->menu_image_loaded) {
        Rectangle lsrc = { 0, 1103, 623, 114 };
        blit(m->assets->menu_image, lsrc, 0, 0, WHITE);
    }

    /* 1c. Music VU meter — MAIN.ASM:788-820 Init_Cursor_Menu hijacks the
     * ball_1 sprite as a red bar whose WIDTH is the volume:
     *     movzx eax,user_volume
     *     cmp eax,1  / jae @@ok2 / mov eax,1     ; clamp low
     *     cmp eax,64 / jbe @@ok3 / mov eax,64    ; clamp high
     *     mov [edx.sprite_size_x],eax
     * Blaster.inc:47-52  panel_music_vu_red_o = 452+(screen_x*9), size_y 9,
     * pos = panel_music_pos (437,454) + (5,5) = (442,459).
     * The empty trough is already part of the menu background art. */
    if (m->assets && m->assets->menu_image_loaded) {
        int vol = state ? state->music_volume : 32;
        if (vol < 1)  vol = 1;
        if (vol > 64) vol = 64;
        Rectangle vsrc = { 452, 9, (float)vol, (float)MUSIC_VU_H };
        blit(m->assets->menu_image, vsrc, MUSIC_VU_X, MUSIC_VU_Y, WHITE);
    }

    /* 1d. Music note beside the VU meter — MAIN.ASM:249-254 draw_shape of
     * panel_note: 11x11 taken from MENU at (467,26), put at (468,441)
     * (Blaster.inc:35-39). */
    if (m->assets && m->assets->menu_image_loaded) {
        Rectangle nsrc = { 467, 26, 11, 11 };
        blit(m->assets->menu_image, nsrc, 468, 441, WHITE);
    }

    /* 2. Menu icon (259x260) at (189, 141), source from MENU.png. */
    if (m->assets && m->assets->menu_image_loaded) {
        Rectangle isrc = ICON_SRC[MENU_TO_ICON[menu]];
        blit(m->assets->menu_image, isrc, ICON_DST_X, ICON_DST_Y, WHITE);
    }

    /* 2b. Port: slot c of the world icon has no embossed glyph (the world it
     * was drawn for never shipped). Give Atoll a wave in the same darker
     * tone the art uses for its S and A. */
    if (menu == 4) {
        Rectangle r = BTN_RECT[2];
        float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.5f;
        int k, i;
        for (k = -1; k <= 1; k++) {
            Vector2 prev = { cx - 34.0f, cy + k * 14.0f };
            for (i = 1; i <= 34; i++) {
                float x = cx - 34.0f + i * 2.0f;
                Vector2 p = { x, cy + k * 14.0f + 5.0f * sinf((x - cx) * 0.19f) };
                DrawLineEx(prev, p, 4.0f, (Color){ 120, 10, 80, 150 });
                prev = p;
            }
        }
    }

    /* 3. Rounded highlight ring around the hovered quadrant — mirrors the
     * disc shape of the menu icon (each button occupies one quadrant of a
     * circular plate). The ASM pulsed the icon palette; with RGBA assets
     * we draw a thin ring instead. Subtle pulse keeps it alive visually. */
    if (m->hover_button >= 0) {
        Rectangle r = BTN_RECT[m->hover_button];
        float cx = r.x + r.width  * 0.5f;
        float cy = r.y + r.height * 0.5f;
        float radius = (r.width < r.height ? r.width : r.height) * 0.5f - 4.0f;
        float pulse = 0.5f + 0.5f * cosf((float)GetTime() * 4.0f);
        unsigned char a = (unsigned char)(140.0f + 80.0f * pulse);
        DrawCircleLines((int)cx, (int)cy, radius,      (Color){255, 255, 255, a});
        DrawCircleLines((int)cx, (int)cy, radius - 1, (Color){255, 255, 255, a});
    }

    /* 3b. Editor button (port) — main menu only. */
    if (menu == 1 && m->font_ready) {
        Vector2 cur = { (float)m->cursor_x, (float)m->cursor_y };
        int hot = CheckCollisionPointRec(cur, EDITOR_BTN);
        const char *lbl = i18n(STR_M_EDITOR);
        int lw = font_string_width(&m->font, lbl);
        if (hot) DrawRectangleRoundedLines(EDITOR_BTN, 0.3f, 6, 1.0f, (Color){ 255, 255, 255, 190 });
        font_draw_string(&m->font, lbl,
                         (int)(EDITOR_BTN.x + (EDITOR_BTN.width - lw) / 2),
                         (int)(EDITOR_BTN.y + (EDITOR_BTN.height - FONT_CHAR_H) / 2),
                         hot ? WHITE : (Color){ 190, 190, 210, 255 });
    }

    /* 4. Cursor (14x18) pointer sprite. Its top-left corner IS the cursor
     * position that detect_button tests (MAIN.ASM:603-614). */
    if (m->assets && m->assets->menu_image_loaded) {
        Rectangle csrc = { CURSOR_SRC_X, CURSOR_SRC_Y, CURSOR_W, CURSOR_H };
        blit(m->assets->menu_image, csrc, (float)m->cursor_x, (float)m->cursor_y, WHITE);
    }

    /* 5. Text, both printed by Print_menu (FONTE.ASM:243-275) with the
     * .cfg strings as they are, 22 characters, padding included:
     *  - the label of the button under the cursor in Panel_Info, which
     *    refresh_text (MAIN.ASM:555-565) puts at
     *      x = cursor.x - panel_menu_size_x/2 + cursor_menu_size_x/2
     *      y = cursor.y + cursor_menu_size_y
     *    (Init_Cursor_Menu bounds that sprite to 0..screen_x-330);
     *  - the title of that button in Panel_Score at panel_menu2_pos =
     *    (155+8, 446) (Blaster.inc:60-64), left as it is when the cursor
     *    leaves the buttons, and empty until a first button is pointed at. */
    if (m->font_ready) {
        BitmapFont *font = &m->font;

        if (m->title_btn >= 0) {
            const char *title = menu_button_title(m->title_menu, m->title_btn);
            font_draw_string(font, title,
                             menu_text_x(163, title, m->title_menu, m->title_btn, 1),
                             446, WHITE);
        }

        if (m->hover_button >= 0) {
            const char *label = i18n(menu_label(menu, m->hover_button));
            if (label && label[0]) {
                int px = m->cursor_x - 330 / 2 + CURSOR_W / 2;
                if (px < 0) px = 0;
                if (px > SCREEN_W - 330) px = SCREEN_W - 330;
                font_draw_string(font, label,
                                 menu_text_x(px, label, menu, m->hover_button, 0),
                                 m->cursor_y + CURSOR_H, WHITE);
            }
        }
    }
}
