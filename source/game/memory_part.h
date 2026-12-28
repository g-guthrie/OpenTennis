// Memory that changes while a match is played. Whoever owns some lists it, so that the match can be kept and put back (match/online.h).
#ifndef GAME_MEMORY_PART_H
#define GAME_MEMORY_PART_H

#include <stddef.h>

typedef struct MemoryPart {
    void *at;
    size_t size;
} MemoryPart;

#endif
