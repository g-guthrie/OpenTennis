// Which clips will do for what is asked, and the requests themselves. How a clip then follows on another is in ways.c, and what
// comes after a point in react.c.
#include "choose_parts.h"

enum { CLIP_FILL_IN = 0x217BD316, CLIP_FILL_IN_OTHER = 0x748B67A0 };

#define ASK_FILL_IN 0xB6CDB794u
#define ASK_FILL_IN_OTHER 0x9B51B831u

// ---- what a clip has to be ----

// The facts as bits of the clips' tags.
void note_facts(Choosing *c)
{
    for (int f = 0; f < FACTS; ++f) {
        const FactNames *n = &c->lib->facts[f];
        c->fact_bits[f] = 0;
        for (int i = 0; c->facts.is[f] && i < n->count; ++i)
            if (n->names[i] == c->facts.is[f]) {
                c->fact_bits[f] = i < 32 ? 1u << i : 0;
                break;
            }
    }
}

static bool tags_agree(uint32_t tags, uint32_t wanted, bool is_exact)
{
    return is_exact ? tags == wanted : (tags & wanted) == wanted;
}

bool clip_fits(const Choosing *c, const Condition *is, const Clip *clip)
{
    switch (is->kind) {
    case NEVER_TRUE: return false;
    case HAS_TAGS: return tags_agree(clip->tags[is->tag.word], is->tag.bit, is->is_exact);
    case HAS_FACT: return tags_agree(clip->tags[c->lib->facts[is->fact].word], c->fact_bits[is->fact], is->is_exact);
    case HAS_FACT_IF_ANY: { // here the clip has the bits of the fact itself; one without any fits too
        const uint32_t wanted = c->facts.is[is->fact], tags = clip->tags[c->lib->facts[is->fact].word];
        return is->is_exact || !wanted ? tags == wanted : !tags || (tags & wanted) == wanted;
    }
    case IS_NOT: return !clip_fits(c, is->of, clip);
    case ALL_OF:
        for (int i = 0; i < is->count; ++i)
            if (!clip_fits(c, &is->of[i], clip)) return false;
        return true;
    case ANY_OF:
        for (int i = 0; i < is->count; ++i)
            if (clip_fits(c, &is->of[i], clip)) return true;
        return false;
    }
    return false;
}

// ---- the lists ----

static const Request *find_request(const Library *lib, uint32_t name)
{
    for (int i = 0; i < lib->request_count; ++i)
        if (lib->requests[i].name == name) return &lib->requests[i];
    return NULL;
}

bool request_has(const Library *lib, uint32_t request, uint32_t set, uint32_t group)
{
    const Request *r = find_request(lib, request);
    for (int i = 0; r && i < r->count; ++i)
        if (r->choices[i].set == set && r->choices[i].group == group) return true;
    return false;
}

static void add_clip(ClipList *l, int clip)
{
    if (l->count < MOST_CANDIDATES) l->clip[l->count++] = clip;
}

void add_group(const Choosing *c, const ClipGroup *g, const Condition *when, ClipList *out)
{
    for (int i = g->first; i < g->first + g->count; ++i)
        if (!when || clip_fits(c, when, c->lib->clips[i])) add_clip(out, i);
}

const ClipSet *find_set(const Choosing *c, uint32_t name)
{
    for (int i = 0; i < c->lib->set_count[c->setup]; ++i)
        if (c->lib->sets[c->setup][i].name == name) return &c->lib->sets[c->setup][i];
    return NULL;
}

void add_clips_of(const Choosing *c, const Choice *from, const Condition *when, ClipList *out)
{
    const ClipSet *s = find_set(c, from->set);
    for (int i = 0; s && i < s->count; ++i) {
        if (s->groups[i].name != from->group) continue;
        add_group(c, &s->groups[i], when, out);
        return;
    }
}

static bool is_on(const Choosing *c, Switch s) { return s >= 0 && c->facts.on[s]; }

void clips_for(Choosing *c, const Choice *choice)
{
    note_facts(c);
    c->fitting.count = 0;
    while (choice->split) choice = &choice->split[is_on(c, choice->split_by) ? 0 : 1];
    if (choice->only_with == NO_SWITCH || is_on(c, choice->only_with)) add_clips_of(c, choice, choice->when, &c->fitting);
}

uint32_t random_below(Random *r, uint32_t n)
{
    r->b *= 69069;
    const uint32_t x = r->a ^ (r->a >> 15);
    r->a = x ^ (x << 17);
    return (r->a ^ r->b) % n;
}

// ---- a clip in the middle of standing ready ----

static const Clip *find_clip(const Library *lib, uint32_t name, int setup)
{
    for (; setup >= 0; --setup) // a woman does with a man's
        for (int i = 0; i < lib->clip_count; ++i)
            if (lib->clips[i]->name == name && lib->clips[i]->setup == setup) return lib->clips[i];
    return NULL;
}

static void fill_in(Choosing *c, uint32_t name, const Asked *by)
{
    const Timeline *t = c->s.t;
    const int now = current_layer(t);
    if (now == NO_LAYER || t->layers[now].why.set != NAME_IDLE) return;
    drop_above(c, now);
    const Clip *clip = find_clip(c->lib, name, c->setup), *stance = t->layers[now].clip;
    if (!clip) return;
    const LinkRule before = t->layers[now].why;
    start_at(&c->s, clip, clock_to_phase(&t->layers[now], t->now), clip->doors[0].from);
    give_reason(c, &(Wanted){ NAME_IDLE, 0, NAME_IDLE, NAME_CUSTOM, by }, NULL);
    start_at(&c->s, stance, clip->doors[1].from, stance->doors[0].from);
    give_reason(c, &(Wanted){ before.asked, before.choice, before.set, before.group, by }, NULL);
}

// ---- requests ----

static void start_planned_step(Choosing *c, uint32_t request, const Asked *by)
{
    const PlannedChange *p = &c->step;
    drop_above(c, p->layer);
    start_at(&c->s, p->clip, p->leave, p->enter);
    const Wanted wanted = wanted_itself(request, by);
    give_reason(c, &wanted, NULL);
}

static void start_planned_swing(Choosing *c, const Wanted *w)
{
    const PlannedChange *p = &c->swing;
    Timeline *t = c->s.t;
    while (t->count - 1 > p->layer) --t->count; // these leave no note
    settle_layers(t);
    start_for_contact(&c->s, p);
    give_reason(c, w, NULL);
}

// Whether the clip waits twice already to be played, with nothing after it.
static bool comes_twice(const Timeline *t, const Clip *clip)
{
    int n = 0;
    while (n < t->count && t->layers[t->count - 1 - n].clip == clip && t->now < t->layers[t->count - 1 - n].begin) ++n;
    return n >= 2;
}

// By the first doors that fit, whatever the rules say.
static bool start_by_any_doors(Choosing *c, const Clip *clip, const Wanted *w)
{
    const Timeline *t = c->s.t;
    const Layer *old = newest_layer(t);
    const Door *out, *in;
    if (!find_doors(old->clip, clip, clock_to_phase(old, t->now), &out, &in)) return false;
    start_through(&c->s, clip, (Passage){ out, in }, PASS_AFTER_SWING);
    give_reason(c, w, NULL);
    return true;
}

// Goes over into the clip, by the rules or by any doors; one that plays already plays again.
static void go_over_to(Choosing *c, const Clip *clip, const Wanted *w, bool by_rules)
{
    if (comes_twice(c->s.t, clip)) return;
    if (start_again(&c->s, clip))
        give_reason(c, w, NULL);
    else if (!(by_rules ? start_by_way(c, clip, w, ANY_LAYER) : start_by_any_doors(c, clip, w)))
        start_anyway(c, clip, w);
}

void go_on(Choosing *c, uint32_t request, int choice, const Asked *by)
{
    const Timeline *t = c->s.t;
    const Request *r = find_request(c->lib, request);
    if (!r || (!r->can_follow && t->count) || (unsigned)choice >= (unsigned)r->count) return;
    clips_for(c, &r->choices[choice]);
    if (!c->fitting.count) return;
    const Wanted w = wanted_from(request, choice, &r->choices[choice], by);
    const Clip *clip = c->lib->clips[c->fitting.clip[random_below(c->dice, (uint32_t)c->fitting.count)]];
    if (t->count)
        go_over_to(c, clip, &w, false);
    else
        start_anyway(c, clip, &w);
}

static void go_over_by_list(Choosing *c, const Request *r, int choice, const Asked *by)
{
    const Layer *newest = newest_layer(c->s.t);
    if (r->kind == REQUEST_REACTION) {
        if (newest->why.asked != NAME_EOP) react(c, by);
        return;
    }
    if ((unsigned)choice >= (unsigned)r->count) return;
    const Wanted w = wanted_from(r->name, choice, &r->choices[choice], by);
    if (r->kind == REQUEST_SWING) {
        if (newest->clip->swing == NO_SWING) start_planned_swing(c, &w);
        return;
    }
    clips_for(c, &r->choices[choice]);
    if (c->fitting.count) go_over_to(c, c->lib->clips[c->fitting.clip[0]], &w, true);
}

void go_over(Choosing *c, uint32_t request, int choice, const Asked *by)
{
    const Request *r;
    if (!c->s.t->count)
        go_on(c, request, choice, by);
    else if (request == ASK_LAST_STEP || request == NAME_MISS)
        start_planned_step(c, request, by);
    else if (request == ASK_FILL_IN)
        fill_in(c, CLIP_FILL_IN, by);
    else if (request == ASK_FILL_IN_OTHER)
        fill_in(c, CLIP_FILL_IN_OTHER, by);
    else if ((r = find_request(c->lib, request)))
        go_over_by_list(c, r, choice, by);
    c->spare_reasons = 0;
}
