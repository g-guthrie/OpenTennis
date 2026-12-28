#include "timeline.h"

#include "../math/spot.h"

#include <stddef.h>

float phase_to_clock(const Layer *l, float phase) { return within(clock_at(l, phase), l->begin, l->end); }

float clock_to_phase(const Layer *l, float now)
{
    return within((now - l->begin) / clip_length(l->clip) + l->phase, l->phase, 1.0f);
}

const ClipEvent *clip_event(const Clip *c, uint32_t name)
{
    for (int i = 0; i < c->event_count; ++i)
        if (c->events[i].name == name) return &c->events[i];
    return NULL;
}

bool layer_covers(const Layer *l, float now) { return l->begin <= now && now <= l->end; }

int first_layer_at(const Layer *layers, int count, float now)
{
    for (int i = 0; i < count; ++i)
        if (layer_covers(&layers[i], now)) return i;
    return NO_LAYER;
}

int newest_layer_showing(const Layer *layers, int count, float now)
{
    for (int i = count - 1; i >= 0; --i)
        if (layers[i].weight != 0.0f && layer_covers(&layers[i], now)) return i;
    return NO_LAYER;
}

bool layers_cover(const Layer *layers, int count, float now)
{
    return count && layers[0].begin <= now && now <= layers[count - 1].end;
}

int swing_layer(const Timeline *t)
{
    int i = t->count - 1;
    while (i >= 0 && t->layers[i].clip->swing == NO_SWING) --i;
    return i;
}

// The newest that shows, but a swing that is still to come is not passed over, and neither is what leads up to it.
int current_layer(const Timeline *t)
{
    const int showing = newest_layer_showing(t->layers, t->count, t->now);
    int swing = swing_layer(t);
    if (t->count - 1 <= swing) swing = t->count - 1;
    return swing <= showing ? showing : swing;
}

int current_serial(const Timeline *t)
{
    const int i = current_layer(t);
    return i == NO_LAYER ? -1 : t->layers[i].serial;
}

float toss_time(const Timeline *t, float usual)
{
    const int i = current_layer(t);
    return i == NO_LAYER || t->layers[i].clip->toss < 0.0f ? usual : t->layers[i].clip->toss;
}

float clock_step(const Timeline *t, bool own_clock) { return own_clock ? t->step : 1.0f; }

void hurry_to_meet(const Meeting *m, const Timeline *t, uint32_t tick, float *step)
{
    if (tick < m->first_tick || tick > m->last_tick) return;
    if (first_layer_at(t->layers, t->count, t->now) != swing_layer(t)) {
        *step *= m->hurry;
        return;
    }
    // Only the swing is left: the rest of the way in equal steps.
    const int left = m->contact_tick - (int)tick;
    if (left >= 0) *step = (m->contact - t->now) / (float)(left + 1);
}

static float length_or_one(const float span[2])
{
    const float length = span[1] - span[0];
    return length == 0.0f ? 1.0f : length;
}

void span_within(const float whole[2], const float part[2], float out[2])
{
    for (int i = 0; i < 2; ++i) out[i] = (part[i] - whole[0]) / length_or_one(whole);
}

void span_mapped(const float whole[2], const float part[2], float span[2])
{
    float share[2];
    const float from = span[0], to = span[1];
    span_within(whole, part, share);
    for (int i = 0; i < 2; ++i) span[i] = between(from, to, share[i]);
}

// Lays the layers out along the clock, each from where the one before it says it is due.
void settle_layers(Timeline *t)
{
    for (int i = 0; i < t->count; ++i) {
        Layer *l = &t->layers[i], *older = i ? l - 1 : NULL;
        l->begin = older ? phase_to_clock(older, l->older_from) : 0.0f;
        l->end = clock_at(l, 1.0f);
        l->fade = (l->phase_to - l->phase) * clip_length(l->clip);
        if (older) older->end = l->fade + l->begin;
    }
    if (t->count) t->end = t->layers[t->count - 1].end;
}

// Layers that no longer show go, and the clock counts from the oldest that is left.
void drop_played(Timeline *t, Meeting *m)
{
    int gone = 0;
    while (gone < t->count && t->layers[gone].weight <= 0.01f) ++gone;
    if (gone) {
        const float before = t->layers[gone < t->count ? gone : gone - 1].begin;
        t->now -= before;
        m->contact -= before;
        t->count -= gone;
        for (int i = 0; i < t->count; ++i) t->layers[i] = t->layers[i + gone];
    }
    settle_layers(t);
}
