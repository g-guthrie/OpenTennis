#include "lab.h"

#include "../flight/shot.h"
#include "../rules/rules.h"

int lab_shot(Kind kind, bool is_held) { return (kind == TOPSPIN ? 1 : kind == SLICE ? 2 : 0) + (is_held ? LAB_TAPS : 0); }

// ---- how strong it is ----

static const float USUAL_SKILL = 0.65f; // of a man whom the numbers of the shots are meant for

float lab_skill(const Lab *l, float skill, float vigor) { return skill * mix(1 - l->rule[TIRED_RATING] / 100, 1, vigor); }

LabPace lab_pace(const Lab *l, float skill)
{
    const float below = l->rule[SLOWEST] / 100, slowest = 1 - below; // so that the middle of a usual man is 1
    return (LabPace){ slowest, at_least(1 + below + l->rule[SPEED_BY_RATING] / 100 * (skill - USUAL_SKILL), slowest) };
}

float lab_pace_drawn(const LabPace *p, float luck) { return ((p->slowest + p->fastest) + luck * (p->fastest - p->slowest)) / 2; }

// What the height and the stretch leave him, 0 to 1. The same is missing from the speed, and the less there is the worse he aims.
float lab_suits(const Lab *l, int shot, const LabStrike *how)
{
    const float USUAL_STATURE = 185, *n = l->shot[shot], *rule = l->rule;
    const float his = how->stature > 0 ? how->stature : USUAL_STATURE,
                at = how->height * mix(his, USUAL_STATURE, rule[STATURE] / 100);
    const float lower = how->hands == ONE_HANDED ? 0.12f * rule[ONE_HANDED_HIGH] / 100 : 0;
    const float minds = how->hands == ONE_HANDED ? 1 : rule[how->hands == FOREHAND ? FOREHAND_HIGH : TWO_HANDED_HIGH] / 100;
    const float low = curve(at + 100 - rule[COMFORT_LOW], 25, 1, 50, 0.7, 75, 0.2, 100, 0) * n[LOSES_LOW];
    const float high = curve(at / (1 - lower) + 125 - rule[COMFORT_HIGH], 125, 0, 150, 0.28, 175, 0.72, 200, 1) * n[LOSES_HIGH] *
        minds;
    const float loses = at_most(at_least(low, high) / 100 * (1 - how->calm), 0.9f);
    return (1 - loses) * (1 - how->stretch * n[LOSES_STRETCHED] / 100);
}

float lab_strength(const Lab *l, int shot, const LabStrike *how)
{
    const float *n = l->shot[shot], *rule = l->rule;
    const float charge = powf(how->charge, rule[METER_CURVE]);
    const float charged = shot < LAB_TAPS
        ? 1
        : mix(n[EMPTY] / 100, 1, charge) * (1 + how->red * rule[RED_BONUS] / 100) * (1 - how->over * rule[OVER_LOSES] / 100);
    const float feet = (1 - how->runs * rule[RUN_LOSES] / 100) * (1 - how->stumbles * rule[STUMBLE_LOSES] / 100) *
        (1 + how->forward * rule[FORWARD_GAINS] / 100);
    const float place = (1 - how->jams * rule[JAM_LOSES] / 100) * (1 - how->half * rule[HALF_LOSES] / 100) *
        (1 - how->rises * rule[RISE_LOSES] / 100);
    const float is = charged * lab_suits(l, shot, how) * (1 - how->costs * n[MISTIMED_STRENGTH] / 100) * feet * place *
        (1 + how->stronger);
    return at_least(is, n[LEAST_STRENGTH] / 100);
}

// ---- where to ----

// The sharp angles open up as he comes forward, and when he was drawn wide and is still on his feet.
static float angle_open(const Lab *l, Spot from, float across, float stretch)
{
    const float WIDE_ADDS = 0.25f, wide = from.z * (across > 0 ? -1.0f : 1.0f); // above 0: he hits across the court
    const float nearer = curve(from.x, -1489, 0, -1289, 0.21, -1189, 0.43, -1089, 0.64, -989, 0.86, -640, 1);
    return as_share(mix(l->rule[ANGLE_FROM_DEEP] / 100, 1, nearer) + WIDE_ADDS * curve(wide, 200, 0, 500, 1) * (1 - stretch));
}

// How far it goes another way than the ball came from, 0 to 1.
static float turned_aside(Spot from, Spot to, float came)
{
    const float LITTLE = 0.12f, MUCH = 0.45f; // radians
    return as_share((fabsf(atanf((to.z - from.z) / at_least(to.x - from.x, 1)) - atanf(came)) - LITTLE) / (MUCH - LITTLE));
}

static float widened(const Lab *l, int shot, const LabStrike *how) // how many times as wide as at its best
{
    const float SLOW = l->rule[SLOW_BALL], FAST = at_least(l->rule[FAST_BALL], SLOW + 1); // km/h, as it is met
    const float *n = l->shot[shot];
    float by = mix(l->rule[PERFECT_LUCK] / 100, n[MISTIMED_SPREAD], how->costs);
    by *= mix(n[SLOW_SPREAD], 1, (how->incoming - SLOW) / (FAST - SLOW));
    by *= mix(l->rule[HARD_SPREAD], 1, lab_suits(l, shot, how));
    by *= mix(1, l->rule[RUN_SPREAD], how->runs) * mix(1, l->rule[STUMBLE_SPREAD], how->stumbles);
    by *= at_least(1 + (USUAL_SKILL - how->skill) * l->rule[SKILL_SPREAD] / 100, 0.5f);
    if (shot >= LAB_TAPS)
        by *= mix(n[EMPTY_SPREAD], 1, powf(how->charge, l->rule[METER_CURVE])) / (1 + how->red * l->rule[RED_BONUS] / 100);
    return by / at_least(how->precise, 0.1f);
}

LabCluster lab_cluster(const Lab *l, int shot, LabAim aim, Spot from, const LabStrike *how)
{
    const float SHORTEST = 200; // cm
    const float *n = l->shot[shot], is_short = as_share(-aim.along), is_deep = as_share(aim.along);
    const float sharp = is_short * angle_open(l, from, aim.across, how->stretch) * mix(0.5f, 1, lab_suits(l, shot, how));
    float depth = aim.is_free ? n[FREE_DEPTH] : mix(mix(n[MIDDLE_DEPTH], n[DEEP_DEPTH], is_deep), n[SHORT_DEPTH], sharp);
    float side = mix(mix(n[MIDDLE_SIDE], n[DEEP_SIDE], is_deep), n[SHORT_SIDE], sharp);
    depth -= n[WIDE_SHORT] * is_deep * fabsf(aim.across);
    depth -= n[MISTIMED_SHORT] * how->costs * (1 - is_short);
    depth -= l->rule[HARD_SHORT] * (1 - lab_suits(l, shot, how)) * (1 - is_short);
    side *= 1 - n[MISTIMED_MIDDLE] / 100 * how->costs;
    const float hurried = at_least(how->runs, how->stretch);
    depth -= n[RUN_SHORT] * hurried * (1 - is_short);
    side *= 1 - n[RUN_MIDDLE] / 100 * hurried;
    side += n[MISTIMED_WIDE] * how->costs;
    if (shot >= LAB_TAPS) depth -= n[EMPTY_SHORT] * (1 - powf(how->charge, l->rule[METER_CURVE])) * (1 - is_short);
    const float wider = (1 + how->unsure) * widened(l, shot, how) * mix(1, n[SHORT_SPREAD] / 100, sharp);
    side *= 1 - how->to_middle;
    const Spot to = { at_least(depth, SHORTEST), 0, side * aim.across };
    const float is_cross = from.z * to.z < 0 ? as_share(-from.z * aim.across / 100)
                                             : 0; // from beyond the middle to the other side
    const float way = mix(n[LINE_SPREAD], n[CROSS_SPREAD], is_cross) *
        mix(1, n[CHANGE_SPREAD], how->is_rally ? turned_aside(from, to, how->came) : 0);
    return (LabCluster){ to, n[SPREAD_DEPTH] * wider, n[SPREAD_SIDE] * wider * way };
}

// ---- the flight ----

// The pull of the spin on a ball, by its turns a minute, as it was measured on real ones: the lift is 1 / (2 + v / v_spin) of what the air
// ahead of it presses with. v_spin: how fast its surface turns. The game's balls have one force all the way, so v is that of the whole flight.
static const float RADIUS = 0.033f, PRESSES = 0.00207f, OF_LAUNCH = 0.85f,
                   TURN = 6.2831853f; // m; newtons at 1 m/s; of the speed at the racket

static float lift_of(float turns, float kmh) // newtons, as in Struck: topspin below 0
{
    const float v = kmh / 3.6f * OF_LAUNCH, v_spin = at_least(fabsf(turns), 1) * TURN / 60 * RADIUS,
                lift = PRESSES * v * v / (2 + v / v_spin);
    return turns > 0 ? -lift : lift;
}

static float turns_of(float lift, float kmh) // and back
{
    const float v = kmh / 3.6f * OF_LAUNCH, slows = PRESSES * v * v / at_least(fabsf(lift), 0.001f) - 2;
    const float turns = v / at_least(slows, 0.5f) / RADIUS * 60 / TURN;
    return lift < 0 ? turns : -turns;
}

static LaunchFound launched_with(Arc *a, LaunchBy by, float kmh, float height, float turns)
{
    enum { MOST = 6 };

    const float SAME = 0.05f; // km/h
    LaunchFound f = { .speed = kmh };
    float before = 0;
    for (int i = 0; i < MOST && fabsf(f.speed - before) > SAME; ++i) { // the pull goes by the speed, the speed by the pull
        before = f.speed;
        f = launch_for(a, by, kmh, height, lift_of(turns, before));
        if (by == LAUNCH_AT_HEIGHT) f.speed = (f.speed + before) / 2;
    }
    return f;
}

static float keeps_spin(const Lab *l, int shot, const LabStrike *how)
{
    const float *n = l->shot[shot], empty = shot < LAB_TAPS ? 0 : 1 - how->charge;
    return (1 - n[EMPTY_SPIN] / 100 * empty) * (1 - n[HARD_SPIN] / 100 * (1 - lab_suits(l, shot, how))) *
        (1 + l->rule[SPIN_BY_RATING] / 100 * (how->skill - USUAL_SKILL));
}

LabFlight lab_flies(const Lab *l, int shot, const LabStrike *brings, Arc *a, float net_height)
{
    LabStrike meant = *brings;
    meant.costs = 0;
    const LabStrike *how = &meant;
    const float *n = l->shot[shot], LOWEST = 5, TOO_HIGH = 35; // cm over the cord; and more than it should be
    const float strength = lab_strength(l, shot, how) * how->pace, more = at_least(strength - 1, 0), less = at_most(strength, 1);
    const float borrowed = (n[BORROWS] / 100 + how->takes) * how->incoming;
    const float further_in = curve(fabsf(a->from.x), 400, 1.2, 640, 1, 1189, 0),
                lower = 1 - l->rule[CLOSER_LOWER] / 100 * further_in;
    const float over = curve(fabsf(a->to.x), 400, n[SHORT_CLEARANCE], 950, n[CLEARANCE]) *
        lower; // by how far behind the net it is meant
    const LaunchFound usual = n[FOLLOWS] == SPIN_FOLLOWS
        ? launch_for(a, LAUNCH_AT_BOTH, n[SPEED], net_height + over, 0)
        : launched_with(a, (LaunchBy)n[FOLLOWS], n[SPEED], net_height + over, n[SPIN]);
    const float turns = n[FOLLOWS] == SPIN_FOLLOWS ? turns_of(usual.lift, usual.speed) : n[SPIN];
    // What he lacks is missing from the speed and the spin. What he has beyond the usual goes where the shot wants it.
    const float fast = at_most(usual.speed * less * (1 + more * n[SPEED_GAINS] / 100) + borrowed, n[MOST_SPEED]),
                spun = turns * less * (1 + more * n[SPIN_GAINS] / 100) * keeps_spin(l, shot, how);
    LaunchFound is = launched_with(a, LAUNCH_AT_SPEED, fast, 0, spun);
    const float least = net_height + LOWEST, most = net_height + (more > 0 ? at_least(is.height, over) : over + TOO_HIGH);
    if (is.height < least || is.height > most)
        is = launched_with(a, LAUNCH_AT_HEIGHT, fast, within(is.height, least, most), spun);
    const float bends = n[SIDESPIN] ? fabsf(lift_of(n[SIDESPIN], is.speed)) * (n[SIDESPIN] < 0 ? -1.0f : 1.0f) : 0;
    return (LabFlight){ is.speed, is.height - net_height, is.lift, is.speed > 0 ? turns_of(is.lift, is.speed) : 0, borrowed,
        strength, bends, net_height };
}

// ---- how it goes wrong ----

LabMiss lab_misses(const Lab *l, int shot, const LabStrike *how)
{
    const float *n = l->shot[shot];
    return (LabMiss){ .speed = 1 - n[MISTIMED_STRENGTH] / 100 * how->costs,
        .spin = 1 - n[MISTIMED_SPIN] / 100 * how->costs,
        .higher = (n[MISTIMED_HIGH] + (how->early > 0 ? n[EARLY_LONG] : -n[LATE_LOW])) * how->costs,
        .spread = n[SPREAD_CLEARANCE] * widened(l, shot, how) * l->rule[NET_LUCK] / 100 };
}

LabLanding lab_goes(const Arc *a, const LabFlight *meant, const LabMiss *m, float luck)
{
    const float STEP = 1.0f / 60, LONGEST = 5; // seconds
    const Spot way = arc_launch(a);
    const float FROM_BACK = 1200; // cm. The hand is off by an angle: from nearer to the net the same one makes less
    const float steeper = (m->higher + m->spread * luck) / FROM_BACK, fast = hypotf(way.x, way.z);
    Spot v = { way.x, way.y + steeper * fast, way.z };
    v = spot_scale(v, m->speed * spot_length(way) / spot_length(v));

    LabLanding is = { .speed = meant->speed * m->speed };
    is.lift = lift_of(meant->turns * m->spin, is.speed);
    Arc flies = *a;
    flies.force = spot_scale(a->force, meant->spin ? is.lift / meant->spin : 1);
    Spot at = a->from;
    for (float t = STEP; t < LONGEST; t += STEP) {
        const Spot next = arc_after(&flies, a->from, v, t);
        if (at.x * a->from.x > 0 && next.x * a->from.x <= 0)
            is.above_net = mix(at.y, next.y, at.x / (at.x - next.x)) - a->to.y - meant->net_height;
        if (next.y <= a->to.y) {
            const float share = as_share((at.y - a->to.y) / at_least(at.y - next.y, 0.01f));
            is.at = (Spot){ mix(at.x, next.x, share), a->to.y, mix(at.z, next.z, share) };
            if (is.at.x * a->from.x > 0) is.above_net = -1; // it does not even reach the net
            return is;
        }
        at = next;
    }
    is.at = at;
    return is;
}

// ---- timing ----

// By what came: what counts against a tap, and what against the same shot with all its power.
static float by_what_came(const float by[LAB_SHOTS][LAB_SHOTS], const LabTiming *t)
{
    const float with_power = by[t->comes][t->answer];
    return t->comes < LAB_TAPS ? with_power : mix(by[t->comes - LAB_TAPS][t->answer], with_power, t->power);
}

float lab_match(const Lab *l, LabMatch what, const LabTiming *t, float else_it_is)
{
    return t->comes < 0 ? else_it_is : by_what_came(l->match[what], t);
}

Window lab_window(const Lab *l, const LabTiming *t)
{
    const float NEUTRAL = t->neutral > 0 ? t->neutral : 5, WORST = 0.6f,
                *rule = l->rule; // ticks: a serve, a volley and all that is none of the six; what the hardest contact takes
    float perfect = between(NEUTRAL, lab_match(l, MATCH_PERFECT, t, NEUTRAL), rule[DYNAMIC] / 100) +
        l->shot[t->answer][OWN_TICKS];
    perfect -= rule[CONTACT_TICKS] * as_share((1 - t->suits) / WORST) + rule[RUN_TICKS] * t->runs + t->lost;
    perfect = mix(perfect, at_least(perfect, rule[SITTER_TICKS]), t->sitter);
    perfect *= 1 + (t->skill - USUAL_SKILL) * rule[SKILL_TIMING] / 100;
    perfect = at_most(at_least(perfect, rule[LEAST_PERFECT]), rule[MOST_PERFECT]);
    const float half = (perfect - 1) / 2, good = at_least(half, 0) + rule[GOOD_TICKS] / 2;
    return (Window){ half, mix(at_least(half, 0), good, rule[VERY_GOOD] / 100), good, good + rule[POOR_TICKS],
        good + at_least(rule[WORST_TICKS], rule[POOR_TICKS]) };
}

// ---- the meter ----

float lab_charge(const Lab *l, float loaded) { return as_share(loaded * 100 / l->rule[RING_CLOSES]); }

float lab_red(const Lab *l, float loaded)
{
    const float closes = l->rule[RING_CLOSES] / 100;
    return closes < 1 ? as_share((loaded - closes) / (1 - closes)) : 0;
}

float lab_meter_fills(const Lab *l, float pace)
{
    const float *r = l->rule;
    return curve(pace, 0, 100, 0.5, 100, 1, r[METER_AT_1], 2, r[METER_AT_2], 3, r[METER_AT_3], 5, r[METER_AT_5]) / 100 /
        r[FULL_TICKS];
}
