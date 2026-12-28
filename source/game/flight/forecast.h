// What the players know of a ball the moment it is hit: its whole way until the second bounce, tick by tick.
// It is the same flight run ahead on a copy. Of a ball that will clip the cord they see one that flies over it.
#ifndef GAME_FORECAST_H
#define GAME_FORECAST_H

#include "fly.h"
#include "ticks.h"

enum { LONGEST_WAY = 600, NOT_KNOWN = -1 };

typedef enum Phase { RISING, FALLING, RISING_AGAIN, LAST_FALL, PHASES } Phase; // before the bounce, and after it

typedef struct BallMoment {
    Spot at, speed;
    float lift;
    int tick;
    Phase phase;
} BallMoment; // cm; tick of the match

typedef struct WayStretch {
    int first, last;
} WayStretch; // of moments; highest: cm, 0 for the last one

typedef struct Forecast {
    BallMoment moment[LONGEST_WAY];
    int count; // none for a ball that stays on its own side. Moments and stretches of the ball before stay behind these: do not wipe them, ball_ticks may read one
    WayStretch stretch[PHASES];
    Spot beyond[3];                          // beyond: the three ticks after the last moment
    int net_at, out_at, bounces_at, dead_at; // ticks of the match
} Forecast;

void forecast(Forecast *w, Flight ball, const ShotKind *k, bool sees_cord); // from where it is well over the net

void flight_over_net(Flight *b, const ShotKind *k); // until it is well over it
void flight_to_bounce(Flight *b, const ShotKind *k);

// When things happen to the ball in play, for all who wait for them. NEVER where it is not known.
typedef struct BallTicks {
    int called, net, let, from, bounces, ends;
} BallTicks; // 176, 184, 192, 200, 208, 216, 224, 232; called: seen to be out

// is_seen: the calls are left as they were; if not, the ball's mode becomes `mode` here, which is the caller's to do
void ball_ticks(BallTicks *t, const Forecast *w, const Flight *b, int now, bool is_seen, bool is_serve);

#endif
