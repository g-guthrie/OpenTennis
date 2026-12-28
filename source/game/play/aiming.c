// How well he hits the ball, where he aims it, and whether that goes in.
#include "player_parts.h"
#include "../move/dice.h"

static const float RACKET_HIGH = 200.0f; // nobody hits a ball above it, cm

static const ShotFormulas *formulas_of(const Competitor *p) { return &SHOT_FORMULAS[p->s.shot.rule - 1]; }

// ---- the ball he hits ----

static const BallMoment *moment_now(const Competitor *p)
{
    const Forecast *f = &p->court->way;
    if (!f->count) return NULL;
    const int i = meeting(p)->tick - f->moment[0].tick;
    return i >= 0 && i < f->count ? &f->moment[i] : NULL;
}

// How well he likes to meet the ball where he does.
static float comfort_at(Competitor *p, const BallMoment *at) { return at->tick < meeting(p)->tick ? 0.0f : likes_moment(p, at); }

// Where he pushes the stick, as the formulas ask for it.
static void tells_stick(Competitor *p)
{
    State *s = &p->s;
    const Stick now = s->aim.stick.now;
    const StickSays says = stick_says((Stick){ now.across, p->is_far ? -now.along : now.along }, &p->k->shot.sectors);
    s->room.deep = says.up;
    s->room.shallow = says.down;
    s->room.sideways = says.sideways;
    s->room.still = says.still;
    s->room.left = says.low;
    s->room.right = says.high;
}

static void tells_ball(Competitor *p, const BallMoment *at)
{
    const float KMH = 3.6f, NOT_YET = 1000; // ticks: it has not bounced
    State *s = &p->s;
    court_hit_from(p->court, at->at);
    s->swing.backs_off = retreats_from_net(s->swing.backs_off, s->shot.serves_by_button || s->shot.serves_by_stick, s->stood.x,
        own_view(at->at, p->is_far).x, s->meets.may_ground, s->meets.is_smash);
    s->shot.comfort = comfort_at(p, at);
    swing_measures_run(p);

    s->ball.speed = p->side.ball_lift;
    const float square = spot_dot(at->speed, at->speed), r = 1.0f / sqrtf(square), rest = -((square * 0.5f) * (r * r) - 0.5f);
    s->ball.speed_at_contact = (square == 0.0f ? square : square * (r * rest + r)) * KMH;
    if (meeting(p)->is) {
        const int hit_at = meeting(p)->tick, bounces_at = p->path.count ? p->path.at[p->path.bounce].tick : 0;
        s->ball.ticks_after_bounce = hit_at < bounces_at ? NOT_YET : (float)(hit_at - bounces_at);
    }
    tells_stick(p);
}

static void tells_shot(Competitor *p)
{
    State *s = &p->s;
    Random *dice = &p->court->dice;
    const BallMoment *at = s->shot.is_serve ? NULL : moment_now(p);
    if (at) tells_ball(p, at);
    s->ball.slice_poison = p->court->phase != PHASE_SERVE && p->side.shot == SLICE &&
        has_talent(other_player(p), NAME_POISONED_SLICES);
    s->aim.spread = random_between(dice, 0, 1);
}

// ---- how well he hits it ----

// The computer has settled beforehand how good its serve is.
static bool settles_its_serve(const Competitor *p) { return p->s.shot.is_serve && !p->is_human; }

void sees_strike(Competitor *p) // the ball as it is met, and what he asks for
{
    swing_tells_row(p);
    tells_shot(p);
}

void judges_strike(Competitor *p, Spot from)
{
    State *s = &p->s;
    s->made.net_chance = s->made.falls_short = s->made.extra_wide = s->made.extra_side = 0;
    s->ball.by_height = line_value(&p->k->shot.by_height[p->is->is_woman][p->build], from.y);

    if (settles_its_serve(p))
        s->made.grade = p->brain.serve.aiming;
    else
        formulas_of(p)->aim(&p->among, &s->made);
    if (s->shot.is_serve) {
        s->aim.quality = s->made.grade;
    } else {
        s->shot.dice = random_between(&p->court->dice, 0.0f, 1.0f);
        s->aim.quality = p->is_human ? rule_strike_quality(&p->among) : rule_computer_strike_quality(&p->among);
    }
}

// ---- where to: the target is in his own view ----

enum { TARGETS_RALLY, TARGETS_RETURN }; // the rows a shot takes its targets from

Targets targets_with(Competitor *p, float quality)
{
    const Spot place = p->s.place;
    const int *to = p->k->shot.goes_to[p->swing.row];
    const bool returns = is_returner(p) && to[TARGETS_RETURN] >= 0;
    return targets_from(&p->k->shot.target[to[returns ? TARGETS_RETURN : TARGETS_RALLY]], place,
        p->s.shot.is_serve ? p->court->to_left_court : on_left_half(place), quality);
}

Spot picks_target(Competitor *p)
{
    State *s = &p->s;
    const Targets t = targets_with(p, s->aim.quality);
    Stick by;
    s->aim.is_given = aimed_with(&by, &s->aim.stick, p->is_human && is_server(p), p->is_far);
    return s->aim.is_given ? target_of(&t, by) : t.middle;
}

void watches_server(Competitor *p)
{
    State *s = &p->s;
    s->ball.wrong_foots = false;
    if (s->shot.is_serve) return;
    const Spot at = other_player(p)->s.place;
    const float room = own_view(at, !p->is_far).z > 0 ? s->room.left : s->room.right;
    if (passes_server(at, other_player(p)->lately.way_average, p->k->shot.server_fast, p->k->shot.server_cone, room))
        s->ball.wrong_foots = true;
}

void settles_power(Competitor *p)
{
    const ShotRule *rule = formulas_of(p)->prepares;
    for (int i = 0; i < MOST_PREPARED && rule[i]; ++i) rule[i](&p->among, &p->s.made);
    p->court->plan.power = p->s.made.power;
    p->court->plan.variation = p->s.made.variation;
}

Spot within_reach(Competitor *p)
{
    const State *s = &p->s;
    p->strikes.racket_low = rule_racket_reach(&p->among);
    const Reachable r = { RACKET_HIGH, p->strikes.racket_low, p->strikes.from, p->strikes.to };
    return nearest_target(s->aim.target, own_view(p->court->plan.from, p->is_far), &r);
}

void aims_past_opponent(Competitor *p, Spot me)
{
    State *s = &p->s;
    if (s->aim.is_given && !s->shot.is_serve) {
        const float room[2] = { s->made.extra_side, s->made.extra_wide };
        aim_past(&s->aim.target, me, own_view(other_player(p)->s.place, true), room);
    }
}

// ---- in or out ----

static Spot aims_out(Competitor *p)
{
    const float STILL = 0.1f;
    State *s = &p->s;
    Stick *now = &s->aim.stick.now;
    s->aim.quality = s->made.beyond + 1.0f;
    if (fabsf(now->across) < STILL && fabsf(now->along) < STILL) *now = (Stick){ 0, 1 };
    return picks_target(p);
}

// A roll of the dice against the chances the formulas gave; then the target is put where that holds.
Verdict decides_in_or_out(Competitor *p, bool own_side)
{
    State *s = &p->s;
    const Spot target = s->aim.target;
    const bool settled = p->court->phase == PHASE_SERVE && !p->is_human; // the computer has settled these for its serve
    const ServeHabit *serve = &p->brain.serve;
    if (settled) s->made.beyond = serve->beyond;
    const float out = settled ? serve->misses : within(s->made.out_chance, 0.0f, 1.0f);
    const Chances c = { out, rule_let_chance(p->court->plan.above_net), s->made.net_chance, p->court->plan.only_just };
    const Fan f = { RACKET_HIGH, p->strikes.racket_low, p->strikes.from, p->strikes.to };
    const Shooter from = { p->court->plan.from, p->is_far, p->court->phase == PHASE_SERVE };

    Verdict v = roll_verdict(target, &from, &c, &p->strikes.lines, &f, &p->court->dice);
    if (v == SHOT_IN) {
        s->aim.target = put_in(target, &p->strikes.lines);
    } else if (v == SHOT_OUT) {
        if (!own_side) {
            if (!is_past_lines(target, &p->strikes.lines)) s->aim.target = put_out(aims_out(p), &p->strikes.lines);
            v = keep_out(&s->aim.target, target, &from, &p->strikes.lines, &f, &p->court->dice);
        }
        if (v == SHOT_OUT) v = how_far_out(s->aim.target, &p->strikes.lines, &p->k->shot.room);
    }
    s->aim.target.x = off_the_net(s->aim.target.x);
    return v;
}
