/* main.c — BrickBlaster raylib port entry point
 *
 * Wires together: window, assets, game state machine, all screens, music.
 *
 * State machine (mirrors MAIN.ASM:60-128  intro: / @@play / @@demo):
 *   STATE_INTRO_ORIGINAL     → Media.gif + credit_b (MAIN.ASM:53-57)
 *   STATE_MENU               → 7-part menu system
 *   STATE_HISCORE            → high scores display and name entry
 *   STATE_CREDITS            → intro.flc + 5 credit GIFs, looped
 *   STATE_READY_TO_PLAY      → ready overlay (ball on paddle, waiting for fire)
 *   STATE_READY_TO_PLAY_AGAIN→ ready overlay after losing a life
 *   STATE_PLAYING            → gameplay
 *   STATE_PAUSED             → pause overlay
 *   STATE_GAME_OVER          → game over, then the table and a new game
 *   STATE_NEW_PLAY           → level advance (handled in main loop)
 *   STATE_FINAL              → victory animation
 *
 * Window: 640x480 (original game canvas).
 *
 * Web build (PLATFORM_WEB / Emscripten):
 *   The main loop body is extracted into UpdateDrawFrame() so that
 *   emscripten_set_main_loop can drive the frame callback.  All state
 *   is file-scope static so UpdateDrawFrame can access it without parameters.
 */
#include "raylib.h"
#include "rlgl.h"
#include "constants.h"
#include "screen_manager.h"
#include "screen_intro_original.h"
#include "screen_menu.h"
#include "screen_hiscore.h"
#include "screen_credits.h"
#include "screen_overlays.h"
#include "screen_final.h"
#include "music_manager.h"
#include "hiscore.h"
#include "game.h"
#include "draw.h"
#include "asm_random.h"  /* 1999 generator — boot init + per-frame tick */
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "assets.h"
#include "audio.h"

#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h>
#endif
#if defined(PLATFORM_ANDROID)
    #include "input_wear.h"
    /* GetAndroidApp() is defined in raylib's rcore_android.c but not in any header (raylib 5.5).
     * Forward-declare it here so we can call it after InitWindow(). */
    struct android_app;
    extern struct android_app *GetAndroidApp(void);
#endif
#if defined(BRICKBLASTER_MOBILE)
    #include "input_tilt.h"
#endif
#if defined(BRICKBLASTER_MOBILE)
    #include "mobile_controls.h"
#endif
#include "input_gamepad.h"
#include "letterbox.h"
#include "i18n.h"
#include "gif_recorder.h"
#include "screen_editor.h"
#include "level.h"
#include "input_frame.h"
#include "settings.h"
#include "paths.h"
#include <stdio.h>

/* -----------------------------------------------------------------------
 * File-scope state — accessible from UpdateDrawFrame() for web builds.
 * On native builds these are still used the same way, just not as locals.
 * ----------------------------------------------------------------------- */
static ScreenState       state;
static Assets            assets;
static AudioState        audio;
static DrawContext       dc;
static Game              game;
static int               game_initialized = 0;

static IntroOriginalAssets  intro_original;
static MenuAssets           menu;
static HiscoreScreenState hiscore_screen;
static CreditsAssets      credits;
static FinalAssets        final_screen;
static EditorState        editor_state;

static MusicManager       music;
static Hiscores           hiscores;
static GameConfig         cfg;             /* P1-ASM-23: Blaster.cfg overrides. */

static int                game_over_timer = 0;
/* Frame counter for the "play again" overlay after losing a life.
 * Counts down from PLAY_AGAIN_FRAMES when STATE_READY_TO_PLAY_AGAIN is
 * first entered; while >0 we render option_text_again, then fall through
 * to the normal ready overlay (MAIN.ASM:4695-4705 shows "play again" then
 * "ready" back-to-back after restart). */
#define PLAY_AGAIN_FRAMES 60
static int                play_again_timer = 0;
static int                prev_ready_state = 0; /* edge-detect entry into _AGAIN */
static FrameInput         fi;  /* polled once per frame, passed to game_update */

/* On native desktop we use custom frame control: PollInputEvents() at the top
 * of the loop, SwapScreenBuffer() at the bottom.  EndDrawing() must NOT be
 * called because it polls+swaps a second time, causing double-click bugs.
 * On web/Android we keep EndDrawing() because the platform loop expects it. */
#if !defined(PLATFORM_WEB) && !defined(PLATFORM_ANDROID)
#define FINISH_DRAWING() rlDrawRenderBatchActive()
#else
#define FINISH_DRAWING() EndDrawing()
#endif

/* Shade_Off / Shade_On (DRAW.ASM:275-356) between screens — see
 * screen_shade_for_transition. Not on Wear OS: a dark screen there trips the
 * ambient-mode sensor and the app freezes (see the intro note in main()). */
#if defined(PLATFORM_ANDROID) && !defined(BRICKBLASTER_MOBILE)
#define SHADE_ENABLED 0
#else
#define SHADE_ENABLED 1
#endif
static ShadeFx shade;


/* Pause cooldown prevents instant unpause from same input that paused. */
#define PAUSE_COOLDOWN_FRAMES 20
static int pause_cooldown = 0;

/* Score that goes into the table: game over and victory alike.
 * Coop pools both players' points (mode 1). */
static int end_of_game_score(void) {
    int sc = game.score;
    if (game.game_mode == 1) sc = game.score + game.score_2;
    return sc;
}

/* In-game editor test run (port extension). While editor_testing is set, the
 * session plays the editor's grid and every way out of it — level cleared,
 * game over, Tab, Esc, pause exit — returns to STATE_EDIT instead of the
 * next level, the hiscore table or the menu. editor_resume tells STATE_EDIT
 * to keep the editor as it was rather than reopen it. */
static int      editor_testing = 0;
static int      editor_resume  = 0;
static GameMode last_mode      = STATE_INTRO_ORIGINAL;

/* -----------------------------------------------------------------------
 * init_game_session — first-entry game initialisation.
 * Shared by the ready-overlay path (normal play: ball waits for fire) and
 * the STATE_PLAYING path (demo: MAIN.ASM:99  "mov game_mode,PLAYING" — the
 * attract mode enters play directly and never shows the ready overlay).
 * ----------------------------------------------------------------------- */
static void init_game_session(void) {
    /* Re-seed rand() (raylib GetRandomValue backend) at game start.  Only
     * cosmetic draws outside the ASM (hiscore background) use it now — all
     * gameplay randomness flows through asm_random, which is deliberately
     * NOT re-seeded here (the 1999 binary never reseeds after boot). */
    srand((unsigned int)(GetTime() * 1000000.0));
    Difficulty diff = (Difficulty)state.difficulte;
    /* game_mode: 0=solo, 1=coop, 2=dual (versus) — MAIN.ASM cfg. */
    int gmode = 0;
    if (state.nbs_player > 1) gmode = state.dual_flag ? 2 : 1;
    game_init(&game, &assets, &audio, diff, gmode);
    game.world = state.world;
    /* Per-world sprite palette. MAIN.ASM:483/491  mov B [file_palette+6],'0'/'1'
     * patches the palette filename, and FILE.ASM:776-791 Read_Palette swaps the
     * sprite sheet's 768-byte palette on every world load. The port's atoll
     * world has no palette of its own and uses sprite0.pal. */
    assets_select_world(&assets, level_world_palette(state.world));
    game.control_p2 = state.control_p2;
    /* P1-ASM-34: inject cfg-derived per-difficulty spawn spacing. */
    game_set_powerup_spacing(&game, cfg.delai_between_option);
    /* F3 P1-ASM-36: inject cfg-derived per-difficulty monster delay. */
    game_set_monster_delai(&game, cfg.monster_delai);
    /* F6-01: inject cfg-derived per-powerup per-difficulty spawn freqs.
     * ASM cite: FILE.ASM:965-973 overwrites struc_options option_easy/
     * medium/hard at cfg load — random_options (MAIN.ASM:5493-5504)
     * then reads the updated values. */
    game_set_powerup_freq(&game, cfg.freq_option);
    /* F2: inject cfg-derived per-difficulty speed-ramp divisor.
     * ASM cite: FILE.ASM:1001-1005 overwrites change_speed_level_easy/
     * medium/hard at cfg load; Blaster.cfg:45 ships (2,3,3), NOT the
     * compiled-in 3/4/4 — without this the port played the 1999 build's
     * defaults and 60/120 cells of the per-level speed table diverged. */
    game_set_change_speed(&game, cfg.change_speed_level);
    /* Read_File_Config (FILE.ASM:936-1005) also overwrites nbs_ball_start
     * (Nbs_Life minus one, FILE.ASM:950-951), speed_delai, speed_start_* and
     * bonus_extra_life. The shipped Blaster.cfg carries exactly the compiled
     * defaults, so this changed nothing until someone edited the file — at
     * which point the port silently ignored them. */
    game_set_cfg_scalars(&game, cfg.nbs_ball_start, cfg.speed_delai,
                         cfg.speed_start, cfg.bonus_extra_life);
    /* FILE.ASM:944-946  mov mouse_speed,edx — read by control_mouse_speed
     * (MOUSE.ASM:342-363) on every relative mouse move. */
    game_set_mouse_speed(&game, cfg.mouse_speed);
    /* Demo mode: transfer flag so game AI drives the paddle */
    if (state.demo_flag) game.demo_active = 1;
    /* MAIN.ASM:110-116  2 players with control_2 == COMPUTER: computer_flag.
     * game.c then drives cursor_2 exactly as demo_move_x_player_2 does. */
    if (!state.demo_flag && state.nbs_player > 1 && state.control_p2 == 0)
        game.computer_p2 = 1;
    /* Dev test mode: load test level with all brick types */
    if (state.dev_test) {
        game.dev_test = 1;
        game.dev_powerup_cycle = 0;
        game.lives = BALL_MAX;
        state.dev_test = 0;  /* consumed */
    }
    /* Demo starts on a RANDOM level — MAIN.ASM:1014-1019 (start_new_game,
     * demo branch):
     *   mov eax,level_number / dec eax / call get_random / inc eax
     *   mov current_level,eax
     * get_random(N) returns 0..N INCLUSIVE (MAIN.ASM:5103-5127: masks then
     * rejects while eax > N), so dec/get_random/inc yields a level in
     * 1..level_number (1..40). Normal play starts on Start_Level. */
    {
        /* MAIN.ASM:1001-1002  mov eax,start_level / mov current_level,eax —
         * Start_Level from Blaster.cfg (FILE.ASM:953-955), 1 by default.
         * Clamped to the world's levels: the ASM does not check it. */
        int start_level = cfg.start_level;
        {
            int n = level_count(game.world);
            if (start_level < 1) start_level = 1;
            if (n > 0 && start_level > n) start_level = n;
        }
        if (state.demo_flag) {
            int n = level_count(game.world);
            if (n > 0) start_level = asm_get_random(n - 1) + 1;
        }
        game_load_level(&game, start_level);
    }
    game_spawn_ball(&game);
    /* MAIN.ASM:99-101  demo entry: mov game_mode,PLAYING — skip the
     * ready wait entirely. The ball launch itself (fixed velocity
     * MAIN.ASM:2762-2764  sens_x=+3, sens_y=-4) is handled in game.c. */
    if (state.demo_flag) game.state = STATE_PLAYING;
    game_initialized = 1;
}

/* Editor TEST: a solo session on the grid being edited, at its own level
 * number so the speed ramp and background match the campaign. */
static void start_editor_test(void) {
    editor_state.test_requested = 0;
    state.world      = editor_state.world;
    state.nbs_player = 1;
    state.dual_flag  = 0;
    state.demo_flag  = 0;
    if (state.difficulte != 1 && state.difficulte != 2 && state.difficulte != 4)
        state.difficulte = 2;
    init_game_session();
    game_load_level_bricks(&game, editor_state.level_num, editor_grid(&editor_state));
    game_spawn_ball(&game);
    game.state       = STATE_READY_TO_PLAY;
    state.game_mode  = STATE_READY_TO_PLAY;
    play_again_timer = 0;
    editor_testing   = 1;
}

static void end_editor_test(const char *message) {
    editor_testing   = 0;
    editor_resume    = 1;
    game_initialized = 0;
    game.state       = STATE_EDIT;
    state.game_mode  = STATE_EDIT;
    editor_state.need_release = 1;
    if (message) editor_show_message(&editor_state, message);
    input_wait_click_release();
}

/* Small reminder in the left margin (raylib font, port addition). */
static void draw_side_hint(const char *text) {
    int w = MeasureText(text, 10);
    DrawRectangle(4, 4, w + 8, 16, (Color){ 0, 0, 0, 170 });
    DrawText(text, 8, 7, 10, (Color){ 250, 220, 90, 255 });
}

/* -----------------------------------------------------------------------
 * UpdateDrawFrame — one iteration of the main loop.
 * Called each frame by emscripten_set_main_loop (web) or the while loop (native).
 * ----------------------------------------------------------------------- */
static int prev_screen_w = 0, prev_screen_h = 0;

static void UpdateDrawFrame(void) {

    /* DO NOT REMOVE — this call looks dead but is load-bearing for 1999
     * parity.  DRAW.ASM:110 (wait_synchro) executes `call calc_random` once
     * per frame, on EVERY frame of EVERY screen (menu, intro, game...), so
     * the 1999 generator advances continuously between draws.  Which value
     * the next get_random call sees therefore depends on HOW MANY FRAMES
     * elapsed, not just on how many draws were made.  Removing this "unused"
     * tick would freeze the stream between draws and desynchronise every
     * random event from the 1999 binary. */
    asm_calc_random();

#if defined(PLATFORM_WEB)
    /* The IndexedDB copy of the edited worlds arrives asynchronously after
     * start-up (see main): forget any level count read before it did. */
    {
        static int persist_ready = 0;
        if (!persist_ready && EM_ASM_INT({ return Module.bbPersistReady | 0; })) {
            persist_ready = 1;
            level_count_invalidate();
        }
    }
#endif

    /* Web: no PollInputEvents() here — it runs at the END of the frame, see
     * SwapScreenBuffer() below. Polling at the top destroyed every input edge
     * on the browser: JS delivers events BETWEEN frames, so the callback sets
     * currentButtonState, then a top-of-frame poll copies previous = current
     * before the game ever reads it. IsMouseButtonPressed / IsKeyPressed /
     * GetMouseDelta were dead 100% of the time — the web build was unplayable
     * with a mouse or keyboard since the very first commit, while touch kept
     * working because input_frame.c does its own edge detection.
     * Native desktop is unaffected: glfwPollEvents() pumps events during the
     * poll, i.e. after the copy. */

#if defined(BRICKBLASTER_MOBILE)
    /* Foldable cover screen or unexpected portrait layout — pause everything
     * and show an "unfold" message. Resumes automatically when unfolded. */
    if (is_screen_too_small()) {
        BeginDrawing();
        draw_unfold_screen();
        FINISH_DRAWING();
        return;
    }

    /* Detect rotation / fold / unfold: screen dimensions changed.
     * Fully reinitialise canvas and blur render textures + GL viewport
     * so the game renders correctly at the new screen size. */
    {
        int cur_w = GetScreenWidth();
        int cur_h = GetScreenHeight();
        if (prev_screen_w != 0 && prev_screen_h != 0 &&
            (cur_w != prev_screen_w || cur_h != prev_screen_h)) {
            /* Screen size changed — pause if playing */
            if (state.game_mode == STATE_PLAYING) {
                game.state      = STATE_PAUSED;
                state.game_mode = STATE_PAUSED;
                pause_cooldown  = PAUSE_COOLDOWN_FRAMES;
            }
            /* Recreate all render textures (canvas + blur) from scratch.
             * This resets GPU state as if it were the first init. */
            draw_reinit_textures(&dc);
            /* Force GL viewport to match the new screen dimensions.
             * BeginDrawing() uses cached values that may be stale. */
            rlViewport(0, 0, cur_w, cur_h);
            SetWindowSize(cur_w, cur_h);
        }
        prev_screen_w = cur_w;
        prev_screen_h = cur_h;
    }

    /* Update touch button state before any input reading. */
    mobile_controls_update();
#endif

    /* Sync audio enable flags from screen state every frame */
    audio.sfx_volume = state.sfx_volume;
    static int prev_music_volume = -1;
    if (state.music_volume != prev_music_volume) {
        music_manager_set_volume(&music, state.music_volume);
        prev_music_volume = state.music_volume;
    }
#if defined(PLATFORM_WEB) || defined(PLATFORM_ANDROID)
    /* The web page and the Android process are closed without running the
     * exit code below main loop, so Write_Config_User (MAIN.ASM:1372, at
     * exit) never happens there. Save the volumes once they have stopped
     * changing for half a second instead. */
    {
        static int saved_m = -2, saved_s = -2, last_m, last_s, settle = 0;
        if (saved_m == -2) {
            saved_m = last_m = state.music_volume;
            saved_s = last_s = state.sfx_volume;
        }
        if (state.music_volume != last_m || state.sfx_volume != last_s) {
            last_m = state.music_volume;   /* still moving: restart the wait */
            last_s = state.sfx_volume;
            settle = 0;
        } else if (last_m != saved_m || last_s != saved_s) {
            if (++settle >= 30) {
                if (settings_save_usr(state.music_volume, state.sfx_volume,
                                      paths_save("blaster.usr")))
                    paths_flush();
                saved_m = last_m;
                saved_s = last_s;
                settle = 0;
            }
        }
    }
#endif

    /* A Shade_Off / Shade_On step: the 1999 game runs nothing but the vsync
     * while the palette fades (DRAW.ASM:286-312, 338-353), so the last
     * picture stays frozen and no input is read. The music keeps playing,
     * and calc_random has already ticked above (wait_synchro). */
    int shade_frozen = shade_step(&shade);

    /* Update music based on current state (BEFORE music_manager_update).
     * Not during a Shade_Off: the next screen loads its module after it
     * (_Display_score: Shade_Off HISCORE.ASM:94/114, Load_Music 183), so the
     * old one plays on over the fade. */
    if (shade.phase != 1) screen_update_music(&state, &music);

    /* Update streaming music */
    music_manager_update(&music);

    if (shade_frozen) {
        dc.shade_level = shade.level;
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();
        goto frame_end;
    }
    dc.shade_level = shade.level;
    dc.night_on    = 0;   /* draw_frame_to_canvas sets it on game screens */

#if !defined(PLATFORM_WEB) && !defined(PLATFORM_ANDROID) && !defined(UWP_BUILD)
    /* Relative mouse (A4): during play the cursor is captured, so the
     * motion counters keep running at the screen edges as INT 33h AX=0Bh
     * did (MOUSE.ASM:229-233). Released on every other screen (menus,
     * pause, scores) and during the attract demo, which nobody is playing,
     * so the mouse can leave the window. */
    {
        static int captured = 0;
        int want = !state.demo_flag &&
                   (state.game_mode == STATE_PLAYING ||
                    state.game_mode == STATE_READY_TO_PLAY ||
                    state.game_mode == STATE_READY_TO_PLAY_AGAIN);
        if (want != captured) {
            if (want) DisableCursor(); else EnableCursor();
            captured = want;
        }
    }
#endif

    /* Poll all input sources into a single platform-agnostic struct.
     * Must be called exactly once per frame, before game_update().
     * in_game flag: mouse clicks are only treated as fire during gameplay.
     * During menus, mouse input is handled via fi.click_pressed. */
    {
        int in_game = (state.game_mode == STATE_PLAYING ||
                       state.game_mode == STATE_PAUSED ||
                       state.game_mode == STATE_READY_TO_PLAY ||
                       state.game_mode == STATE_READY_TO_PLAY_AGAIN);
        /* P2 on the keyboard shares A/D with P1's aliases — see
         * frame_input_poll. control_p2 == 1 is the keyboard mode
         * (input_frame.c frame_input_poll_p2). */
        const int p2_keyboard = (state.nbs_player > 1 && state.control_p2 == 1);
        frame_input_poll(&fi, state.drag_enabled, state.tilt_enabled,
                         state.button_speed, state.tilt_speed,
                         0, in_game, p2_keyboard);

        /* Poll P2 input when multiplayer active. */
        if (state.nbs_player > 1) {
            frame_input_poll_p2(&fi, state.control_p2);
            /* Computer-controlled P2 (control_p2 == 0) is driven inside
             * game_update from game.computer_p2 — MAIN.ASM:5148-5166
             * demo_move_x_player_2, 3289-3290, 2118-2129. */
        }
        /* Pause: P key, gamepad Start, or the on-screen touch button
         * (hit-tested inside frame_input_poll when the touch UI is active —
         * see PAUSE_BTN_* / input_touch_ui_active in input_frame.h). */
    }

    /* -----------------------------------------------------------
     * STATE_NEW_PLAY: level advance — handled before draw dispatch
     * MAIN.ASM:4906-4927  new_play: inc current_level; call load_level
     * ----------------------------------------------------------- */
    /* F12 toggles GIF recording (global) */
    if (IsKeyPressed(KEY_F12)) gif_recorder_toggle();

    /* A world (.lv0/.lv1/.lv3, 31,200 bytes) or a level (.lvl, 390 bytes —
     * the standalone editor's formats) dropped on the window opens in the
     * editor. Ignored mid-game so a stray drop cannot end a session. */
    if (IsFileDropped()) {
        FilePathList dropped = LoadDroppedFiles();
        if (dropped.count > 0 &&
            (state.game_mode == STATE_MENU || state.game_mode == STATE_EDIT)) {
            editor_import_file(&editor_state, dropped.paths[0]);
            if (state.game_mode != STATE_EDIT) editor_resume = 1;
            state.game_mode = STATE_EDIT;
        }
        UnloadDroppedFiles(dropped);
    }

    /* Editor test run: clearing the level returns to the editor instead of
     * loading the next one. */
    if (state.game_mode == STATE_NEW_PLAY && game_initialized && editor_testing)
        end_editor_test(i18n(STR_OPT_ED_CLEARED));

    if (state.game_mode == STATE_NEW_PLAY && game_initialized) {
        int victory = 0;
        /* MAIN.ASM:912-929  next_level:
         *   inc current_level / mov eax,current_level
         *   cmp eax,level_number / jbe _next_level
         *   ...  call display_score_from_final     ; past the last level
         * level_number is the PLAYABLE count from search_level_number
         * (MAIN.ASM:5025-5041, stops at the first 0xFF block) — 40 per
         * world, NOT the 80-slot file capacity. */
        game.level_num = level_next(game.level_num, level_count(game.world),
                                    state.demo_flag, &victory);
        if (victory) {
            /* MAIN.ASM:920-932  next_level, past the last level:
             *   cmp game_mode,EDIT / je @@ok
             *   cmp computer_flag,On / je @@cont
             *   cmp demo_flag,On / je @@ok
             * @@cont: call display_score_from_final    ; victory
             * @@ok:   mov current_level,1              ; demo wraps to level 1
             * The demo never triggers the victory sequence — it loops. */
            /* level_next keeps the last level: level_txt still holds it
             * (display_level, FONTE.ASM:117-133, only runs when a level is
             * loaded), and detect_new_score stores that (HISCORE.ASM:268-269). */
            state.game_mode = STATE_FINAL;
        }
        if (state.game_mode != STATE_FINAL) {
            game_load_level(&game, game.level_num);
            game_spawn_ball(&game);
            /* MAIN.ASM:961-967  _next_level:
             *   cmp demo_flag,On / je @@cont     ; skips...
             * @@ok: mov game_mode,READY_TO_PLAY  ; ...this
             * @@cont: jmp start_game
             * — the demo NEVER re-enters READY_TO_PLAY between levels; then
             * Init_First_Ball (MAIN.ASM:2750-2751 cmp demo_flag,On / je @@demo,
             * @@demo at 2761-2771) launches the ball(s) at fixed velocity and
             * game_mode stays PLAYING. game_spawn_ball() already performs the
             * @@demo launch when demo_active; without this branch the demo
             * froze in READY (game_update returns early and the AI never
             * presses fire). */
            if (state.demo_flag) {
                game.state      = STATE_PLAYING;
                state.game_mode = STATE_PLAYING;
            } else {
                game.state      = STATE_READY_TO_PLAY;
                state.game_mode = STATE_READY_TO_PLAY;
            }
        }
    }

    /* State machine */
    switch (state.game_mode) {

    /* ---------------------------------------------------------------
     * STATE_INTRO_ORIGINAL: Media.gif then credit_b.gif
     * MAIN.ASM:53-57 display_intro_2 / display_intro
     * --------------------------------------------------------------- */
    case STATE_INTRO_ORIGINAL:
        intro_original_assets_load(&intro_original);
        intro_original_update(&state, &intro_original, &fi);
        BeginTextureMode(dc.canvas);
        intro_original_draw(&intro_original);
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();
        break;

    /* ---------------------------------------------------------------
     * STATE_TITLE: Skip directly to menu (title screen removed)
     * --------------------------------------------------------------- */
    case STATE_TITLE:
        state.current_menu = 1;
        state.game_mode = STATE_MENU;
        break;

    /* ---------------------------------------------------------------
     * STATE_MENU: 7-part menu system
     * MAIN.ASM:221-444
     * --------------------------------------------------------------- */
    case STATE_MENU:
        game_initialized = 0;   /* reset on return to menu */
        /* P1-ASM-18: clear demo_flag whenever we leave the play flow back
         * to the menu — otherwise a demo that ended on game-over would
         * leak the flag into a subsequent real play session. */
        state.demo_flag  = 0;
        prev_ready_state = 0;   /* reset play-again edge detector */
        play_again_timer = 0;
        menu_handle_input(&state, &menu, &audio, &fi);
        BeginTextureMode(dc.canvas);
        menu_draw(&state, &menu);
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();
        break;

    /* ---------------------------------------------------------------
     * STATE_HISCORE: High score display and name entry
     * HISCORE.ASM:178-212, 278-344
     * --------------------------------------------------------------- */
    case STATE_HISCORE:
        hiscore_screen_update(&state, &hiscore_screen, &hiscores, &fi);
        BeginTextureMode(dc.canvas);
        ClearBackground(BLACK);
        hiscore_screen_draw(&hiscore_screen, &hiscores, state.hiscore_mode);
#if defined(BRICKBLASTER_MOBILE)
        if (hiscore_screen.name_entry_active) mobile_controls_draw("OK", 1);
#endif
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();
        break;

    /* ---------------------------------------------------------------
     * STATE_CREDITS: Credits slideshow
     * MAIN.ASM:139-203
     * --------------------------------------------------------------- */
    case STATE_CREDITS:
        credits_update(&state, &credits, &fi);
        BeginTextureMode(dc.canvas);
        credits_draw(&credits);
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();
        break;

    /* ---------------------------------------------------------------
     * STATE_EDIT: Level editor (EDITOR.ASM)
     * --------------------------------------------------------------- */
    case STATE_EDIT:
        /* Entering from the menu or the pause screen opens the requested
         * world/level; coming back from a test run (or an import) resumes. */
        if (last_mode != STATE_EDIT) {
            if (editor_resume) editor_resume = 0;
            else editor_open(&editor_state, state.edit_world, state.edit_level);
        }
        editor_update(&state, &editor_state, &fi);
        /* This frame still shows the editor; the test starts next frame. */
        if (editor_state.test_requested) start_editor_test();
        BeginTextureMode(dc.canvas);
        editor_draw(&editor_state, &dc);
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();
        break;

    /* ---------------------------------------------------------------
     * STATE_FINAL: Victory animation
     * FILE.ASM:118-183
     * --------------------------------------------------------------- */
    case STATE_FINAL:
        final_assets_load(&final_screen);   /* lazy: loads 385 frames on first entry */
        final_update(&state, &final_screen, &fi, &hiscore_screen, &hiscores,
                     end_of_game_score(), game.level_num);
        /* Into the 640x480 canvas like every other screen, so the FLC and
         * the text are scaled and letterboxed with the window. */
        BeginTextureMode(dc.canvas);
        ClearBackground(BLACK);
        final_draw(&final_screen);
        /* After the FLC: final_text (solo/coop) until a click — there is
         * no timeout (HISCORE.ASM:52-53 wait_click with ecx = -1). */
        final_draw_modal(&final_screen, &state, &game);
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();
        if (state.game_mode == STATE_HISCORE) input_wait_click_release();
        break;

    /* ---------------------------------------------------------------
     * STATE_READY_TO_PLAY / STATE_READY_TO_PLAY_AGAIN
     * Ball sits on paddle; player fires with SPACE or mouse button.
     * MAIN.ASM:1081  call detect_start_game
     * MAIN.ASM:1261, 2757
     * --------------------------------------------------------------- */
    case STATE_READY_TO_PLAY:
    case STATE_READY_TO_PLAY_AGAIN:
        /* ESC leaves the game for the main menu, as in 1999: the game loop
         * tests it on every frame, "ready ?" included (MAIN.ASM:1138-1139
         * `cmp B [ebp+all],escape / je @@exit`, then `ret` at 1183-1192).
         * Checked before spawn/draw so a stray press doesn't initialise a
         * game that the user immediately abandons. */
        if (editor_testing && (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_TAB))) {
            end_editor_test(NULL);
            break;
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            state.game_mode    = STATE_MENU;
            state.current_menu = 1;
            game.state         = STATE_MENU;
            game_initialized   = 0;
            break;
        }
        /* P1-ASM-17: MAIN.ASM:4695-4705 fires option_text_again then
         * option_text_ready back-to-back on respawn. Start the timer when
         * we transition into _AGAIN (prev_ready_state tracks the previous
         * game.state across all frames; see the update below). */
        if (state.game_mode == STATE_READY_TO_PLAY_AGAIN &&
            prev_ready_state != STATE_READY_TO_PLAY_AGAIN) {
            play_again_timer = PLAY_AGAIN_FRAMES;
        }
        /* Initialize game on first entry from menu */
        if (!game_initialized) init_game_session();

        /* Pause from the ready overlay (P / gamepad Start / on-screen touch
         * button). game.state is deliberately NOT touched — it stays
         * READY_TO_PLAY(_AGAIN), so resuming returns to the ready wait
         * instead of force-launching the ball. This is the touch player's
         * only route to the pause overlay's EXIT before launching. */
        if (fi.pause_pressed) {
            state.game_mode = STATE_PAUSED;
            pause_cooldown  = PAUSE_COOLDOWN_FRAMES;
            break;
        }

        game_update(&game, &fi);
        /* Sync: fire transitions game to STATE_PLAYING */
        state.game_mode = game.state;

        draw_frame_to_canvas(&dc, &game);
        BeginTextureMode(dc.canvas);
        if (play_again_timer > 0) {
            draw_play_again_screen(&state);
            play_again_timer--;
        } else {
            draw_ready_screen(&state);
        }
        if (editor_testing) draw_side_hint(i18n(STR_ED_TEST_HINT));
#if defined(BRICKBLASTER_MOBILE)
        mobile_controls_draw("FIRE", 1);
#endif
        draw_touch_pause_button();   /* no-op unless touch UI active */
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();
        break;

    /* ---------------------------------------------------------------
     * STATE_PLAYING: Main gameplay
     * MAIN.ASM:1061-1175
     * --------------------------------------------------------------- */
    case STATE_PLAYING: {
        /* Demo entry lands here DIRECTLY from the menu without passing
         * through the ready overlay (MAIN.ASM:99  mov game_mode,PLAYING) —
         * initialise the session on demand. */
        if (!game_initialized) init_game_session();

        /* Port: Esc/Tab end an editor test run (back to the editor). */
        if (editor_testing && (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_ESCAPE))) {
            end_editor_test(NULL);
            break;
        }

        /* ESC: straight back to the menu (MAIN.ASM:1138-1139, 1183-1192),
         * demo included. */
        if (IsKeyPressed(KEY_ESCAPE)) {
            state.game_mode    = STATE_MENU;
            state.current_menu = 1;
            game.state         = STATE_MENU;
            game_initialized   = 0;
            break;
        }

        /* Pause: P key, gamepad Start, or pause button. */
        if (fi.pause_pressed) {
            game.state      = STATE_PAUSED;
            state.game_mode = STATE_PAUSED;
            pause_cooldown  = PAUSE_COOLDOWN_FRAMES;
            break;
        }

        game_update(&game, &fi);
        /* Sync game state -> screen state */
        state.game_mode = game.state;

        draw_frame_to_canvas(&dc, &game);
        BeginTextureMode(dc.canvas);
        /* MAIN.ASM:6997 prints option_text_demo as a one-shot blit; the next
         * print (the pickup banner, MAIN.ASM:6274-6290) simply replaces it on
         * screen. The port redraws the demo banner every frame at the same
         * panel_info slot, and font_draw_string leaves spaces untouched, so the
         * two 18-char strings interleave instead of one replacing the other
         * ("large ship" over "demo" rendered as LARDEMBHIP). Let the pickup
         * banner win for its lifetime, as the last print does in the ASM. */
        if (state.demo_flag && game.pickup_text_timer <= 0) draw_demo_overlay();
        if (editor_testing) draw_side_hint(i18n(STR_ED_TEST_HINT));
#if defined(BRICKBLASTER_MOBILE)
        /* Fire enabled only when ball is on paddle or gun is active */
        mobile_controls_draw("FIRE",
            game.paddle.has_gun ||
            game.state == STATE_READY_TO_PLAY ||
            game.state == STATE_READY_TO_PLAY_AGAIN);
        /* Hint text removed — control mode help is in pause menu */
#endif
        /* On-screen pause button: touch players have no P/ESC — without it
         * pause (and thus exit) is unreachable until game over. Hidden in
         * attract mode (any tap should exit the demo, not pause it). */
        if (!state.demo_flag) draw_touch_pause_button();
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();
        break;
    }

    /* ---------------------------------------------------------------
     * STATE_PAUSED: Pause overlay
     * MAIN.ASM:1257-1276
     * --------------------------------------------------------------- */
    case STATE_PAUSED: {
        /* The frozen game under the pause keeps its night palette: a quit to
         * the menu from here starts Shade_Off from copy 16 (DRAW.ASM:282-285)
         * even on the frames that break out before draw_frame_to_canvas. */
        dc.night_on = game.night_active ? 1 : 0;
        /* Cooldown: ignore all unpause input for the first N frames after pausing.
         * Prevents the same tap that triggered pause from immediately unpausing. */
        /* Handle music/sfx toggle + resume/exit button taps every frame.
         * Returns 0=nothing, 1=resume tapped, 2=audio-toggle tap consumed. */
        int resume_pressed = pause_handle_input(&state, &fi);
        /* In a test run, EXIT goes back to the editor, not the menu. */
        if (editor_testing && state.game_mode == STATE_MENU) {
            end_editor_test(NULL);
            break;
        }
        /* EXIT may have changed state to STATE_MENU — don't override it */
        if (state.game_mode != STATE_PAUSED) break;

        /* Port: Esc/Tab end a test run; E opens this level in the editor
         * (the session is abandoned, like EXIT). */
        if (editor_testing && (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_TAB) ||
                               IsKeyPressed(KEY_E))) {
            end_editor_test(NULL);
            break;
        }
        if (!state.demo_flag && IsKeyPressed(KEY_E) &&
            editor_world_valid(game.world)) {
            state.edit_world = game.world;
            state.edit_level = game.level_num;
            state.game_mode  = STATE_EDIT;
            game.state       = STATE_EDIT;
            game_initialized = 0;
            break;
        }

        /* ESC from a paused game exits to the main menu. Port addition,
         * kept on purpose (David feedback, 2026-04-21): in 1999 any key,
         * ESC included, only resumes (MAIN.ASM:1265-1272). Listed in the
         * README GPL §5 notice. Checked before the generic "any key
         * resumes" block so ESC gets the priority interpretation. */
        if (IsKeyPressed(KEY_ESCAPE)) {
            state.game_mode    = STATE_MENU;
            state.current_menu = 1;
            game.state         = STATE_MENU;
            break;
        }

        /* MAIN.ASM:1265-1272  @@wait: `cmp B [ebp+all],Off / jne @@ok` — ANY
         * key leaves the pause. M and S used to be swallowed here because the
         * pause screen carried an audio panel; 0.2.0 removed that panel (it
         * never existed in 1999), so swallowing them only made two keys
         * mysteriously fail to resume. */

        if (pause_cooldown > 0) {
            pause_cooldown--;
        } else if (resume_pressed == 1 ||
                   (resume_pressed == 0 &&
                    (GetKeyPressed() != 0 ||
                     fi.click_pressed ||
                     fi.pause_pressed ||
                     gamepad_confirm() || gamepad_back()))
        ) {
            /* MAIN.ASM:1265-1271 @@wait: resume on ANY key (`cmp B [ebp+all],Off`)
             * OR on mouse click (`call read_click`).
             * Resume to whatever the game was doing when paused: PLAYING
             * normally, but READY_TO_PLAY(_AGAIN) when paused from the ready
             * overlay (game.state was left untouched there). */
            if (game.state == STATE_PAUSED) game.state = STATE_PLAYING;
            state.game_mode = game.state;
        }
        draw_frame_to_canvas(&dc, &game);   /* frozen game underneath */
        BeginTextureMode(dc.canvas);
        draw_pause_screen(&state);
        if (editor_testing)
            draw_side_hint(i18n(STR_ED_TEST_HINT));
        else if (!state.demo_flag && editor_world_valid(game.world))
            draw_side_hint(i18n(STR_ED_PAUSE_HINT));
#if defined(BRICKBLASTER_MOBILE)
        mobile_controls_draw("FIRE", 1);
#endif
        draw_touch_pause_button();   /* stays put — tapping it resumes */
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();
        break;
    }

    /* ---------------------------------------------------------------
     * STATE_GAME_OVER: Game over overlay
     * MAIN.ASM:4666-4695
     * --------------------------------------------------------------- */
    case STATE_GAME_OVER:
        /* No ESC shortcut here: in 1999 the game over runs display_score
         * at once (MAIN.ASM:4678-4689), so the score table and the name
         * entry always come first. ESC is just a key that skips the wait
         * below; the record is no longer lost. */
        /* Port: ESC ends an editor test run straight back to the editor. */
        if (editor_testing && IsKeyPressed(KEY_ESCAPE)) {
            game_over_timer = 0;
            end_editor_test(i18n(STR_OPT_GAME_OVER));
            break;
        }
        game_over_timer++;
        /* Duel: HISCORE.ASM:128-130  remove_wall / draw_sprites /
         * refresh_sprites — the bricks are wiped before final_dual. */
        dc.hide_bricks = (game.game_mode == 2);
        draw_frame_to_canvas(&dc, &game);   /* frozen game underneath */
        dc.hide_bricks = 0;
        BeginTextureMode(dc.canvas);
        {
            /* HISCORE.ASM:133-140  Display_score @@exit (dual):
             *   mov eax,' eno'                          ; "one "
             *   cmp player_2.player_nbs_ball,-1
             *   je @@ok
             *   mov eax,' owt'                          ; "two "
             * @@ok: mov D winner,eax
             * The original tests ONLY P2's counter: P1 wins iff P2 hit -1,
             * otherwise P2 wins. There is NO draw case — elimination is
             * asymmetric (once one player triggers game over, the other's
             * counter stops decrementing), so exactly one survivor exists. */
            if (game.game_mode == 2) {
                /* MAIN.ASM:4680-4682 prints option_text_over first, then
                 * HISCORE.ASM:106-141  Display_score with dual_flag On: the
                 * final_dual panel with the winner label patched in — this is
                 * the duel result screen, not an overlay banner. */
                draw_game_over_screen(&state, &game_over_timer,
                                      game.game_mode, -1);
                final_draw_dual_gameover(&game);
            } else {
                draw_game_over_screen(&state, &game_over_timer,
                                      game.game_mode, -1);
            }
        }
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        draw_canvas_to_screen(&dc, &game);
        FINISH_DRAWING();

        /* P1-ASM-33: ASM display_score is an interactive loop (wait_synchro
         * + read_click). Replace the fixed 180-frame wait with "min 30
         * frames, then skip on any input" — matches ASM semantics while
         * still giving the user a beat to register the overlay. */
        {
            int can_skip = (game_over_timer >= 30) &&
                           (GetKeyPressed() != 0 || fi.click_pressed ||
                            gamepad_confirm() || gamepad_back());
            /* Duel: HISCORE.ASM:149-150  mov ecx,-1 / call wait_click — the
             * panel stays until a click or a key, it never closes alone. */
            int timed_out = (game.game_mode != 2) &&
                            game_over_timer >= GAME_OVER_DELAY_FRAMES;
            if (!(can_skip || timed_out)) break;
        }
        /* A lost test run goes back to the editor, never to the hiscores. */
        if (editor_testing) {
            game_over_timer = 0;
            end_editor_test(i18n(STR_OPT_GAME_OVER));
            break;
        }
        {
            game_over_timer  = 0;
            game_initialized = 0;
            /* HISCORE.ASM:108-110  Display_score: cmp dual_flag,On / je @@exit
             * — no table for a duel. Then MAIN.ASM:4689 NEW_PLAY →
             * @@play_again (MAIN.ASM:1092-1093, 1194-1211): a NEW DUEL with
             * the same settings, not the menu. */
            if (game.game_mode == 2) {
                state.game_mode = STATE_READY_TO_PLAY;
                input_wait_click_release();
                break;
            }
            /* HISCORE.ASM:216-274  detect_new_score -- check if score qualifies */
            int hs_mode = (state.nbs_player > 1) ? 1 : 0;
            int hs_score = end_of_game_score();
            /* MAIN.ASM:4689  mov game_mode,NEW_PLAY — after the table the
             * original starts a FRESH game, it does not return to the menu. */
            hiscore_screen_open_after_game(&state, &hiscore_screen, &hiscores,
                                           hs_mode, hs_score, game.level_num, 1);
            /* Drain any key still held from the game-over skip press —
             * without this, ENTER stays HELD into the hiscore screen and
             * IsKeyPressed(KEY_ENTER) only fires on the next release+press,
             * making the confirm button look broken. */
            input_wait_click_release();
        }
        break;

    /* ---------------------------------------------------------------
     * STATE_NEW_PLAY: handled before switch (level advance)
     * --------------------------------------------------------------- */
    case STATE_NEW_PLAY:
        /* Handled above */
        break;

    /* ---------------------------------------------------------------
     * Unknown state
     * --------------------------------------------------------------- */
    default:
        TraceLog(LOG_ERROR, "Unknown game state: %d", state.game_mode);
        state.game_mode = STATE_MENU;
        break;
    }

    /* Entering a screen. */
    {
        static int prev_mode = -1;
        /* iff_restart of the screen being entered, held back until its
         * fades allow it: 1 = after the Shade_On (get_menu plays it after
         * Shade_On, MAIN.ASM:258-260), 2 = after the Shade_Off (@@play_again,
         * MAIN.ASM:1207, after Display_score's Shade_Off, HISCORE.ASM:120). */
        static int restart_sfx = 0;
        if (shade.phase == 2) {
            shade_end_live_frame(&shade);   /* the dark live frame: Shade_On next */
        } else if (SHADE_ENABLED && shade.phase == 0 &&
                   (int)state.game_mode != prev_mode) {
            shade_start(&shade,
                        screen_shade_for_transition(prev_mode, (int)state.game_mode),
                        dc.night_on);
        }
        if ((int)state.game_mode != prev_mode) {
            if (state.game_mode == STATE_HISCORE) {
                if (prev_mode == STATE_MENU)
                    /* Display_score_from_menu -> Load_Picture_HiScore
                     * (HISCORE.ASM:96, FILE.ASM:437-439). */
                    hiscore_screen_open_from_menu(&hiscore_screen, state.world);
                else
                    /* After a game: true_background_buffer, the board's own
                     * background (HISCORE.ASM:189-192). */
                    hiscore_screen_set_level_background(&hiscore_screen,
                                                        game.world, game.level_num);
            }
            if (state.game_mode == STATE_MENU) {
                /* Every way back to the menu goes through intro → get_menu
                 * (MAIN.ASM:60-67, 221-262): the main menu (current_menu = 1),
                 * the cursor back at (260,200), and iff_restart (MAIN.ASM:260). */
                state.current_menu = 1;
                menu_enter(&menu);
                restart_sfx = 1;
            } else if (state.game_mode == STATE_READY_TO_PLAY &&
                       (prev_mode == STATE_HISCORE || prev_mode == STATE_GAME_OVER)) {
                /* @@play_again, the new game after a game over
                 * (MAIN.ASM:1206-1207  play_sound iff_restart). */
                restart_sfx = 2;
            } else {
                restart_sfx = 0;
            }
            prev_mode = (int)state.game_mode;
        }
        if ((restart_sfx == 1 && shade.phase == 0) ||
            (restart_sfx == 2 && shade.phase != 1)) {
            audio_play(&audio, SFX_RESTART);
            restart_sfx = 0;
        }
    }

    /* Track previous state for the play-again edge detector (P1-ASM-17).
     * Only the _AGAIN → _AGAIN persistence matters here; other transitions
     * are fine. */
    prev_ready_state = state.game_mode;
    last_mode        = state.game_mode;

frame_end:
    /* GIF recorder: capture canvas once per frame if recording. Also draw REC
     * indicator in window coordinates so it appears over the letterbox. */
    if (gif_recorder_is_recording()) {
        gif_recorder_capture(dc.canvas);
        int ww = GetScreenWidth();
        DrawCircle(ww - 22, 22, 8, (Color){220, 40, 40, 255});
        DrawText("REC", ww - 52, 16, 14, (Color){220, 40, 40, 255});
        /* Drawn after FINISH_DRAWING(): flush it now, or it stays in the
         * batch until the next frame's ClearBackground wipes it. */
        rlDrawRenderBatchActive();
    }

#if defined(PLATFORM_WEB)
    SwapScreenBuffer();
    /* Poll AFTER the swap: an edge posted by a JS callback between two frames
     * then survives until the next frame reads it. */
    PollInputEvents();
#endif
}

int main(int argc, char **argv) {
    /* A file given on the command line (or dropped on the executable) opens
     * in the editor. Make it absolute now: the CWD moves to the exe below. */
    char open_path[1024] = "";
    if (argc > 1 && argv[1][0] != '-') {
        if (argv[1][0] == '/' || argv[1][0] == '\\' ||
            (argv[1][0] && argv[1][1] == ':'))
            snprintf(open_path, sizeof(open_path), "%s", argv[1]);
        else
            snprintf(open_path, sizeof(open_path), "%s/%s", GetWorkingDirectory(), argv[1]);
    }

    /* ---------------------------------------------------------------
     * Initialization
     * MAIN.ASM:1-59 - setup window, audio, load assets
     * --------------------------------------------------------------- */
    /* Resizable so the canvas/window always matches the viewport.
     * On web: raylib calls emscripten_set_canvas_element_size to fill the
     * viewport — the game uses its own letterbox renderer for any size.
     * Do NOT combine with a JS resizeCanvas() CSS override: that creates a
     * canvas.clientWidth != canvas.width mismatch that breaks mouse coords.
     *
     * On Android: pass 0,0 so raylib uses the native display size directly.
     * Requesting a larger size (e.g. 1280x960) triggers raylib's downscale
     * path which sets a viewport larger than the EGL surface, clipping all
     * rendered geometry while glClear still writes (OpenGL spec — clear
     * ignores the viewport). */
    srand((unsigned int)time(NULL));  /* seeds raylib's GetRandomValue backend
                                       * (cosmetic draws only, e.g. hiscore
                                       * background) — game randomness now
                                       * comes from asm_random */

    /* MAIN.ASM:46  call init_random — boot-time init of the 1999 generator.
     * Deliberately UNSEEDED: the CMOS reads in init_random are commented out
     * in the shipped sources, so every 1999 session starts from the same
     * state.  Behaviour parity reproduces that (see asm_random.c). */
    asm_random_reset();

#if !defined(PLATFORM_ANDROID) && !defined(PLATFORM_WEB)
    /* MSIX/Start-menu activation hands us an arbitrary CWD (typically
     * C:\WINDOWS\system32). Anchor CWD on the exe directory so relative
     * "assets/..." paths resolve to the install layout. Must run before
     * InitWindow because the window icon load already reads from assets/.
     * Only when assets/ is actually there: a local non-MSVC build leaves the
     * binary in build/ without assets/, and the README runs it from the repo
     * root (./build/brickblaster), whose CWD already has assets/ and data/. */
    {
        const char *app_dir = GetApplicationDirectory();
        if (DirectoryExists(TextFormat("%sassets", app_dir))) ChangeDirectory(app_dir);
    }
#endif

#if defined(PLATFORM_ANDROID)
    InitWindow(0, 0, "Blaster");
#else
#if !defined(PLATFORM_WEB)
    /* Resizable window: letterbox.h projects the 640x480 canvas onto any
     * window size, so free resizing is safe — and required on displays where
     * the fixed 1280x960 doesn't fit (MacBook effective resolutions 1280x832
     * / 1440x900 leave the bottom of the playfield under the Dock). */
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
#endif
    InitWindow(WINDOW_W, WINDOW_H, "Blaster");
#endif
#if !defined(PLATFORM_ANDROID) && !defined(PLATFORM_WEB)
    /* Clamp the initial window to the monitor's usable area. raylib exposes
     * the full monitor size but not the OS work area, so reserve a fixed
     * margin for menu bar / title bar / Dock / taskbar and shrink at 4:3.
     * On monitors where 1280x960 already fits, nothing changes. */
    {
        int mon = GetCurrentMonitor();
        int mon_w   = GetMonitorWidth(mon);
        int mon_h   = GetMonitorHeight(mon);
        int avail_w = mon_w - 32;
        int avail_h = mon_h - 96;
        if (avail_w > 0 && avail_h > 0 &&
            (WINDOW_W > avail_w || WINDOW_H > avail_h)) {
            float s  = (float)avail_w / (float)WINDOW_W;
            float sh = (float)avail_h / (float)WINDOW_H;
            if (sh < s) s = sh;
            int w = (int)(WINDOW_W * s);
            int h = (int)(WINDOW_H * s);
            SetWindowSize(w, h);
            /* Centre horizontally; sit just below the menu bar area. */
            SetWindowPosition((mon_w - w) / 2, (mon_h - h) / 2 + 16);
        }
    }
#endif
#if defined(PLATFORM_WEB)
    /* InitWindow sets canvas to WINDOW_W x WINDOW_H, but the resize callback
     * only fires on browser resize events — not at startup. Force the canvas
     * to match the actual viewport immediately so the game fits the screen. */
    {
        int vw = EM_ASM_INT({ return window.innerWidth; });
        int vh = EM_ASM_INT({ return window.innerHeight; });
        SetWindowSize(vw, vh);
    }
#endif

    /* Production: suppress raylib INFO/DEBUG log noise */
    SetTraceLogLevel(LOG_WARNING);

    /* Taskbar / window icon */
    Image icon = LoadImage(ASSETS_BASE "blaster_icon.png");
    if (icon.data) { SetWindowIcon(icon); UnloadImage(icon); }

    /* Disable ESC closing the window — ESC is used for pause/back navigation.
     * Quit is handled via state.quit_requested. */
    SetExitKey(KEY_NULL);

    /* (Duplicate of the boot-time srand above — kept as-is; it only feeds
     * raylib's GetRandomValue backend, never the ASM-parity generator.) */
    srand((unsigned int)time(NULL));
    /* Frame pacing is manual via SUPPORT_CUSTOM_FRAME_CONTROL.
     * Do NOT call SetTargetFPS() — it has no effect. */
    InitAudioDevice();
#if defined(PLATFORM_ANDROID)
    /* Pixel Watch crown / rotary encoder input — init JNI bridge */
    wear_input_init(GetAndroidApp());
#endif
#if defined(BRICKBLASTER_MOBILE)
    /* Accelerometer tilt input — init JNI bridge */
    tilt_input_init(GetAndroidApp());
#endif
    /* Detect device language for UI translations */
    i18n_init();
#if defined(PLATFORM_ANDROID)
    i18n_detect_android(GetAndroidApp());
#endif

    /* Initialize state machine */
    screen_state_init(&state);

    /* Load game assets (sprites, backgrounds, audio) */
    assets_load(&assets);
    audio_init(&audio);
    draw_init(&dc, &assets);

    /* Load screen assets that are needed immediately at startup.
     * intro and final are loaded lazily on first state entry —
     * intro has 36 frames and final has 385 frames, so deferring
     * them cuts startup time dramatically (especially on Wear OS / web). */
    overlays_init(&assets);
    final_bind_font(&assets);
    menu_assets_load(&menu, &assets);
    hiscore_screen_load(&hiscore_screen, &assets);
    credits_assets_load(&credits);

    /* Initialize music manager */
    music_manager_init(&music);

    /* Save folder: data/ next to the exe when writable, else a per-user
     * folder; Android internal storage; IDBFS on the web (paths.h). */
    paths_init();

    /* Load high scores from file. A record table left in a read-only data/
     * (older install) is still picked up when the save folder has none. */
    hiscore_init_defaults(&hiscores);
    if (hiscore_load(&hiscores, paths_save("blaster.scr")) != 0)
        (void)hiscore_load(&hiscores, paths_shipped("blaster.scr"));

    /* P1-ASM-23: load the ASM-style Blaster.cfg text file if present.
     * We look in the data/ folder — mirror of the 1999 game folder.
     * Iter 2 fix #14: the BBCF binary data/blaster.cfg has been removed
     * (rolled back with the modern-UI settings system), so we reclaim the
     * canonical filename and match the 1999 DOS build exactly. */
    settings_defaults(&cfg);
    {
        /* LoadFileText: plain file on desktop/web, APK asset on Android. */
        char *cfg_text = LoadFileText(paths_shipped("blaster.cfg"));
        if (cfg_text) {
            (void)settings_parse_cfg(&cfg, cfg_text);
            UnloadFileText(cfg_text);
        }
    }

    /* P1-ASM-24: restore persisted volumes. FILE.ASM:795-811 Read_Config_User
     * reads two bytes, each a level 0..64, and FILE.ASM:706-709 copies them
     * into master_volume / master_volume_sfx. Defaults are the compiled ones
     * (FILE.ASM:815-816) when the file is missing. */
    {
        int vm = 32, vs = 64;
        if (!settings_load_usr(&vm, &vs, paths_save("blaster.usr"))) {
            /* First run: the shipped data/blaster.usr (an APK asset on
             * Android, hence LoadFileData). */
            int sz = 0;
            unsigned char *b = LoadFileData(paths_shipped("blaster.usr"), &sz);
            if (b) {
                (void)settings_parse_usr(&vm, &vs, b, sz);
                UnloadFileData(b);
            }
        }
        state.music_volume = vm;
        state.sfx_volume   = vs;
    }

    /* Start with intro animation */
    /* On Android (Wear OS), skip intro: the dark fade-in triggers watch ambient
     * mode sensor → APP_CMD_PAUSE → FLAG_WINDOW_MINIMIZED → freeze */
#if defined(PLATFORM_ANDROID)
    state.game_mode = STATE_MENU;
#else
    state.game_mode = STATE_INTRO_ORIGINAL;  /* TakoHi slide is at the END */
#endif

#if defined(PLATFORM_WEB)
    /* Edited worlds live in IndexedDB so they survive a reload: mount it at
     * /persist and pull its content in. syncfs is asynchronous; UpdateDrawFrame
     * drops the level-count cache once Module.bbPersistReady is set. */
    EM_ASM({
        try { FS.mkdir('/persist'); } catch (e) {}
        try { FS.mount(IDBFS, {}, '/persist'); } catch (e) {}
        Module.bbPersistReady = 0;
        FS.syncfs(true, function (e) { Module.bbPersistReady = 1; });
    });
    level_set_user_dir("/persist/");
#endif

    if (open_path[0] && editor_import_file(&editor_state, open_path) == 0) {
        state.game_mode = STATE_EDIT;
        editor_resume   = 1;
    }

    /* ---------------------------------------------------------------
     * Main Loop
     * MAIN.ASM:60-128 - state machine
     *
     * Web (Emscripten): hand control to the browser event loop.
     * Native: traditional while loop.
     * --------------------------------------------------------------- */
#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
    {
        double frame_time_prev = GetTime();
        while (!WindowShouldClose() && !state.quit_requested) {
#if !defined(PLATFORM_ANDROID)
            if (IsWindowMinimized()) {
                PollInputEvents();
                SwapScreenBuffer();
                WaitTime(0.05);
                frame_time_prev = GetTime();
                continue;
            }
#endif
            /* CUSTOM FRAME CONTROL: poll input ONCE at top, then draw, then swap.
             * This guarantees fresh input before any logic and eliminates the
             * double-click bug caused by PollInputEvents inside EndDrawing. */
            PollInputEvents();
            UpdateDrawFrame();
            SwapScreenBuffer();

            /* Manual frame pacing (replaces SetTargetFPS) */
            {
                double now = GetTime();
                double elapsed = now - frame_time_prev;
                double target = 1.0 / 60.0;
                if (elapsed < target) WaitTime(target - elapsed);
                frame_time_prev = GetTime();
            }
        }
    }
#endif

#if !defined(PLATFORM_WEB)
    /* Quit from the menu: MAIN.ASM:204-208 @@exit — shade_volume,On then
     * Shade_Off: 32 palette steps, and at each one Master_Volume (music) and
     * Master_Volume_Sfx take Master_Volume - 2 while that stays >= 0
     * (DRAW.ASM:298-308). Closing the window is not a menu choice: no fade. */
    if (SHADE_ENABLED && state.quit_requested && !WindowShouldClose()) {
        int vol = state.music_volume;
        for (int k = 0; k < SHADE_STEPS; k++) {
            PollInputEvents();
            if (vol - 2 >= 0) {
                vol -= 2;
                music_manager_set_volume(&music, vol);
                audio.sfx_volume = vol;
            }
            music_manager_update(&music);
            asm_calc_random();
            dc.shade_level = k;
            BeginDrawing();
            ClearBackground(BLACK);
            draw_canvas_to_screen(&dc, &game);
            FINISH_DRAWING();
            SwapScreenBuffer();
            WaitTime(1.0 / 60.0);
        }
    }
#endif

    /* ---------------------------------------------------------------
     * Cleanup
     * --------------------------------------------------------------- */
    gif_recorder_shutdown();  /* finalize GIF if still recording */
    /* No high-score write here: the 1999 game writes Blaster.scr only when a
     * name is validated (HISCORE.ASM:333-338 @@stop -> save_score), which
     * screen_hiscore.c does. Writing at exit saved the provisional "???"
     * line of an unfinished entry, or replaced a file that failed to load
     * with the default table. */
    /* P1-ASM-24: persist current volume toggles to .usr so they survive a
     * restart — mirrors ASM Write_Config_User (FILE.ASM:822-832), called at
     * exit (MAIN.ASM:1372). */
    {
        (void)settings_save_usr(state.music_volume, state.sfx_volume,
                                paths_save("blaster.usr"));
    }

    intro_original_assets_unload(&intro_original);
    menu_assets_unload(&menu);
    hiscore_screen_unload(&hiscore_screen);
    credits_assets_unload(&credits);
    final_assets_unload(&final_screen);

    music_manager_cleanup(&music);
    draw_shutdown(&dc);
    assets_unload(&assets);
    audio_shutdown(&audio);

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
