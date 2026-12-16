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

void i18n_init(void) {
    s_lang = LANG_EN;
#if !defined(PLATFORM_ANDROID)
    /* Desktop/Web: check LANG environment variable */
    const char *env = getenv("LANG");
    if (!env) env = getenv("LANGUAGE");
    if (env) {
        if      (env[0]=='f' && env[1]=='r') s_lang = LANG_FR;
        else if (env[0]=='d' && env[1]=='e') s_lang = LANG_DE;
        else if (env[0]=='e' && env[1]=='s') s_lang = LANG_ES;
        else if (env[0]=='i' && env[1]=='t') s_lang = LANG_IT;
        else if (env[0]=='p' && env[1]=='t') s_lang = LANG_PT;
    }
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
