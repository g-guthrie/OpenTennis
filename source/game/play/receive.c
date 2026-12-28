// Receiving the ball, from the first wish for a shot to the end of the swing.
#include "player_parts.h"
#include <float.h>
#include <math.h>

static bool never(int tick) { return tick == NO_TICK || tick < 0; }

// Of a serve that touched the cord: it went in, or out.
static bool is_let(const Competitor *p) { return p->court->serve_under_way && p->court->told_mode == BALL_LET_IN; }

static bool is_let_out(const Competitor *p) { return p->court->serve_under_way && p->court->told_mode == BALL_LET_OUT; }

static int contact_tick(const Competitor *p) { return meeting(p)->tick; }

// Where the ball is when the racket meets it; the middle of the court: not on its way.
static Spot contact_spot(const Competitor *p)
{
    const BallPath *way = &p->path;
    const int i = way->count ? contact_tick(p) - way->at[0].tick : -1;
    return i < 0 || i >= way->count ? (Spot){ 0 } : way->at[i].at;
}

// ---- the button ----

static bool presses_any(const State *r)
{
    for (int i = 0; i < SHOT_KEYS; ++i)
        if (r->pad.buttons[i]) return true;
    return false;
}

static void ask_for_shot(Competitor *p)
{
    asks_for_shot(p);
    stamps_press(p);
    p->s.press.is_asked = true;
}

// Another button while the last one was let go already: the shot begins once more.
static void may_ask_again(Competitor *p)
{
    State *s = &p->s;
    if (!p->is_human || !presses_any(s) || !s->press.is_let_go || !s->press.may_again || s->press.again) return;
    ask_for_shot(p);
    s->press.again = true;
    s->press.is_let_go = false;
    s->press.held = 0;
    s->press.held_ticks = s->swing.ticks_without = 0;
    s->rally.loaded = 0;
}

static void count_held(Competitor *p)
{
    State *s = &p->s;
    if (p->is_human && !s->press.is_asked) return;
    ++s->press.held_ticks;
    if (p->is_human || s->swing.state == SWING_CHARGES) rally_loads(p); // the computer lets go when it has decided
}

static void lets_go(Competitor *p) // the timing counts from here
{
    State *s = &p->s;
    s->timing.at = s->timing.swings_at;
    s->press.is_let_go = true;
    rally_sees_button(p);
    rally_times(p);
}

static void strikes(Competitor *p)
{
    if (p->is_human && !p->s.press.is_let_go) lets_go(p);
    settles_how_hard(p);
    player_strikes(p);
}

// ---- whether there is a swing for it ----

// Nothing has reached the ball for a while, or it is gone: a swing at thin air, unless he is still on his way.
static bool swings_at_air(Competitor *p, bool is_gone)
{
    enum { TRIES = 5 };

    const State *s = &p->s;
    switch (s->run.now) {
    case RUN_RESTS:
    case RUN_LOOKS:
    case RUN_TURNS:
    case RUN_BACKSTEPS:
    case RUN_SMASH_LAST:
    case RUN_ON:
    case RUN_PLANTED: return false;
    default: return (is_gone || s->swing.ticks_without > TRIES) && plants_a_step(p);
    }
}

static bool gives_up(Competitor *p)
{
    State *s = &p->s;
    const bool is_gone = ball_has_gone(p), at_air = swings_at_air(p, is_gone);
    if (at_air) s->signal[SIGNAL_MISSES_AIR] = true;
    if (is_gone || at_air) s->swing.drops_run = true;
    return is_gone || at_air;
}

static bool finds_swing(Competitor *p, SwingRows rows)
{
    if (coming_shot(p)->fate == SHOT_OUT_WILD || p->court->phase == PHASE_OVER || p->s.signal[SIGNAL_POINT_OVER]) return false;
    return searches_swing(p, rows);
}

// The button is still held, but the ball is as near as it gets.
static bool must_start(const Competitor *p)
{
    const State *s = &p->s;
    return p->k->swing.least_timing < s->timing.swings_at || s->place.x - own_view(p->path.end, p->is_far).x < 0 ||
        s->meets.is_smash || s->meets.is_volley || s->meets.beside != BESIDE_NOT;
}

static bool starts_by_itself(Competitor *p)
{
    State *s = &p->s;
    s->swing.is_big = s->meets.is_volley ? rule_has_time_to_volley(&p->among) : rule_has_time_to_swing(&p->among);
    return finds_swing(p, s->swing.is_big || s->meets.is_planted ? ROWS_BIG : ROWS_IN_TIME);
}

// Whether the swing that starts will hit: not a ball that is out by then, unless it is too close to tell.
static bool will_meet(const Competitor *p)
{
    const State *s = &p->s;
    const BallPath *way = &p->path;
    const int contact = contact_tick(p);

    enum { CLOSE_CALL = 20 };

    const float NEAR = 300.0f; // cm
    if (never(p->court->ticks.called)) return true;

    if (p->court->ticks.called < contact) return contact - p->court->ticks.called < CLOSE_CALL;
    const bool is_out = coming_shot(p)->fate == SHOT_OUT;
    if (s->meets.is_smash && (is_out || coming_shot(p)->fate == SHOT_OUT_FAR)) return true;
    if (!is_out) return false;
    if (way->count) {
        const Spot far = spot_flat(spot_sub(s->swing.contact_at, way->at[way->bounce].at));
        if (spot_length(far) > NEAR) return true;
    }
    return p->court->ticks.called - contact > CLOSE_CALL;
}

// ---- the states: each returns the one that follows ----

// A ball right beside him asks for a shot by itself.
static bool place_asks(const Competitor *p)
{
    const State *s = &p->s;
    switch (s->meets.beside) {
    case BESIDE_RETURNER: return rule_must_return_now(&p->among);
    case BESIDE_AT_NET: return s->meets.is_volley && rule_must_volley_now(&p->among);
    case BESIDE_ELSE: return rule_must_swing_now(&p->among);
    default: return false;
    }
}

static SwingState waits(Competitor *p)
{
    State *s = &p->s;
    if (ball_has_gone(p)) return SWING_MISSES;
    if (coming_shot(p)->fate == SHOT_NET) return SWING_WAITS;
    if (s->run.place == -1) means_volley(s, s->in_volley_zone);
    if (!p->is_human && p->court->lab.is_on) { // in the new game it has its button down as early as anybody
        ++s->press.held_ticks;
        rally_loads(p);
    }
    const bool wants = wants_shot(p);
    if (s->swing.ticks <= 0 || !(wants || place_asks(p))) return SWING_WAITS;
    if (!wants) presses_only_flat(p);
    asks_for_shot(p);
    return SWING_CHARGES;
}

static SwingState charges(Competitor *p)
{
    State *s = &p->s;
    keeps_buttons(p);
    if (s->pad.holds && !s->press.is_asked) ask_for_shot(p);
    may_ask_again(p);
    count_held(p);
    if (gives_up(p)) return SWING_MISSES;
    const bool is_let_go = lets_button_go(p);
    chooses_stroke(p);
    if (!is_let_go) {
        swing_measures_run(p);
        return p->is_human && must_start(p) && starts_by_itself(p) ? SWING_STARTED : SWING_CHARGES;
    }
    if (p->is_human) {
        lets_go(p);
        stamps_let_go(p);
    } else
        computer_shoots(p);
    s->timing.is_perfect = rule_is_perfect(&p->among);
    return SWING_ASKED;
}

static SwingState asked(Competitor *p)
{
    State *s = &p->s;
    keeps_buttons(p);
    may_ask_again(p);
    if (!s->press.is_let_go) count_held(p);
    if (s->swing.will_hit) return SWING_STARTED;
    chooses_stroke(p);
    if (finds_swing(p, ROWS_ASKED)) return SWING_STARTED;
    return gives_up(p) ? SWING_MISSES : SWING_ASKED;
}

static SwingState started(Competitor *p)
{
    State *s = &p->s;
    const bool will_hit = s->swing.will_hit, hits = will_hit && may_hit_now(p);
    if (hits)
        strikes(p);
    else if (will_hit && p->is_human && !s->press.is_let_go && lets_button_go(p)) {
        lets_go(p);
        stamps_let_go(p);
    }
    if (!s->press.is_let_go) {
        count_held(p);
        chooses_stroke(p);
        settles_how_hard(p);
    }
    return hits || !will_hit ? SWING_FOLLOWS : SWING_STARTED;
}

static SwingState next_state(Competitor *p)
{
    switch (p->s.swing.state) {
    case SWING_WAITS: return waits(p);
    case SWING_CHARGES: return charges(p);
    case SWING_ASKED: return asked(p);
    case SWING_STARTED: return started(p);
    default: return p->s.swing.state;
    }
}

// ---- from one state to the next ----

static void tell_miss(Competitor *p)
{
    const Court *c = p->court;
    if (is_let(p))
        court_ends(p, ENDS_LET, c->ticks.bounces);
    else if (is_let_out(p))
        court_ends(p, ENDS_FAULT, c->ticks.bounces);
    else if (!never(c->ticks.called))
        court_ends(p, ENDS_FAULT, c->ticks.called);
    else if (!never(c->ticks.net))
        court_ends(p, ENDS_IN_NET, c->ticks.net);
    else
        court_ends(p, ENDS_MISS, c->ticks.ends);
}

static void hand_over(Competitor *p) // the point goes on
{
    State *s = &p->s;
    s->signal[SIGNAL_POINT_OVER] = true;
    looks_round(p);
    player_sees_end(p);
}

static void starts_charging(Competitor *p)
{
    State *s = &p->s;
    if ((!p->is_human || s->pad.holds) && !s->press.is_asked) ask_for_shot(p);
    swing_aims(p, true);
    s->press.kept = (KeptButtons){ 0 };
    player_gets_ready(p);
}

static void starts_swing(Competitor *p)
{
    State *s = &p->s;
    s->swing.contact_at = contact_spot(p);
    meets_ball(p);
    s->swing.will_hit = will_meet(p) && !is_let(p) && !is_let_out(p);
    if (s->swing.will_hit) s->signal[SIGNAL_SWINGS] = true;
}

static void misses(Competitor *p)
{
    tell_miss(p);
    p->s.swing.has_missed = true;
    hand_over(p);
}

static void stops_aiming(Competitor *p)
{
    if (is_aiming(p)) swing_aims(p, false);
}

static void goes_over(Competitor *p, SwingState to)
{
    State *s = &p->s;
    if (s->swing.state == SWING_STARTED || s->swing.state == SWING_MISSES) stops_aiming(p);
    s->swing.state = to;
    s->swing.ticks = 0;
    if (to == SWING_CHARGES) starts_charging(p);
    if (to == SWING_STARTED) starts_swing(p);
    if (to == SWING_MISSES) misses(p);
}

// ---- a tick ----

// The ball was played by the other side, or the point is over, whatever the swing is at.
static void breaks_off(Competitor *p)
{
    hand_over(p);
    if (p->s.swing.state == SWING_STARTED) {
        strikes(p);
        stops_aiming(p);
    }
    p->s.swing.receives = false;
}

static void receives(Competitor *p)
{
    enum { MOST = 8 }; // changes of state in a tick

    State *s = &p->s;
    if (court_judges(p)) {
        breaks_off(p);
        return;
    }
    for (int i = 0; i < MOST; ++i) {
        const SwingState next = next_state(p);
        if (next == s->swing.state) break;
        goes_over(p, next);
    }
    ++s->swing.ticks;
}

void swing_goes_on(Competitor *p)
{
    State *s = &p->s;
    if (!s->swing.was_set_free && !s->press.may_let_go && s->aim.is_free) s->swing.was_set_free = s->swing.drops_run = true;
    sees_timing(p);
    if (p->is_human) swing_charges(p);
    if (s->swing.receives) {
        receives(p);
        if (has_turn(p)) plans_run(p);
    }
    p->swing.look_order = TOLD_TO_LOOK_AT_BALL;
    s->aim.is_free = s->run.place != -1 && !s->meets.is_volley && is_aiming(p);
}

// ---- from ball to ball ----

// What the other one's shot was: facts for the curves.
static void knows_shot(Competitor *p)
{
    State *s = &p->s;
    const State *other = &other_player(p)->s;
    const uint32_t kind = other->swing.kind, type = other->shot.type;
    const bool returns = is_returner(p);
    s->swing.is_return = returns;
    s->ball.is_return = returns;
    s->ball.from_rush = returns ? p->court->serve_mark : kind == SERVE_AND_VOLLEY || kind == SERVES_AND_COMES;
    s->ball.is_drop = !returns && other->press.shot.kind == DROP_SHOT;
    s->ball.is_lob = !returns && (type == NAME_LOB_FINESSE || type == NAME_LOB_MEDIUM || type == NAME_LOB_POWERFUL);
}

static void forgets_last_swing(State *r)
{
    r->press.shot = (ShotRequest){ 0 };
    r->press.kept = (KeptButtons){ 0 };
    r->press.held = 0;
    r->press.held_ticks = 0;
    r->rally.loaded = r->rally.pace = 0;
    r->rally.is_on = r->rally.is_held = false;
    r->press.is_asked = r->press.is_let_go = r->press.may_again = r->press.again = false;
    r->press.may_let_go = true;
    r->swing.overreaches = r->swing.came_close = r->swing.was_set_free = r->swing.has_missed = false;
    r->swing.ticks_without = 0;
    r->timing.is_perfect = false;
}

// One who has a talent for it dives at a fast ball in front.
static bool may_dive(const Competitor *p)
{
    const float FRONT = -600.0f, FAST = 60.0f, SOON = 45.0f; // cm; km/h; ticks
    const State *s = &p->s;
    return has_talent(p, NAME_SPECTACULAR_VOLLEYS) && s->place.x > FRONT && s->swing.ball_speed > FAST &&
        s->swing.ticks_to_ball < SOON;
}

void swing_begins(Competitor *p)
{
    State *s = &p->s;
    if (p->is_human)
        p->swing.buttons.first = NO_KIND;
    else {
        computer_begins(p);
        tells_places(p);
    }
    knows_shot(p);
    starts_timing(p);
    forgets_last_swing(s);
    awaits_outlook(p);
    begins_running(p);
    s->press.may_again = false; // running back does not count yet
    begins_to_decide(p);
    s->swing.receives = true;
    if (s->swing.state != SWING_WAITS) goes_over(p, SWING_WAITS);
    s->swing.may_dive = may_dive(p);
}

void swing_ends(Competitor *p)
{
    State *s = &p->s;
    s->swing.drops_run = true;
    stops_aiming(p);
    live_no_ball(p->body);
    forgets_running(p);
    if (s->swing.state) goes_over(p, SWING_NONE);
    s->swing.receives = false;
    for (int i = 0; i < 3; ++i) s->press.times[i] = NO_TICK;
    s->press.held = 0;
    s->press.may_let_go = false;
}

void racket_forgets_point(Competitor *p)
{
    State *s = &p->s;
    p->swing.aims = 0;
    p->swing.buttons = (ButtonsKept){ 0 };
    p->swing.look_order = TOLD_TO_LOOK_NOWHERE;
    p->strikes.has_volleyed = false;
    for (int i = 0; i < 3; ++i) s->press.times[i] = NEVER;
    s->press.is_let_go = s->press.is_asked = s->press.may_again = s->press.again = false;
    s->press.kept = (KeptButtons){ 0 };
    s->swing.state = SWING_NONE;
    s->swing.ticks = s->swing.ticks_without = 0;
    s->swing.backs_off = s->swing.receives = s->swing.is_return = s->swing.was_set_free = s->swing.drops_run = false;
    s->swing.will_hit = s->swing.came_close = s->aim.is_free = false;
    s->swing.contact_at = (Spot){ 0 };
}
