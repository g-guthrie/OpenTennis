// A player's form: how tired he is, how lively that leaves him, and how the match goes for him.
#include "player_parts.h"

// ---- what tires him ----

static Exertion exertion(const Competitor *p)
{
    const State *s = &p->s;
    const bool is_lab = p->court->lab.is_on;
    const float *rule = p->court->lab.rule;
    return (Exertion){ s->place, place_in(&p->coming, 10.0f), place_in(&p->coming, 20.0f),
        live_effort(p->body, live_shows(p->body).number), s->meets.goes_round, p->acts.users[MIND_WAITS] > 0, is_lab ? rule[RUN_TIRES] / 100 : 1,
        is_lab ? rule[STROKES_TIRE] / 100 : 1, is_lab ? rule[RESTS] / 100 : 1 };
}

void form_is_fresh(Competitor *p, const CourtScore *score) // before a match
{
    p->s.tired = p->rested = fresh_player(p->plays_as->stamina, match_length(score->games_to_win, score->most_sets));
    p->habit = (Habit){ .to_the_ball = 5.0f, .back = 5.0f };
}

void form_tires(Competitor *p) // every tick of a rally
{
    const Court *c = p->court;
    if (c->tick == 0 || c->serve_hit_at == TICK_UNKNOWN || c->serve_hit_at < 0) return;
    const Exertion e = exertion(p);
    wear_out(&p->s.tired, &e);
    p->s.legs = rule_liveliness(&p->among, p->s.tired.vigor);
}

// How fast he is shows at once; the rest comes with the next point.
static void rests(Competitor *p, BookChange what)
{
    player_looks_ahead(p);
    const Exertion e = exertion(p);
    p->has_rested = true;
    if (what == NOT_COUNTED) {
        p->rested = same_again(&p->s.tired);
        return;
    }
    const Rest rest = what == SET_OVER ? REST_SET : what == GAME_OVER ? REST_GAME : REST_POINT;
    p->rested = rested(&p->s.tired, p->plays_as->stamina, rest, &e);
    p->s.legs = rule_liveliness(&p->among, p->rested.vigor);
}

// ---- how the match goes ----

void form_begins_point(Competitor *p)
{
    const Book *b = &p->court->book;
    State *s = &p->s;
    s->match.is_game_point = b->chances[p->who] > 0;
    s->match.on_a_run = b->in_a_row[p->who] >= 4;
    s->match.hits = 0;
    s->match.slices = s->match.topspins = 0;
    s->tired = p->rested;
    p->has_rested = false;
}

static bool is_powerful(uint32_t shot)
{
    static const uint32_t STRONG[] = { NAME_FLAT_POWERFUL, NAME_SLICE_POWERFUL, NAME_TOP_SPIN_POWERFUL, NAME_SERVE_ADVANCED_FLAT,
        NAME_SERVE_ADVANCED_SLICE, NAME_SERVE_ADVANCED_TOP_SPIN, NAME_SERVE_SLICE_POWERFUL, NAME_SERVE_FLAT_POWERFUL,
        NAME_IS1Y0 };
    for (size_t i = 0; i < sizeof STRONG / sizeof *STRONG; ++i)
        if (STRONG[i] == shot) return true;
    return false;
}

void form_counts_shot(Competitor *p)
{
    State *s = &p->s;
    if (is_powerful(s->shot.type)) s->tired.struck_hard += p->court->plan.power * lab_tires(p);
    ++s->match.hits;
    if (p->court->serve_under_way || s->meets.is_volley) return;
    if (s->press.shot.kind == SLICE) s->match.slices += 1.0f;
    if (s->press.shot.kind == TOPSPIN) s->match.topspins += 1.0f;
}

void form_counts_serve(Competitor *p) // it has left the racket
{
    if (p->s.press.held > 0.999f) p->s.match.full_serves += 1.0f;
}

void form_counts_point(Competitor *p, BookChange what)
{
    const Book *b = &p->court->book;
    State *s = &p->s;
    rests(p, what);
    if (what >= GAME_OVER && !b->now.is_over) s->match.points_in_game = 0;
    if (what != NOT_COUNTED) {
        s->match.full_serves = 0;
        if (b->leads >= 0) s->match.leads = b->leads == p->who;
    }
    s->match.points_in_game += 1.0f;
    s->match.hits = 0;
}
