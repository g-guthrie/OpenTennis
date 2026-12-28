// What stands on the screen during a point: the score, both players' names and stamina, the icon of a shot, and the word for its timing.
// The pictures and their movements are the original's scenes (screen/scene.h); when each of them comes, goes and changes is its code's and its
// scripts'.
// The scenes hold one thing more, an arrow on three bars called PressHold. Nothing in the original ever asks for it: a serve has the ring.
#ifndef GAME_DISPLAY_H
#define GAME_DISPLAY_H

#include "../screen/scene.h"
#include "draw.h"
#include "match.h"
#include "shot_shown.h"

typedef enum DisplayMode { SHOW_ALWAYS, SHOW_UNTIL_SERVE, SHOW_NEVER } DisplayMode;

typedef struct Display {
    Scene *scene;
    ShotShown shot; // of the player at the keys
    DisplayMode bars, scoreboard;
    bool shows_bars, shows_names;
    int stamina[2];               // the frame of each bar
    int score_fade;               // ticks faded out since the toss
    int points[2], games, server; // as the panel shows them
} Display;

int display_open(Display *d, const void *file, size_t size, const Match *m); // 0: the file is damaged
void display_again(Display *d, const Match *m);                              // the point begins anew, perhaps with others
void display_logo(Display *d, bool shows); // the original has its name on the panel; ours leaves it out unless asked
void display_tick(Display *d, const Match *m);
void display_draw(Display *d, const Match *m, const Camera *camera, int width, int height);

#endif
