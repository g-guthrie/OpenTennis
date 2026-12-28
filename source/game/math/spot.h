// Places on and over the court, and the arithmetic everybody needs.
#ifndef GAME_SPOT_H
#define GAME_SPOT_H

#include <math.h>
#include <stdbool.h>

typedef struct Spot {
    float x, y, z;
} Spot; // y is up

typedef struct Instant {
    float x, y, z, tick;
} Instant; // a spot, and when

static const float HALF_TURN = 3.14159274f, QUARTER_TURN = 1.57079637f, DEGREE = 0.0174532925f; // radians

// Where x is no number (a clip of one frame divides by nothing), at_least gives the limit.
static inline float at_least(float x, float least) { return x >= least ? x : least; }

static inline float at_most(float x, float most) { return x >= most ? most : x; }

static inline float within(float x, float least, float most) { return at_most(at_least(x, least), most); }

static inline float as_share(float x) { return within(x, 0.0f, 1.0f); }

// `share` of the way from one to the other.
static inline float between(float from, float to, float share) { return from + (to - from) * share; }

// The angle whose cosine is x, also where rounding has brought x a little past 1.
static inline float arc_cosine(float x) { return acosf(within(x, -1.0f, 1.0f)); }

// An angle within half a turn either way.
static inline float within_half_turn(float angle)
{
    const float a = angle >= HALF_TURN ? angle - 2.0f * HALF_TURN : angle;
    return a >= -HALF_TURN ? a : a + 2.0f * HALF_TURN;
}

static inline Spot spot_add(Spot a, Spot b) { return (Spot){ a.x + b.x, a.y + b.y, a.z + b.z }; }

static inline Spot spot_sub(Spot a, Spot b) { return (Spot){ a.x - b.x, a.y - b.y, a.z - b.z }; }

static inline Spot spot_scale(Spot a, float k) { return (Spot){ a.x * k, a.y * k, a.z * k }; }

static inline float spot_dot(Spot a, Spot b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static inline Spot spot_cross(Spot a, Spot b)
{
    return (Spot){ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}

// `share` of the way from one to the other; and so far from a spot in a direction.
static inline Spot spot_between(Spot a, Spot b, float share) { return spot_add(a, spot_scale(spot_sub(b, a), share)); }

static inline Spot spot_along(Spot from, Spot way, float far) { return spot_add(from, spot_scale(way, far)); }

static inline Spot spot_flat(Spot s) { return (Spot){ s.x, 0.0f, s.z }; } // on the ground below

static inline float spot_length(Spot s) { return sqrtf(spot_dot(s, s)); }

static inline float spot_apart(Spot a, Spot b) { return spot_length(spot_sub(a, b)); }

// The same way, of length 1; nothing stays nothing.
static inline Spot spot_unit(Spot s)
{
    const float length = spot_length(s);
    return length > 0.0f ? spot_scale(s, 1.0f / length) : s;
}

// Turned about the upright.
static inline Spot spot_turned(Spot s, float angle)
{
    const float sine = sinf(angle), cosine = cosf(angle);
    return (Spot){ s.x * cosine + s.z * sine, s.y, s.z * cosine - s.x * sine };
}

#endif
