#include "player_parts.h"

#include "../flight/ticks.h"

#include <string.h>

// ---- the record ----

static bool hurries(const Competitor *p) { return p->is_human ? p->s.pad.to_net : p->brain.wait.hurries; }

void steer_by_state(Competitor *p)
{
    State *s = &p->s;
    steer(&s->steer, s->steered, (StickAt){ s->pad.across, s->pad.along }, p->is_far, s->place, &p->coming);
}

// ---- where to ----

static void calls(Competitor *p)
{
    State *s = &p->s;
    const float HURRIES = 1.15f;
    p->wait.legs = 1.0f;
    if (is_at_net(&p->k->wait.ready, s->place.x) && hurries(p)) {
        p->wait.legs = HURRIES;
    }
    const int call = ready_call(&p->wait.ready, &p->k->wait.ready, s->place.x, p->court->tick);
    if (call >= 0) s->signal[call == 0 ? SIGNAL_READY : call == 1 ? SIGNAL_READY_AGAIN : SIGNAL_FAST] = true;
}

static void finds_places(Competitor *p)
{
    if (!other_player(p)->s.outlook.is_known || p->wait.ready.is_chosen) return;
    const WaitPlaces to = rule_where_to_wait(&p->among);
    ready_for_shot(&p->wait.ready, to.at_net, to.at_baseline, other_player(p)->is_far);
}

static void by_stick(Competitor *p)
{
    State *s = &p->s;
    const ReadyNow now = { s->place, p->is_far, s->pad.way.heading, hurries(p), other_hit(p)->is, p->court->tick,
        other_hit(p)->tick };
    ready_by_stick(&p->wait.ready, &p->k->wait.ready, &s->steer, &now);
    if (p->wait.ready.is_chosen) calls(p);
    s->wait.feet_in_middle = p->wait.ready.to != READY_AS_STEERED;
}

static void by_habit(Competitor *p)
{
    State *s = &p->s;
    BrainNumbers *b = &p->brain;
    if (!s->wait.feet_in_middle && p->court->way.count) {
        const int left = p->wait.other_meets_at - p->court->tick, ticks = left ? left : 1;
        const Spot own = own_view(s->place, p->is_far);
        b->speed_to_net = speed_to(own, p->wait.ready.net, ticks);
        b->speed_to_baseline = speed_to(own, p->wait.ready.baseline, ticks);
        waits_by_habit(p);
        p->wait.ready.to = b->wait.to_net ? READY_AT_NET : READY_AT_BASELINE;
        s->steer.body.strength = 1.0f;
        s->wait.feet_in_middle = true;
    }
    calls(p);
    steer_by_state(p);
}

static void goes(Competitor *p)
{
    State *s = &p->s;
    p->wait.ready.has_arrived = s->wait.has_arrived;
    const Waiting n = { has_turn(p), live_shows(p->body).is_swing, s->place, p->is_far, s->steered };
    const SteerBy by = ready_steer(&p->wait.ready, &s->steer, &p->k->wait.ready, &n);
    s->wait.has_arrived = p->wait.ready.has_arrived;
    if (by != STEER_AS_BEFORE) s->steered = by;
    steer_by_state(p);
}

// ---- the tick ----

static void stays_beside_court(Competitor *p) // for a while after his own shot
{
    State *s = &p->s;
    if (s->match.hits && p->court->tick - meeting(p)->tick < p->k->wait.beside_ticks)
        keep_beside_court(&s->steer, s->place.z, p->k->wait.beside_most);
}

static void gets_ready(Competitor *p)
{
    const float ROOM = 50.0f; // cm
    State *s = &p->s;
    finds_places(p);
    if (p->is_human) {
        by_stick(p);
        if (p->wait.ready.to == READY_AT_NET)
            turn_body_to(&s->steer, p->wait.ready.net, own_view(s->place, p->is_far), p->is_far);
    } else {
        by_habit(p);
        goes(p);
    }
    const float side = p->wait.ready.baseline.z, from = side >= 0.0f ? 0.0f : side, to = side >= 0.0f ? side : 0.0f;
    const bool is_there = from - ROOM < s->place.z && s->place.z < to + ROOM;
    s->wait.ticks_in_place = is_there ? s->wait.ticks_in_place + 1.0f : 0.0f;
}

static void sets_off_late(Competitor *p) // the computer needs a moment before it moves
{
    const int waits = (int)lab_reacts(p, p->brain.wait.starts_after);
    if (p->is_human || waits <= 0) return;
    if (p->wait.seen_at == -1 && live_to_last_door(p->body) <= 0) p->wait.seen_at = p->court->tick;
    if (p->wait.seen_at == -1 || (p->wait.seen_at > 0 && p->court->tick - p->wait.seen_at <= waits))
        p->s.steer.body.strength = 0.0f;
}

static bool would_split_step(Competitor *p)
{
    const SplitNow now = { p->s.place, p->is_far, p->wait.may_split, other_player(p)->s.outlook.ticks, &p->lately };
    return is_split_step(&p->wait.ready, &p->k->wait.ready, &p->s.steer, &now);
}

void wait_tick(Competitor *p, bool keeps_split_step)
{
    State *s = &p->s;
    const bool splits = keeps_split_step && would_split_step(p);

    p->wait.look_order = TOLD_TO_LOOK_AT_BALL;
    if (s->in_volley_zone) means_volley(s, true);
    stays_beside_court(p);
    if (s->pad.to_baseline && !p->wait.has_begun) {
        p->wait.most_breath = rule_legs_speed(&p->among);
        p->wait.has_begun = true;
    }
    if (p->wait.breath < p->wait.most_breath)
        p->wait.breath = at_most(p->k->wait.breath_back + p->wait.breath, p->wait.most_breath);
    if (!has_turn(p) && other_player(p)->s.outlook.ticks > 0.0f) gets_ready(p);
    if (!p->court->is_decided) may_sprint(&s->steer, s->pad.to_net, s->tired.vigor);

    if (splits && s->wait.before_hit == NAME_NO && !has_turn(p)) s->wait.before_hit = WAITS_FOR_HIT;
    if (keeps_split_step && s->wait.before_hit == WAITS_FOR_HIT)
        s->steer.held.strength = s->steer.way.strength = s->steer.body.strength = 0.0f;
    sets_off_late(p);
}

void wait_begins(Competitor *p)
{
    State *s = &p->s;
    p->wait.ready.is_chosen = p->wait.ready.has_arrived = false;
    p->wait.ready.to = READY_AS_STEERED;
    p->wait.ready.called = p->wait.ready.called_at = 0;
    s->wait.has_arrived = s->wait.feet_in_middle = false;
    means_volley(s, false);
    s->steered = p->is_human ? STEER_BY_STICK : STEER_STAND;
    p->wait.breath = p->wait.legs = 1.0f;
    p->wait.has_begun = false;
    p->wait.most_breath = rule_legs_speed(&p->among);
    s->wait.ticks_until_past = ticks_until_past(&p->court->way, own_view(other_player(p)->s.place, !p->is_far).x, p->court->tick);
    s->emergency = rule_emergency(&p->among);
    p->wait.seen_at = -1;
    s->wait.ticks_in_place = 0;
}

void wait_ends(Competitor *p)
{
    State *s = &p->s;
    s->wait.before_hit = NAME_NO;
    p->wait.legs = 1.0f;
    p->wait.ready.to = READY_AS_STEERED;
}

// He has hit, and waits for the answer.
void waits_anew(Competitor *p)
{
    p->s.wait.feet_in_middle = p->s.wait.has_arrived = false;
    p->s.wait.before_hit = NAME_NO;
    p->wait.legs = 1.0f;
}
