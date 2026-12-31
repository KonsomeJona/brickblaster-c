/* test_parity.c — headless instrumental tests for the ASM-parity behaviours.
 *
 * The game logic is raylib-free: game.c, ball.c, brick.c, collision.c,
 * powerup.c, monster.c, paddle.c and asm_random.c call no raylib API at all,
 * and audio is skipped entirely when Game.audio is NULL. So the whole rule set
 * can be driven from a plain main() with synthetic FrameInput frames, with no
 * window, no assets and no timing.
 *
 * These cover the paths that are awkward to reach by hand — duel ownership,
 * the carried-option slot, night mode, the board reset on a lost life — and
 * that regressed at least once during the August 2026 parity work.
 *
 * Run from the repository root (level files are loaded via a relative path).
 */

#include "../src/game.h"
#include "../src/ball.h"
#include "../src/powerup.h"
#include "../src/monster.h"
#include "../src/collision.h"
#include "../src/settings.h"
#include "../src/asm_random.h"
#include "../src/screen_final.h"
#include "../src/screen_hiscore.h"
#include "../src/screen_manager.h"
#include "../src/screen_credits.h"
#include "../src/screen_intro_original.h"
#include "../src/level.h"
#include "../src/i18n.h"
#include "../src/brick.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int g_pass = 0, g_fail = 0;
static const char *g_case = "";

static void check(int cond, const char *what) {
    if (cond) { g_pass++; }
    else { g_fail++; printf("  FAIL  [%s] %s\n", g_case, what); }
}
#define CHECK(c) check((c), #c)

static void begin(const char *name) { g_case = name; printf("- %s\n", name); }

/* A frame with nothing pressed. */
static FrameInput idle_input(void) {
    FrameInput fi;
    memset(&fi, 0, sizeof(fi));
    fi.button_speed_mul = 1.0f;
    fi.tilt_speed_mul   = 1.0f;
    return fi;
}

/* Bring a game up in PLAYING with one ball in flight. */
static void boot(Game *g, int mode) {
    game_init(g, NULL, NULL, DIFFICULTY_EASY, mode);
    game_load_level(g, 1);
    game_spawn_ball(g);
    g->state = STATE_PLAYING;
    g->balls[0].is_magnetic = 0;
    g->balls[0].vx = 2;
    g->balls[0].vy = -3;
}

/* Collection happens in STEP 5 of game_update, while the paddle state is
 * derived in STEP 1 — so a picked-up effect only shows on the FOLLOWING frame.
 * That is the ASM order too: detect_large_cursor / detect_shoot run at
 * MAIN.ASM:1071-1076, refresh_options (which contains detect_prise_option) at
 * MAIN.ASM:1085. This helper therefore ticks twice. */
static void collect_and_settle(Game *g, const FrameInput *fi) {
    game_update(g, fi);   /* pick it up */
    game_update(g, fi);   /* derive the paddle from the new slot */
}

/* Leave exactly one ball in play, owned by `owner`. */
static void only_one_ball(Game *g, int owner) {
    int i;
    for (i = 1; i < g->ball_count; i++) g->balls[i].active = 0;
    g->balls[0].active = 1;
    g->balls[0].owner  = owner;
}

/* Drop a powerup exactly onto a paddle so the next update collects it. */
static void put_powerup_on(Game *g, PowerupType t, Paddle *pad, int owner) {
    Powerup *p = &g->powerups[g->powerup_count];
    powerup_init(p, t, 0, 0);
    /* powerup_collected wants p->y inside [PADDLE_ROW_Y, +OPTION_H] and the
     * sprite ENTIRELY within the paddle width (MAIN.ASM:5579-5585, 5617-5624). */
    p->x     = pad->x + pad->w / 2 - OPTION_W / 2;
    p->y     = PADDLE_ROW_Y;
    p->owner = owner;
    p->vy    = 0;
    g->powerup_count++;
}

/* A lost ball now leaves through the Kill state (C17): run frames until the
 * life is charged, at most `max`. */
static void run_until_not_playing(Game *g, const FrameInput *fi, int max) {
    while (max-- > 0 && g->state == STATE_PLAYING) game_update(g, fi);
}

/* ------------------------------------------------------------------ */

static void t_ball_lost_line(void) {
    begin("ball_lost: paddle centre line, downward only (MAIN.ASM:4526-4541)");
    Ball b; memset(&b, 0, sizeof(b));
    b.vy = 4;
    b.y = 423; CHECK(ball_lost(&b) == 0);
    b.y = 424; CHECK(ball_lost(&b) == 1);
    b.y = 470; CHECK(ball_lost(&b) == 1);
    b.vy = -4;                       /* travelling up: js @@end */
    b.y = 470; CHECK(ball_lost(&b) == 0);
}

static void t_option_slot_is_exclusive(void) {
    begin("one carried option per player (MAIN.ASM:5689, 6703/6710/6717)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();

    put_powerup_on(&g, POWERUP_SHOOT, &g.paddle, 0);
    collect_and_settle(&g, &fi);
    CHECK(g.player_option[0] == POWERUP_SHOOT);
    CHECK(g.paddle.has_gun == 1);

    put_powerup_on(&g, POWERUP_LARGE_SHIP, &g.paddle, 0);
    collect_and_settle(&g, &fi);
    CHECK(g.player_option[0] == POWERUP_LARGE_SHIP);
    CHECK(g.paddle.size == PADDLE_SIZE_LARGE);
    CHECK(g.paddle.has_gun == 0);        /* the gun is GONE, not stacked */
}

static void t_instant_option_wipes_both(void) {
    begin("an instant powerup clears BOTH players (MAIN.ASM:6352-6354)");
    Game g; boot(&g, 2);
    FrameInput fi = idle_input();

    put_powerup_on(&g, POWERUP_SHOOT, &g.paddle, 0);
    game_update(&g, &fi);
    put_powerup_on(&g, POWERUP_REVERSE, &g.paddle_2, 1);
    game_update(&g, &fi);
    CHECK(g.player_option[0] == POWERUP_SHOOT);
    CHECK(g.player_option[1] == POWERUP_REVERSE);

    put_powerup_on(&g, POWERUP_BALL_3, &g.paddle, 0);   /* instant */
    collect_and_settle(&g, &fi);
    CHECK(g.player_option[0] == POWERUP_COUNT);
    CHECK(g.player_option[1] == POWERUP_COUNT);
    CHECK(g.paddle.has_gun == 0);
    CHECK(g.paddle_2.reversed == 0);
}

static void t_night_survives_its_own_pickup(void) {
    begin("NIGHT stays active after pickup, and doubles the score");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();

    put_powerup_on(&g, POWERUP_NIGHT, &g.paddle, 0);
    game_update(&g, &fi);
    CHECK(g.night_active == 1);          /* regressed once: default: wiped it */

    int before = g.score;
    put_powerup_on(&g, POWERUP_BONUS, &g.paddle, 0);
    game_update(&g, &fi);
    CHECK(g.score > before);
}

static void t_duel_powerup_belongs_to_its_owner(void) {
    begin("duel: only the tagged player collects (MAIN.ASM:5626-5630)");
    Game g; boot(&g, 2);
    FrameInput fi = idle_input();

    /* Tagged for P2 but dropped on P1's paddle: P1 must not get it. */
    put_powerup_on(&g, POWERUP_LARGE_SHIP, &g.paddle, 1);
    game_update(&g, &fi);
    CHECK(g.player_option[0] == POWERUP_COUNT);
    CHECK(g.paddle.size == PADDLE_SIZE_NORMAL);
}

static void t_duel_hold_fire_gives_it_away(void) {
    begin("duel: holding fire hands the option to the opponent (MAIN.ASM:5655-5670)");
    Game g; boot(&g, 2);
    FrameInput fi = idle_input();
    /* HELD, not pressed: read_click_player_1 is INT 33h AX=3, a button-state
     * read (MOUSE.ASM:509-513). Asserting on the press edge would let an
     * edge-triggered implementation pass, which is exactly what it used to do. */
    fi.fire_held = 1;                    /* P1 collects while holding fire */

    put_powerup_on(&g, POWERUP_LARGE_SHIP, &g.paddle, 0);
    game_update(&g, &fi);
    CHECK(g.player_option[1] == POWERUP_LARGE_SHIP);   /* went to P2 */
    CHECK(g.player_option[0] == POWERUP_COUNT);
}

static void t_life_lost_clears_the_board(void) {
    begin("a lost life resets monsters, shots and the magnet (MAIN.ASM:1036-1045)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();

    only_one_ball(&g, 0);
    monster_add_now(g.monsters, &g.monster_spawn_counter, DIFFICULTY_EASY, NULL);
    g.projectiles[0].active = 1; g.proj_count = 1;
    g.magnetic_flag = PLAYER_ONE;
    g.balls[0].is_magnetic = 1;
    CHECK(g.monsters[0].active == 1);

    g.balls[0].is_magnetic = 0;
    g.balls[0].x  = PLAY_X1 + 4;         /* far from the paddle: a real miss */
    g.paddle.x    = PLAY_X2 - g.paddle.w - 4;
    g.balls[0].y  = 460;                 /* past the death line */
    g.balls[0].vy = 6;
    run_until_not_playing(&g, &fi, 20);  /* Kill state until the floor (C17) */

    CHECK(g.monsters[0].active == 0);
    CHECK(g.proj_count == 0);
    CHECK(g.magnetic_flag == 0);
    CHECK(g.monster_spawn_counter == 0);
}

static void t_one_fire_launches_both_balls(void) {
    begin("one click serves BOTH balls (MAIN.ASM:5286 single read_click)");
    Game g;
    game_init(&g, NULL, NULL, DIFFICULTY_EASY, 1);   /* coop */
    game_load_level(&g, 1);
    game_spawn_ball(&g);
    g.state = STATE_READY_TO_PLAY;

    FrameInput fi = idle_input();
    fi.fire_pressed = 1;                 /* P1 only */
    fi.p2_fire      = 0;
    game_update(&g, &fi);

    CHECK(g.state == STATE_PLAYING);
    int still_stuck = 0, i;
    for (i = 0; i < g.ball_count; i++)
        if (g.balls[i].active && g.balls[i].is_magnetic) still_stuck++;
    CHECK(still_stuck == 0);
}

static void t_duel_ends_on_first_player_out(void) {
    begin("duel ends at the FIRST player out (MAIN.ASM:4674-4678)");
    Game g; boot(&g, 2);
    FrameInput fi = idle_input();

    only_one_ball(&g, 0);                /* duel spawns one ball per paddle */
    /* P2 keeps a ball in flight: P1's ball now spends a few frames in the
     * Kill state (C17), and P2 must not be ball-less meanwhile. */
    g.ball_count = 2;
    g.balls[1].active = 1; g.balls[1].owner = 1; g.balls[1].is_magnetic = 0;
    g.balls[1].x = PLAY_X1 + 200; g.balls[1].y = 300;
    g.balls[1].vx = 0; g.balls[1].vy = -3;
    g.lives   = 0;
    g.lives_2 = 2;
    g.balls[0].owner = 0;
    g.balls[0].is_magnetic = 0;
    g.balls[0].x  = PLAY_X1 + 4;
    g.paddle.x    = PLAY_X2 - g.paddle.w - 4;
    g.paddle_2.x  = PLAY_X2 - g.paddle_2.w - 4;
    g.balls[0].y  = 460;
    g.balls[0].vy = 6;
    run_until_not_playing(&g, &fi, 20);  /* Kill state until the floor (C17) */

    CHECK(g.lives < 0);
    CHECK(g.lives_2 >= 0);               /* a survivor exists: never a draw */
    CHECK(g.state == STATE_GAME_OVER);
}

static void t_coop_pools_the_score(void) {
    begin("coop routes every point to player_1 (FONTE.ASM:88-91)");
    Game g; boot(&g, 1);
    FrameInput fi = idle_input();

    put_powerup_on(&g, POWERUP_BONUS, &g.paddle_2, 1);   /* P2 collects */
    game_update(&g, &fi);
    CHECK(g.score > 0);
    CHECK(g.score_2 == 0);               /* no separate counter outside duel */
}

static void t_five_monster_slots(void) {
    begin("five monster slots, not four (MAIN.ASM:7096-7100)");
    Game g; boot(&g, 0);
    int i, spawned = 0;
    for (i = 0; i < 8; i++)
        spawned += monster_add_now(g.monsters, &g.monster_spawn_counter,
                                   DIFFICULTY_EASY, NULL);
    CHECK(spawned == 5);
    CHECK(NBS_MONSTER == 5);
}

static void t_wall_bounce_keeps_position(void) {
    begin("a wall bounce never rewrites the position (MAIN.ASM:3497-3535)");
    Ball b; memset(&b, 0, sizeof(b));
    b.x = PLAY_X1 + 3; b.y = 200; b.vx = -4; b.vy = 2;
    int x_before = b.x;
    collision_walls(&b, 0);
    CHECK(b.vx == 4);                    /* bounced */
    CHECK(b.x == x_before);              /* but not snapped onto the wall */
}


static void t_duel_counts_balls_per_player(void) {
    begin("duel: a life is lost as soon as YOUR last ball drops (MAIN.ASM:4607-4610)");
    Game g; boot(&g, 2);
    FrameInput fi = idle_input();

    /* P1 keeps a ball safely in flight; P2's only ball falls past the line. */
    g.ball_count = 2;
    g.balls[0].active = 1; g.balls[0].owner = 0;
    g.balls[0].x = PLAY_X1 + 60; g.balls[0].y = 200;
    g.balls[0].vx = 2; g.balls[0].vy = -3; g.balls[0].is_magnetic = 0;
    g.balls[1].active = 1; g.balls[1].owner = 1;
    g.balls[1].x = PLAY_X1 + 4;  g.balls[1].y = 460;
    g.balls[1].vx = 0; g.balls[1].vy = 6;  g.balls[1].is_magnetic = 0;
    g.paddle_2.x = PLAY_X2 - g.paddle_2.w - 4;   /* nowhere near it: a real miss */
    int lives_1_before = g.lives, lives_2_before = g.lives_2;

    run_until_not_playing(&g, &fi, 20);  /* Kill state until the floor (C17) */

    /* nbs_ball_in_play is counted per player in duel, so P2 pays immediately
     * instead of waiting for P1 to die too. */
    CHECK(g.lives_2 == lives_2_before - 1);
    CHECK(g.lives   == lives_1_before);
}

static void t_bonus_life_steps_by_the_cfg_value(void) {
    begin("bonus life re-reads bonus_extra_life on every award (MAIN.ASM:6460-6461)");
    Game g;
    game_init(&g, NULL, NULL, DIFFICULTY_EASY, 0);
    game_load_level(&g, 1);
    int speed_start[3] = {2, 3, 4};
    game_set_cfg_scalars(&g, 5, 1500, speed_start, 5000);   /* Extra_Life 5000 */
    CHECK(g.bonus_life_threshold == 5000);

    game_spawn_ball(&g);
    g.state = STATE_PLAYING;
    g.balls[0].is_magnetic = 0;

    /* Collecting an option is worth +20 (MAIN.ASM:5710-5716), enough to cross
     * the threshold. It must then move to 10 000, not to 15 000 — which is
     * what stepping by the compiled BONUS_EXTRA_LIFE produced. */
    FrameInput fi = idle_input();
    g.score = 4995;
    put_powerup_on(&g, POWERUP_SHOOT, &g.paddle, 0);
    game_update(&g, &fi);
    game_update(&g, &fi);   /* detect_new_life runs at the next frame start (C20) */
    CHECK(g.score >= 5000);
    CHECK(g.bonus_life_threshold == 10000);
}

static void t_life_lost_serves_both_players_again(void) {
    begin("coop: both balls come back after a lost life (MAIN.ASM:1036-1045 start_game)");
    Game g; boot(&g, 1);
    FrameInput fi = idle_input();

    only_one_ball(&g, 0);
    g.balls[0].is_magnetic = 0;
    g.balls[0].x  = PLAY_X1 + 4;
    g.paddle.x    = PLAY_X2 - g.paddle.w - 4;
    g.balls[0].y  = 460;
    g.balls[0].vy = 6;
    game_update(&g, &fi);
    CHECK(g.state == STATE_READY_TO_PLAY_AGAIN);

    /* Run the paddle explosion out. The deferred serve used to be pre-empted
     * by a defensive one-ball respawn, so P2 never got a ball back. */
    int i;
    for (i = 0; i < PADDLE_EXPLO_TICKS + 2; i++) game_update(&g, &fi);
    CHECK(g.ball_count == 2);
    CHECK(g.balls[0].owner == 0);
    CHECK(g.balls[1].owner == 1);
}

static void t_fire_during_the_explosion_does_not_lose_the_serve(void) {
    begin("fire during the paddle explosion does not serve: destroy_vaisseau blocks (MAIN.ASM:4792-4825)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input(), fire = idle_input();
    fire.fire_pressed = fire.fire_held = 1;

    only_one_ball(&g, 0);
    g.balls[0].is_magnetic = 0;
    g.balls[0].x  = PLAY_X1 + 4;
    g.paddle.x    = PLAY_X2 - g.paddle.w - 4;
    g.balls[0].y  = 460;
    g.balls[0].vy = 6;
    int i;
    for (i = 0; i < 5 && g.state == STATE_PLAYING; i++) game_update(&g, &fi);
    CHECK(g.state == STATE_READY_TO_PLAY_AGAIN);

    for (i = 0; i < 5; i++) { game_update(&g, &fire); game_update(&g, &fi); }
    CHECK(g.state == STATE_READY_TO_PLAY_AGAIN);
    for (i = 0; i < PADDLE_EXPLO_TICKS + 2; i++) game_update(&g, &fi);
    CHECK(g.ball_count == 1);
    game_update(&g, &fire);
    CHECK(g.state == STATE_PLAYING);
    CHECK(g.balls[0].active && g.balls[0].vy != 0);
}

static void t_nbs_life_one_means_no_spare_ball(void) {
    begin("Nbs_Life (1) leaves 0 spare balls (FILE.ASM:948-951 dec edx, MAIN.ASM:1004)");
    Game g;
    game_init(&g, NULL, NULL, DIFFICULTY_EASY, 1);
    game_load_level(&g, 1);
    int speed_start[3] = {2, 3, 4};
    /* settings.c stores Nbs_Life - 1, so a cfg "Nbs_Life : (1)" arrives as 0.
     * The ASM copies it as is into player_nbs_ball: one ball, no spare. */
    game_set_cfg_scalars(&g, 0, 1500, speed_start, 10000);
    CHECK(g.lives == 0);
    CHECK(g.lives_2 == 0);
}

static void t_failed_level_load_still_resets_the_board(void) {
    begin("a level that fails to load still clears iron/gun/reverse/magnet");
    Game g;
    boot(&g, 0);
    g.iron_active        = 1;
    g.paddle.has_gun     = 1;
    g.paddle.reversed    = 1;
    g.magnetic_flag      = 1;
    g.world              = 9;     /* no Blaster.lv9: level_load fails */
    game_load_level(&g, 2);
    CHECK(g.iron_active == 0);
    CHECK(g.paddle.has_gun == 0);
    CHECK(g.paddle.reversed == 0);
    CHECK(g.magnetic_flag == 0);
    CHECK(g.bricks[0].active == 0);
}

static void t_shipped_cfg_and_usr_are_read(void) {
    begin("data/blaster.cfg and data/blaster.usr are read (Blaster.cfg, FILE.ASM:813-817)");
    GameConfig cfg;
    settings_defaults(&cfg);
    CHECK(settings_load_cfg(&cfg, "data/blaster.cfg") == 1);
    /* Values written in the 1999 Blaster_en.cfg (same numbers as the French
     * Blaster.cfg; only the texts differ), not the compiled defaults
     * (60/60/60, 600/500/300, 3/4/4). */
    CHECK(cfg.delai_between_option[0] == 6);
    CHECK(cfg.delai_between_option[1] == 10);
    CHECK(cfg.delai_between_option[2] == 12);
    CHECK(cfg.monster_delai[2] == 400);
    CHECK(cfg.change_speed_level[0] == 2);
    CHECK(cfg.change_speed_level[2] == 3);
    CHECK(cfg.nbs_ball_start == 2);
    CHECK(cfg.start_level == 1);
    int vm = -1, vs = -1;
    CHECK(settings_load_usr(&vm, &vs, "data/blaster.usr") == 1);
    /* The 1999 Blaster.usr is the two bytes 22 40 (xxd): music 34, sfx 64. */
    CHECK(vm == 34);
    CHECK(vs == 64);
}

#if defined(__linux__)
#include "../src/paths.h"
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
/* B1 (revue) : lancé depuis un dossier sans assets/, paths_init ne crée pas de
 * data/ parasite dans ce dossier et choisit le dossier utilisateur. */
static void t_paths_init_outside_game_folder(void) {
    begin("paths_init outside the game folder: no stray data/, XDG save dir");
    char cwd[1024];
    CHECK(getcwd(cwd, sizeof(cwd)) != NULL);
    char tmpl[] = "/tmp/bb_paths_XXXXXX";
    char *dir = mkdtemp(tmpl);
    CHECK(dir != NULL);
    if (!dir) return;
    char xdg[600];
    snprintf(xdg, sizeof(xdg), "%s/xdg", dir);
    const char *old = getenv("XDG_DATA_HOME");
    char saved[600] = "";
    if (old) snprintf(saved, sizeof(saved), "%s", old);
    setenv("XDG_DATA_HOME", xdg, 1);
    CHECK(chdir(dir) == 0);
    paths_init();
    struct stat st;
    CHECK(stat("data", &st) != 0);           /* no data/ created here */
    char want[700];
    snprintf(want, sizeof(want), "%s/brickblaster", xdg);
    CHECK(strcmp(paths_save_dir(), want) == 0);
    CHECK(chdir(cwd) == 0);
    if (old) setenv("XDG_DATA_HOME", saved, 1); else unsetenv("XDG_DATA_HOME");
    rmdir(want); rmdir(xdg);   /* only paths under the tmp dir are removed */
    char d[700]; snprintf(d, sizeof(d), "%s/data", dir); rmdir(d);
    rmdir(dir);
}
#endif


/* ------------------------------------------------------------------ */
/* L2 audit (2026-12-16): rules C1-C20. Expected values are literals
 * from the ASM, quoted next to each check. */

static int cell(int row, int col) { return row * BRICK_COLS + col; }

static void put_brick(Game *g, int row, int col, unsigned char raw, int hp);

/* Empty the live grid but for one 5-hit brick in the top-right corner
 * (row 0, col 12), out of every scenario's way, so the level never
 * completes (detect_next_level). */
static void clear_grid(Game *g) {
    int i;
    for (i = 0; i < BRICK_COUNT; i++) g->bricks[i].active = 0;
    g->current_level.bricks[cell(0, 12)] = 0x25;
    put_brick(g, 0, 12, 0x25, 5);
}

static void put_brick(Game *g, int row, int col, unsigned char raw, int hp) {
    int idx = cell(row, col);
    brick_init(&g->bricks[idx], idx, raw);
    g->bricks[idx].active = 1;
    if (hp > 0) { g->bricks[idx].hp = hp; g->bricks[idx].hp_initial = hp; }
}

/* One ball, isolated mid-field, nothing attached. */
static void lone_ball(Game *g, int x, int y, int vx, int vy, int iron) {
    only_one_ball(g, 0);
    g->ball_count = 1;
    g->balls[0].x = x; g->balls[0].y = y;
    g->balls[0].vx = vx; g->balls[0].vy = vy;
    g->balls[0].is_magnetic = 0;
    g->balls[0].is_iron = iron;
}

static void add_shot(Game *g, int x, int y, int big) {
    Projectile *p = &g->projectiles[g->proj_count++];
    memset(p, 0, sizeof(*p));
    p->x = x; p->y = y; p->vy = -4; p->active = 1; p->is_big = big;
}

static Monster *add_monster_at(Game *g, int x, int y, int vx, int vy) {
    monster_add_now(g->monsters, &g->monster_spawn_counter, DIFFICULTY_EASY, NULL);
    Monster *m = &g->monsters[0];
    m->x = x; m->y = y; m->vx = vx; m->vy = vy;
    return m;
}

static void t_c3_extra_ball_waits_speed_delai(void) {
    begin("C3 extra ball: first speed-up after speed_delai=1500, not speed_level (MAIN.ASM:2797-2798)");
    Game g;
    game_init(&g, NULL, NULL, DIFFICULTY_EASY, 0);
    game_load_level(&g, 10);              /* speed_level = 1500 - 9*17 = 1347 */
    game_spawn_ball(&g);
    g.state = STATE_PLAYING;
    g.balls[0].is_magnetic = 0; g.balls[0].vx = 2; g.balls[0].vy = -3;
    FrameInput fi = idle_input();
    put_powerup_on(&g, POWERUP_BALL_3, &g.paddle, 0);   /* add_ball ecx=1 */
    game_update(&g, &fi);                 /* pickup: ball created */
    game_update(&g, &fi);                 /* first detect_inc_speed */
    int i, seen = 0;
    for (i = 1; i < g.ball_count; i++) {
        if (!g.balls[i].active) continue;
        seen++;
        /* FILE.ASM:1133 speed_delai dd 1500, minus at most one decrement */
        CHECK(g.balls[i].speed_counter == 1499 || g.balls[i].speed_counter == 1500);
    }
    CHECK(seen == 1);
}

static void t_c4_iron_ball_is_teleported(void) {
    begin("C4 iron ball on a teleporter is teleported (MAIN.ASM:4052-4053, 4068-4074)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    put_brick(&g, 12, 5, 0x18, 0);        /* teleporteuse, cell x 272-303, y 192-207 */
    lone_ball(&g, 300, 200, 0, -3, 1);
    game_update(&g, &fi);
    /* Teleporte_ball (MAIN.ASM:1533-1542): x = bord_x+100 + get_random(
     * limite_x-bord_x-200) = 212 + [0..216], y = bord_y+100 + get_random(
     * limite_y-bord_y-200) = 100 + [0..216] (get_random is inclusive,
     * MAIN.ASM:5119-5123), then move_ball adds sens_y = -3 (rebond Off). */
    int bx = g.balls[0].x, by = g.balls[0].y + 3;
    CHECK(bx >= 212 && bx <= 428);
    CHECK(by >= 100 && by <= 316);
    /* Test_Random_Pos on the 4 corners (MAIN.ASM:1544-1560): none of them
     * on the teleporter cell x 272-303, y 192-207 — so neither a ball that
     * flew straight on (300,197) nor one frozen in place (300,200) passes. */
    {
        int cx[4] = { bx, bx + 9, bx, bx + 9 };
        int cy[4] = { by, by, by + 9, by + 9 };
        int k, on_cell = 0;
        for (k = 0; k < 4; k++)
            if (cx[k] >= 272 && cx[k] <= 303 && cy[k] >= 192 && cy[k] <= 207)
                on_cell = 1;
        CHECK(!on_cell);
    }
}

static void t_c5_iron_ball_arms_the_reflet(void) {
    begin("C5 iron ball on an incassable arms the reflet (MAIN.ASM:4055-4061)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    put_brick(&g, 12, 5, 0x08, 0);        /* incassable */
    lone_ball(&g, 300, 200, 0, -3, 1);
    game_update(&g, &fi);
    CHECK(g.bricks[cell(12, 5)].reflet_timer > 0);
    CHECK(g.balls[0].vy == -3);           /* rebond Off: no bounce */
}

static void t_c6_no_freeze_after_teleport(void) {
    begin("C6 a teleported ball moves on at once (DELAI_TELEPOD is the bricks' anim, MAIN.ASM:6154-6157)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    put_brick(&g, 12, 5, 0x18, 0);
    lone_ball(&g, 300, 200, 0, -3, 0);
    game_update(&g, &fi);
    int x1 = g.balls[0].x, y1 = g.balls[0].y;
    game_update(&g, &fi);
    CHECK(g.balls[0].x != x1 || g.balls[0].y != y1);
}

static void t_c7_teleporter_does_not_eat_other_bricks(void) {
    begin("C7 a brick destroyed in the teleporter's sweep still scores (MAIN.ASM:4024-4032)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    /* ball x 300..309 straddles columns 5 and 6; moving up, corner 1
     * (top-left) meets the teleporter (row 12 col 5) at the first point,
     * corner 2 (bottom-right, y 209 → 203) the normal brick (row 12 col 6)
     * one point later: the teleporter is the sweep's first hit. */
    put_brick(&g, 12, 5, 0x18, 0);        /* teleporteuse */
    put_brick(&g, 12, 6, 0x21, 1);        /* normale, 1 hit */
    lone_ball(&g, 300, 200, 0, -6, 0);
    int score0 = g.score;
    game_update(&g, &fi);
    CHECK(g.bricks[cell(12, 6)].active == 0);
    CHECK(g.score == score0 + 10);        /* inc_score ecx=1, easy: 10 (FONTE.ASM:76-104) */
}

static void t_c9_mini_shot_uses_its_corners(void) {
    begin("C9 mini shot 3x13 hits with its top-left corner (MAIN.ASM:1973-1974, 3831-3888)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    lone_ball(&g, 140, 300, 0, -3, 0);
    /* x = 271: top-left in column 4 (240-271), x+3 = 274 in column 5. */
    put_brick(&g, 12, 4, 0x21, 1);
    add_shot(&g, 271, 212, 0);
    int k;
    for (k = 0; k < 3; k++) game_update(&g, &fi);
    CHECK(g.bricks[cell(12, 4)].active == 0);
}

static void t_c9_big_shot_dying_on_the_wall_still_sweeps(void) {
    begin("C9 a shot switched Off by the top wall still sweeps the bricks (MAIN.ASM:2909-2914, 3532-3535)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    lone_ball(&g, 140, 300, 0, -3, 0);
    put_brick(&g, 0, 5, 0x25, 5);         /* row 0, x 272-303, y 0-15 */
    add_shot(&g, 276, 8, 1);              /* gros tir 8x42, rebond Off */
    game_update(&g, &fi);                 /* y 8: 8-4 = 4 > bord_y, sweep hits row 0 */
    CHECK(g.bricks[cell(0, 5)].hp == 4);
    /* y 4: 4-4 = 0 <= bord_y → @@shoot_off, but Refresh_Shoot still calls
     * detect_colision_brique, which never looks at sprite_status. */
    game_update(&g, &fi);
    CHECK(g.bricks[cell(0, 5)].hp == 3);
    CHECK(g.proj_count == 0 || g.projectiles[0].active == 0);
}

static void t_c10_shot_arms_the_reflet(void) {
    begin("C10 a shot on an incassable arms the reflet (MAIN.ASM:4055-4061)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    lone_ball(&g, 140, 300, 0, -3, 0);
    put_brick(&g, 12, 5, 0x08, 0);
    add_shot(&g, 290, 210, 0);
    game_update(&g, &fi);
    CHECK(g.bricks[cell(12, 5)].reflet_timer > 0);
    CHECK(g.projectiles[0].active == 0 || g.proj_count == 0);   /* @@shoot_off */
}

static void t_c13_monster_corner_bounce(void) {
    begin("C13 monster: two-corner sweep, both corners → inverse_sens_xy (MAIN.ASM:3913-3932)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    lone_ball(&g, 140, 300, 0, -3, 0);
    /* monster 32x32 at (240,192) moving (+1,+1): top-right corner enters
     * row 12 col 5, bottom-left corner row 14 col 4. */
    put_brick(&g, 12, 5, 0x21, 1);
    put_brick(&g, 14, 4, 0x21, 1);
    Monster *m = add_monster_at(&g, 240, 192, 1, 1);
    game_update(&g, &fi);
    CHECK(m->vx == -1);
    CHECK(m->vy == -1);
    CHECK(g.bricks[cell(12, 5)].active == 1);   /* a monster never damages */
}

static void t_c15_mini_shot_draws_on_a_monster(void) {
    begin("C15 mini shot on a monster draws get_random(15) (MAIN.ASM:3199-3204)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    lone_ball(&g, 140, 300, 0, -3, 0);
    add_monster_at(&g, 300, 200, 1, 1);
    add_shot(&g, 310, 205, 0);
    asm_random_reset();
    (void)asm_get_random(15);
    int expected = asm_get_random(1000);
    asm_random_reset();
    game_update(&g, &fi);
    CHECK(g.monsters[0].active == 0);
    CHECK(asm_get_random(1000) == expected);    /* exactly one draw consumed */
}

static void t_c16_full_options_still_consume_the_window(void) {
    begin("C16 8 options falling: the option window is still consumed (MAIN.ASM:5466-5468)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    int i;
    for (i = 0; i < MAX_POWERUPS_ACTIVE; i++) {
        powerup_init(&g.powerups[i], POWERUP_BONUS, PLAY_X1 + 40 * i, 60);
        g.powerups[i].vy = 0;
    }
    g.powerup_count = MAX_POWERUPS_ACTIVE;
    g.option_spawn_timer = 100000;
    put_brick(&g, 12, 5, 0x21, 1);       /* cell y 192-207 */
    lone_ball(&g, 300, 212, 0, -6, 0);   /* top-left corner reaches y 206 */
    game_update(&g, &fi);
    CHECK(g.bricks[cell(12, 5)].active == 0);
    CHECK(g.option_spawn_timer == 0);           /* mov delai_random_option,Off */
}

static void t_c17_kill_ball_reaches_the_floor(void) {
    begin("C17 a ball below the line stays in play until it bounces off y=471 (MAIN.ASM:4543-4583)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    lone_ball(&g, 130, 424, 0, 4, 0);
    int lives0 = g.lives, k;
    /* y after frame k = 424+4k; the floor test pos+sens >= screen_y-size_y
     * = 480-9 = 471 first holds at y = 468 (frame 12). */
    for (k = 0; k < 11; k++) game_update(&g, &fi);
    CHECK(g.balls[0].active == 1);
    CHECK(g.lives == lives0);
    game_update(&g, &fi);
    CHECK(g.balls[0].active == 0);
    CHECK(g.lives == lives0 - 1);
}

static void t_c19_monster_box_is_inclusive(void) {
    begin("C19 ball centre on the monster's right edge kills it (MAIN.ASM:3195-3197 ja)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    clear_grid(&g);
    add_monster_at(&g, 300, 200, -1, 1);
    /* centre x = 328 + 4 = 332 = 300 + 32 */
    lone_ball(&g, 328, 210, 0, -1, 0);
    game_update(&g, &fi);
    CHECK(g.monsters[0].active == 0);
}

static void t_c20_c14_bonus_life_next_frame_with_banner(void) {
    begin("C20/C14 bonus life: next frame, PLAYING only, with the 'new life' text (MAIN.ASM:6450-6472)");
    Game g; boot(&g, 0);
    FrameInput fi = idle_input();
    g.score = 9995;                       /* threshold 10 000 */
    put_powerup_on(&g, POWERUP_BONUS, &g.paddle, 0);
    int lives0 = g.lives;
    game_update(&g, &fi);                 /* pickup: score crosses 10 000 */
    CHECK(g.score >= 10000);
    CHECK(g.lives == lives0);             /* detect_new_life runs at frame start */
    game_update(&g, &fi);
    CHECK(g.lives == lives0 + 1);
    CHECK(g.pickup_text_type == POWERUP_NEW_LIFE);
    CHECK(g.pickup_text_timer > 0);
}

static void t_c12_serve_on_held_button(void) {
    begin("C12 holding fire serves (read_click is a level, MOUSE.ASM:437-465)");
    Game g;
    game_init(&g, NULL, NULL, DIFFICULTY_EASY, 0);
    game_load_level(&g, 1);
    game_spawn_ball(&g);
    g.state = STATE_READY_TO_PLAY;
    FrameInput fi = idle_input();
    fi.fire_held = 1;                     /* held, no new press */
    game_update(&g, &fi);
    CHECK(g.state == STATE_PLAYING);
}

static void t_c18_one_shot_per_click(void) {
    begin("C18 two clicks on two frames fire two shots (MAIN.ASM:1914-1916, no delay)");
    Game g; boot(&g, 0);
    clear_grid(&g);
    FrameInput fi = idle_input();
    g.player_option[0] = POWERUP_MINI_SHOOT;
    game_update(&g, &fi);                 /* derive the cannon */
    fi.fire_pressed = 1;
    game_update(&g, &fi);
    game_update(&g, &fi);
    CHECK(g.proj_count == 2);
}

static void t_c2_computer_snaps_under_ball_2(void) {
    begin("C2 computer P2: cursor_2 = ball_2.x - w/2, auto-shot every 11 frames (MAIN.ASM:5148-5166, 2121-2129)");
    Game g;
    game_init(&g, NULL, NULL, DIFFICULTY_EASY, 1);
    game_load_level(&g, 1);
    game_spawn_ball(&g);
    g.computer_p2 = 1;
    g.state = STATE_PLAYING;
    FrameInput fi = idle_input();
    /* ball_2 = slot 1, in flight at x = 400 */
    g.balls[1].is_magnetic = 0; g.balls[1].x = 400; g.balls[1].y = 200;
    g.balls[1].vx = 1; g.balls[1].vy = -2;
    g.balls[0].is_magnetic = 0; g.balls[0].x = 200; g.balls[0].y = 200;
    g.balls[0].vx = 1; g.balls[0].vy = -2;
    game_update(&g, &fi);
    CHECK(g.paddle_2.x == 400 - g.paddle_2.w / 2);

    /* auto-shoot: delai_auto_shoot_player_2 > 10 → one shot every 11 frames */
    g.player_option[1] = POWERUP_MINI_SHOOT;
    g.auto_shoot_2 = 0;
    clear_grid(&g);
    int k;
    for (k = 0; k < 22; k++) game_update(&g, &fi);
    int p2_shots = 0;
    for (k = 0; k < g.proj_count; k++) if (g.projectiles[k].owner == 1) p2_shots++;
    CHECK(p2_shots == 2);
}

static void t_c1_attract_demo_has_twenty_balls(void) {
    begin("C1 attract demo: Init_Demo switches on all 20 balls (MAIN.ASM:1492-1522, 7066-7085)");
    Game g;
    game_init(&g, NULL, NULL, DIFFICULTY_EASY, 0);
    g.demo_active = 1;
    game_load_level(&g, 1);
    game_spawn_ball(&g);
    CHECK(game_active_ball_count(&g) == 20);
    int i, moving = 0;
    for (i = 0; i < g.ball_count; i++)
        if (g.balls[i].vx != 0 && !g.balls[i].is_magnetic) moving++;
    CHECK(moving == 20);
}

static void t_c11_ship_materialises_at_board_start(void) {
    begin("C11 telepod_ship_on at every board start, 10 frames (MAIN.ASM:1058, Blaster.inc:297-298)");
    Game g;
    game_init(&g, NULL, NULL, DIFFICULTY_EASY, 0);
    game_load_level(&g, 1);
    game_spawn_ball(&g);
    CHECK(g.paddle.telepod_timer == 10);
}

/* --- L3 screens: end-of-game flow, name entry, music (audit E01 E03 E06 E15 E20) --- */

static void t_e01_victory_enters_and_saves_the_name(void) {
    begin("E01 victory: _Display_score inserts the score and opens the name entry, then the menu (HISCORE.ASM:81, 186-201; MAIN.ASM:928-929)");
    ScreenState st; screen_state_init(&st);
    st.game_mode = STATE_FINAL; st.nbs_player = 1; st.dual_flag = 0;
    FinalAssets fa; memset(&fa, 0, sizeof(fa));
    fa.phase = FINAL_PHASE_MODAL;            /* final_text is on screen */
    HiscoreScreenState hss; memset(&hss, 0, sizeof(hss));
    Hiscores scores; hiscore_init_defaults(&scores);
    st.hiscore_from_game = 1;                /* must be cleared: menu, not a new game */
    FrameInput fi = idle_input(); fi.click_pressed = 1;
    final_update(&st, &fa, &fi, &hss, &scores, 5000, 40);
    CHECK(st.game_mode == STATE_HISCORE);
    CHECK(hss.name_entry_active == 1);
    CHECK(hss.entry_rank == 0);
    CHECK(scores.entries[0][0].value == 5000);
    CHECK(memcmp(scores.entries[0][0].level_text, "40", 2) == 0);
    CHECK(st.hiscore_from_game == 0);       /* next_level: ret -> intro -> menu */
}

/* revue E01 : past the last board, inc current_level makes it 41, but level_txt (what detect_new_score stores,
 * HISCORE.ASM:268-269) was last written by display_level for board 40
 * (FONTE.ASM:117-133). The demo wraps to board 1 (MAIN.ASM:920-932). */
static void t_e01_level_after_the_last_board(void) {
    begin("E01 next_level past board 40: victory with level 40, demo wraps to 1 (MAIN.ASM:912-932)");
    int victory = -1;
    CHECK(level_next(39, 40, 0, &victory) == 40);
    CHECK(victory == 0);
    victory = -1;
    CHECK(level_next(40, 40, 0, &victory) == 40);   /* stored level: 40, not 41 */
    CHECK(victory == 1);
    victory = -1;
    CHECK(level_next(40, 40, 1, &victory) == 1);    /* demo: mov current_level,1 */
    CHECK(victory == 0);
}

static ScreenState credits_state(void) {
    ScreenState st; screen_state_init(&st);
    st.game_mode = STATE_CREDITS;
    return st;
}

/* revue E09/E14 : display_intro calls wait_keyboard_release BEFORE load_gif,
 * whose Shade_Off is the fade-out of the previous picture (MAIN.ASM:868-870,
 * FILE.ASM:549-555). A key typed during that fade-out stays in [ebp+all] and
 * ends the wait_click of the NEXT picture (MOUSE.ASM:368-387). Before
 * intro.flc, load_intro_anim calls wait_keyboard_release after its own
 * Shade_Off (FILE.ASM:69-84), so a key typed on credit_e's fade-out is lost. */
static void t_e09_credits_key_in_fade_out_ends_next_picture(void) {
    begin("E09 credits: a key in the fade-out of credit_m ends the wait of credit_g (MAIN.ASM:868-870, FILE.ASM:549-555)");
    CreditsAssets a; memset(&a, 0, sizeof(a));
    a.loaded = 1; a.slide_count = 5; a.phase = CREDITS_PHASE_SLIDES;
    ScreenState st = credits_state();
    FrameInput idle = idle_input(), click = idle_input(); click.click_pressed = 1;
    int f;
    /* fade-in 32+5+32 = 69, wait_click 150: frame 69+150+10 is in the fade-out */
    for (f = 1; f < 69 + 150 + 10; f++) credits_update(&st, &a, &idle);
    credits_update(&st, &a, &click);
    CHECK(st.game_mode == STATE_CREDITS);       /* the fade-out itself is not cut */
    CHECK(a.current == 0);
    for (f = 0; f < 200 && st.game_mode == STATE_CREDITS && a.current == 0; f++)
        credits_update(&st, &a, &idle);
    CHECK(a.current == 1);
    for (f = 0; f < 69 + 150 + 32 && st.game_mode == STATE_CREDITS; f++)
        credits_update(&st, &a, &idle);
    CHECK(st.game_mode == STATE_MENU);
    CHECK(f == 69);                              /* leaves when credit_g's wait starts */

    /* credit_e fade-out: lost (load_intro_anim waits for release) */
    Texture2D one_frame[1]; memset(one_frame, 0, sizeof(one_frame));
    memset(&a, 0, sizeof(a));
    a.loaded = 1; a.slide_count = 5; a.phase = CREDITS_PHASE_SLIDES; a.current = 4;
    a.intro.frames = one_frame; a.intro.frame_count = 1;   /* no PNG / GL in the test */
    a.intro.frame_interval = 1.0f / 60.0f;
    st = credits_state();
    for (f = 1; f < 69 + 150 + 10; f++) credits_update(&st, &a, &idle);
    credits_update(&st, &a, &click);
    for (f = 0; f < 69 + 150 + 32 + 5; f++) credits_update(&st, &a, &idle);
    CHECK(st.game_mode == STATE_CREDITS);
    CHECK(a.current == 0 && a.phase == CREDITS_PHASE_SLIDES);  /* went through intro.flc */
}

static void t_e14_intro_key_in_media_fade_out_ends_credit_b(void) {
    begin("E14/E04 boot intro: a key in the fade-out of Media.gif ends the wait of credit_b (MAIN.ASM:54-57, 868-870); credit_b is faded out once, by get_menu's Shade_Off (MAIN.ASM:224-226)");
    IntroOriginalAssets a; memset(&a, 0, sizeof(a));
    a.loaded = 1; a.media_splash.id = 1; a.credit_b.id = 1; a.takohi_logo.id = 0;
    ScreenState st; screen_state_init(&st);
    FrameInput idle = idle_input(), click = idle_input(); click.click_pressed = 1;
    int f;
    /* Media: Shade_On 32, wait_click 200; frame 32+200+10 is in its fade-out */
    for (f = 1; f < 32 + 200 + 10; f++) intro_original_update(&st, &a, &idle);
    intro_original_update(&st, &a, &click);
    CHECK(a.phase == 0);
    for (f = 0; f < 100 && a.phase == 0; f++) intro_original_update(&st, &a, &idle);
    CHECK(a.phase == 1);
    /* credit_b: fade-in 32+5+32 = 69, then the wait is skipped. Its fade-out
     * is get_menu's Shade_Off (MAIN.ASM:224-226), played by the screen
     * shade, not by the intro: the picture stays at full strength. */
    for (f = 0; f < 69 + 150 + 32 + 5 && st.game_mode == STATE_INTRO_ORIGINAL; f++)
        intro_original_update(&st, &a, &idle);
    CHECK(st.game_mode == STATE_MENU);
    CHECK(f == 69);
    CHECK(a.phase == 1 && a.alpha == 1.0f);      /* credit_b still drawn */
    CHECK(screen_shade_for_transition(STATE_INTRO_ORIGINAL, STATE_MENU)
          == (SHADE_OUT | SHADE_IN));
    /* With the TakoHi slide (port addition): credit_b's fade-out stands for
     * the slide's Shade_Off, and the slide's own fade-out is get_menu's
     * Shade_Off: one fade to black, not two. */
    memset(&a, 0, sizeof(a));
    a.loaded = 1; a.media_splash.id = 0; a.credit_b.id = 1; a.takohi_logo.id = 1;
    screen_state_init(&st);
    intro_original_update(&st, &a, &idle);      /* no Media.gif: credit_b next */
    for (f = 0; f < 1000 && a.phase == 1; f++) intro_original_update(&st, &a, &idle);
    CHECK(f == 69 + 150 + 32);
    for (f = 0; f < 1000 && st.game_mode == STATE_INTRO_ORIGINAL; f++)
        intro_original_update(&st, &a, &idle);
    CHECK(f == 20 + 120);
    CHECK(a.phase == 2 && a.alpha == 1.0f);      /* TakoHi still drawn */
}

static void t_e15_victory_flc_is_not_skippable_and_duel_returns(void) {
    begin("E15 Blaster.flc: 385 frames, no input read; duel leaves right after it (FILE.ASM:150-176, HISCORE.ASM:28-29)");
    Texture2D dummy[1]; memset(dummy, 0, sizeof(dummy));
    ScreenState st; screen_state_init(&st);
    st.game_mode = STATE_FINAL; st.nbs_player = 1; st.dual_flag = 0;
    FinalAssets fa; memset(&fa, 0, sizeof(fa));
    fa.loaded = 1; fa.phase = FINAL_PHASE_ANIM;
    fa.final_anim.frames = dummy; fa.final_anim.frame_count = 385;
    fa.final_anim.frame_interval = 5.0f / 60.0f; fa.final_anim.current_frame = 10;
    HiscoreScreenState hss; memset(&hss, 0, sizeof(hss));
    Hiscores scores; hiscore_init_defaults(&scores);
    FrameInput fi = idle_input(); fi.click_pressed = 1;
    final_update(&st, &fa, &fi, &hss, &scores, 5000, 40);
    CHECK(fa.phase == FINAL_PHASE_ANIM);     /* a click does not cut the FLC */
    CHECK(st.game_mode == STATE_FINAL);

    /* duel: the FLC ends, no final_text and no click wait */
    st.dual_flag = 1; st.nbs_player = 2;
    fa.final_anim.current_frame = 385;       /* last frame shown */
    fi = idle_input();
    final_update(&st, &fa, &fi, &hss, &scores, 5000, 40);
    CHECK(st.game_mode == STATE_MENU);
}

static void t_e20_backspace_erases_the_last_letter(void) {
    begin("E20 Get_name @@del: dec edi / mov [edi],' ' erases the LAST typed letter (HISCORE.ASM:325-331)");
    HiscoreScreenState hss; memset(&hss, 0, sizeof(hss));
    hiscore_blank_name_entry(&hss);
    hiscore_name_type_char(&hss, 'a');
    hiscore_name_type_char(&hss, 'b');
    hiscore_name_backspace(&hss);
    CHECK(hiscore_name_char_at(&hss, 0) == 'a');
    CHECK(hiscore_name_char_at(&hss, 1) == ' ');
    CHECK(hss.name_entry_pos == 1);
    /* 15 letters, then Backspace removes the 15th (stosb stops at name_size) */
    hiscore_blank_name_entry(&hss); hss.name_entry_pos = 0;
    int k;
    for (k = 0; k < 16; k++) hiscore_name_type_char(&hss, 'a' + k);
    CHECK(hiscore_name_char_at(&hss, 14) == 'o');   /* 16th key refused */
    hiscore_name_backspace(&hss);
    CHECK(hiscore_name_char_at(&hss, 14) == ' ');
    CHECK(hiscore_name_char_at(&hss, 13) == 'n');
}

static void t_e06_e03_screen_music(void) {
    begin("E06 demo keeps blaster.mod (MAIN.ASM:85-105); E03 duel game over plays rain.mod (HISCORE.ASM:124-126)");
    ScreenState st; screen_state_init(&st);
    st.game_mode = STATE_PLAYING; st.world = 0; st.demo_flag = 1;
    CHECK(screen_desired_music(&st) == MUSIC_BLASTER);
    st.demo_flag = 0;
    CHECK(screen_desired_music(&st) == MUSIC_THELAST);
    st.game_mode = STATE_GAME_OVER; st.nbs_player = 2; st.dual_flag = 1;
    CHECK(screen_desired_music(&st) == MUSIC_RAIN);
}

/* --- L4 rendering: palette fades, night, hiscore background, language (E04 E08 A11 E10) --- */

static void t_e04_shade_on_each_transition(void) {
    begin("E04 Shade_Off/Shade_On between screens (MAIN.ASM:224-258, 940-952, 979-1028; HISCORE.ASM:92-120, 197-199; FILE.ASM:136-162, 553-555)");
    const int OUT = SHADE_OUT, IN = SHADE_IN;
    CHECK(screen_shade_for_transition(STATE_MENU, STATE_READY_TO_PLAY) == (OUT | IN)); /* new_game 981/1028 */
    CHECK(screen_shade_for_transition(STATE_MENU, STATE_PLAYING) == (OUT | IN));       /* demo: new_game */
    CHECK(screen_shade_for_transition(STATE_PLAYING, STATE_NEW_PLAY) == (OUT | IN));   /* _next_level 942/952 */
    CHECK(screen_shade_for_transition(STATE_PLAYING, STATE_MENU) == (OUT | IN));       /* get_menu 226/258 */
    CHECK(screen_shade_for_transition(STATE_MENU, STATE_HISCORE) == (OUT | IN));       /* HISCORE.ASM:94, 199 */
    CHECK(screen_shade_for_transition(STATE_GAME_OVER, STATE_HISCORE) == (OUT | IN));  /* HISCORE.ASM:114, 199 */
    CHECK(screen_shade_for_transition(STATE_HISCORE, STATE_READY_TO_PLAY) == (OUT | IN)); /* 120, MAIN 1028 */
    CHECK(screen_shade_for_transition(STATE_FINAL, STATE_HISCORE) == IN);              /* only 199 */
    CHECK(screen_shade_for_transition(STATE_GAME_OVER, STATE_READY_TO_PLAY) == IN);    /* duel: @@exit, then 1028 */
    CHECK(screen_shade_for_transition(STATE_MENU, STATE_CREDITS) == OUT);              /* GIFs fade themselves */
    CHECK(screen_shade_for_transition(STATE_PLAYING, STATE_GAME_OVER) == 0);
    CHECK(screen_shade_for_transition(STATE_PLAYING, STATE_PAUSED) == 0);
    CHECK(screen_shade_for_transition(STATE_READY_TO_PLAY, STATE_PLAYING) == 0);
    CHECK(screen_shade_for_transition(STATE_PLAYING, STATE_READY_TO_PLAY_AGAIN) == 0);
}

static void t_e04_shade_is_32_steps(void) {
    begin("E04/E08 Shade_Off = copies 0..31, Shade_On = 31..0, from 16 when night is on (DRAW.ASM:286-312, 338-353, 282-285)");
    ShadeFx s; memset(&s, 0, sizeof(s));
    int frozen = 0, k, ok = 1;
    shade_start(&s, SHADE_OUT | SHADE_IN, 0);
    for (k = 0; k < 32; k++) { if (!shade_step(&s) || s.level != k) ok = 0; frozen++; }
    CHECK(ok);
    CHECK(frozen == 32);
    CHECK(shade_step(&s) == 0);          /* the next screen is drawn, still dark */
    CHECK(s.level == 31);
    shade_end_live_frame(&s);
    ok = 1;
    for (k = 30; k >= 0; k--) if (!shade_step(&s) || s.level != k) ok = 0;
    CHECK(ok);
    CHECK(shade_step(&s) == 0 && s.level == 0 && s.phase == 0);
    /* Night: edi starts at 256*3*16 — 16 steps, 16..31. */
    memset(&s, 0, sizeof(s));
    shade_start(&s, SHADE_OUT, 1);
    CHECK(shade_step(&s) == 1 && s.level == 16);
    for (k = 17; k <= 31; k++) shade_step(&s);
    CHECK(s.level == 31);
    CHECK(shade_step(&s) == 0 && s.level == 0);   /* out only: back to full colours */
}

static void t_a11_menu_table_draws_get_random_3(void) {
    begin("A11/E11 table from the menu: get_random(3) on the 1999 stream picks 01..04 of the world (FILE.ASM:437-439); after a game, the board's background (HISCORE.ASM:189-192)");
    asm_random_reset();
    int ref = asm_get_random(3);
    uint32_t ref_next = asm_calc_random();
    asm_random_reset();
    ScreenState st; screen_state_init(&st);
    st.game_mode = STATE_HISCORE; st.hiscore_from_game = 0;
    HiscoreScreenState hss; memset(&hss, 0, sizeof(hss));
    Hiscores scores; hiscore_init_defaults(&scores);
    FrameInput fi = idle_input();
    hiscore_screen_open_from_menu(&hss, 1);
    hiscore_screen_update(&st, &hss, &scores, &fi);
    CHECK(hss.bg_num >= 0 && hss.bg_num <= 3);
    CHECK(hss.bg_num == ref);
    CHECK(hss.bg_set == 1);
    CHECK(asm_calc_random() == ref_next);      /* exactly one get_random consumed */
    hiscore_screen_set_level_background(&hss, 0, 40);
    CHECK(hss.bg_set == 0 && hss.bg_num == 7); /* board 40: 00_08 */
}

/* A4: the paddle follows the mouse's RELATIVE counters, as in 1999.
 * Refresh_Mouse (MOUSE.ASM:229-236): INT 33h AX=0Bh, control_mouse_speed,
 * neg ecx under REVERSE, then move_x (MOUSE.ASM:264-288) on the WIN32 build:
 * `sar cx,1 / adc W cursor_1.sprite_pos_x,cx` — half the motion, rounded by
 * the carry — and a frame without motion replays the last one once (_cx).
 * Every expected step below is worked by hand from those instructions. */
static int mouse_step(Game *g, int mickeys) {
    FrameInput fi = idle_input();
    fi.mouse_rel_active = 1;
    fi.mouse_mickeys_x  = mickeys;
    int before = g->paddle.x;
    game_update(g, &fi);
    return g->paddle.x - before;
}

static void t_a4_mouse_moves_the_paddle_relatively(void) {
    begin("A4 mouse: relative counters, sar 1 + adc, _cx replay, Mouse_Speed, REVERSE (MOUSE.ASM:229-236, 264-288, 342-363)");
    Game g;
    boot(&g, 0);
    game_set_mouse_speed(&g, 0);
    g.paddle.x = 300;
    CHECK(mouse_step(&g, 10) == 5);    /* sar 10 = 5, CF 0            */
    CHECK(mouse_step(&g, 7) == 4);     /* sar 7 = 3, CF 1 -> 4        */
    CHECK(mouse_step(&g, -7) == -3);   /* sar -7 = -4, CF 1 -> -3     */
    CHECK(mouse_step(&g, 0) == -3);    /* _cx = -7 replayed once      */
    CHECK(mouse_step(&g, 0) == 0);     /* _cx cleared                 */

    game_set_mouse_speed(&g, 1);       /* Mouse_Speed (1): sal eax,1  */
    g.paddle.x = 300;
    CHECK(mouse_step(&g, 10) == 10);   /* 20, sar 1 = 10              */
    CHECK(mouse_step(&g, 0) == 10);    /* replay of _cx = 20          */
    CHECK(mouse_step(&g, 0) == 0);

    game_set_mouse_speed(&g, -1);      /* Mouse_Speed (-1): sar eax,1 */
    g.paddle.x = 300;
    CHECK(mouse_step(&g, 10) == 3);    /* 5, sar 1 = 2, CF 1 -> 3     */
    CHECK(mouse_step(&g, 0) == 3);
    CHECK(mouse_step(&g, 0) == 0);

    /* Large motion stops at the wall instead of jumping anywhere. */
    game_set_mouse_speed(&g, 0);
    g.paddle.x = 300;
    mouse_step(&g, -2000);
    CHECK(g.paddle.x == 112);          /* sprite_min_x = bord_x       */
    mouse_step(&g, 0);
    CHECK(g.paddle.x == 112);

    /* REVERSE negates the counter, it does not mirror a position: the
     * paddle moves by the same amount, the other way, from where it is. */
    g.paddle.x = 150;
    g.player_option[0] = POWERUP_REVERSE;
    mouse_step(&g, 0);                 /* derive paddle.reversed      */
    CHECK(g.paddle.reversed == 1);
    CHECK(g.paddle.x == 150);          /* no jump to the mirror x     */
    CHECK(mouse_step(&g, 10) == -5);   /* neg: -10, sar 1 = -5, CF 0  */
}

/* A3: no hidden x1.4 on player 1's keys. The 1999 game has a single keyboard
 * step, speed_counter (MOUSE.ASM:49-51, 70-72, written at MAIN.ASM:5345-5348),
 * used by player 2. Player 1's keys are a port convenience and now step by
 * the same amount: button_speed 2 is s_btn_speed[1] = 1.0 (input_frame.c). */
static void t_a3_player_one_keys_step_like_player_two(void) {
    begin("A3 player 1 keyboard: multiplier 1.0, same step as player 2 (MOUSE.ASM:49-51)");
    ScreenState st; screen_state_init(&st);
    CHECK(st.button_speed == 2);
    /* The level-2 multiplier is 1.0 (literal), read through the same helper
     * frame_input_poll uses. */
    CHECK(input_button_speed_mul(st.button_speed) == 1.0f);

    /* Same step as player 2: with speed_counter dd 6 (MOUSE.ASM:77) as the
     * paddle speed of both players, one frame of P1 "right" moves 6 px and
     * one frame of P2 "right" moves 6 px (MOUSE.ASM:70-72). */
    Game g;
    boot(&g, 1);
    g.paddle.speed   = 6;
    g.paddle_2.speed = 6;
    g.paddle.x   = 300;
    g.paddle_2.x = 300;
    FrameInput fi = idle_input();
    fi.button_speed_mul = input_button_speed_mul(st.button_speed);
    fi.move_right = 1;
    fi.p2_right   = 1;
    game_update(&g, &fi);
    CHECK(g.paddle.x == 306);
    CHECK(g.paddle_2.x == 306);
}

/* A6: CTRL is a click for read_click (MOUSE.ASM:454-455), and the serve
 * reads read_click (MAIN.ASM:5281-5290): CTRL alone launches the ball. */
static void t_a6_ctrl_serves_the_ball(void) {
    begin("A6 CTRL serves the ball (read_click, MOUSE.ASM:454-455; MAIN.ASM:5286)");
    Game g;
    game_init(&g, NULL, NULL, DIFFICULTY_EASY, 0);
    game_load_level(&g, 1);
    game_spawn_ball(&g);
    g.state = STATE_READY_TO_PLAY;
    FrameInput fi = idle_input();
    game_update(&g, &fi);
    CHECK(g.state == STATE_READY_TO_PLAY);   /* nothing pressed: still waiting */
    fi.ctrl_held = 1;
    game_update(&g, &fi);
    CHECK(g.state == STATE_PLAYING);
}

#if !defined(_WIN32)   /* setenv/unsetenv are POSIX */
static void t_e10_language_from_the_locale_settings(void) {
    begin("E10/A9 language: LANGUAGE list and LC_ALL are read, not only LANG");
    unsetenv("LC_ALL"); unsetenv("LC_MESSAGES"); unsetenv("LANG");
    setenv("LANGUAGE", "ja:de_DE", 1);
    i18n_init();
    CHECK(i18n_get_language() == LANG_DE);
    unsetenv("LANGUAGE");
    setenv("LANG", "en_US.UTF-8", 1);
    setenv("LC_ALL", "fr_FR.UTF-8", 1);
    i18n_init();
    CHECK(i18n_get_language() == LANG_FR);
    unsetenv("LC_ALL"); unsetenv("LANG");
    i18n_set_language(LANG_EN);
}
#endif

/* ------------------------------------------------------------------------
 * Port extensions: the atoll world, edited copies, the editor's test run.
 * ------------------------------------------------------------------------ */

/* Flood fill from the open bottom of the board through every cell that is
 * not indestructible or a teleporter (breakables open up as they break):
 * each N/M/T brick must be reached. */
static int breakables_reachable(const unsigned char *lv) {
    unsigned char seen[BRICK_COUNT] = { 0 };
    int stack[BRICK_COUNT], top = 0, i;

    for (i = 25 * BRICK_COLS; i < 26 * BRICK_COLS; i++) {
        int t = lv[i] & 0x38;
        if (lv[i] && (t == 0x08 || t == 0x18)) continue;
        seen[i] = 1; stack[top++] = i;
    }
    while (top) {
        int c = stack[--top], r = c / BRICK_COLS, k = c % BRICK_COLS, d;
        const int nb[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
        for (d = 0; d < 4; d++) {
            int rr = r + nb[d][0], kk = k + nb[d][1], n, t;
            if (rr < 0 || rr > 25 || kk < 0 || kk >= BRICK_COLS) continue;
            n = rr * BRICK_COLS + kk;
            t = lv[n] & 0x38;
            if (seen[n] || (lv[n] && (t == 0x08 || t == 0x18))) continue;
            seen[n] = 1; stack[top++] = n;
        }
    }
    for (i = 0; i < BRICK_COUNT; i++) {
        int t = lv[i] & 0x38;
        if (lv[i] && t != 0x08 && t != 0x18 && !seen[i]) return 0;
    }
    return 1;
}

static void t_atoll_world_is_sound(void) {
    begin("atoll: 8 levels, EDITOR.ASM brush bytes only, every breakable reachable");
    static unsigned char buf[LEVEL_FILE_SIZE];
    int L, i, c, b;

    CHECK(level_read_world(WORLD_ATOLL, buf, 0) == 0);
    CHECK(level_count_buffer(buf) == 8);
    for (L = 0; L < 8; L++) {
        const unsigned char *lv = buf + L * BRICK_COUNT;
        int ok_bytes = 1, ok_rows = 1, breakables = 0;
        for (i = 0; i < BRICK_COUNT; i++) {
            int legal = (lv[i] == 0);
            for (b = 0; b < 5; b++)
                for (c = 0; c < 4; c++)
                    if (lv[i] == level_brush_code(b, c)) legal = 1;
            if (!legal) ok_bytes = 0;
            if (lv[i] && (i < 2 * BRICK_COLS || i >= 26 * BRICK_COLS)) ok_rows = 0;
            if (lv[i] && (lv[i] & 0x38) != 0x08 && (lv[i] & 0x38) != 0x18) breakables++;
        }
        CHECK(lv[0] != 0xFF);
        CHECK(ok_bytes);
        CHECK(ok_rows);
        CHECK(breakables >= 20);
        CHECK(breakables_reachable(lv));
    }
    /* Past the last level: 0xFF slots, as in the 1999 files. */
    CHECK(buf[8 * BRICK_COUNT] == 0xFF && buf[LEVEL_FILE_SIZE - 1] == 0xFF);
}

static void t_edited_copy_replaces_world(void) {
    begin("editor: the edited copy of a world is what the game plays; removing it restores the shipped one");
    static unsigned char buf[LEVEL_FILE_SIZE];
    int shipped;
    Game g;

    level_set_user_dir("bb_test_user/");
    CHECK(level_remove_user_world(0) == 0);
    shipped = level_count(0);
    CHECK(shipped == 40);
    CHECK(level_read_world(0, buf, 1) == 0);

    buf[2 * BRICK_COLS] = level_brush_code(1, 2);                 /* level 1 edited */
    memset(buf + shipped * BRICK_COUNT, 0, BRICK_COUNT);          /* level 41 appended */
    buf[shipped * BRICK_COUNT + 3 * BRICK_COLS + 6] = level_brush_code(0, 3);
    CHECK(level_write_user_world(0, buf) == 0);
    CHECK(level_count(0) == shipped + 1);

    game_init(&g, NULL, NULL, DIFFICULTY_EASY, 0);
    g.world = 0;
    game_load_level(&g, 1);
    CHECK(g.current_level.bricks[2 * BRICK_COLS] == level_brush_code(1, 2));
    game_load_level(&g, shipped + 1);
    CHECK(g.bricks[3 * BRICK_COLS + 6].active);
    CHECK(!game_level_complete(&g));

    CHECK(level_remove_user_world(0) == 0);
    CHECK(level_count(0) == shipped);
    level_set_user_dir("data/");
    remove("bb_test_user");
}

static void t_trim_drops_emptied_last_levels(void) {
    begin("editor: an emptied last level turns back into a 0xFF slot");
    static unsigned char buf[LEVEL_FILE_SIZE];
    memset(buf, 0xFF, sizeof(buf));
    memset(buf, 0, 3 * BRICK_COUNT);
    buf[0] = level_brush_code(0, 0);                             /* level 1 only */
    CHECK(level_count_buffer(buf) == 3);
    level_trim_world(buf);
    CHECK(level_count_buffer(buf) == 1);
    memset(buf, 0, BRICK_COUNT);                                 /* all empty */
    level_trim_world(buf);
    CHECK(level_count_buffer(buf) == 1);                         /* one level stays */
}

static void t_editor_test_plays_memory_grid(void) {
    begin("editor test run: game_load_level_bricks plays the grid in memory");
    unsigned char grid[BRICK_COUNT];
    Game g;
    int n = 2 * BRICK_COLS + 6;

    memset(grid, 0, sizeof(grid));
    grid[n] = level_brush_code(0, 3);
    grid[n + BRICK_COLS] = level_brush_code(2, 1);
    game_init(&g, NULL, NULL, DIFFICULTY_MEDIUM, 0);
    g.world = WORLD_ATOLL;
    game_load_level_bricks(&g, 5, grid);
    CHECK(g.level_num == 5);
    CHECK(g.current_level.brick_count == 2);
    CHECK(g.bricks[n].active && g.bricks[n].hp == 1);
    CHECK(g.bricks[n + BRICK_COLS].type == BRICK_INDESTRUCTIBLE);
    CHECK(!game_level_complete(&g));
    brick_hit(&g.bricks[n], 1);
    CHECK(game_level_complete(&g));   /* the indestructible one does not count */
}

int main(void) {
    printf("BrickBlaster — instrumental parity tests\n\n");

    t_ball_lost_line();
    t_wall_bounce_keeps_position();
    t_five_monster_slots();
    t_option_slot_is_exclusive();
    t_instant_option_wipes_both();
    t_night_survives_its_own_pickup();
    t_duel_powerup_belongs_to_its_owner();
    t_duel_hold_fire_gives_it_away();
    t_life_lost_clears_the_board();
    t_one_fire_launches_both_balls();
    t_duel_ends_on_first_player_out();
    t_coop_pools_the_score();
    t_duel_counts_balls_per_player();
    t_bonus_life_steps_by_the_cfg_value();
    t_life_lost_serves_both_players_again();
    t_fire_during_the_explosion_does_not_lose_the_serve();
    t_nbs_life_one_means_no_spare_ball();
    t_failed_level_load_still_resets_the_board();
    t_shipped_cfg_and_usr_are_read();
    t_c1_attract_demo_has_twenty_balls();
    t_c2_computer_snaps_under_ball_2();
    t_c3_extra_ball_waits_speed_delai();
    t_c4_iron_ball_is_teleported();
    t_c5_iron_ball_arms_the_reflet();
    t_c6_no_freeze_after_teleport();
    t_c7_teleporter_does_not_eat_other_bricks();
    t_c9_mini_shot_uses_its_corners();
    t_c9_big_shot_dying_on_the_wall_still_sweeps();
    t_c10_shot_arms_the_reflet();
    t_c11_ship_materialises_at_board_start();
    t_c12_serve_on_held_button();
    t_c13_monster_corner_bounce();
    t_c15_mini_shot_draws_on_a_monster();
    t_c16_full_options_still_consume_the_window();
    t_c17_kill_ball_reaches_the_floor();
    t_c18_one_shot_per_click();
    t_c19_monster_box_is_inclusive();
    t_c20_c14_bonus_life_next_frame_with_banner();
    t_e01_victory_enters_and_saves_the_name();
    t_e01_level_after_the_last_board();
    t_e09_credits_key_in_fade_out_ends_next_picture();
    t_e14_intro_key_in_media_fade_out_ends_credit_b();
    t_e15_victory_flc_is_not_skippable_and_duel_returns();
    t_e20_backspace_erases_the_last_letter();
    t_e06_e03_screen_music();
    t_e04_shade_on_each_transition();
    t_e04_shade_is_32_steps();
    t_a11_menu_table_draws_get_random_3();
    t_a4_mouse_moves_the_paddle_relatively();
    t_a3_player_one_keys_step_like_player_two();
    t_a6_ctrl_serves_the_ball();
#if !defined(_WIN32)
    t_e10_language_from_the_locale_settings();
#endif
#if defined(__linux__)
    t_paths_init_outside_game_folder();
#endif

    t_atoll_world_is_sound();
    t_edited_copy_replaces_world();
    t_trim_drops_emptied_last_levels();
    t_editor_test_plays_memory_grid();

    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
