// How one clip goes over into another: a table of rules says by which doors, directly or by way of a clip in between. Every
// layer that is started is told why it is there: the next change goes by that.
#include "choose_parts.h"

#include "../math/spot.h"
#include "step.h"

enum { LEAVE_SAME = 5, LEAVE_FIRST, LEAVE_SECOND }; // which doors a rule means that names no single one

#define FAMILY_TURN_OUT NAME_PAM__SWING_ANIMATION__ANIMATION_DB__ROT_Y_BASIC_TRANSITION

// ---- why a layer is there ----

// How far the player still leans when a run follows on a turn: what the turn did not turn.
static void set_lean(Layer *l, const Layer *older)
{
    const Clip *clip = l->clip;
    if (clip->family == FAMILY_TURNING_JOG) {
        const bool before = l->phase < clip->doors[1].from;
        l->mix.by[1] = before ? 0.0f : within_half_turn(l->mix.by[2] - clip->turn);
    } else if (clip->family == FAMILY_TURN_OUT && older) {
        const uint32_t from = older->clip->family;
        float lean = 0.0f;
        if (from == FAMILY_TURNING_JOG || from == FAMILY_TURN_OUT) {
            if (l->older_from >= older->clip->doors[1].from)
                lean = older->mix.by[2];
            else if (from == FAMILY_TURN_OUT)
                lean = older->mix.by[3];
        }
        l->mix.by[1] = within_half_turn(lean - clip->turn_out);
        l->mix.by[3] = lean;
    }
}

static void take_note(Choosing *c, Layer *l, int owner)
{
    if (c->spare_reasons) {
        --c->spare_reasons;
        l->owner = c->spare_owner[c->spare_reasons];
        l->reason = c->spare_reason[c->spare_reasons];
    } else {
        l->owner = owner;
        l->reason = ++c->last_reason;
    }
}

void give_reason(Choosing *c, const Wanted *w, const PairRule *r)
{
    Layer *l = newest_layer(c->s.t);
    take_note(c, l, w->by->owner);
    l->mix.by[0] = w->by->speed;
    l->mix.by[1] = 0.0f;
    l->mix.by[2] = w->by->lean;
    set_lean(l, c->s.t->count > 1 ? l - 1 : NULL);
    l->why = (LinkRule){
        .is_given = true, .asked = w->request, .choice = w->choice, .set = w->set, .group = w->group, .kind = l->clip->kind
    };
    if (l->clip->set != NO_SET) l->why.is_rush = c->lib->sets[c->setup][l->clip->set].name == NAME_RUSH;
    if (r) {
        l->why.speed_kind = r->kind == PAIR_ALLOW ? SPEED_ALLOW : SPEED_TRANSITION;
        l->why.has_freshness = r->has_freshness;
        l->why.freshness = r->freshness;
    }
}

// The same for a clip that only leads to another, which is to be entered by `door`.
static void give_reason_for_link(Choosing *c, const Wanted *w, const PairRule *r, const Clip *to, int door)
{
    give_reason(c, w, r);
    Layer *l = newest_layer(c->s.t);
    l->why.is_link = true;
    l->why.is_rush = false;
    l->why.kind = to->kind;
    l->why.link_kind = l[-1].clip->kind;
    l->why.link_door = door;
}

static void drop_newest(Choosing *c)
{
    const Layer *l = &c->s.t->layers[--c->s.t->count];
    if (c->spare_reasons < MOST_SPARE) {
        c->spare_owner[c->spare_reasons] = l->owner;
        c->spare_reason[c->spare_reasons++] = l->reason;
    }
}

void drop_above(Choosing *c, int layer)
{
    while (c->s.t->count - 1 > layer) drop_newest(c);
}

// ---- the way from one clip to another ----

typedef struct Way {
    int layer; // it leaves this one
    const Door *out;
    int in;               // the door of the clip it goes to
    const Clip *via;      // NULL: directly
    const PairRule *rule; // NULL: there is no way
    float fit;
} Way;

bool doors_go_together(const PairRule *r, int door, int enter)
{
    switch (r->leave) {
    case LEAVE_SAME: return (door == 0 || door == 1) && enter == door;
    case LEAVE_FIRST: return (door == 0 || door == 1) && enter == 0;
    case LEAVE_SECOND: return (door == 2 || door == 3) && enter == 0;
    default: return false;
    }
}

// The clip in between whose feet fit best.
static void try_between(Choosing *c, const PairRule *r, Way way, float phase, Way *best)
{
    const ClipGroup *g = &c->lib->sets[c->setup][r->set].groups[r->group];
    c->between.count = 0;
    add_group(c, g, g->when, &c->between);
    for (int i = 0; i < c->between.count; ++i) {
        way.via = c->lib->clips[c->between.clip[i]];
        if (!door_opens(way.out, phase, &way.via->doors[0])) continue;
        way.fit = feet_apart(way.out, phase, &way.via->doors[0]);
        if (!best->rule || way.fit > best->fit) *best = way;
    }
}

// A clip of no kind has no rules.
static const PairRule *rule_for(const Library *lib, int from, int to)
{
    return from == NO_SET || to == NO_SET ? NULL : pair_rule(lib, from, to);
}

static Way way_from_layer(Choosing *c, int layer, const Clip *clip)
{
    const Layer *l = &c->s.t->layers[layer];
    const LinkRule *why = &l->why;
    const float phase = clock_to_phase(l, c->s.t->now);
    Way best = { 0 };
    for (int k = 0; k < l->clip->door_count && !best.rule; ++k) {
        const Door *out = &l->clip->doors[k];
        if (!out->lets_out || phase >= door_end(out)) continue;
        // A clip in between counts, at its first door, as the one before it, and then as what it leads to.
        const bool from_link = k == 0 && why->is_link;
        const PairRule *r = rule_for(c->lib, from_link ? why->link_kind : why->kind, clip->kind);
        if (!r) continue;
        for (int e = 0; e < clip->door_count; ++e) {
            Way way = { .layer = layer, .out = out, .in = e, .rule = r, .fit = 1.0f };
            if (r->kind == PAIR_ALLOW) {
                const int leave = from_link ? 1 : why->is_link ? why->link_door : k;
                if (!doors_go_together(r, k, e) && (r->leave != leave || r->enter != e)) continue;
                if (door_opens(out, phase, &clip->doors[e])) best = way;
            } else if (r->kind == PAIR_LINK && r->leave == (from_link ? 1 : k) && r->enter == e) {
                try_between(c, r, way, phase, &best);
            }
        }
    }
    return best;
}

static Way find_way(Choosing *c, const Clip *clip, int layer)
{
    const Timeline *t = c->s.t;
    // Nobody leaves a jump before the landing.
    const int from = clip_event(newest_layer(t)->clip, NAME_PREPARATION) ? t->count - 1 : current_layer(t);
    Way way = { 0 };
    if (from == NO_LAYER) return way;
    if (layer != ANY_LAYER) return way_from_layer(c, layer, clip);
    for (int i = from; i < t->count && !way.rule; ++i) way = way_from_layer(c, i, clip);
    return way;
}

// Drops what comes after the layer that is left, but nothing that shows already.
static void make_room(Choosing *c, int layer)
{
    const Timeline *t = c->s.t;
    const int now = current_layer(t), keep = layer < now ? now : layer;
    while (t->count - 1 > keep) {
        const Layer *l = newest_layer(t);
        if (l->weight != 0.0f && l->begin <= t->now) break;
        drop_newest(c);
    }
}

bool start_by_way(Choosing *c, const Clip *clip, const Wanted *w, int layer)
{
    const Way way = find_way(c, clip, layer);
    if (!way.rule) return false;
    make_room(c, way.layer);
    const Door *in = &clip->doors[way.in];
    if (way.via) {
        const Door *first = &way.via->doors[0];
        start_through(&c->s, way.via, (Passage){ way.out, first }, PASS_AT_ONCE);
        give_reason_for_link(c, w, way.rule, clip, way.in);
        start_through(&c->s, clip, (Passage){ way.via->door_count == 1 ? first : first + 1, in }, PASS_USUAL);
        give_reason(c, w, NULL);
    } else {
        const bool after_last_step = newest_layer(c->s.t)->why.set == ASK_LAST_STEP && w->set != NAME_EOP;
        start_through(&c->s, clip, (Passage){ way.out, in }, PASS_AFTER_SWING | (after_last_step ? 0 : PASS_AT_ONCE));
        give_reason(c, w, way.rule);
    }
    return true;
}

void start_anyway(Choosing *c, const Clip *clip, const Wanted *w)
{
    const Timeline *t = c->s.t;
    while (t->count && newest_layer(t)->begin > t->now && newest_layer(t)->clip->swing == NO_SWING) drop_newest(c);
    start_loose(&c->s, clip);
    give_reason(c, w, NULL);
}
