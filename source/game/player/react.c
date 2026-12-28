// What a player does when a point is over. A reaction that was seen has to rest, and so do all that look like it.
#include "choose_parts.h"

// ---- resting ----

static int place_of_reaction(const Choosing *c, int clip) // -1: it is none that rests
{
    const ClipSet *s = find_set(c, NAME_EOP);
    const int i = clip - (s ? s->first : -1);
    return i < c->lib->rest_count ? i : -1;
}

static bool has_rested(const Choosing *c, int clip)
{
    const int i = place_of_reaction(c, clip);
    return i < 0 || c->rests[i] <= 0;
}

static void begin_rest(Choosing *c, int clip)
{
    const int i = place_of_reaction(c, clip);
    if (i >= 0) c->rests[i] = c->lib->clips[clip]->rest;
}

static void begin_rest_of_all_alike(Choosing *c, int clip)
{
    const uint32_t tags = c->lib->clips[clip]->tags[c->lib->alike_word];
    begin_rest(c, clip);
    for (int i = 0; i < c->lib->alike_count; ++i)
        for (int k = 0; tags >> i & 1 && k < c->lib->alike[i].count; ++k) begin_rest(c, c->lib->alike[i].clips[k]);
}

// ---- trying them ----

// The first of the list that fits `only` (NULL: any), has rested, and can follow on what plays.
static bool use_one(Choosing *c, const ClipList *from, const Condition *only, bool rested, const Wanted *w, int layer)
{
    for (int n = 0; n < from->count; ++n) {
        const int i = from->clip[n];
        const Clip *clip = c->lib->clips[i];
        if ((only && !clip_fits(c, only, clip)) || (rested && !has_rested(c, i))) continue;
        if (!start_by_way(c, clip, w, layer)) continue;
        begin_rest_of_all_alike(c, i);
        return true;
    }
    return false;
}

static bool use_in_order(Choosing *c, bool rested, const Wanted *w, int layer)
{
    for (int k = 0; k < c->lib->reaction_order_count; ++k)
        if (use_one(c, &c->usable, c->lib->reaction_order[k], rested, w, layer)) return true;
    return false;
}

// Those that do not go with the mood are left out.
static void find_reactions(Choosing *c, bool by_mood)
{
    Tag mood = { 0, 0 };
    for (int i = 0; by_mood && i < MOODS; ++i)
        if (c->moods[i]) mood = (Tag){ c->lib->moods[i].word, c->lib->moods[i].bit | mood.bit };
    note_facts(c);
    ClipList *l = &c->usable;
    l->count = 0;
    for (int i = 0; i < c->lib->reaction_count; ++i) add_clips_of(c, &c->lib->reactions[i], c->lib->can_react, l);
    const int found = l->count;
    l->count = 0;
    for (int i = 0; i < found; ++i)
        if (!(c->lib->clips[l->clip[i]]->tags[mood.word] & mood.bit)) l->clip[l->count++] = l->clip[i];
}

static void shuffle(Random *dice, ClipList *l)
{
    for (int i = 1; i < l->count; ++i) {
        const int k = (int)random_below(dice, (uint32_t)i + 1), clip = l->clip[i];
        l->clip[i] = l->clip[k];
        l->clip[k] = clip;
    }
}

// First what has rested, from the layer that plays; then anything, from any layer.
static bool react_in_order(Choosing *c, const Wanted *w, bool by_mood)
{
    find_reactions(c, by_mood);
    shuffle(c->dice, &c->usable);
    const int now = current_layer(c->s.t);
    if (use_in_order(c, true, w, now)) return true;
    for (int i = now; i < c->s.t->count; ++i)
        if (use_in_order(c, false, w, i)) return true;
    return false;
}

void react(Choosing *c, const Asked *by)
{
    const Library *lib = c->lib;
    for (int i = 0; i < lib->first_reaction_count; ++i) {
        const Wanted w = wanted_from(NAME_EOP, 0, &lib->first_reactions[i], by);
        clips_for(c, &lib->first_reactions[i]);
        shuffle(c->dice, &c->fitting);
        if (use_one(c, &c->fitting, NULL, true, &w, ANY_LAYER)) return;
    }
    const Wanted w = wanted_itself(NAME_EOP, by);
    if (react_in_order(c, &w, true) || react_in_order(c, &w, false)) return;
    if (use_one(c, &c->usable, NULL, true, &w, ANY_LAYER)) return;
    if (c->usable.count) {
        start_anyway(c, lib->clips[c->usable.clip[0]], &w);
    } else if (lib->reaction_count) {
        const Choice *last = &lib->reactions[lib->reaction_count - 1];
        const Wanted any = wanted_from(NAME_EOP, 0, last, by);
        clips_for(c, last);
        start_anyway(c, lib->clips[c->fitting.clip[0]], &any);
    }
}
