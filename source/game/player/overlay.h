// Still recordings laid over whatever is played, one at a time for each stretch of a clip. The new one comes in as the
// old one goes.
#ifndef GAME_OVERLAY_H
#define GAME_OVERLAY_H

#include "motion.h"

enum { CLIP_WHOLE = 65535 };

typedef struct OverlayKey {
    int recording, at;
} OverlayKey; // from here on; 0 the first frame, CLIP_WHOLE the last

typedef struct Overlay {
    int recording;
    float share;
} Overlay;

enum { MOST_OVERLAYS = 16 };

typedef struct Overlays {
    Overlay list[MOST_OVERLAYS];
    int count, most;
} Overlays; //

void play_overlays(Overlays *o, const Layer *layers, int count, float now, Pose *pose);

#endif
