#include "shots.h"

const char *const SHOT_SPELLED[SHOTS] = {
    "TopSpinFinesse",
    "SliceFinesse",
    "FlatFinesse",
    "LobFinesse",
    "TopSpinMedium",
    "SliceMedium",
    "FlatMedium",
    "LobMedium",
    "TopSpinPowerful",
    "SlicePowerful",
    "FlatPowerful",
    "LobPowerful",
    "TopSpinRisky",
    "SliceRisky",
    "FlatRisky",
    "LobRisky",
    "TopSpinVolley",
    "SliceVolley",
    "DropVolley",
    "FlatVolley",
    "Serve_TopSpinMedium",
    "Serve_TopSpinPowerful",
    "Serve_TopSpinFinesse",
    "Serve_SliceMedium",
    "Serve_SlicePowerful",
    "Serve_SliceFinesse",
    "Serve_FlatMedium",
    "Serve_FlatPowerful",
    "Serve_FlatFinesse",
    "Serve_AdvancedTopSpin",
    "Serve_AdvancedSlice",
    "Serve_AdvancedFlat",
    "DropShotNormal",
    "SmashNormal",
    "DefensiveShot",
    "Wood",
    "WoodDown",
};

static ShotName by_strength(const ShotWanted *w, ShotName finesse, ShotName medium, ShotName powerful)
{
    if (w->powerful) return powerful;
    return w->medium ? medium : finesse;
}

static ShotName serve_by_button(const ShotWanted *w)
{
    ShotWanted s = *w;
    if (s.medium) s.powerful = false; // serves ask for medium first
    if (s.topspin) return by_strength(&s, SHOT_SERVE_TOPSPIN_FINESSE, SHOT_SERVE_TOPSPIN_MEDIUM, SHOT_SERVE_TOPSPIN_POWERFUL);
    if (s.slice) return by_strength(&s, SHOT_SERVE_SLICE_FINESSE, SHOT_SERVE_SLICE_MEDIUM, SHOT_SERVE_SLICE_POWERFUL);
    return by_strength(&s, SHOT_SERVE_FLAT_FINESSE, SHOT_SERVE_FLAT_MEDIUM, SHOT_SERVE_FLAT_POWERFUL);
}

static ShotName serve_by_stick(const ShotWanted *w)
{
    if (w->topspin) return SHOT_STICK_SERVE_TOPSPIN;
    return w->slice ? SHOT_STICK_SERVE_SLICE : SHOT_STICK_SERVE_FLAT;
}

static ShotName volley(const ShotWanted *w)
{
    if (w->topspin) return SHOT_TOPSPIN_VOLLEY;
    if (w->slice) return w->risk ? SHOT_DROP_VOLLEY : SHOT_SLICE_VOLLEY;
    return SHOT_FLAT_VOLLEY;
}

static ShotName ground_stroke(const ShotWanted *w)
{
    if (w->topspin) return by_strength(w, SHOT_TOPSPIN_FINESSE, SHOT_TOPSPIN_MEDIUM, SHOT_TOPSPIN_POWERFUL);
    if (w->slice && w->risk) return SHOT_DROP;
    if (w->slice) return by_strength(w, SHOT_SLICE_FINESSE, SHOT_SLICE_MEDIUM, SHOT_SLICE_POWERFUL);
    if (w->lob) return by_strength(w, SHOT_LOB_FINESSE, SHOT_LOB_MEDIUM, SHOT_LOB_POWERFUL);
    return by_strength(w, SHOT_FLAT_FINESSE, SHOT_FLAT_MEDIUM, SHOT_FLAT_POWERFUL);
}

ShotName which_shot(const ShotWanted *w)
{
    if (w->is_too_close) return SHOT_OFF_FRAME_DOWN;
    if (w->is_mistimed) return SHOT_OFF_FRAME;
    if (w->serves_by_button) return serve_by_button(w);
    if (w->serves_by_stick) return serve_by_stick(w);
    if (w->smash) return SHOT_SMASH;
    return w->from_ground ? ground_stroke(w) : volley(w);
}
