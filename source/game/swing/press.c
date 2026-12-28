#include "press.h"
#include <math.h>

const Kind SHOT_KEY[SHOT_KEYS] = { FLAT, TOPSPIN, SLICE, LOB, DROP_SHOT };

static float after_hit(int tick, int hit_tick) { return (float)(tick - hit_tick); }

bool pressed_after(float *after, const bool down[SHOT_KEYS], const int pressed[SHOT_KEYS], int hit_tick)
{
    for (int i = 0; i < SHOT_KEYS; ++i)
        if (down[i]) {
            *after = after_hit(pressed[i], hit_tick);
            return true;
        }
    return false;
}

bool let_go_after(float *after, Kind let_go, const int released[SHOT_KEYS], int hit_tick)
{
    for (int i = 0; i < SHOT_KEYS; ++i)
        if (let_go == SHOT_KEY[i]) {
            *after = after_hit(released[i], hit_tick);
            return true;
        }
    return false;
}

ShotRequest ask(const Button *buttons, int count, bool goes_for_smash, bool risk)
{
    ShotRequest a = { 0 };
    for (int i = 0; i < count; ++i)
        if (buttons[i].is_down) {
            a.kind = buttons[i].kind;
            break;
        }
    if (goes_for_smash) a.kind = SMASH;
    a.flat = a.kind == FLAT;
    a.slice = a.kind == SLICE || a.kind == DROP_SHOT; // a drop shot is a slice that risks all
    a.topspin = a.kind == TOPSPIN;
    a.lob = a.kind == LOB;
    a.smash = a.kind == SMASH;
    a.risk = risk || a.kind == DROP_SHOT;
    return a;
}

void ask_drop(ShotRequest *a, bool chose_drop_shot)
{
    if (chose_drop_shot) a->kind = DROP_SHOT;
}

static void ask_smash(ShotRequest *a)
{
    a->kind = SMASH;
    a->flat = a->slice = a->topspin = a->lob = false;
    a->smash = true;
}

void ask_how_hard(ShotRequest *a, bool powerful, bool medium, bool goes_for_smash)
{
    a->powerful = powerful;
    a->medium = medium;
    if (goes_for_smash) ask_smash(a);
}

void keep_buttons(KeptButtons *k, ShotRequest *a, bool risk, bool comes_back, bool goes_for_smash)
{
    k->risk |= risk || a->kind == DROP_SHOT;
    k->comes_back |= comes_back;
    if (goes_for_smash) ask_smash(a);
    a->risk = k->risk;
}

Stroke stroke_for(Kind kind, bool is_tap, bool is_volley)
{
    if (kind == SMASH) return STROKE_SMASH;
    if (is_volley) return kind == TOPSPIN ? VOLLEY_POWER : VOLLEY_STANDARD;
    if (kind == SLICE || kind == DROP_SHOT) return STROKE_SLICE;
    return is_tap ? FLAT_FINESSE : FLAT_POWER;
}

bool is_volley_now(bool has_place, bool was_volley, float volley) { return has_place ? was_volley : volley > 0.5f; }

PlaceFacts place_facts(Spot at, Spot speed, float first, int index, int first_index, int last_index, int tick, int hit_tick)
{
    const float TO_KMH = 3.6f;
    return (PlaceFacts){ at.y, first, (float)(index - first_index), (float)(last_index - index), (float)(tick - hit_tick),
        spot_length(speed) * TO_KMH };
}

// ---- the pad, once a tick ----

void read_buttons(ButtonsKept *k, const ShotButtons *b, int now)
{
    for (int i = 0; i < SHOT_KEYS && k->first == NO_KIND; ++i)
        if (b->down[i]) k->first = SHOT_KEY[i];
    k->is_asked = k->first != NO_KIND;
    k->was_let_go = false;
    for (int i = 0; i < SHOT_KEYS; ++i) {
        if (k->first == SHOT_KEY[i] && !b->down[i]) k->was_let_go = true;
        if (b->pressed[i]) k->pressed_at[i] = now;
        if (b->let_go[i]) k->let_go_at[i] = now;
    }
}

void keep_stick(StickKept *k, float strength, float heading, int now)
{
    k->strength[now % k->count] = strength;
    k->heading[now % k->count] = heading;
}
