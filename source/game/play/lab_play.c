// What the numbers of the new game (lab.h) make of a stroke, and a single shot of it flown for whoever wants to look at one.
#include "player_parts.h"
#include "../move/dice.h"

static const Lab *lab_of(const Competitor *p) { return &p->court->lab; }

static int shot_of(const Competitor *p) { return lab_shot(p->s.press.shot.kind, p->s.rally.is_held); }

static float bell(Competitor *p) // four of five times within 1, never far beyond
{
    enum { DRAWS = 6 };

    const float TO_ONE = 1.10345f, EVENLY = 1.25f, *rule = lab_of(p)->rule;
    float sum = 0;
    for (int i = 0; i < DRAWS; ++i) sum += random_between(&p->court->dice, -0.5f, 0.5f);
    if (rule[EVEN_LUCK] > 0) sum = mix(sum, random_between(&p->court->dice, -EVENLY, EVENLY) / TO_ONE, rule[EVEN_LUCK] / 100);
    return within(sum * TO_ONE, -rule[LONGEST_MISS], rule[LONGEST_MISS]);
}

// ---- timing ----

static float runs(const Competitor *p) // as he lets go
{
    const float WALKS = 1.5f, FULL_SPEED = 5.5f; // m/s
    return as_share((p->s.rally.pace - WALKS) / (FULL_SPEED - WALKS));
}

static float now_skill(const Competitor *p, const Contact *c)
{
    const float skill = is_returner(p) ? (c->skill + p->s.rating.receiving) / 2 : c->skill;
    return lab_skill(lab_of(p), skill, c->vigor) * (1 - p->s.match.is_game_point * lab_of(p)->rule[PRESSURE] / 100);
}

static float jammed(const Competitor *p) // the ball comes nearer to his body than a racket needs
{
    const float NEEDS = 60, HARDLY = 40; // cm
    return as_share((NEEDS - fabsf(own_view(meeting(p)->at, p->is_far).z - p->s.place.z)) / HARDLY);
}

static LabStrike brings(const Competitor *p, const Contact *c, bool is_held, float loaded)
{
    const float FAST_FORWARD = 3; // m/s
    const State *s = &p->s;
    const Lab *l = lab_of(p);
    const Trials t = trials_of(c);
    return (LabStrike){ .charge = is_held ? lab_charge(l, loaded) : 1,
        .red = is_held ? lab_red(l, loaded) : 0,
        .over = is_held ? as_share((float)s->rally.ticks_full / 30) : 0,
        .height = c->height,
        .stature = (float)p->is->height,
        .hands = c->hands,
        .stretch = c->stretch,
        .runs = runs(p),
        .stumbles = c->stumbles,
        .forward = as_share(p->lately.way_average.x / FAST_FORWARD),
        .jams = jammed(p),
        .half = t.is[EARLY],
        .rises = t.is[CLIMBING],
        .costs = powf(s->rally.costs, l->rule[PENALTY]),
        .early = s->timing.at < 0 ? 1 : -1,
        .precise = 1,
        .skill = now_skill(p, c),
        .incoming = c->speed,
        .pace = 1 };
}

static float loses_ticks(const Lab *l, const Trials *t)
{
    static const struct {
        LabRule rule;
        int to;
    } BY[] = { { SPEED_TICKS, FAST }, { SPIN_TICKS, WITH_TOPSPIN }, { LOW_SPIN_TICKS, WITH_SLICE }, { RISE_TICKS, CLIMBING },
        { FALL_TICKS, DROPPING }, { HALF_TICKS, EARLY }, { RUSH_TICKS, RUSHED }, { REACH_TICKS, STRETCHED },
        { BALANCE_TICKS, UNBALANCED }, { TIRED_TICKS, TIRED } };

    float sum = 0;
    for (size_t i = 0; i < sizeof BY / sizeof *BY; ++i) sum += l->rule[BY[i].rule] * t->is[BY[i].to];
    return sum;
}

static LabOther other_that_came(const Competitor *p)
{
    const ShotNote *n = &other_player(p)->note;
    if (n->is_serve) return p->court->second_serve ? LAB_SECOND_SERVE : LAB_SERVE;
    return n->kind == LOB ? LAB_LOB : n->kind == DROP_SHOT ? LAB_DROP : LAB_VOLLEY;
}

LabTiming lab_what_comes(const Competitor *p)
{
    const Lab *l = lab_of(p);
    const ShotNote *n = &other_player(p)->note;
    const bool is_struck = !n->is_serve && !n->is_volley && !n->is_smash, is_one = is_struck && n->kind <= TOPSPIN;
    const float weakened = 1 - 0.6f * curve(fabsf(n->timing), 0.1, 0, 0.3, 0.35, 1, 1); // a badly timed power shot is none
    return (LabTiming){ .comes = is_one ? lab_shot((Kind)n->kind, n->is_power) : -1,
        .power = is_one && n->is_power ? as_share(n->loaded * 100 / l->rule[RING_CLOSES]) * weakened : 0,
        .sitter = is_struck ? l->rule[GIFTS] / 100 * curve(fabsf(n->timing), 0.25, 0, 0.5, 1) : 0,
        .neutral = l->other[other_that_came(p)][OTHER_ANSWERED] };
}

// Slow, at a good height, and he is there in time: whatever shot it was. A slice that skids is not, nor topspin that jumps.
static float sits_up(const Competitor *p, const Contact *c)
{
    const float high = c->height * (float)p->is->height;
    return curve(c->speed, 26, 1, 34, 0) * curve(high, 60, 0, 85, 1, 140, 1, 165, 0) * (1 - c->stretch) *
        curve(p->lately.speed_average, 1, 1, 2.5, 0) * curve(c->ticks_there_were, 55, 0, 80, 1);
}

static LabTiming meets(const Competitor *p, const Contact *c, const LabStrike *how, int shot)
{
    const Lab *l = lab_of(p);
    const Trials t = trials_of(c);
    LabTiming with = lab_what_comes(p);
    with.answer = shot;
    with.sitter = at_least(sits_up(p, c), with.sitter * (1 - c->stretch) * (1 - how->runs));
    with.runs = how->runs;
    with.skill = how->skill;
    with.lost = loses_ticks(l, &t);
    LabStrike met = *how;
    met.calm = lab_match(l, MATCH_CALM, &with, 0) / 100;
    with.suits = lab_suits(l, shot, &met);
    return with;
}

Window lab_times(const Competitor *p, const Contact *c)
{
    const LabStrike how = brings(p, c, p->s.rally.is_held, p->s.rally.loaded);
    const LabTiming t = meets(p, c, &how, shot_of(p));
    return lab_window(lab_of(p), &t);
}

static void returns(
    const Competitor *p, LabStrike *how) // a serve: with less swing than in a rally, less surely, and not so far to the side
{
    const float *n = lab_of(p)->other[LAB_RETURN];
    if (!is_returner(p)) return;
    how->pace *= n[OTHER_SPEED] / 100;
    how->unsure = at_least(n[OTHER_ERRORS] / 100 - 1, -0.9f);
    how->to_middle = n[OTHER_MIDDLE] / 100;
}

// What this answer is worth against the shot that came.
static void answers(const Lab *l, LabStrike *how, const LabTiming *t)
{
    how->precise = lab_match(l, MATCH_PRECISE, t, 100) / 100;
    how->stronger = lab_match(l, MATCH_STRENGTH, t, 100) / 100 - 1;
    how->calm = lab_match(l, MATCH_CALM, t, 0) / 100;
    how->takes = lab_match(l, MATCH_BORROWS, t, 0) / 100;
}

// The same before he has let go of the button, for whoever still thinks about it: it is timed perfectly so far.
Window lab_would_bring(const Competitor *p, const Contact *c, int shot, float loaded, LabStrike *how)
{
    *how = brings(p, c, shot >= LAB_TAPS, loaded);
    how->costs = 0;
    how->is_rally = true;
    how->came = c->came;
    const LabTiming t = meets(p, c, how, shot);
    const LabPace pace = lab_pace(lab_of(p), how->skill);
    how->pace = lab_pace_drawn(&pace, 0);
    returns(p, how);
    answers(lab_of(p), how, &t);
    return lab_window(lab_of(p), &t);
}

// ---- the shot ----

static LabAim aims(Competitor *p)
{
    State *s = &p->s;
    Stick by = { 0, 0 };
    s->aim.is_given = aimed_with(&by, &s->aim.stick, false, p->is_far);
    const float most = at_least(fabsf(by.across), fabsf(by.along));
    if (!s->aim.is_given || most <= 0) return (LabAim){ .along = 0.5f, .is_free = true };
    return (LabAim){ .along = by.along / most, .across = by.across / most };
}

static Arc arc_of(const Court *c, const ShotKind *k, Spot from, Spot to)
{
    Arc a = c->ball.arc;
    a.drag = k->drag * c->lab.rule[AIR] / 100;
    a.from = from;
    a.to = (Spot){ to.x, c->ball.ball_radius, to.z };
    return a;
}

static void takes_flight(Struck *b, const LabFlight *f, const Lab *l, const float *n)
{
    const float A_NEWTON = 0.35f; // radians that so much sidespin turns it off the ground
    b->speed = f->speed;
    b->lift = f->spin;
    b->bends = f->bends *
        (b->to.z * b->from.x > 0 ? 1.0f : -1.0f); // seen along its way the right is outward on the one side only
    b->kicks = n[BOUNCE] / 100 * l->rule[COURT_BOUNCE] / 100 - 1;
    b->skids = n[SKID] / 100 * l->rule[COURT_SPEED] / 100 - 1;
    b->kicks_aside = n[SIDE_KICK] / 100 * l->rule[COURT_KICK] / 100 - 1;
    b->turns = A_NEWTON * b->bends * n[SIDE_KICK] / 100 * l->rule[COURT_KICK] / 100; // on along the curve it came in
    b->spin_stays = n[SPIN_KEPT] / 100 - 1;
    b->drags = l->rule[AIR] / 100 - 1;
}

// Where he means it to come down: further from the other one, if the numbers say so, and a perfect one never too near to the lines.
static Spot means_target(const Competitor *p, Spot to, const LabStrike *how)
{
    const float BASELINE = 1189, SIDELINE = 411.5f, IS_PERFECT = 0.03f, *rule = lab_of(p)->rule;
    if (rule[AWAY] > 0) to.z += to.z > p->s.other_place.z ? rule[AWAY] : -rule[AWAY];
    if (how->costs > IS_PERFECT) return to;
    const float widest = SIDELINE - rule[SIDE_MARGIN];
    if (rule[BASE_MARGIN] > 0) to.x = at_most(to.x, BASELINE - rule[BASE_MARGIN]);
    if (rule[SIDE_MARGIN] > 0) to.z = within(to.z, -widest, widest);
    return to;
}

// Whether it goes in is seen from where it flies, and not drawn.
static void flies_there(Competitor *p, Spot target)
{
    const float cord = lab_of(p)->rule[CORD]; // cm
    PlannedShot *plan = &p->court->plan;
    const bool is_out = is_past_lines(target, &p->strikes.lines);
    if (plan->above_net < 0.0f) {
        p->strikes.verdict = SHOT_NET;
        plan->ball.mode = p->strikes.fate = BALL_NET;
        at_height(p, p->k->shot.net_height);
    } else if (plan->above_net < cord) {
        p->strikes.verdict = SHOT_LET;
        clips_cord(p);
    } else {
        goes_out(p); // or in: to where he aimed. The way over the net was only a trial
        p->strikes.verdict = is_out ? how_far_out(target, &p->strikes.lines, &p->k->shot.room) : SHOT_IN;
        plan->ball.mode = p->strikes.fate = is_out ? BALL_OUT : BALL_IN;
    }
}

void lab_strikes(Competitor *p)
{
    const float SHORTEST = 200; // cm
    State *s = &p->s;
    PlannedShot *plan = &p->court->plan;
    const Lab *l = lab_of(p);
    const Contact c = rally_contact_now(p);
    plan->power = plan->variation = s->rally.is_held ? mix(0.4f, 1, lab_charge(l, s->rally.loaded))
                                                     : 0.3f; // for the ear, and for his breath
    const int shot = shot_of(p);
    const float *n = l->shot[shot];
    LabStrike how = brings(p, &c, s->rally.is_held, s->rally.loaded);
    const LabPace pace = lab_pace(l, how.skill);
    how.pace = lab_pace_drawn(&pace, bell(p) * l->rule[SPEED_LUCK] / 100);
    returns(p, &how);
    const LabTiming t = meets(p, &c, &how, shot);
    answers(l, &how, &t);
    how.is_rally = true;
    how.came = c.came; // the same from either end
    const LabCluster to = lab_cluster(l, shot, aims(p), s->place, &how);
    const Spot target_drawn = { at_least(to.middle.x + to.depth * bell(p), SHORTEST), 0, to.middle.z + to.side * bell(p) };
    s->aim.quality = 1;
    s->aim.target = means_target(p, target_drawn, &how);
    const Spot meant = s->aim.target, reached = within_reach(p);
    const Spot target = s->aim.target = reached.x < SHORTEST
        ? meant
        : reached; // the racket's reach never leaves it at the foot of the net

    is_struck(p, own_view(target, p->is_far));
    finds_net(p);
    if (n[FRAMES] > 0 && random_between(&p->court->dice, 0, 100) < n[FRAMES] * how.costs) {
        comes_off_frame(p);
        return;
    }
    Struck *b = &plan->ball.struck;
    Arc a = arc_of(p->court, p->strikes.kind, b->from, b->to);
    const LabFlight f = lab_flies(l, shot, &how, &a, plan->over_net.y);
    takes_flight(b, &f, l, n);
    const LabMiss miss = lab_misses(l, shot, &how);
    const LabLanding lands = lab_goes(&a, &f, &miss, bell(p));
    b->speed = lands.speed;
    b->lift = lands.lift;
    if (lands.above_net > 0) {
        s->aim.target = own_view((Spot){ lands.at.x, 0, lands.at.z }, p->is_far);
        s->aim.target.x = at_least(s->aim.target.x, SHORTEST / 2);
        b->to = own_view(s->aim.target, p->is_far);
    }
    s->rally.suits = f.strength;
    s->rally.borrowed = f.borrowed;
    flies_over(p);
    plan->above_net = lands.above_net;
    flies_there(p, s->aim.target);
}

// ---- the strokes that are none of the six: as in the original, but for what the numbers say ----

static const float *other_stroke(const Competitor *p)
{
    const State *s = &p->s;
    const Court *c = p->court;
    const Kind kind = s->press.shot.kind;
    const LabOther is = c->phase == PHASE_SERVE ? (c->second_serve ? LAB_SECOND_SERVE : LAB_SERVE)
        : s->meets.is_smash                     ? LAB_SMASH
        : kind == LOB                           ? LAB_LOB
        : kind == DROP_SHOT                     ? LAB_DROP
        : s->meets.is_volley                    ? LAB_VOLLEY
                                                : LAB_RETURN;
    return c->lab.other[is];
}

// The original's rules for these strokes ask for his power. The new game knows no such rating: he is as strong as he is good at the stroke.
static float skill_of_stroke(const Competitor *p)
{
    const State *s = &p->s;
    return p->court->phase == PHASE_SERVE         ? s->rating.serve
        : s->meets.is_volley || s->meets.is_smash ? s->rating.volley
        : is_returner(p)                          ? s->rating.receiving
                                                  : s->meets.skill;
}

void lab_forgives(Competitor *p) // before it is judged how he struck it
{
    const Lab *l = lab_of(p);
    if (!l->is_on) return;
    p->s.rating.power = skill_of_stroke(p);
    p->s.timing.at /= other_stroke(p)[OTHER_FORGIVES] / 100;
}

void lab_adjusts(Competitor *p)
{
    const Lab *l = lab_of(p);
    State *s = &p->s;
    if (!l->is_on) return;
    Struck *b = &p->court->plan.ball.struck;
    const float *n = other_stroke(p), errors = n[OTHER_ERRORS] / 100;
    const float FROM = 700, FAR = 1400, PERFECT = 0.1f, WORST = 0.6f; // cm from the net; timing
    const float deeper = n[OTHER_DEEPER] +
        n[OTHER_MISTIMED_DEEPER] * as_share((fabsf(s->timing.at) - PERFECT) / (WORST - PERFECT)) +
        n[OTHER_FROM_DEEP] * as_share((-s->place.x - FROM) / (FAR - FROM));
    if (deeper != 0 && s->aim.target.x > 0) {
        s->aim.target.x += deeper;
        b->to = own_view(s->aim.target, p->is_far);
    }
    b->faster = n[OTHER_SPEED] / 100 - 1;
    b->lower = n[OTHER_LOWER] / 100;
    b->bends_more = n[OTHER_BENDS] / 100 * l->rule[COURT_KICK] / 100 - 1;
    b->kicks = n[OTHER_BOUNCE] / 100 * l->rule[COURT_BOUNCE] / 100 - 1;
    b->skids = n[OTHER_SKID] / 100 * l->rule[COURT_SPEED] / 100 - 1;
    b->drags = l->rule[AIR] / 100 - 1;
    const float more = at_least(errors - 1, 0) * 0.05f; // even those who never miss do so now and then
    s->made.out_chance = s->made.out_chance * errors + more;
    s->made.net_chance = s->made.net_chance * errors + more;
    if (!p->is_human && p->court->phase == PHASE_SERVE) p->brain.serve.misses = p->brain.serve.misses * errors + more;
}

// ---- the feet and the breath ----

static const float *last_stroke(const Competitor *p) // NULL: it was none of the six
{
    const ShotNote *n = &p->note;
    const bool is_one = n->kind == FLAT || n->kind == TOPSPIN || n->kind == SLICE;
    if (!lab_of(p)->is_on || !n->count || !is_one || n->is_serve || n->is_volley || n->is_smash) return NULL;
    if (n->is_return && !lab_of(p)->rule[RETURN_STROKES]) return NULL;
    return lab_of(p)->shot[lab_shot((Kind)n->kind, n->is_power)];
}

float lab_recovers(const Competitor *p)
{
    const float *n = last_stroke(p);
    return n ? n[RECOVERS] / 100 : 0;
}

float lab_feet(const Competitor *p) // how fast he can be, 1: as ever
{
    const float SLOW = 0.3f, UNDER_WAY = 3; // m/s
    const float *rule = lab_of(p)->rule;
    if (!lab_of(p)->is_on) return 1;
    const Spot way = p->lately.way_average;
    const float fast = hypotf(way.x, way.z), along = fast > SLOW ? way.x * way.x / (fast * fast) : 0;
    float by = rule[RUN_SPEED] / 100 * mix(rule[SIDEWAYS], rule[way.x > 0 ? FORWARD : BACKWARD], along) / 100;
    if (p->s.pad.to_net)
        by *= rule[TO_NET] / 100;
    else if (p->court->turn != p->who)
        by *= rule[RECOVERY] / 100;
    by *= 1 - rule[GETS_GOING] / 100 * as_share(1 - fast / UNDER_WAY);
    return by * (1 - rule[TIRED_SPEED] / 100 * (1 - p->s.tired.vigor));
}

float lab_tires(const Competitor *p) // by the stroke he has just played, 1: as ever
{
    const float *n = last_stroke(p);
    return n ? n[TIRES] / 100 : 1;
}

// ---- one shot to look at ----

int court_lab_flight(
    const Court *c, int shot, LabAim aim, Spot from, const LabStrike *how, LabFlight *f, LabCluster *to, Spot *points, int most)
{
    const ShotWanted wanted = {
        .topspin = shot % LAB_TAPS == 1, .slice = shot % LAB_TAPS == 2, .powerful = shot >= LAB_TAPS, .from_ground = true
    };
    const ShotKind *k = &c->k.shot.kind[which_shot(&wanted)];
    Flight b = c->ball;
    *to = lab_cluster(&c->lab, shot, aim, from, how);
    b.struck = (Struck){ .from = from, .to = to->middle };
    const Spot cord = net_crossing(b.struck.from, b.struck.to, &c->k.shot.cord);
    Arc a = arc_of(c, k, b.struck.from, b.struck.to);
    *f = lab_flies(&c->lab, shot, how, &a, cord.y);
    takes_flight(&b.struck, f, &c->lab, c->lab.shot[shot]);
    const LabMiss miss = lab_misses(&c->lab, shot, how); // the map shows what comes of it
    const LabLanding lands = lab_goes(&a, f, &miss, 0), shorter = lab_goes(&a, f, &miss, -1), longer = lab_goes(&a, f, &miss, 1);
    to->middle = (Spot){ lands.at.x, 0, lands.at.z };
    to->depth = hypotf(to->depth, (longer.at.x - shorter.at.x) / 2);
    f->speed = b.struck.speed = lands.speed;
    f->spin = b.struck.lift = lands.lift;
    f->clearance = lands.above_net;
    f->turns *= miss.spin;
    b.struck.to = to->middle;
    b.net_height = cord.y;
    b.mode = BALL_IN;
    const ShotAsk ask = { .net_height = cord.y, .ball_radius = b.ball_radius, .by_kind = true };
    flight_plan(&b, k, &ask);
    b.is_new = b.is_on = true;
    b.struck_at = b.tick = b.bounces = 0;
    int count = 0;
    while (count < most && b.bounces < 2) {
        flight_step(&b, k);
        ++b.tick;
        points[count++] = b.at;
    }
    return count;
}
