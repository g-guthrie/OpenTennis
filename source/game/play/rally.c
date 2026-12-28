// The strokes of the new game (lab.h) in the hands of a player, until he has let go: how much power he earns, how he will meet the ball, and
// how well he times it. lab_play.c makes the shot of it.
#include "player_parts.h"

static const Lab *lab_of(const Competitor *p) { return &p->court->lab; }

bool rally_is_stroke(const Competitor *p)
{
    const State *s = &p->s;
    const Kind kind = s->press.shot.kind;
    return p->court->phase != PHASE_SERVE && (!is_returner(p) || lab_of(p)->rule[RETURN_STROKES] > 0) && !s->meets.is_volley &&
        !s->meets.is_smash && (kind == FLAT || kind == TOPSPIN || kind == SLICE);
}

// ---- the button and the feet ----

static const float A_TAP = 0.15f; // of the longest he can hold it

static bool is_past_tap(const Competitor *p) { return p->s.press.held_ticks > (int)lab_of(p)->rule[TAP_TICKS]; }

// The computer holds its button too, and gets no more for it than anybody.
void rally_sees_button(Competitor *p)
{
    State *s = &p->s;
    s->rally.is_on = lab_of(p)->is_on && rally_is_stroke(p);
    if (!s->rally.is_on) return;
    if (p->is_human) s->rally.is_held = is_past_tap(p);
    if (s->rally.is_held)
        s->press.held = at_least(s->rally.loaded, A_TAP); // the swing is chosen by it
    else if (!p->is_human)
        s->press.held = 0;
}

void rally_hears_computer(Competitor *p) // what it wants: a tap, or more if it has held for long enough
{
    p->s.rally.is_held = p->s.press.held >= A_TAP && is_past_tap(p);
    rally_sees_button(p);
}

// Caught the wrong way he has turned round by now, but it takes a while until he is steady again: 0 to 1.
float rally_off_balance(const Competitor *p)
{
    const float STAGGERS = 20.0f, STEADY = 55.0f; // ticks after he got going the right way
    const float since = p->turns_since == NEVER ? 0.0f : (float)(p->court->tick - p->turns_since);
    return lab_of(p)->rule[WRONG_FOOTED] > 0.0f ? p->wrong_footed * within((STEADY - since) / (STEADY - STAGGERS), 0.0f, 1.0f)
                                                : 0.0f;
}

void rally_loads(Competitor *p) // who has to turn round moves slowly too, but he does not stand
{
    const float STANDS = 0.5f, FULL_SPEED = 5; // m/s
    State *s = &p->s;
    const Lab *l = lab_of(p);
    if (!l->is_on) return;
    const float pace = p->lately.speed_average, *rule = l->rule;
    const float fills = lab_meter_fills(l, pace) * l->shot[lab_shot(s->press.shot.kind, true)][CHARGE_RATE] / 100 *
        (pace < STANDS ? 1 + rule[PLANTED] / 100 : 1) * (1 - rule[TIRED_METER] / 100 * (1 - s->tired.vigor));
    const float wanes = rule[METER_WANES] / 100 / TICKS_A_SECOND * as_share((pace - 1) / (FULL_SPEED - 1));
    s->rally.loaded = as_share(s->rally.loaded + fills * (1 - rally_off_balance(p)) - wanes);
    s->rally.ticks_full = s->rally.loaded >= 1 ? s->rally.ticks_full + 1 : 0;
}

// ---- how he meets the ball ----

static Contact contact_at(const Competitor *p, const BallMoment *m, float stretch)
{
    const float BACKWARDS = 0.3f, FAST_BACKWARDS = 3.0f; // m/s
    const State *s = &p->s;
    const BallPath *way = &p->path;
    const float back = (-p->lately.way_average.x - BACKWARDS) / (FAST_BACKWARDS - BACKWARDS);
    return (Contact){ .hands = s->meets.side == (uint32_t)WORD_FOREHAND ? FOREHAND
            : p->is->backhand == NAME_1H                                ? ONE_HANDED
                                                                        : TWO_HANDED,
        .skill = s->meets.skill,
        .speed = spot_length(m->speed) * 3.6f,
        .rises = m->speed.y,
        .lift = m->lift,
        .height = m->at.y / (float)p->is->height,
        .ticks_there_were = (float)(m->tick - p->side.hit_at),
        .after_bounce = way->count && m->tick >= way->at[way->bounce].tick ? (float)(m->tick - way->at[way->bounce].tick) : 99.0f,
        .stretch = as_share(stretch),
        .stumbles = at_least(as_share(back), rally_off_balance(p)),
        .vigor = s->tired.vigor,
        .came = m->speed.x ? m->speed.z / m->speed.x : 0 };
}

static const BallMoment *moment_at(const Competitor *p, int tick)
{
    const Forecast *f = &p->court->way;
    return &f->moment[(int)within((float)(tick - f->moment[0].tick), 0.0f, (float)(f->count - 1))];
}

// How far beyond an easy reach the ball will be, if he goes on as he does.
static float will_stretch(const Competitor *p, const BallMoment *m)
{
    const float *rule = lab_of(p)->rule, EASY = rule[REACH_EASY], FAR = at_least(rule[REACH_FAR], EASY + 1); // cm
    const float seconds = (float)(m->tick - p->court->tick) / 60.0f;
    const float at = p->s.place.z + p->lately.way_average.z * 100.0f * seconds;
    return (fabsf(own_view(m->at, p->is_far).z - at) - EASY) / (FAR - EASY);
}

// Where the ball will be when it gets to him.
const BallMoment *rally_meets_at(const Competitor *p)
{
    const int FAR_OFF = 200, AHEAD = 20; // ticks; before the ball is there he should let go
    const int left = p->s.swing.ball_left;
    return moment_at(p, p->court->tick + (p->is_human || (left > 0 && left < FAR_OFF) ? left : AHEAD));
}

Contact rally_contact_ahead(const Competitor *p)
{
    const BallMoment *m = rally_meets_at(p);
    return contact_at(p, m, will_stretch(p, m));
}

Contact rally_contact_now(const Competitor *p)
{
    const float REACHES = 0.7f; // how far a clip that reaches for the ball stretches him
    const BallMoment *m = moment_at(p, meeting(p)->tick);
    return contact_at(p, m, at_least(p->mark[CLIP_REACHES] * REACHES, will_stretch(p, m)));
}

// ---- timing ----

// The scale the clips, the word on the screen and the computer go by: -1 too early, 0 perfect, 1 too late.
static float on_the_scale(const Window *w, float off)
{
    const float EARLY = 0.3f, LATE = 0.2f, JUST_PERFECT = 0.099f, NOT_QUITE = 0.11f, most = off < 0.0f ? EARLY : LATE;
    const float x = fabsf(off);
    const float at = x <= w->perfect ? JUST_PERFECT * x / at_least(w->perfect, 1.0f)
        : x <= w->good ? mix(NOT_QUITE, most, (x - at_least(w->perfect, 0.0f)) / (w->good - at_least(w->perfect, 0.0f)))
                       : at_most(most + 0.01f + (x - w->good) / (w->worst - w->good) * (1.0f - most), 1.0f);
    return off < 0.0f ? -at : at;
}

// He lets go, and it is settled how well: by the ball as it will be, and never changed afterwards.
void rally_times(Competitor *p)
{
    const float A_TICK = 0.05f; // of the scale, in the original
    State *s = &p->s;
    s->rally.pace = p->lately.speed_average;
    if (!s->rally.is_on || !p->court->way.count) return;
    const Contact c = rally_contact_ahead(p);
    const float *rule = lab_of(p)->rule;
    const float best = at_most((float)(int)rule[IDEAL_TICKS], c.ticks_there_were * 0.5f); // ticks before the ball is there
    s->rally.window = lab_times(p, &c);
    s->rally.ticks_off = p->is_human ? best - (float)s->swing.ball_left : s->timing.at / A_TICK;
    s->rally.ticks_off += (2 * s->rally.window.perfect + 1) * (rule[EARLY_SHARE] / 100 - 0.5f);
    s->rally.costs = timing_costs(&s->rally.window, s->rally.ticks_off);
    s->timing.at = on_the_scale(&s->rally.window, s->rally.ticks_off);
}
