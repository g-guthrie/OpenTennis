#include "fit.h"
#include "library.h"
#include "../names.h"

#include <string.h>

// ---- the ways out ----

// One way out for every ten frames.
static void list_door(Planner *p, int layer, int door, int part, float from, float to)
{
    const Layer *l = &p->t->layers[layer];
    const float tens = (clock_at(l, to) - clock_at(l, from)) * 0.1f, each = (to - from) / tens;
    const int count = -(int)floorf(-tens);
    float at = 0.0f;
    for (int i = 0; i < count; ++i) {
        const float next = at + each;
        WayOut *o = &p->out[p->out_count++];
        *o = (WayOut){ .door = &l->clip->doors[door], .layer = layer, .door_index = door, .part = part };
        o->phase[0] = within(at + from, from, to);
        o->phase[1] = within(next + from, from, to);
        for (int k = 0; k < 2; ++k) o->clock[k] = clock_at(l, o->phase[k]);
        at = next;
    }
}

static void list_layer(Planner *p, int layer)
{
    const Layer *l = &p->t->layers[layer];
    const Clip *c = l->clip;
    const bool is_brief = p->tables->lib.sets[0][c->set].name == NAME_SIDESTEPS;
    const float now = p->t->now, phase = clock_to_phase(l, now), early = 1.0f - 18.0f / clip_length(c);
    const float limit = at_most(at_least(early, 0.0f), clock_to_phase(l, now + (is_brief ? 25.0f : 100.0f)));
    for (int i = 0; i < c->door_count; ++i) {
        const Door *d = &c->doors[i];
        if (!d->lets_out) continue;
        for (int k = 0; k < door_parts(d); ++k) {
            const PhaseSpan s = door_part(d, k);
            const float from = at_least(s.from, phase), to = at_most(s.to, limit);
            if (from < to) list_door(p, layer, i, k, from, to);
        }
    }
}

// Where along what was foreseen it is `clock`: the place 8 ticks later, when the change will be through; .tick counts from
// where the foreseen begins.
static Instant foreseen_at(const FeetAhead *w, int *start, float clock)
{
    enum { CHANGE = 8, LAST = MOST_STEPS - 1 };

    int to = *start - 1;
    for (int i = *start; i < w->count; ++i)
        if (w->clocks[i] >= clock) {
            to = i;
            break;
        }
    const int from = to > 0 ? to - 1 : 0;
    *start = from;
    const float step = fabsf(w->clocks[to] - w->clocks[from]);
    const float share = 1.0f / (step <= 0.0f ? 1.0f : step) * (clock - w->clocks[from]);
    const Foreseen a = w->at[from + CHANGE < LAST - 1 ? from + CHANGE : LAST - 1],
                   b = w->at[to + CHANGE < LAST ? to + CHANGE : LAST];
    return (Instant){ between(a.side, b.side, share), 0.0f, between(a.ahead, b.ahead, share),
        between((float)from, (float)to, share) };
}

// Lays a way out over what was foreseen, and cuts it to that. False: nothing is left.
static bool lay_way_out(WayOut *o, const FeetAhead *w, Instant here)
{
    if (!w->count) return false;
    const float was[2] = { o->clock[0], o->clock[1] };
    o->clock[0] = at_least(was[0], w->clocks[0]);
    o->clock[1] = at_most(was[1], w->clocks[w->count - 1]);
    if (o->clock[0] > o->clock[1]) return false;
    int start = 0;
    const Instant from = foreseen_at(w, &start, o->clock[0]), to = foreseen_at(w, &start, o->clock[1]);
    o->leg = (Leg){ plus(from, here), plus(to, here) };
    o->box = box_around(o->leg);
    span_mapped(was, o->clock, o->phase);
    return true;
}

static void list_ways_out(Planner *p)
{
    if (p->out_tick == (int)*p->tick) return;
    p->out_tick = (int)*p->tick;
    p->out_count = 0;
    const int now = current_layer(p->t);
    for (int i = p->t->count - 1; i >= 0; --i) {
        list_layer(p, i);
        if (i == now) break;
    }
    const Instant here = { p->place->x, p->place->y, p->place->z, (float)p->out_tick };
    for (int i = 0; i < p->out_count;) {
        WayOut *o = &p->out[i];
        if (lay_way_out(o, &p->ahead[o->layer < p->most_ahead ? o->layer : p->most_ahead - 1], here))
            ++i;
        else
            *o = p->out[--p->out_count];
    }
}

// ---- the ways in ----

// Whether a ball that falls, or rises, has come to a height.
static bool has_passed(bool falls, float y, float height) { return falls ? height >= y : y >= height; }

static Instant ball_at_height(Instant before, Instant after, float height)
{
    return point_along((Leg){ before, after }, as_share((height - before.y) * (1.0f / (after.y - before.y))));
}

static bool arc_between(const BallArc *a, bool falls, float from, float to, Leg *out)
{
    const Instant *at = a->at;
    if (has_passed(falls, at[0].y, to) || has_passed(falls, from, at[a->count - 1].y)) return false;
    int i = 1;
    while (i < a->count && !has_passed(falls, at[i].y, from)) ++i;
    if (i >= a->count) return false;
    out->from = ball_at_height(at[i - 1], at[i], from);
    while (i < a->count && !has_passed(falls, at[i].y, to)) ++i;
    out->to = i == a->count ? at[i - 1] : ball_at_height(at[i - 1], at[i], to);
    return true;
}

// The pieces of the ball's way between two heights, as the player sees them.
static int ball_between(const BallArcs *b, float lowest, float highest, Leg out[MOST_ARCS])
{
    int n = 0;
    for (int i = 0; i < b->count; ++i) {
        const bool falls = (i & 1) != b->falls_first;
        n += arc_between(&b->arcs[i], falls, falls ? highest : lowest, falls ? lowest : highest, &out[n]);
    }
    if (b->is_far)
        for (int i = 0; i < n; ++i) {
            const Instant from = out[i].from, to = out[i].to;
            out[i] = (Leg){ { -from.x, from.y, -from.z, from.tick }, { -to.x, to.y, -to.z, to.tick } };
        }
    return n;
}

// The place to start from so that this part of the swing ends where the player has to stand.
static Instant start_for(const Planner *p, Instant stands, Instant covers)
{
    return minus(stands, (Instant){ covers.x * p->size, covers.y, covers.z * (p->mirror * p->size), covers.tick });
}

static void add_way_in(Planner *p, int clip, int door, int part, Instant stands, Leg ball)
{
    const Clip *c = p->tables->lib.clips[clip];
    const SwingRoom *room = &p->tables->swings[clip];
    const Leg *covers = &room->legs[room->first_of_door[door] + part];
    WayIn *w = &p->in[p->in_count++];
    *w = (WayIn){ clip, &c->doors[door], door, part, .ball = { on_the_ground(ball.from), on_the_ground(ball.to) } };
    w->leg = (Leg){ start_for(p, stands, covers->from), start_for(p, stands, covers->to) };
    const Leg first = box_around(w->leg), last = box_around(moved(w->leg, minus(w->ball.to, w->ball.from)));
    w->box = (Leg){ box_around((Leg){ first.from, last.from }).from, box_around((Leg){ first.to, last.to }).to };
}

static void list_ways_in(Planner *p, int clip)
{
    if (p->in_of[clip].first != -1) return;
    const Clip *c = p->tables->lib.clips[clip];
    const SwingRoom *room = &p->tables->swings[clip];
    p->in_of[clip].first = p->in_count;
    if (c->swing != NO_SWING) {
        const Spot s = p->tables->spots[(short)c->swing + p->stance];
        const Instant meets = { s.x, s.y, s.z * p->mirror, 0.0f };
        Leg balls[MOST_ARCS];
        const int count = ball_between(&p->ball, meets.y + -room->below, meets.y + room->above, balls);
        for (int i = 0; i < count; ++i)
            for (int door = 0; door < c->door_count; ++door)
                for (int part = 0; c->doors[door].lets_in && part < door_parts(&c->doors[door]); ++part)
                    add_way_in(p, clip, door, part, on_the_ground(minus(balls[i].from, meets)), balls[i]);
    }
    p->in_of[clip].last = p->in_count;
}

// ---- which swings are wanted ----

// What the questions are about, in the tree's order.
enum { ASKS_KIND, ASKS_BACKHAND, ASKS_STYLE, ASKS_MAN_OR_WOMAN, ASKS_SURFACE, ASKS_PLACE, ASKS_WHICH };

// Of the first four, a swing that says nothing about it will do as well, or one that says the right thing among others.
static bool is_wanted(const SwingWish *w, int question, uint32_t answer)
{
    switch (question) {
    case ASKS_KIND: return answer == w->kind;
    case ASKS_BACKHAND: return answer == w->backhand || answer == NAME_BOTH;
    case ASKS_STYLE: return answer == w->style;
    case ASKS_MAN_OR_WOMAN: return answer == w->man_or_woman;
    default: return false;
    }
}

// Of the others it must not say anything else.
static bool is_ruled_out(const SwingWish *w, int question, uint32_t answer)
{
    // The court far out on one side has its own swings.
    const uint32_t far_one = w->is_left ? NAME_FRONT_LEFT : NAME_FRONT_RIGHT,
                   far_other = w->is_left ? NAME_FRONT_RIGHT : NAME_FRONT_LEFT;
    switch (question) {
    case ASKS_SURFACE: return !w->is_clay && answer == NAME_CLAY;
    case ASKS_PLACE:
        if (w->beside > w->edge) return answer == NAME_FRONT || answer == far_other;
        if (w->beside < -w->edge) return answer == NAME_FRONT || answer == far_one;
        return answer == far_one || answer == far_other;
    case ASKS_WHICH: return w->only && answer != w->only;
    default: return false;
    }
}

static SwingMasks masks_for(const SwingTree *t, const SwingWish *w)
{
    SwingMasks m = { 0 };
    for (int i = 0; i < SWING_QUESTIONS; ++i) {
        const Question *q = &t->questions[i];
        for (int k = 0; k <= q->count; ++k) { // the last bit: no answer
            const uint32_t answer = k < q->count ? q->answers[k] : 0, bit = 1u << (k < q->count ? k : MOST_ANSWERS);
            if (is_wanted(w, i, answer)) m.yes[i] |= bit;
            if (is_ruled_out(w, i, answer)) m.no[i] |= bit;
        }
    }
    return m;
}

static void list_below(Planner *p, int question, int first, int last)
{
    const SwingTree *t = &p->tables->tree;
    if (question == SWING_QUESTIONS) {
        for (int i = first; i < last; ++i) p->clips[p->clip_count++] = t->clips[i];
        return;
    }
    const uint32_t yes = p->masks.yes[question], no = p->masks.no[question];
    for (int i = first; i < last; ++i) {
        const SwingNode *n = &t->nodes[i];
        if ((n->answers && yes && !(n->answers & yes)) || (n->answers & no)) continue;
        list_below(p, question + 1, n->first, n->last);
    }
}

void list_swings(Planner *p)
{
    const SwingTree *t = &p->tables->tree;
    const SwingMasks m = masks_for(t, &p->wish);
    if (!memcmp(&m, &p->masks, sizeof m)) return;
    p->masks = m;
    p->clip_count = 0;
    list_below(p, 0, t->first, t->last);
    for (int i = 0; i < p->clip_count; ++i) list_ways_in(p, p->clips[i]);
}

void forget_plans(Planner *p)
{
    memset(&p->masks, 0xFF, sizeof p->masks); // like no wish there is
    p->clip_count = p->out_count = p->in_count = 0;
    p->out_tick = -1;
    for (int i = 0; i < MOST_SWINGS; ++i) p->in_of[i].first = p->in_of[i].last = -1;
}

// ---- the best of all ----

static bool boxes_meet(const Leg *a, const Leg *b)
{
    return a->to.x >= b->from.x && b->to.x >= a->from.x && a->to.y >= b->from.y && b->to.y >= a->from.y && a->to.z >= b->from.z &&
        b->to.z >= a->from.z && a->to.tick >= b->from.tick && b->to.tick >= a->from.tick;
}

// Whether the rules let the one clip go over into the other by these doors.
static bool may_follow(const Planner *p, const WayOut *o, const WayIn *w)
{
    const Library *lib = &p->tables->lib;
    const Layer *l = &p->t->layers[o->layer];
    const Clip *from = l->clip;
    int door = o->door_index;
    // A clip that only leads somewhere counts as the one before it, or as the one it leads to.
    if (l->why.is_link && door == 0) {
        if (o->layer) {
            from = l[-1].clip;
            door = from->door_count - 1 > 1 ? from->door_count - 1 : 1;
        }
    } else if (l->why.is_link && door == 1) {
        door = l->why.link_door;
        from = l[1].clip;
    }
    const PairRule *r = pair_rule(lib, from->kind, lib->clips[w->clip]->kind);
    if (!r || r->kind != PAIR_ALLOW) return false;
    return doors_go_together(r, door, w->door_index) || (r->leave == door && r->enter == w->door_index);
}

static Limits limits_for(const Planner *p, int clip)
{
    const SwingRoom *r = &p->tables->swings[clip];
    return (Limits){ r->x_least, r->x_most, p->is_left ? -r->z_most : r->z_least, p->is_left ? -r->z_least : r->z_most };
}

// What a way in has to touch to be tried with this way out.
static Leg box_near(const WayOut *o, float until)
{
    const Instant slack = { 150.0f, 0.1f, 150.0f, 0.1f };
    Leg box = { minus(o->box.from, slack), plus(o->box.to, slack) };
    box.to.tick = at_most(until, box.to.tick);
    return box;
}

typedef struct Best {
    const WayOut *out;
    const WayIn *in;
    Match match;
} Best;

static void try_way_out(const Planner *p, const WayOut *o, float until, bool latest, Best *best)
{
    enum { MOST_TRIED = 256 };

    if (!(until >= o->box.from.tick)) return;
    const Leg box = box_near(o, until);
    int tried = 0;
    for (int i = 0; i < p->clip_count; ++i) {
        const int clip = p->clips[i];
        for (int k = p->in_of[clip].first; k < p->in_of[clip].last; ++k) {
            const WayIn *w = &p->in[k];
            if (!boxes_meet(&w->box, &box)) continue;
            Match m = { 0 };
            if (may_follow(p, o, w) && ways_fit(o, w, limits_for(p, clip), latest, &m) &&
                (!best->out || (latest ? m.score >= best->match.score : best->match.score >= m.score)))
                *best = (Best){ o, w, m };
            if (++tried == MOST_TRIED) return;
        }
    }
}

static Best best_ways(Planner *p, bool latest)
{
    list_swings(p);
    list_ways_out(p);
    const int now = current_layer(p->t);
    const bool is_ready_at_net = now != NO_LAYER && p->t->layers[now].clip->name == NAME_IDLE_VOLLEY;
    const float until = (float)*p->tick + (is_ready_at_net ? 10.0f : 40.0f);
    Best best = { 0 };
    for (int i = 0; i < p->out_count; ++i) try_way_out(p, &p->out[i], until, latest, &best);
    return best;
}

static int contact_tick(const Planner *p, const Best *b)
{
    int at = (int)(b->in->ball.from.tick + b->match.ball_tick);
    for (int i = 0; i < 2; ++i)
        if (at == p->ball.bounces[i]) --at;
    return at;
}

int plan_swing(Planner *p, bool latest, int within, bool only_looks, SwingPlan *plan)
{
    *plan = (SwingPlan){ 0 };
    const Best b = best_ways(p, latest);
    if (!b.out) return -1;
    if (latest) {
        const float left = between(b.out->clock[0], b.out->clock[1], b.match.out_share) - p->t->now;
        if (left > (float)within || only_looks) return (int)left;
    }
    if (only_looks) return -1;
    const PhaseSpan in = door_part(b.in->door, b.in->part);
    plan->change = (PlannedChange){ p->tables->lib.clips[b.in->clip], b.out->layer, b.out->door_index, b.in->door_index,
        between(b.out->phase[0], b.out->phase[1], b.match.out_share), between(in.from, in.to, b.match.in_share) };
    plan->contact = contact_tick(p, &b);
    return 0;
}
