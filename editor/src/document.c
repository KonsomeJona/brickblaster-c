#include "document.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#endif

void doc_init(Document *d) {
    memset(d, 0, sizeof(*d));
    memset(d->board.bytes, 0xff, ED_BANK_BYTES);
    memset(d->board.bytes, 0, ED_CELLS);
    memcpy(d->saved, d->board.bytes, ED_BANK_BYTES);
}
int doc_dirty(const Document *d) { return memcmp(d->saved, d->board.bytes, ED_BANK_BYTES) != 0; }
int doc_count(const Document *d) {
    int n = 0;
    while (n < ED_LEVELS && d->board.bytes[n * ED_CELLS] != 0xff) n++;
    return n;
}
unsigned char *doc_grid(Document *d) { return d->board.bytes + d->board.current * ED_CELLS; }
static void push(EdSnapshot *stack, int *count, const EdSnapshot *s) {
    if (*count == ED_HISTORY) {
        memmove(stack, stack + 1, (ED_HISTORY - 1) * sizeof(*stack));
        --*count;
    }
    stack[(*count)++] = *s;
}
void doc_checkpoint(Document *d) {
    push(d->undo, &d->undo_count, &d->board);
    d->redo_count = 0;
}
void doc_undo(Document *d) {
    if (!d->undo_count) return;
    push(d->redo, &d->redo_count, &d->board);
    d->board = d->undo[--d->undo_count];
}
void doc_redo(Document *d) {
    if (!d->redo_count) return;
    push(d->undo, &d->undo_count, &d->board);
    d->board = d->redo[--d->redo_count];
}
int doc_append(Document *d) {
    int n = doc_count(d);
    if (n == ED_LEVELS) return 0;
    doc_checkpoint(d);
    memset(d->board.bytes + n * ED_CELLS, 0, ED_CELLS);
    d->board.current = n;
    return 1;
}
void doc_swap(Document *d) {
    unsigned char tmp[ED_CELLS];
    doc_checkpoint(d);
    memcpy(tmp, doc_grid(d), ED_CELLS);
    memcpy(doc_grid(d), d->clipboard, ED_CELLS);
    memcpy(d->clipboard, tmp, ED_CELLS);
}
unsigned char doc_brush(int type, int color) {
    static const unsigned char codes[] = {0x21, 0x24, 0x08, 0x11, 0x18};
    if (type < 0 || type > 4 || color < 0 || color > 3) return 0;
    return (unsigned char)(codes[type] | (color << 6));
}
static int fail(char *error, size_t cap, const char *message) {
    snprintf(error, cap, "%s", message);
    return 0;
}
int doc_import(Document *d, const char *path, char *error, size_t cap) {
    unsigned char data[ED_BANK_BYTES + 1];
    FILE *f = fopen(path, "rb");
    if (!f) return fail(error, cap, strerror(errno));
    size_t n = fread(data, 1, sizeof(data), f);
    int bad = ferror(f);
    fclose(f);
    if (bad) return fail(error, cap, "Lecture du fichier impossible.");
    if (n != ED_CELLS && n != ED_BANK_BYTES)
        return fail(error, cap, "Taille invalide : 390 ou 31200 octets attendus.");
    if (data[0] == 0xff)
        return fail(error, cap, "Ce fichier commence par un emplacement inutilise (FF).");
    /* Preserve every imported byte, including unused slots and unusual bricks. */
    doc_checkpoint(d);
    if (n == ED_BANK_BYTES) {
        memcpy(d->board.bytes, data, n);
        d->board.current = 0;
        memcpy(d->saved, data, n);
    } else memcpy(doc_grid(d), data, n);
    return 1;
}
int doc_export(Document *d, const char *path, int bank, char *error, size_t cap) {
    size_t len = strlen(path);
    char *tmp = malloc(len + 5);
    if (!tmp) return fail(error, cap, "Memoire insuffisante.");
    memcpy(tmp, path, len);
    memcpy(tmp + len, ".tmp", 5);
    /* Exclusive creation prevents clobbering a pre-existing temporary file. */
    FILE *f = fopen(tmp, "wbx");
    if (!f) { free(tmp); return fail(error, cap, strerror(errno)); }
    size_t n = bank ? ED_BANK_BYTES : ED_CELLS;
    int ok = fwrite(bank ? d->board.bytes : doc_grid(d), 1, n, f) == n;
    if (fclose(f) != 0) ok = 0;
    if (ok) {
#ifdef _WIN32
        ok = MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
        ok = rename(tmp, path) == 0;
#endif
    }
    if (!ok) {
        remove(tmp);
        free(tmp);
        return fail(error, cap, "Export impossible : verifier le dossier et les droits.");
    }
    free(tmp);
    if (bank) memcpy(d->saved, d->board.bytes, ED_BANK_BYTES);
    return 1;
}
