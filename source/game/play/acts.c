#include "acts.h"
#include "player_parts.h"

#include <math.h>
#include <string.h>

static Act *act_at(Acts *d, int i) { return &d->act[(d->first + i) % MOST_ACTS]; }

static Act *newest(Acts *d) { return act_at(d, d->count - 1); }

const Act *newest_act(const Acts *d) { return d->count ? &d->act[(d->first + d->count - 1) % MOST_ACTS] : NULL; }

static void drop_oldest(Acts *d)
{
    d->first = (d->first + 1) % MOST_ACTS;
    --d->count;
}

// ---- what he attends to ----

static void take_up(Competitor *p, const Action *a)
{
    for (int i = 0; i < MIND_PARTS; ++i)
        if (a->thinks[i]) {
            if (p->acts.users[i] == 0) mind_starts(p, (MindPart)i);
            ++p->acts.users[i];
        }
}

static void lay_down(Competitor *p, const Action *a)
{
    for (int i = 0; i < MIND_PARTS; ++i)
        if (a->thinks[i] && --p->acts.users[i] == 0) mind_stops(p, (MindPart)i);
}

// ---- acts ----

static void make_act(Competitor *p, Act *a, const Action *action)
{
    a->id = ++p->acts.last_id;
    a->action = action;
    a->is_new_way = false;
    a->is_on = true;
    a->clips = 0;
    feet_begin(&a->feet, action->ways);
    a->zone = p->s.zone;
    take_up(p, action);
}

void acts_end(Competitor *p)
{
    Acts *d = &p->acts;
    if (d->count) {
        Act *a = newest(d);
        a->is_on = false;
        lay_down(p, a->action);
    }
    const int last_id = d->last_id;
    const float ease = d->ease;
    *d = (Acts){ .last_id = last_id, .ease = ease }; // the clips that still play know the acts by their numbers
}

void acts_begin(Competitor *p)
{
    const Actions *all = &p->k->actions;
    make_act(p, act_at(&p->acts, p->acts.count++), p->court->server == p->who ? all->serves : all->returns);
}

// ---- how the clips are played ----

// slides: it is reached little by little. is_free: no limit holds.
static float pace_for(const Act *a, const State *s, bool *slides, bool *is_free)
{
    *slides = *is_free = false;
    switch (a->action->pace_by) {
    case PACE_OF_RUN: *slides = s->run.keeps_pace; return s->run.pace;
    case PACE_OF_LAST_STEPS:
        *slides = true;
        *is_free = s->steer.sprints;
        return s->steer.pace;
    case PACE_OF_PUSH: *slides = true; return a->feet.strength;
    default: return 1.0f;
    }
}

static float within_limit(const Action *a, float pace, float vigor)
{
    return a->has_limit ? within(pace, 0.0f, between(a->worn_out, a->fresh, vigor)) : pace;
}

static int way_index(const Act *a) { return a->feet.chosen ? (int)(a->feet.chosen - a->feet.ways->way) : -1; }

static bool has_way(const Act *a) { return a->feet.chosen != NULL; }

static void follow_push(Act *a, const State *s, bool is_left_handed)
{
    const int before = way_index(a);
    Push push = s->steer.feet;
    const bool at_once = s->run.place != -1 && push.strength < 0.2f;
    if (is_left_handed) push.heading = -push.heading;
    feet_follow(&a->feet, push, at_once);
    a->is_new_way = way_index(a) != before;
}

static int layer_of(const Timeline *t, const Kept *k)
{
    for (int i = 0; i < t->count; ++i)
        if (t->layers[i].reason == k->reason) return i;
    return NO_LAYER;
}

static int note_of(const Act *a, int reason)
{
    for (int i = 0; i < a->clips; ++i)
        if (a->kept[i].reason == reason) return i;
    return -1;
}

static void drop_oldest_note(Act *a)
{
    --a->clips;
    for (int i = 0; i < a->clips; ++i) a->kept[i] = a->kept[i + 1];
}

static void note(Kept *k, const Layer *l) { *k = (Kept){ l->reason, l->why.set, l->why.group, l->why.is_link }; }

// Writes down what has come since; of what has gone only what lies between others stays.
static void count_clips(Act *a, const Timeline *t)
{
    for (int i = 0; i < t->count; ++i) {
        const Layer *l = &t->layers[i];
        if (l->owner != a->id) continue;
        const int at = note_of(a, l->reason);
        if (at >= 0) {
            note(&a->kept[at], l);
            continue;
        }
        if (a->clips == MOST_KEPT) drop_oldest_note(a);
        note(&a->kept[a->clips++], l);
    }
    while (a->clips && layer_of(t, &a->kept[a->clips - 1]) == NO_LAYER) --a->clips;
    while (a->clips && layer_of(t, &a->kept[0]) == NO_LAYER) drop_oldest_note(a);
}

// The step is over when the last clip that led to another has reached its door, or, without one, the first clip.
bool step_has_ended(const Act *a, const Timeline *t)
{
    for (int i = a->clips - 1; i >= 0; --i)
        if (a->kept[i].is_link) {
            const int l = layer_of(t, &a->kept[i]);
            return l != NO_LAYER && has_reached_door(t, l);
        }
    for (int i = 0; i < a->clips; ++i) {
        const int l = layer_of(t, &a->kept[i]);
        if (l != NO_LAYER) return has_reached_door(t, l);
    }
    return false;
}

static void ask_for_clips(Act *a, Choosing *c, const State *s, bool over)
{
    bool slides, is_free;
    const float lean = !has_way(a)                                            ? 0.0f
        : !s->wait.feet_in_middle && a->action->pace_by == PACE_OF_LAST_STEPS ? a->feet.middle
                                                                              : a->feet.heading;
    const int way = way_index(a);
    float pace = pace_for(a, s, &slides, &is_free);
    if (!is_free && has_way(a)) pace = within_limit(a->action, pace, s->legs.vigor);
    const Asked one = { .lean = lean, .speed = pace, .owner = a->id };
    if (has_way(a)) {
        if (over || a->is_new_way)
            go_over(c, a->action->request, way, &one);
        else {
            go_on(c, a->action->request, way, &one);
            go_on(c, a->action->request, way, &one);
        }
    }
    count_clips(a, c->s.t);
}

static void ask_if_changed(Act *a, Choosing *c, const State *s)
{
    const uint32_t NEVER_OVER = NAME_MOVES_SERVE_START;
    const bool is_same = a->zone == s->zone;
    ask_for_clips(a, c, s, !is_same && a->action->request != NEVER_OVER);
    a->zone = s->zone;
}

static void adjust_clips(Act *a, Timeline *t, const State *s)
{
    const float SLIDE = 0.01f, lean = has_way(a) ? a->feet.heading : 0.0f;
    const LinkRule *first = NULL;
    for (int i = t->count - 1; i >= 0; --i) {
        Layer *l = &t->layers[i];
        if (l->owner != a->id) continue;
        if (!first) first = &l->why;
        if (l->why.asked != first->asked && l->why.set != first->set) continue;
        bool slides, is_free;
        float pace = pace_for(a, s, &slides, &is_free);
        if (!is_free) pace = within_limit(a->action, pace, s->legs.vigor);
        if (slides) l->mix.by[0] += within(pace - l->mix.by[0], -SLIDE, SLIDE);
        if (a->is_on && l->why.group == first->group) l->mix.by[2] = lean;
    }
}

// Clips of older acts that the newer one could have asked for too become its own.
static void take_clips_over(Acts *d, Act *to, Timeline *t, const Library *lib)
{
    for (int k = d->count - 2; k >= 0; --k) {
        Act *from = act_at(d, k);
        const int had = from->clips;
        int taken = 0;
        while (from->clips) {
            const Kept *last = &from->kept[from->clips - 1];
            if (to->clips == MOST_KEPT || !request_has(lib, to->action->request, last->set, last->group)) break;
            for (int i = 0; i < t->count; ++i)
                if (t->layers[i].reason == last->reason) t->layers[i].owner = to->id;
            for (int i = to->clips++; i > 0; --i) to->kept[i] = to->kept[i - 1];
            to->kept[0] = *last;
            --from->clips;
            ++taken;
        }
        if (!had || taken < had) return;
    }
}

// ---- a tick ----

const Area *area_of_act(const Competitor *p)
{
    const Court *c = p->court;
    return &newest_act(&p->acts)->action->area[p->is->is_left][c->serve_under_way && c->to_left_court];
}

static void steers_inside_area(Competitor *p) // the way his feet go is the way he wants to go, bent along the edges
{
    Steer *s = &p->s.steer;
    const Action *a = newest(&p->acts)->action;
    const Fence f = { area_of_act(p)->inner, CORNERS, p->court->serve_under_way && p->court->to_left_court };
    const Steering feet = steer_inside(&f, a->only_sideways, p->s.place, (Steering){ s->body.heading, s->body.strength });
    s->feet = (Push){ feet.heading, feet.speed };
}

static const Action *next_action(const Competitor *p, const Action *a) // NULL: he goes on with this one
{
    for (int i = 0; i < a->leads; ++i)
        if (p->s.signal[a->lead[i].signal]) return a->lead[i].to;
    return NULL;
}

static void forget_signals(State *s) { memset(s->signal, 0, sizeof s->signal); }

static void ease(Acts *d, const Action *a) { d->ease += ((a->eases ? 1.0f : 0.0f) - d->ease) * 0.1f; }

static void go_to_action(Competitor *p, const Action *next, Choosing *c)
{
    Acts *d = &p->acts;
    State *s = &p->s;
    Timeline *t = c->s.t;
    Act *old = newest(d), *a = act_at(d, d->count++);
    forget_signals(s);
    make_act(p, a, next);
    old->is_on = false;
    lay_down(p, old->action);
    mind_runs(p);
    for (int turn = 0; turn < 3; ++turn) { // it may be over before it began
        const Action *was = a->action, *then = next_action(p, was);
        if (!then) break;
        make_act(p, a, then);
        lay_down(p, was);
        forget_signals(s);
        mind_runs(p);
    }
    count_clips(old, t);
    take_clips_over(d, a, t, c->lib);
    body_knows(p);
    steers_inside_area(p);
    if (a->action->first_ways) feet_begin(&a->feet, a->action->first_ways);
    follow_push(a, s, p->is->is_left);
    ease(d, a->action);
    ask_for_clips(a, c, s, true);
    count_clips(old, t);
    take_clips_over(d, a, t, c->lib);
    for (int i = 0; i < d->count - 1; ++i) count_clips(act_at(d, i), t);
    if (!next->is_settled) {
        a->is_new_way = false;
        ask_if_changed(a, c, s);
    }
}

static void stay_in_action(Competitor *p, Choosing *c)
{
    Acts *d = &p->acts;
    Act *a = newest(d);
    if (d->asks_nothing) {
        d->asks_nothing = false;
        return;
    }
    if (a->feet.ways != a->action->ways) feet_begin(&a->feet, a->action->ways);
    follow_push(a, &p->s, p->is->is_left);
    ease(d, a->action);
    ask_if_changed(a, c, &p->s);
    take_clips_over(d, a, c->s.t, c->lib);
    if (!meeting(p)->is) adjust_clips(a, c->s.t, &p->s);
}

static void turns_head(Competitor *p)
{
    const Court *c = p->court;
    const LookOrder order = p->swing.look_order;
    const Sight sight = { .look = c->is_decided || order == TOLD_TO_LOOK_NOWHERE ? LOOK_NOWHERE
            : order == TOLD_TO_LOOK_AT_BALL                                      ? LOOK_AT_BALL
                                                                                 : LOOK_ELSEWHERE,
        .ball = c->ball.at,
        .faces_back = p->is_far };
    look_at(&sight, p->s.place, live_looks(p->body));
}

void acts_tick(Competitor *p)
{
    const float PUSHED = 0.5f;
    Acts *d = &p->acts;
    State *s = &p->s;
    Choosing *c = live_choosing(p->body);
    c->s.cuts_volley = p->is_human && s->pad.way.strength > PUSHED ? p->k->cuts_volley : 0.0f;
    c->s.cuts_stroke = lab_recovers(p);
    memset(d->has_run, 0, sizeof d->has_run);
    p->has_aimed = false;
    mind_runs(p);
    body_knows(p);
    steers_inside_area(p);
    while (d->count > 1 && !act_at(d, 0)->clips) drop_oldest(d);
    const Action *next = next_action(p, newest(d)->action);
    for (int i = 0; i < d->count - 1; ++i) {
        if (!meeting(p)->is) adjust_clips(act_at(d, i), c->s.t, s);
        count_clips(act_at(d, i), c->s.t);
    }
    if (next)
        go_to_action(p, next, c);
    else
        stay_in_action(p, c);
    counts_running(p, s->steer.feet.strength < 0.1f || is_in_first_door(c->s.t));
    turns_head(p);
    if (p->wait.look_order) p->swing.look_order = p->wait.look_order; // from the next tick on
    p->wait.look_order = 0;
}
