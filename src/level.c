#include "level.h"
#include "assets.h"   /* ASSETS_BASE — same path convention as game_load_level */
#include <string.h>
#include <stdio.h>    /* snprintf (level_count path building) */
#if defined(PLATFORM_ANDROID)
    #include "raylib.h"
#else
    #include <stdlib.h>
#endif

/* level.c - Level file loading from FILE.ASM
 *
 * FILE.ASM:1184  Read_Level:
 *   1. Build filename from world byte: 'Blaster.lv0', 'Blaster.lv1', 'blaster.lv2'
 *   2. Load entire file into memory with Load_External_File_Handle
 *   3. Validate: cmp ecx,31200  — file MUST be exactly 31,200 bytes
 *   4. Store level_adrs, level_size, level_handle
 *
 * MAIN.ASM:1711-1714  Level N address in the loaded file:
 *   mov eax,current_level
 *   dec eax
 *   imul eax,nbs_brique_x*nbs_brique_y    ; = BRICK_COUNT = 390
 *   add eax,level_adrs
 *
 * No header bytes.  Levels are stored row-major, 390 bytes each, sequentially.
 * Brick byte layout: [CC|TTT|HHHHH]  (Blaster.inc:390-406)
 *   Bits 7-6: Color   (mask 0xC0)
 *   Bits 5-3: Type    (mask 0x38)  0=absent, 0x20=normale, 0x10=transparent,
 *                                   0x08=incassable, 0x18=teleporteuse
 *   Bits 4-0: HP      (mask 0x1F)
 *   0x00 = ABSENTE (empty), 0xFF = INVALIDE
 */

/* Expected total file size — FILE.ASM:1205 "cmp ecx,31200" */
#define LEVEL_FILE_SIZE  31200

/* -----------------------------------------------------------------------
 * level_load
 * Opens `path`, seeks to (level_num-1)*BRICK_COUNT bytes, reads 390 bytes.
 * Returns 0 on success, -1 on error.
 * ----------------------------------------------------------------------- */
/* Platform-specific file read: load entire file into a malloc'd buffer.
 * On Android, assets are inside the APK and only accessible via AAssetManager
 * (raylib's LoadFileData wraps this). On other platforms, use fopen. */
static unsigned char *read_file_data(const char *path, int *out_size) {
#if defined(PLATFORM_ANDROID)
    return LoadFileData(path, out_size);
#else
    FILE *f = fopen(path, "rb");
    unsigned char *buf;
    long sz;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = (unsigned char *)malloc((size_t)sz);
    if (!buf) { fclose(f); return NULL; }
    /* A short read would leave the level table half-filled with garbage and
     * silently change level_count(), so treat it as a load failure. */
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *out_size = (int)sz;
    return buf;
#endif
}

static void free_file_data(unsigned char *data) {
#if defined(PLATFORM_ANDROID)
    UnloadFileData(data);
#else
    free(data);
#endif
}

int level_load(Level *lvl, const char *path, int level_num) {
    int data_size = 0;
    unsigned char *data;
    long offset;
    int i;

    if (!lvl || !path) return -1;
    if (level_num < 1 || level_num > LEVELS_PER_FILE) return -1;

    /* FILE.ASM:1205 — file MUST be exactly 31200 bytes. */
    data = read_file_data(path, &data_size);
    if (!data) return -1;

    if (data_size != LEVEL_FILE_SIZE) {
        free_file_data(data);
        return -1;
    }

    /* Seek to level N: offset = (N-1) * BRICK_COUNT  (MAIN.ASM:1711-1714) */
    offset = (long)(level_num - 1) * BRICK_COUNT;
    memcpy(lvl->bricks, data + offset, BRICK_COUNT);
    free_file_data(data);

    /* Fill metadata */
    lvl->cols  = BRICK_COLS;
    lvl->rows  = BRICK_ROWS;
    lvl->world = -1; /* caller may set; path encodes world number */

    /* Count non-empty, non-invalid bricks
     * ABSENTE=0x00, INVALIDE=0xFF — both treated as no brick */
    lvl->brick_count = 0;
    for (i = 0; i < BRICK_COUNT; i++) {
        unsigned char b = lvl->bricks[i];
        if (b != 0x00 && b != 0xFF) {
            lvl->brick_count++;
        }
    }

    return 0;
}

/* -----------------------------------------------------------------------
 * level_count — number of PLAYABLE levels in a world file.
 * MAIN.ASM:5025-5041  search_level_number:
 *     mov esi,level_adrs
 *     mov ecx,level_size
 *     mov level_number,0
 *   @@again:
 *     cmp B [esi],-1                      ; block starts with 0xFF ?
 *     je @@end                            ; yes → done
 *     inc level_number
 *     add esi,nbs_brique_x*nbs_brique_y   ; next 390-byte block
 *     sub ecx,nbs_brique_x*nbs_brique_y
 *     cmp ecx,0
 *     ja @@again
 *     jmp Error_File                      ; no sentinel found = corrupt file
 *
 * Counts 390-byte blocks until the first one whose FIRST byte is 0xFF
 * (invalide).  Measured on the 1999 files: each .lv? is 31,200 bytes with
 * the last 15,600 bytes all 0xFF — 40 playable levels + 40 empty slots.
 *
 * Divergence from ASM: a file with no 0xFF sentinel aborts the DOS game
 * (Error_File); here we return the full capacity instead — all levels are
 * valid, refusing to play them helps nobody.  Missing/short file → 0.
 * ----------------------------------------------------------------------- */
int level_count(int world) {
    static int cache[3] = { -1, -1, -1 };
    char path[128];
    unsigned char *data;
    int data_size = 0;
    int n, off;

    if (world < 0 || world > 2) return 0;
    if (cache[world] >= 0) return cache[world];

    /* Same path convention as game_load_level (game.c): capitalised
     * filename first, lowercase fallback (blaster.lv2 is lowercase). */
    snprintf(path, sizeof(path), ASSETS_BASE "levels/Blaster.lv%d", world);
    data = read_file_data(path, &data_size);
    if (!data) {
        snprintf(path, sizeof(path), ASSETS_BASE "levels/blaster.lv%d", world);
        data = read_file_data(path, &data_size);
    }
    if (!data) {
        cache[world] = 0;
        return 0;
    }
    if (data_size != LEVEL_FILE_SIZE) {
        free_file_data(data);
        cache[world] = 0;
        return 0;
    }

    n = 0;
    for (off = 0; off + BRICK_COUNT <= data_size; off += BRICK_COUNT) {
        if (data[off] == 0xFF) break;   /* cmp B [esi],-1 / je @@end */
        n++;
    }
    free_file_data(data);
    cache[world] = n;
    return n;
}

/* -----------------------------------------------------------------------
 * Grid helpers
 * MAIN.ASM:1700-1715 and MAIN.ASM:4880-4898
 * ----------------------------------------------------------------------- */

/* Column of brick at linear index.
 * Equivalent to MAIN.ASM: x_offset / brique_size_x (shr by 5) then used
 * as col; here derived directly as index % BRICK_COLS. */
int level_brick_col(int index) {
    return index % BRICK_COLS;
}

/* Row of brick at linear index.
 * Equivalent to MAIN.ASM: y_offset / brique_size_y (shr by 4) then *13. */
int level_brick_row(int index) {
    return index / BRICK_COLS;
}

/* Screen X of brick at linear index.
 * MAIN.ASM:4882  "mov ebx,bord_x"  then add col*brique_size_x each step. */
int level_brick_x(int index) {
    return BRICK_ORIGIN_X + level_brick_col(index) * BRICK_W;
}

/* Screen Y of brick at linear index.
 * MAIN.ASM:4883  "mov edi,bord_y"  then add brique_size_y each row. */
int level_brick_y(int index) {
    return BRICK_ORIGIN_Y + level_brick_row(index) * BRICK_H;
}

/* -----------------------------------------------------------------------
 * Brick byte decode
 * Blaster.inc:390-406
 * ----------------------------------------------------------------------- */

/* Color index 0-3 from bits 7-6.
 * Blaster.inc:393  couleur_de_brique = 0C0h
 * Shift right 6 to get 0=green, 1=blue, 2=violet, 3=orange */
int level_brick_color(unsigned char b) {
    return (b & 0xC0) >> 6;
}

/* Non-zero if type bits 5-3 are non-zero (brick has a type, i.e. is present).
 * Blaster.inc:399  type_de_brique = 038h */
int level_brick_is_special(unsigned char b) {
    return (b & 0x38) != 0 ? 1 : 0;
}

/* Hit-points from bits 4-0.
 * Blaster.inc:391  resistance_de_brique = 01Fh */
int level_brick_hp(unsigned char b) {
    return b & 0x1F;
}

int level_next(int current, int total, int demo_flag, int *victory) {
    int next = current + 1;
    if (total < 1) total = 1;
    if (victory) *victory = 0;
    if (next <= total) return next;
    if (demo_flag) return 1;
    if (victory) *victory = 1;
    return total;
}
