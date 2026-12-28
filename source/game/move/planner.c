#include "planner.h"
#include "places.h"

int place_abreast(const Coming *way, int count, float x)
{
    const bool falls = way[count - 1].at.x < way[0].at.x;
    for (int i = 0; i < count - 1; ++i)
        if (falls ? way[i].at.x < x : x < way[i].at.x) return i;
    return -1;
}

Spot place_in(const ComingWay *way, float ticks) { return ticks > 0.0f ? spot_add(way->now, way_at(way, ticks)) : way->now; }

bool is_nearer_net(Spot own, float x) { return fabsf(own.x) < fabsf(x); }

bool runs_back(Spot goal, Spot place) { return fabsf(atan2f(goal.z - place.z, goal.x - place.x)) > 2.2f; }

bool is_too_late(int ticks_to_place, bool passes, int ticks_abreast, int limit)
{
    return ticks_to_place < limit || (passes && ticks_abreast < limit);
}

float passes_beside(const Ray *line, Spot own, bool is_far)
{
    const Ray across = { own, { 0, 0, 1 } };
    Spot at;
    float a, b;
    rays_cross(line, &across, &at, &a, &b);
    return is_far ? -(at.z - own.z) : at.z - own.z;
}

// Who runs away from the goal turns round from where that takes them.
static Spot turns_from(Spot goal, Spot place, Spot soon, bool is_settled)
{
    const Spot now = spot_sub(goal, place), then = spot_sub(goal, soon);
    return !is_settled && spot_dot(now, now) + 50.0f < spot_dot(then, then) ? soon : place;
}

Push push_ahead(Spot goal, Spot place, Spot soon, bool is_settled)
{
    return push_to(goal, turns_from(goal, place, soon, is_settled));
}

Arrival arrives(Spot goal, Spot place, Spot ball, Spot ends, int ticks_to_ball)
{
    const Spot flat = { goal.x, 0, goal.z }, to_ball = spot_unit(spot_sub(spot_flat(ball), flat)), left = spot_sub(ends, flat);
    const float along = spot_dot(left, to_ball), across = spot_dot(left, spot_unit((Spot){ -to_ball.z, 0, to_ball.x }));
    if (fabsf(across) >= 40.0f) return UNDER_WAY;
    const bool runs_away = spot_dot(spot_sub(goal, spot_flat(ball)), spot_sub(ends, place)) >
        0.0f; // from the ball: then only what is past the place
    if (runs_away ? along <= -30.0f || along >= 0.0f : along <= -20.0f || along >= 30.0f) return UNDER_WAY;
    return ticks_to_ball > 10 ? THERE : THERE_TOO_LATE;
}

Arrival closes_in(Closing *c, const Nearing *n)
{
    if (spot_dot(spot_sub(n->soon, n->place), spot_sub(n->goal, n->place)) <= 0.0f) return UNDER_WAY; // not on the way there
    const Spot from = { n->place.x, 0, n->place.z }, way = spot_unit(spot_sub(spot_flat(n->soon), from));
    const float left = spot_dot(spot_sub(n->goal, from), way);
    c->is_near = c->is_near || left < 250.0f || n->ticks_to_ball < n->near_ticks;
    if (!c->is_near && c->may_stray) {
        const Spot d = spot_sub(n->place, c->chosen_from);
        c->is_near = spot_dot(d, d) > 75000.0f;
    }
    if (left >= 250.0f || left - spot_dot(spot_sub(n->ends, from), way) >= 80.0f) return UNDER_WAY;
    return n->ticks_to_ball > n->early_ticks ? THERE : n->ticks_to_ball < n->early_ticks - 20 ? THERE_TOO_LATE : UNDER_WAY;
}

bool lets_it_go_out(Spot place, bool far_out, float inside) { return place.x < -800.0f && (far_out || inside < 50.0f); }

bool is_past_reach(Spot place, const BallLine *ball, float ticks_to_ball)
{
    const Spot from = { ball->from.x, 0, ball->from.z };
    const Ray line = { from, spot_unit(spot_sub(spot_flat(ball->to), from)) }, across = { { place.x, 0, place.z }, { 0, 0, 1 } };
    Spot at;
    float along, beside = 0;
    rays_cross(&line, &across, &at, &along, &beside);
    return fabsf(place.x) < 810.0f && (fabsf(beside) > 400.0f || ticks_to_ball > 40.0f);
}

bool runs_round(bool is_human, Push stick, bool is_far, bool second_is_around)
{
    if (!is_human) return true;
    const float own = turned_round(stick.heading, is_far);
    return stick.strength > 0.2f && fabsf(within_half_turn(own - (second_is_around ? 4.712389f : QUARTER_TURN))) < 0.87266463f;
}

// ---- which place, and how to get there ----

static bool same_kind(const Near *n, int i, int chosen) { return n->kind[i] == n->kind[chosen] || n->kind[i] == AT_NOTHING; }

static float way_from(Spot goal, Spot from) { return -atan2f(goal.z - from.z, goal.x - from.x); }

// How far the way is turned from straight ahead, to either side: about sideways, slanting back, or straight back.
static bool is_sideways(float way) { return fabsf(way) > 1.18f && fabsf(way) < 1.95f; }

static bool is_slanting_back(float way) { return fabsf(way) > 1.96f && fabsf(way) < 2.75f; }

static bool is_straight_back(float way) { return fabsf(way) >= 2.75f; }

int earlier_place(const Near *n, int chosen, float way, Spot from)
{
    for (int i = chosen - 1; is_slanting_back(way) && i > n->first && same_kind(n, i, chosen); --i)
        if (is_sideways(way_from(n->at[i], from))) return i;
    return chosen;
}

int earlier_place_ahead(const Near *n, int chosen, float way, Spot place, Spot soon, bool is_settled)
{
    const bool straight = is_straight_back(way);
    if (!straight && !is_slanting_back(way)) return chosen;
    for (int i = chosen - 1; i > n->first && same_kind(n, i, chosen); --i) {
        const float w = way_from(n->at[i], turns_from(n->at[i], place, soon, is_settled));
        if (straight ? is_slanting_back(w) : is_sideways(w)) return i;
    }
    return chosen;
}

bool means_ball(const Means *m, const MeansNow *n, float heading, float *way)
{
    const Spot a = { n->first.x, 0, n->first.z }, b = { n->last.x, 0, n->last.z }, place = { n->place.x, 0, n->place.z };
    float far = spot_apart(n->place, b);
    if (a.x != b.x || a.z != b.z) {
        far = at_most(spot_apart(n->place, a), far);
        far = at_most(far, sqrtf(apart_from(place, a, b)));
    }
    const float to_first = atan2f(a.z - place.z, a.x - place.x), to_last = atan2f(b.z - place.z, b.x - place.x),
                wide = within_half_turn(to_last - to_first);
    const float more = n->is_wide
        ? table_value(&m->by_side, fabsf(n->side), n->ahead) + table_value(&m->by_distance, far, fabsf(wide) * 57.29578f)
        : 15.0f;
    const float middle = (to_last + to_first) * 0.5f;
    *way = -middle;
    return fabsf(within_half_turn(middle - heading)) < fabsf(wide) * 0.5f + more * DEGREE;
}

static bool runs_so(const RunHow *h, const Dash *d, const Table *turning)
{
    const Spot far = spot_sub(d->goal, d->place);
    return h->from * h->from < spot_dot(far, far) && pace_to(d, turning, &h->pace) >= 0.5f;
}

RunTo how_to_run(const RunHows *h, const RunToNow *n)
{
    const float BACKWARDS = 2.6215f; // radians from straight ahead
    if (n->is_smash) return RUN_SMASH;
    if (n->is_round) return RUN_ROUND;
    if (n->is_volley) return RUN_VOLLEY;
    const Spot d = spot_sub(n->dash.goal, n->dash.place);
    const bool passes_near = n->in_steps && fabsf(n->beside) < 300.0f;
    if (!passes_near) {
        if (runs_back(n->dash.goal, n->dash.place) && d.x < -500.0f) return RUN_FAST;
        if (h->may_run_fast && runs_so(&h->fast, &n->dash, h->turning)) return RUN_FAST;
        if (runs_so(&h->jog, &n->dash, h->turning)) return RUN_JOG;
        if (runs_so(&h->slow, &n->dash, h->turning)) return RUN_SLOW;
    }
    const float near = h->last_steps + 150.0f, way = atan2f(d.z, d.x);
    if (spot_dot(d, d) < near * near) return RUN_STEPS_LAST;
    return fabsf(way) > BACKWARDS ? RUN_STEPS_LAST : RUN_STEPS;
}

// ---- when to begin ----

bool goes_for_ball(const Means *m, const MeansNow *n, Push stick, Push run, float *way)
{
    MeansNow now = *n;
    now.is_wide = true;
    if (stick.strength > 0.2f && means_ball(m, &now, stick.heading, way)) return true;
    now.is_wide = false;
    return run.strength > 1.5f && means_ball(m, &now, run.heading, way);
}

bool must_go_on(const BeginRule *k, const BeginNow *n) { return ball_is_close(&k->goes_on[n->is_late], &n->ball); }

bool begins(const BeginRule *k, const BeginNow *n, bool means)
{
    const bool close = ball_is_close(&k->waits[n->is_late], &n->ball);
    const bool slow = !k->by_speed || n->speed < k->slow[n->is_late];
    return n->wishes || (n->ball.count && (means || !n->is_human || ((n->near_net || slow) && close)));
}

PlantWish plant_wish(const PlantRule *k, Spot place, Spot ball, bool on_first_side, int ball_tick, int now)
{
    const float BESIDE = 100.0f, ticks = (float)ball_tick - (float)now;
    return (PlantWish){ { place.x, place.y, ball.z + (on_first_side ? BESIDE : -BESIDE) }, k->latest + ticks, k->earliest + ticks,
        k->off_x, k->off_z };
}

bool swing_wish(PlantWish *w, const SwingRule *k, const SwingAt *n)
{
    const float AHEAD = 1.75f;
    Spot target = n->stand;
    if (fabsf(target.z - n->ball.z) < fabsf(n->beside)) target.z = n->ball.z + n->beside; // never nearer to the ball than that
    const float x = target.x - n->bounce.x, z = target.z - n->bounce.z;
    if (hypotf(x, z) <= k->from_bounce) return false;
    w->target = target;
    const Spot way = spot_sub(target, n->place);
    const bool ahead = fabsf(atan2f(way.z, way.x)) < AHEAD;
    if (!ahead || k->lowest >= n->ball.y || n->ball.y >= k->highest) return false;
    const float left = (float)n->ball_tick - (float)n->tick;
    w->off_x = k->off_x;
    w->off_z = k->off_z;
    w->latest = left - k->latest[n->hurries];
    w->earliest = left - k->earliest[n->hurries];
    return true;
}
