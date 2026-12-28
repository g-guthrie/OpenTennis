#include "arc.h"

static const float TO_KMH = 0.036f;

static float slows_by(const Arc *a) { return a->drag / a->mass; } // a second

// The speed at which nothing changes any more.
static Spot steady(const Arc *a)
{
    return (Spot){ a->force.x / a->drag, (a->force.y - a->mass * a->gravity) / a->drag, a->force.z / a->drag };
}

// How long a ball without any other force would take for the way it gets in t against the air.
static float seconds_worth(const Arc *a, float t) { return -expm1f(-slows_by(a) * t) / slows_by(a); }

Spot arc_after(const Arc *a, Spot from, Spot speed, float t)
{
    const Spot s = steady(a);
    return spot_add(from, spot_add(spot_scale(s, t), spot_scale(spot_sub(speed, s), seconds_worth(a, t))));
}

Spot arc_speed_after(const Arc *a, Spot speed, float t)
{
    const Spot s = steady(a);
    return spot_add(s, spot_scale(spot_sub(speed, s), expf(-slows_by(a) * t)));
}

Spot arc_launch(const Arc *a)
{
    const Spot s = steady(a), way = spot_sub(spot_sub(a->to, a->from), spot_scale(s, a->seconds));
    return spot_add(s, spot_scale(way, 1.0f / seconds_worth(a, a->seconds)));
}

float arc_launch_kmh(const Arc *a) { return spot_length(arc_launch(a)) * TO_KMH; }

// The slowest launch is the one that lands at a right angle to it.
float arc_launch_slows(const Arc *a)
{
    const Spot launch = arc_launch(a);
    return spot_dot(launch, arc_speed_after(a, launch, a->seconds));
}

float arc_top(const Arc *a)
{
    const Spot speed = arc_launch(a);
    const float when = log1pf(-speed.y / steady(a).y) / slows_by(a);
    return arc_after(a, a->from, speed, when).y - a->to.y;
}

float arc_height_at_net(const Arc *a)
{
    enum { HALVINGS = 20 };

    const Spot speed = arc_launch(a);
    float before = 0.0f, past = a->seconds;
    Spot at = a->from;
    for (int i = 0; i < HALVINGS; ++i) {
        const float t = 0.5f * (before + past);
        at = arc_after(a, a->from, speed, t);
        if (at.x * a->from.x > 0.0f)
            before = t;
        else
            past = t;
    }
    return at.y - a->to.y;
}
