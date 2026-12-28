#include "memory.h"

#include <stdlib.h>

typedef struct Block {
    struct Block *next;
    max_align_t begin[];
} Block;

void *keep(Memory *m, size_t count, size_t size)
{
    Block *b = calloc(1, sizeof *b + count * size);
    if (!b) return NULL;
    b->next = m->newest;
    m->newest = b;
    return b->begin;
}

void forget_all(Memory *m)
{
    while (m->newest) {
        Block *b = m->newest;
        m->newest = b->next;
        free(b);
    }
}
