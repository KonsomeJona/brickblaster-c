#ifndef I18N_H
#define I18N_H

/* i18n.h — Lightweight internationalisation for BrickBlaster UI.
 *
 * Supports: EN, FR, DE, ES, IT, PT.
 * JA/KO fall back to EN (default font lacks CJK glyphs).
 *
 * Usage:  i18n_init();  // detect device language
 *         const char *s = i18n(STR_M_PLAY);
 *
 * All strings are plain ASCII — no accented characters — so they render
 * correctly with raylib's built-in default font.
 */

typedef enum {
    /* Original-style 18-char padded overlay strings (rendered with FONTE).
     * Match Blaster_en.cfg option_text_* — pre-centred inside the 270 px
     * panel_info (18 chars × 15 px). */
    STR_OPT_READY, STR_OPT_PAUSED, STR_OPT_GAME_OVER, STR_OPT_DEMO,
    STR_OPT_EDITOR,   /* Blaster*.cfg:51  option_text_editor — EDITOR.ASM:54 */
    STR_OPT_PLAY_AGAIN,
    /* 24 powerup labels — Blaster_en.cfg:56-79 Option_*. 18 chars each.
     * draw.c indexes them as STR_OPT_POW_BALL_3 + powerup type: keep the
     * order. */
    STR_OPT_POW_BALL_3, STR_OPT_POW_BALL_6, STR_OPT_POW_BALL_9,
    STR_OPT_POW_BALL_20, STR_OPT_POW_DEATH, STR_OPT_POW_NEW_LIFE,
    STR_OPT_POW_SHOOT, STR_OPT_POW_SLOW_BALL, STR_OPT_POW_FAST_BALL,
    STR_OPT_POW_IRON_BALL, STR_OPT_POW_TELEPOD, STR_OPT_POW_NIGHT,
    STR_OPT_POW_SMALL_SHIP, STR_OPT_POW_LARGE_SHIP, STR_OPT_POW_REVERSE,
    STR_OPT_POW_NEXT_LEVEL, STR_OPT_POW_DEL_MONSTER, STR_OPT_POW_MAGNETIC,
    STR_OPT_POW_ADD_MONSTER, STR_OPT_POW_GHOST, STR_OPT_POW_BONUS,
    STR_OPT_POW_MALUS, STR_OPT_POW_MINI_SHOOT, STR_OPT_POW_COLLISION,
    /* Original-style menu labels (lowercase, rendered with FONTE bitmap font).
     * Match Blaster_en.cfg menu_text_1a..7d. */
    STR_M_PLAY, STR_M_DEMO, STR_M_MISC, STR_M_QUIT,
    STR_M_ONE_PLAYER, STR_M_COOP, STR_M_DUAL, STR_M_CANCEL,
    STR_M_COMPUTER, STR_M_KEYBOARD, STR_M_JOYSTICK,
    STR_M_SPACE, STR_M_ARCADE,
    STR_M_EASY, STR_M_MEDIUM, STR_M_HARD,
    STR_M_HISCORES, STR_M_HISCORES_COOP, STR_M_CREDITS,
    STR_M_EDITOR,     /* port: the in-game editor button (screen_menu.c) */
    STR_M_ANALOGIC, STR_M_NUMERIC, STR_M_BLANK,
    /* Titles for each of the 7 menu screens (context line). */
    STR_M_TITLE_1, STR_M_TITLE_2, STR_M_TITLE_3, STR_M_TITLE_4,
    STR_M_TITLE_5, STR_M_TITLE_6, STR_M_TITLE_7,
    /* Port additions: fourth world (FONTE menu label) and the in-game editor.
     * STR_ED_* use raylib's default font (any case); STR_OPT_ED_* are 18-char
     * FONTE banners for panel_info. */
    STR_M_ATOLL,
    STR_ED_TEST, STR_ED_WORLD, STR_ED_ERASER, STR_ED_UNDO, STR_ED_CLEAR,
    STR_ED_RESET, STR_ED_MENU, STR_ED_LEVEL, STR_ED_EDITED, STR_ED_SHIPPED,
    STR_ED_NEW_SLOT, STR_ED_HELP_DRAW, STR_ED_HELP_ERASE, STR_ED_HELP_TEST,
    STR_ED_HELP_DROP, STR_ED_TEST_HINT, STR_ED_PAUSE_HINT,
    STR_OPT_ED_CLEARED, STR_OPT_ED_IMPORTED, STR_OPT_ED_REFUSED,
    STR_OPT_ED_RESTORED, STR_OPT_ED_SAVE_FAILED, STR_OPT_ED_SAVED,
    /* Count — must be last */
    STR_COUNT
} StringId;

typedef enum {
    LANG_EN = 0, LANG_FR, LANG_DE, LANG_ES, LANG_IT, LANG_PT,
    LANG_COUNT
} Language;

/* Detect device language and set it. Call once at startup. */
void i18n_init(void);

/* Language of a locale tag ("fr_FR.UTF-8", "fr-CA"...), -1 if unknown. */
int i18n_lang_from_tag(const char *tag);

/* Detect language on Android via JNI. Call after wear_input_init(). */
void i18n_detect_android(void *android_app_ptr);

/* Get / set current language. */
Language i18n_get_language(void);
void i18n_set_language(Language lang);

/* Get localised string. Never returns NULL. */
const char *i18n(StringId id);

#endif /* I18N_H */
