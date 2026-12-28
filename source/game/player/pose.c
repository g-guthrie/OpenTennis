#include "pose.h"

void lay_pose(const Pose *p, const Packed *recordings, Bones *body)
{
    if (!p->count) {
        bones_to_rest(body);
        return;
    }
    Mixed m[sizeof p->playing / sizeof *p->playing];
    int count = 0;
    for (int i = 0; i < p->count; ++i) {
        const Playing *q = &p->playing[i];
        const Packed *of = &recordings[q->recording];
        const Recorded *r = of->first;
        float at = q->from;
        if (of->split > 0.0f) {
            if (at < of->split)
                at = at / of->split;
            else {
                at = (at - of->split) / (1.0f - of->split);
                r = of->rest;
            }
        }
        if (r) m[count++] = (Mixed){ r, at, q->share, q->lean };
    }
    mix_recordings(m, count, body);
}

static Spot path_spot(const Recorded *r, float seconds)
{
    if (seconds >= r->path_seconds) return r->path[r->path_count - 1];
    const float at = seconds * ((float)(r->path_count - 1) / r->path_seconds);
    const int i = (int)at;
    const float past = at - (float)i;
    const Spot *p = &r->path[i];
    return spot_add(p[0], spot_scale(spot_sub(p[1], p[0]), past));
}

Travel travel_of_streamed(const Ground *g, const Packed *recordings, const Pose *pose)
{
    Travel t = { 0.0f, 0.0f, 0.0f };
    for (int i = 0; i < pose->count; ++i) {
        const Playing *q = &pose->playing[i];
        if (g->recordings[q->recording].length >= 0.0f) {
            const PathPoint by = travel_between(g, q->recording, q->to, q->from);
            t.side += by.side;
            t.ahead += by.ahead;
            continue;
        }
        const Recorded *r = recordings[q->recording].first;
        if (!r || !r->path) continue;
        const Spot a = path_spot(r, r->seconds * q->to), b = path_spot(r, r->seconds * q->from);
        t.side += b.x - a.x;
        t.ahead += b.z - a.z;
    }
    t.ahead *= g->mirror;
    t.turn *= g->mirror;
    return t;
}
