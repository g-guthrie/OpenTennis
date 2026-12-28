// The strike: everything between the racket's touch and the ball on its new way.
#include "player_parts.h"
#include "../move/dice.h"

// ---- the whole shot ----

// Where he aims, on the court. True: a ball to his own side that would come down too close to him.
static bool settles_target(Competitor *p, Spot *to)
{
    const float TOO_CLOSE = 800.0f; // cm
    State *s = &p->s;
    const bool is_far = p->is_far;
    const Spot me = own_view(spot_flat(p->court->plan.from), is_far);
    if (!s->shot.is_serve && !s->timing.is_off) s->aim.target = within_reach(p);
    *to = own_view(s->aim.target, is_far);
    const bool own_side = s->aim.target.x < 0.0f;
    s->aim.target.x = own_side ? at_most(s->aim.target.x, -FROM_THE_NET) : at_least(FROM_THE_NET, s->aim.target.x);
    if (s->timing.is_off) return false;
    const Spot way = spot_sub(s->aim.target, me);
    if (own_side && spot_length(way) < TOO_CLOSE) {
        s->timing.is_too_close = true;
        swing_chooses_row(p);
        return true;
    }
    aims_past_opponent(p, me);
    return false;
}

static void begins_plan(Competitor *p)
{
    PlannedShot *plan = &p->court->plan;
    const Cord cord = plan->ball.cord; // stays from the last shot
    plan->ball = p->court->ball;
    plan->ball.cord = cord;
    plan->from = meeting(p)->at;
    plan->only_just = false;
    p->strikes.speed = 0.0f;
}

void is_struck(Competitor *p, Spot to)
{
    PlannedShot *plan = &p->court->plan;
    p->strikes.kind = &p->k->shot.kind[p->swing.row];
    Struck *b = &plan->ball.struck;
    b->is_mirrored = p->court->phase == PHASE_SERVE && p->is->is_left;
    b->from = plan->from;
    b->to = to;
    b->power = plan->power;
    b->variation = plan->variation;
    b->speed = b->kicks = b->faster = b->lower = b->skids = 0.0f;
    b->bends = b->bends_more = b->kicks_aside = b->turns = b->spin_stays = b->drags = 0.0f;
}

void comes_off_frame(Competitor *p)
{
    p->strikes.verdict = SHOT_OUT_WILD;
    p->court->plan.ball.mode = p->strikes.fate = BALL_FRAMED;
    off_frame(p);
}

// In, out, into the net or over it by a hair: and the flight that takes it there.
static void flies_as_decided(Competitor *p, Spot to, bool own_side)
{
    switch (p->strikes.verdict) {
    case SHOT_NET:
        p->strikes.fate = BALL_NET;
        at_height(p, p->k->shot.net_height);
        break;
    case SHOT_LET: clips_cord(p); break;
    case SHOT_IN:
        p->strikes.fate = BALL_IN;
        goes_in(p);
        break;
    default:
        p->strikes.fate = BALL_OUT;
        if (own_side)
            stays_on_own_side(p, to);
        else
            goes_out(p);
    }
}

static void plans_shot(Competitor *p)
{
    State *s = &p->s;
    begins_plan(p);
    sees_if_crossing(p);
    sees_strike(p);
    s->rally.is_on = s->rally.is_on && !s->timing.is_off && rally_is_stroke(p);
    if (s->rally.is_on) {
        lab_strikes(p);
        return;
    }
    lab_forgives(p);
    judges_strike(p, p->court->plan.from);
    s->aim.target = picks_target(p);
    watches_server(p);
    settles_power(p);

    Spot to;
    const bool is_too_close = settles_target(p, &to), own_side = s->aim.target.x < 0.0f;
    is_struck(p, to);
    if (s->timing.is_off || is_too_close) {
        comes_off_frame(p);
        return;
    }
    lab_adjusts(p);
    if (own_side) {
        s->aim.target = own_view(to, p->is_far);
        finds_net(p);
    } else {
        flies_over(p);
    }
    p->strikes.verdict = decides_in_or_out(p, own_side);
    flies_as_decided(p, to, own_side);
}

// ---- the strike ----

static void feels_stick(Competitor *p) // how fast he pushes it in the last ticks
{
    Push newest[STICK_KEPT];
    const StickKept *k = &p->stick;
    const int now = p->court->tick, most = p->k->swing.notes_kept < STICK_KEPT ? p->k->swing.notes_kept : STICK_KEPT;
    for (int i = 0; i < most; ++i) {
        const int t = now - i, j = t % k->count;
        newest[i] = t < 0 ? (Push){ 0, 0 } : (Push){ k->heading[j], k->strength[j] };
    }
    p->s.ball.stick_burst = stick_burst(newest, most);
}

static void keeps(const Competitor *p) // for the replays, and for whoever asks what was played
{
    const PlannedShot *plan = &p->court->plan;
    const Cord *c = &plan->ball.cord;
    *kept_shot(p) = (ShotKept){ .from = plan->from,
        .lands = plan->ball.struck.to,
        .over_net = plan->over_net,
        .cord = { c->up, c->turn, c->speed_lost, c->spin_lost },
        .seconds = plan->ball.arc.seconds,
        .land_tick = plan->ball.land_tick,
        .row = p->swing.row,
        .power = plan->power,
        .variation = plan->variation,
        .speed = plan->ask.speed,
        .is_mirrored = plan->ball.struck.is_mirrored,
        .mode = p->strikes.fate,
        .fate = p->strikes.verdict,
        .kind = p->s.press.shot.kind,
        .tick = meeting(p)->tick,
        .is = true };
}

static void frames_if_overreached(Competitor *p) // out of reach and mistimed
{
    const float EARLY = -0.1f, LATE = 0.1f;
    State *s = &p->s;
    if (!s->swing.overreaches || (s->timing.at > EARLY && s->timing.at < LATE)) return;
    s->swing.overreaches = false;
    s->timing.is_off = true;
    swing_takes_row(p);
}

static void computer_charges(Competitor *p) // no longer than the ball was in the air
{
    State *s = &p->s;
    const float was = s->press.held;
    s->press.held_ticks = p->court->tick - p->side.hit_at;
    swing_charges(p);
    s->press.held = at_most(was, s->press.held);
}

static int fate_of(Verdict v) { return v == SHOT_IN ? 0 : v == SHOT_NET ? 2 : v == SHOT_LET ? 3 : 1; }

static void notes_shot(Competitor *p)
{
    const State *s = &p->s;
    const PlannedShot *plan = &p->court->plan;
    const Struck *b = &plan->ball.struck;
    const bool is_serve = p->court->phase == PHASE_SERVE;
    p->note = (ShotNote){ .count = p->note.count + 1,
        .tick = p->court->tick,
        .kind = s->press.shot.kind,
        .is_serve = is_serve,
        .is_return = is_returner(p),
        .is_volley = !is_serve && s->meets.is_volley,
        .is_smash = !is_serve && s->meets.is_smash,
        .is_power = s->press.shot.powerful,
        .ticks_there_were = is_serve ? 0 : p->court->tick - p->side.hit_at,
        .ticks_held = s->press.held_ticks,
        .loaded = !s->rally.is_on ? s->press.held
            : s->rally.is_held    ? s->rally.loaded
                                  : 0.0f,
        .pace = s->rally.pace,
        .from_height = b->from.y,
        .speed = arc_launch_kmh(&plan->ball.arc),
        .over_net = arc_height_at_net(&plan->ball.arc) - plan->over_net.y,
        .lift = b->speed > 0.0f ? b->lift : spin_of(p->strikes.kind, b->from.y, b->variation).lift,
        .timing = s->timing.at,
        .quality = s->aim.quality,
        .window = s->rally.is_on ? 2.0f * s->rally.window.perfect + 1.0f : 5.0f,
        .suits = s->rally.is_on ? s->rally.suits : 1.0f,
        .borrowed = s->rally.is_on ? s->rally.borrowed : 0.0f,
        .deep = fabsf(b->to.x),
        .aside = -own_view(b->to, p->is_far).z,
        .fate = fate_of(p->strikes.verdict) };
}

void strike(Competitor *p)
{
    State *s = &p->s;
    frames_if_overreached(p);
    if (p->is_human)
        feels_stick(p);
    else if (!is_server(p) && !s->rally.is_on)
        computer_charges(p);
    s->ball.is_first_volley = s->meets.is_volley && !p->strikes.has_volleyed;
    if (s->meets.is_volley) p->strikes.has_volleyed = true;

    plans_shot(p);
    keeps(p);
    notes_shot(p);
    form_counts_shot(p);
}

void ball_has_left(Competitor *p) { kept_shot(p)->is = meeting(p)->is = p->s.swing.will_hit = false; }
