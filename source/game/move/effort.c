#include "effort.h"

void learn_habit(Habit *h, Spot place, unsigned tick, bool somebody_hits, bool own_side_waits)
{
    const float HALF = 0.5f, SHARE = 0.1f;
    bool starts_anew = true;
    if (tick > (unsigned)h->since) {
        const Spot d = spot_sub(h->from, place);
        const float square = spot_dot(d, d);
        const float speed = sqrtf(square) / (float)(tick - (unsigned)h->since);
        const bool is_fast = speed > (own_side_waits ? h->back : h->to_the_ball) * HALF;
        if (is_fast) h->has_run = true;
        bool learns_back, learns_to;
        if (somebody_hits) {
            learns_to = own_side_waits;
            learns_back = !own_side_waits;
        } else {
            const bool slows = speed < (own_side_waits ? h->back : h->to_the_ball) * HALF;
            learns_back = slows && own_side_waits;
            learns_to = slows && !own_side_waits;
        }
        starts_anew = somebody_hits || h->has_run;
        if (h->has_run && learns_back) h->back = between(h->back, speed, SHARE);
        if (h->has_run && learns_to) h->to_the_ball = between(h->to_the_ball, speed, SHARE);
    }
    if (starts_anew) {
        h->since = (int)tick;
        h->has_run = false;
        h->from = place;
    }
}

bool haste_to(Haste *h, Spot place, bool is_far, Spot goal, int ticks_to_ball, float busy)
{
    const float TO_SPEED = 0.6f;
    const int ticks = ticks_to_ball - (int)busy; // cm a tick to m/s
    if (ticks < 0) return false;
    const Spot own = own_view(place, is_far);
    h->distance = hypotf(own.x - goal.x, own.z - goal.z);
    h->speed = h->distance / (ticks ? (float)ticks : 1.0f) * TO_SPEED;
    return true;
}

Haste shot_pace(Spot from, Spot to, int ticks)
{
    const float SECONDS = 0.016666668f, METRES = 0.01f;
    const float time = (float)ticks * SECONDS, way = spot_apart(from, to) * METRES;
    return (Haste){ way, way / (time == 0.0f ? 1.0f : time) };
}

float stick_burst(const Push *newest, int count)
{
    float sum = 0, now = 0;
    for (int i = 0; i < count || i == 0; ++i) {
        const float far = newest[i].strength;
        if (i)
            sum += far;
        else
            now = far;
    }
    return now - sum / (float)(count - 1);
}
