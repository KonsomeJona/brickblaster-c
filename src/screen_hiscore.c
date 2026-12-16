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

/* Table columns — canvas coords (640×480). */
#define COL_RANK    140
#define COL_SCORE   185
#define COL_LEVEL   290
#define COL_NAME    330
#define LETTER_W     15
#define ROW_H        26
#define ROW_START_Y  80

/* Touch name-entry button bar (canvas coords). Five buttons centred at
 * the bottom of the canvas, shown only while name_entry_active. Covers
 * pen/tablet users who have no physical keyboard or gamepad.
 *   ◀ prev slot  ▶ next slot  ▲ prev letter  ▼ next letter  ✓ confirm
 * The player can also tap a name slot directly to focus it. */
#define NE_BTN_Y    452
#define NE_BTN_H     24
#define NE_BTN_W     50
#define NE_BTN_GAP   10
#define NE_BTN_COUNT  5
#define NE_BAR_W    (NE_BTN_COUNT * NE_BTN_W + (NE_BTN_COUNT - 1) * NE_BTN_GAP)
#define NE_BTN_X0   ((640 - NE_BAR_W) / 2)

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

    /* FILE.ASM:403-441 Load_Picture_HiScore: `mov eax,3; call get_random;
     * call load_file_fond` — picks one of 3 backgrounds from world-0 set
     * (00_01, 00_02, 00_03). All three are space-world (world 0). */
    hs->backgrounds[0] = LoadTexture(ASSETS_BASE "backgrounds/00_01.png");
    if (hs->backgrounds[0].id == 0) return;
    hs->backgrounds[1] = LoadTexture(ASSETS_BASE "backgrounds/00_02.png");
    if (hs->backgrounds[1].id == 0) {
        UnloadTexture(hs->backgrounds[0]);
        return;
    }
    hs->backgrounds[2] = LoadTexture(ASSETS_BASE "backgrounds/00_03.png");
    if (hs->backgrounds[2].id == 0) {
        UnloadTexture(hs->backgrounds[0]);
        UnloadTexture(hs->backgrounds[1]);
        return;
    }

    /* Deliberately NOT asm_random: this random background is a port invention
     * with no ASM call site — drawing from the shared 1999 stream here would
     * shift every subsequent gameplay draw and break stream parity. */
    hs->bg_index = GetRandomValue(0, 2);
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
    UnloadTexture(hs->backgrounds[0]);
    UnloadTexture(hs->backgrounds[1]);
    UnloadTexture(hs->backgrounds[2]);
    hs->loaded = 0;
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
        int entry_row_y = ROW_START_Y + hs->entry_rank * ROW_H;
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
    int x = NE_BTN_X0 + idx * (NE_BTN_W + NE_BTN_GAP);
    return (Rectangle){ (float)x, (float)NE_BTN_Y, (float)NE_BTN_W, (float)NE_BTN_H };
}

/* Canvas-space rect of a single name-slot at slot_idx on the entry row. */
static Rectangle ne_slot_rect(int slot_idx, int entry_row_y) {
    return (Rectangle){ (float)(COL_NAME + slot_idx * LETTER_W), (float)(entry_row_y - 2),
                        (float)LETTER_W, (float)(FONT_CHAR_H + 4) };
}

static int pt_in_rect(float x, float y, Rectangle r) {
    return (x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height);
}

/* HISCORE.ASM:195 - print_score — all rendered with FONTE. */
void hiscore_screen_draw(HiscoreScreenState *hs, Hiscores *scores, int mode) {
    if (!hs || !scores || !hs->loaded) return;

    /* 1. Background + dark overlay */
    Rectangle src = {0, 0, (float)hs->backgrounds[hs->bg_index].width,
                            (float)hs->backgrounds[hs->bg_index].height};
    Rectangle dst = {0, 0, SCREEN_W, SCREEN_H};
    DrawTexturePro(hs->backgrounds[hs->bg_index], src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){0, 0, 0, 180});

    /* 2. Title — FONTE (lowercase) */
    draw_str(220, 4, "high scores", WHITE);

    /* Hint: during name entry, show the confirm/cancel bindings so the
     * player isn't stuck wondering how to submit their score. Drawn at
     * y=30 just under the title — the old y=440 position overlapped row
     * 14 (which ends at ~466 with 26-px row height and 22-px FONTE). */
    if (hs->name_entry_active) {
        draw_str(50, 30, "type name  -  enter or esc to save",
                 (Color){200, 200, 200, 255});
    } else {
        draw_str(200, 30, "press any key to continue",
                 (Color){200, 200, 200, 255});
    }

    /* 3. Column headers */
    draw_str(COL_RANK,  ROW_START_Y - 26, "#", WHITE);
    draw_str(COL_SCORE, ROW_START_Y - 26, "score", WHITE);
    draw_str(COL_LEVEL, ROW_START_Y - 26, "lv", WHITE);
    draw_str(COL_NAME,  ROW_START_Y - 26, "name", WHITE);

    /* 4. Entries */
    for (int i = 0; i < HISCORE_ENTRIES; i++) {
        HiscoreEntry *e = &scores->entries[mode][i];
        int y = ROW_START_Y + i * ROW_H;
        int is_entry_row = hs->name_entry_active && i == hs->entry_rank;

        /* Highlight active name-entry row */
        if (is_entry_row) {
            DrawRectangle(COL_RANK - 4, y - 2,
                          COL_NAME + INPUT_NAME_LEN * LETTER_W - COL_RANK + 12,
                          ROW_H - 2, (Color){80, 50, 120, 200});
        }

        Color tc = WHITE;
        char buf[16];

        /* Rank */
        snprintf(buf, sizeof(buf), "%02d", i + 1);
        draw_str(COL_RANK, y, buf, tc);

        /* Score */
        snprintf(buf, sizeof(buf), "%06d", e->value);
        draw_str(COL_SCORE, y, buf, tc);

        /* Level */
        snprintf(buf, sizeof(buf), "%.2s", e->level_text);
        /* lowercase for FONTE */
        for (int k = 0; buf[k]; k++)
            if (buf[k] >= 'A' && buf[k] <= 'Z') buf[k] += 32;
        draw_str(COL_LEVEL, y, buf, tc);

        /* Name */
        if (is_entry_row) {
            for (int j = 0; j < INPUT_NAME_LEN; j++) {
                int lv = hs->letter_values[j];
                if (lv < 0 || lv >= NAME_CHARSET_SIZE) lv = NAME_SPACE_IDX;
                char ch = s_name_charset[lv];
                char letter[2] = { ch, '\0' };
                int lx = COL_NAME + j * LETTER_W;

                if (j == hs->name_entry_pos && (hs->cursor_blink / 10) % 2 == 0) {
                    DrawRectangle(lx - 1, y - 1, LETTER_W, FONT_CHAR_H, WHITE);
                    if (s_font_ready)
                        font_draw_char(&s_font, letter[0], lx, y, (Color){40, 0, 60, 255});
                } else {
                    draw_str(lx, y, letter, WHITE);
                }
            }
            /* Cursor after the 15th letter (Print_Cursor draws at edi). */
            if (hs->name_entry_pos >= INPUT_NAME_LEN && (hs->cursor_blink / 10) % 2 == 0)
                DrawRectangle(COL_NAME + INPUT_NAME_LEN * LETTER_W - 1, y - 1,
                              LETTER_W, FONT_CHAR_H, WHITE);
        } else {
            char name[INPUT_NAME_LEN + 1];
            memcpy(name, e->name, INPUT_NAME_LEN);
            name[INPUT_NAME_LEN] = '\0';
            for (int k = 0; name[k]; k++)
                if (name[k] >= 'A' && name[k] <= 'Z') name[k] += 32;
            draw_str(COL_NAME, y, name, WHITE);
        }
    }

    /* 5. Touch button bar (only during name entry). */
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
