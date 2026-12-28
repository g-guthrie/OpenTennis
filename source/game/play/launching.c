// The flight a shot is sent on: found by trial, over the net, into it, or off its cord.
#include "player_parts.h"
#include "../move/dice.h"

// ---- the flight there ----

static ShotFound finds(Competitor *p)
{
    PlannedShot *plan = &p->court->plan;
    plan->ask.power = plan->ball.struck.power;
    plan->ask.net_height = plan->ball.net_height;
    plan->ask.ball_radius = plan->ball.ball_radius;
    plan->ask.is_framed = p->strikes.fate == BALL_FRAMED;
    plan->ask.faster = plan->ball.struck.faster;
    plan->ask.lower = plan->ball.struck.lower;
    return flight_plan(&plan->ball, p->strikes.kind, &plan->ask);
}

static ShotFound finds_by_kind(Competitor *p)
{
    p->court->plan.ask.by_kind = true;
    return finds(p);
}

void finds_net(Competitor *p)
{
    PlannedShot *plan = &p->court->plan;
    plan->over_net = net_crossing(plan->ball.struck.from, plan->ball.struck.to, &p->k->shot.cord);
    plan->ball.net_height = plan->over_net.y;
}

static void from_the_racket(Flight *b)
{
    b->struck_at = 0;
    b->is_new = b->is_on = true;
}

// Flown over the net once: the formulas for a let ask how high it was there.
static void tries(Competitor *p)
{
    PlannedShot *plan = &p->court->plan;
    from_the_racket(&plan->ball);
    flight_over_net(&plan->ball, p->strikes.kind);
    plan->above_net = plan->ball.at.y - plan->over_net.y;
}

// Would a ball as fast as this one touch the cord, if it came down right behind the net?
static bool only_just_passes(Competitor *p)
{
    PlannedShot *plan = &p->court->plan;
    const Spot to = plan->ball.struck.to;
    plan->ask.speed = p->strikes.speed;
    plan->ask.by_kind = false;
    plan->ball.struck.to = past_net(plan->ball.struck.from, to, p->k->shot.past_net);
    const float height = finds(p).height_at_net;
    plan->ask.by_kind = true;
    plan->ball.struck.to = to;
    return height < plan->ball.net_height;
}

void at_height(Competitor *p, float height) // as fast as it was, but over the net at this height, cm
{
    PlannedShot *plan = &p->court->plan;
    plan->ask = (ShotAsk){ .power = plan->ball.struck.power,
        .net_height = plan->ball.net_height,
        .ball_radius = plan->ball.ball_radius,
        .speed = p->strikes.speed,
        .height = height };
    flight_cross_at(&plan->ball, p->strikes.kind, &plan->ask, p->k->shot.past_net);
}

static Cord cord_takes(Competitor *p) { return rule_net_cord(random_between(&p->court->dice, 0.0f, 1.0f)); }

void clips_cord(Competitor *p)
{
    PlannedShot *plan = &p->court->plan;
    Flight *b = &plan->ball;
    const Lines *l = &p->strikes.lines;
    at_height(p, plan->over_net.y);
    b->mode = p->strikes.fate = BALL_LET_IN;
    from_the_racket(b);
    b->struck.power = plan->power;
    flight_over_net(b, p->strikes.kind);
    b->cord = cord_takes(p);
    from_the_racket(b);
    flight_to_bounce(b, p->strikes.kind); // off the cord it comes down wherever that is
    const Spot down = own_view(b->at, p->is_far);
    if (fabsf(down.x) > l->x_most || down.z < l->z_least || down.z > l->z_most) b->mode = p->strikes.fate = BALL_LET_OUT;
}

void off_frame(Competitor *p)
{
    Struck *b = &p->court->plan.ball.struck;
    Random *dice = &p->court->dice;
    if (p->s.timing.is_off) {
        const float x = random_between(dice, -800.0f, -400.0f), z = random_between(dice, -400.0f, 400.0f); // cm
        const Spot off = { x, 0, z };
        b->to = spot_flat(b->from.x < 0.0f ? spot_add(b->from, off) : spot_sub(b->from, off));
    }
    finds_by_kind(p);
}

void goes_out(Competitor *p)
{
    p->court->plan.ball.struck.to = own_view(p->s.aim.target, p->is_far);
    finds_by_kind(p);
}

// To his own side, the ball boy or so: worked out as if there were no net between.
void stays_on_own_side(Competitor *p, Spot aimed)
{
    Struck *b = &p->court->plan.ball.struck;
    const Spot to = own_view(p->s.aim.target, p->is_far);
    const float further = fabsf(aimed.x - b->from.x) * 0.5f + fabsf(aimed.x);
    const Spot shift = { aimed.x > 0.0f ? -further : further, 0, 0 };
    b->to = spot_add(to, shift);
    b->from = spot_add(b->from, shift);
    finds_by_kind(p);
    b->to = spot_sub(b->to, shift);
    b->from = spot_sub(b->from, shift);
}

void goes_in(Competitor *p) // a bit shorter than aimed
{
    const bool is_far = p->is_far;
    Ray line;
    const Targets t = targets_with(p, 1.0f);
    const Spot shorter = fall_short(p->s.aim.target, p->court->plan.ball.struck.from, p->s.made.falls_short, is_far, &line);
    Spot to = keep_in_quad(shorter, &line, &t.edge);
    to.x = at_least(FROM_THE_NET, to.x);
    p->court->plan.ball.struck.to = own_view(to, is_far);
    finds_by_kind(p);
}

void flies_over(Competitor *p)
{
    PlannedShot *plan = &p->court->plan;
    plan->ball.mode = p->strikes.fate = BALL_IN;
    p->strikes.speed = finds_by_kind(p).speed;
    finds_net(p);
    tries(p);
    plan->only_just = only_just_passes(p);
}
