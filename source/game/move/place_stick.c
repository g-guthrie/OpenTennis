// Which places on the ball's way the stick points at: 1 for the one it means, down to 0.
#include "places.h"
#include <float.h>

static Spot way_towards(float heading) { return (Spot){ cosf(heading), 0, sinf(heading) }; }

static Spot first_of(const Stretches *s) { return s->of[0].first_at; }

static Spot last_of(const Stretches *s) { return s->of[s->count - 1].last_at; }

static void nothing_suits(float *suits, const Places *p)
{
    for (int i = 0; i < p->count; ++i) suits[i] = 0.0f;
}

// 1 at the nearest, 0 at the farthest. (for one side or both)
static void nearer_suits(float *suits[], const Stretches *s, const Places *p, int sides, Spot place)
{
    float least = FLT_MAX, most = 0.0f;
    for (int k = 0; k < sides; ++k) {
        const Spot a = first_of(&s[k]), b = last_of(&s[k]);
        const float to[3] = { spot_apart(a, place), spot_apart(b, place),
            sqrtf(apart_from(spot_flat(place), spot_flat(a), spot_flat(b))) };
        for (int i = 0; i < 3; ++i) {
            least = at_most(least, to[i]);
            most = at_least(most, to[i]);
        }
    }
    const float room = at_least(most - least, 1.0f);
    for (int k = 0; k < sides; ++k) {
        nothing_suits(suits[k], &p[k]);
        for (int i = next_place(&s[k], -1); i >= 0; i = next_place(&s[k], i))
            suits[k][i] = 1.0f - within((spot_apart(p[k].at[i], place) - least) / room, 0.0f, 1.0f);
    }
}

// From one end to the other.
static void suits_to_end(float *suits, const Stretches *s, const Places *p, float at_first, float at_last)
{
    const Spot a = first_of(s);
    const float length = spot_apart(a, last_of(s));
    nothing_suits(suits, p);
    for (int i = next_place(s, -1); i >= 0; i = next_place(s, i))
        suits[i] = length < 5.0f ? at_first : between(at_first, at_last, spot_apart(p->at[i], a) / length);
}

// 1 in between, where the stick points, and less towards both ends.
static void suits_in_between(float *suits, const Stretches *s, const Places *p, Spot at, float at_first, float at_last)
{
    const Spot a = first_of(s);
    const float to_first = spot_apart(a, at), to_last = spot_apart(last_of(s), at);
    nothing_suits(suits, p);
    for (int i = next_place(s, -1); i >= 0; i = next_place(s, i)) {
        const bool before = spot_apart(p->at[i], a) < to_first;
        const float length = before ? to_first : to_last;
        suits[i] = between(1.0f, before ? at_first : at_last, length < 5.0f ? 1.0f : spot_apart(p->at[i], at) / length);
    }
}

// How far along the stick lies when it points past the nearer end.
static float less_at_end(float nearer, float farther) { return fabsf(farther) > 0.1f ? 1.0f - fabsf(nearer / farther) : 1.0f; }

// On the ball's way already: from there forward and back mean early and late.
static void forward_and_back(float *suits, const Stretches *s, const StickRule *k, const StickNow *n)
{
    const float there = line_value(
        &k->there, sqrtf(apart_from(spot_flat(n->place), spot_flat(first_of(s)), spot_flat(last_of(s)))));
    const bool back = line_value(&k->back, n->stick.heading) > 0.5f, forward = line_value(&k->forward, n->stick.heading) > 0.5f;
    if (there <= 0.0f || (!back && !forward)) return;
    const int first = first_place(s), count = last_place(s) - first + 1;
    for (int i = next_place(s, -1); i >= 0; i = next_place(s, i)) {
        const float late = (float)(i - first) / (float)count;
        suits[i] = between(suits[i], back ? late : 1.0f - late, there);
    }
}

static void along_the_stick(
    float *suits, const Stretches *s, const Places *p, const StickRule *k, const StickNow *n, float heading)
{
    const Spot a = first_of(s), b = last_of(s);
    const float length = spot_apart(spot_flat(b), spot_flat(a));
    if (n->stick.strength <= 0.2f || length == 0.0f) {
        nearer_suits(&suits, s, p, 1, n->place);
        return;
    }
    const float first = within_half_turn(within_half_turn(heading_to(a, n->place)) - heading),
                last = within_half_turn(within_half_turn(heading_to(b, n->place)) - heading);
    const bool first_nearer = fabsf(first) < fabsf(last);
    const Ray stick = { spot_flat(n->place), way_towards(heading) },
              way = { spot_flat(a), spot_unit(spot_sub(spot_flat(b), spot_flat(a))) };
    Spot cross;
    float along_stick, along_way;
    if (rays_cross(&stick, &way, &cross, &along_stick, &along_way) && along_way >= 0.0f && along_way <= length)
        suits_in_between(
            suits, s, p, cross, first_nearer ? less_at_end(first, last) : 0.0f, first_nearer ? 0.0f : less_at_end(last, first));
    else
        suits_to_end(suits, s, p, first_nearer ? 1.0f : 0.0f, first_nearer ? 0.0f : 1.0f);
    forward_and_back(suits, s, k, n);
}

// Seen under a small angle all places are the same to the stick.
static void how_much_it_counts(float *suits, const Stretches *s, const StickRule *k, Spot place)
{
    if (!s->is_known) return;
    const float counts = line_value(&k->counts, within_half_turn(heading_to(first_of(s), place) - heading_to(last_of(s), place)));
    for (int i = next_place(s, -1); i >= 0; i = next_place(s, i)) suits[i] = between(1.0f, suits[i], counts);
}

void read_stick(float *suits[2], Stretches s[2], const Places p[2], const StickRule *k, const StickNow *n)
{
    if (!s[0].is_known && !s[1].is_known) return;
    if (s[0].is_known && s[1].is_known && n->stick.strength <= 0.2f) {
        nearer_suits(suits, s, p, 2, n->place);
        for (int i = 0; i < 2; ++i) how_much_it_counts(suits[i], &s[i], k, n->place);
        return;
    }
    const float off = within_half_turn(n->stick.heading - n->ball_heading);
    const bool to_first = off > 0.0f;
    const int side = s[0].is_known && s[1].is_known ? !to_first : !s[0].is_known; // left or right says which side of the ball
    // The way may lie on the other side of where the stick points: then what counts is how far to turn.
    const Spot a = first_of(&s[side]), b = last_of(&s[side]), way = spot_sub(a, b), to = spot_sub(b, n->place);
    const bool turned = to.x * way.z - way.x * to.z > 0.0f;
    along_the_stick(
        suits[side], &s[side], &p[side], k, n, within_half_turn(turned == to_first ? n->ball_heading - off : n->stick.heading));
    how_much_it_counts(suits[side], &s[side], k, n->place);
    s[!side].is_known = false;
    s[!side].count = 0;
    nothing_suits(suits[!side], &p[!side]);
}
