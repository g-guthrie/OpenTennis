// The computer's shots: when each suits, and how he plays it.
#include "computer.h"

// ---- what they ask ----

// How much of a hurry he would be in.
static float is_hurried(const State *me) { return grows(me->outlook.pace, 1, 6); }

// What a long way leaves of his ease, and what it costs him: at a jog, and at a full run.
static float near_enough(const State *me, float jogging, float rushing) { return mix(1.0f, mix(jogging, rushing, is_hurried(me)), is_far(me)); }
static float far_to_run(const State *me, float when_hurried) { return mix(0.0f, mix(0.2f, when_hurried, is_hurried(me)), is_far(me)); }

// What speaks for a habit against what speaks against it: `least` when all is against it, `most` when all is for it.
static float weighed(float reasons, float doubts, float least, float most)
{
    return mix(least, most, (1.0f + as_share(reasons) - as_share(doubts)) / 2.0f);
}

static bool is_on_his_side(const Among *a) { return a->player->place.z * a->opponent->place.z >= 0.0f; }

// ---- coming to the net after the shot ----

// A slow ball near the middle, himself not far back, and the other one away from the net.
static bool has_room_to_come_in(const Among *a)
{
    const State *me = a->player;
    return fabsf(me->outlook.ball_own.z) < 250 && me->outlook.speed < 45 && off_net(me) < 1400 && off_net(a->opponent) > 800;
}

static bool wants_to_come_in(const Among *a) { return has_room_to_come_in(a) && off_net(a->player) < a->brain->style->comes_in_from; }

// With time left before the ball, or with none.
static bool comes_in_early(const Among *a) { return a->player->swing.ticks_to_ball >= 50 && wants_to_come_in(a); }
static bool comes_in_late(const Among *a) { return a->player->swing.ticks_to_ball < 50 && wants_to_come_in(a); }

// ---- where he aims ----

// The side the ball is on, as he stands.
static float ball_is_right_of(float z) { return z < -100 ? 1.0f : z < 100 ? 0.5f : 0.0f; }
static float ball_is_right(const Among *a) { return ball_is_right_of(a->player->outlook.ball_own.z); }
static float ball_is_left(const Among *a) { return ball_is_right_of(-a->player->outlook.ball_own.z); }

// 1 where the other one is on the left side of the court, 0 on the right, and half between them.
static float he_is_left(const State *other) { return other->place.z < -50 ? 0.0f : other->place.z < 50 ? 0.5f : 1.0f; }
static float he_is_right(const State *other) { return 1.0f - he_is_left(other); }

// ---- the rally ----

// Best with the other one away from the net and near the middle: `middle` says how near, in cm.
static float rallies_if(const State *other, float ease, float effort, float middle, float most)
{
    const float is_central = fades(off_middle(other), middle, 400), is_back = grows(off_net(other), 600, 800);
    return weighed(ease * is_central * is_back, effort + (1.0f - is_central) + (1.0f - is_back), -0.5f, most);
}

static float defender_would_rally(const Among *a)
{
    const State *me = a->player;
    const float ease = curve(me->outlook.speed, 30,1, 60,0.8) * near_enough(me, 0.8f, 0.6f);
    return rallies_if(a->opponent, ease, far_to_run(me, 0.4f), 300, 0.2f);
}

static float would_rally(const Among *a)
{
    const State *me = a->player;
    const float ease = curve(me->outlook.speed, 30,1, 60,0.5) * near_enough(me, 0.6f, 0.0f);
    return rallies_if(a->opponent, ease, far_to_run(me, 1.0f), 100, 0.1f);
}

static ShotHabit rallies(const Among *a)
{
    const bool same_side = is_on_his_side(a);
    return (ShotHabit){
        .slice = 0.2f,
        .topspin = same_side ? 0.4f : 0.7f,
        .flat = same_side ? 0.3f : 0.1f,
        .left = ball_is_left(a),
        .right = ball_is_right(a),
        .close = 0.7f,
        .halfway = 0.3f,
        .holds = curve(a->brain->chance_a, 0,0, 1,0.15),
        .comes_in = comes_in_late(a),
    };
}

// ---- into the open court ----

static float would_play_to_open_court(const Among *a)
{
    const State *me = a->player, *other = a->opponent;
    const float he_is_at_the_net = fades(off_net(other), 200, 500);
    const float he_is_off_centre = mix(mix(0.2f, 0.9f, he_is_at_the_net), 1.0f, grows(off_middle(other), 100, 400));
    const float he_is_central = fades(off_middle(other), 100, 500) * (1.0f - he_is_at_the_net);
    const float reasons = curve(me->outlook.speed, 40,1, 60,0.5) * near_enough(me, 0.8f, 0.4f) * he_is_off_centre;
    return weighed(reasons, far_to_run(me, 0.6f) + he_is_central, -0.5f, 0.5f);
}

static ShotHabit plays_to_open_court(const Among *a)
{
    const State *other = a->opponent;
    const bool same_side = is_on_his_side(a), he_is_in_front = off_net(other) < 600 && off_middle(other) < 250;
    return (ShotHabit){
        .slice = 0.1f,
        .topspin = same_side ? 0.4f : 0.8f,
        .flat = same_side ? 0.5f : 0.1f,
        .left = he_is_right(other),
        .right = he_is_left(other),
        .close = same_side && !he_is_in_front ? 0.0875f : 0.7f,
        .halfway = 0.2f,
        .deep = !same_side ? 0.1f : he_is_in_front ? 0.1857f : 0.7f,
        .holds = curve(a->brain->chance_a, 0,0, 0.5,0.15, 0.5,0.8, 1,1),
        .comes_in = comes_in_early(a),
    };
}

// ---- the attack ----

// A slow ball that he meets inside the court, with time to get there. from: how far off the net he meets it; if_fast: what a fast ball leaves.
static float can_attack(const State *me, float from, float if_fast)
{
    return curve(me->outlook.speed, 40,1, 60,if_fast)
        * near_enough(me, 0.2f, 0.0f)
        * curve(from, 1000,1, 1400,0.8)
        * grows(me->swing.ticks_to_ball, 50, 100);
}

static float hard_to_attack(const State *me, float from)
{
    return far_to_run(me, 1.0f) + 0.5f * grows(from, 1000, 1400) + fades(me->swing.ticks_to_ball, 50, 100);
}

static float defender_would_attack(const Among *a)
{
    const State *me = a->player;
    const float from = fabsf(me->outlook.at.x), he_is_wide = grows(off_middle(a->opponent), 200, 300);
    return weighed(can_attack(me, from, 0.5f) * he_is_wide, hard_to_attack(me, from) + 1.0f - he_is_wide, -0.2f, 0.2f);
}

static float would_attack(const Among *a)
{
    const State *me = a->player;
    const float from = fabsf(me->outlook.own.x);
    return weighed(can_attack(me, from, 0.5f), hard_to_attack(me, from), -0.3f, 0.5f);
}

static float would_hit_to_corners(const Among *a)
{
    const State *me = a->player;
    const float from = fabsf(me->outlook.own.x), he_is_close = fades(off_net(a->opponent), 600, 1000);
    return weighed(can_attack(me, from, 0.2f), hard_to_attack(me, from) + he_is_close, -0.3f, 0.5f);
}

// How long he charges when he attacks: by the draw, up to 0.7 for most. A draw as low as rushed or unhurried is enough for that.
static float holds_for_power(const Among *a, float rushed, float unhurried)
{
    const float enough = a->player->swing.ticks_to_ball >= 65 ? unhurried : rushed;
    return curve(a->brain->chance_a, 0,0.6, enough,0.7, 1,1);
}

static ShotHabit hits_away_from_him(const Among *a, float holds)
{
    const bool same_side = is_on_his_side(a), he_is_on_the_left = a->opponent->place.z >= 0.0f;
    return (ShotHabit){
        .topspin = 0.1f,
        .flat = 0.9f,
        .left = !he_is_on_the_left,
        .right = he_is_on_the_left,
        .close = !same_side,
        .halfway = !same_side,
        .deep = same_side,
        .holds = holds,
        .comes_in = comes_in_early(a),
    };
}

static ShotHabit attacks(const Among *a) { return hits_away_from_him(a, holds_for_power(a, 0.4f, 0.2f)); }
static ShotHabit attacker_attacks(const Among *a) { return hits_away_from_him(a, holds_for_power(a, 0.1f, 0.05f)); }

static ShotHabit goes_for_the_corners(const Among *a, float holds)
{
    const bool is_far_back = fabsf(a->player->outlook.ball.x) > 1500;
    return (ShotHabit){
        .flat = 1.0f,
        .left = 0.45f,
        .centre = 0.1f,
        .right = 0.45f,
        .close = is_far_back ? 1.0f : 0.2f,
        .halfway = is_far_back ? 0.2f : 0.5f,
        .deep = 0.5f,
        .holds = holds,
    };
}

static ShotHabit hits_to_corners(const Among *a) { return goes_for_the_corners(a, holds_for_power(a, 0.3f, 0.1f)); }
static ShotHabit attacker_hits_to_corners(const Among *a) { return goes_for_the_corners(a, holds_for_power(a, 0.1f, 0.05f)); }

// Back to where he has just come from, while he runs in to the middle.
static float would_wrong_foot(const Among *a)
{
    const State *me = a->player;
    const float runs_in = a->brain->he_runs_in, is_on_court = fades(off_middle(a->opponent), 400, 450);
    const float reasons = curve(me->outlook.speed, 40,1, 80,0.6) * near_enough(me, 0.8f, 0.4f) * is_on_court * runs_in;
    const float doubts = far_to_run(me, 0.6f) + (1.0f - is_on_court) + (1.0f - runs_in);
    return weighed(reasons, doubts, -0.5f, 0.5f);
}

static ShotHabit wrong_foots(const Among *a)
{
    return (ShotHabit){
        .topspin = 0.5f,
        .flat = 0.5f,
        .left = he_is_left(a->opponent),
        .right = he_is_right(a->opponent),
        .close = 0.5f,
        .halfway = 0.3f,
        .deep = 0.2f,
        .holds = curve(a->brain->chance_a, 0,0, 0.3,0.15, 0.4,0.7, 0.4,0.8, 1,1),
        .comes_in = comes_in_early(a),
    };
}

// ---- slicing and defending ----

static float defender_would_slice(const Among *a)
{
    const State *me = a->player, *other = a->opponent;
    const float wrong_place = as_share(
        fades(off_net(other), 600, 650) + grows(off_middle(other), 300, 350) + fades(off_net(me), 600, 650));
    const float reasons = curve(me->outlook.speed, 40,1, 60,0.5) * near_enough(me, 0.9f, 0.4f) * (1.0f - wrong_place);
    return weighed(reasons, far_to_run(me, 0.6f) + wrong_place, -0.5f, 0.1f);
}

static float all_rounder_would_slice(const Among *a)
{
    const State *me = a->player;
    const float he_is_central = fades(off_middle(a->opponent), 100, 400);
    const float reasons = curve(me->outlook.speed, 40,1, 60,0.5) * near_enough(me, 0.9f, 0.4f) * he_is_central;
    return weighed(reasons, far_to_run(me, 0.6f) + 1.0f - he_is_central, -0.5f, 0.1f);
}

// Deep to one who stands about the baseline, short to any other.
static ShotHabit slices(const Among *a)
{
    const float back = off_net(a->opponent);
    const bool he_is_at_the_baseline = back > 1000 && back < 1200;
    return (ShotHabit){
        .slice = 1.0f,
        .left = ball_is_left(a),
        .centre = 0.1f,
        .right = ball_is_right(a),
        .close = he_is_at_the_baseline ? 0.0f : 0.9f,
        .deep = he_is_at_the_baseline ? 0.9f : 0.0f,
        .holds = curve(a->brain->chance_a, 0,0.8, 1,1),
    };
}

static float is_driven_off(const State *me)
{
    return far_to_run(me, 1.0f) * grows(fabsf(me->outlook.own.z), 200, 500) * grows(fabsf(me->outlook.own.x), 600, 1000);
}

static float is_well_placed(const State *me)
{
    return fades(fabsf(me->outlook.own.x), 600, 1000) + curve(me->outlook.speed, 40,1, 60,0.2) * near_enough(me, 0.8f, 0.0f);
}

static float defender_would_defend(const Among *a)
{
    const State *me = a->player;
    const float he_is_back = grows(off_net(a->opponent), 500, 600);
    return weighed(is_driven_off(me) * he_is_back, is_well_placed(me) + 1.0f - he_is_back, -0.5f, 0.5f);
}

static float would_defend(const Among *a) { return weighed(is_driven_off(a->player), is_well_placed(a->player), -0.5f, 0.2f); }

static ShotHabit defends(const Among *a)
{
    return (ShotHabit){
        .slice = 0.6f,
        .topspin = 0.2f,
        .flat = 0.2f,
        .left = ball_is_left(a),
        .centre = 0.1f,
        .right = ball_is_right(a),
        .close = 0.1f,
        .halfway = 0.2f,
        .deep = 0.7f,
        .holds = curve(a->brain->chance_a, 0,0.1, 1,0.9),
    };
}

// ---- against one at the net, or far behind ----

static float would_pass(const Among *a)
{
    const State *other = a->opponent;
    const float he_is_at_the_net = fades(off_net(other), 500, 600) * fades(off_middle(other), 250, 300);
    return 0.5f * as_share(a->player->ball.from_rush + he_is_at_the_net);
}

static ShotHabit passes(const Among *a)
{
    const float he = a->opponent->place.z;
    return (ShotHabit){
        .slice = 0.05f,
        .topspin = 0.7f,
        .flat = 0.2f,
        .left = he < -50 ? 0.45f : 0.0f,
        .centre = 0.1f,
        .right = he >= 50 ? 0.45f : 0.0f,
        .close = 1.0f,
        .holds = curve(a->brain->chance_a, 0,0, 0.3,0.15, 0.5,0.7, 1,1),
    };
}

static float would_lob(const Among *a)
{
    const State *me = a->player;
    return 0.5f * curve(me->outlook.speed, 40,0.8, 60,1) * mix(0.8f, 1.0f, is_far(me)) * fades(off_net(a->opponent), 300, 600);
}

static ShotHabit lobs(const Among *a)
{
    return (ShotHabit){
        .lob = 1.0f,
        .left = 0.2f,
        .centre = 0.6f,
        .right = 0.2f,
        .deep = 1.0f,
        .holds = curve(a->brain->chance_a, 0,0, 0.8,0.15, 0.9,0.7, 1,1),
    };
}

static float would_drop_shot(const Among *a)
{
    const State *me = a->player;
    const float is_easy = fades(me->outlook.speed, 40, 60) * (1.0f - is_far(me)) * (1.0f - is_hurried(me));
    return mix(-0.1f, 0.3f, is_easy * grows(off_net(a->opponent), 1400, 1600));
}

static ShotHabit plays_drop_shot(const Among *a)
{
    const State *me = a->player;
    return (ShotHabit){
        .drop = 1.0f,
        .left = 0.2f,
        .centre = 0.6f,
        .right = 0.2f,
        .close = 1.0f,
        .holds = curve(a->brain->chance_a, 0,0, 1,0.5),
        .comes_in = a->brain->style->follows_drop_shots && has_room_to_come_in(a) && me->swing.ticks_to_ball < 50 && off_net(me) < 1000,
    };
}

// ---- the return ----

static float if_server_stays_back(const Among *a) { return mix(1.0f, -1.0f, a->player->ball.from_rush); }
static float if_server_comes_in(const Among *a) { return mix(-1.0f, 1.0f, a->player->ball.from_rush); }

static ShotHabit returns_deep(const Among *a)
{
    return (ShotHabit){
        .slice = 0.05f,
        .topspin = 0.15f,
        .flat = 0.8f,
        .left = 0.45f,
        .centre = 0.1f,
        .right = 0.45f,
        .close = 0.1f,
        .halfway = 0.2f,
        .deep = 0.7f,
        .holds = curve(a->brain->chance_a, 0,0, 0.6,0.15, 0.8,0.7, 1,1),
    };
}

static ShotHabit returns_short(const Among *a)
{
    return (ShotHabit){
        .slice = 0.15f,
        .topspin = 0.5f,
        .flat = 0.35f,
        .left = 0.4f,
        .centre = 0.2f,
        .right = 0.4f,
        .close = 1.0f,
        .holds = curve(a->brain->chance_a, 0,0, 1,0.4),
    };
}

// ---- the plays ----

const Play RALLY = { .suits = would_rally, .shot = rallies };
const Play DEFENDER_RALLY = { .suits = defender_would_rally, .shot = rallies };
const Play OPEN_COURT = { .suits = would_play_to_open_court, .shot = plays_to_open_court };
const Play ATTACK = { .suits = would_attack, .shot = attacks };
const Play DEFENDER_ATTACK = { .suits = defender_would_attack, .shot = attacks };
const Play ATTACKER_ATTACK = { .suits = would_attack, .shot = attacker_attacks };
const Play TO_CORNERS = { .suits = would_hit_to_corners, .shot = hits_to_corners };
const Play ATTACKER_TO_CORNERS = { .suits = would_hit_to_corners, .shot = attacker_hits_to_corners };
const Play WRONG_FOOT = { .suits = would_wrong_foot, .shot = wrong_foots };
const Play DEFENDER_SLICE = { .suits = defender_would_slice, .shot = slices, .not_at_a_smash = true };
const Play ALL_ROUNDER_SLICE = { .suits = all_rounder_would_slice, .shot = slices, .not_at_a_smash = true };
const Play DEFEND = { .suits = would_defend, .shot = defends, .not_at_a_smash = true };
const Play DEFENDER_DEFEND = { .suits = defender_would_defend, .shot = defends, .not_at_a_smash = true };
const Play PASS = { .suits = would_pass, .shot = passes, .not_at_a_smash = true };
const Play HIGH_LOB = { .suits = would_lob, .shot = lobs, .not_at_a_smash = true };
const Play DROP = { .suits = would_drop_shot, .shot = plays_drop_shot, .not_at_a_smash = true };
const Play DEEP_RETURN = { .suits = if_server_stays_back, .shot = returns_deep };
const Play SHORT_RETURN = { .suits = if_server_comes_in, .shot = returns_short };
