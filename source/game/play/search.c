// Which swing may start now, of all that would do.
#include "player_parts.h"

enum { ANY_TIME = 3 }; // ticks

static int earlier(int a, int b) { return b == -1 || (a != -1 && a <= b) ? a : b; } // -1: none

static bool has_reacted(const Competitor *p)
{
    const int since_hit = p->court->tick - p->side.hit_at;
    return p->is_human || (p->brain.reacts_after < (float)since_hit && since_hit > 1);
}

static void nothing_reaches(State *s)
{
    enum { SOON = 30 };

    if (s->swing.ball_left < SOON) ++s->swing.ticks_without;
}

static bool suits_him(const Competitor *p, const SwingRow *row)
{
    if (!row->skill) return true;
    const State *s = &p->s;
    const SuitSight sight = { .is_human = p->is_human,
        .goes_to_net = s->press.kept.comes_back,
        .comes_in = s->press.comes_in_now,
        .is_slice = s->press.shot.kind == SLICE,
        .is_drop_shot = s->press.shot.kind == DROP_SHOT,
        .is_inside_out = s->meets.goes_round,
        .is_spectacular = s->swing.may_dive,
        .is_return_fast = s->meets.beside == BESIDE_RETURNER,
        .is_ball_fast = s->meets.beside == BESIDE_ELSE,
        .pace = { p->move.places_least[0], p->move.places_least[1] },
        .x = s->place.x,
        .z = s->place.z,
        .timing = s->timing.at,
        .late = s->timing.swings_at,
        .charge = s->press.held,
        .is_perfect = s->timing.is_perfect,
        .is_planted = s->meets.is_planted,
        .is_good_volley = s->swing.is_good_volley };
    return suits((When)row->skill, &sight, &p->k->swing.suits, has_talent(p, row->talent));
}

// Ticks until a clip of the wanted kind can start, 0: it does, -1: none.
static int tries(Competitor *p, bool latest, int within, bool only_looks)
{
    body_knows(p);
    const int wait = live_tries(p->body, latest, within, only_looks);
    if (wait == 0 && !only_looks) {
        State *s = &p->s;
        meeting(p)->tick = live_contact(p->body);
        meeting(p)->is = p->s.swing.will_hit = true; // the swing is his from here on: the computer does not look again
        s->swing.grade_power = live_swing_word(p->body, SORT_POWER_GRADE);
        s->swing.grade_control = live_swing_word(p->body, SORT_AIM_GRADE);
    }
    return wait;
}

// Ticks until a swing of this kind can start; 0: now, -1: there is none.
static int starts_in(Competitor *p, unsigned kind, bool any, int within)
{
    State *s = &p->s;
    int best = -1;
    s->swing.kind = kind;
    if ((p->court->phase == PHASE_OVER) || s->signal[SIGNAL_POINT_OVER]) return best;
    for (int i = 0; i < p->k->swing.clip_count && best; ++i) {
        s->swing.clip = p->k->swing.clips[i];
        best = earlier(best, tries(p, any, within, false));
    }
    return best;
}

// The same, but none is started.
static int could_start_in(Competitor *p, unsigned kind)
{
    State *s = &p->s;
    int best = -1;
    s->swing.kind = kind;
    for (int i = 0; i < p->k->swing.clip_count; ++i) {
        s->swing.clip = p->k->swing.clips[i];
        const int in = tries(p, true, ANY_TIME, true);
        if (in >= 0 && (best < 0 || in < best)) best = in;
    }
    return best;
}

// Starts the first swing that fits, if there is one.
bool searches_swing(Competitor *p, SwingRows rows)
{
    const float SURE = 0.5f;
    State *s = &p->s;
    const SwingList *list = &p->k->swing.swings[rows][p->swing.stroke];
    const int how = s->meets.goes_round ? 1 : s->run.hurries ? 2 : 0;
    const bool by_itself = rows != ROWS_ASKED;
    bool starts = false, will = false, is_close = false;

    if (!has_reacted(p) || !knows_ball(p)) {
        s->swing.ticks_without = 0;
        nothing_reaches(s);
        return false;
    }
    for (int i = 0; i < list->count && !starts; ++i) {
        const SwingRow *row = &list->row[i];
        if (!suits_him(p, row)) continue;
        const bool is_free = s->swing.came_close || (s->press.is_asked && row->only_unasked) || s->meets.is_planted > SURE,
                   watches = by_itself && !is_free;
        const int within = watches ? p->k->swing.within[how] : ANY_TIME;
        int in = starts_in(p, row->kind, watches, within);
        if (in == -1 && row->or_kind) in = starts_in(p, row->or_kind, watches, within);
        if (watches && in > 0 && in < p->k->swing.close[how]) is_close = true;
        starts = in == 0;
        if (in >= 0) will = true;
    }
    if (is_close) s->swing.came_close = true;
    if (will)
        s->swing.ticks_without = 0;
    else
        nothing_reaches(s);
    return starts;
}

// The kinds of swing the computer waits for at the place it has chosen; the list ends with 0.
static const unsigned *kinds_for_place(const Competitor *p)
{
    static const unsigned VOLLEYS[] = { SWING_VOLLEY, SWING_VOLLEY_REFLEX, SWING_VOLLEY_POWER, 0 },
                          SMASHES[] = { SWING_SMASH, 0 }, NONE[] = { 0 },
                          GROUND[] = { SWING_SLICE, SWING_POWER, SWING_FLAT_TOO_LATE, SWING_FLAT_GOOD_REACH, SWING_FLAT_BAD_REACH,
                              0 };
    const State *s = &p->s;
    if (s->meets.beside == BESIDE_AT_NET) return VOLLEYS;
    if (s->run.place < 0) return NONE;
    switch (p->move.places[!s->side.on_first].kind[s->run.place]) {
    case AT_BASELINE: return GROUND;
    case AT_VOLLEY: return VOLLEYS;
    case AT_SMASH: return SMASHES;
    default: return NONE;
    }
}

// The computer lets go of its button when a swing would start soon enough.
bool computer_lets_go(Competitor *p)
{
    enum { HURRIED = 10, RETURNING = 20 };

    static const unsigned RETURNS[] = { SWING_FLAT_RETURN, SWING_SLICE_RETURN, 0 };
    State *s = &p->s;
    if (knows_ball(p) && has_reacted(p) && starts_in(p, SWING_FATALITY, false, ANY_TIME) == 0) return true;

    const bool returns = s->meets.beside == BESIDE_RETURNER || s->meets.beside == BESIDE_ELSE;
    const int within = returns ? RETURNING : p->k->swing.computer_within + (s->run.hurries ? HURRIED : 0);
    int best = -1;
    for (const unsigned *kind = returns ? RETURNS : kinds_for_place(p); *kind; ++kind)
        best = earlier(best, could_start_in(p, *kind));
    if (best >= 0 && best < within) return true;
    nothing_reaches(s);
    return false;
}
