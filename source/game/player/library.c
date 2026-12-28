#include "library.h"
#include "overlay.h"

#include <stdlib.h>
#include <string.h>

// ---- memory: pieces that all go together ----

typedef struct Kept {
    struct Kept *next;
} Kept;

// Zeros that go when the tables are closed.
static void *keep_with(Tables *t, size_t count, size_t size)
{
    Kept *k = calloc(1, 16 + count * size);
    if (!k) abort();
    k->next = t->kept;
    t->kept = k;
    return (char *)k + 16;
}

void tables_close(Tables *t)
{
    for (Kept *k = t->kept, *next; k; k = next) {
        next = k->next;
        free(k);
    }
    *t = (Tables){ 0 };
}

// ---- walking through the file: whole numbers and floats, four bytes each, low byte first ----

static void bytes(MovesFile *w, void *of, size_t size)
{
    static const char NONE[4] = { 0 };
    const size_t rest = -size & 3; // everything begins at a multiple of four
    if (w->writes) {
        if (!w->writes(of, size) || !w->writes(NONE, rest)) w->is_bad = true;
    } else if ((size_t)(w->end - w->at) < size + rest)
        w->is_bad = true;
    else {
        memcpy(of, w->at, size);
        w->at += size + rest;
    }
}

#define WORD(of)                                                                                                                 \
    do {                                                                                                                         \
        _Static_assert(sizeof(of) == 4, "a float, or a whole number of 32 bits");                                                \
        bytes(w, &(of), 4);                                                                                                      \
    } while (0)

#define SMALL(of) /* a flag, one of a list, or a number of fewer bits */                                                         \
    do {                                                                                                                         \
        int number = (int)(of);                                                                                                  \
        bytes(w, &number, 4);                                                                                                    \
        (of) = number;                                                                                                           \
    } while (0)

// A list: how many there are, and room for them when it is read. What is in it has to be walked through after this.
static void *list(MovesFile *w, const void *of, int *count, size_t size)
{
    bytes(w, count, 4);
    if (w->writes) return (void *)of;
    if (*count < 0 || *count > w->end - w->at) {
        w->is_bad = true;
        *count = 0;
    }
    return keep_with(w->t, (size_t)*count, size);
}

#define LIST(of, count) ((void *)((of) = list(w, (of), &(count), sizeof *(of))))

// A list of things that are nothing but numbers of 32 bits, or bytes: they go as they are.
#define NUMBERS(of, count)                                                                                                       \
    do {                                                                                                                         \
        void *all = list(w, (of), &(count), sizeof *(of));                                                                       \
        (of) = all;                                                                                                              \
        bytes(w, all, (size_t)(count) * sizeof *(of));                                                                           \
    } while (0)

// ---- clips ----

static void walk_tag_groups(MovesFile *w)
{
    Tables *t = w->t;
    TagGroup *groups = LIST(t->tags, t->tag_groups);
    for (int i = 0; i < t->tag_groups; ++i) {
        WORD(groups[i].name);
        NUMBERS(groups[i].tags, groups[i].count);
    }
}

static const Motion *walk_motion(MovesFile *w, const Motion *of)
{
    static const int INSIDE[] = { [MOTION_PAIR] = 2, [MOTION_BY_STANCE] = STANCES };
    Motion *m = w->writes ? (Motion *)of : keep_with(w->t, 1, sizeof *m);
    SMALL(m->kind);
    WORD(m->recording);
    WORD(m->mixed_by);
    WORD(m->meets);
    if (m->kind == MOTION_PAIR || m->kind == MOTION_BY_STANCE)
        for (int i = 0; i < INSIDE[m->kind] && !w->is_bad; ++i) m->of[i] = walk_motion(w, m->of[i]);
    else if (m->kind == MOTION_RANGE) {
        RangeEntry *range = LIST(m->range, m->count);
        for (int i = 0; i < m->count && !w->is_bad; ++i) {
            range[i].motion = walk_motion(w, range[i].motion);
            WORD(range[i].at);
        }
    } else
        NUMBERS(m->parts, m->count);
    return m;
}

static void walk_doors(MovesFile *w, Clip *c)
{
    Door *doors = LIST(c->doors, c->door_count);
    for (int i = 0; i < c->door_count; ++i) {
        Door *d = &doors[i];
        SMALL(d->has_cycle);
        NUMBERS(d->cycle, d->cycle_count);
        NUMBERS(d->steps, d->steps_count);
        WORD(d->feet);
        WORD(d->hands);
        WORD(d->from);
        WORD(d->length);
        WORD(d->cycle_at);
        WORD(d->last);
        WORD(d->best);
        SMALL(d->lets_in);
        SMALL(d->lets_out);
    }
}

static void walk_clip(MovesFile *w, Clip *c)
{
    WORD(c->name);
    WORD(c->family);
    WORD(c->frames);
    WORD(c->speed);
    SMALL(c->own_speed);
    SMALL(c->stays_put);
    WORD(c->turn_done);
    WORD(c->turn);
    WORD(c->turn_out);
    WORD(c->fan[0]);
    WORD(c->fan[1]);
    WORD(c->toss);
    SMALL(c->swing);
    WORD(c->racket);
    WORD(c->setup);
    WORD(c->set);
    WORD(c->kind);
    WORD(c->rest);
    NUMBERS(c->parts, c->part_count);
    NUMBERS(c->overlays, c->overlay_count);
    NUMBERS(c->bounces, c->bounce_count);
    NUMBERS(c->events, c->event_count);
    c->motion = walk_motion(w, c->motion);
    walk_doors(w, c);
}

static void walk_clips(MovesFile *w)
{
    Tables *t = w->t;
    Clip *clips = LIST(t->clips, t->lib.clip_count);
    WORD(t->tag_words);
    const uint32_t *tags = w->writes && t->lib.clip_count ? clips[0].tags : NULL;
    int words = t->lib.clip_count * t->tag_words;
    NUMBERS(tags, words);
    for (int i = 0; i < t->lib.clip_count && !w->is_bad; ++i) walk_clip(w, &clips[i]);
    if (w->writes || w->is_bad) return;
    const Clip **by_number = keep_with(t, (size_t)t->lib.clip_count, sizeof *by_number);
    for (int i = 0; i < t->lib.clip_count; ++i) {
        clips[i].index = i;
        clips[i].tags = tags + i * t->tag_words;
        by_number[i] = &clips[i];
    }
    t->lib.clips = by_number;
}

// ---- the lists ----

static void walk_condition(MovesFile *w, Condition *c)
{
    SMALL(c->kind);
    WORD(c->tag.word);
    WORD(c->tag.bit);
    SMALL(c->fact);
    SMALL(c->is_exact);
    Condition *of = LIST(c->of, c->count);
    for (int i = 0; i < c->count && !w->is_bad; ++i) walk_condition(w, &of[i]);
}

static const Condition *walk_when(MovesFile *w, const Condition *when) // or none
{
    int is = when != NULL;
    Condition *c = LIST(when, is);
    if (!is) return NULL;
    walk_condition(w, c);
    return c;
}

static void walk_facts(MovesFile *w)
{
    Tables *t = w->t;
    for (int i = 0; i < FACTS; ++i) {
        FactNames *f = &t->lib.facts[i];
        int word = f->names ? f->word : -1;
        WORD(word);
        if (word >= t->tag_groups) w->is_bad = true;
        if (!w->writes && word >= 0 && !w->is_bad) *f = (FactNames){ word, t->tags[word].tags, t->tags[word].count };
    }
}

static void walk_sets(MovesFile *w)
{
    Library *l = &w->t->lib;
    for (int setup = 0; setup < 2; ++setup) {
        ClipSet *sets = LIST(l->sets[setup], l->set_count[setup]);
        for (int i = 0; i < l->set_count[setup]; ++i) {
            WORD(sets[i].name);
            WORD(sets[i].first);
            ClipGroup *groups = LIST(sets[i].groups, sets[i].count);
            for (int k = 0; k < sets[i].count; ++k) {
                WORD(groups[k].name);
                WORD(groups[k].first);
                WORD(groups[k].count);
                groups[k].when = walk_when(w, groups[k].when);
            }
        }
    }
}

static void tell_clips_their_groups(Tables *t)
{
    Clip *clips = (Clip *)t->clips;
    for (int i = 0; i < t->lib.clip_count; ++i) {
        Clip *c = &clips[i];
        if (c->set == NO_SET) continue;
        const ClipSet *s = &t->lib.sets[c->setup][c->set];
        ClassRange *of = keep_with(t, (size_t)s->count, sizeof *of);
        for (int k = 0; k < s->count; ++k) of[k] = (ClassRange){ s->groups[k].name, s->groups[k].first, s->groups[k].count };
        c->classes = of;
        c->class_count = s->count;
    }
}

static void walk_choice(MovesFile *w, Choice *c)
{
    int halves = c->split ? 2 : 0;
    Choice *split = LIST(c->split, halves);
    if (!halves) c->split = NULL;
    SMALL(c->split_by);
    SMALL(c->only_with);
    WORD(c->set);
    WORD(c->group);
    c->when = walk_when(w, c->when);
    for (int i = 0; i < halves && !w->is_bad; ++i) walk_choice(w, &split[i]);
}

static const Choice *walk_choices(MovesFile *w, const Choice *of, int *count)
{
    Choice *c = LIST(of, *count);
    for (int i = 0; i < *count && !w->is_bad; ++i) walk_choice(w, &c[i]);
    return c;
}

static void walk_requests(MovesFile *w)
{
    Library *l = &w->t->lib;
    Request *q = LIST(l->requests, l->request_count);
    for (int i = 0; i < l->request_count; ++i) {
        WORD(q[i].name);
        SMALL(q[i].kind);
        SMALL(q[i].can_follow);
        q[i].choices = walk_choices(w, q[i].choices, &q[i].count);
    }
}

static void walk_reactions(MovesFile *w)
{
    Library *l = &w->t->lib;
    l->first_reactions = walk_choices(w, l->first_reactions, &l->first_reaction_count);
    l->reactions = walk_choices(w, l->reactions, &l->reaction_count);
    const Condition **order = LIST(l->reaction_order, l->reaction_order_count);
    for (int i = 0; i < l->reaction_order_count; ++i) order[i] = walk_when(w, order[i]);
    l->can_react = walk_when(w, l->can_react);
    for (int i = 0; i < MOODS; ++i) {
        WORD(l->moods[i].word);
        WORD(l->moods[i].bit);
    }
    WORD(l->rest_count);
    WORD(l->alike_word);
    Alike *alike = LIST(l->alike, l->alike_count);
    for (int i = 0; i < l->alike_count; ++i) NUMBERS(alike[i].clips, alike[i].count);
}

static void walk_pairs(MovesFile *w)
{
    Library *l = &w->t->lib;
    PairRule *rules = LIST(l->pair_rules, l->pair_rule_count);
    for (int i = 0; i < l->pair_rule_count; ++i) {
        PairRule *r = &rules[i];
        SMALL(r->kind);
        WORD(r->leave);
        WORD(r->enter);
        WORD(r->set);
        WORD(r->group);
        SMALL(r->has_freshness);
        WORD(r->freshness.fresh);
        WORD(r->freshness.tired);
        WORD(r->freshness.for_frames);
        WORD(r->freshness.over);
    }
    WORD(l->kinds);
    int pairs = l->kinds * l->kinds;
    NUMBERS(l->pairs, pairs);
}

// ---- where the ball is met ----

static void walk_rooms(MovesFile *w)
{
    Tables *t = w->t;
    NUMBERS(t->room_spots, t->room_spot_count);
    NUMBERS(t->infos, t->info_count);
    ReachRoom *rooms = LIST(t->rooms, t->info_count);
    for (int i = 0; i < t->info_count; ++i) {
        NUMBERS(rooms[i].blocks, rooms[i].block_count);
        NUMBERS(rooms[i].faces, rooms[i].face_count);
        WORD(rooms[i].base);
        rooms[i].spots = t->room_spots;
    }
}

static void walk_swings(MovesFile *w)
{
    Tables *t = w->t;
    NUMBERS(t->legs, t->leg_count);
    NUMBERS(t->first_legs, t->first_leg_count);
    SwingRoom *swings = LIST(t->swings, t->swing_count);
    for (int i = 0; i < t->swing_count; ++i) {
        SwingRoom *s = &swings[i];
        int leg = (int)(s->legs - t->legs), first = (int)(s->first_of_door - t->first_legs);
        WORD(leg);
        WORD(first);
        WORD(s->above);
        WORD(s->below);
        WORD(s->x_most);
        WORD(s->x_least);
        WORD(s->z_most);
        WORD(s->z_least);
        s->legs = t->legs + leg;
        s->first_of_door = t->first_legs + first;
    }
    for (int i = 0; i < SWING_QUESTIONS; ++i) NUMBERS(t->tree.questions[i].answers, t->tree.questions[i].count);
    NUMBERS(t->tree.nodes, t->node_count);
    WORD(t->tree.first);
    WORD(t->tree.last);
    NUMBERS(t->tree.clips, t->swing_count);
}

// ---- rules ----

static void walk_steps(MovesFile *w, StepList *of)
{
    StepsAfter *after = LIST(of->after, of->count);
    for (int i = 0; i < of->count; ++i) {
        WORD(after[i].name);
        NextStep *next = LIST(after[i].next, after[i].count);
        for (int k = 0; k < after[i].count; ++k) {
            walk_choice(w, &next[k].clips);
            WORD(next[k].door);
        }
    }
}

static void walk_rules(MovesFile *w)
{
    Tables *t = w->t;
    WORD(t->tempo);
    bytes(w, &t->change, sizeof t->change);
    bytes(w, &t->toss, sizeof t->toss);
    SMALL(t->to_contact);
    SMALL(t->own_clock);
    SMALL(t->jumps_always);
    walk_steps(w, &t->last_steps);
    walk_steps(w, &t->misses);
}

static void walk_body(MovesFile *w)
{
    BodyRules *b = &w->t->body;
    bytes(w, &b->head, sizeof b->head);
    WORD(b->hips);
    WORD(b->head_bone);
    WORD(b->neck);
    WORD(b->feet[0]);
    WORD(b->feet[1]);
    WORD(b->ground);
    WORD(b->most_lift);
    for (int setup = 0; setup < 2; ++setup) {
        NamedFigure *f = LIST(w->t->figures[setup], w->t->figure_count[setup]);
        for (int i = 0; i < w->t->figure_count[setup]; ++i) {
            NUMBERS(f[i].scale, f[i].count);
            WORD(f[i].height);
            WORD(f[i].tallest);
            WORD(f[i].size);
        }
    }
}

int figures_of(const Tables *t, int setup, const char *const *names, int bones, Figure out[MOST_FIGURES],
    BoneScale scales[MOST_FIGURES][MOST_SCALES])
{
    int n = 0;
    for (; n < t->figure_count[setup] && n < MOST_FIGURES; ++n) {
        const NamedFigure *f = &t->figures[setup][n];
        int k = 0;
        for (; k < f->count && k < MOST_SCALES; ++k)
            scales[n][k] = (BoneScale){ bone_named(names, bones, f->scale[k].bone), f->scale[k].by, f->scale[k].with_next };
        out[n] = (Figure){ scales[n], k, f->height, f->tallest, f->size };
    }
    return n;
}

// ---- the whole file ----

static void walk_tables(MovesFile *w)
{
    static const uint32_t MARK = 0x4C345354; // "TS4L"
    Tables *t = w->t;
    uint32_t mark = MARK;
    WORD(mark);
    if (mark != MARK) w->is_bad = true;
    walk_tag_groups(w);
    walk_clips(w);
    walk_facts(w);
    walk_sets(w);
    walk_requests(w);
    walk_reactions(w);
    walk_pairs(w);
    walk_rooms(w);
    walk_swings(w);
    walk_rules(w);
    walk_body(w);
    NUMBERS(t->recordings, t->recording_count);
    NUMBERS(t->pieces, t->recording_count);
    NUMBERS(t->path, t->path_count);
    NUMBERS(t->spots, t->spot_count);
}

bool tables_open(Tables *t, const void *file, size_t size)
{
    *t = (Tables){ 0 };
    MovesFile w = { .t = t, .at = file, .end = (const unsigned char *)file + size };
    walk_tables(&w);
    if (!w.is_bad) tell_clips_their_groups(t);
    return !w.is_bad;
}
