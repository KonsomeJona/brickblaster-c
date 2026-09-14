#pragma once
#include "document.h"
#include "game.h"
void playtest_start(Game *g, const Document *d, Assets *assets, AudioState *audio,
                    int world, Difficulty difficulty);
