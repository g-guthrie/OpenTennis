// The numbers of the nine strokes from the ground: slice, topspin and flat, each with finesse, usual and with power. What they mean
// is in shots.h, what is made of them in strokes.c. They are the original's; change them as you like.
#include "shots.h"

// What a hard ball is good for when he can counter.
static const Counter COUNTER_FLAT_FINESSE = {
    .timing = CURVE(-1,0, -0.1,0.2, 0,1, 0.1,0.2, 1,0),
    .timing_skilled = CURVE(-1,0, -0.2,0.4, 0,1, 0.2,0.4, 1,0),
    .pace_lost = CURVE(50,0.7, 65,0.8),
    .pace_kept = CURVE(50,0.9, 65,1),
};
static const Counter COUNTER_FLAT_MEDIUM = {
    .timing = CURVE(-1,0, -0.1,0.2, 0,1, 0.1,0.2, 1,0),
    .timing_skilled = CURVE(-1,0, -0.2,0.4, 0,1, 0.2,0.4, 1,0),
    .pace_lost = CURVE(40,0.8, 60,0.9),
    .pace_kept = CURVE(40,0.9, 60,1),
};

const GroundStroke SLICE_WITH_FINESSE = {
    .aim = {
        .ease = {
            .height = CURVE(50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.2 },
            .usual = 0.8, .stretched = { -0.5, -0.3 }, .half_volley = { -0.4, -0.2 },
            .low_slice = CURVE(50,-0.3, 100,-0.2, 120,0), .run = { -0.1, -0.5, 3, 6 }, .by_height = true,
            .topspin = -0.2, .wide = CURVE(-500,-0.2, -400,0, 400,0, 500,-0.2),
        },
        .timing = {
            .hard = CURVE(-1,0, -0.6,0.1, -0.2,0.3, -0.05,0.5, 0,0.8, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .nearly_usual = CURVE(-0.4,0.7, -0.1,0.8, 0,1, 0.1,0.8, 1,0.2),
            .usual = CURVE(-0.4,0.8, -0.1,0.85, 0,1, 0.1,0.8, 0.4,0.7, 1,0.6),
            .easy = CURVE(-1,0.9, -0.2,0.95, -0.05,1, 0.05,1, 0.2,0.9, 1,0.8),
        },
        .planted = { 0.1, 0.1 },
        .is_finesse = true, .talents = { .inside_out = 0.2, .slices = 0.2, .leads = 0.2, .approach = 0.2, .game_point = 0.2 },
        .steps = { { 0.3, 0.5, 0.7, 0.9 }, { 0.3, 0.5, 0.7, 0.9 } },
        .well_struck = CURVE(0.5,0, 1,1),
        .scatter = { { 600, 300, 100 }, { 600, 200, 50 } },
    },
    .faults = {
        .ease = {
            .height = CURVE(0,-0.4, 50,-0.3, 60,0),
            .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.6) }, .speed = { 30, 60, -0.4 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.3, -0.1 },
            .tired = CURVE(0,-0.2, 0.2,0), .leads = 0.4, .run = { 0, -0.4, 4, 6 },
        },
        .timing = {
            .hard = CURVE(-1,0.1, -0.4,0.05, -0.2,0, 0.2,0, 0.4,0.2, 1,0.4),
            .easy = CURVE(-1,0.05, -0.8,0, 0.8,0, 1,0.1),
            .hard_skilled = CURVE(-1,0.1, -0.6,0.05, -0.3,0, 0.3,0, 0.6,0.15, 1,0.3),
            .easy_skilled = CURVE(-1,0.05, -0.8,0, 0.8,0, 1,0.1),
        },
        .long_rally = &STEADIER, .out_from = 0.05, .beyond = &BEYOND_A_LITTLE,
    },
    .power = {
        .ease = {
            .height = CURVE(0,-0.3, 50,-0.1, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .late_only = true, .speed = { 30, 60, -0.1 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.3, -0.1 },
            .tired = CURVE(0,-0.1, 0.2,0), .run = { -0.1, -0.6, 3, 6 }, .topspin = -0.2,
        },
        .timing = {
            .hard = CURVE(-1,0, -0.6,0.1, -0.2,0.3, -0.05,0.6, 0,0.9, 0.05,0.6, 0.2,0.3, 0.6,0.1, 1,0),
            .nearly_usual = CURVE(-1,0.6, -0.2,0.8, 0,1, 0.2,0.8, 1,0.2),
            .usual = CURVE(-1,0.8, -0.2,0.9, 0,1, 1,0.5),
            .easy = CURVE(-1,0.7, -0.2,0.8, 0,1, 0.2,0.8, 1,0.6),
        },
        .counter = &COUNTER_SLICE,
        .approach = 0.15,
        .strength = { 0.1, 0.9, CURVE(0,0.7, 1,1) },
    },
};

const GroundStroke TOPSPIN_WITH_FINESSE = {
    .aim = {
        .ease = {
            .height = CURVE(50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.4 },
            .usual = 0.8, .stretched = { -0.5, -0.3 }, .half_volley = { -0.4, -0.2 },
            .low_slice = CURVE(50,-0.3, 100,-0.2, 120,0), .run = { -0.1, -0.5, 3, 6 }, .by_height = true,
            .topspin = -0.2, .wide = CURVE(-500,-0.2, -400,0, 400,0, 500,-0.2),
        },
        .timing = {
            .hard = CURVE(-1,0, -0.6,0.1, -0.2,0.3, -0.05,0.5, 0,0.8, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .nearly_usual = CURVE(-0.4,0.8, -0.1,0.9, 0,1, 0.1,0.9, 0.6,0.8, 1,0.7),
            .usual = CURVE(-0.4,0.8, -0.1,0.85, 0,1, 0.1,0.85, 0.6,0.8, 1,0.7),
            .easy = CURVE(-1,0.9, -0.2,0.95, -0.05,1, 0.05,1, 0.4,0.9, 1,0.8),
        },
        .planted = { 0.1, 0.1 },
        .is_finesse = true, .dips = true, .talents = { .inside_out = 0.2, .topspins = 0.1, .leads = 0.1, .approach = 0.1, .game_point = 0.1 },
        .steps = { { 0.3, 0.5, 0.7, 0.9 }, { 0.3, 0.5, 0.7, 0.9 } },
        .well_struck = CURVE(0.5,0, 1,1),
        .scatter = { { 600, 300, 100 }, { 600, 200, 50 } },
    },
    .faults = {
        .ease = {
            .height = CURVE(0,-0.4, 5,-0.3, 50,-0.3, 50,-0.3, 60,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.6) }, .speed = { 30, 60, -0.5 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.3, -0.1 },
            .tired = CURVE(0,-0.2, 0.2,0), .leads = 0.4, .run = { 0, -0.4, 4, 6 },
        },
        .timing = {
            .hard = CURVE(-1,0.2, -0.4,0.1, -0.2,0, 0.2,0, 0.4,0.2, 1,0.4),
            .easy = CURVE(-1,0.05, -0.8,0, 0.8,0, 1,0.1),
            .hard_skilled = CURVE(-1,0.1, -0.6,0.05, -0.3,0, 0.3,0, 0.6,0.15, 1,0.3),
            .easy_skilled = CURVE(-1,0.05, -0.8,0, 0.8,0, 1,0.1),
        },
        .long_rally = &STEADIER, .out_from = 0.05, .beyond = &BEYOND_A_LITTLE,
    },
    .power = {
        .ease = {
            .height = CURVE(0,-0.3, 50,-0.1, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .late_only = true, .speed = { 30, 60, -0.1 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.3, -0.1 },
            .tired = CURVE(0,-0.1, 0.2,0), .run = { -0.1, -0.6, 3, 6 }, .topspin = -0.2,
        },
        .timing = {
            .hard = CURVE(-1,0, -0.6,0.1, -0.2,0.3, -0.05,0.6, 0,0.9, 0.05,0.6, 0.2,0.3, 0.6,0.1, 1,0),
            .nearly_usual = CURVE(-1,0.6, -0.2,0.8, 0,1, 0.2,0.8, 1,0.2),
            .usual = CURVE(-1,0.8, -0.2,0.9, 0,1, 1,0.5),
            .easy = CURVE(-1,0.85, -0.2,0.9, 0,1, 1,0.5),
        },
        .approach = 0.15,
        .strength = { 0.1, 0.9, CURVE(0,0.7, 1,1) }, .puts_away_from = 0.8,
    },
};

const GroundStroke FLAT_WITH_FINESSE = {
    .aim = {
        .ease = {
            .height = CURVE(50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.4 },
            .usual = 0.8, .stretched = { -0.5, -0.3 }, .half_volley = { -0.4, -0.2 },
            .low_slice = CURVE(50,-0.3, 100,-0.2, 120,0), .run = { -0.1, -0.5, 3, 6 }, .by_height = true,
            .topspin = -0.2, .wide = CURVE(-500,-0.2, -400,0, 400,0, 500,-0.2),
        },
        .timing = {
            .hard = CURVE(-1,0, -0.6,0.1, -0.2,0.3, -0.05,0.5, 0,0.8, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .usual = CURVE(-1,0.8, -0.4,0.85, -0.1,0.9, 0,1, 0.1,0.9, 0.6,0.85, 1,0.7),
            .easy = CURVE(-1,0.9, -0.2,0.95, -0.05,1, 0.05,1, 0.4,0.95, 1,0.8),
        },
        .planted = { 0.05, 0.1 },
        .is_finesse = true, .talents = { .inside_out = 0.2, .leads = 0.1, .approach = 0.1, .game_point = 0.1 },
        .steps = { { 0.3, 0.5, 0.7, 0.9 }, { 0.3, 0.5, 0.7, 0.9 } },
        .well_struck = CURVE(0.5,0, 1,1),
        .scatter = { { 600, 300, 100 }, { 600, 200, 50 } },
    },
    .faults = {
        .ease = {
            .height = CURVE(0,-0.5, 50,-0.4, 60,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.6) }, .speed = { 40, 60, -0.6 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.4, -0.2 },
            .tired = CURVE(0,-0.2, 0.2,0), .leads = 0.4, .run = { 0, -0.4, 4, 6 },
        },
        .timing = {
            .hard = CURVE(-1,0.2, -0.4,0.1, -0.2,0, 0.2,0, 0.4,0.2, 1,0.4),
            .easy = CURVE(-1,0.05, -0.8,0, 0.8,0, 1,0.1),
            .hard_skilled = CURVE(-1,0.1, -0.6,0.05, -0.3,0, 0.3,0, 0.6,0.15, 1,0.3),
            .easy_skilled = CURVE(-1,0.05, -0.8,0, 0.8,0, 1,0.1),
        },
        .long_rally = &STEADIER, .out_from = 0.05, .beyond = &BEYOND_A_LITTLE,
    },
    .power = {
        .ease = {
            .height = CURVE(0,-0.4, 50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .late_only = true, .speed = { 30, 60, -0.1 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.4, -0.2 },
            .tired = CURVE(0,-0.2, 0.2,0), .run = { -0.1, -0.6, 3, 6 }, .topspin = -0.2,
        },
        .timing = {
            .hard = CURVE(-1,0, -0.6,0.1, -0.2,0.3, -0.05,0.6, 0,0.9, 0.05,0.6, 0.2,0.3, 0.6,0.1, 1,0),
            .nearly_usual = CURVE(-1,0.5, -0.6,0.6, -0.2,0.8, 0,1, 0.2,0.8, 1,0.2),
            .usual = CURVE(-1,0.8, -0.2,0.9, 0,1, 1,0.5),
            .easy = CURVE(-1,0.85, -0.2,0.9, 0,1, 1,0.5),
        },
        .counter = &COUNTER_FLAT_FINESSE,
        .approach = 0.15,
        .strength = { 0.1, 0.9, CURVE(0,0.7, 1,1) }, .puts_away_from = 0.7,
    },
};

const GroundStroke SLICE_USUAL = {
    .aim = {
        .ease = {
            .height = CURVE(0,-0.4, 50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.4 },
            .usual = 0.8, .stretched = { -0.4, -0.2 }, .half_volley = { -0.4, -0.2, -0.3, -0.1 },
            .low_slice = CURVE(50,-0.3, 100,-0.2, 120,0), .run = { -0.1, -0.5, 3, 6 }, .topspin = -0.2,
            .wide = CURVE(-500,-0.2, -400,0, 400,0, 500,-0.2),
        },
        .timing = {
            .hard = CURVE(-0.6,0.2, -0.2,0.3, -0.05,0.5, 0,0.7, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .usual = CURVE(-0.4,0.7, -0.1,0.8, 0,1, 0.1,0.8, 0.4,0.6, 1,0.4),
            .easy = CURVE(-1,0.8, -0.2,0.9, -0.05,1, 0.05,1, 0.2,0.8, 1,0.7),
        },
        .planted = { 0.05, 0.05 },
        .talents = { .inside_out = 0.2, .slices = 0.15, .leads = 1, .approach = 0.1, .on_a_run = 0.1 },
        .steps = { { 0.3, 0.55, 0.75, 0.9 }, { 0.3, 0.5, 0.7, 0.9 } },
        .well_struck = CURVE(0.5,0, 1,1),
        .scatter = { { 500, 200, 100 }, { 400, 100, 50 } },
    },
    .faults = {
        .ease = {
            .height = CURVE(0,-0.4, 40,-0.3, 50,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.6) }, .speed = { 40, 60, -0.5 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.4, -0.2 },
            .tired = CURVE(0,-0.2, 0.2,0), .leads = 0.4,
        },
        .timing = {
            .hard = CURVE(-0.6,0.1, -0.3,0, 0.3,0, 0.6,0.2),
            .easy = CURVE(0.9,0, 1,0.1),
            .hard_skilled = CURVE(-0.8,0.1, -0.4,0, 0.4,0, 0.8,0.2),
            .easy_skilled = CURVE(0.9,0, 1,0.1),
        },
        .long_rally = &STEADIER, .out_from = 0.1, .beyond = &BEYOND_A_LITTLE,
    },
    .power = {
        .ease = {
            .height = CURVE(0,-0.3, 50,-0.1, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.2 },
            .usual = 0.8, .stretched = { -0.4, -0.2 }, .half_volley = { -0.3, -0.1 },
            .tired = CURVE(0,-0.1, 0.2,0), .low_slice = CURVE(0,-0.3, 60,-0.2, 100,-0.15, 120,0),
            .run = { -0.1, -0.4, 3, 6 }, .topspin = -0.2,
        },
        .timing = {
            .hard = CURVE(-1,0, -0.6,0.3, -0.2,0.5, 0,0.9, 0.2,0.5, 0.6,0.3, 1,0),
            .nearly_usual = CURVE(-1,0.6, -0.6,0.65, -0.4,0.7, -0.1,0.9, 0,1, 0.1,0.9, 0.4,0.7, 1,0.4),
            .usual = CURVE(-1,0.7, -0.2,0.9, 0,1, 0.2,0.9, 1,0.6),
            .easy = CURVE(-1,0.9, -0.2,0.95, 0,1, 0.2,0.9, 1,0.8),
        },
        .counter = &COUNTER_SLICE,
        .on_a_run = 0.2, .on_a_run_adds = CURVE(0.2,100, 0.3,200, 1,500),
        .strength = { 0.9, 0.1, CURVE(0,0.75, 1,1) },
    },
};

const GroundStroke TOPSPIN_USUAL = {
    .aim = {
        .ease = {
            .height = CURVE(50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.4 },
            .usual = 0.8, .stretched = { -0.4, -0.2 }, .half_volley = { -0.4, -0.2, -0.3, -0.1 },
            .low_slice = CURVE(50,-0.3, 100,-0.2, 120,0), .run = { -0.1, -0.4, 3, 6 }, .topspin = -0.2,
            .wide = CURVE(-500,-0.2, -400,0, 400,0, 500,-0.2),
        },
        .timing = {
            .hard = CURVE(-0.6,0.2, -0.2,0.3, -0.05,0.5, 0,0.7, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .usual = CURVE(-0.4,0.7, -0.1,0.8, 0,1, 0.1,0.8, 0.4,0.6, 1,0.4),
            .easy = CURVE(-1,0.8, -0.2,0.9, -0.05,1, 0.05,1, 0.2,0.8, 1,0.7),
        },
        .planted = { 0.05, 0.05 },
        .talents = { .inside_out = 0.2, .inside_out_by_topspin = true, .topspins = 0.1, .leads = 0.1, .approach = 0.1, .on_a_run = 0.1 },
        .steps = { { 0.3, 0.55, 0.75, 0.9 }, { 0.3, 0.5, 0.7, 0.9 } },
        .well_struck = CURVE(0.5,0, 1,1),
        .scatter = { { 500, 200, 100 }, { 400, 100, 50 } },
    },
    .faults = {
        .ease = {
            .height = CURVE(0,-0.4, 50,-0.3, 60,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .speed = { 40, 60, -0.6 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.4, -0.2 },
            .tired = CURVE(0,-0.2, 0.2,0), .leads = 0.4,
        },
        .timing = {
            .hard = CURVE(-1,0.4, -0.4,0.2, -0.2,0, 0.2,0, 0.4,0.25, 1,0.5),
            .easy = CURVE(-1,0.2, -0.9,0, 0.9,0, 1,0.1),
            .hard_skilled = CURVE(-1,0.3, -0.6,0.15, -0.3,0, 0.3,0, 0.6,0.2, 1,0.4),
            .easy_skilled = CURVE(-1,0.1, -0.9,0, 0.9,0, 1,0.05),
        },
        .long_rally = &STEADIER, .out_from = 0.1, .beyond = &BEYOND_A_LITTLE,
    },
    .power = {
        .ease = {
            .height = CURVE(0,-0.3, 50,-0.1, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.2 },
            .usual = 0.8, .stretched = { -0.4, -0.2 }, .half_volley = { -0.3, -0.1 },
            .tired = CURVE(0,-0.1, 0.2,0), .low_slice = CURVE(0,-0.3, 60,-0.2, 100,-0.1, 120,0),
            .run = { -0.1, -0.4, 3, 6 }, .topspin = -0.2,
        },
        .timing = {
            .hard = CURVE(-1,0, -0.6,0.1, -0.2,0.3, -0.05,0.5, 0,0.6, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .nearly_usual = CURVE(-1,0.6, -0.6,0.65, -0.4,0.7, -0.1,0.9, 0,1, 0.1,0.9, 0.4,0.7, 1,0.4),
            .usual = CURVE(-1,0.6, -0.2,0.8, 0,1, 0.2,0.8, 1,0.5),
            .easy = CURVE(-1,0.9, -0.2,0.95, 0,1, 0.2,0.9, 1,0.8),
        },
        .on_a_run = 0.2, .on_a_run_adds = CURVE(0.2,100, 0.3,200, 1,500),
        .strength = { 0.9, 0.1, CURVE(0,0.75, 1,1) }, .puts_away_from = 0.9,
    },
};

const GroundStroke FLAT_USUAL = {
    .aim = {
        .ease = {
            .height = CURVE(0,-0.3, 50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.4 },
            .usual = 0.8, .stretched = { -0.4, -0.2 }, .half_volley = { -0.4, -0.2, -0.3, -0.1 },
            .low_slice = CURVE(50,-0.3, 100,-0.2, 120,0), .run = { -0.1, -0.5, 3, 6 }, .topspin = -0.2,
            .wide = CURVE(-500,-0.2, -400,0, 400,0, 500,-0.2),
        },
        .timing = {
            .hard = CURVE(-0.6,0.2, -0.2,0.3, -0.05,0.5, 0,0.7, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .usual = CURVE(-0.4,0.7, -0.1,0.8, 0,1, 0.1,0.8, 0.4,0.6, 1,0.4),
            .easy = CURVE(-1,0.8, -0.2,0.9, -0.05,1, 0.05,1, 0.2,0.8, 1,0.7),
        },
        .planted = { 0.05, 0.05 },
        .talents = { .inside_out = 0.2, .leads = 0.1, .approach = 0.1, .on_a_run = 0.1 },
        .steps = { { 0.3, 0.55, 0.75, 0.9 }, { 0.2, 0.5, 0.7, 0.9 } },
        .well_struck = CURVE(0.5,0, 1,1),
        .scatter = { { 500, 200, 100 }, { 400, 100, 50 } },
    },
    .faults = {
        .ease = {
            .height = CURVE(0,-0.5, 50,-0.4, 60,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.6) }, .speed = { 40, 60, -0.6 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.5, -0.3 },
            .tired = CURVE(0,-0.2, 0.2,0), .leads = 0.4,
        },
        .timing = {
            .hard = CURVE(-1,0.4, -0.4,0.2, -0.2,0, 0.2,0, 0.4,0.25, 1,0.5),
            .easy = CURVE(-1,0.2, -0.9,0, 0.9,0, 1,0.1),
            .hard_skilled = CURVE(-1,0.3, -0.6,0.15, -0.3,0, 0.3,0, 0.6,0.2, 1,0.4),
            .easy_skilled = CURVE(-1,0.1, -0.9,0, 0.9,0, 1,0.05),
        },
        .long_rally = &STEADIER, .out_from = 0.1, .beyond = &BEYOND_A_LITTLE,
    },
    .power = {
        .ease = {
            .height = CURVE(0,-0.3, 50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.2 },
            .usual = 0.8, .stretched = { -0.4, -0.2 }, .half_volley = { -0.4, -0.2 },
            .tired = CURVE(0,-0.1, 0.2,0), .low_slice = CURVE(0,-0.3, 100,-0.1, 120,0),
            .run = { -0.1, -0.4, 3, 6 }, .topspin = -0.2,
        },
        .timing = {
            .hard = CURVE(-1,0, -0.6,0.1, -0.2,0.3, -0.05,0.5, 0,0.6, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .usual = CURVE(-1,0.4, -0.6,0.55, -0.4,0.6, -0.1,0.7, 0,1, 0.1,0.7, 1,0.4),
            .easy = CURVE(-1,0.9, -0.2,0.95, 0,1, 0.2,0.95, 1,0.8),
        },
        .counter = &COUNTER_FLAT_MEDIUM,
        .on_a_run = 0.1, .on_a_run_adds = CURVE(0,0, 1,1),
        .strength = { 0.9, 0.1, CURVE(0,0.75, 1,1) }, .is_tamed = true, .puts_away_from = 0.85,
    },
};

const GroundStroke SLICE_WITH_POWER = {
    .aim = {
        .ease = {
            .height = CURVE(0,-0.4, 50,-0.3, 80,0, 200,0, 250,-0.2),
            .inviting = { 1200, 1000, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .speed = { 40, 60, -0.3 },
            .usual = 0.8, .stretched = { -0.5, -0.3 }, .half_volley = { -0.4, -0.2, -0.3, -0.1 },
            .tired = CURVE(0,-0.1, 0.2,0), .low_slice = CURVE(50,-0.3, 100,-0.2, 120,0),
            .run = { -0.1, -0.4, 3, 6 }, .full_charge = -0.05, .topspin = -0.1,
            .wide = CURVE(-500,-0.285, -400,0, 400,0, 500,-0.25),
        },
        .timing = {
            .hard = CURVE(-0.6,0.2, -0.2,0.3, -0.05,0.5, 0,0.7, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .usual = CURVE(-1,0.6, -0.4,0.7, -0.1,0.9, 0,1, 0.1,0.8, 0.4,0.6, 1,0.4),
            .easy = CURVE(-1,0.9, -0.2,0.95, -0.05,1, 0.05,1, 0.2,0.95, 1,0.9),
        },
        .talents = { .inside_out = 0.1, .wrong_foot = 0.1, .slices = 0.1, .leads = 0.1, .approach = 0.1, .on_a_run = 0.1 },
        .steps = { { 0.3, 0.55, 0.75, 0.9 }, { 0.2, 0.5, 0.7, 0.9 } },
        .well_struck = CURVE(0.4,0, 0.8,1),
        .scatter = { { 400, 200, 30 }, { 200, 100, 100 } },
    },
    .faults = {
        .ease = {
            .height = CURVE(0,-0.4, 50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.3, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 30, 60, -0.6 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.4, -0.2 },
            .tired = CURVE(0,-0.3, 0.2,-0.1, 0.4,0), .leads = 0.4,
            .low_slice = CURVE(50,-0.3, 80,-0.2, 120,0), .run = { 0, -0.5, 3, 6 }, .full_charge = -0.1,
        },
        .timing = {
            .hard = CURVE(-0.4,0.2, -0.2,0.1, -0.1,0, 0.1,0, 0.2,0.2, 0.4,0.4),
            .easy = CURVE(-0.6,0.05, -0.2,0, 0.2,0, 0.4,0.1),
            .hard_skilled = CURVE(-0.4,0.1, -0.2,0.05, -0.1,0, 0.1,0, 0.2,0.1, 0.4,0.2),
            .easy_skilled = CURVE(0.2,0, 0.4,0.05),
        },
        .by_charge = true, .long_rally = &STEADIER_TILL_15, .out_from = 0.15, .beyond = &BEYOND_SOON,
    },
    .power = {
        .ease = {
            .height = CURVE(0,-0.2, 50,-0.1, 80,0),
            .inviting = { 1300, 1100, 0.3, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.2 },
            .usual = 0.7, .stretched = { -0.4, -0.2 }, .half_volley = { -0.3, -0.1, -0.2, -0.1 },
            .low_slice = CURVE(50,-0.3, 80,-0.2, 120,0), .topspin = -0.2,
        },
        .full = &(const FullHit){
            .hard = CURVE(-1,0.1, -0.6,0.2, -0.3,0.4, -0.05,0.8, 0,1, 0.05,0.8, 0.3,0.4, 0.6,0.2, 1,0),
            .easy = CURVE(-1,0.4, -0.5,0.5, -0.2,0.7, 0,1, 0.2,0.7, 0.4,0.5, 1,0.4),
            .charged = { 0.8, 0.8 }, .timed = { 0.2, 0.2 }, .planted = 0.1, .slices = 0.4,
        },
        .approach = 0.15,
        .strength = { 0.2, 0.8, CURVE(0,0.7, 1,1) },
    },
};

const GroundStroke TOPSPIN_WITH_POWER = {
    .aim = {
        .ease = {
            .height = CURVE(0,-0.4, 50,-0.3, 80,0, 200,0, 250,-0.2),
            .inviting = { 1200, 1000, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.3 },
            .usual = 0.8, .stretched = { -0.4, -0.2 }, .half_volley = { -0.4, -0.2, -0.3, -0.1 },
            .low_slice = CURVE(50,-0.3, 100,-0.2, 120,0), .run = { -0.1, -0.4, 3, 6 }, .full_charge = -0.1,
            .topspin = -0.15, .wide = CURVE(-500,-0.25, -400,0, 400,0, 500,-0.25),
        },
        .timing = {
            .hard = CURVE(-0.6,0.2, -0.2,0.3, -0.05,0.5, 0,0.6, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .usual = CURVE(-1,0.6, -0.4,0.7, -0.1,0.9, 0,1, 0.1,0.8, 0.4,0.6, 1,0.5),
            .easy = CURVE(-1,0.8, -0.2,0.9, -0.05,1, 0.05,1, 0.2,0.9, 1,0.6),
        },
        .puts_away = 0.2,
        .talents = { .inside_out = 0.2, .wrong_foot = 0.1, .topspins = 0.1, .leads = 0.1, .approach = 0.1, .on_a_run = 0.1 },
        .steps = { { 0.3, 0.55, 0.75, 0.9 }, { 0.2, 0.5, 0.7, 0.9 } },
        .well_struck = CURVE(0.4,0, 0.8,1),
        .scatter = { { 400, 200, 30 }, { 200, 100, 100 } },
    },
    .faults = {
        .ease = {
            .height = CURVE(0,-0.4, 50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.6 },
            .usual = 0.8, .stretched = { -0.8, -0.2 }, .half_volley = { -0.2, -0.1 },
            .tired = CURVE(0,-0.3, 0.2,-0.1, 0.4,0), .leads = 0.4,
            .low_slice = CURVE(50,-0.3, 80,-0.2, 120,0), .run = { 0, -0.5, 3, 6 }, .full_charge = -0.1,
        },
        .timing = {
            .hard = CURVE(-0.6,0.5, -0.3,0.2, -0.1,0.1, 0,0, 0.1,0.1, 0.3,0.2, 0.6,1),
            .easy = CURVE(-1,0.2, -0.6,0.1, -0.3,0, 0.3,0, 0.6,0.2, 1,0.4),
            .hard_skilled = CURVE(-0.6,0.3, -0.3,0.1, -0.1,0, 0.1,0, 0.3,0.1, 0.6,0.6),
            .easy_skilled = CURVE(-1,0.1, -0.6,0.05, -0.3,0, 0.3,0, 0.6,0.1, 1,0.2),
        },
        .by_charge = true, .long_rally = &STEADIER_TILL_15, .out_from = 0.15, .beyond = &BEYOND_SOON,
    },
    .power = {
        .ease = {
            .height = CURVE(0,-0.2, 50,-0.1, 80,0),
            .inviting = { 1300, 1100, 0.3, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.2 },
            .usual = 0.7, .stretched = { -0.4, -0.2 }, .half_volley = { -0.3, -0.1, -0.2, -0.1 },
            .low_slice = CURVE(50,-0.3, 80,-0.2, 120,0), .topspin = -0.2,
        },
        .full = &(const FullHit){
            .hard = CURVE(-1,0.2, -0.6,0.3, -0.2,0.6, -0.05,0.8, 0,1, 0.05,0.7, 0.2,0.4, 0.6,0.1, 1,0),
            .easy = CURVE(-1,0.5, -0.4,0.6, -0.2,0.75, 0,1, 0.2,0.75, 0.4,0.6, 1,0.3),
            .charged = { 0.8, 0.9 }, .timed = { 0.2, 0.1 }, .topspins = 0.4, .passes = true,
        },
        .approach = 0.15,
        .strength = { 0.4, 0.6, CURVE(0,0.75, 1,1) }, .puts_away_from = 0.9,
    },
};

const GroundStroke FLAT_WITH_POWER = {
    .aim = {
        .ease = {
            .height = CURVE(0,-0.4, 50,-0.3, 80,0),
            .inviting = { 1200, 1000, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.3 },
            .usual = 0.8, .stretched = { -0.4, -0.2 }, .half_volley = { -0.4, -0.2, -0.3, -0.1 },
            .low_slice = CURVE(50,-0.3, 100,-0.2, 120,0), .run = { -0.2, -0.5, 3, 6 }, .full_charge = -0.1,
            .topspin = -0.15, .wide = CURVE(-500,-0.25, -400,0, 400,0, 500,-0.25),
        },
        .timing = {
            .hard = CURVE(-0.6,0.2, -0.2,0.3, -0.05,0.5, 0,0.6, 0.05,0.5, 0.2,0.3, 0.6,0.1, 1,0),
            .usual = CURVE(-1,0.6, -0.4,0.7, -0.1,0.9, 0,1, 0.1,0.8, 0.4,0.6, 1,0.5),
            .easy = CURVE(-1,0.8, -0.2,0.9, -0.05,1, 0.05,1, 0.2,0.9, 1,0.6),
        },
        .puts_away = 0.2,
        .talents = { .inside_out = 0.1, .wrong_foot = 0.1, .leads = 0.1, .approach = 0.1, .on_a_run = 0.1, .late_in_the_match = 0.1 },
        .steps = { { 0.3, 0.55, 0.8, 0.9 }, { 0.2, 0.5, 0.7, 0.9 } },
        .well_struck = CURVE(0.4,0, 0.8,1),
        .scatter = { { 400, 200, 30 }, { 200, 100, 50 } },
    },
    .faults = {
        .ease = {
            .height = CURVE(0,-0.5, 50,-0.2, 80,0),
            .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.6 },
            .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.2, -0.1 },
            .tired = CURVE(0,-0.3, 0.2,-0.1, 0.4,0), .leads = 0.2,
            .low_slice = CURVE(50,-0.3, 80,-0.2, 120,0), .run = { 0, -0.5, 3, 6 }, .full_charge = -0.15, .puts_away = 0.4,
        },
        .timing = {
            .hard = CURVE(-0.6,0.5, -0.3,0.2, -0.1,0.1, 0,0, 0.1,0.1, 0.3,0.2, 0.6,1),
            .easy = CURVE(-1,0.1, -0.6,0.05, -0.3,0, 0.3,0, 0.6,0.2, 1,0.4),
            .hard_skilled = CURVE(-0.6,0.3, -0.3,0.1, -0.1,0, 0.1,0, 0.3,0.1, 0.6,0.6),
            .easy_skilled = CURVE(-1,0.1, -0.6,0.05, -0.3,0, 0.3,0, 0.6,0.1, 1,0.2),
        },
        .long_rally = &STEADIER_TILL_15, .out_from = 0.15, .beyond = &BEYOND_SOON,
    },
    .power = {
        .ease = {
            .height = CURVE(0,-0.2, 50,-0.1, 80,0),
            .inviting = { 1300, 1100, 0.3, CURVE(50,0, 110,1, 150,1, 200,0.7) }, .speed = { 40, 60, -0.2 },
            .usual = 0.7, .stretched = { -0.4, -0.2 }, .half_volley = { -0.4, -0.2, -0.3, -0.1 },
            .low_slice = CURVE(50,-0.3, 80,-0.2, 120,0), .topspin = -0.2,
        },
        .full = &(const FullHit){
            .hard = CURVE(-1,0.2, -0.6,0.3, -0.2,0.5, -0.05,0.8, 0,1, 0.05,0.7, 0.2,0.4, 0.6,0.1, 1,0),
            .easy = CURVE(-1,0.5, -0.4,0.6, -0.2,0.75, 0,1, 0.2,0.75, 0.4,0.6, 1,0.3),
            .charged = { 0.8, 0.8 }, .timed = { 0.05, 0.2 }, .passes = true,
        },
        .approach = 0.1,
        .strength = { 0.9, 0.1, CURVE(0,0.7, 0.55,0.8, 1,1) }, .is_tamed = true, .puts_away_from = 0.8, .most_without_strength = 0.825,
    },
};
