#pragma once
#include "brick.h"

/* Atlas coordinates from MAIN.ASM draw_brique, detect_brique and
 * draw_brique_incassable. Editor and gameplay deliberately use different
 * multi-hit starting sprites. No window required for these rules. */
typedef struct { int x, y; } BrickVisual;
BrickVisual brick_visual(const Brick *brick, int editor, int frame);
