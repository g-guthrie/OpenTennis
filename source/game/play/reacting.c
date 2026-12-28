// How a player takes the end of a point: what of it lifts or annoys him, and from that how strongly his body shows it.
#include "player_parts.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static bool gave_it_away(const Court *c) { return c->why == ENDS_FAULT || c->why == ENDS_IN_NET; }

static Intensity mood_of_winner(Competitor *p)
{
    const Court *c = p->court;
    const CourtScore *score = &c->book.now;
    if (score->is_over) {
        const int games = score->first_set[1] - score->first_set[0];
        const bool was_close = score->most_sets > 1 ? score->sets[0] + score->sets[1] == score->most_sets
                                                    : score->most_sets == 1 && abs(games) <= 2;
        return was_close ? INTENSITY_HIGH : INTENSITY_MEDIUM;
    }
    if (rule_react_joy(&p->among) || c->weight == 3) return INTENSITY_HIGH;
    return rule_react_content(&p->among) || c->weight >= 2 ? INTENSITY_MEDIUM : INTENSITY_LOW;
}

static Intensity mood_of_loser(Competitor *p)
{
    const Court *c = p->court;
    const CourtScore *score = &c->book.now;
    const bool is_first_set = score->sets[0] + score->sets[1] - score->is_over == 0;
    const int *count = is_first_set ? score->points : score->sets;
    const bool is_behind = count[p->who] < count[!p->who];
    const bool off_frame = (unsigned)c->why == (unsigned)WOOD_UP;
    if (rule_react_rage(&p->among) && c->weight == 3 && is_behind && (gave_it_away(c) || off_frame)) return INTENSITY_HIGH;
    return rule_react_annoyed(&p->among) && c->weight >= 2 && (is_behind || c->was_careless) ? INTENSITY_MEDIUM : INTENSITY_LOW;
}

// How strongly he shows it is drawn, by his temper.
static void draws_intensity(Reaction *r, const Temper *temper, Random *dice)
{
    const Taste *t = r->mood == INTENSITY_HIGH ? &temper->high : r->mood == INTENSITY_MEDIUM ? &temper->medium : &temper->low;
    const float x = random_between(dice, 0.0f, 1.0f);
    r->last = INTENSITY_LOW;
    if (x < t->low) {
        r->shown = INTENSITY_LOW;
        r->other = INTENSITY_MEDIUM;
    } else if (x < t->medium + t->low) {
        r->shown = INTENSITY_MEDIUM;
        r->other = INTENSITY_LOW;
    } else {
        r->shown = INTENSITY_HIGH;
        r->other = INTENSITY_MEDIUM;
    }
}

// The ball's line and the one across the court through him: on which side of him they meet.
static bool passes_on_the_right(const Competitor *p)
{
    const Arc *ball = &p->court->ball.arc;
    const Spot me = p->s.place, from = own_view(ball->from, p->is_far), to = own_view(ball->to, p->is_far),
               way = spot_unit((Spot){ to.x - from.x, 0, to.z - from.z });
    const float off = way.x == 0.0f ? 0.0f : ((from.z - me.z) * way.x - way.z * (from.x - me.x)) * (1.0f / way.x);
    return (me.z + off < me.z) != p->is->is_left;
}

static int where_it_passes(const Forecast *w, float x)
{
    const bool falls = w->moment[w->count - 1].at.x < w->moment[0].at.x;
    for (int i = 0; i < w->count; ++i)
        if (falls ? w->moment[i].at.x < x : x < w->moment[i].at.x) return i;
    return w->count - 1;
}

static bool could_reach(const Competitor *p) // it comes low enough, and soon
{
    const Forecast *way = &p->court->way;
    float in = (float)p->s.swing.ticks_to_ball;
    if (way->count) {
        const int i = where_it_passes(way, own_view(p->s.place, p->is_far).x);
        if (way->moment[i].at.y >= 200.0f) return false;
        in = (float)(way->moment[i].tick - p->court->tick);
    }
    return p->s.place.x > -800.0f && in > 15.0f && in < 40.0f;
}

static void waits_beside_ball(Reaction *r, bool could_reach, float beside)
{
    r->idle = IDLE_AT_BASELINE;
    r->volley_idle = 0;
    if (could_reach && (beside < 250.0f || beside > 300.0f)) {
        r->idle = IDLE_AT_NET;
        r->volley_idle = beside < 250.0f ? IDLE_BESIDE : IDLE_FAR_BESIDE;
    }
}

static void gestures(Competitor *p, Reaction *r, bool is_early)
{
    Court *c = p->court;
    bool *const is = r->gesture;
    const bool won = c->winner == p->who, lost = !won, in_net = c->told_mode == BALL_NET, right = passes_on_the_right(p),
               serves = c->server == p->who, on_serve = c->serve_under_way, receives = p->acts.users[MIND_RECEIVES] > 0;
    if (serves && on_serve && is_early) {
        is[SWITCH_SERVED_AT_ONCE] = true;
        r->shown = r->other = r->last = INTENSITY_LOW;
    }
    if (!serves && on_serve && !in_net && c->winner >= 0 && lost)
        is[(right ? SWITCH_ACED_RIGHT : SWITCH_ACED_LEFT) + (c->to_left_court != p->is->is_left)] = true;
    const bool reach = could_reach(p), near = spot_apart(own_view(p->s.place, p->is_far), c->ball.at) < 500.0f;
    if (!in_net && (near || reach) && lost && receives) is[right ? SWITCH_GIVES_UP_RIGHT : SWITCH_GIVES_UP_LEFT] = true;
    waits_beside_ball(r, reach, fabsf(p->s.swing.ticks_abreast));
    if (c->last_hitter == p->who) {
        if (lost && p->s.shot.type == (unsigned)WOOD_UP) is[SWITCH_WOOD_UP] = random_below(&c->dice, 100) < 50;
        if (won && !is[SWITCH_SERVED_AT_ONCE] && c->ball.mode == BALL_LET_IN) is[SWITCH_APOLOGIZES] = true;
    } else if (r->mood != INTENSITY_HIGH && c->thrill > 0.8f)
        is[SWITCH_APPLAUDS] = random_below(&c->dice, 100) < 20;
    if (receives && c->told_mode == BALL_IN && p->s.run.gave_up) is[SWITCH_GOES_ON] = true;
    if (r->mood != INTENSITY_HIGH && p->s.tired.vigor < 0.2f) is[SWITCH_TIRED] = random_below(&c->dice, 100) < 10;
}

static bool wins_match(const Competitor *p)
{
    const Court *c = p->court;
    const CourtScore *score = &c->book.now;
    const bool returner_won = c->winner >= 0 && c->winner != c->server;
    // Before the serve is returned a returner can win only by a double fault, and a let wins nothing.
    const bool counts = !c->serve_under_way || (returner_won ? c->second_serve : c->why != ENDS_LET);
    return c->winner == p->who && (score->is_over || (counts && !c->has_counted && would_win_match(score, p->who)));
}

void player_reacts(Competitor *p, bool is_early)
{
    Court *c = p->court;
    State *s = &p->s;
    const bool won = c->winner == p->who, on_serve = c->serve_under_way,
               was_double_fault = c->has_counted && on_serve && c->second_serve && gave_it_away(c);
    s->end.double_faulted = on_serve && gave_it_away(c) && c->second_serve;
    s->end.by_miss = c->why == ENDS_MISS;
    s->end.was_careless = c->was_careless;
    s->end.is_critical = c->book.is_critical;
    s->end.thrill = c->thrill;
    s->end.points_played = (float)c->book.points_played;

    Reaction r = { .seems_won = won };
    r.mood = won ? mood_of_winner(p) : mood_of_loser(p);
    draws_intensity(&r, &p->k->temper[p->is->temper], &c->dice);
    if (on_serve && !was_double_fault && !c->book.now.second_serve) r.shown = r.other = INTENSITY_LOW;
    gestures(p, &r, is_early);
    r.wins_match = wins_match(p);
    if (r.wins_match) memset(r.gesture, 0, sizeof r.gesture);
    if (c->winner < 0 || c->why == ENDS_LET) {
        r.seems_won = true;
        r.shown = INTENSITY_LOW;
    }
    p->reaction = r;
    p->has_reacted = true;
}
