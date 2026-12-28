// What the screen tells a player of his shot: the icon that fills while he holds the button, and the word for his timing.
// Held long it is a ring that fills, for power; tapped it is a target, for control; in between there is nothing to see.
#ifndef GAME_SHOT_SHOWN_H
#define GAME_SHOT_SHOWN_H

#include "../play/court.h"
#include "../screen/scene.h"

#define SHOT_ICON "Icon1"
#define SHOT_WORD "Timing"

typedef enum IconState { ICON_NONE, ICON_WAITS, ICON_SERVE_WAITS, ICON_FILLS, ICON_SHOWN, ICON_FADES } IconState;

typedef struct ShotShown {
    Scene *scene;
    IconState icon;
    bool is_serve, is_target;
    int frame; // of the ring, up to 64: full
    int fades; // ticks until the icon has gone
    bool was_held, was_let_go;
} ShotShown;

void shot_shown_open(ShotShown *d, Scene *scene);
void shot_shown_again(ShotShown *d);                                                       // nothing of the shot before is left
void shot_shown_tick(ShotShown *d, const CourtPlayer *a, bool other_struck, bool is_over); // is_over: the point

#endif
