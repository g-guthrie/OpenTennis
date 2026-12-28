// Moments and legs: a spot at a tick, and the straight way from one to another.
#ifndef GAME_LEG_H
#define GAME_LEG_H

#include "../math/spot.h"

typedef struct Leg {
    Instant from, to;
} Leg; // or a box, from its lowest corner to its highest

static inline Instant plus(Instant a, Instant b) { return (Instant){ a.x + b.x, a.y + b.y, a.z + b.z, a.tick + b.tick }; }

static inline Instant minus(Instant a, Instant b) { return (Instant){ a.x - b.x, a.y - b.y, a.z - b.z, a.tick - b.tick }; }

static inline Instant times(Instant a, float by) { return (Instant){ a.x * by, a.y * by, a.z * by, a.tick * by }; }

static inline Instant on_the_ground(Instant m) { return (Instant){ m.x, 0.0f, m.z, m.tick }; }

static inline Instant point_along(Leg l, float share) { return plus(times(minus(l.to, l.from), share), l.from); }

static inline Leg moved(Leg l, Instant by) { return (Leg){ plus(l.from, by), plus(l.to, by) }; }

static inline Leg box_around(Leg l)
{
    const Instant a = l.from, b = l.to;
    return (Leg){ { at_most(a.x, b.x), at_most(a.y, b.y), at_most(a.z, b.z), at_most(a.tick, b.tick) },
        { at_least(a.x, b.x), at_least(a.y, b.y), at_least(a.z, b.z), at_least(a.tick, b.tick) } };
}

#endif
