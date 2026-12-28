#include "feet.h"
#include "between.h"
#include <stddef.h>

static bool in_sector(const Sector *s, float heading, float strength)
{
    if (strength < s->least || strength > s->most) return false;
    const float off = within_half_turn(heading - s->turned * DEGREE);
    return off >= s->low * DEGREE && off <= s->high * DEGREE;
}

static void keep_in_sector(const Sector *s, float *heading, float *strength)
{
    const float middle = s->turned * DEGREE, off = within_half_turn(*heading - middle);
    *heading = within_half_turn(within(off, s->low * DEGREE, s->high * DEGREE) + middle);
    *strength = within(*strength, s->least, s->most);
}

static void forget_asked(Feet *f)
{
    for (int i = 0; i < f->ways->count; ++i) f->asked[i] = 0;
}

void feet_begin(Feet *f, const FeetWays *ways)
{
    f->ways = ways;
    f->chosen = NULL;
    f->heading = f->strength = 0;
    forget_asked(f);
}

// Another way, once it has been asked for long enough. The last of them wins.
static const FeetWay *asked_long(Feet *f)
{
    const uint32_t now = 1u << (f->chosen - f->ways->way);
    const FeetWay *found = NULL;
    for (int i = 0; i < f->ways->count; ++i) {
        const FeetWay *w = &f->ways->way[i];
        if (!in_sector(&w->enter, f->push.heading, f->push.strength)) continue;
        if (++f->asked[i] > (w->near & now ? w->ticks_from_near : w->ticks)) found = w;
    }
    return found;
}

static const FeetWay *first_for(const Feet *f)
{
    for (int i = 0; i < f->ways->count; ++i)
        if (in_sector(&f->ways->way[i].enter, f->push.heading, f->push.strength)) return &f->ways->way[i];
    return NULL;
}

static void play(Feet *f)
{
    const Sector *s = &f->chosen->plays;
    f->heading = f->push.heading;
    f->strength = f->push.strength;
    keep_in_sector(s, &f->heading, &f->strength);
    f->middle = s->turned * DEGREE;
}

void feet_follow(Feet *f, Push push, bool anew)
{
    f->push = push;
    const bool begins = anew || !f->chosen;
    if (begins || !in_sector(&f->chosen->stay, push.heading, push.strength)) {
        const FeetWay *next = begins ? first_for(f) : asked_long(f);
        if (!next) return; // until another way takes over nothing changes
        f->chosen = next;
        forget_asked(f);
    }
    play(f);
}
