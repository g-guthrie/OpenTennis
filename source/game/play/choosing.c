// The places on the ball's way where he can meet it, what each is worth to him, and which one he takes.
#include "player_parts.h"
#include "../rules/computer.h"

// What the others and the rules want to know of the places.
void tells_places(Competitor *p)
{
    State *s = &p->s;
    s->side.ball_is_low = s->side.is_low;
    for (int i = 0; i < 2; ++i) s->side.needs[i] = p->move.found[i].least;
}

// ---- the places ----

static void work_out_places(Competitor *p)
{
    const SpeedNow n = { p->s.place, p->is_far, p->s.run.hurries, p->court->tick, &p->lately, &p->coming, held_back(p),
        p->move.coming, p->path.count, p->path.bounce, p->path.line };
    for (int i = 0; i < 2; ++i)
        p->move.places_least[i] = needed_speeds(p->move.store[i].speed, &p->move.places[i], i == 0, &p->k->move.speed, &n);
    find_way_around(p->move.places, in_ticks(p, 25), p->k->move.too_far_round);
    p->move.places_are_old = false;
}

void refreshes_places(Competitor *p)
{
    if (p->move.places_are_old) work_out_places(p);
}

void lays_out_places(Competitor *p)
{
    PlaceRule k = p->k->move.place;
    PlaceRoom room[2];
    for (int i = 0; i < 2; ++i) {
        k.beside[i] = p->k->move.beside[i][p->build];
        k.beside_smash[i] = p->k->move.beside_smash[i][p->build];
        room[i] = (PlaceRoom){ p->move.store[i].at, p->move.store[i].speed, p->move.store[i].kind };
    }
    const WholeWay ball = { p->move.coming, p->path.count, p->path.bounce };
    lay_places(p->move.places, room, &k, &ball, p->is_far, p->is->is_left);
    work_out_places(p);
}

static void tell_stretches(Competitor *p) // to the runner, who looks at the last one of each side
{
    for (int i = 0; i < 2; ++i) {
        const Stretches *f = &p->move.found[i];
        p->s.side.known[i] = f->is_known;
        p->s.side.least[i] = f->least;
        if (f->count) p->s.side.last[i] = (Range){ f->of[f->count - 1].first, f->of[f->count - 1].last };
    }
}

static void find_both(Competitor *p, RunRuleName rule, const RunRule *limits)
{
    const BallPath *b = &p->path;
    const Spot bounce = b->count ? p->move.view[b->bounce].at : (Spot){ 0 },
               end = b->count ? p->move.view[b->count - 1].at : (Spot){ 0 };
    const RunNow n = { p->s.place, bounce, b->count != 0, p->is_human, p->s.press.comes_in, fabsf(mover_beside_ball(p)) > 200.0f,
        rule == RULE_STEPS, p->s.side.is_set, p->s.side.is_forehand };
    for (int i = 0; i < 2; ++i) {
        p->move.found[i].of = p->move.store[i].stretch;
        p->move.found[i].room = MOST_STRETCHES - 1;
        find_stretches(&p->move.found[i], &p->move.places[i], limits, &n);
    }
    const SideNow side = { rule == RULE_RUSH, is_nearer_net(p->s.place, p->s.run.volleys_to), p->s.place, in_ticks(p, 20), bounce,
        end };
    choose_side(p->move.found, p->move.places, &p->k->move.side, &side);
    tell_stretches(p);
    if (!p->is_human || !(p->move.found[0].is_known || p->move.found[1].is_known)) return;
    const Spot along = p->line.way;
    const StickNow stick = { p->s.place, { own_heading(p, p->s.pad.way.heading), p->s.pad.way.strength },
        within_half_turn(own_heading(p, atan2f(along.z, along.x) + HALF_TURN)) };
    float *suits[2] = { p->move.store[0].suits, p->move.store[1].suits };
    read_stick(suits, p->move.found, p->move.places, &p->k->move.stick, &stick);
    tell_stretches(p);
}

static JudgesPlace judged_by(const Competitor *p, bool is_volley)
{
    if (!p->is_human) return is_volley ? rule_computer_judges_volley : rule_computer_judges_ground;
    if (is_volley) return rule_judge_volley;
    return p->s.run.prefers_jog ? rule_judge_place_jogging : rule_judge_place;
}

static void judge_all(Competitor *p, bool by_kind, bool flag, bool is_choosy)
{
    static const float nothing[LONGEST_PATH];
    if (!p->path.count) return;
    const JudgeNow n = { p->move.view, p->path.bounce, p->path.highest, p->s.place, p->is_human, is_choosy,
        flag && p->s.meets.is_volley, flag && !p->s.meets.is_volley, flag, p->s.run.hurries, p->k->move.far, p->k->move.as_good };
    tells_places(p);
    for (int i = 0; i < 2; ++i) {
        PlaceStore *store = &p->move.store[i];
        if (!p->move.found[i].is_known) continue;
        const float *suits = p->is_human ? store->suits : nothing;
        if (by_kind)
            judge_kind(store->judged, p->move.found, i, &p->move.places[i], suits, &n);
        else
            judge(store->judged, p->move.found, i, &p->move.places[i], suits, &n);
        for (int k = 0; k < p->move.found[i].count; ++k)
            for (int j = store->stretch[k].first; j <= store->stretch[k].last; ++j) {
                const Judged *q = &store->judged[j];
                store->worth[j] = q->is_out ? -1.0f : judged_by(p, store->kind[j] == AT_VOLLEY)(q);
            }
    }
}

static void judges_within(Competitor *p, RunRuleName rule, float most, bool is_choosy, bool as_now) // most: speed
{
    RunRule limits = p->k->move.run[rule];
    limits.most = most;
    find_both(p, rule, &limits);
    judge_all(p, false, as_now, is_choosy);
}

static float usual_most(const Competitor *p, RunRuleName rule) { return p->k->move.run[rule].most; }

void judges_places(Competitor *p, RunRuleName rule, bool as_now)
{
    judges_within(p, rule, usual_most(p, rule), p->k->move.is_choosy, as_now);
}

void judges_rush(Competitor *p)
{
    judges_within(
        p, RULE_RUSH, p->is_human ? usual_most(p, RULE_RUSH) : p->brain.style->reacts_after, p->k->move.is_choosy, false);
}

void judges_places_of_kind(Competitor *p, bool volleys) { judge_all(p, true, volleys, p->k->move.is_choosy); }

PlaceChoice best_of_places(Competitor *p, PlacesOf what)
{
    const float *worth[2] = { p->move.store[0].worth, p->move.store[1].worth };
    return best_place(p->move.found, p->move.places, worth, what);
}

bool chooses_place(Competitor *p, RunRuleName rule)
{
    State *r = &p->s;
    PlaceChoice c = { r->run.place, r->side.on_first };
    judges_places(p, rule, r->run.place != -1);
    const PlaceChoice b = best_of_places(p, ANY_PLACE);
    bool is_new = false;
    if (b.place == -1) {
        judges_places(p, RULE_RUSH, false);
        r->run.last_place = best_of_places(p, ANY_PLACE).place;
    } else if ((is_new = choose_anew(&c, b, p->move.found))) {
        r->run.place = c.place;
        r->side.on_first = c.on_first_side;
        r->run.rule = rule;
    }
    if (is_new && !r->run.was_told) {
        r->run.was_told = true;
        const Spot to = spot_sub(p->s.place, mover_goal(p));
        const float dice = random_between(&p->court->dice, 0.0f, 1.0f);
        tells_places(p);
        const float is_tired = rule_tired_run(&p->among, sqrtf(to.z * to.z + to.x * to.x), dice);
        r->meets.looks_good = (int)look_of_two(is_tired);
        r->meets.looks_begun = (int)look_of_three(is_tired);
    }
    return is_new;
}

Spot place_of_last_volley(Competitor *p)
{
    const int i = last_volley(p->move.found, p->move.places);
    return i < 0 ? (Spot){ 0 } : p->path.at[i].at;
}

static bool gives_up_within(Competitor *p, RunRuleName rule, float most)
{
    judges_within(p, rule, most, false, false);
    if (!ends_at_baseline(p->move.found, p->move.places)) return false;
    p->s.run.rule = rule;
    return true;
}

bool gives_up_volley(Competitor *p, RunRuleName rule) { return gives_up_within(p, rule, usual_most(p, rule)); }

bool gives_up_far_volley(Competitor *p)
{
    const float QUICK_STEPS = 6.0f;
    return is_far_from_volley(p->move.places, p->s.place) && gives_up_within(p, RULE_STEPS, QUICK_STEPS);
}

bool lets_ball_through(Competitor *p)
{
    State *s = &p->s;
    if (!lets_it_through(s->pad.way, p->is_human, p->is_far, meeting(p)->is, ticks_to_ball(p))) return false;
    const bool was_set = s->side.is_set, around[2] = { p->move.places[0].is_around, p->move.places[1].is_around };
    s->side.is_set = p->move.places[0].is_around = p->move.places[1].is_around = false;
    judges_places(p, RULE_RUSH, false);
    const PlaceChoice b = best_of_places(p, ONLY_STROKES);
    if (b.place != -1) {
        s->run.rule = RULE_RUSH;
        s->run.place = b.place;
        s->side.on_first = b.on_first_side;
        s->meets.is_smash = false;
        s->run.chosen_from = s->place;
    } else {
        s->side.is_set = was_set;
        p->move.places[0].is_around = around[0];
        p->move.places[1].is_around = around[1];
    }
    return b.place != -1;
}

bool goes_round_ball(Competitor *p)
{
    const State *s = &p->s;
    if (!s->meets.shows) return false;
    return runs_round(p->is_human, s->pad.way, p->is_far, p->move.places[1].is_around) && chooses_place(p, RULE_ROUND);
}
