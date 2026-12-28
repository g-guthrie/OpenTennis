#include "step.h"

#include "../math/spot.h"

#include <float.h>
#include <stddef.h>

void lean(Layer *l, bool is_replay, float now)
{
    const Clip *c = l->clip;
    const float at = l->phase * clip_length(c) + now;
    if (c->family == FAMILY_LEAN_NONE) l->mix.by[1] = l->mix.by[2] = 0.0f;
    if (c->family != FAMILY_TURNING_JOG || is_replay || c->turn_done >= at) return;
    const float missing = within_half_turn(l->mix.by[2] - c->turn) - l->mix.by[1];
    l->mix.by[1] += within(missing, -0.05f, 0.05f);
}

static float with_freshness(const Freshness *f, float freshness) { return between(f->tired, f->fresh, freshness); }

// Clock frames for a frame of the clip. Age: frames since the layer began.
static float layer_speed(const Layer *l, const Pace *pace, float clock, float age)
{
    const Clip *c = l->clip;
    const LinkRule *r = &l->why;
    if (c->own_speed) return 1.0f;
    const ClipEvent *racket = c->swing == NO_SWING ? NULL : clip_event(c, EVENT_RACKET);
    const bool has_hit = racket && phase_to_clock(l, racket->phase) < clock;
    float speed = has_hit ? pace->follow_through : 1.0f;
    if (!r->is_given) return speed;
    if (!has_hit) speed = r->is_rush ? pace->rush : pace->other;
    if (!r->speed_kind || !r->has_freshness) return speed;
    const Freshness *f = &r->freshness;
    const float own = with_freshness(f, pace->freshness);
    if (r->speed_kind == SPEED_TRANSITION) return own;
    if (age < f->for_frames) return between(speed, own, at_least(age / f->for_frames, 0.0f));
    return age < f->for_frames + f->over ? between(own, speed, (age - f->for_frames) / f->over) : speed;
}

static void play_layers(Layer *layers, int newest, const float span[2], Walk *w)
{
    for (int i = newest;; --i) {
        Layer *l = &layers[i];
        const float age = span[0] - l->begin;
        float at[2];
        for (int k = 0; k < 2; ++k) at[k] = within(span[k] - l->begin, 0.0f, FLT_MAX);
        const bool fades = age < l->fade && i > 0;
        if (w->leans) lean(l, w->who->is_replay, at[0]);
        const float speed = layer_speed(l, w->pace, span[0], age);
        const float shown = fades ? age / l->fade : 1.0f;
        Rate rate = { 0.0f, fades ? w->left * shown : w->left };
        l->weight = rate.share;
        play_clip(l, w->who, &rate, at);
        w->frames += l->clip->speed * rate.sum * w->faster * speed;
        if (!fades) return;
        w->left *= 1.0f - shown;
        const float older = (l->older_to - l->older_from) * clip_length(l[-1].clip);
        w->faster = older == 0.0f ? 0.0f : l->fade / older;
    }
}

float play_timeline(Layer *layers, int count, const Player *who, const Pace *pace, bool leans, const float span[2])
{
    for (int i = 0; i < count; ++i) layers[i].weight = 0.0f;
    int i = count - 1;
    while (i >= 0 && !layer_covers(&layers[i], span[0])) --i;
    if (i < 0) return 0.0f;
    Walk w = { 1.0f, 0.0f, 1.0f, who, pace, leans };
    play_layers(layers, i, span, &w);
    return w.frames;
}
