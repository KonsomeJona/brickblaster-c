/* screen_hiscore.c  High score display and name entry
 * HISCORE.ASM:178-212 _Display_score / print_score
 * HISCORE.ASM:278-344 Get_name
 * HISCORE.ASM:358-382 Print_Cursor (blinking cursor)
 *
 * All text rendered with FONTE bitmap font (original style).
 */

#include "screen_hiscore.h"
#include "assets.h"
#include "font.h"
#include "constants.h"
#include "paths.h"
#include "asm_random.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#if defined(PLATFORM_ANDROID)
    #include "input_wear.h"
#endif
#if defined(BRICKBLASTER_MOBILE)
    #include "mobile_controls.h"
#endif
#include "input_gamepad.h"
#include "letterbox.h"

/* Name-entry wheel alphabet — the FULL 1999 font, FONTE.ASM:418-419:
 *   Fonte db 'abcdefghijklmnopqrstuvwxyz0123456789+-#!?:.& '  (45 glyphs)
 * Get_name (HISCORE.ASM:312-316) accepts any byte in [0x20,0x80) and folds it
 * with `or al,20h`, so punctuation is reachable in the original — the shipped
 * Blaster.scr even contains "pas cool !!!!!". The port used to expose only
 * 37 values (a-z, space, 0-9), making '!' and '.' impossible to enter. */
#define NAME_CHARSET_SIZE 45
static const char s_name_charset[NAME_CHARSET_SIZE + 1] =
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789"
    "+-#!?:.& ";

/* Index of ' ' in s_name_charset — the blank the wheel starts on. */
#define NAME_SPACE_IDX 44

/* HISCORE.ASM:291-294  Get_name blanks all 15 slots before reading input.
 * Exposed so callers do not have to know where ' ' sits in the charset —
 * it moved from 26 to 44 when the wheel grew to the full 45-glyph font. */
void hiscore_blank_name_entry(HiscoreScreenState *hs) {
    if (!hs) return;
    for (int i = 0; i < HISCORE_NAME_LEN; i++) hs->letter_values[i] = NAME_SPACE_IDX;
}

static int name_char_to_value(char c) {
    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    for (int i = 0; i < NAME_CHARSET_SIZE; i++)
        if (s_name_charset[i] == c) return i;
    return NAME_SPACE_IDX;
}

/* HISCORE.ASM:312-323  Get_name: a byte in [20h,80h) is folded with
 * `or al,20h` and stored with stosb, which moves edi PAST it. `cmp B [edi],' '
 * / jb @@again` refuses the key once edi has left the 15 name bytes (the
 * score_end byte after them is below ' '). name_entry_pos is edi: 0..15. */
void hiscore_name_type_char(HiscoreScreenState *hs, int key) {
    if (!hs) return;
    if (key < 0x20 || key >= 0x80) return;
    if (hs->name_entry_pos < 0 || hs->name_entry_pos >= HISCORE_NAME_LEN) return;
    hs->letter_values[hs->name_entry_pos] = name_char_to_value((char)key);
    hs->name_entry_pos++;
}

/* HISCORE.ASM:325-331  @@del: cmp edi,name_adrs_min / je @@again /
 * dec edi / mov B [edi],' ' — step back, then blank the letter there. */
void hiscore_name_backspace(HiscoreScreenState *hs) {
    if (!hs) return;
    if (hs->name_entry_pos <= 0) return;
    if (hs->name_entry_pos > HISCORE_NAME_LEN) hs->name_entry_pos = HISCORE_NAME_LEN;
    hs->name_entry_pos--;
    hs->letter_values[hs->name_entry_pos] = NAME_SPACE_IDX;
}

/* Slot the letter wheel acts on. After the 15th typed letter the cursor sits
 * past the end (as edi does); the wheel then works on the last slot. */
static int ne_slot(const HiscoreScreenState *hs) {
    int p = hs->name_entry_pos;
    if (p < 0) p = 0;
    if (p > HISCORE_NAME_LEN - 1) p = HISCORE_NAME_LEN - 1;
    return p;
}

char hiscore_name_char_at(const HiscoreScreenState *hs, int slot) {
    if (!hs || slot < 0 || slot >= HISCORE_NAME_LEN) return ' ';
    int lv = hs->letter_values[slot];
    if (lv < 0 || lv >= NAME_CHARSET_SIZE) lv = NAME_SPACE_IDX;
    return s_name_charset[lv];
}

static BitmapFont s_font;
static int s_font_ready = 0;

/* Print_score (FONTE.ASM:187-206): the 15 struc_score lines are printed as
 * one text — "000000  00  name..........." — from panel_hiscore_o =
 * bord_x+8, bord_y+22 = (120, 22) (Blaster.inc:209, 445-446), 15 px per
 * glyph (_Print adds edx = Fonte_size_x), 30 px per line (Fonte_Next_Line,
 * FONTE.ASM:416). The name starts at column 12:
 * name_pos_x = (bord_x+8)+(12*fonte_size_x) = 300 (HISCORE.ASM:227). */
#define TABLE_X      120
#define TABLE_Y       22
#define LETTER_W      15
#define ROW_H         30
#define COL_NAME    (TABLE_X + 12 * LETTER_W)
#define ROW_Y(i)    (TABLE_Y + (i) * ROW_H)

/* Print_Cursor (HISCORE.ASM:358-382): Cursor_o = (486,19) of the sprite
 * sheet (Blaster.inc:133), 15x22, alternating with the cell 15 px to its
 * right every 10 frames (cursor_cli xor fonte_size_x). */
#define CURSOR_SX   486
#define CURSOR_SY    19

/* create_border pillars (MAIN.ASM:5825-5852, Blaster.inc:362-365), stamped
 * by load_file_fond (FILE.ASM:388) on every background, this one included.
 * Same cells as draw.c. */
static const Rectangle HS_BORDER_LEFT  = { 579, 610, 42, 96 };
static const Rectangle HS_BORDER_RIGHT = { 579, 514, 42, 96 };

/* Touch name-entry buttons — NOT in the 1999 game, kept on purpose
 * (commit 3505838: pen/tablet players on a Windows Surface had no keyboard
 * and were stuck on this screen). Get_name only reads typed characters.
 * They stand in a column in the right margin, outside the pillars, so they
 * cover none of the 15 table lines (the last one ends at y = 464).
 *   << prev slot  >> next slot  - prev letter  + next letter  OK confirm
 * The player can also tap a name slot directly to focus it. */
#define NE_BTN_X    578
#define NE_BTN_W     56
#define NE_BTN_H     30
#define NE_BTN_GAP   10
#define NE_BTN_COUNT  5
#define NE_BTN_Y0   150

enum { NE_BTN_PREV_SLOT, NE_BTN_NEXT_SLOT,
       NE_BTN_PREV_LETTER, NE_BTN_NEXT_LETTER,
       NE_BTN_OK };

/* Forward decls — hit-test helpers are defined below but used in the
 * update() function that precedes them. */
static Rectangle ne_btn_rect(int idx);
static Rectangle ne_slot_rect(int slot_idx, int entry_row_y);
static int pt_in_rect(float x, float y, Rectangle r);

/* Name input length matches the ASM field: name_size = 15 (HISCORE.ASM:477). */
#define INPUT_NAME_LEN  HISCORE_NAME_LEN

/* Last entered name — initialised to all spaces to match the ASM Get_name
 * behaviour, which fills the buffer with ' ' before input (HISCORE.ASM:291-294). */
static char s_last_name[INPUT_NAME_LEN + 1] =
    "               ";  /* 15 spaces */

void hiscore_screen_load(HiscoreScreenState *hs, Assets *game_assets) {
    if (!hs) return;
    if (hs->loaded) return;

    /* Backgrounds, pillars and the cursor come from the game's assets:
     * Load_Picture_HiScore reads the same 0W_0N.gif files and sprite sheet
     * as the boards (FILE.ASM:403-441). Default: background 01 of world 0. */
    hs->assets = game_assets;
    hs->bg_set = 0;
    hs->bg_num = 0;
    hs->bg_from_menu = 0;
    hs->name_entry_active = 0;
    hs->name_entry_pos = 0;
    hs->cursor_blink = 0;
    hs->entry_rank = 0;
    for (int i = 0; i < INPUT_NAME_LEN; i++) {
        char c = s_last_name[i];
        hs->letter_values[i] = name_char_to_value(c);
    }

    if (game_assets && game_assets->font_sheet_loaded) {
        font_init(&s_font, &game_assets->font_sheet);
        s_font_ready = 1;
    }

    hs->loaded = 1;
}

void hiscore_screen_unload(HiscoreScreenState *hs) {
    if (!hs || !hs->loaded) return;
    hs->assets = NULL;   /* owned by main */
    hs->loaded = 0;
}

void hiscore_screen_open_from_menu(HiscoreScreenState *hs, int world) {
    if (!hs) return;
    hs->bg_from_menu = 1;
    hs->menu_world   = world;
}

void hiscore_screen_set_level_background(HiscoreScreenState *hs, int world, int level) {
    if (!hs) return;
    hs->bg_from_menu = 0;
    hs->bg_set = world & 1;
    /* next_fond / load_file_fond: `and eax,0111b`, the 8-file cycle
     * (FILE.ASM:352-356), as draw_background does for the board. */
    hs->bg_num = (level >= 1) ? (level - 1) % 8 : 0;
}


/* HISCORE.ASM:178-212  _Display_score after a game: Load_Score,
 * detect_new_score, print_score, get_name. The table is always shown; only the
 * name entry depends on the score qualifying (detect_new_score leaves
 * name_adrs = Off otherwise, HISCORE.ASM:235-237, and Get_name falls through
 * to its click wait, HISCORE.ASM:281-282, 341-344). Get_name saves the file
 * on Enter or ESC (HISCORE.ASM:333-338). */
void hiscore_screen_open_after_game(ScreenState *state, HiscoreScreenState *hs,
                                    Hiscores *scores, int mode, int score,
                                    int level, int new_game_after) {
    if (!state || !hs || !scores) return;
    if (hiscore_qualifies(scores, mode, score)) {
        int rank = hiscore_insert(scores, mode, "???????????????", score, level);
        hs->entry_rank = (rank >= 0) ? rank : 0;
        hs->name_entry_active = 1;
        hs->name_entry_pos = 0;
        /* HISCORE.ASM:291-294 — blank all 15 slots before input. */
        hiscore_blank_name_entry(hs);
    } else {
        hs->name_entry_active = 0;   /* table only */
    }
    state->hiscore_mode      = mode;
    state->hiscore_from_game = new_game_after;
    state->game_mode         = STATE_HISCORE;
}

/* Leave the hiscore table. MAIN.ASM:1092-1093 `cmp game_mode,NEW_PLAY / je
 * @@play_again` then @@play_again (MAIN.ASM:1194-1211) sets READY_TO_PLAY and
 * jumps to start_new_game (MAIN.ASM:995-1028), which resets current_level,
 * nbs_ball and the score — a fresh game, with no trip through the menu.
 * Only a table opened from the menu returns to the menu. */
static void hiscore_leave(ScreenState *state) {
    if (state->hiscore_from_game) {
        state->hiscore_from_game = 0;
        state->game_mode         = STATE_READY_TO_PLAY;
    } else {
        /* @@hiscore_1/2 → jmp intro → get_menu: main menu (MAIN.ASM:262). */
        state->game_mode    = STATE_MENU;
        state->current_menu = 1;
    }
}

void hiscore_screen_update(ScreenState *state, HiscoreScreenState *hs, Hiscores *scores,
                           const FrameInput *input) {
    if (!state || !hs) return;
    if (hs->bg_from_menu) {
        /* FILE.ASM:437-439  mov eax,3 / call get_random / call load_file_fond:
         * get_random is inclusive (MAIN.ASM:5102-5124), so 01..04. */
        hs->bg_from_menu = 0;
        hs->bg_set = hs->menu_world & 1;
        hs->bg_num = asm_get_random(3);
    }
    hs->cursor_blink++;

    if (!hs->name_entry_active) {
        if (GetKeyPressed() != 0 || input->click_pressed
            || gamepad_confirm() || gamepad_back()
#if defined(PLATFORM_ANDROID)
            || wear_consume_crown_press()
#endif
        ) {
            hiscore_leave(state);
        }
        return;
    }

    /* Name entry mode — HISCORE.ASM:296-331.
     * The letter wheel (arrows / gamepad / touch) is a port addition for
     * players without a keyboard; Get_name only reads typed characters.
     * No W/A/S/D aliases here: those are letters, and a typed 'd' used to
     * move the cursor AND write the letter. */
    if (IsKeyPressed(KEY_UP) || gamepad_up_pressed())
        hs->letter_values[ne_slot(hs)] = (hs->letter_values[ne_slot(hs)] + 1) % NAME_CHARSET_SIZE;
    if (IsKeyPressed(KEY_DOWN) || gamepad_down_pressed())
        hs->letter_values[ne_slot(hs)] = (hs->letter_values[ne_slot(hs)] + NAME_CHARSET_SIZE - 1) % NAME_CHARSET_SIZE;
    if (IsKeyPressed(KEY_RIGHT) || gamepad_right_pressed()) {
        if (hs->name_entry_pos < INPUT_NAME_LEN - 1) hs->name_entry_pos++;
    }
    if (IsKeyPressed(KEY_LEFT) || gamepad_left_pressed()) {
        if (hs->name_entry_pos > 0) hs->name_entry_pos--;
    }

    /* HISCORE.ASM:296+ Get_name: int 16h keystroke, `or al,0x20` lowercase,
     * stosb write+advance. A-Z/a-z → letter, space → letter 26 (space),
     * digits 0-9 → extended letter_values 27..36 (P1-ASM-19, ASM accepts
     * any `al >= 0x20`). */
    int key = GetCharPressed();
    if (key) hiscore_name_type_char(hs, key);

    if (IsKeyPressed(KEY_BACKSPACE)) hiscore_name_backspace(hs);

    /* HISCORE.ASM:306-309  Get_name stops on al=13 (ENTER) or ah=1 (ESC);
     * both go to @@stop, which SAVES (HISCORE.ASM:333-338). */
    int do_confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)
                  || IsKeyPressed(KEY_ESCAPE) || gamepad_confirm();

    /* Touch / pen / mouse tap handling for pen+tablet users (Windows
     * Surface etc.) who have no keyboard or gamepad. Five buttons at the
     * bottom of the canvas (prev/next slot, prev/next letter, OK) plus
     * direct tap on any name slot to focus it. */
    if (input->click_pressed) {
        Vector2 cp = letterbox_screen_to_canvas((Vector2){ input->click_screen_x,
                                                           input->click_screen_y });
        int entry_row_y = ROW_Y(hs->entry_rank);
        /* Tap on a letter slot → select that position. */
        for (int si = 0; si < INPUT_NAME_LEN; si++) {
            if (pt_in_rect(cp.x, cp.y, ne_slot_rect(si, entry_row_y))) {
                hs->name_entry_pos = si;
                break;
            }
        }
        /* Tap on a button → same effect as its keyboard equivalent. */
        for (int bi = 0; bi < NE_BTN_COUNT; bi++) {
            if (!pt_in_rect(cp.x, cp.y, ne_btn_rect(bi))) continue;
            switch (bi) {
                case NE_BTN_PREV_SLOT:
                    if (hs->name_entry_pos > 0) hs->name_entry_pos--;
                    break;
                case NE_BTN_NEXT_SLOT:
                    if (hs->name_entry_pos < INPUT_NAME_LEN - 1) hs->name_entry_pos++;
                    break;
                case NE_BTN_PREV_LETTER:
                    hs->letter_values[ne_slot(hs)] =
                        (hs->letter_values[ne_slot(hs)] + NAME_CHARSET_SIZE - 1) % NAME_CHARSET_SIZE;
                    break;
                case NE_BTN_NEXT_LETTER:
                    hs->letter_values[ne_slot(hs)] =
                        (hs->letter_values[ne_slot(hs)] + 1) % NAME_CHARSET_SIZE;
                    break;
                case NE_BTN_OK:
                    do_confirm = 1;
                    break;
            }
            break;
        }
    }

#if defined(PLATFORM_ANDROID)
#if defined(BRICKBLASTER_MOBILE)
    if (mobile_left_pressed())
        hs->letter_values[ne_slot(hs)] = (hs->letter_values[ne_slot(hs)] + NAME_CHARSET_SIZE - 1) % NAME_CHARSET_SIZE;
    if (mobile_right_pressed())
        hs->letter_values[ne_slot(hs)] = (hs->letter_values[ne_slot(hs)] + 1) % NAME_CHARSET_SIZE;
    if (mobile_fire_pressed()) {
        if (hs->name_entry_pos < INPUT_NAME_LEN - 1) hs->name_entry_pos++;
        else do_confirm = 1;
    }
#else
    {
        float rotary = wear_consume_rotary_delta();
        if (rotary > 0.3f)
            hs->letter_values[ne_slot(hs)] = (hs->letter_values[ne_slot(hs)] + 1) % NAME_CHARSET_SIZE;
        else if (rotary < -0.3f)
            hs->letter_values[ne_slot(hs)] = (hs->letter_values[ne_slot(hs)] + NAME_CHARSET_SIZE - 1) % NAME_CHARSET_SIZE;
    }
    if (input->click_pressed || wear_consume_crown_press()) {
        if (hs->name_entry_pos < INPUT_NAME_LEN - 1) hs->name_entry_pos++;
        else do_confirm = 1;
    }
#endif
#endif

    if (do_confirm) {
        if (scores && hs->entry_rank >= 0 && hs->entry_rank < HISCORE_ENTRIES) {
            HiscoreEntry *e = &scores->entries[state->hiscore_mode][hs->entry_rank];
            /* Copy 15 letters into the entry; letter value 26 = ' ',
             * 27..36 = '0'..'9' (P1-ASM-19).
             * HISCORE.ASM:278-344 Get_name fills exactly name_size = 15 bytes.
             * HISCORE.ASM:316  "or al,20h" — names are STORED lowercase:
             * the 1999 FONTE has no uppercase glyphs at all (FONTE.ASM:418
             * 'abcdefghijklmnopqrstuvwxyz0123456789+-#!?:.& '), so a .scr
             * holding 'A'..'Z' would display blank names in the DOS binary. */
            for (int ni = 0; ni < HISCORE_NAME_LEN; ni++) {
                int lv = hs->letter_values[ni];
                if (lv < 0 || lv >= NAME_CHARSET_SIZE) lv = NAME_SPACE_IDX;
                char c = s_name_charset[lv];
                e->name[ni] = c;
                s_last_name[ni] = c;
            }
            s_last_name[INPUT_NAME_LEN] = '\0';
            if (hiscore_save(scores, paths_save("blaster.scr")) == 0)
                paths_flush();
        }
        hs->name_entry_active = 0;
        hiscore_leave(state);
    }
}

/* Helper: draw a lowercase string with FONTE. */
static void draw_str(int x, int y, const char *s, Color tint) {
    if (s_font_ready)
        font_draw_string(&s_font, s, x, y, tint);
}

/* Canvas-space rect of touch button idx (0..4). */
static Rectangle ne_btn_rect(int idx) {
    int y = NE_BTN_Y0 + idx * (NE_BTN_H + NE_BTN_GAP);
    return (Rectangle){ (float)NE_BTN_X, (float)y, (float)NE_BTN_W, (float)NE_BTN_H };
}

/* Canvas-space rect of a single name-slot at slot_idx on the entry row. */
static Rectangle ne_slot_rect(int slot_idx, int entry_row_y) {
    return (Rectangle){ (float)(COL_NAME + slot_idx * LETTER_W), (float)(entry_row_y - 2),
                        (float)LETTER_W, (float)(FONT_CHAR_H + 4) };
}

static int pt_in_rect(float x, float y, Rectangle r) {
    return (x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height);
}

/* HISCORE.ASM:189-195  _Display_score: background, then Print_score. */
void hiscore_screen_draw(HiscoreScreenState *hs, Hiscores *scores, int mode) {
    if (!hs || !scores || !hs->loaded) return;

    /* 1. Background with its pillars. No veil, title, help line, column
     * headers or ranks: the 1999 screen is the background and the 15 lines
     * of Print_score. */
    const Assets *a = hs->assets;
    const Texture2D *bg = a ? assets_get_background(a, hs->bg_set, hs->bg_num) : NULL;
    if (bg && a->backgrounds_loaded[hs->bg_set][hs->bg_num])
        DrawTexture(*bg, 0, 0, WHITE);
    else
        ClearBackground(BLACK);
    const Texture2D *sheet = NULL;
    if (a && a->sprite_sheets_loaded[hs->bg_set]) sheet = &a->sprite_sheets[hs->bg_set];
    if (sheet) {
        for (int y = 0; y < SCREEN_H; y += (int)HS_BORDER_LEFT.height) {
            DrawTextureRec(*sheet, HS_BORDER_LEFT,
                           (Vector2){ (float)PLAY_X1 - HS_BORDER_LEFT.width, (float)y }, WHITE);
            DrawTextureRec(*sheet, HS_BORDER_RIGHT,
                           (Vector2){ (float)PLAY_X2, (float)y }, WHITE);
        }
    }

    /* 2. Print_score: score_text, score_level and score_name of each line,
     * printed as stored (HISCORE.ASM:479-485), in transparency. */
    for (int i = 0; i < HISCORE_ENTRIES; i++) {
        HiscoreEntry *e = &scores->entries[mode][i];
        int y = ROW_Y(i);
        int is_entry_row = hs->name_entry_active && i == hs->entry_rank;
        char line[8 + 4 + INPUT_NAME_LEN + 1];
        memcpy(line, e->score_text, 8);
        memcpy(line + 8, e->level_text, 4);
        for (int j = 0; j < INPUT_NAME_LEN; j++) {
            char c;
            if (is_entry_row) {
                int lv = hs->letter_values[j];
                if (lv < 0 || lv >= NAME_CHARSET_SIZE) lv = NAME_SPACE_IDX;
                c = s_name_charset[lv];
            } else {
                c = e->name[j];
            }
            line[12 + j] = c;
        }
        line[sizeof(line) - 1] = '\0';
        /* Names are stored lowercase (Get_name `or al,20h`); fold uppercase
         * left by an older port save, which FONTE has no glyph for. */
        for (int k = 0; line[k]; k++)
            if (line[k] >= 'A' && line[k] <= 'Z') line[k] = (char)(line[k] + 32);
        draw_str(TABLE_X, y, line, WHITE);

        /* 3. Print_Cursor at edi, on the line being entered. */
        if (is_entry_row && sheet) {
            int pos = hs->name_entry_pos;
            if (pos < 0) pos = 0;
            if (pos > INPUT_NAME_LEN) pos = INPUT_NAME_LEN;
            int cli = ((hs->cursor_blink / 10) & 1) ? LETTER_W : 0;
            Rectangle src = { (float)(CURSOR_SX + cli), (float)CURSOR_SY,
                              (float)LETTER_W, (float)FONT_CHAR_H };
            DrawTextureRec(*sheet, src,
                           (Vector2){ (float)(COL_NAME + pos * LETTER_W), (float)y }, WHITE);
        }
    }

    /* 4. Touch button bar (port addition, see NE_BTN_*), name entry only. */
    if (hs->name_entry_active) {
        static const char *labels[NE_BTN_COUNT] = { "<<", ">>", "-", "+", "OK" };
        for (int bi = 0; bi < NE_BTN_COUNT; bi++) {
            Rectangle r = ne_btn_rect(bi);
            DrawRectangleRec(r, (Color){ 0, 0, 0, 180 });
            DrawRectangleLinesEx(r, 1.0f, (Color){ 220, 220, 255, 200 });
            const char *lab = labels[bi];
            int fs = 16;
            int tw = MeasureText(lab, fs);
            DrawText(lab, (int)r.x + ((int)r.width - tw) / 2,
                     (int)r.y + ((int)r.height - fs) / 2 - 1, fs, WHITE);
        }
    }
}
