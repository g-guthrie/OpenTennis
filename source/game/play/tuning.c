#include "tuning.h"
#include "player.h"
#include "text.h"

#include <math.h>
#include <string.h>

// ---- what the file can say, and where it goes ----

typedef enum FieldKind {
    REALS,     // so many numbers
    TICKS,     // so many whole numbers
    FLAG,      // yes or no
    BOX,       // along the court from, to; across it from, to
    BY_BUILD,  // a number for each build
    CURVE,     // x y, x y ...
    CURVES,    // at BUILD: x y, x y ...
    SURFACE,   // at VALUE: x y, x y ...
    SERVES,    // NAME OF THE SERVE: x y, x y ...
    WAY_TO_RUN // the most speed, the most for a volley, and words
} FieldKind;

typedef struct Field {
    const char *name;
    size_t place;
    FieldKind kind;
    int count;
} Field;

#define AT(member) offsetof(Rules, member)
static const Field FIELD[] = {
    { "beside-forehand", AT(move.beside[0]), BY_BUILD, 0 },
    { "beside-backhand", AT(move.beside[1]), BY_BUILD, 0 },
    { "beside-smash-forehand", AT(move.beside_smash[0]), BY_BUILD, 0 },
    { "beside-smash-backhand", AT(move.beside_smash[1]), BY_BUILD, 0 },
    { "court-played-on", AT(move.place.area), REALS, 3 },
    { "lowest-ball", AT(move.place.heights.low), REALS, 2 },
    { "smash-from", AT(move.place.heights.low_smash), REALS, 2 },
    { "smash-to", AT(move.place.heights.high_smash), REALS, 2 },
    { "volley-within", AT(move.place.volley_within), REALS, 1 },
    { "half-volley", AT(move.place.half_volley), CURVE, 0 },
    { "too-far-round", AT(move.too_far_round), REALS, 1 },

    { "volley-reach", AT(move.speed.reach), REALS, 2 },
    { "there-within", AT(move.speed.there), REALS, 1 },
    { "there-within-hurried", AT(move.speed.there_hurried), REALS, 1 },
    { "there-within-hurried", AT(swing.reach), REALS, 1 },
    { "ready-before", AT(move.speed.ready), REALS, 1 },
    { "ready-before", AT(move.held_last), REALS, 1 },
    { "ready-before-hurried", AT(move.speed.ready_hurried), REALS, 1 },
    { "ready-before-hurried", AT(move.held_run), REALS, 1 },
    { "ready-before-volley", AT(move.speed.ready_volley), REALS, 1 },
    { "turning-costs", AT(move.speed.turning), SURFACE, 0 },
    { "turning-costs", AT(move.turning), SURFACE, 0 },
    { "ball-line-costs", AT(move.speed.waits), CURVE, 0 },

    { "run-round", AT(move.run[RULE_ROUND]), WAY_TO_RUN, 0 },
    { "run-steps", AT(move.run[RULE_STEPS]), WAY_TO_RUN, 0 },
    { "run-jog", AT(move.run[RULE_JOG]), WAY_TO_RUN, 0 },
    { "run-rush", AT(move.run[RULE_RUSH]), WAY_TO_RUN, 0 },
    { "run-smash", AT(move.run[RULE_SMASH]), WAY_TO_RUN, 0 },
    { "run-smash-backhand", AT(move.run[RULE_SMASH_OTHER]), WAY_TO_RUN, 0 },
    { "side-by-way", AT(move.side.by_way), FLAG, 1 },
    { "side-by-worth", AT(move.side.by_worth), FLAG, 1 },
    { "side-worth", AT(move.side.worth), CURVE, 0 },
    { "stick-forward", AT(move.stick.forward), CURVE, 0 },
    { "stick-back", AT(move.stick.back), CURVE, 0 },
    { "stick-there", AT(move.stick.there), CURVE, 0 },
    { "stick-counts", AT(move.stick.counts), CURVE, 0 },
    { "as-good", AT(move.as_good), CURVE, 0 },
    { "choosy", AT(move.is_choosy), FLAG, 1 },
    { "far-ball", AT(move.far), REALS, 1 },
    { "stick-angle", AT(move.stick_angle), SURFACE, 0 },
    { "ball-beside-return", AT(move.pick.width[0]), REALS, 1 },
    { "ball-beside-net", AT(move.pick.width[1]), REALS, 1 },
    { "ball-beside", AT(move.pick.width[2]), REALS, 1 },
    { "ball-soon-return", AT(move.pick.ticks[0]), TICKS, 1 },
    { "ball-soon-net", AT(move.pick.ticks[1]), TICKS, 1 },
    { "ball-soon", AT(move.pick.ticks[2]), TICKS, 1 },
    { "means-by-distance", AT(move.means.by_distance), SURFACE, 0 },
    { "means-by-side", AT(move.means.by_side), SURFACE, 0 },
    { "sure-after", AT(move.good_after), TICKS, 1 },

    { "stop-round", AT(move.close[CLOSE_ROUND]), REALS, 3 },
    { "stop-steps", AT(move.close[CLOSE_STEPS]), REALS, 3 },
    { "stop-fast", AT(move.close[CLOSE_FAST]), REALS, 3 },
    { "stop-smash", AT(move.close[CLOSE_SMASH]), REALS, 3 },
    { "wait-to-go", AT(move.begin.waits[0]), REALS, 3 },
    { "wait-to-go-late", AT(move.begin.waits[1]), REALS, 3 },
    { "keep-going", AT(move.begin.goes_on[0]), REALS, 3 },
    { "keep-going-late", AT(move.begin.goes_on[1]), REALS, 3 },
    { "wait-by-speed", AT(move.begin.by_speed), FLAG, 1 },
    { "wait-slower-than", AT(move.begin.slow), REALS, 2 },
    { "last-steps", AT(move.how.last_steps), REALS, 1 },

    { "pace-fast", AT(move.how.fast.pace), SURFACE, 0 },
    { "pace-fast-from", AT(move.how.fast.from), REALS, 1 },
    { "pace-jogging", AT(move.how.jog.pace), SURFACE, 0 },
    { "pace-jogging-from", AT(move.how.jog.from), REALS, 1 },
    { "pace-slow", AT(move.how.slow.pace), SURFACE, 0 },
    { "pace-slow-from", AT(move.how.slow.from), REALS, 1 },
    { "breath-to-run-fast", AT(move.most_vigor), REALS, 1 },
    { "pace-last-steps", AT(move.pace_last), SURFACE, 0 },
    { "pace-jog", AT(move.pace_jog), SURFACE, 0 },
    { "pace-run", AT(move.pace_run), SURFACE, 0 },
    { "near-ticks", AT(move.near_ticks), TICKS, 1 },
    { "early-ticks", AT(move.early_ticks), TICKS, 1 },
    { "late-ticks", AT(move.late_ticks), TICKS, 1 },

    { "chase-step-latest", AT(move.plant.latest), REALS, 1 },
    { "chase-step-earliest", AT(move.plant.earliest), REALS, 1 },
    { "chase-step-off", AT(move.plant.off_x), REALS, 2 },
    { "swing-step-from-bounce", AT(move.swing.from_bounce), REALS, 1 },
    { "swing-step-height", AT(move.swing.lowest), REALS, 2 },
    { "swing-step-latest", AT(move.swing.latest), REALS, 2 },
    { "swing-step-earliest", AT(move.swing.earliest), REALS, 2 },
    { "swing-step-off", AT(move.swing.off_x), REALS, 2 },

    { "to-net-from", AT(wait.ready.baseline), BOX, 0 },
    { "wait-place-within", AT(wait.ready.arrived), REALS, 1 },
    { "points-to-net", AT(wait.ready.to_net), REALS, 1 },
    { "at-net-within", AT(wait.ready.net), REALS, 1 },
    { "between-calls", AT(wait.ready.between_calls), REALS, 1 },
    { "too-late-to-go", AT(wait.ready.too_late), TICKS, 1 },
    { "split-box", AT(wait.ready.split), BOX, 0 },
    { "split-heading", AT(wait.ready.split_heading), REALS, 1 },
    { "split-speed", AT(wait.ready.split_speed), REALS, 1 },
    { "split-way", AT(wait.ready.split_way), REALS, 1 },
    { "split-from", AT(wait.ready.split_first), TICKS, 1 },
    { "split-to", AT(wait.ready.split_last), TICKS, 1 },
    { "after-serve-ticks", AT(wait.beside_ticks), TICKS, 1 },
    { "after-serve-most", AT(wait.beside_most), REALS, 1 },
    { "breath-back", AT(wait.breath_back), REALS, 1 },
    { "net-zone", AT(at_net), BOX, 0 },
    { "baseline-zone", AT(at_baseline), BOX, 0 },

    { "timing-least", AT(swing.least_timing), REALS, 1 },
    { "timing-calm", AT(swing.moments[0].calm), CURVE, 0 },
    { "timing-eager", AT(swing.moments[0].eager), CURVE, 0 },
    { "timing-ahead", AT(swing.moments[0].ahead), REALS, 1 },
    { "timing-volley-calm", AT(swing.moments[1].calm), CURVE, 0 },
    { "timing-volley-eager", AT(swing.moments[1].eager), CURVE, 0 },
    { "timing-volley-ahead", AT(swing.moments[1].ahead), REALS, 1 },
    { "charge", AT(swing.hold[0].held), CURVE, 0 },
    { "charge-talent", AT(swing.hold[1].held), CURVE, 0 },

    { "press-within", AT(swing.within), TICKS, 3 },
    { "press-close", AT(swing.close), TICKS, 3 },
    { "computer-within", AT(swing.computer_within), TICKS, 1 },
    { "press-ahead", AT(swing.press_ahead), TICKS, 1 },
    { "far-run", AT(swing.suits.far), REALS, 1 },
    { "very-far-run", AT(swing.suits.very_far), REALS, 1 },
    { "timing-perfect-to", AT(swing.suits.perfect_from), REALS, 1 },
    { "in-time", AT(swing.suits.in_time_from), REALS, 2 },
    { "swing-gone-by", AT(swing.past), CURVE, 0 },
    { "gives-up-standing", AT(swing.slow_most), TICKS, 1 },
    { "gives-up-running", AT(swing.run_most), TICKS, 1 },
    { "gives-up-speed", AT(swing.pace_most), REALS, 1 },
    { "computer-answers-in", AT(swing.answers_in), TICKS, 1 },
    { "stick-remembered", AT(swing.notes_kept), TICKS, 1 },

    { "stick-rest", AT(shot.sectors.rest), REALS, 1 },
    { "stick-up", AT(shot.sectors.up), REALS, 2 },
    { "stick-low", AT(shot.sectors.low), REALS, 2 },
    { "stick-high", AT(shot.sectors.high), REALS, 2 },
    { "stick-down", AT(shot.sectors.down), REALS, 2 },
    { "net-across", AT(shot.cord), CURVE, 0 },
    { "past-net", AT(shot.past_net), REALS, 1 },
    { "net-height", AT(shot.net_height), REALS, 1 },
    { "out-near", AT(shot.room.near_lines), REALS, 2 },
    { "out-far", AT(shot.room.far_lines), REALS, 2 },
    { "server-passed-cone", AT(shot.server_cone), REALS, 1 },
    { "server-passed-speed", AT(shot.server_fast), REALS, 1 },
    { "by-height-man", AT(shot.by_height[0]), CURVES, 0 },
    { "by-height-woman", AT(shot.by_height[1]), CURVES, 0 },

    { "serve-timing", AT(curve), SERVES, 0 },
    { "serve-wait-first", AT(serve_wait), TICKS, 1 },
    { "computer-serve-moves", AT(serves_from.chance), REALS, 1 },
    { "computer-serve-from", AT(serves_from.least_z), REALS, 2 },

    { "cut-volley", AT(cuts_volley), REALS, 1 },
    { "beside-middle", AT(far_out), REALS, 1 },
    { "beside-middle", AT(swing.suits.beside_middle), REALS, 1 },
    { "court-most", AT(most_x), REALS, 2 },
    { "last-moment", AT(last_moment), TICKS, 1 },
    { "leaves-line-before", AT(leaves_line_before), TICKS, 1 },
    { "gives-up-far-ball", AT(early_end), TICKS, 1 },

    { "calm-high", AT(temper[TEMPER_CALM].high), REALS, 3 },
    { "calm-medium", AT(temper[TEMPER_CALM].medium), REALS, 3 },
    { "calm-low", AT(temper[TEMPER_CALM].low), REALS, 3 },
    { "usual-high", AT(temper[TEMPER_USUAL].high), REALS, 3 },
    { "usual-medium", AT(temper[TEMPER_USUAL].medium), REALS, 3 },
    { "usual-low", AT(temper[TEMPER_USUAL].low), REALS, 3 },
    { "fiery-high", AT(temper[TEMPER_FIERY].high), REALS, 3 },
    { "fiery-medium", AT(temper[TEMPER_FIERY].medium), REALS, 3 },
    { "fiery-low", AT(temper[TEMPER_FIERY].low), REALS, 3 },
};
#undef AT

enum { FIELDS = sizeof FIELD / sizeof *FIELD };

// ---- reading what is said ----

static bool read_box(const Said *s, Box *to)
{
    float side[4];
    if (!read_reals(s, 4, side)) return false;
    *to = (Box){ .x_least = side[0], .x_most = side[1], .z_least = side[2], .z_most = side[3] };
    return true;
}

static bool read_curve_of_build(Memory *memory, Said *s, Line to[BUILDS])
{
    float build;
    return read_at(s, 0, BUILDS - 1, &build) && build == floorf(build) && read_curve(memory, s, &to[(int)build]);
}

static bool read_serve(Rules *k, Said *s)
{
    if (!s->count || k->curves == MOST_CURVES) return false;
    ServeCurve *serve = &k->curve[k->curves++];
    serve->name = name_sum(s->word[0]);
    return read_curve(&k->memory, &(Said){ s->word + 1, s->count - 1 }, &serve->timing);
}

static bool read_way_to_run(const Said *s, RunRule *to)
{
    const struct {
        const char *word;
        bool *is;
    } known[] = {
        { "round", &to->is_around },
        { "volleys", &to->may_volley },
        { "smash", &to->is_smash },
        { "only-forehand", &to->forehand_only },
        { "only-backhand", &to->backhand_only },
    };

    const int count = sizeof known / sizeof *known;
    if (s->count < 2 || !read_reals(&(Said){ s->word, 2 }, 2, &to->most)) return false;
    for (int i = 2; i < s->count; ++i) {
        int j = 0;
        while (j < count && strcmp(known[j].word, s->word[i])) ++j;
        if (j == count) return false;
        *known[j].is = true;
    }
    return true;
}

static bool read_field(Rules *k, const Field *f, Said s)
{
    void *const to = (char *)k + f->place;
    switch (f->kind) {
    case REALS: return read_reals(&s, f->count, to);
    case TICKS: return read_ticks(&s, f->count, to);
    case FLAG: return read_flag(&s, to);
    case BOX: return read_box(&s, to);
    case BY_BUILD: return s.count <= BUILDS && read_reals(&s, s.count, to);
    case CURVE: return read_curve(&k->memory, &s, to);
    case CURVES: return read_curve_of_build(&k->memory, &s, to);
    case SURFACE: return read_surface(&k->memory, &s, to);
    case SERVES: return read_serve(k, &s);
    case WAY_TO_RUN: return read_way_to_run(&s, to);
    }
    return false;
}

static bool may_come_again(FieldKind kind) { return kind == CURVES || kind == SURFACE || kind == SERVES; }

bool read_tuning(Rules *k, Text file, char trouble[LONGEST_TROUBLE])
{
    Reading r = begin_reading("tuning.txt", file, trouble);
    bool is_said[FIELDS] = { false };
    for (Next is; (is = next_said(&r)) != NEXT_END;) {
        if (is == NEXT_BAD) return false;
        bool is_known = false;
        for (int i = 0; i < FIELDS; ++i) { // some numbers are needed in two places
            if (strcmp(FIELD[i].name, r.w.word[0])) continue;
            is_known = true;
            if (is_said[i] && !may_come_again(FIELD[i].kind)) return wrong(&r, "is there twice");
            is_said[i] = true;
            if (!read_field(k, &FIELD[i], (Said){ r.w.word + 1, r.w.count - 1 })) return wrong(&r, "cannot be that");
        }
        if (!is_known) return wrong(&r, "is not known here");
    }
    for (int i = 0; i < FIELDS; ++i)
        if (!is_said[i]) return lacks(&r, FIELD[i].name, "is missing");
    return true;
}
