// A player's animation as a whole: what plays, on what clock, the bones it comes to and the place it brings the player to.
#ifndef GAME_PERFORMER_H
#define GAME_PERFORMER_H

#include "choose.h"
#include "correct.h"
#include "overlay.h"
#include "place.h"
#include "pose.h"

typedef struct Performer {
    Timeline t;
    uint32_t tick;
    Player who;
    Pace pace;
    bool leans;
    Meeting meeting;
    Overlays overlays;
    Pose pose;     // what is played this tick...
    Travel travel; // ...how far it carries the player...
    Bones *body;
    Skeleton *skeleton; // ...and the bones
    Correct correct;
    Ground ground;
    const Packed *recordings;
    Place place;
    Standing standing;
    float tempo;  // of all clips (rules +0)
    bool is_left; // a left-hander's clips are the mirrored ones
    bool own_clock;
} Performer;

// One tick: the clock goes on, the layers are played, the bones laid and corrected, and layers that are over go.
void play_tick(Performer *p);

#endif
