// What a stadium's own boards show: how fast the last serve was, and the score. They are scenes of the original like the
// screen's (screen/scene.h), painted into a picture each that stadium.h hangs up where the boards are.
#ifndef GAME_BOARDS_H
#define GAME_BOARDS_H

#include "../screen/scene.h"
#include "match.h"

typedef enum Board { SPEED_BOARD, SCORE_BOARD, BOARDS } Board;

typedef struct Boards {
    Scene *scene;
    unsigned picture[BOARDS], canvas[BOARDS]; // of the graphics card
    int speed;                                // miles per hour
    bool waits_for_serve;
    Score score; // as it is painted
    bool is_new[BOARDS];

    struct {
        int speed;
        Score score;
    } painted; // as they hang there: this does not go back when a tick is played again
} Boards;

void boards_open(Boards *b, Scene *scene, const Match *m); // after draw_open. scene: the screen's, that holds these two as well
void boards_again(Boards *b, const Match *m);              // perhaps with other players
void boards_tick(Boards *b, const Match *m);
MemoryPart boards_part(Boards *b); // what a tick changes
void boards_draw(Boards *b);       // before draw_begin: only what has changed

#endif
