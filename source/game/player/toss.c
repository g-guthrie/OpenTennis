#include "toss.h"
#include "../names.h"

#include <stddef.h>

enum { EVENT_RELEASE = NAME_SERVE_THROW, EVENT_CONTACT = NAME_EVENT_RACKET, EVENT_BOUNCE = NAME_SERVE_BALL_BOUNCE };

static const float SECONDS = 0.016f, METRES = 0.01f, RADIUS = 3.5f;

static Spot as_seen(const Holder *h, Spot p) { return h->is_far ? (Spot){ -p.x, p.y, -p.z } : p; }

static Spot holder_place(const Holder *h) { return h->is_far ? (Spot){ -h->at.x, -h->at.y, -h->at.z } : h->at; }

static Spot meeting_spot(const Holder *h, int index)
{
    Spot s = h->spots[index];
    s.z = h->side * s.z;
    return s;
}

static Spot hand(const HeldBall *b, const Holder *h)
{
    return spot_add(as_seen(h, bone_point(&h->bones[b->bone], h->rules->in_hand)), holder_place(h));
}

typedef struct Toss {
    float release, contact;
    Spot from, to;
} Toss;

// Where and when the clip lets go of the ball and hits it. The hand is where it is now.
static bool plan_toss(HeldBall *b, const Holder *h, Toss *t)
{
    const int i = current_layer(h->t);
    if (i == NO_LAYER) return false;
    const Layer *l = &h->t->layers[i];
    const ClipEvent *release = clip_event(l->clip, EVENT_RELEASE), *contact = clip_event(l->clip, EVENT_CONTACT);
    if (!release) return false;
    *t = (Toss){ .release = clock_at(l, release->phase), .contact = -1.0f, .from = hand(b, h) };
    if (!contact) return true;
    t->contact = clock_at(l, contact->phase);
    const Spot met = spot_add(as_seen(h, meeting_spot(h, (int16_t)l->clip->swing + h->stance)), holder_place(h));
    const PathPoint way = travel_between(h->ground, l->motion->recording, release->phase, contact->phase);
    t->to = b->contact = spot_add(met, as_seen(h, (Spot){ way.side, 0.0f, h->side * way.ahead }));
    return true;
}

static bool is_released(const Timeline *t)
{
    const int i = current_layer(t);
    if (i == NO_LAYER) return false;
    const ClipEvent *e = clip_event(t->layers[i].clip, EVENT_RELEASE);
    return e && clock_at(&t->layers[i], e->phase) <= t->now + 1.0f;
}

// In flight between two spots, which takes so many seconds.
static Spot flight_between(Spot from, Spot to, float share, float seconds, float gravity)
{
    Spot s = spot_add(from, spot_scale(spot_sub(to, from), share));
    s.y += 0.5f * gravity * seconds * seconds * share * (1.0f - share) / METRES;
    return s;
}

// Between the hand and the ground and back, while a clip bounces the ball.
static bool bounce(const Holder *h, Spot *place)
{
    const Timeline *t = h->t;
    const int i = newest_layer_showing(t->layers, t->count, t->now);
    if (i == NO_LAYER) return false;
    const Clip *c = t->layers[i].clip;
    const float now = clock_to_phase(&t->layers[i], t->now);
    int n = 0; // the bounces before this one
    for (int k = 0; k < c->event_count; ++k) {
        const ClipEvent *e = &c->events[k];
        if (now < e->phase) return false;
        if (e->name != EVENT_BOUNCE) continue;
        const float end = e->phase + e->length;
        if (now >= end) {
            ++n;
            continue;
        }
        const Spot from = meeting_spot(h, c->bounces[n] + h->stance), to = meeting_spot(h, c->bounces[n] + h->stance + STANCES);
        const Spot low = { 0.5f * (from.x + to.x), RADIUS, 0.5f * (from.z + to.z) };
        const float ground = between(e->phase, end, h->rules->falls), second = c->frames * SECONDS, gravity = h->rules->gravity;
        *place = now < ground
            ? flight_between(from, low, (now - e->phase) / (ground - e->phase), (ground - e->phase) * second, gravity)
            : flight_between(low, to, (now - ground) / (end - ground), (end - ground) * second, gravity);
        return true;
    }
    return false;
}

static int ticks_until(float then, float now) { return (int)((then - now) + 0.5f); }

static void count_down(HeldBall *b, const Holder *h)
{
    const Timeline *t = h->t;
    for (int i = 0; i < TICKS_TO; ++i) b->ticks_to[i] = -1;
    if (!t->count) return;
    const Layer *l = &t->layers[t->count - 1];
    const ClipEvent *contact = clip_event(l->clip, EVENT_CONTACT), *release = clip_event(l->clip, EVENT_RELEASE);
    if (!contact || !release) return;
    b->ticks_to[TICKS_TO_RELEASE] = ticks_until(clock_at(l, release->phase), t->now);
    b->ticks_to[TICKS_TO_HIT] = ticks_until(clock_at(l, contact->phase) - 1.0f, t->now);
    b->ticks_to[TICKS_TO_BEGIN] = ticks_until(clock_at(l, 0.0f), t->now);
    Toss toss;
    if (first_layer_at(t->layers, t->count, t->now) == t->count - 1) plan_toss(b, h, &toss);
}

static Spot in_flight(const HeldBall *b, float gravity)
{
    Spot s = spot_add(b->from, spot_scale(b->speed, b->since));
    s.y -= 0.5f * gravity * b->since * b->since;
    return s;
}

bool hold_ball(HeldBall *b, const Holder *h, Spot *place)
{
    if (!b->is_held) {
        if (!b->is_given) return false;
        b->is_held = true;
        b->is_given = false;
    }
    Toss toss;
    if (b->is_struck) {
        b->is_tossed = b->is_held = b->is_struck = false;
        b->since = toss_time(h->t, h->rules->usual_time);
        *place = in_flight(b, h->rules->gravity);
    } else if (b->is_tossed) {
        // The clip may play faster or slower than the ball would fly: it is as far on its way as the clip is.
        if (plan_toss(b, h, &toss)) {
            b->since = toss_time(h->t, h->rules->usual_time) * ((h->t->now - toss.release) / (toss.contact - toss.release));
            *place = in_flight(b, h->rules->gravity);
        }
    } else if (is_released(h->t)) {
        b->is_tossed = true;
        plan_toss(b, h, &toss);
        const Spot to = h->aim ? *h->aim : toss.to;
        const float time = toss_time(h->t, h->rules->usual_time);
        b->since = 0.0f;
        b->from = toss.from;
        b->speed = spot_scale(spot_sub(to, toss.from), 1.0f / time);
        b->speed.y += 0.5f * h->rules->gravity * time;
        const int i = current_layer(h->t);
        if (i != NO_LAYER) b->serve = h->t->layers[i].clip->name;
        *place = b->from;
    } else if (bounce(h, place)) {
        *place = spot_add(as_seen(h, *place), holder_place(h));
    } else {
        *place = hand(b, h);
    }
    count_down(b, h);
    return true;
}

void empty_hand(HeldBall *b, int hand)
{
    b->is_struck = b->is_held = b->is_tossed = false;
    b->from = b->speed = (Spot){ 0.0f, 0.0f, 0.0f };
    b->since = 0.0f;
    b->bone = hand;
    for (int i = 0; i < TICKS_TO; ++i) b->ticks_to[i] = -1;
}
