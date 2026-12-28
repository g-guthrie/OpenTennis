// What a player is doing right now, such as aiming or receiving: a list of labels, each held by everybody who asked for it.
#ifndef GAME_LABELS_H
#define GAME_LABELS_H
#include <stdbool.h>
#include <stdint.h>

typedef struct Label {
    uint32_t name;
} Label; // has_part: there is something that begins and ends with it

// Both return the label that begins (ends) now, or -1. Without a part to it, or not on the list, nothing happens.
#endif
