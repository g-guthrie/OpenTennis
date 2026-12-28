#include "meet.h"
#include "place.h"
#include "../names.h"

static const float ROOT = 4.0f, TIP = 8.0f; // along the racket: from the hand to the strings; across: half of them

static Spot flipped(Spot s, bool is_far) { return is_far ? (Spot){ -s.x, s.y, -s.z } : s; }

Encounter where_to_meet(
    const Clip *clip, const Spot *spots, int stance, int racket, float mirror, Spot ball, bool is_far, int tick)
{
    Encounter m = { .ball = flipped(ball, is_far), .tick = tick };
    const Spot points = { spots[racket].x, spots[racket].y, spots[racket].z * mirror };
    m.along = points.x >= 0.0f ? points : (Spot){ -points.x, -points.y, -points.z };
    const Spot hand = spot_sub(m.ball, spot_scale(m.along, ROOT));
    const Spot recorded = spots[(short)clip->swing + stance], hit = { recorded.x, recorded.y, recorded.z * mirror };
    const Spot up = { 0.0f, 1.0f, 0.0f };
    Spot side = spot_cross(m.along, up);
    side = spot_length(side) == 0.0f ? (Spot){ 1.0f, 0.0f, 0.0f } : spot_unit(side);
    // Up or down across the strings, as far as they go, to the height the swing was recorded at.
    const Spot across = spot_scale(spot_cross(side, m.along), TIP);
    const float share = across.y == 0.0f ? 0.0f : within((hit.y - hand.y) / across.y, -1.0f, 1.0f);
    m.middle = spot_add(hand, spot_scale(across, share));
    m.stand = spot_sub(m.middle, hit);
    m.stand.y = 0.0f;
    return m;
}

void foresee_meeting(const Timeline *t, const Ahead *with, Encounter *m, Spot now, int tick, WayToMeeting *way)
{
    enum { CONTACT = NAME_EVENT_RACKET };

    const Layer *l = &t->layers[t->count - 1];
    const ClipEvent *e = l->clip->events;
    while (e->name != (uint32_t)CONTACT) ++e;
    m->clock = phase_to_clock(l, e->phase);
    way->count = m->tick - tick + 1;
    way->first_tick = tick;
    Foreseen steps[MOST_AHEAD];
    way->speed_up = foresee_until(with, t->now, m->clock, t->step, way->count, steps);
    for (int i = 0; i < way->count; ++i) {
        const Foreseen f = steps[i];
        way->at[i] = spot_add((Spot){ f.side, 0.0f, f.ahead }, now);
    }
}

// Where this swing can meet a ball that comes to `ball`.
static Spot can_meet(const SwingLimits *l, Spot ball)
{
    return l->fixed ? *l->fixed : l->room ? nearest_reach(l->room, ball) : ball;
}

bool is_calm_swing(const Library *lib, const Clip *clip)
{
    enum { CLASS = 0xA57837B2, SET = 0x10E55033, OTHER_SET = 0x94AF5EC9 };

    const uint32_t set = lib->sets[clip->setup][clip->set].name;
    return clip_class(clip) == (uint32_t)CLASS && (set == (uint32_t)SET || set == (uint32_t)OTHER_SET);
}

static float beyond(float x, float most) { return x - within(x, -most, most); }

bool bend_way(const Encounter *m, const SwingLimits *l, WayToMeeting *way, ReachMix *mix)
{
    const float FREE_SIDE = 10.0f, FREE_AHEAD = 8.0f, LOWER = 13.0f, NEAR = 225.0f;
    const float side = l->is_calm ? 1.5f : 3.5f, ahead = l->is_calm ? 2.5f : 5.0f;
    const float ticks = (float)way->count;
    const Spot off = spot_sub(m->stand, way->at[way->count - 1]);
    const Spot each = { within(beyond(off.x, FREE_SIDE) / ticks, -side, side), 0.0f,
        within(beyond(off.z, FREE_AHEAD) / ticks, -ahead, ahead) };
    const Spot left = spot_sub(off, spot_scale(each, ticks));
    bool was_lowered = false;
    Spot ball = spot_sub(m->ball, m->stand); // where the player will be
    ball.x += left.x;
    ball.z += left.z;
    for (int i = 0; i < way->count; ++i) way->at[i] = spot_add(way->at[i], spot_scale(each, (float)(i + 1)));
    ball.z *= l->mirror;
    if (l->may_frame && l->jumps && l->ceiling < 250.0f && ball.y - l->ceiling > LOWER) {
        Spot d = spot_sub(can_meet(l, ball), ball);
        d.y = 0.0f; // only how far it is over the ground
        if (spot_dot(d, d) < NEAR) {
            was_lowered = true;
            ball.y -= LOWER;
        }
    }
    if (l->room) mix_for(l->room, ball, mix);
    return was_lowered;
}
