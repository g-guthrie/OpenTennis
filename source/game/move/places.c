#include "places.h"
#include <float.h>

static const float NEVER = 100.0f;

float heading_to(Spot s, Spot from) { return atan2f(s.z - from.z, s.x - from.x); }

float apart_from(Spot s, Spot a, Spot b)
{
    const Spot way = spot_unit(spot_sub(b, a));
    const Spot d = spot_sub(spot_along(a, way, within(spot_dot(spot_sub(s, a), way), 0.0f, spot_apart(a, b))), s);
    return spot_dot(d, d);
}

// ---- the stretches ----

int next_place(const Stretches *s, int i)
{
    for (int w = 0; s->is_known && w < s->count; ++w)
        if (i < s->of[w].last) return i < s->of[w].first ? s->of[w].first : i + 1;
    return -1;
}

int first_place(const Stretches *s) { return s->of[0].first; }

int last_place(const Stretches *s) { return s->of[s->count - 1].last; }

static bool is_allowed(const Places *p, const RunRule *k, const RunNow *n)
{
    if (!n->has_bounce) return false;
    if (k->forehand_only) return p->is_forehand;
    if (k->backhand_only) return !p->is_forehand;
    return k->is_around == p->is_around && (!n->is_set || n->set_forehand == p->is_forehand || p->is_around);
}

static bool suits_kind(const Places *p, const RunRule *k, int i)
{
    return (k->may_volley || p->kind[i] != AT_VOLLEY) && k->is_smash == (p->kind[i] == AT_SMASH);
}

static bool is_reached(const Places *p, const RunRule *k, int i)
{
    return suits_kind(p, k, i) && p->speed[i] < (p->kind[i] == AT_VOLLEY ? k->most_volley : k->most);
}

// A person far behind the bounce gets no volley when the first one within reach is as good as at the bounce.
static bool volleys_count(const Places *p, const RunRule *k, const RunNow *n)
{
    if (!n->is_human || n->comes_in || n->passes_far || n->place.x - n->bounce.x >= -400.0f) return true;
    for (int i = 0; i < p->count; ++i)
        if (p->kind[i] == AT_VOLLEY && is_reached(p, k, i)) return p->at[i].x - n->bounce.x >= 100.0f;
    return true;
}

static bool is_straight_behind(Spot at, Spot place) { return fabsf(heading_to(at, place)) >= 2.75f; }

static bool takes_in(Stretches *s, Spot at, int kind, float speed, int i, bool goes_on) // false: no room
{
    s->is_known = true;
    s->least = at_most(s->least, speed);
    if (kind == AT_VOLLEY) s->least_volley = at_most(s->least_volley, speed);
    if (kind == AT_BASELINE) s->least_ground = at_most(s->least_ground, speed);
    if (!goes_on) {
        if (s->count >= s->room) return false;
        s->of[s->count++] = (Stretch){ at, at, speed, i, i };
        return true;
    }
    Stretch *w = &s->of[s->count - 1];
    w->last = i;
    w->last_at = at;
    w->least = at_most(speed, w->least);
    return true;
}

void find_stretches(Stretches *s, const Places *p, const RunRule *k, const RunNow *n)
{
    s->count = 0;
    s->is_known = false;
    s->least = s->least_ground = s->least_volley = FLT_MAX;
    if (!is_allowed(p, k, n)) return;
    const bool volleys = volleys_count(p, k, n);
    bool goes_on = false; // the place before was one, too
    for (int i = 0; i < p->count; ++i) {
        // A ball far to the side: nothing more once it is straight behind.
        if (n->in_steps && n->passes_far && s->count && suits_kind(p, k, i) && is_straight_behind(p->at[i], n->place)) return;
        const bool counts = is_reached(p, k, i) && (volleys || p->kind[i] != AT_VOLLEY);
        if (counts && !takes_in(s, p->at[i], p->kind[i], p->speed[i], i, goes_on)) return;
        goes_on = counts;
    }
}

void choose_side(Stretches s[2], const Places p[2], const SideRule *k, const SideNow *n)
{
    if (!s[0].is_known || !s[1].is_known) return;
    if (n->in_rush) {
        s[0].is_known = s[0].least < s[1].least;
        s[1].is_known = !s[0].is_known;
    }
    if (n->near_net) return;
    if (k->by_way) { // where the player is running, seen from the ball's way
        const Spot way = spot_sub(n->soon, n->place);
        const float off = within_half_turn(atan2f(way.z, way.x) - heading_to(n->end, n->bounce));
        const bool stands = spot_dot(way, way) < 900.0f, crosses = fabsf(off) >= 0.5f && fabsf(off) <= 2.6f;
        s[0].is_known = !stands && crosses ? off < 0.0f : spot_dot(way, spot_sub(n->soon, n->end)) > 0.0f;
        s[1].is_known = !s[0].is_known;
    } else if (k->by_worth) { // the forehand, unless the backhand is much less running
        const int fore = p[0].is_forehand ? 0 : 1;
        const bool other = s[!fore].least < line_value(&k->worth, s[fore].least);
        for (int i = 0; i < 2; ++i) s[i].is_known = p[i].is_forehand != other;
    }
}

// ---- what a place is worth ----

static Judged judged(const Places *p, int i, float suits, const JudgeNow *n, float least, float speed)
{
    return (Judged){ .at = p->at[i],
        .height = n->way[i].at.y,
        .suits = suits,
        .highest = n->highest,
        .least = least,
        .speed = speed,
        .is_out = speed > 50.0f };
}

// To a person who is choosy all places that are easy enough are as good as the easiest.
static float choosy(const JudgeNow *n, float speed, float least)
{
    if (!n->is_human || !n->is_choosy) return speed;
    return speed < least + line_value(&n->as_good, least) ? least : NEVER;
}

void judge(Judged *out, const Stretches s[2], int side, const Places *p, const float *suits, const JudgeNow *n)
{
    const float least = at_most(s[0].least, s[1].least);
    int behind = -1; // who runs already does not go far past the first place behind them
    for (int i = next_place(&s[side], -1); i >= 0; i = next_place(&s[side], i)) {
        const bool volley = p->kind[i] == AT_VOLLEY;
        float speed = p->speed[i];
        // What was going to be a volley stays one, and what was not does not become one.
        if (n->stays_volley ? !volley : n->stays_ground && volley)
            speed = NEVER;
        else if (!volley)
            speed = choosy(n, speed, least);
        if (n->hurries && behind == -1 && p->at[i].x < n->place.x) behind = i;
        out[i] = judged(p, i, suits[i], n, least, speed);
        out[i].is_out |= behind != -1 && spot_apart(p->at[behind], p->at[i]) > n->far;
    }
}

void judge_kind(Judged *out, const Stretches s[2], int side, const Places *p, const float *suits, const JudgeNow *n)
{
    const float least = n->volleys ? at_most(s[0].least_volley, s[1].least_volley)
                                   : at_most(s[0].least_ground, s[1].least_ground);
    for (int i = next_place(&s[side], -1); i >= 0; i = next_place(&s[side], i)) {
        const bool fits = p->kind[i] == (n->volleys ? AT_VOLLEY : AT_BASELINE);
        out[i] = judged(p, i, suits[i], n, least, choosy(n, fits ? p->speed[i] : NEVER, least));
    }
}

// ---- the choice ----

PlaceChoice best_place(const Stretches s[2], const Places p[2], const float *const worth[2], PlacesOf what)
{
    PlaceChoice best = { -1, false };
    float most = -1.0f;
    for (int side = 0; side < 2; ++side)
        for (int i = next_place(&s[side], -1); i >= 0; i = next_place(&s[side], i)) {
            const bool is_volley = p[side].kind[i] == AT_VOLLEY;
            if ((what == ONLY_VOLLEYS && !is_volley) || (what == ONLY_STROKES && is_volley)) continue;
            if (worth[side][i] <= most) continue;
            most = worth[side][i];
            best = (PlaceChoice){ i, side == 0 };
        }
    return best;
}

int last_volley(const Stretches s[2], const Places p[2])
{
    int last = -1;
    for (int side = 0; side < 2; ++side)
        for (int i = next_place(&s[side], -1); i >= 0; i = next_place(&s[side], i))
            if (p[side].kind[i] == AT_VOLLEY && i > last) last = i;
    return last;
}

bool ends_at_baseline(const Stretches s[2], const Places p[2])
{
    bool before = false, ends = false;
    for (int side = 0; side < 2; ++side)
        if (s[side].is_known && s[side].count) { // the second side has the last word
            before = p[side].kind[first_place(&s[side])] != AT_BASELINE;
            ends = p[side].kind[last_place(&s[side])] == AT_BASELINE;
        }
    return before && ends;
}

Range all_stretches(const Stretches s[2])
{
    Range all = { -1, -1 };
    for (int side = 0; side < 2; ++side) {
        if (!s[side].is_known || !s[side].count) continue;
        const int first = first_place(&s[side]), last = last_place(&s[side]);
        const bool is_empty = all.first == -1 && all.last == -1;
        if (is_empty || first < all.first) all.first = first;
        if (is_empty || last > all.last) all.last = last;
    }
    return all;
}

static int stretch_of(const Stretches *s, int place) // -1: in none
{
    for (int w = 0; s->is_known && w < s->count; ++w)
        if (s->of[w].first <= place && place <= s->of[w].last) return w;
    return -1;
}

// What was chosen stays, unless something else is best: on the other side, in the same stretch, or when it can no longer be had.
bool choose_anew(PlaceChoice *c, PlaceChoice best, const Stretches s[2])
{
    if (best.place == -1) return false;
    const Stretches *side = &s[!best.on_first_side];
    const int was = stretch_of(side, c->place);
    if (best.on_first_side == c->on_first_side && was != -1 && was != stretch_of(side, best.place)) return false;
    *c = best;
    return true;
}

float nearest_volley(const Places *p, Spot place)
{
    float nearest = FLT_MAX;
    for (int i = 0; i < p->count; ++i)
        if (p->kind[i] == AT_VOLLEY) {
            const Spot d = spot_sub(place, p->at[i]);
            nearest = at_most(nearest, spot_dot(d, d));
        }
    return nearest;
}

// ---- where the ball can be met ----

float side_of(bool is_left_handed, const float of[2], bool on_first_side)
{
    const bool forehand = on_first_side != is_left_handed;
    return is_left_handed ? -of[!forehand] : of[!forehand];
}

// What can be played at this height. Between a high volley or stroke and a smash there is a gap that nobody plays.
static int kind_at(const Heights *h, float height, bool volley)
{
    if (height < h->low[volley]) return volley ? AT_VOLLEY : AT_BASELINE;
    return h->low_smash[volley] < height && height < h->high_smash[volley] ? AT_SMASH : AT_NOTHING;
}

void lay_places(Places p[2], const PlaceRoom room[2], const PlaceRule *k, const WholeWay *ball, bool is_far, bool is_left_handed)
{
    const float NET = 150.0f;

    enum { BOUNCES = 2 }; // nearer than NET to the net nobody plays the ball

    bool goes_on[2] = { true, true };
    const int half_volleys = (int)line_value(&k->half_volley, ball->count ? ball->at[ball->bounce].at.x : 0.0f);
    for (int s = 0; s < 2; ++s)
        p[s] = (Places){ .first = p[s].first,
            .last = p[s].last,
            .is_forehand = !s != is_left_handed,
            .at = room[s].at,
            .speed = room[s].speed,
            .kind = room[s].kind };
    for (int i = 0; i < ball->count && (goes_on[0] || goes_on[1]); ++i) {
        const Spot at = own_view(ball->at[i].at, is_far);
        const bool volley = ball->at[i].bounces <= BOUNCES && i < ball->bounce + half_volleys && fabsf(at.x) < k->volley_within;
        const int kind = kind_at(&k->heights, at.y, volley);
        const bool over_net = fabsf(at.x) <= NET;
        for (int s = 0; s < 2; ++s) {
            const float beside = side_of(is_left_handed, kind == AT_SMASH ? k->beside_smash : k->beside, !s);
            const Spot stand = { at.x, 0, at.z + beside };
            goes_on[s] = goes_on[s] && fabsf(stand.x) < k->area.x && fabsf(stand.z) < k->area.z;
            if (!goes_on[s]) continue;
            if (!i) p[s].first = stand;
            p[s].last = room[s].at[i] = stand;
            room[s].kind[i] = over_net ? AT_NOTHING : kind;
            p[s].count = i + 1;
        }
    }
}

// ---- how fast ----

// The way still to go, less what a volley is reached for from where the player stands.
static Spot less_the_reach(Spot way, const float reach[2])
{
    const float x = fabsf(way.x), z = fabsf(way.z);
    return (Spot){ at_least(x - reach[0], 0.0f), way.y, at_least(z - reach[1], 0.0f) };
}

static float speed_for(Spot at, Spot way, int kind, int tick, const SpeedRule *k, const SpeedNow *n)
{
    const float THERE_VOLLEY = 10.0f, METRES_A_SECOND = 0.6f, LEAST_TIME = 1.0f;
    const bool volley = kind == AT_VOLLEY;
    const float near = volley ? THERE_VOLLEY : n->hurries ? k->there_hurried : k->there;
    const float ready = volley ? k->ready_volley : n->hurries ? k->ready_hurried : k->ready;
    const float time = (float)(tick - n->tick) - ready - n->held_back;
    if (spot_length(way) < near) return time < LEAST_TIME ? FLT_MAX : 0.0f;
    const Spot turn = spot_sub(way, n->lately->way_average);
    const float lost = table_value(&k->turning, n->lately->speed_average, fabsf(atan2f(turn.z, turn.x)));
    if (time - lost < LEAST_TIME) return NEVER;
    const Spot soon = place_in(n->way, lost);
    return at_least((spot_apart(at, soon) + spot_apart(soon, n->place) - near) / (time - lost) * METRES_A_SECOND, 0.0f);
}

float needed_speeds(float *speed, const Places *p, bool is_first, const SpeedRule *k, const SpeedNow *n)
{
    const float BEHIND = 150.0f;
    bool reaches = true;
    int last_volley = -1;
    float least = FLT_MAX;
    if (n->count) { // the player stands on this side of the ball's way
        const Spot from = n->ball[n->bounce].at, way = spot_sub(n->ball[n->count - 1].at, from), to = spot_sub(from, n->place);
        reaches = is_first == (to.x * way.z < way.x * to.z);
    }
    for (int i = 0; i < p->count; ++i) {
        const int kind = p->kind[i];
        const Spot way = spot_sub(p->at[i], n->place);
        if (kind == AT_VOLLEY) last_volley = i;
        if (kind == AT_NOTHING || (kind == AT_VOLLEY && way.x < -BEHIND))
            speed[i] = NEVER;
        else
            speed[i] = speed_for(
                p->at[i], kind == AT_VOLLEY && reaches ? less_the_reach(way, k->reach) : way, kind, n->ball[i].tick, k, n);
        least = at_most(least, speed[i]);
    }
    // The volleys shortly before the last one cost no more than that one: the player can wait for it.
    const int waits = (int)line_value(&k->waits, fabsf(beside_line(own_view(n->place, n->is_far), &n->line)));
    for (int i = last_volley - 1; i >= 0 && i >= last_volley - waits && p->kind[i] == AT_VOLLEY; --i)
        speed[i] = at_most(speed[i], speed[last_volley]);
    return least;
}

void find_way_around(Places p[2], Spot soon, float too_far)
{
    float off[2];
    bool around[2];
    for (int s = 0; s < 2; ++s) {
        const Spot first = p[s].first, way = spot_sub(p[s].last, first);
        off[s] = spot_dot(spot_unit((Spot){ -way.z, 0, way.x }), spot_sub(soon, first));
        around[s] = s ? off[s] < -too_far : off[s] > too_far;
    }
    if (around[0] && around[1]) {
        const bool first = fabsf(off[0]) >= fabsf(off[1]);
        around[0] = first;
        around[1] = !first;
    }
    p[0].is_around = around[0];
    p[1].is_around = around[1];
}
