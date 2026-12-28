#include "player_parts.h"
#include "../rules/computer.h"
#include "../move/dice.h"
#include "../move/effort.h"

#include <float.h>
#include <string.h>

enum { WORD_FLAT = (int)NAME_FLAT, QUICK_CHARGE = (int)NAME_INSTANT_ROCKET };

static const float A_TAP = 0.15f, HARD = 0.7f; // of the longest he can hold it

// The tick the racket is to meet the ball.
static int contact_tick(const Competitor *p) { return meeting(p)->tick; }

bool has_talent(const Competitor *p, uint32_t name)
{
    for (int i = 0; i < 3; ++i)
        if (p->talents[i].name == name && p->talents[i].much > 0.5f) return true;
    return false;
}

// ---- the shot table ----

void swing_chooses_row(Competitor *p) // the record has to be up to date
{
    const State *s = &p->s;
    const ShotWanted wanted = {
        .topspin = s->press.shot.topspin,
        .slice = s->press.shot.slice,
        .lob = s->press.shot.lob,
        .medium = s->press.shot.medium,
        .powerful = s->press.shot.powerful,
        .risk = s->press.shot.risk,
        .smash = s->press.shot.smash,
        .from_ground = s->meets.may_ground,
        .serves_by_button = s->shot.serves_by_button,
        .serves_by_stick = s->shot.serves_by_stick,
        .is_mistimed = s->timing.is_off,
        .is_too_close = s->timing.is_too_close,
    };
    p->swing.row = which_shot(&wanted);
}

static Grade grade_of(uint32_t word)
{
    static const uint32_t WORD[] = { 0, NAME_VERY_GOOD, NAME_GOOD, NAME_NORMAL, NAME_BAD, NAME_VERY_BAD };
    for (int i = 1; i < 6; ++i)
        if (word == WORD[i]) return (Grade)i;
    return GRADE_NONE;
}

void swing_tells_row(Competitor *p)
{
    State *s = &p->s;
    const ShotInfo *i = &p->k->swing.shot[p->swing.row];
    s->shot.type = i->name;
    GradeFacts f;
    grade_facts(&f, &i->grades, grade_of(s->swing.grade_power), grade_of(s->swing.grade_control), is_returner(p));
    s->shot.power_least = f.power.from;
    s->shot.power_most = f.power.to;
    s->shot.power_worth = f.power_worth;
    s->aim.least = f.aim.from;
    s->aim.most = f.aim.to;
    s->aim.error_least = f.error.from;
    s->aim.error_most = f.error.to;
    s->shot.rule = f.formulas;
}

void swing_takes_row(Competitor *p)
{
    State *s = &p->s;
    s->swing.backs_off = s->run.runs_back_far;
    swing_chooses_row(p);
    swing_tells_row(p);
}

// ---- the buttons ----

void asks_for_shot(Competitor *p)
{
    State *s = &p->s;
    s->press.shot = ask(p->swing.shot, p->swing.shots, s->meets.is_smash, s->press.holds_risk);
    s->shot.serves_by_button = s->shot.serves_by_stick = s->timing.is_off = s->timing.is_too_close = false;
    swing_chooses_row(p);
    ask_drop(&s->press.shot, p->swing.row == SHOT_DROP || p->swing.row == SHOT_DROP_VOLLEY);
}

void keeps_buttons(Competitor *p)
{
    State *s = &p->s;
    keep_buttons(&s->press.kept, &s->press.shot, s->press.holds_risk, s->press.comes_in, s->meets.is_smash);
    s->press.holds_risk = s->press.kept.risk;
}

void stamps_press(Competitor *p)
{
    State *s = &p->s;
    if (!p->is_human)
        s->press.after = 0;
    else
        pressed_after(&s->press.after, s->pad.buttons, p->swing.buttons.pressed_at, p->side.hit_at);
}

void stamps_let_go(Competitor *p)
{
    State *s = &p->s;
    if (!p->is_human)
        s->press.after = 0;
    else
        let_go_after(&s->press.let_go_after, p->swing.buttons.first, p->swing.buttons.let_go_at, p->side.hit_at);
    s->press.may_let_go = false;
}

void chooses_stroke(Competitor *p)
{
    State *s = &p->s;
    const Among *a = &p->among;
    s->swing.is_good_volley = rule_is_good_volley(a);
    s->swing.style = p->is->style;
    p->swing.is_off = rule_hits_frame(a);
    const Kind kind = s->press.shot.kind;
    if (kind != SMASH) means_volley(s, is_volley_now(s->run.place != -1, s->meets.is_volley, s->in_volley_zone));
    rally_sees_button(p);
    s->press.is_powerful = s->rally.is_on ? s->rally.is_held : s->press.held >= HARD;
    s->press.is_medium = s->press.held >= A_TAP && !s->press.is_powerful;
    p->swing.stroke = stroke_for(kind, s->press.held < A_TAP, s->meets.is_volley);
}

void settles_how_hard(Competitor *p)
{
    State *s = &p->s;
    ask_how_hard(&s->press.shot, s->press.is_powerful, s->press.is_medium, s->meets.is_smash);
    swings_as(s, s->meets.is_volley);
    swing_takes_row(p);
}

void swing_measures_run(Competitor *p)
{
    State *s = &p->s;
    const Haste h = shot_pace(own_view(s->place, p->is_far), s->stood, p->court->tick - p->side.hit_at);
    s->shot.ran = h.distance;
    s->shot.ran_at = h.speed;
    s->shot.difficulty = rule_difficulty(s->shot.ran, s->shot.ran_at, s->shot.comfort);
}

// ---- the pad, or the computer ----

bool wants_shot(Competitor *p)
{
    const State *s = &p->s;
    if (p->is_human) return s->pad.holds;
    if (s->run.place == -1) return false;
    presses_only_flat(p); // what he really wants he decides when he lets go
    return true;
}

bool lets_button_go(Competitor *p)
{
    if (!p->is_human) return computer_lets_go(p);
    return p->swing.buttons.was_let_go;
}

bool may_hit_now(Competitor *p)
{
    State *s = &p->s;
    return presses_now(s->press.times[1], p->court->tick, p->k->swing.press_ahead);
}

void presses_only_flat(Competitor *p)
{
    for (int i = 0; i < p->swing.shots; ++i) p->swing.shot[i].is_down = p->swing.shot[i].kind == FLAT;
}

void computer_shoots(Competitor *p) // the computer makes up its mind about the shot
{
    State *s = &p->s;
    BrainNumbers *b = &p->brain;
    if (p->is_human) return;
    const Competitor *other = other_player(p);
    b->he_runs_in = is_running_in(other->s.place, other->lately.way_average, other->lately.speed_average);
    decides_by_habit(p, is_returner(p) ? b->style->returns : b->style->shots);
    const ShotTime t = { p->court->tick - p->side.hit_at + p->k->swing.answers_in, (int)((float)LONGEST_HOLD * 1.25f) };
    const ShotWish q = wish_shot(&b->shot, s->swing.kind == SWING_FATALITY, p->is_far, t, &p->court->dice);
    for (int i = 0; i < p->swing.shots; ++i) p->swing.shot[i].is_down = p->swing.shot[i].kind == q.button;
    s->aim.stick.now.across = q.aim_x;
    s->aim.stick.now.along = q.aim_z;
    s->press.holds_risk = q.is_drop_shot;
    s->press.comes_in = s->press.comes_in_now = q.comes_in;
    b->follows_shot = q.comes_in;
    s->press.held = q.held;
    if (p->court->lab.is_on) lab_decides(p);
    asks_for_shot(p);
    b->second_draw = random_between(&p->court->dice, 0.0f, 1.0f);
    s->timing.at = rule_computer_lets_go(&p->among);
    if (p->court->lab.is_on) s->timing.at = mix(s->timing.at, lab_computer_off(p) * 0.05f, p->court->lab.rule[CPU_CLEVER] / 100);
    rally_hears_computer(p);
    rally_times(p);
}

// ---- the swing itself ----

void meets_ball(Competitor *p)
{
    State *s = &p->s;
    int *out_at = &p->court->ticks.called; // a swing right then comes first
    if (*out_at == contact_tick(p)) --*out_at;
    s->press.times[1] = contact_tick(p);
}

// Somebody holds on to the aiming, or lets go of it.
void swing_aims(Competitor *p, bool on)
{
    State *s = &p->s;
    if (!on) {
        if (!--p->swing.aims) s->aim.is_free = false;
        return;
    }
    if (p->swing.aims++) return;
    begin_aim(&s->aim.stick);
    s->aim.stick.last = (Stick){ 0 };
    s->aim.target.x = s->aim.target.y = s->aim.target.z = 0;
    s->aim.is_given = false;
    s->aim.strength = 0;
    s->aim.is_free = (p->acts.users[MIND_SERVES] > 0);
}

bool is_aiming(Competitor *p) { return p->swing.aims > 0; }

void looks_round(Competitor *p) { p->swing.zone = zone_of(place_in(&p->coming, 30), p->is->is_left); }

static void tells_back(Competitor *p)
{
    if (p->move.runs_back_told) p->s.press.may_again = true;
} // he runs back for a lob: another button counts

void plans_run(Competitor *p)
{
    p->move.runs_back_told = false;
    think(p);
    if (p->s.run.place != -1 && p->s.run.place < p->likes.count) p->s.shot.comfort = p->like[p->s.run.place];
    tells_places(p);
    tells_back(p);
}

// ---- tick by tick, and from ball to ball ----

// How early or late a swing would be now.
void sees_timing(Competitor *p)
{
    enum { NO_BALL = 600 };

    State *s = &p->s;
    const Moments *k = &p->k->swing.moments[s->meets.is_volley];
    const BallPath *way = &p->path;
    s->timing.skill = as_share(is_returner(p) ? s->rating.receiving : s->meets.is_volley ? s->rating.volley : s->meets.skill);
    s->swing.ball_left = NO_BALL;
    s->timing.swings_at = -1;
    if (!way->count) return;
    // His own line, across the ball's way, meets it here; a little towards where the ball comes from.
    const Spot flies = p->line.way, back = spot_unit(spot_scale(flies, -1.0f));
    const Ray across = { own_view(place_in(&p->coming, 0), p->is_far), spot_unit((Spot){ -flies.z, 0, flies.x }) };
    Spot at = { 0 };
    float x, y;
    rays_cross(&across, &p->line, &at, &x, &y);
    const float meets = fabsf(back.x * k->ahead + at.x);
    int i = 0;
    while (i < way->count - 1 && meets - fabsf(way->at[i].at.x) >= 0) ++i;
    s->swing.ball_left = way->at[i].tick - p->court->tick;
    const float t = (float)s->swing.ball_left;
    s->timing.swings_at = between(line_value(&k->calm, t), line_value(&k->eager, t), s->timing.skill);
}

void swing_charges(Competitor *p)
{
    State *s = &p->s;
    if (kept_shot(p)->is) return;
    const Line *held = &p->k->swing.hold[has_talent(p, (uint32_t)QUICK_CHARGE)].held;
    s->press.held = line_value(held, (float)s->press.held_ticks / (float)LONGEST_HOLD);
    rally_sees_button(p);
}

void starts_timing(Competitor *p)
{
    State *s = &p->s;
    const Timing t = timing_at_start(own_view(s->place, p->is_far), p->path.at, p->path.speed, p->path.count, p->court->tick);
    s->swing.ball_left = 0;
    s->timing.skill = 0;
    s->timing.swings_at = 0;
    s->swing.is_big = false;
    s->press.after = t.pressed;
    s->press.let_go_after = t.let_go;
    s->swing.ticks_to_ball = t.ticks_to_ball;
    s->swing.ticks_abreast = t.beside;
    s->swing.ball_speed = t.speed;
}

void begins_running(Competitor *p)
{
    p->move.runs_back_told = false;
    begin_plan(p);
    tells_back(p);
}

// A person steers; the computer's player makes up his mind about the ball that comes.
void begins_to_decide(Competitor *p)
{
    State *s = &p->s;
    s->shot.serves_by_button = s->shot.serves_by_stick = s->timing.is_off = s->timing.is_too_close = false;
    player_sees_ball(p);
    if (p->is_human) return;
    p->brain.reacts_after = 0;
    for (int i = 0; i < p->swing.shots; ++i) p->swing.shot[i].is_down = false;
}

// What his hands do; it counts from the next look at the buttons on.
void swing_hears_pad(Competitor *p)
{
    State *s = &p->s;
    s->aim.stick.now = (Stick){ s->pad.across, s->pad.along };
    s->press.holds_risk = false;
    s->press.comes_in = s->pad.to_net;
    for (int i = 0; i < p->swing.shots; ++i)
        for (int k = 0; k < SHOT_KEYS; ++k)
            if (p->swing.shot[i].kind == SHOT_KEY[k]) p->swing.shot[i].is_down = p->pressed.down[k];
}

void swing_reads_pad(Competitor *p) { p->s.press.comes_in_now = p->s.press.comes_in; }

void swing_draws(Competitor *p) { p->s.swing.off_frame_dice = random_between(&p->court->dice, 0.0f, 1.0f); }

void swing_overreaches(Competitor *p) { p->s.swing.overreaches = true; }

void swing_begins_tick(Competitor *p) { p->s.swing.drops_run = false; } // it lasts for a tick

void swing_goes_on_aiming(Competitor *p)
{
    State *s = &p->s;
    if (!p->swing.aims) return;
    aim(&s->aim.stick, (Stick){ s->pad.across, s->pad.along }, p->is_human);
    if (p->is_human) s->aim.strength = s->aim.stick.strength;
}
