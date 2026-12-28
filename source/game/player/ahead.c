#include "ahead.h"
#include "../math/spot.h"
#include "../names.h"

static int at_most_int(int x, int most) { return x < most ? x : most; }

int ways_ahead(const Timeline *t, const Ahead *with, Layer *spare, FeetAhead *ways, int most)
{
    Timeline copy = *t;
    copy.layers = spare;
    for (int i = 0; i < t->count; ++i) {
        spare[i] = t->layers[i];
        spare[i].weight = 0.0f;
    }
    Player who = *with->who;
    who.is_replay = true; // no swing with its corrections
    Ahead a = *with;
    a.who = &who;
    a.layers = spare;

    const int count = at_most_int(most, t->count);
    for (int i = count - 1; i >= 0; --i) {
        if (i < count - 1) {
            copy.count = at_most_int(copy.count, i + 1);
            settle_layers(&copy);
        }
        a.count = copy.count;
        ways[i].count = foresee(&a, t->now, at_most_int(ways[i].most, MOST_STEPS), ways[i].at, ways[i].clocks);
    }
    return count;
}

static float time_until(const Layer *l, float phase, float now) { return clock_at(l, phase) - now; }

static int frames_until(const Layer *l, float phase, float now) { return (int)time_until(l, phase, now); }

int frames_to_last_door(const Timeline *t)
{
    const uint32_t filled_in = NAME_MISS; // nobody asked for it
    const Layer *l = &t->layers[current_layer(t)];
    if (l->clip->swing == NO_SWING || l->why.set == filled_in || l->clip->door_count < 2) return NO_FRAMES;
    return frames_until(l, l->clip->doors[l->clip->door_count - 1].from, t->now);
}

float frames_to_leave(const Timeline *t)
{
    const int i = swing_layer(t);
    if (i == NO_LAYER || t->layers[i].clip->door_count != 2) return 0.0f;
    return at_least(time_until(&t->layers[i], t->layers[i].clip->doors[1].from, t->now), 0.0f);
}

int frames_to_leave_last(const Timeline *t)
{
    int i = t->count - 1;
    while (i >= 0 && t->layers[i].clip->door_count != 2) --i;
    return i < 0 || current_layer(t) > i ? NO_FRAMES : frames_until(&t->layers[i], t->layers[i].clip->doors[1].from, t->now);
}

bool find_tag(const TagGroup *groups, int count, uint32_t group, uint32_t tag, Tag *out)
{
    for (int i = 0; i < count; ++i) {
        if (groups[i].name != group) continue;
        for (int k = 0; k < groups[i].count; ++k)
            if (groups[i].tags[k] == tag) {
                *out = (Tag){ i, 1u << k };
                return true;
            }
        return false;
    }
    return false;
}
