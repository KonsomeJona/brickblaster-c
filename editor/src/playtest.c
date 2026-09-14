#include "playtest.h"
#include "settings.h"
#include <string.h>

void playtest_start(Game *g, const Document *d, Assets *assets, AudioState *audio,
                    int world, Difficulty difficulty) {
    Level level = {0};
    GameConfig cfg;
    settings_defaults(&cfg);
    settings_load_cfg(&cfg, "assets/Blaster.cfg");
    game_init(g, assets, audio, difficulty, 0);
    game_set_cfg_scalars(g, cfg.nbs_ball_start, cfg.speed_delai,
                        cfg.speed_start, cfg.bonus_extra_life);
    game_set_powerup_spacing(g, cfg.delai_between_option);
    game_set_monster_delai(g, cfg.monster_delai);
    game_set_change_speed(g, cfg.change_speed_level);
    game_set_powerup_freq(g, (const int (*)[3])cfg.freq_option);
    g->world = world;
    memcpy(level.bricks, d->board.bytes + d->board.current * ED_CELLS, ED_CELLS);
    level.cols = ED_COLS;
    level.rows = ED_ROWS;
    level.world = world;
    for (int i = 0; i < ED_CELLS; i++)
        if (level.bricks[i] != 0 && level.bricks[i] != 0xff) level.brick_count++;
    game_load_level_data(g, &level, d->board.current + 1);
    game_spawn_ball(g);
}
