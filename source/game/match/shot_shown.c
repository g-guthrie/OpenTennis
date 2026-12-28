#include "shot_shown.h"

// What comes and what goes are two scripts side by side: a tap shows the target and lets it fade in one go.
static const char ICON[] = SHOT_ICON, GOES[] = SHOT_ICON "+", WORD[] = SHOT_WORD;

static const float A_TAP = 0.15f, POWER = 0.7f; // of the longest he can hold it

enum { RED = 41, FULL = 64 }; // frames of the ring: it is closed and turns red, and it is full

// ---- the pictures ----

static void ring_comes(ShotShown *d)
{
    scene_script(d->scene, ICON);
    scene_step(d->scene, ICON, STEP_LOOP, "PowerShotLoop");
}

static void target_comes(ShotShown *d)
{
    scene_script(d->scene, ICON);
    scene_step(d->scene, ICON, STEP_START, "ControlShotVisibility");
    scene_step(d->scene, ICON, STEP_PLAY, "ControlShotFadeIn");
    scene_step(d->scene, ICON, STEP_LOOP, "ControlShotLoop");
}

static void icon_goes(ShotShown *d)
{
    scene_script(d->scene, GOES);
    scene_step(d->scene, GOES, STEP_PLAY, d->is_target ? "ControlShotFadeOut" : "PowerShotFadeOut");
    if (d->is_target)
        scene_step(d->scene, GOES, STEP_END, "ControlShotVisibility");
    else
        scene_step(d->scene, GOES, STEP_START, "PowerShotVisibility");
    d->fades = d->is_target ? 60 : 34;
    d->icon = ICON_FADES;
}

static void both_away(ShotShown *d)
{
    scene_stop(d->scene, ICON);
    scene_script(d->scene, ICON);
    scene_step(d->scene, ICON, STEP_END, "ControlShotVisibility");
    scene_step(d->scene, ICON, STEP_START, "PowerShotVisibility");
}

static void nothing_goes(ShotShown *d) // the end of a target that fades: it has faded
{
    scene_script(d->scene, GOES);
    scene_step(d->scene, GOES, STEP_END, "ControlShotFadeOut");
}

// ---- the icon, tick by tick ----

static void begins(ShotShown *d, bool is_serve)
{
    nothing_goes(d);
    both_away(d);
    d->is_serve = is_serve;
    d->icon = is_serve ? ICON_SERVE_WAITS : ICON_WAITS;
}

// A charge that is earned: closed and red from where it is worth the most.
static int frame_of_meter(float charge, float red_from)
{
    return charge > red_from ? RED + (int)((charge - red_from) / (1.0f - red_from) * (float)(FULL - RED))
                             : (int)(charge / red_from * (float)(RED - 1));
}

static void fills(ShotShown *d, bool is_held, const CourtPlayer *a)
{
    if (is_held && a->red_from > 0.0f) // as full as the meter is, however long that takes
        scene_frame(d->scene, ICON, "PowerShotColoring", d->frame = frame_of_meter(a->charge, a->red_from));
    else if (is_held && d->frame < FULL)
        scene_frame(d->scene, ICON, "PowerShotColoring", ++d->frame);
    else
        d->icon = ICON_SHOWN;
}

static void begins_to_fill(ShotShown *d, int from)
{
    ring_comes(d);
    d->is_target = false;
    d->frame = from;
    d->icon = ICON_FILLS;
}

static void icon_tick(ShotShown *d, const CourtPlayer *a, bool other_struck)
{
    const bool pressed = a->aims && !d->was_held, just_let_go = a->lets_go && !d->was_let_go, is_held = a->aims && !just_let_go;
    switch (d->icon) {
    case ICON_NONE:
        if (pressed) begins(d, a->serves);
        return;
    case ICON_WAITS:
        if (is_held) {
            if (a->charge >= A_TAP || a->red_from > 0.0f) begins_to_fill(d, 0);
            return;
        }
        target_comes(d);
        d->is_target = true;
        d->icon = ICON_SHOWN;
        if (a->lets_go) icon_goes(d);
        return;
    case ICON_SERVE_WAITS: // the toss is no shot yet: only a hard serve shows
        if (!a->aims) {
            d->icon = ICON_NONE;
            return;
        }
        if (a->charge < POWER) return;
        begins_to_fill(d, RED);
        // fall through
    case ICON_FILLS:
        fills(d, is_held, a);
        if (d->icon != ICON_SHOWN) return;
        // fall through
    case ICON_SHOWN:
        if (just_let_go || a->struck || other_struck) icon_goes(d);
        return;
    case ICON_FADES:
        if (pressed)
            begins(d, a->serves);
        else if (d->fades > 0)
            --d->fades;
        else
            d->icon = ICON_NONE;
    }
}

// ---- the word ----

static void show_word(ShotShown *d, float timing, bool is_very_good) // -1: too early, 1: too late
{
    const float SOON = -0.3f, PERFECT = 0.1f, LATE = 0.2f;
    const bool too_soon = timing<SOON, too_late = timing> LATE, is_perfect = fabsf(timing) <= PERFECT;
    scene_text(d->scene, WORD, "Text",
        too_soon           ? "TOO SOON"
            : too_late     ? "TOO LATE"
            : is_perfect   ? "PERFECT"
            : is_very_good ? "VERY GOOD"
                           : "GOOD");
    scene_script(d->scene, WORD);
    scene_step(d->scene, WORD, STEP_END, "TimingFeedback_OnOff");
    scene_step(d->scene, WORD, STEP_PLAY,
        too_soon       ? "TimingFeedback_Average"
            : too_late ? "TimingFeedback_Bad"
                       : "TimingFeedback_Good");
    scene_step(d->scene, WORD, STEP_START, "TimingFeedback_OnOff");
}

// ---- for the display ----

void shot_shown_open(ShotShown *d, Scene *scene)
{
    *d = (ShotShown){ .scene = scene };
    scene_script(scene, ICON); // the first of the two: what goes has the last word
    nothing_goes(d);
    both_away(d);
    scene_step(scene, WORD, STEP_START, "TimingFeedback_OnOff");
}

static void shot_shown_ends(ShotShown *d)
{
    if (d->icon == ICON_NONE) return;
    both_away(d);
    scene_script(d->scene, GOES);
    d->icon = ICON_NONE;
    d->fades = 0;
}

void shot_shown_again(ShotShown *d)
{
    shot_shown_ends(d);
    d->was_held = d->was_let_go = false;
}

void shot_shown_tick(ShotShown *d, const CourtPlayer *a, bool other_struck, bool is_over)
{
    if (is_over)
        shot_shown_ends(d);
    else
        icon_tick(d, a, other_struck);
    if (a->struck) show_word(d, a->timing, a->is_very_good);
    d->was_held = a->aims;
    d->was_let_go = a->lets_go;
}
