// How the computer picks its shot in the new game. It tries all six in its head, to nine places each, with the very numbers they
// fly by: how likely it goes in, whether the other one gets there, how well he then stands to the ball, and how it stands itself. It takes
// what is worth most. So it never has to be told what is good: when a lever is moved, it plays accordingly.
//
// Everything is seen from its own side: the net at x 0, itself at x below 0, the other one beyond.
#include "player_parts.h"
#include "../move/dice.h"

#include <string.h>

enum { WAY_TICKS = 240 }; // ticks

typedef struct View { // of the moment he lets go
    const Court *court;
    const Competitor *me, *other;
    Contact contact;
    float loaded, off;
    Spot from, he, he_runs; // where he hits; where the other one is, and how he moves, m/s
} View;

// ---- does it go in ----

static float beyond(float room, float spread) // how likely it is off by more than that; four of five are within the spread
{
    const float NOTHING = 1, STEEP = 2.2f;
    return 1 / (1 + expf(STEEP * room / at_least(spread, NOTHING)));
}

static float stays_in(const LabCluster *to, float above_net, float net_spread)
{
    const float BASELINE = 1189, SIDELINE = 411;
    return (1 - beyond(above_net, net_spread)) * (1 - beyond(BASELINE - to->middle.x, to->depth)) *
        (1 - beyond(SIDELINE - fabsf(to->middle.z), to->side));
}

// ---- does he get there ----

typedef struct Reply {
    float spare; // seconds he has left over, below 0: too late
    Spot at;     // the ball where he takes it
    int tick;    // when
} Reply;

static Reply best_reply(const View *v, const Spot *way, int count)
{
    const float REACTS = 12, FAST = 560, REACH = 110, LOWEST = 15, HIGHEST = 230, SLIPS = 0.25f; // ticks, cm a second, cm; s
    const Spot starts = spot_add(v->he, spot_scale((Spot){ v->he_runs.x, 0, v->he_runs.z }, 100 * SLIPS));
    Reply best = { -9, v->he, count };
    for (int i = 0; i < count; ++i) {
        const Spot at = way[i];
        if (at.x < 60 || at.y > HIGHEST || at.y < LOWEST) continue;
        const float needs = at_least(hypotf(at.x - starts.x, at.z - starts.z) - REACH, 0) / FAST,
                    spare = ((float)i - REACTS) / 60 - needs;
        if (spare > best.spare) best = (Reply){ spare, at, i };
    }
    return best;
}

static bool is_to_backhand(const View *v, const Reply *r) { return (r->at.z > v->he.z) == v->other->is->is_left; }

static float his_best_answer(
    const View *v, int shot, float charge, const Reply *r) // the most frames for a perfect hit any of his shots has
{
    const Lab *l = &v->court->lab;
    const float tall = (float)v->other->is->height;
    const Hands hands = !is_to_backhand(v, r) ? FOREHAND : v->other->is->backhand == NAME_1H ? ONE_HANDED : TWO_HANDED;
    float most = 0;
    for (int answer = 0; answer < LAB_SHOTS; ++answer) {
        const LabStrike how = { .height = r->at.y / tall, .stature = tall, .hands = hands, .charge = 1, .precise = 1, .pace = 1 };
        const LabTiming t = { .comes = shot, .answer = answer, .power = charge };
        most = at_least(most, lab_match(l, MATCH_PERFECT, &t, 5) * lab_suits(l, answer, &how));
    }
    return most;
}

// ---- what it is worth ----

// All that counts about a shot, each about 0 to 1, and only what may be another with another shot. What each is worth in the end was learnt, by
// playing on with one shot and with another from the same ball (tools/match/factory/learn.py makes lab_mind_worth.h).
typedef enum Judging {
    ALWAYS,
    HE_IS_LATE,    // the seconds he lacks
    HE_JUST_MAKES, // 0.3 seconds to spare, 1: more
    HE_IS_AT_EASE, // the same for 0.9 seconds
    HE_STOOPS,
    HE_REACHES_UP,
    HIS_BACKHAND,
    HIS_SKILL,
    HIS_ANSWER, // how easily his best one is timed
    HE_WAITS,   // seconds
    IT_IS_DEEP,
    IT_IS_FAST,
    I_AM_OFF,    // how badly he who hits usually times this one
    I_AM_LATE,   // the seconds he lacks to stand well again
    I_COME_IN,   // he follows it to the net,
    IN_ON_EASE,  // and the other one has time for his answer,
    IN_FROM_FAR, // and the way is long,
    IN_ON_LOW,   // and the other one has to lift the ball
    IT_IS_GIFT,  // short and in the middle
    HE_LOADS,    // how full his meter can be by then
    JUDGINGS
} Judging;

static const float WORTH[JUDGINGS] = {
#include "lab_mind_worth.h"
};

typedef struct Prospect {
    float in; // how likely it goes in
    float by[JUDGINGS];
} Prospect;

static void and_comes_in(Prospect *p, const View *v)
{
    p->by[I_COME_IN] = 1;
    p->by[IN_ON_EASE] = p->by[HE_IS_AT_EASE];
    p->by[IN_FROM_FAR] = as_share((-v->from.x - 600) / 700);
    p->by[IN_ON_LOW] = p->by[HE_STOOPS];
}

static Prospect foresees(const View *v, const LabIdea *i, const LabStrike *how)
{
    const Lab *l = &v->court->lab;
    const Competitor *he = v->other;
    Spot way[WAY_TICKS];
    LabFlight f;
    LabCluster to;
    const int count = court_lab_flight(v->court, i->shot, i->aim, v->from, how, &f, &to, way, WAY_TICKS);
    const LabMiss miss = lab_misses(l, i->shot, how);
    const Reply r = best_reply(v, way, count);
    Prospect p = { .in = stays_in(&to, f.clearance, miss.spread) };
    float *is = p.by;
    const float GETS_GOING_AGAIN = 0.6f, RUNS = 480; // seconds; cm a second
    const float just = as_share(r.spare / 0.3f), ease = as_share(r.spare / 0.9f);
    is[ALWAYS] = 1;
    is[HE_IS_LATE] = as_share(-r.spare);
    is[HE_JUST_MAKES] = just;
    is[HE_IS_AT_EASE] = ease;
    is[HE_STOOPS] = as_share((70 - r.at.y) / 50);
    is[HE_REACHES_UP] = as_share((r.at.y - 120) / 70);
    is[HIS_BACKHAND] = is_to_backhand(v, &r) ? 1.0f : 0.0f;
    is[HIS_SKILL] = is[HIS_BACKHAND] > 0 ? he->s.rating.backhand : he->s.rating.forehand;
    is[HIS_ANSWER] = (his_best_answer(v, i->shot, how->charge, &r) - 6) / 4;
    is[HE_WAITS] = (float)r.tick / 60;
    is[IT_IS_DEEP] = to.middle.x / 1189;
    is[IT_IS_FAST] = f.speed / 150;
    is[IT_IS_GIFT] = as_share((950 - to.middle.x) / 450) * (1 - as_share((fabsf(to.middle.z) - 50) / 250));
    is[HE_LOADS] = as_share((r.spare - 0.33f) / 0.92f) * (1 - is[HE_STOOPS]);
    is[I_AM_OFF] = how->costs;
    const float back = hypotf(
        at_least(fabsf(v->from.z) - 100, 0), at_least(fabsf(v->from.x + 1250) - 100, 0)); // to the middle of the baseline
    is[I_AM_LATE] = as_share(GETS_GOING_AGAIN + back / RUNS - is[HE_WAITS]);
    return p;
}

typedef struct Worth {
    float stays, comes_in;
} Worth;

static float in_all(const View *v, const Prospect *p)
{
    float odds = 0;
    for (int k = 0; k < JUDGINGS; ++k) odds += WORTH[k] * p->by[k];
    return p->in / (1 + expf(-odds)) - (1 - p->in) * (v->court->lab.rule[CPU_DARES] / 100 - 1) * 0.5f;
}

static Worth worth_of(const View *v, const LabIdea *i, const LabStrike *how)
{
    Prospect p = foresees(v, i, how);
    Worth is = { .stays = in_all(v, &p) };
    and_comes_in(&p, v);
    is.comes_in = in_all(v, &p);
    return is;
}

static LabStrike strikes_with(const View *v, int shot, float off) // off: ticks, above 0 too late
{
    LabStrike how;
    const Window w = lab_would_bring(v->me, &v->contact, shot, v->loaded, &how);
    how.costs = powf(timing_costs(&w, off), v->court->lab.rule[PENALTY]);
    how.early = off < 0 ? 1 : -1;
    return how;
}

static const float USUALLY = 0.7f; // of how far he may be off

static float at_first_sight(const View *v, const LabIdea *i) // only as he usually times it
{
    const LabStrike how = strikes_with(v, i->shot, USUALLY * v->off);
    return worth_of(v, i, &how).stays;
}

static Worth weighed(const View *v, const LabIdea *i) // on time and a little too early or too late, as it happens to him
{
    static const struct {
        float off, often;
    } HOW[] = { { 0.1f, 0.3f }, { -0.9f, 0.35f }, { 0.9f, 0.35f } };

    Worth sum = { 0 };
    for (size_t k = 0; k < sizeof HOW / sizeof *HOW; ++k) {
        const LabStrike how = strikes_with(v, i->shot, HOW[k].off * v->off);
        const Worth is = worth_of(v, i, &how);
        sum.stays += HOW[k].often * is.stays;
        sum.comes_in += HOW[k].often * is.comes_in;
    }
    return sum;
}

// ---- the choice ----

static View sees(const Competitor *p, float loaded, float off)
{
    const Competitor *other = other_player(p);
    const BallMoment *m = rally_meets_at(p);
    const Spot runs = other->lately.way_average; // in his own view: the same court turned round
    View v = { .loaded = loaded,
        .off = off,
        .court = p->court,
        .me = p,
        .other = other,
        .contact = rally_contact_ahead(p),
        .from = own_view(m->at, p->is_far),
        .he = p->s.other_place,
        .he_runs = { -runs.x, 0, -runs.z } };
    v.from.x = at_most(v.from.x, -60);
    return v;
}

static void plays(Competitor *p, const LabIdea *i)
{
    State *s = &p->s;
    const Kind KIND[LAB_TAPS] = { FLAT, TOPSPIN, SLICE };
    const Kind kind = KIND[i->shot % LAB_TAPS];
    const float turn = p->is_far ? -1.0f : 1.0f;
    for (int k = 0; k < p->swing.shots; ++k) p->swing.shot[k].is_down = p->swing.shot[k].kind == kind;
    s->aim.stick.now = (Stick){ .across = turn * i->aim.across, .along = turn * i->aim.along };
    s->press.holds_risk = false;
    s->press.held = i->shot >= LAB_TAPS ? 1 : 0;
}

int lab_judges_by(const Competitor *p, const LabIdea *i, float loaded, float off, float *by)
{
    const View v = sees(p, loaded, off);
    const LabStrike how = strikes_with(&v, i->shot, USUALLY * v.off);
    Prospect f = foresees(&v, i, &how);
    if (i->comes_in) and_comes_in(&f, &v);
    memcpy(by, f.by, sizeof f.by);
    return JUDGINGS;
}

LabIdea lab_best_idea(Competitor *p, float loaded, float off)
{
    enum { WAYS = 9, LOOKS_AGAIN = 6 };

    const float SOME_METER = 0.15f;
    const Lab *l = &p->court->lab;
    Random *dice = &p->court->dice;
    const View v = sees(p, loaded, off);
    LabIdea best[LOOKS_AGAIN + 1];
    int found = 0;
    for (int n = 0; n < LAB_SHOTS * WAYS; ++n) {
        const int way = n % WAYS;
        LabIdea i = { .shot = n / WAYS, .aim = { .along = (float)(way / 3 - 1), .across = (float)(way % 3 - 1) } };
        if (i.shot >= LAB_TAPS && loaded < SOME_METER) continue;
        i.worth = at_first_sight(&v, &i);
        int at = found < LOOKS_AGAIN ? found++ : LOOKS_AGAIN;
        for (; at > 0 && best[at - 1].worth < i.worth; --at) best[at] = best[at - 1];
        best[at] = i;
    }
    const bool likes_net = random_between(dice, 0, 100) < l->rule[CPU_NET];
    LabIdea choice = { .shot = -1, .worth = -9 };
    for (int k = 0; k < found; ++k) {
        LabIdea *i = &best[k];
        const Worth is = weighed(&v, i);
        i->comes_in = likes_net && is.comes_in > is.stays;
        i->worth = (i->comes_in ? is.comes_in : is.stays) + random_between(dice, 0, l->rule[CPU_SAMENESS] / 100);
        if (i->worth > choice.worth) choice = *i;
    }
    return choice;
}

void lab_decides(Competitor *p)
{
    const float HE_IS_IN = 700; // cm
    const Lab *l = &p->court->lab;
    const State *s = &p->s;
    const bool may = p->court->phase != PHASE_SERVE && !s->meets.is_volley && !s->meets.is_smash && p->court->way.count &&
        !s->press.holds_risk;
    if (!may || (is_returner(p) && !l->rule[RETURN_STROKES]) || random_between(&p->court->dice, 0, 100) >= l->rule[CPU_CLEVER])
        return;
    for (int k = 0; k < p->swing.shots; ++k) // a lob over one at the net is his old habit's, and a good one
        if (p->swing.shot[k].is_down && p->swing.shot[k].kind == LOB && s->other_place.x < HE_IS_IN) return;
    const LabIdea i = lab_best_idea(p, s->press.held_ticks > (int)l->rule[TAP_TICKS] ? s->rally.loaded : 0, l->rule[CPU_TIMING]);
    if (i.shot < 0) return;
    plays(p, &i);
    p->s.press.comes_in = p->s.press.comes_in_now = p->brain.follows_shot = i.comes_in;
}

float lab_reacts(const Competitor *p, float ticks)
{
    const Lab *l = &p->court->lab;
    return l->is_on ? at_most(ticks, l->rule[CPU_REACTS]) : ticks;
}

float lab_computer_off(Competitor *p)
{
    enum { DRAWS = 4 };

    float sum = 0;
    for (int i = 0; i < DRAWS; ++i) sum += random_between(&p->court->dice, -1, 1);
    return sum * 0.65f * p->court->lab.rule[CPU_TIMING]; // two of three within it
}
