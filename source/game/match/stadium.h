// A stadium with its officials, its net and a crowd that sits still, read from a court pack.
#ifndef GAME_STADIUM_H
#define GAME_STADIUM_H

#include <stddef.h>

typedef enum Surface { SURFACE_HARD, SURFACE_CLAY, SURFACE_GRASS } Surface;

// After draw_open; takes the place of the one before. bytes must stay in memory, 4-byte aligned. 0: not a stadium.
int stadium_open(const void *bytes, size_t size);
Surface stadium_surface(void);

// What changes in it. The pictures are the graphics card's.
typedef struct StadiumLive {
    unsigned speed_board, score_board;
    int tick; // signs with a line of text that wanders go by it
} StadiumLive;

void stadium_draw(const StadiumLive *live); // everything but the net; before the players
void stadium_draw_net(void);                // after everything that can be seen through it

#endif
