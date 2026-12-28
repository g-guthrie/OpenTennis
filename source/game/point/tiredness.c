#include "tiredness.h"

typedef struct Stretch {
    float from, to, at_from, at_to;
} Stretch;

static float on(const Stretch *s, int count, float x)
{
    int i = 0;
    while (i + 1 < count && s[i + 1].from <= x) ++i;
    return between(s[i].at_from, s[i].at_to, at_least(at_most(x - s[i].from, s[i].to - s[i].from), 0.0f) / (s[i].to - s[i].from));
}

#define ON(x, ...) on((const Stretch[]){ __VA_ARGS__ }, (int)(sizeof((const Stretch[]){ __VA_ARGS__ }) / sizeof(Stretch)), x)

static float mixed(float a, float b, float t) { return between(a, b, within(t, 0.0f, 1.0f)); }

static const float FULL_RESERVE = 5.0f, PER_REST = 1.0f; // (graph 13)

static void size_up(Tiredness *t, float stamina) // (graph 12)
{
    const float rested = ON(t->recovery, { 0, 1, 0, 1 }), saved = ON(t->reserve, { 1, 5, 0, 1 });
    t->holds = mixed(mixed(40.0f, 80.0f, stamina), mixed(100.0f, 200.0f, stamina), rested);
    t->ceiling = mixed(mixed(0.5f, 0.65f, stamina), 1.0f, saved);
}

float match_length(int games, int sets)
{
    if (games == 3) return sets == 5 ? 1.5f : 1.0f;
    if (games == 6) return sets == 3 ? 2.0f : sets == 5 ? 3.0f : 1.0f;
    return 1.0f;
}

Tiredness fresh_player(float stamina, float length)
{
    Tiredness t = { .vigor = 1.0f, .recovery = 1.0f, .reserve = FULL_RESERVE };
    t.most = mixed(1100.0f * length, 3300.0f * length, stamina);
    size_up(&t, stamina);
    return t;
}

static float strokes_cost(Tiredness *t, const Exertion *e)
{
    static const struct {
        unsigned label;
        float cost, inside_out;
        bool only_once;
    } COSTS[] = { { EFFORT_LOW, 4.0f, 1.0f, true }, { EFFORT_MEDIUM, 10.0f, 1.0f, true }, { EFFORT_HIGH, 15.0f, 1.0f, true },
        { EFFORT_RECOVER, -0.1f, 0.0f, false } };

    float sum = 0.0f;
    for (int i = 0; i < 4; ++i) {
        float cost = COSTS[i].cost;
        if (!(e->effort & COSTS[i].label) || (COSTS[i].only_once && t->counted & COSTS[i].label)) continue;
        if (cost < 0.0f && !e->is_getting_back) cost = 0.0f;
        if (e->is_inside_out) cost = COSTS[i].inside_out + cost;
        sum = cost + sum;
    }
    t->counted = e->effort;
    return sum;
}

void wear_out(Tiredness *t, const Exertion *e)
{
    const float LEAST = 0.02f; // standing and small steps are free
    const Spot far = spot_sub(e->in_20, e->place), bend = spot_sub(spot_sub(e->in_20, e->in_10), far);
    const float run = fabsf(spot_dot(bend, far) * 0.1f) * 0.001f;
    if (run > LEAST) t->ran += run * e->runs_cost;
    t->strokes += strokes_cost(t, e) * e->strokes_cost;
    t->cost = ON(0.2f * t->ran + 25.0f * t->struck_hard + t->strokes, { 0, 100000, 0, 100000 }); // (graph 10)
    t->vigor = at_least(1.0f - (t->carried + t->cost) / (t->holds * 2.0f), 0.0f);
}

static float reserve_after(float reserve, float vigor) // (graph 11)
{
    const float weak = ON(
        vigor, { 0, 0.1f, -3, -3 }, { 0.1f, 0.2f, -2, -2 }, { 0.2f, 0.3f, 0, 0 }, { 0.3f, 0.4f, 1, 1 }, { 0.4f, 1, 2, 2 });
    const float strong = ON(
        vigor, { 0, 0.2f, -3, -3 }, { 0.2f, 0.4f, -2, -2 }, { 0.4f, 0.6f, 0, 0 }, { 0.6f, 0.8f, 1, 1 }, { 0.8f, 1, 2, 2 });
    return ON(mixed(weak, strong, ON(reserve, { 0, 3, 0, 0 }, { 3, 5, 1, 1 })) + reserve, { 0, 5, 0, 5 });
}

Tiredness same_again(const Tiredness *t)
{
    Tiredness next = *t;
    next.strokes = 0.0f;
    return next;
}

Tiredness rested(const Tiredness *now, float stamina, Rest rest, const Exertion *e)
{
    static const float RESTS[] = { 1.0f, 2.0f, 3.0f }, REFUND[] = { 0.0f, 5.0f, 10.0f }; // of the whole match's cost
    Tiredness t = *now;
    t.reserve = rest == REST_POINT ? reserve_after(t.reserve, t.vigor) : FULL_RESERVE;
    size_up(&t, stamina); // before the recovery is worked out anew: it lags a point
    t.all = at_least(t.cost + t.all - REFUND[rest], 0.0f);
    t.recovery = at_least(1.0f - t.all / (t.most * 2.0f), 0.0f);
    t.vigor = at_most(PER_REST * RESTS[rest] * e->rests + t.vigor, t.ceiling);
    t.carried = (1.0f - t.vigor) * t.holds * 2.0f;
    t.ran = t.struck_hard = 0.0f;
    wear_out(&t, e);
    return same_again(&t);
}

float stamina_bar(const Tiredness *t)
{
    const float SHORTEST = 30.0f, LONGEST = 180.0f;
    return (t->holds - SHORTEST) / (LONGEST - SHORTEST);
}
