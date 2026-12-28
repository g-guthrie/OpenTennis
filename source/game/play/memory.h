// Memory that is freed all at once: what the texts say about the game stays as long as the match.
#ifndef GAME_MEMORY_H
#define GAME_MEMORY_H

#include <stddef.h>

typedef struct Memory {
    struct Block *newest;
} Memory;

void *keep(Memory *m, size_t count, size_t size); // zeros; NULL when there is no room
void forget_all(Memory *m);

#endif
