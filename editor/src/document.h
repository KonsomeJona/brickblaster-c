#pragma once
#include <stddef.h>

enum { ED_COLS = 13, ED_ROWS = 30, ED_CELLS = 390, ED_LEVELS = 80,
       ED_BANK_BYTES = 31200, ED_HISTORY = 32 };
typedef struct {
    unsigned char bytes[ED_BANK_BYTES];
    int current;
} EdSnapshot;
typedef struct {
    EdSnapshot board;
    unsigned char saved[ED_BANK_BYTES];
    unsigned char clipboard[ED_CELLS];
    EdSnapshot undo[ED_HISTORY], redo[ED_HISTORY];
    int undo_count, redo_count;
} Document;

void doc_init(Document *d);
int doc_dirty(const Document *d);
int doc_count(const Document *d);
unsigned char *doc_grid(Document *d);
void doc_checkpoint(Document *d);
void doc_undo(Document *d);
void doc_redo(Document *d);
int doc_append(Document *d);
void doc_swap(Document *d);
/* Exact EDITOR.ASM brush codes; type 0..4, color 0..3. */
unsigned char doc_brush(int type, int color);
/* Import accepts 390-byte single levels or 31,200-byte original banks.
 * Failure never changes the document. Export uses a temporary file and rename. */
int doc_import(Document *d, const char *path, char *error, size_t cap);
int doc_export(Document *d, const char *path, int bank, char *error, size_t cap);
