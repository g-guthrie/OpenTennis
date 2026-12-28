// Where the computer waits, how soon he runs, how well he times a stroke, and from where he likes to hit.
#include "computer.h"

// ---- waiting for the answer: at the net or at the baseline ----

// How well he reads what comes, by how well he returns.
static float reads_ball(const State *me) { return curve(me->rating.receiving, 0,0, 0.4,0.2, 0.6,1); }

// Ticks before he sets off: the fresher he is and the better he returns, the fewer.
static float slow_to_start(const State *me)
{
    return mix(curve(me->tired.vigor, 0,6, 0.8,2), curve(me->tired.vigor, 0,2, 0.8,0), reads_ball(me));
}

// He goes in after a shot he means to follow, when the net is that much nearer than the baseline, or by his own place on the court.
// patience: what is left of his slowness to start.
static WaitHabit waits(const Among *a, bool from_here, float nearer, float patience)
{
    const State *me = a->player;
    const BrainNumbers *mind = a->brain;
    const bool is_nearer = mind->speed_to_net - mind->speed_to_baseline < nearer;
    const bool to_net = mind->follows_shot || is_nearer || from_here;
    return (WaitHabit){
        .to_net = to_net,
        .hurries = to_net && off_net(me) > 600,
        .starts_after = patience * slow_to_start(me),
    };
}

static bool stands_within(const State *me, float middle, float net) { return off_middle(me) < middle && off_net(me) < net; }
static bool is_stretched_wide(const State *who) { return fabsf(who->outlook.own.z) > 500; }
static float does_not_follow(const Among *a) { return a->brain->follows_shot ? 0.0f : 1.0f; }

WaitHabit defender_waits(const Among *a)
{
    const State *me = a->player;
    return waits(a, stands_within(me, 150, 1050) && a->brain->chance_a >= 0.8f, -4, curve(off_net(me), 1000,0.8, 1200,1));
}

WaitHabit attacker_waits(const Among *a)
{
    const State *me = a->player, *other = a->opponent;
    const bool from_here = stands_within(me, 200, 1050) && is_stretched_wide(other) && a->brain->chance_a >= 0.7f;
    return waits(a, from_here, 0, curve(off_net(me), 1000,0.5, 1200,1) * does_not_follow(a) * grows(off_net(other), 1000, 1200));
}

WaitHabit serve_and_volley_waits(const Among *a)
{
    const State *me = a->player, *other = a->opponent;
    const bool he_goes_my_way = other->outlook.own.z * me->place.z >= 0.0f;
    const bool from_here = stands_within(me, he_goes_my_way ? 200 : 300, 1300) && is_stretched_wide(other) && off_net(other) > 800;
    return waits(a, from_here, 2, curve(off_net(me), 1000,0.8, 1200,1) * does_not_follow(a));
}

WaitHabit all_rounder_waits(const Among *a)
{
    const State *me = a->player;
    const bool he_is_in_trouble = me->other_trouble >= 0.8f || is_stretched_wide(a->opponent);
    const bool from_here = stands_within(me, 200, 1050) && he_is_in_trouble && a->brain->chance_a >= 0.5f;
    return waits(a, from_here, 0, curve(off_net(me), 1000,0.8, 1200,1) * does_not_follow(a));
}

// ---- running to the ball ----

// He sets off late when he is tired and far from his best place, and later still for a drop shot or a lob.
RunHabit computer_runs(const Among *a)
{
    const State *me = a->player;
    const BrainNumbers *mind = a->brain;
    const float breath = mix(curve(me->tired.vigor, 0,16, 1,8), curve(me->tired.vigor, 0,8, 1,4), reads_ball(me));
    const float after_a_rest = breath * curve(off_net(me), 1000,0.5, 1200,1) * grows(mind->far_from_best, 250, 300);
    const float ticks = after_a_rest + 10.0f * as_share(me->ball.is_drop + me->ball.is_lob);
    return (RunHabit){
        .volley = mind->wait.to_net,
        .shows = mind->speed_round_ball < 2,
        .rest_ticks = mix(ticks, at_most(ticks, 10.0f), me->ball.is_return),
    };
}

// ---- timing, and the place to hit from ----

float rule_computer_lets_go(const Among *a)
{
    const State *me = a->player;
    const float draw = a->brain->second_draw;
    const float effort = is_far(me) * curve(me->outlook.pace, 2,0.2, 6,0.6);
    const float ease = 1.0f - effort - curve(me->tired.vigor, 0.2,0.4, 0.6,0) - curve(me->outlook.speed, 40,0, 60,0.4);
    return mix(
        curve(draw, 0,-1, 0.05,-0.6, 0.3,-0.4, 0.5,-0.3, 0.8,0, 0.9,0.3, 0.95,0.6, 1,1),
        curve(draw, 0,-1, 0.05,-0.6, 0.3,-0.3, 0.5,-0.2, 0.8,0, 0.9,0.2, 1,1),
        mix(curve(ease, 0,0, 0.8,1), curve(ease, 0,0.8, 0.8,1), me->ball.is_return));
}

float rule_computer_judges_ground(const Judged *place)
{
    const float extra_pace = place->speed - place->least;
    const float by_height = curve(place->height, 0,0, 80,0.2, 100,0.8, 150,1, 180,0.6, 250,0);
    return mix(
        0.6f * curve(extra_pace, 0,1, 1,0.9, 2,0.6, 3,0) + 0.4f * by_height,
        0.7f * curve(extra_pace, 0,1, 1,0) + 0.3f * by_height,
        curve(place->least, 2,0, 5,0.8, 6,1));
}

float rule_computer_judges_volley(const Judged *place)
{
    return 0.4f * curve(place->height, 0,0, 80,0.2, 120,0.6, 150,1, 200,0.6, 250,0.4);
}
