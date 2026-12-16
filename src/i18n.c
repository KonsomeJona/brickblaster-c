#include "i18n.h"
#include <raylib.h>
#include <string.h>
#include <stdlib.h>

static Language s_lang = LANG_EN;

/* =========================================================================
 * Translation table — all ASCII-safe (no accented chars).
 * Index: [language][string_id]
 * ========================================================================= */
static const char *s_strings[LANG_COUNT][STR_COUNT] = {

/* ---------- ENGLISH ---------- */
[LANG_EN] = {
    /* Original-style lowercase menu labels (Blaster_en.cfg). */
    [STR_M_PLAY]          = "play",
    [STR_M_DEMO]          = "demo",
    [STR_M_MISC]          = "miscellaneous",
    [STR_M_QUIT]          = "quit",
    [STR_M_ONE_PLAYER]    = "one player",
    [STR_M_COOP]          = "two players coop",
    [STR_M_DUAL]          = "two players dual",
    [STR_M_CANCEL]        = "cancel",
    [STR_M_COMPUTER]      = "computer",
    [STR_M_KEYBOARD]      = "keyboard",
    [STR_M_JOYSTICK]      = "joystick",
    [STR_M_SPACE]         = "space",
    [STR_M_ARCADE]        = "arcade",
    [STR_M_EASY]          = "easy",
    [STR_M_MEDIUM]        = "medium",
    [STR_M_HARD]          = "hard",
    [STR_M_HISCORES]      = "high scores",
    [STR_M_HISCORES_COOP] = "high scores coop",
    [STR_M_CREDITS]       = "credits",
    [STR_M_EDITOR]        = "editor",
    [STR_M_ANALOGIC]      = "analogic",
    [STR_M_NUMERIC]       = "numeric",
    [STR_M_BLANK]         = "",
    [STR_M_TITLE_1]       = "main menu",
    [STR_M_TITLE_2]       = "players",
    [STR_M_TITLE_3]       = "ctrl player 2",
    [STR_M_TITLE_4]       = "select world",
    [STR_M_TITLE_5]       = "skill level",
    [STR_M_TITLE_6]       = "miscellaneous",
    [STR_M_TITLE_7]       = "joystick",
    [STR_M_ATOLL]         = "atoll",
    [STR_ED_TEST]         = "TEST",
    [STR_ED_WORLD]        = "WORLD",
    [STR_ED_ERASER]       = "ERASER",
    [STR_ED_UNDO]         = "UNDO",
    [STR_ED_CLEAR]        = "CLEAR",
    [STR_ED_RESET]        = "RESET",
    [STR_ED_MENU]         = "MENU",
    [STR_ED_LEVEL]        = "LEVEL",
    [STR_ED_EDITED]       = "edited",
    [STR_ED_SHIPPED]      = "original",
    [STR_ED_NEW_SLOT]     = "new level",
    [STR_ED_HELP_DRAW]    = "L-click: draw",
    [STR_ED_HELP_ERASE]   = "R-click: erase",
    [STR_ED_HELP_TEST]    = "Tab: play it",
    [STR_ED_HELP_DROP]    = "Drop a .lv0/.lvl",
    [STR_ED_TEST_HINT]    = "TAB: EDITOR",
    [STR_ED_PAUSE_HINT]   = "E: EDIT LEVEL",
    [STR_OPT_ED_CLEARED]  = "  level cleared!  ",
    [STR_OPT_ED_IMPORTED] = "     imported     ",
    [STR_OPT_ED_REFUSED]  = "  file refused    ",
    [STR_OPT_ED_RESTORED] = "  original level  ",
    [STR_OPT_ED_SAVE_FAILED] = "   save failed    ",
    [STR_OPT_ED_SAVED]    = "      saved       ",
    /* Blaster_en.cfg option_text_* — 18 chars each, pre-centred. */
    [STR_OPT_READY]       = "     ready ?      ",
    [STR_OPT_PAUSED]      = "   game paused    ",
    [STR_OPT_GAME_OVER]   = "    game over     ",
    [STR_OPT_DEMO]        = "       demo       ",
    [STR_OPT_EDITOR]      = "   level editor   ",
    [STR_OPT_PLAY_AGAIN]  = "    play again    ",
    /* Blaster_en.cfg:56-79 Option_* — 24 powerup labels, 18 chars each. */
    [STR_OPT_POW_BALL_3]      = "      1 ball      ",
    [STR_OPT_POW_BALL_6]      = "     3 balls      ",
    [STR_OPT_POW_BALL_9]      = "     6 balls      ",
    [STR_OPT_POW_BALL_20]     = "     20 balls     ",
    [STR_OPT_POW_DEATH]       = "    lost life     ",
    [STR_OPT_POW_NEW_LIFE]    = "     new life     ",
    [STR_OPT_POW_SHOOT]       = "    big shoot     ",
    [STR_OPT_POW_SLOW_BALL]   = "       slow       ",
    [STR_OPT_POW_FAST_BALL]   = "       fast       ",
    [STR_OPT_POW_IRON_BALL]   = "    iron ball     ",
    [STR_OPT_POW_TELEPOD]     = "     telepod      ",
    [STR_OPT_POW_NIGHT]       = "     point x2     ",
    [STR_OPT_POW_SMALL_SHIP]  = "    small ship    ",
    [STR_OPT_POW_LARGE_SHIP]  = "    large ship    ",
    [STR_OPT_POW_REVERSE]     = "     reverse      ",
    [STR_OPT_POW_NEXT_LEVEL]  = "    next level    ",
    [STR_OPT_POW_DEL_MONSTER] = "   wrath of god   ",
    [STR_OPT_POW_MAGNETIC]    = "     magnetic     ",
    [STR_OPT_POW_ADD_MONSTER] = "   summon beast   ",
    [STR_OPT_POW_GHOST]       = "      ghost       ",
    [STR_OPT_POW_BONUS]       = "     +100 pts     ",
    [STR_OPT_POW_MALUS]       = "     -100 pts     ",
    [STR_OPT_POW_MINI_SHOOT]  = "      shoot       ",
    [STR_OPT_POW_COLLISION]   = "    collision     ",
},

/* ---------- FRENCH ---------- */
[LANG_FR] = {
    /* Original-style lowercase menu labels (Blaster.cfg, ASCII only). */
    [STR_M_PLAY]          = "jouer",
    [STR_M_DEMO]          = "demo",
    [STR_M_MISC]          = "divers",
    [STR_M_QUIT]          = "quitter",
    [STR_M_ONE_PLAYER]    = "un joueur",
    /* Blaster.cfg:87-88 — byte-exact. */
    [STR_M_COOP]          = "2 joueurs cooperatifs",
    [STR_M_DUAL]          = "2 joueurs mode duel",
    [STR_M_CANCEL]        = "retour",
    [STR_M_COMPUTER]      = "ordinateur",
    [STR_M_KEYBOARD]      = "clavier",
    [STR_M_JOYSTICK]      = "joystick",
    [STR_M_SPACE]         = "espace",
    [STR_M_ARCADE]        = "arcade",
    [STR_M_EASY]          = "facile",
    [STR_M_MEDIUM]        = "moyen",
    [STR_M_HARD]          = "difficile",
    [STR_M_HISCORES]      = "meilleurs scores",
    /* Blaster.cfg:103 — byte-exact (trailing period). */
    [STR_M_HISCORES_COOP] = "meilleurs scores coop.",
    [STR_M_CREDITS]       = "credits",
    [STR_M_EDITOR]        = "editeur",
    [STR_M_ANALOGIC]      = "analogique",
    [STR_M_NUMERIC]       = "numerique",
    [STR_M_BLANK]         = "",
    [STR_M_TITLE_1]       = "menu principal",
    [STR_M_TITLE_2]       = "joueurs",
    /* Blaster.cfg:90 / :94 — byte-exact (spelled-out). */
    [STR_M_TITLE_3]       = "controle joueur 2",
    [STR_M_TITLE_4]       = "choix du monde",
    [STR_M_TITLE_5]       = "difficulte",
    [STR_M_TITLE_6]       = "divers",
    [STR_M_TITLE_7]       = "joystick",
    [STR_M_ATOLL]         = "atoll",
    [STR_ED_TEST]         = "TESTER",
    [STR_ED_WORLD]        = "MONDE",
    [STR_ED_ERASER]       = "GOMME",
    [STR_ED_UNDO]         = "ANNULER",
    [STR_ED_CLEAR]        = "VIDER",
    [STR_ED_RESET]        = "ORIGINE",
    [STR_ED_MENU]         = "MENU",
    [STR_ED_LEVEL]        = "NIVEAU",
    [STR_ED_EDITED]       = "modifie",
    [STR_ED_SHIPPED]      = "d'origine",
    [STR_ED_NEW_SLOT]     = "nouveau niveau",
    [STR_ED_HELP_DRAW]    = "Clic G : poser",
    [STR_ED_HELP_ERASE]   = "Clic D : effacer",
    [STR_ED_HELP_TEST]    = "Tab : y jouer",
    [STR_ED_HELP_DROP]    = "Deposer .lv0/.lvl",
    [STR_ED_TEST_HINT]    = "TAB : EDITEUR",
    [STR_ED_PAUSE_HINT]   = "E : EDITER",
    [STR_OPT_ED_CLEARED]  = " niveau termine ! ",
    [STR_OPT_ED_IMPORTED] = "      importe     ",
    [STR_OPT_ED_REFUSED]  = "  fichier refuse  ",
    [STR_OPT_ED_RESTORED] = " niveau d origine ",
    [STR_OPT_ED_SAVE_FAILED] = " echec sauvegarde ",
    [STR_OPT_ED_SAVED]    = "    sauvegarde    ",
    /* Blaster.cfg option_text_* (FR) — 18 chars each. */
    [STR_OPT_READY]       = "      pret ?      ",
    [STR_OPT_PAUSED]      = "       pause      ",
    [STR_OPT_GAME_OVER]   = "    game over     ",
    [STR_OPT_DEMO]        = "       demo       ",
    [STR_OPT_EDITOR]      = "editeur de niveaux",
    [STR_OPT_PLAY_AGAIN]  = "   joue encore    ",
    /* Blaster.cfg:56-79 Option_* — 24 powerup labels, 18 chars each. */
    [STR_OPT_POW_BALL_3]      = "      1 balle     ",
    [STR_OPT_POW_BALL_6]      = "     3 balles     ",
    [STR_OPT_POW_BALL_9]      = "     6 balles     ",
    [STR_OPT_POW_BALL_20]     = "     20 balles    ",
    [STR_OPT_POW_DEATH]       = "    vie perdue    ",
    [STR_OPT_POW_NEW_LIFE]    = "    vie en plus   ",
    [STR_OPT_POW_SHOOT]       = "      missile     ",
    [STR_OPT_POW_SLOW_BALL]   = "     plus lent    ",
    [STR_OPT_POW_FAST_BALL]   = "    plus rapide   ",
    [STR_OPT_POW_IRON_BALL]   = "  balle en metal  ",
    [STR_OPT_POW_TELEPOD]     = "    teleporteur   ",
    [STR_OPT_POW_NIGHT]       = "    points x2     ",
    [STR_OPT_POW_SMALL_SHIP]  = "  petit vaisseau  ",
    [STR_OPT_POW_LARGE_SHIP]  = "  grand vaisseau  ",
    [STR_OPT_POW_REVERSE]     = "     inversion    ",
    [STR_OPT_POW_NEXT_LEVEL]  = "  niveau suivant  ",
    [STR_OPT_POW_DEL_MONSTER] = "    apocalypse    ",
    [STR_OPT_POW_MAGNETIC]    = "      aimant      ",
    [STR_OPT_POW_ADD_MONSTER] = "invocation monstre",
    [STR_OPT_POW_GHOST]       = "     fantome      ",
    [STR_OPT_POW_BONUS]       = "     +100 pts     ",
    [STR_OPT_POW_MALUS]       = "     -100 pts     ",
    [STR_OPT_POW_MINI_SHOOT]  = "       tirs       ",
    [STR_OPT_POW_COLLISION]   = "    collision     ",
},

/* ---------- GERMAN ---------- */
[LANG_DE] = {
    /* Menu labels — DE. No original cfg, translations are best-effort.
     * FONTE charset: a-z 0-9 + - # ! ? : . & space (no umlauts). */
    [STR_M_PLAY]          = "spielen",
    [STR_M_DEMO]          = "demo",
    [STR_M_MISC]          = "sonstiges",
    [STR_M_QUIT]          = "beenden",
    [STR_M_ONE_PLAYER]    = "ein spieler",
    [STR_M_COOP]          = "2 spieler koop",
    [STR_M_DUAL]          = "2 spieler duell",
    [STR_M_CANCEL]        = "zuruck",
    [STR_M_COMPUTER]      = "computer",
    [STR_M_KEYBOARD]      = "tastatur",
    [STR_M_JOYSTICK]      = "joystick",
    [STR_M_SPACE]         = "weltraum",
    [STR_M_ARCADE]        = "arcade",
    [STR_M_EASY]          = "leicht",
    [STR_M_MEDIUM]        = "mittel",
    [STR_M_HARD]          = "schwer",
    [STR_M_HISCORES]      = "bestenliste",
    [STR_M_HISCORES_COOP] = "bestenliste koop",
    [STR_M_CREDITS]       = "credits",
    [STR_M_EDITOR]        = "editor",
    [STR_M_ANALOGIC]      = "analog",
    [STR_M_NUMERIC]       = "digital",
    [STR_M_BLANK]         = "",
    [STR_M_TITLE_1]       = "hauptmenu",
    [STR_M_TITLE_2]       = "spieler",
    [STR_M_TITLE_3]       = "steuerung spieler 2",
    [STR_M_TITLE_4]       = "welt wahlen",
    [STR_M_TITLE_5]       = "schwierigkeit",
    [STR_M_TITLE_6]       = "sonstiges",
    [STR_M_TITLE_7]       = "joystick",
    [STR_M_ATOLL]         = "atoll",
    /* option_text_* (DE) — 18 chars each, FONTE lowercase. */
    [STR_OPT_READY]       = "      bereit      ",
    [STR_OPT_PAUSED]      = "     pausiert     ",
    [STR_OPT_GAME_OVER]   = "    game over     ",
    [STR_OPT_DEMO]        = "       demo       ",
    [STR_OPT_EDITOR]      = "   level editor   ",
    [STR_OPT_PLAY_AGAIN]  = "   noch einmal    ",
    /* Powerup labels — DE falls back to EN (no ASM cfg). 18 chars each. */
    [STR_OPT_POW_BALL_3]      = "      1 ball      ",
    [STR_OPT_POW_BALL_6]      = "     3 balls      ",
    [STR_OPT_POW_BALL_9]      = "     6 balls      ",
    [STR_OPT_POW_BALL_20]     = "     20 balls     ",
    [STR_OPT_POW_DEATH]       = "    lost life     ",
    [STR_OPT_POW_NEW_LIFE]    = "     new life     ",
    [STR_OPT_POW_SHOOT]       = "    big shoot     ",
    [STR_OPT_POW_SLOW_BALL]   = "       slow       ",
    [STR_OPT_POW_FAST_BALL]   = "       fast       ",
    [STR_OPT_POW_IRON_BALL]   = "    iron ball     ",
    [STR_OPT_POW_TELEPOD]     = "     telepod      ",
    [STR_OPT_POW_NIGHT]       = "     point x2     ",
    [STR_OPT_POW_SMALL_SHIP]  = "    small ship    ",
    [STR_OPT_POW_LARGE_SHIP]  = "    large ship    ",
    [STR_OPT_POW_REVERSE]     = "     reverse      ",
    [STR_OPT_POW_NEXT_LEVEL]  = "    next level    ",
    [STR_OPT_POW_DEL_MONSTER] = "   wrath of god   ",
    [STR_OPT_POW_MAGNETIC]    = "     magnetic     ",
    [STR_OPT_POW_ADD_MONSTER] = "   summon beast   ",
    [STR_OPT_POW_GHOST]       = "      ghost       ",
    [STR_OPT_POW_BONUS]       = "     +100 pts     ",
    [STR_OPT_POW_MALUS]       = "     -100 pts     ",
    [STR_OPT_POW_MINI_SHOOT]  = "      shoot       ",
    [STR_OPT_POW_COLLISION]   = "    collision     ",
},

/* ---------- SPANISH ---------- */
[LANG_ES] = {
    /* Original-style lowercase menu labels (Blaster_es.cfg). */
    [STR_M_PLAY]          = "jugar",
    [STR_M_DEMO]          = "demo",
    [STR_M_MISC]          = "diverso",
    [STR_M_QUIT]          = "abandonar",
    [STR_M_ONE_PLAYER]    = "un jugador",
    /* Blaster_es.cfg:87-88 — byte-exact (drop final period for COOP, keep
     * spelling `duelo` per cfg). */
    [STR_M_COOP]          = "2 jugadores cooperado.",
    [STR_M_DUAL]          = "2 jugadores modo duelo",
    [STR_M_CANCEL]        = "retorno",
    [STR_M_COMPUTER]      = "ordenador",
    [STR_M_KEYBOARD]      = "teclado",
    [STR_M_JOYSTICK]      = "joystick",
    [STR_M_SPACE]         = "espacio",
    [STR_M_ARCADE]        = "arcade",
    [STR_M_EASY]          = "facil",
    [STR_M_MEDIUM]        = "medio",
    [STR_M_HARD]          = "dificil",
    /* Blaster_es.cfg:102-103 — byte-exact (retains the odd ASM spelling
     * "puntacion" and the abbreviated "puntuaci."). */
    [STR_M_HISCORES]      = "mejores puntacion",
    [STR_M_HISCORES_COOP] = "mejores puntuaci. coop",
    [STR_M_CREDITS]       = "creditos",
    [STR_M_EDITOR]        = "editor",
    [STR_M_ANALOGIC]      = "analogico",
    [STR_M_NUMERIC]       = "numerico",
    [STR_M_BLANK]         = "",
    [STR_M_TITLE_1]       = "menu principal",
    [STR_M_TITLE_2]       = "jugadores",
    /* Blaster_es.cfg:90 / :94 — byte-exact (spelled-out titles). */
    [STR_M_TITLE_3]       = "controle del jugador 2",
    [STR_M_TITLE_4]       = "escoger el mundo",
    [STR_M_TITLE_5]       = "dificultad",
    [STR_M_TITLE_6]       = "diverso",
    [STR_M_TITLE_7]       = "joystick",
    [STR_M_ATOLL]         = "atolon",
    /* Blaster_es.cfg option_text_* — 18 chars each, byte-exact (Blaster_es.cfg:48-53). */
    [STR_OPT_READY]       = "      listo       ",
    [STR_OPT_PAUSED]      = "       pausa      ",
    [STR_OPT_GAME_OVER]   = "    game over     ",
    [STR_OPT_DEMO]        = "       demo       ",
    [STR_OPT_EDITOR]      = "  editor de nivel ",
    [STR_OPT_PLAY_AGAIN]  = "  jugas otra vez  ",
    /* Blaster_es.cfg:56-79 Option_* — 24 powerup labels, 18 chars each. */
    [STR_OPT_POW_BALL_3]      = "      1 bola      ",
    [STR_OPT_POW_BALL_6]      = "     3 bolas      ",
    [STR_OPT_POW_BALL_9]      = "     6 bolas      ",
    [STR_OPT_POW_BALL_20]     = "     20 bolas     ",
    [STR_OPT_POW_DEATH]       = "    vida perdida  ",
    [STR_OPT_POW_NEW_LIFE]    = "    nueva vida    ",
    [STR_OPT_POW_SHOOT]       = "      misil       ",
    [STR_OPT_POW_SLOW_BALL]   = "     mas lento    ",
    [STR_OPT_POW_FAST_BALL]   = "     mas rapido   ",
    [STR_OPT_POW_IRON_BALL]   = "  bola de metal   ",
    [STR_OPT_POW_TELEPOD]     = "      telepod     ",
    [STR_OPT_POW_NIGHT]       = "    puntos x2     ",
    [STR_OPT_POW_SMALL_SHIP]  = "    pequena nave  ",
    [STR_OPT_POW_LARGE_SHIP]  = "     gran nave    ",
    [STR_OPT_POW_REVERSE]     = "    al reverse    ",
    [STR_OPT_POW_NEXT_LEVEL]  = "  siguiente nivel ",
    [STR_OPT_POW_DEL_MONSTER] = "     apocalipsis  ",
    [STR_OPT_POW_MAGNETIC]    = "        iman      ",
    [STR_OPT_POW_ADD_MONSTER] = "     monstruo     ",
    [STR_OPT_POW_GHOST]       = "     fantasma     ",
    [STR_OPT_POW_BONUS]       = "     +100 pts     ",
    [STR_OPT_POW_MALUS]       = "     -100 pts     ",
    [STR_OPT_POW_MINI_SHOOT]  = "       tiro       ",
    [STR_OPT_POW_COLLISION]   = "     colision     ",
},

/* ---------- ITALIAN ---------- */
[LANG_IT] = {
    /* Menu labels — IT. No original cfg, best-effort translations.
     * FONTE charset: a-z 0-9 + - # ! ? : . & space (no accents). */
    [STR_M_PLAY]          = "gioca",
    [STR_M_DEMO]          = "demo",
    [STR_M_MISC]          = "varie",
    [STR_M_QUIT]          = "esci",
    [STR_M_ONE_PLAYER]    = "un giocatore",
    [STR_M_COOP]          = "2 giocatori coop",
    [STR_M_DUAL]          = "2 giocatori duello",
    [STR_M_CANCEL]        = "annulla",
    [STR_M_COMPUTER]      = "computer",
    [STR_M_KEYBOARD]      = "tastiera",
    [STR_M_JOYSTICK]      = "joystick",
    [STR_M_SPACE]         = "spazio",
    [STR_M_ARCADE]        = "arcade",
    [STR_M_EASY]          = "facile",
    [STR_M_MEDIUM]        = "medio",
    [STR_M_HARD]          = "difficile",
    [STR_M_HISCORES]      = "record",
    [STR_M_HISCORES_COOP] = "record coop",
    [STR_M_CREDITS]       = "crediti",
    [STR_M_EDITOR]        = "editor",
    [STR_M_ANALOGIC]      = "analogico",
    [STR_M_NUMERIC]       = "numerico",
    [STR_M_BLANK]         = "",
    [STR_M_TITLE_1]       = "menu principale",
    [STR_M_TITLE_2]       = "giocatori",
    [STR_M_TITLE_3]       = "controllo giocatore 2",
    [STR_M_TITLE_4]       = "scegli mondo",
    [STR_M_TITLE_5]       = "difficolta",
    [STR_M_TITLE_6]       = "varie",
    [STR_M_TITLE_7]       = "joystick",
    [STR_M_ATOLL]         = "atollo",
    /* option_text_* (IT) — 18 chars each. */
    [STR_OPT_READY]       = "      pronto      ",
    [STR_OPT_PAUSED]      = "       pausa      ",
    [STR_OPT_GAME_OVER]   = "    game over     ",
    [STR_OPT_DEMO]        = "       demo       ",
    [STR_OPT_EDITOR]      = "   level editor   ",
    [STR_OPT_PLAY_AGAIN]  = "   ancora gioca   ",
    /* Powerup labels — IT falls back to EN (no ASM cfg). 18 chars each. */
    [STR_OPT_POW_BALL_3]      = "      1 ball      ",
    [STR_OPT_POW_BALL_6]      = "     3 balls      ",
    [STR_OPT_POW_BALL_9]      = "     6 balls      ",
    [STR_OPT_POW_BALL_20]     = "     20 balls     ",
    [STR_OPT_POW_DEATH]       = "    lost life     ",
    [STR_OPT_POW_NEW_LIFE]    = "     new life     ",
    [STR_OPT_POW_SHOOT]       = "    big shoot     ",
    [STR_OPT_POW_SLOW_BALL]   = "       slow       ",
    [STR_OPT_POW_FAST_BALL]   = "       fast       ",
    [STR_OPT_POW_IRON_BALL]   = "    iron ball     ",
    [STR_OPT_POW_TELEPOD]     = "     telepod      ",
    [STR_OPT_POW_NIGHT]       = "     point x2     ",
    [STR_OPT_POW_SMALL_SHIP]  = "    small ship    ",
    [STR_OPT_POW_LARGE_SHIP]  = "    large ship    ",
    [STR_OPT_POW_REVERSE]     = "     reverse      ",
    [STR_OPT_POW_NEXT_LEVEL]  = "    next level    ",
    [STR_OPT_POW_DEL_MONSTER] = "   wrath of god   ",
    [STR_OPT_POW_MAGNETIC]    = "     magnetic     ",
    [STR_OPT_POW_ADD_MONSTER] = "   summon beast   ",
    [STR_OPT_POW_GHOST]       = "      ghost       ",
    [STR_OPT_POW_BONUS]       = "     +100 pts     ",
    [STR_OPT_POW_MALUS]       = "     -100 pts     ",
    [STR_OPT_POW_MINI_SHOOT]  = "      shoot       ",
    [STR_OPT_POW_COLLISION]   = "    collision     ",
},

/* ---------- PORTUGUESE ---------- */
[LANG_PT] = {
    /* Menu labels — PT. No original cfg, best-effort translations.
     * FONTE charset: a-z 0-9 + - # ! ? : . & space (no accents). */
    [STR_M_PLAY]          = "jogar",
    [STR_M_DEMO]          = "demo",
    [STR_M_MISC]          = "diversos",
    [STR_M_QUIT]          = "sair",
    [STR_M_ONE_PLAYER]    = "um jogador",
    [STR_M_COOP]          = "2 jogadores coop",
    [STR_M_DUAL]          = "2 jogadores duelo",
    [STR_M_CANCEL]        = "voltar",
    [STR_M_COMPUTER]      = "computador",
    [STR_M_KEYBOARD]      = "teclado",
    [STR_M_JOYSTICK]      = "joystick",
    [STR_M_SPACE]         = "espaco",
    [STR_M_ARCADE]        = "arcade",
    [STR_M_EASY]          = "facil",
    [STR_M_MEDIUM]        = "medio",
    [STR_M_HARD]          = "dificil",
    [STR_M_HISCORES]      = "melhores pontos",
    [STR_M_HISCORES_COOP] = "melhores pontos coop",
    [STR_M_CREDITS]       = "creditos",
    [STR_M_EDITOR]        = "editor",
    [STR_M_ANALOGIC]      = "analogico",
    [STR_M_NUMERIC]       = "numerico",
    [STR_M_BLANK]         = "",
    [STR_M_TITLE_1]       = "menu principal",
    [STR_M_TITLE_2]       = "jogadores",
    [STR_M_TITLE_3]       = "controle jogador 2",
    [STR_M_TITLE_4]       = "escolher mundo",
    [STR_M_TITLE_5]       = "dificuldade",
    [STR_M_TITLE_6]       = "diversos",
    [STR_M_TITLE_7]       = "joystick",
    [STR_M_ATOLL]         = "atol",
    /* option_text_* (PT) — 18 chars each. */
    [STR_OPT_READY]       = "      pronto      ",
    [STR_OPT_PAUSED]      = "       pausa      ",
    [STR_OPT_GAME_OVER]   = "    game over     ",
    [STR_OPT_DEMO]        = "       demo       ",
    [STR_OPT_EDITOR]      = "   level editor   ",
    [STR_OPT_PLAY_AGAIN]  = "    jogar mais    ",
    /* Powerup labels — PT falls back to EN (no ASM cfg). 18 chars each. */
    [STR_OPT_POW_BALL_3]      = "      1 ball      ",
    [STR_OPT_POW_BALL_6]      = "     3 balls      ",
    [STR_OPT_POW_BALL_9]      = "     6 balls      ",
    [STR_OPT_POW_BALL_20]     = "     20 balls     ",
    [STR_OPT_POW_DEATH]       = "    lost life     ",
    [STR_OPT_POW_NEW_LIFE]    = "     new life     ",
    [STR_OPT_POW_SHOOT]       = "    big shoot     ",
    [STR_OPT_POW_SLOW_BALL]   = "       slow       ",
    [STR_OPT_POW_FAST_BALL]   = "       fast       ",
    [STR_OPT_POW_IRON_BALL]   = "    iron ball     ",
    [STR_OPT_POW_TELEPOD]     = "     telepod      ",
    [STR_OPT_POW_NIGHT]       = "     point x2     ",
    [STR_OPT_POW_SMALL_SHIP]  = "    small ship    ",
    [STR_OPT_POW_LARGE_SHIP]  = "    large ship    ",
    [STR_OPT_POW_REVERSE]     = "     reverse      ",
    [STR_OPT_POW_NEXT_LEVEL]  = "    next level    ",
    [STR_OPT_POW_DEL_MONSTER] = "   wrath of god   ",
    [STR_OPT_POW_MAGNETIC]    = "     magnetic     ",
    [STR_OPT_POW_ADD_MONSTER] = "   summon beast   ",
    [STR_OPT_POW_GHOST]       = "      ghost       ",
    [STR_OPT_POW_BONUS]       = "     +100 pts     ",
    [STR_OPT_POW_MALUS]       = "     -100 pts     ",
    [STR_OPT_POW_MINI_SHOOT]  = "      shoot       ",
    [STR_OPT_POW_COLLISION]   = "    collision     ",
},

}; /* end s_strings */


/* =========================================================================
 * Public API
 * ========================================================================= */

/* Language of a locale tag: "fr", "fr_FR.UTF-8", "fr-CA", "FR". -1 when the
 * tag is empty, "C"/"POSIX", or a language the game has no text for. */
int i18n_lang_from_tag(const char *tag) {
    if (!tag || !tag[0] || !tag[1]) return -1;
    char a = tag[0], b = tag[1];
    if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
    if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
    /* "fr" must be a whole language code: "frc" is not French. */
    if (tag[2] && tag[2] != '_' && tag[2] != '-' && tag[2] != '.' &&
        tag[2] != '@' && tag[2] != ':') return -1;
    if (a == 'e' && b == 'n') return LANG_EN;
    if (a == 'f' && b == 'r') return LANG_FR;
    if (a == 'd' && b == 'e') return LANG_DE;
    if (a == 'e' && b == 's') return LANG_ES;
    if (a == 'i' && b == 't') return LANG_IT;
    if (a == 'p' && b == 't') return LANG_PT;
    return -1;
}

#if !defined(PLATFORM_ANDROID)
#if defined(_WIN32)
/* kernel32, declared by hand: <windows.h> clashes with raylib's names. */
__declspec(dllimport) unsigned short __stdcall GetUserDefaultUILanguage(void);
#elif defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#elif defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

/* Language of the operating system's user interface, -1 if unknown.
 * The 1999 game had no detection: its language was the Blaster.cfg the
 * installer copied (FILE.ASM:1061-1083 read_text_menu). Asking the system
 * is a port addition; LANG alone left Windows, macOS (started from the
 * Finder) and the browser in English. */
static int system_language(void) {
    /* Explicit POSIX settings first, in gettext's order. LANGUAGE is a
     * colon-separated preference list. */
    const char *v = getenv("LANGUAGE");
    if (v && v[0]) {
        const char *p = v;
        while (*p) {
            int l = i18n_lang_from_tag(p);
            if (l >= 0) return l;
            while (*p && *p != ':') p++;
            if (*p == ':') p++;
        }
    }
    static const char *const vars[] = { "LC_ALL", "LC_MESSAGES", "LANG" };
    for (int i = 0; i < 3; i++) {
        v = getenv(vars[i]);
        if (v && v[0] && strcmp(v, "C") != 0 && strncmp(v, "C.", 2) != 0 &&
            strcmp(v, "POSIX") != 0) {
            int l = i18n_lang_from_tag(v);
            if (l >= 0) return l;
            return LANG_EN;   /* a real locale with no text: English */
        }
    }
#if defined(_WIN32)
    switch (GetUserDefaultUILanguage() & 0x3FF) {   /* PRIMARYLANGID */
        case 0x09: return LANG_EN;
        case 0x0C: return LANG_FR;
        case 0x07: return LANG_DE;
        case 0x0A: return LANG_ES;
        case 0x10: return LANG_IT;
        case 0x16: return LANG_PT;
        default:   return -1;
    }
#elif defined(__APPLE__)
    {
        int l = -1;
        CFArrayRef langs = CFLocaleCopyPreferredLanguages();
        if (langs) {
            if (CFArrayGetCount(langs) > 0) {
                CFStringRef s = (CFStringRef)CFArrayGetValueAtIndex(langs, 0);
                char buf[32];
                if (s && CFStringGetCString(s, buf, sizeof(buf), kCFStringEncodingUTF8))
                    l = i18n_lang_from_tag(buf);
            }
            CFRelease(langs);
        }
        return l;
    }
#elif defined(PLATFORM_WEB)
    return i18n_lang_from_tag(emscripten_run_script_string(
        "(navigator.languages && navigator.languages[0]) || navigator.language || ''"));
#else
    return -1;
#endif
}
#endif /* !PLATFORM_ANDROID */

void i18n_init(void) {
    s_lang = LANG_EN;
#if !defined(PLATFORM_ANDROID)
    /* Desktop/Web: the system language; English when it has no text.
     * Android asks java.util.Locale in i18n_detect_android. */
    int l = system_language();
    if (l >= 0) s_lang = (Language)l;
#endif
}

Language i18n_get_language(void) { return s_lang; }
void i18n_set_language(Language lang) {
    if (lang >= 0 && lang < LANG_COUNT) s_lang = lang;
}

const char *i18n(StringId id) {
    if (id < 0 || id >= STR_COUNT) return "?";
    const char *s = s_strings[s_lang][id];
    if (s) return s;
    /* Fallback to English */
    s = s_strings[LANG_EN][id];
    return s ? s : "?";
}

/* =========================================================================
 * Android language detection via JNI
 * ========================================================================= */
#if defined(PLATFORM_ANDROID)
#include <jni.h>
#include <android/log.h>

void i18n_detect_android(void *android_app_ptr) {
    struct {
        void *userData;
        void *onAppCmd;
        void *onInputEvent;
        void *activity;
    } *app = android_app_ptr;

    if (!app || !app->activity) return;

    typedef struct {
        void   *callbacks;
        JavaVM *vm;
        JNIEnv *env;
        jobject clazz;
    } NativeActivityCompat;

    NativeActivityCompat *activity = (NativeActivityCompat *)app->activity;
    JNIEnv *env = NULL;
    (*activity->vm)->AttachCurrentThread(activity->vm, &env, NULL);
    if (!env) return;

    /* java.util.Locale.getDefault().getLanguage() */
    /* Every failed JNI lookup/call leaves a pending Java exception; clear it
     * before returning, or the next JNI call on this thread aborts. Local
     * references are released: this thread is never detached. */
    jclass locale_cls = (*env)->FindClass(env, "java/util/Locale");
    if (!locale_cls) { (*env)->ExceptionClear(env); return; }
    jmethodID get_default = (*env)->GetStaticMethodID(env, locale_cls,
        "getDefault", "()Ljava/util/Locale;");
    jmethodID get_lang = get_default ? (*env)->GetMethodID(env, locale_cls,
        "getLanguage", "()Ljava/lang/String;") : NULL;
    if (!get_default || !get_lang) {
        (*env)->ExceptionClear(env);
        (*env)->DeleteLocalRef(env, locale_cls);
        return;
    }

    jobject locale = (*env)->CallStaticObjectMethod(env, locale_cls, get_default);
    (*env)->DeleteLocalRef(env, locale_cls);
    if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); locale = NULL; }
    if (!locale) return;
    jstring jlang = (jstring)(*env)->CallObjectMethod(env, locale, get_lang);
    (*env)->DeleteLocalRef(env, locale);
    if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); jlang = NULL; }
    if (!jlang) return;

    const char *lang = (*env)->GetStringUTFChars(env, jlang, NULL);
    if (lang) {
        if      (lang[0]=='f' && lang[1]=='r') s_lang = LANG_FR;
        else if (lang[0]=='d' && lang[1]=='e') s_lang = LANG_DE;
        else if (lang[0]=='e' && lang[1]=='s') s_lang = LANG_ES;
        else if (lang[0]=='i' && lang[1]=='t') s_lang = LANG_IT;
        else if (lang[0]=='p' && lang[1]=='t') s_lang = LANG_PT;
        /* ja, ko → stay LANG_EN (default font lacks CJK glyphs) */
        __android_log_print(ANDROID_LOG_INFO, "BrickBlaster",
                            "i18n: device language=%s → lang_id=%d", lang, s_lang);
        (*env)->ReleaseStringUTFChars(env, jlang, lang);
    }
    (*env)->DeleteLocalRef(env, jlang);
}
#else
void i18n_detect_android(void *p) { (void)p; }
#endif
