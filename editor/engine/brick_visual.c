#include "brick_visual.h"

BrickVisual brick_visual(const Brick *b, int editor, int frame) {
    BrickVisual r = {66, 95 + 17 * b->color};
    if (b->type == BRICK_INDESTRUCTIBLE) {
        r.x = 585;
        r.y = 29 + 17 * b->color;
        /* An impact adds five 68-row offsets. The ASM decrements once
         * before drawing, so the first visible frame is offset four. */
        if (!editor && b->reflet_timer > 1) r.y += 68 * (b->reflet_timer - 1);
    } else if (b->type == BRICK_TRANSPARENT) {
        r.x = 198;
    } else if (b->type == BRICK_TELEPORTER) {
        r.x = 231;
        if (!editor) r.x += 33 * ((frame / DELAI_TELEPOD) % 6);
    } else if (b->type == BRICK_NORMAL) {
        if (editor) {
            if (b->hp_initial > 1) r.x = 33;
        } else {
            /* MAIN.ASM:4970 changes classic to multi ONLY in EDIT mode.
             * Each subsequent hit advances the classic sprite by 33. */
            int damage = b->hp_initial - b->hp;
            if (damage > 0) r.x += 33 * damage;
        }
    }
    return r;
}
