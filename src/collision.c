/* collision.c — BrickBlaster trajectory-interpolation collision system
 *
 * Ground truth: MAIN.ASM detect_colision_brique (line 3831)
 * Cross-check:  brickblaster-godot/src/core/collision_system.gd
 *               brickblaster-godot/docs/PHYSICS.md
 *
 * INTEGER MATH ONLY — no floats anywhere in this file.
 */
#include "collision.h"
#include <string.h>  /* memset */

/* --------------------------------------------------------------------------
 * Internal helpers
 * -------------------------------------------------------------------------- */

static int iabs(int v) { return v < 0 ? -v : v; }

/* --------------------------------------------------------------------------
 * Direction-change lookup table
 *
 * MAIN.ASM:3913-3932  change_direction:
 *
 *   index = new_direction, which is built as:
 *     vel_sign_bits = (vx<0 ? 1 : 0) | (vy<0 ? 2 : 0)   — MAIN.ASM:3869-3878
 *     corner_bits   = bit0=corner1_hit, bit1=corner2_hit  — MAIN.ASM:3853/3859
 *     new_direction = (vel_sign_bits << 2) | corner_bits  — MAIN.ASM:3877-3878
 *
 *   The 16 cases map directly to the cmp eax,xxxb / je inverse_sens_x/y chain:
 *
 *   0b0001 (1):  cmp eax,0001b je inverse_sens_x   → FACE_X
 *   0b0010 (2):  cmp eax,0010b je inverse_sens_y   → FACE_Y
 *   0b0011 (3):  fallthrough   → FACE_BOTH (jmp inverse_sens_xy)
 *   0b0100 (4):  fallthrough   → FACE_BOTH
 *   0b0101 (5):  cmp eax,0101b je inverse_sens_x   → FACE_X
 *   0b0110 (6):  cmp eax,0110b je inverse_sens_y   → FACE_Y
 *   0b0111 (7):  fallthrough   → FACE_BOTH
 *   0b1000 (8):  fallthrough   → FACE_BOTH
 *   0b1001 (9):  cmp eax,1001b je inverse_sens_y   → FACE_Y
 *   0b1010 (10): cmp eax,1010b je inverse_sens_x   → FACE_X
 *   0b1011 (11): fallthrough   → FACE_BOTH
 *   0b1100 (12): fallthrough   → FACE_BOTH
 *   0b1101 (13): cmp eax,1101b je inverse_sens_y   → FACE_Y
 *   0b1110 (14): cmp eax,1110b je inverse_sens_x   → FACE_X
 *   0b1111 (15): fallthrough   → FACE_BOTH
 *   0 (0):       not reached   → FACE_NONE
 *
 * MAIN.ASM:3908-3932
 * -------------------------------------------------------------------------- */
static const CollisionFace s_dir_lookup[16] = {
    FACE_NONE,  /* 0000 (0): impossible — new_direction starts Off, never stored as 0 */
    FACE_X,     /* 0001 (1): corner1 hit, vx>=0, vy>=0  → inverse_sens_x              */
    FACE_Y,     /* 0010 (2): corner2 hit, vx>=0, vy>=0  → inverse_sens_y              */
    FACE_BOTH,  /* 0011 (3): both corners               → inverse_sens_xy              */
    FACE_BOTH,  /* 0100 (4): fallthrough                → inverse_sens_xy              */
    FACE_X,     /* 0101 (5): corner1 hit, vx<0, vy>=0   → inverse_sens_x              */
    FACE_Y,     /* 0110 (6): corner2 hit, vx<0, vy>=0   → inverse_sens_y              */
    FACE_BOTH,  /* 0111 (7): both corners               → inverse_sens_xy              */
    FACE_BOTH,  /* 1000 (8): fallthrough                → inverse_sens_xy              */
    FACE_Y,     /* 1001 (9): corner1 hit, vx>=0, vy<0   → inverse_sens_y              */
    FACE_X,     /* 1010 (10):corner2 hit, vx>=0, vy<0   → inverse_sens_x              */
    FACE_BOTH,  /* 1011 (11):both corners               → inverse_sens_xy              */
    FACE_BOTH,  /* 1100 (12):fallthrough                → inverse_sens_xy              */
    FACE_Y,     /* 1101 (13):corner1 hit, vx<0, vy<0    → inverse_sens_y              */
    FACE_X,     /* 1110 (14):corner2 hit, vx<0, vy<0    → inverse_sens_x              */
    FACE_BOTH   /* 1111 (15):both corners               → inverse_sens_xy              */
};

/* --------------------------------------------------------------------------
 * Trajectory table for one axis
 *
 * MAIN.ASM:3714-3752  create_table_de_trajectoire_axe_x
 * Fixed-point 16.16 arithmetic throughout.
 *
 * Entry [0]: depart_fp >> 1  (MAIN.ASM:3716-3718  mov eax,depart_x_1 / sar eax,1).
 *            This is NOT a half-pixel lead-in: shifting a 16.16 value right by
 *            one bit leaves pixel<<15 — e.g. 224 becomes 7 340 032 — a
 *            coordinate far outside the play field that detect_brique rejects
 *            outright (MAIN.ASM:3951-3954). Sub-step 0 therefore never tests
 *            anything. The value is reproduced as-is because the ASM does; the
 *            "half starting point" reading was an invention.
 * Entries [1..n-1]: accumulated linear interpolation.
 *   Each step: delta = dest_fp - current_fp; step = delta / remaining; current += step
 *   Pixel value: current >> 16  (SAR ebx,16)
 *
 * Parameters are already in 16.16 fixed-point (shifted left 16 by caller).
 * out[] must have space for 'n' entries.
 * -------------------------------------------------------------------------- */
static void build_trajectory_axis(int depart_fp, int dest_fp, int n, int out[])
{
    /* MAIN.ASM:3716-3718  SAR eax,1 on the 16.16 value → pixel<<15, an
     * out-of-field coordinate that always fails detect_brique's bounds test.
     * Faithful, and inert by construction. */
    out[0] = depart_fp >> 1;

    if (n <= 1) return;

    {
        int current = depart_fp;
        int remaining = n - 1; /* MAIN.ASM:3719  dec ebp (ebp starts at nbs_iteration_max) */
        int i;
        for (i = 1; i < n; i++) {
            /* MAIN.ASM:3721-3731  idiv loop:
             *   delta = dest_fp - current_fp
             *   step  = delta / remaining   (idiv ebp)
             *   current += step
             *   out[i] = current >> 16      (SAR ebx,16) */
            int delta = dest_fp - current;
            int step  = delta / remaining;   /* MAIN.ASM:3724  cdq; idiv ebp */
            current  += step;                /* MAIN.ASM:3727  add ebx,eax; mov depart,ebx */
            out[i]    = current >> 16;       /* MAIN.ASM:3728  sar ebx,16 */
            remaining--;                     /* MAIN.ASM:3731  dec ebp */
        }
    }
}

/* detect_brique (MAIN.ASM:3947-4111) for one sweep point.
 *
 * Order of the ASM tests, kept as is:
 *   1. limite_x / limite_y (3951-3954) — unsigned, so negatives miss too;
 *   2. grid cell (3958-3973), absente / invalide → clc (3977-3980);
 *   3. >= incassable → @@collision (3981-3982) BEFORE the bounds and
 *      level_flag tests: an incassable or teleporter cell is reported at
 *      EVERY point that lands on it. @@collision: a monster just gets stc
 *      (4049-4050); a teleporter calls teleporte_ball + iff_telepod
 *      (4052-4053, 4068-4074, run by the caller); an incassable plays
 *      iff_incassable and arms the reflet unless it is already reflecting
 *      (4055-4061). stc in every case — rebond only matters to the sweep;
 *   4. index bounds, level_flag (3983-3991): normal / transparent cells
 *      are hit once per sweep;
 *   5. monster → stc, no damage (3993-3994);
 *   6. dec HP (3996). Destroyed: inc_score + random_options + iff_normale
 *      (run by the caller), then clc for a transparent brick, stc otherwise
 *      (4022-4046). Still standing: @@redraw_brique, iff_multi, stc (4108-4111).
 *
 * Returns 1 for stc (contributes to new_direction), 0 for clc. */
static void record_hit(BrickCollision *r, int index, int destroyed, int type)
{
    if (r->hit_count >= MAX_BRICK_HITS_PER_FRAME) return;
    r->hit_indices[r->hit_count]    = index;
    r->destroyed_flag[r->hit_count] = destroyed;
    r->hit_type[r->hit_count]       = type;
    r->hit_count++;
}

static int check_brick_at_point(
    int x, int y,
    Brick *bricks, int brick_count,
    unsigned char *level_flag,
    SweepMode mode,
    int owner,
    BrickCollision *result,
    int *out_index)
{
    int col, row, index;
    Brick *b;

    *out_index = -1;

    /* MAIN.ASM:3951-3954  cmp ebx,limite_x / jae ; cmp eax,limite_y / jae
     * (unsigned: a negative coordinate is huge and misses too). */
    if ((unsigned)x >= (unsigned)PLAY_X2) return 0;
    if ((unsigned)y >= (unsigned)PLAY_W)  return 0;

    /* MAIN.ASM:3958-3973  clamp negative offsets to 0, then shr 5 / shr 4 */
    col = x - PLAY_X1; if (col < 0) col = 0; col >>= 5;
    row = y - PLAY_Y1; if (row < 0) row = 0; row >>= 4;
    index = row * BRICK_COLS + col;
    if (index < 0 || index >= brick_count) return 0;   /* memory guard */

    b = &bricks[index];
    /* MAIN.ASM:3977-3980  absente / invalide → clc */
    if (!b->active || b->raw == INVALIDE || b->raw == ABSENTE) return 0;

    /* MAIN.ASM:3981-3982  cmp al,incassable / jae @@collision */
    if (b->type == BRICK_INDESTRUCTIBLE || b->type == BRICK_TELEPORTER) {
        *out_index = index;
        if (mode == SWEEP_MONSTER) return 1;            /* MAIN.ASM:4049-4050 */
        if (b->type == BRICK_INDESTRUCTIBLE && b->reflet_timer == 0)
            b->reflet_timer = NBS_REFLET;               /* MAIN.ASM:4057-4061 */
        record_hit(result, index, 0, b->type);
        return 1;
    }

    /* MAIN.ASM:3988-3991  level_flag — once per cell per sweep */
    if (level_flag[index]) return 0;
    level_flag[index] = 1;
    *out_index = index;

    /* MAIN.ASM:3993-3994  cmp [edx.sprite_mode],monster / je @@exit */
    if (mode == SWEEP_MONSTER) return 1;

    {
        int type = b->type;
        int d = brick_hit(b, 1);                        /* MAIN.ASM:3996 */
        b->last_hit_owner = owner;                      /* sprite_player */
        record_hit(result, index, d, type);
        if (d && type == BRICK_TRANSPARENT) return 0;   /* MAIN.ASM:4035-4046 clc */
        return 1;                                       /* 4044-4046 / 4110-4111 stc */
    }
}

/* --------------------------------------------------------------------------
 * collision_sweep
 *
 * MAIN.ASM:3831-3888  detect_colision_brique
 *
 * Step 1: calc_nbs_iteration_max
 *   n = max(|vx|,|vy|) + 1        MAIN.ASM:3573-3587
 *   capped at MAX_SUBSTEPS (18)   MAIN.ASM:3590-3596
 *
 * Step 2: calc_coordonnee_de_depart  MAIN.ASM:3601-3705
 *   mode_bits = (vx<0 ? 1:0) | (vy<0 ? 2:0)
 *   mode1 (bits 00 or 11): corner1 = top-right, corner2 = bottom-left
 *   mode2 (bits 01 or 10): corner1 = top-left,  corner2 = bottom-right
 *   The far corners are pos + sprite_size (one past the last pixel).
 *   Destinations = start + velocity.
 *
 * Step 3: create_table_de_trajectoire_axe_x / _y  MAIN.ASM:3708-3803
 * Step 4/5: both corners at each point, new_direction  MAIN.ASM:3845-3883
 * Step 6: change_direction via lookup table  MAIN.ASM:3905-3932
 * -------------------------------------------------------------------------- */
BrickCollision collision_sweep(Ball *ball, int bsw, int bsh, int rebond,
                               SweepMode mode, Brick *bricks, int brick_count)
{
    BrickCollision result;
    int n;
    int mode_bits;
    int depart_x1, depart_y1, depart_x2, depart_y2;
    int dest_x1,   dest_y1,   dest_x2,   dest_y2;
    int table_x1[MAX_SUBSTEPS], table_y1[MAX_SUBSTEPS];
    int table_x2[MAX_SUBSTEPS], table_y2[MAX_SUBSTEPS];
    unsigned char level_flag[BRICK_COUNT];
    int vel_sign_bits;
    int new_direction;
    int i;
    int px, py;

    memset(&result, 0, sizeof(result));
    result.brick_index = -1;
    result.face        = FACE_NONE;

    if (!ball->active || ball->is_magnetic) return result;

    /* ---- Step 1: calc_nbs_iteration_max  MAIN.ASM:3570-3597 ---- */
    {
        int ax = iabs(ball->vx);
        int ay = iabs(ball->vy);
        n = (ax >= ay ? ax : ay);
        n += 1;
        if (n > MAX_SUBSTEPS) n = MAX_SUBSTEPS;
        if (n <= 0) return result;
    }

    /* ---- Step 2: calc_coordonnee_de_depart  MAIN.ASM:3601-3705 ---- */
    px = ball->x;
    py = ball->y;
    mode_bits  = (ball->vx < 0) ? 1 : 0;
    mode_bits |= (ball->vy < 0) ? 2 : 0;

    if (mode_bits == 0 || mode_bits == 3) {
        depart_x1 = (px + bsw) << 16;           /* MAIN.ASM:3664-3667 top-right */
        depart_y1 = py         << 16;
        depart_x2 = px         << 16;           /* MAIN.ASM:3673-3680 bottom-left */
        depart_y2 = (py + bsh) << 16;
        dest_x1 = (px + bsw + ball->vx) << 16;  /* MAIN.ASM:3683-3703 */
        dest_y1 = (py        + ball->vy) << 16;
        dest_x2 = (px        + ball->vx) << 16;
        dest_y2 = (py + bsh  + ball->vy) << 16;
    } else {
        depart_x1 = px         << 16;           /* MAIN.ASM:3621-3624 top-left */
        depart_y1 = py         << 16;
        depart_x2 = (px + bsw) << 16;           /* MAIN.ASM:3629-3636 bottom-right */
        depart_y2 = (py + bsh) << 16;
        dest_x1 = (px        + ball->vx) << 16; /* MAIN.ASM:3640-3660 */
        dest_y1 = (py        + ball->vy) << 16;
        dest_x2 = (px + bsw  + ball->vx) << 16;
        dest_y2 = (py + bsh  + ball->vy) << 16;
    }

    /* ---- Step 3: build trajectory tables  MAIN.ASM:3708-3803 ---- */
    build_trajectory_axis(depart_x1, dest_x1, n, table_x1);
    build_trajectory_axis(depart_y1, dest_y1, n, table_y1);
    build_trajectory_axis(depart_x2, dest_x2, n, table_x2);
    build_trajectory_axis(depart_y2, dest_y2, n, table_y2);

    /* ---- Step 4 & 5: collision loop  MAIN.ASM:3842-3883 ---- */
    memset(level_flag, 0, sizeof(level_flag)); /* MAIN.ASM:3887  clear_level_flag */

    vel_sign_bits  = (ball->vx < 0) ? 1 : 0;   /* MAIN.ASM:3869-3871 */
    vel_sign_bits |= (ball->vy < 0) ? 2 : 0;   /* MAIN.ASM:3873-3875 */

    new_direction = 0; /* MAIN.ASM:3842  mov new_direction,Off */

    for (i = 0; i < n; i++) {
        int corner_bits = 0;
        int idx1, idx2;

        /* MAIN.ASM:3849-3853 corner 1 / 3855-3859 corner 2 */
        if (check_brick_at_point(table_x1[i], table_y1[i], bricks, brick_count,
                                 level_flag, mode, ball->owner, &result, &idx1))
            corner_bits |= 0x01;
        if (check_brick_at_point(table_x2[i], table_y2[i], bricks, brick_count,
                                 level_flag, mode, ball->owner, &result, &idx2))
            corner_bits |= 0x02;

        if (corner_bits && !result.hit) {
            result.hit = 1;
            result.brick_index = (corner_bits & 0x01) ? idx1 : idx2;
        }

        /* MAIN.ASM:3861-3866  cmp ebp,0 / je ; cmp sprite_rebond,Off / je ;
         *                      cmp new_direction,Off / jne */
        if (corner_bits != 0 && rebond && new_direction == 0) {
            /* MAIN.ASM:3877-3879  shl ebx,2 / or ebx,ebp / mov new_direction,ebx */
            new_direction = (vel_sign_bits << 2) | corner_bits;
        }
    }

    /* ---- Step 6: change_direction  MAIN.ASM:3905-3932 ---- */
    if (new_direction != 0) {
        result.face = s_dir_lookup[new_direction & 0xF];
        if (result.face == FACE_X || result.face == FACE_BOTH)
            ball_bounce_x(ball); /* MAIN.ASM:3548  inverse_sens_x */
        if (result.face == FACE_Y || result.face == FACE_BOTH)
            ball_bounce_y(ball); /* MAIN.ASM:3559  inverse_sens_y */
    }
    return result;
}

BrickCollision collision_bricks(Ball *ball, Brick *bricks, int brick_count)
{
    /* MAIN.ASM:2844-2846  iron ball = sprite_rebond Off */
    return collision_sweep(ball, BALL_W, BALL_H, !ball->is_iron, SWEEP_BALL,
                           bricks, brick_count);
}

/* --------------------------------------------------------------------------
 * collision_walls
 *
 * MAIN.ASM:3497-3535  detect_colision_wall:
 *
 *   X-axis check (MAIN.ASM:3500-3513):
 *     new_x = pos_x + sens_x
 *     if new_x >= max_x → bounce X   [sprite_max_x set to limite_x - sprite_size_x]
 *     if new_x <= min_x → bounce X   [sprite_min_x set to bord_x]
 *
 *   Y-axis check (MAIN.ASM:3515-3528):
 *     new_y = pos_y + sens_y
 *     if new_y >= max_y → bounce Y   [sprite_max_y = screen_y - sprite_size_y]
 *     if new_y <= min_y → bounce Y   [sprite_min_y = bord_y]
 *
 * For the ball:
 *   min_x = PLAY_X1 = 112         (bord_x)
 *   max_x = PLAY_X2 - BALL_W      (limite_x - ball_size = 528 - 9 = 519)
 *   min_y = PLAY_Y1 = 0           (bord_y)
 *   max_y = SCREEN_H - BALL_H = 471 (screen_y - ball_size), reached only by
 *   a ball in the Kill state (past the paddle line, MAIN.ASM:4526-4545).
 * -------------------------------------------------------------------------- */
void collision_walls(Ball *ball, int ghost_active)
{
    /* Iter 2 fix #10: ghost balls bounce off walls normally; no wrap.
     * Verified against MAIN.ASM — option_ghost_p (6776-) only spawns ghost
     * balls; wall handling in detect_colision_wall (3497) is unchanged.
     * The `ghost_active` parameter is kept for API compatibility. */
    (void)ghost_active;

    /* The bounce NEVER writes the position. detect_colision_wall
     * (MAIN.ASM:3497-3535) is purely predictive — it compares pos + sens
     * against min/max and calls inverse_sens_x / inverse_sens_y (3512, 3527),
     * and neither those (3548-3566) nor detect_blocage (5355-5394) touch
     * sprite_pos_x/y. The port used to snap the ball onto the wall, shifting
     * its trajectory by up to |v|-1 px on every single bounce. The engine's
     * only position clamp is test_limite at DRAW time (DRAW.ASM:580-625),
     * which never fires because the predictive test already prevents overrun.
     *
     * MAIN.ASM:3500-3506  X-axis predictive check (pos_x + sens_x) */
    {
        int nx = ball->x + ball->vx;

        /* Right wall: nx >= PLAY_X2 - BALL_W  MAIN.ASM:3503 */
        if (nx >= PLAY_X2 - BALL_W) {
            ball_bounce_x(ball);                /* MAIN.ASM:3512  inverse_sens_x */
        }
        /* Left wall: nx <= PLAY_X1  MAIN.ASM:3505-3506 */
        else if (nx <= PLAY_X1) {
            ball_bounce_x(ball);
        }
    }

    /* MAIN.ASM:3515-3521  Y-axis predictive check (pos_y + sens_y) */
    {
        int ny = ball->y + ball->vy;

        /* MAIN.ASM:3517-3521  cmp eax,[sprite_max_y] / jae ; cmp eax,[sprite_min_y] / jbe
         * max_y = screen_y - size_y (Init_Sprites, MAIN.ASM:1461-1463). A live ball
         * turns Kill at the paddle line (ball_lost) long before 471; only a
         * Kill ball reaches this floor, bounces, and is then removed
         * (detect_destruction, MAIN.ASM:4568-4583). */
        if (ny >= SCREEN_H - BALL_H) {
            ball_bounce_y(ball);
        } else if (ny <= PLAY_Y1) {
            ball_bounce_y(ball);                /* MAIN.ASM:3527  call inverse_sens_y */
        }
    }
}

/* --------------------------------------------------------------------------
 * collision_paddle
 *
 * MAIN.ASM:4152-4271  detect_colision_cursor_player_1
 *
 * Conditions (MAIN.ASM:4164-4179):
 *   if sprite_sens_y < 0: return  (js @@end — ball moving up, skip)
 *   ball_bottom = pos_y + size_y
 *   if ball_bottom < paddle.pos_y: return  (jb @@end)
 *   ball_right  = pos_x + size_x
 *   if ball_right < paddle.pos_x: return  (jb @@end)
 *   ball_left   = pos_x
 *   if ball_left >= paddle.pos_x + paddle.size_x: return  (jb @@inverse_sens_y skips)
 *
 * On hit (MAIN.ASM:4207-4271  @@inverse_sens_y path):
 *   1. neg sprite_sens_y  (bounce up)
 *   2. Determine hit zone based on sens_x direction and ball position vs cursor_border
 *
 * Zone logic for positive vx (MAIN.ASM:4223-4243):
 *   hit_x = pos_x + size_x  (right edge of ball when moving right)
 *   if hit_x < paddle.pos_x + cursor_border:  inc_angle_x  (left edge zone)
 *   elif hit_x > paddle.pos_x + paddle.w - cursor_border: inc_angle_x (right edge)
 *   else: dec_angle_x  (center zone)
 *
 * Zone logic for negative vx (MAIN.ASM:4253-4271  @@sens_negatif_player_1):
 *   hit_x = pos_x  (left edge of ball when moving left)
 *   if hit_x > paddle.pos_x + paddle.w - cursor_border: inc_angle_x
 *   elif hit_x < paddle.pos_x + cursor_border: inc_angle_x
 *   else: dec_angle_x
 * -------------------------------------------------------------------------- */
void collision_paddle(Ball *ball, const Paddle *paddle, int magnetic_active)
{
    int ball_bottom, ball_right, ball_left;
    int hit_x;
    int left_edge, right_edge;

    /* MAIN.ASM:4164-4166  cmp [sprite_sens_y],0; or eax,eax; js @@end */
    if (ball->vy < 0) return;  /* ball moving up — no paddle collision */

    /* MAIN.ASM:4167-4170  ball_bottom vs paddle top */
    ball_bottom = ball->y + BALL_H;
    if (ball_bottom < paddle->y) return;

    /* MAIN.ASM:4171-4174  ball right vs paddle left */
    ball_right = ball->x + BALL_W;
    if (ball_right < paddle->x) return;

    /* MAIN.ASM:4175-4179  ball left vs paddle right */
    ball_left = ball->x;
    if (ball_left >= paddle->x + paddle->w) return;

    /* Collision confirmed — @@inverse_sens_y at MAIN.ASM:4207 */

    /* Magnetic paddle: ball sticks to paddle on contact.
     * P1-ASM-11 fix: ASM does NOT zero velocity here.
     * MAIN.ASM:4215  call detect_magnetic_player_1 — gates on magnetic_flag bit.
     * MAIN.ASM:4420-4439 detect_magnetic: mov sprite_magnetic,ebp (paddle ptr)
     *   and stores decal_x. Does NOT touch sprite_sens_x/y.
     * MAIN.ASM:4219-4221 — AFTER detect_magnetic, vy is negated normally (bounce).
     *
     * So on catch: keep vx, flip vy (normal bounce), mark ball magnetic.
     * The per-frame move_ball (MAIN.ASM:3228-3296) then pins the ball to the
     * paddle via sprite_magnetic while keeping velocity intact. On fire,
     * move_ball clears sprite_magnetic and resumes moving by (vx, vy).
     *
     * detect_magnetic_player_1 is a plain setter that returns (MAIN.ASM:4398-
     * 4439): it does NOT short-circuit the rest of @@inverse_sens_y. So a
     * caught ball still gets `neg sens_y` (4219-4221) AND the per-zone angle
     * adjustment (4223-4243) — the port used to `return` here, so a magnetic
     * ball was released with whatever angle it arrived at.
     * Pin to paddle top so the ball visually sticks. */
    if (magnetic_active) {
        ball->is_magnetic = 1;             /* MAIN.ASM:4215 */
        ball->y = paddle->y - BALL_H;      /* MAIN.ASM:3266-3268  move_ball pin */
    }

    /* MAIN.ASM:4219-4221  neg sprite_sens_y (bounce up — no clamp here) */
    ball->vy = -ball->vy;

    /* Zone boundaries  MAIN.ASM:4228-4238 */
    left_edge  = paddle->x + CURSOR_BORDER;
    right_edge = paddle->x + paddle->w - CURSOR_BORDER;

    if (ball->vx >= 0) {
        /* Ball moving right (or zero): use right edge of ball  MAIN.ASM:4226-4243 */
        hit_x = ball->x + BALL_W;

        if (hit_x < left_edge) {
            /* MAIN.ASM:4231  jb inverse_sens_x — left zone while moving right */
            ball_bounce_x(ball);
        } else if (hit_x > right_edge) {
            /* MAIN.ASM:4239  call detect_sens_x; call inc_angle_x — right zone */
            /* inc_angle_x: MAIN.ASM:4443-4463 */
            if (ball->angle < ANGLE_MAX) {
                int lim_x = SPEED_MAX_X + ball->angle;     /* MAIN.ASM:4449-4450 */
                if (ball->vx < lim_x && ball->vx > -lim_x) { /* MAIN.ASM:4451-4455 */
                    ball->angle++;
                    ball->vy += 1;                          /* MAIN.ASM:4458  inc [sprite_sens_y] */
                    ball->vx += (ball->vx < 0 ? -1 : 1);   /* MAIN.ASM:4460  add eax,incrementation */
                }
            }
        } else {
            /* MAIN.ASM:4241  call dec_angle_x — center zone */
            /* dec_angle_x: MAIN.ASM:4467-4478 */
            if (ball->angle > 0) {
                ball->angle--;
                ball->vy -= 1;                              /* MAIN.ASM:4473  dec [sprite_sens_y] */
                ball->vx -= (ball->vx < 0 ? -1 : 1);       /* MAIN.ASM:4475  sub eax,incrementation */
            }
        }
    } else {
        /* Ball moving left: use left edge of ball  MAIN.ASM:4253-4271 @@sens_negatif */
        hit_x = ball->x;

        if (hit_x > right_edge) {
            /* MAIN.ASM:4261  ja inverse_sens_x — right zone while moving left */
            ball_bounce_x(ball);
        } else if (hit_x < left_edge) {
            /* MAIN.ASM:4267  call detect_sens_x; call inc_angle_x — left zone */
            /* inc_angle_x: MAIN.ASM:4443-4463 */
            if (ball->angle < ANGLE_MAX) {
                int lim_x = SPEED_MAX_X + ball->angle;     /* MAIN.ASM:4449-4450 */
                if (ball->vx < lim_x && ball->vx > -lim_x) { /* MAIN.ASM:4451-4455 */
                    ball->angle++;
                    ball->vy += 1;                          /* MAIN.ASM:4458  inc [sprite_sens_y] */
                    ball->vx += (ball->vx < 0 ? -1 : 1);   /* MAIN.ASM:4460  add eax,incrementation */
                }
            }
        } else {
            /* MAIN.ASM:4269  call dec_angle_x — center zone */
            /* dec_angle_x: MAIN.ASM:4467-4478 */
            if (ball->angle > 0) {
                ball->angle--;
                ball->vy -= 1;                              /* MAIN.ASM:4473  dec [sprite_sens_y] */
                ball->vx -= (ball->vx < 0 ? -1 : 1);       /* MAIN.ASM:4475  sub eax,incrementation */
            }
        }
    }
}
