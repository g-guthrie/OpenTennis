// All recordings, and the skeleton they move.
#ifndef GAME_SHELF_H
#define GAME_SHELF_H

#include <stddef.h>

#include "correct.h"
#include "library.h"
#include "pose.h"

typedef struct Shelf {
    const Packed *recordings;
    int count; // by the library's numbers. Those that only scenes play are not there: first is NULL
    Skeleton skeleton;
    const char *const *names; // of the bones
    Build build;              // which bone is which

    void *kept;
} Shelf;

// pack: the file, from a multiple of four on; it has to stay, and so has t
bool shelf_open(Shelf *s, const Tables *t, const void *pack);
// So much of the file is there by now; 0: all. Only needed if shelf_open came before all of it was
void shelf_filled(Shelf *s, size_t size);
void shelf_close(Shelf *s);

#endif
