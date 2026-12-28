#include "start.h"

#include "../math/spot.h"
#include "../names.h"

#include <stddef.h>

enum {
    CLASS_BY_DOOR = (int)0xA57837B2,
    EVENT_ENTER = (int)NAME_START_ANIMATION,
    EVENT_LOOP_FROM = (int)NAME_CYCLE_IN,
    EVENT_LOOP_TO = (int)NAME_CYCLE_OUT,
    EVENT_MEET = NAME_EVENT_RACKET,
};

static const float SHORTEST = 20.0f, LONGEST = 30.0f, TO_CONTACT = 16.0f, FEET_CLOSE = 0.05f;

uint32_t clip_class(const Clip *c)
{
    for (int i = 0; i < c->class_count; ++i) {
        const ClassRange *r = &c->classes[i];
        if (r->first <= c->index && c->index < r->first + r->count) return r->name;
    }
    return 0;
}

Layer *newest_layer(const Timeline *t) { return t->count ? &t->layers[t->count - 1] : NULL; }

static void pick_reach(Starting *s, const Motion *m)
{
    if (m->kind != MOTION_REACH) return;
    const ReachInfo *i = &s->infos[m->meets + s->stance];
    Reach *r = s->reach;
    r->is_picked = true;
    r->motion = m;
    r->base = i->base;
    r->met = i->met;
    r->from = i->from;
    r->to = i->to;
}

static void put_on_top(Starting *s, const Clip *c, float older_from, float older_to, float phase, float phase_to)
{
    Layer *l = &s->t->layers[s->t->count++];
    *l = (Layer){ .clip = c,
        .motion = c->motion,
        .older_from = older_from,
        .older_to = older_to,
        .phase = phase,
        .phase_to = phase_to,
        .serial = s->next_serial++ };
    pick_reach(s, c->motion);
    settle_layers(s->t);
}

// The change begins at these phases of the old and the new clip and takes so many frames.
static void change(Starting *s, const Clip *c, float leave, float enter, float frames)
{
    const Layer *old = newest_layer(s->t);
    const float leave_to = old ? leave + frames / clip_length(old->clip) : 0.0f;
    put_on_top(s, c, as_share(leave), as_share(leave_to), as_share(enter), as_share(enter + frames / clip_length(c)));
}

// At full stretch he still slides when the recording lets the feet go: these are never cut short. (Swing_Volley_..._Reach_...)
static bool is_full_stretch(const Clip *volley)
{
    static const uint32_t REACHES[] = {
        0x3DB1D612,
        0x3E89FAD3,
        0x455EE1DE,
        0x498ECA45,
        0x59A68558,
        0x680F356A,
        0x8CA1EF1E,
        0x92BC6186,
        0x9718E042,
        0xA780AB69,
        0xC0AFD4E2,
        0xDF3007B4,
        0xEA53564A,
        0xF10664D0,
    };
    for (size_t i = 0; i < sizeof REACHES / sizeof *REACHES; ++i)
        if (volley->name == REACHES[i]) return true;
    return false;
}

// The phase from which a swing may be left: where the recording opens the door, for a volley somewhat sooner.
static float swing_ends(const Starting *s, const Clip *swing, const Door *out)
{
    enum { FOREHAND_VOLLEYS = 6, BACKHAND_VOLLEYS = 7 }; // sets of recordings

    const ClipEvent *hit = clip_event(swing, EVENT_MEET);
    const bool is_volley = swing->set == FOREHAND_VOLLEYS || swing->set == BACKHAND_VOLLEYS;
    const float cuts = is_volley ? s->cuts_volley : s->cuts_stroke;
    if (!hit || cuts <= 0.0f || is_full_stretch(swing)) return out->from;
    return out->from - cuts * at_least(out->from - hit->phase, 0.0f);
}

static void start_after_swing(Starting *s, const Clip *c, const Door *out, const Door *in)
{
    const Layer *old = newest_layer(s->t);
    const float now = clock_to_phase(old, s->t->now), leave = at_least(now, swing_ends(s, old->clip, out)),
                length = clip_length(old->clip);
    const float usual = at_least(now, out->from); // leaving sooner makes the change no longer
    const float frames = within(as_share(out->best - usual) * length + SHORTEST, SHORTEST, LONGEST);
    change(s, c, leave, in->from, frames);
}

static void start_by_door(Starting *s, const Clip *c, const Door *out, const Door *in, bool at_once, bool to_the_end)
{
    const Layer *old = newest_layer(s->t);
    const float length = clip_length(old->clip), new_length = clip_length(c);
    const float now = clock_to_phase(old, s->t->now);
    float leave = at_least(now, out->from);
    if (!at_once) leave = at_least(leave, out->best);
    float left, room;
    if (clip_class(c) == (uint32_t)CLASS_BY_DOOR) {
        left = (1.0f - leave) * length;
        room = (1.0f - in->best) * new_length;
    } else {
        left = (door_end(out) - leave) * length;
        room = ((in->length - in->best) + in->from) * new_length;
    }
    const float frames = at_most(at_most(left, s->rules->most), room);
    change(s, c, leave, to_the_end ? door_end(in) - frames / new_length : at_least(in->from, in->best), frames);
}

// The part of the feet's cycle a door covers from phase x on. One that passes the cycle's end goes from `from` round to `to`.
typedef struct Feet {
    float from, to;
    bool goes_round;
} Feet;

static const Feet NO_FEET = { 3.0f, 2.0f, false }, ALL_FEET = { 0.0f, 1.0f, false };

static float feet_at(const CyclePart *p, float x) { return between(p->at_from, p->at_to, (x - p->from) / (p->to - p->from)); }

static float phase_at(const CyclePart *p, float feet)
{
    return between(p->from, p->to, (feet - p->at_from) / (p->at_to - p->at_from));
}

static Feet door_feet(const Door *d, float x)
{
    if (x > door_end(d)) return NO_FEET;
    int i = 0;
    while (i < d->cycle_count && x > d->cycle[i].to) ++i;
    const int left = d->cycle_count - i;
    if (left < 1) return NO_FEET;
    const CyclePart *p = &d->cycle[i];
    const float from = x > d->from ? feet_at(p, x) : p->at_from;
    if (left == 1) return (Feet){ from, p->at_to, false };
    return left == 2 && p[1].at_to < from ? (Feet){ from, p[1].at_to, true } : ALL_FEET;
}

// The first moment from `leave` on at which the feet are where a clip can begin that wants them so. feet: where they are then.
static float leaves_in_step(const Door *out, Feet wanted, float leave, float *feet)
{
    *feet = out->cycle_at;
    for (int i = 0; i < out->cycle_count; ++i) {
        const CyclePart *p = &out->cycle[i];
        if (leave > p->to) continue;
        const float x = at_least(leave, p->from), at = feet_at(p, x);
        if (wanted.goes_round && at <= wanted.to) {
            *feet = at;
            return x;
        }
        if (wanted.from > p->at_to || (!wanted.goes_round && at > wanted.to)) continue;
        *feet = at_least(at, wanted.from);
        return phase_at(p, *feet);
    }
    return leave;
}

static bool passes(const CyclePart *p, float feet) { return p->at_from <= feet + FEET_CLOSE && feet - FEET_CLOSE <= p->at_to; }

// Where the new clip has the feet there: the first time, or the last.
static float enters_in_step(const Door *in, float feet, bool at_last)
{
    if (at_last) {
        for (int i = in->cycle_count - 1; i >= 0; --i) {
            const CyclePart *p = &in->cycle[i];
            if (passes(p, feet)) return phase_at(p, within(feet, p->at_from, p->at_to));
        }
        return door_end(in);
    }
    for (int i = 0; i < in->cycle_count; ++i) {
        const CyclePart *p = &in->cycle[i];
        if (in->best >= p->to || !passes(p, feet)) continue;
        feet = within(feet, p->at_from, p->at_to);
        const float x = phase_at(p, feet);
        if (in->best < x) return x;
    }
    return at_least(in->from, in->best);
}

static void start_in_step(Starting *s, const Clip *c, const Door *out, const Door *in, bool at_once, bool to_the_end)
{
    const Layer *old = newest_layer(s->t);
    const float now = at_least(clock_to_phase(old, s->t->now), out->from);
    float feet;
    const float leave = leaves_in_step(out, door_feet(in, -1.0f), at_once ? now : at_least(now, out->best), &feet);
    const float enter = enters_in_step(in, feet, to_the_end);
    const float left = (door_end(out) - leave) * clip_length(old->clip), room = (door_end(in) - in->best) * clip_length(c);
    change(s, c, leave, enter, at_most(at_most(left, s->rules->most), room));
}

void start_through(Starting *s, const Clip *c, Passage p, unsigned how)
{
    const bool at_once = how & PASS_AT_ONCE, to_the_end = how & PASS_TO_THE_END;
    if (how & PASS_AFTER_SWING && newest_layer(s->t)->clip->swing != NO_SWING && c->door_count > 1 && p.in == &c->doors[0])
        start_after_swing(s, c, p.out, p.in);
    else if (p.out->has_cycle && p.in->has_cycle)
        start_in_step(s, c, p.out, p.in, at_once, to_the_end);
    else
        start_by_door(s, c, p.out, p.in, at_once, to_the_end);
}

void start_for_contact(Starting *s, const PlannedChange *p)
{
    const Clip *c = p->clip, *old = newest_layer(s->t)->clip;
    const Door *out = &old->doors[p->out_door], *in = &c->doors[p->in_door];
    const float leave = within(p->leave, out->from, out->last), enter = within(p->enter, in->from, in->last);
    const float left = (door_end(out) - leave) * clip_length(old);
    const float room = s->to_contact ? (clip_event(c, EVENT_MEET)->phase - enter) * c->frames
                                     : (door_end(in) - enter) * clip_length(c);
    change(s, c, leave, enter, at_most(at_most(left, room), TO_CONTACT));
}

void start_at(Starting *s, const Clip *c, float leave, float enter) { change(s, c, leave, enter, SHORTEST); }

void start_loose(Starting *s, const Clip *c)
{
    const Layer *old = newest_layer(s->t);
    const ClipEvent *at = clip_event(c, EVENT_ENTER), *loop = clip_event(c, EVENT_LOOP_FROM);
    const float enter = at ? at->phase : c->door_count > 1 ? c->doors[1].from : loop ? loop->phase : 0.0f;
    float leave = 0.0f;
    if (old) {
        leave = clock_to_phase(old, s->t->now);
        if (old->clip->swing != NO_SWING && old->clip->door_count)
            leave = at_least(old->clip->doors[old->clip->door_count - 1].from, leave);
    }
    change(s, c, leave, enter, s->rules->loose);
}

// The same clip once more, from the end of what it repeats back to the beginning of it.
bool start_again(Starting *s, const Clip *c)
{
    const Layer *old = newest_layer(s->t);
    const ClipEvent *from = clip_event(c, EVENT_LOOP_FROM), *to = clip_event(c, EVENT_LOOP_TO);
    if (old->clip != c || !from || !to) return false;
    const float half = within((s->rules->loose * 0.5f) / clip_length(old->clip), 0.0f, 1.0f - to->phase);
    put_on_top(
        s, c, as_share(to->phase - half), as_share(to->phase + half), as_share(from->phase - half), as_share(from->phase + half));
    return true;
}

static bool feet_agree(const Door *out, float phase, const Door *in)
{
    const Feet a = door_feet(out, phase), b = door_feet(in, -1.0f);
    if (a.from > 2.0f || b.from > 2.0f) return false;
    if (a.goes_round && b.goes_round) return true;
    if (a.goes_round || b.goes_round) return a.from <= b.to || b.from <= a.to;
    return a.from <= b.to && b.from <= a.to;
}

static bool doors_fit(const Door *out, float phase, const Door *in)
{
    if (!in->lets_in || !(out->feet & in->feet) || !(out->hands & in->hands)) return false;
    return !out->has_cycle || !in->has_cycle || feet_agree(out, phase, in);
}

bool find_doors(const Clip *old, const Clip *c, float phase, const Door **out, const Door **in)
{
    // A clip that goes over into itself is left as late as it can be.
    for (int i = 0; i < old->door_count; ++i) {
        const Door *o = &old->doors[old == c ? old->door_count - 1 - i : i];
        if (phase > door_end(o) || !o->lets_out) continue;
        for (int k = 0; k < c->door_count; ++k) {
            if (!doors_fit(o, phase, &c->doors[k])) continue;
            *out = o;
            *in = &c->doors[k];
            return true;
        }
    }
    return false;
}

bool door_opens(const Door *out, float phase, const Door *in)
{
    return out->has_cycle && in->has_cycle ? feet_agree(out, phase, in) : phase < out->last;
}

float feet_within(const CyclePart *parts, int count, float x)
{
    const CyclePart *p = parts;
    for (int i = 0; i < count && parts[i].from <= x; ++i) p = &parts[i];
    return between(p->at_from, p->at_to, within((x - p->from) / (p->to - p->from), 0.0f, 1.0f));
}

float feet_apart(const Door *out, float phase, const Door *in)
{
    if (!out->has_cycle) return 1.0f;
    const float left = feet_within(out->cycle, out->cycle_count, at_least(phase, out->from));
    const float entered = in->has_cycle ? feet_within(in->cycle, in->cycle_count, door_end(in)) : in->cycle_at;
    return left > entered ? left - entered : 1.0f - (entered - left);
}

bool has_reached_door(const Timeline *t, int layer)
{
    if (layer < 0 || layer >= t->count || !t->layers[layer].clip->door_count) return false;
    const Layer *l = &t->layers[layer];
    const Door *door = &l->clip->doors[l->why.is_link ? l->clip->door_count - 1 : 0];
    return phase_to_clock(l, door->from) <= t->now;
}

bool is_in_first_door(const Timeline *t)
{
    enum { SET_READY = (int)NAME_SIDESTEPS, SET_READY_TOO = NAME_BACKSTEPS, SET_READY_ALSO = (int)NAME_JOG };

    const int now = current_layer(t);
    if (now == NO_LAYER) return false;
    const Layer *l = &t->layers[now];
    if (!l->why.is_given || !l->clip->door_count) return false;
    if (l->why.set != (uint32_t)SET_READY && l->why.set != SET_READY_TOO && l->why.set != (uint32_t)SET_READY_ALSO) return false;
    return clock_to_phase(l, t->now) <= door_end(&l->clip->doors[0]);
}
