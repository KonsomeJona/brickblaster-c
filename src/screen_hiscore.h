#pragma once
/* screen_hiscore.h — High score display and name entry
 * HISCORE.ASM:178-212 _Display_score / print_score
 * HISCORE.ASM:278-344 Get_name
 * HISCORE.ASM:358-382 Print_Cursor (blinking cursor)
 */

#include "screen_manager.h"
#include "hiscore.h"
#include "input_frame.h"
#include "assets.h"
#include <raylib.h>

typedef struct {
    Assets *assets;            // backgrounds, pillars, cursor and FONTE (owned by main)
    int bg_set;                // world of the background (0W_0N.png)
    int bg_num;                // background 0..7 (file number - 1)
    int bg_from_menu;          // 1: draw get_random(3) on the next update
    int menu_world;            // world for that draw
    int name_entry_active;     // 1 if waiting for name entry
    int name_entry_pos;        // Current character position in name
    int cursor_blink;          // Cursor blink counter
    int entry_rank;            // Which rank is being entered (0-14)
    int loaded;                // 1 if all resources loaded
    int letter_values[16];     // Current letter index per position:
                                //   0..25 = A..Z, 26 = ' ', 27..36 = '0'..'9'
                                // (P1-ASM-19, HISCORE.ASM:306-320 accepts al>=0x20)
} HiscoreScreenState;

/* Load high score screen assets. game_assets is needed for FONTE. */
void hiscore_screen_load(HiscoreScreenState *hs, Assets *game_assets);
/* Blank the 15 name slots (HISCORE.ASM:291-294). */
void hiscore_blank_name_entry(HiscoreScreenState *hs);


/* Name entry, HISCORE.ASM:296-331 Get_name: one typed character, and the
 * Backspace key. */
void hiscore_name_type_char(HiscoreScreenState *hs, int key);
void hiscore_name_backspace(HiscoreScreenState *hs);
/* Character currently held by name slot 0..14. */
char hiscore_name_char_at(const HiscoreScreenState *hs, int slot);

/* Open the table at the end of a game (game over or victory). Inserts the
 * score and starts the name entry when it qualifies. new_game_after = 1:
 * leaving the table starts a new game (game over, MAIN.ASM:4689); 0: it
 * returns to the menu (victory, MAIN.ASM:928-929). */
void hiscore_screen_open_after_game(ScreenState *state, HiscoreScreenState *hs,
                                    Hiscores *scores, int mode, int score,
                                    int level, int new_game_after);

/* Table opened from the menu: Load_Picture_HiScore (FILE.ASM:435-439)
 * picks background 01..04 of the current world with `mov eax,3 / call
 * get_random`. The draw happens on the next hiscore_screen_update, i.e.
 * after the Shade_Off (HISCORE.ASM:92-96). */
void hiscore_screen_open_from_menu(HiscoreScreenState *hs, int world);
/* Table after a game: true_background_buffer, the background of the board
 * being played (HISCORE.ASM:189-192), pillars included. */
void hiscore_screen_set_level_background(HiscoreScreenState *hs, int world, int level);

/* Unload high score screen assets */
void hiscore_screen_unload(HiscoreScreenState *hs);

/* Update high score screen.
 * scores: pointer to the live hiscore table (for saving name on Enter). */
void hiscore_screen_update(ScreenState *state, HiscoreScreenState *hs, Hiscores *scores,
                           const FrameInput *input);

/* Draw high score screen */
void hiscore_screen_draw(HiscoreScreenState *hs, Hiscores *scores, int mode);
