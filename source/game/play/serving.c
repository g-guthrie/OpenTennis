// The serve: the toss, the button that is let go, the hit; by a person, or decided by the computer.
#include "player_parts.h"
#include "../rules/computer.h"
#include "../player/toss.h"

#include <string.h>

static const Line *curve_of(const Rules *k, uint32_t clip)
{
    for (int i = 0; i < k->curves; ++i)
        if (k->curve[i].name == clip) return &k->curve[i].timing;
    return clip == SOME_SERVE ? NULL : curve_of(k, SOME_SERVE);
}

static ServeAsk *serve_ask(Competitor *p) { return p->is_human ? &p->serves.person.ask : &p->serves.computer.ask; }

void begins_serving(Competitor *p)
{
    Serving *v = &p->serves;
    State *s = &p->s;
    v->step = 0;
    v->shown = v->by_stick = v->was_struck = false;
    v->toss = (Toss){ -1, -1, false, -1 };
    s->shot.is_serve = true;
    means_volley(s, false);
    s->steered = STEER_BY_STICK;
    s->press.shot.kind = NO_KIND;
    s->made.power = s->press.held = s->shot.toss_timing = 0;
    s->press.may_let_go = false;
    v->person = (HumanServe){ 0 };
    v->computer = (ComputerServe){ 0 };
    v->next = TAKES_PLACE;
}

void leaves_serving(Competitor *p)
{
    ServeAsk *a = serve_ask(p);
    a->tosses = a->stick_tosses = p->s.shot.is_serve = false;
}

// How well it is timed, and by that and the charge which serve it is.
static ServeOrder times_serve(Competitor *p, int left)
{
    Serving *v = &p->serves;
    State *s = &p->s;
    ServeStrike t = { .is_human = p->is_human,
        .is_by_stick = v->by_stick,
        .timing = s->shot.toss_timing,
        .hold = s->shot.toss_hold,
        .timing_shown = s->timing.at,
        .name = p->serve_timing };
    strike_serve(&t, &v->toss, p->court->tick, left, curve_of(p->k, live_serve_clip(p->body)));
    s->shot.toss_timing = t.timing;
    s->shot.toss_hold = t.hold;
    s->timing.at = t.timing_shown;
    p->serve_timing = t.name;
    return order_serve(serve_ask(p), t.hold);
}

static void asks_for(Competitor *p, const ServeOrder *o)
{
    State *s = &p->s;
    ShotRequest *q = &s->press.shot;
    q->flat = o->stroke[0];
    q->slice = o->stroke[1];
    q->topspin = o->stroke[2];
    q->powerful = o->is_powerful;
    q->medium = o->is_medium;
    q->lob = q->risk = q->smash = false;
    q->kind = o->kind == KIND_SLICE ? SLICE : o->kind == KIND_TOPSPIN ? TOPSPIN : FLAT;
    s->shot.serves_by_button = o->by_button;
    s->shot.serves_by_stick = o->by_stick;
    s->timing.is_off = s->timing.is_too_close = false;
    s->shot.comfort = 0;
    swing_chooses_row(p);
    swing_takes_row(p);
}

static void hits_serve(Competitor *p, int left)
{
    Court *c = p->court;
    if (kept_shot(p)->is || p->serves.was_struck) return;
    p->serves.was_struck = true;
    const ServeOrder order = times_serve(p, left);
    asks_for(p, &order);
    court_hit_from(c, meeting(p)->at);
    player_strikes(p);
    court_hit_from(c, c->plan.ball.struck.from); // as the plan leaves it
    if (p->strikes.fate != BALL_IN && !c->second_serve) {
        c->winner = !p->who;
        player_reacts(p, true);
        p->s.signal[SIGNAL_POINT_OVER] = true;
    } // he knows before the ball is down
}

static void begins_toss(Competitor *p)
{
    State *s = &p->s;
    Court *c = p->court;
    const bool comes_in = s->press.comes_in_now;
    c->serve_mark = comes_in;
    means_volley(s, comes_in);
    s->signal[SIGNAL_SERVE_STAYS_BACK] = !comes_in;
    s->signal[SIGNAL_SERVE_COMES_IN] = comes_in;
    s->swing.kind = comes_in ? (uint32_t)SERVES_AND_COMES : (uint32_t)SERVES_FLAT;
    if (p->is_human) p->starts[0][c->to_left_court] = (Spot){ p->starts[0][0].x, 0, s->place.z };
    p->court_word = c->to_left_court == p->is->is_left ? (unsigned)WORD_DEUCE : (unsigned)WORD_AD;
    p->serves.by_stick = serve_ask(p)->stick_tosses;
    p->serves.toss.tick = c->tick;
}

// The ball leaves the hand: from now on it is known where and when the racket meets it.
static void tosses(Competitor *p, int hit_tick)
{
    BallMeeting *b = meeting(p);
    p->s.press.times[1] = hit_tick;
    if (b->is) return;
    *b = (BallMeeting){ own_view(live_toss(p->body).contact, p->is_far), hit_tick, true };
    live_expects(p->body, true, b->at, b->tick);
}

static void shows_charge(Competitor *p)
{
    const Toss *t = &p->serves.toss;
    const int held = (t->is_let_go ? t->let_go : p->court->tick) - t->tick;
    p->s.press.held = within((float)held / (float)t->longest, 0.0f, 1.0f);
}

void serves(Competitor *p)
{
    Serving *v = &p->serves;
    const ServeAsk *a = serve_ask(p);
    const int now = p->court->tick;
    int to[TICKS_TO];
    live_ticks_to(p->body, to);
    const int hit = to[TICKS_TO_HIT];
    if (v->step == 0 && (a->tosses || a->stick_tosses)) {
        begins_toss(p);
        v->step = 1;
    }
    if (v->step == 1) {
        if (hit > 0 && !v->shown) {
            v->shown = true;
            v->toss.longest = hit - p->k->last_moment;
        }
        if (a->hits) let_go(&v->toss, now);
        if (hit > 0 && to[TICKS_TO_RELEASE] < 0) {
            tosses(p, now + hit);
            v->step = 2;
        }
    }
    if (v->step == 2) {
        const int left = p->s.press.times[1] - now;
        if (left <= p->k->last_moment) hits_serve(p, left);
        if (a->hits) let_go(&v->toss, now);
    }
    if (v->shown && p->is_human) shows_charge(p);
}

// ---- who asks for it: a person ----

static void person_serves(Competitor *p)
{
    HumanServe *h = &p->serves.person;
    int to[TICKS_TO];
    live_ticks_to(p->body, to);
    const bool waited = h->stroke == SERVE_NONE;
    serve_with_keys(h, p->k->serve_wait, to[TICKS_TO_HIT] > 0);
    if (!waited || h->stroke == SERVE_NONE) return;
    p->s.press.is_powerful = p->s.press.is_medium = false;
    p->s.swing.style = p->is->serve_style;
}

// ---- the computer, one step after the other ----

static void takes_place(Competitor *p) // now and then another one along the line
{
    State *s = &p->s;
    const Court *c = p->court;
    place_for_serve(
        &s->steer, &s->steered, s->place, c->serve_under_way && c->to_left_court, &p->k->serves_from, &p->court->dice);
}

static void asks_habits(Competitor *p) { decides_by_habit(p, p->brain.style->serves); }

static void decides(Competitor *p)
{
    State *s = &p->s;
    ComputerServe *q = &p->serves.computer;
    const ServeHabit *w = &p->brain.serve;
    decide_serve(q, w, &p->court->dice);
    s->press.comes_in = s->press.comes_in_now = q->comes_in;
    p->brain.follows_shot = q->comes_in;
    s->shot.toss_timing = w->timing;
    s->press.is_powerful = s->press.is_medium = false;
    s->swing.style = p->is->style;
}

static void aims(Competitor *p)
{
    State *s = &p->s;
    ComputerServe *q = &p->serves.computer;
    aim_serve(q, &p->brain.serve, p->is_far, &p->court->dice);
    s->aim.stick.now = (Stick){ q->right, q->up };
    s->aim.stick.strength = 1.0f;
    s->aim.is_given = true;
    s->press.held = s->shot.toss_hold = p->brain.serve.holds;
}

static void computer_serves(Competitor *p)
{
    const int FIRST_WAIT = 240, WAIT = 90; // ticks
    Serving *v = &p->serves;
    if (p->court->tick < (p->court->first_of_match ? FIRST_WAIT : WAIT)) return;
    switch (v->next) {
    case TAKES_PLACE:
        takes_place(p);
        v->next = ASKS_HABITS;
        break;
    case ASKS_HABITS:
        asks_habits(p);
        v->next = DECIDES;
        break;
    case DECIDES:
        decides(p);
        v->next = AIMS;
        break;
    case AIMS:
        v->computer.ask.hits = !v->computer.ask.stick_tosses;
        if (!meeting(p)->is) break; // not before the ball is in the air
        aims(p);
        v->next = HAS_ASKED;
        break;
    case HAS_ASKED: break;
    }
}

void serve_hears_pad(Competitor *p)
{
    static const int BUTTON[3] = { 0, 2, 1 }; // of a flat serve, a slice and a topspin
    ServeAsk *a = &p->serves.person.ask;
    for (int i = 0; i < 3; ++i) {
        a->toss[i] = p->pressed.down[BUTTON[i]];
        a->hit[i] = p->pressed.let_go[BUTTON[i]];
    }
}

void asks_for_serve(Competitor *p)
{
    if (p->is_human)
        person_serves(p);
    else
        computer_serves(p);
}
