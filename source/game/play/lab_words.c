// Every lever of the new game: one line a lever, in the order and under the headings the page shows. Each says its name in a file, what
// it is, its unit, from where to where in which steps, and what is usual. A new lever is a line here and its place in lab.h.
#include "lab.h"

#include <stdio.h>
#include <string.h>

// clang-format off: read in columns

const char *const LAB_SHOT_NAME[LAB_SHOTS] = { "tap-flat", "tap-topspin", "tap-slice", "held-flat", "held-topspin", "held-slice" };

// ---- of each of the six shots ----

const LabWord LAB_WORD[LAB_NUMBERS] = {
    //                                                                                                                      tap: flat topspin slice  held: flat topspin slice

    // Speed and Flight
    [SPEED]             = { "speed",            "Speed and Flight",         "Speed",                                  "km/h", 60, 180, 1,       {    104,    104,     82,    128,    115,    108 } },
    [MOST_SPEED]        = { "most-speed",       "Speed and Flight",         "Never Faster Than",                      "km/h", 80, 250, 5,       {    185,    185,    185,    185,    185,    185 } },
    [SPEED_GAINS]       = { "speed-gains",      "Speed and Flight",         "Extra Strength Into Speed",              "%",    0, 300, 10,       {     80,     50,     60,     70,     50,     60 } },
    [CLEARANCE]         = { "clearance",        "Speed and Flight",         "Over the Net",                           "cm",   5, 300, 5,        {    128,    150,    190,     46,    164,     60 } },
    [SHORT_CLEARANCE]   = { "short-clearance",  "Speed and Flight",         "Over the Net, Aimed Short",              "cm",   5, 300, 5,        {     55,     90,     90,     40,    100,     34 } },
    [SPREAD_CLEARANCE]  = { "spread-clearance", "Speed and Flight",         "Height Over the Net Varies",                   "cm",   0, 60, 0.5,       {      5,      8,      8,      6,      7,    4.5 } },
    [FOLLOWS]           = { "follows",          "Speed and Flight",         "What Follows From the Rest",             "",     0, 2, 1,          { SPEED_FOLLOWS, SPEED_FOLLOWS, SPEED_FOLLOWS, SPEED_FOLLOWS, SPEED_FOLLOWS, SPEED_FOLLOWS } },
    [BORROWS]           = { "borrows",          "Speed and Flight",         "Takes of Their Speed",                   "%",    0, 80, 1,         {     41,      0,      5,      0,      0,      0 } },

    // Spin and Bounce
    [SPIN]              = { "spin",             "Spin and Bounce",          "Topspin (Below 0: Slice)",               "rpm",  -5500, 5500, 50,  {   1200,   2700,  -2400,   1100,   3200,  -3000 } },
    [SPIN_GAINS]        = { "spin-gains",       "Spin and Bounce",          "Extra Strength Into Spin",               "%",    0, 600, 10,       {     50,    400,    300,    100,    380,    250 } },
    [SIDESPIN]          = { "sidespin",         "Spin and Bounce",          "Sidespin, Bending Outward",              "rpm",  -3000, 3000, 50,  {      0,      0,      0,      0,      0,      0 } },
    [SIDE_KICK]         = { "side-kick",        "Spin and Bounce",          "Kicks Aside Off the Bounce",             "%",    0, 300, 10,       {    100,    100,    100,    100,    100,    100 } },
    [BOUNCE]            = { "bounce",           "Spin and Bounce",          "Bounce Height",                          "%",    50, 150, 1,       {    100,    100,     98,    100,    110,     72 } },
    [SKID]              = { "skid",             "Spin and Bounce",          "Speed Off the Bounce",                   "%",    70, 130, 1,       {    100,    100,     96,    100,    100,    106 } },
    [SPIN_KEPT]         = { "spin-kept",        "Spin and Bounce",          "Spin Kept After the Bounce",             "%",    0, 200, 5,        {    100,    100,    100,    100,    100,    100 } },

    // Where It Comes Down
    [DEEP_DEPTH]        = { "deep-depth",       "Where It Comes Down",      "Aimed Deep: Depth",                      "cm",   700, 1185, 5,     {   1100,   1035,   1040,   1080,   1125,   1080 } },
    [DEEP_SIDE]         = { "deep-side",        "Where It Comes Down",      "Aimed Deep: Side",                       "cm",   0, 405, 5,        {    360,    356,    305,    328,    315,    335 } },
    [MIDDLE_DEPTH]      = { "middle-depth",     "Where It Comes Down",      "Aimed Sideways: Depth",                  "cm",   400, 1185, 5,     {    930,    800,    900,    900,    930,    930 } },
    [MIDDLE_SIDE]       = { "middle-side",      "Where It Comes Down",      "Aimed Sideways: Side",                   "cm",   0, 405, 5,        {    370,    370,    300,    335,    320,    340 } },
    [SHORT_DEPTH]       = { "short-depth",      "Where It Comes Down",      "Aimed Short: Depth",                     "cm",   250, 1000, 5,     {    485,    400,    700,    615,    500,    525 } },
    [SHORT_SIDE]        = { "short-side",       "Where It Comes Down",      "Aimed Short: Side",                      "cm",   0, 405, 5,        {    345,    375,    300,    320,    330,    325 } },
    [FREE_DEPTH]        = { "free-depth",       "Where It Comes Down",      "No Direction Pressed: Depth",            "cm",   400, 1185, 5,     {   1030,    917,    962,    990,   1027,   1017 } },
    [WIDE_SHORT]        = { "wide-short",       "Where It Comes Down",      "Deep and Wide: Shorter By",              "cm",   0, 400, 10,       {      0,      0,      0,      0,      0,      0 } },

    // How Tightly It Clusters
    [SPREAD_DEPTH]      = { "spread-depth",     "How Tightly It Clusters",  "Spread in Depth",                        "cm",   0, 250, 5,        {     12,     25,     25,     15,     15,     15 } },
    [SPREAD_SIDE]       = { "spread-side",      "How Tightly It Clusters",  "Spread to the Sides",                    "cm",   0, 200, 5,        {     20,     30,     45,     34,     38,     34 } },
    [SHORT_SPREAD]      = { "short-spread",     "How Tightly It Clusters",  "Spread When Aimed Short",                "%",    30, 250, 5,       {    110,     85,    100,    150,    150,    100 } },
    [SLOW_SPREAD]       = { "slow-spread",      "How Tightly It Clusters",  "Spread Off a Slow Ball",                 "x",    1, 4, 0.1,        {   2.4f,      1,      1,      1,      1,      1 } },
    [CROSS_SPREAD]      = { "cross-spread",     "How Tightly It Clusters",  "Across the Court: Spread",               "x",    0.3, 3, 0.1,      {      1,      1,      1,      1,      1,      1 } },
    [LINE_SPREAD]       = { "line-spread",      "How Tightly It Clusters",  "Down the Line: Spread",                  "x",    0.3, 3, 0.1,      {      1,      1,      1,      1,      1,      1 } },
    [CHANGE_SPREAD]     = { "change-spread",    "How Tightly It Clusters",  "Sent Another Way Than It Came: Spread",  "x",    0.3, 3, 0.1,      {      1,      1,      1,      1,      1,      1 } },

    // Timing
    [OWN_TICKS]         = { "own-frames",       "Timing",                   "Perfect Frames, More or Fewer",          "",     -4, 8, 0.5,       {      0,      0,      0,      0,      0,      0 } },

    // Meter
    [CHARGE_RATE]       = { "charge-rate",      "Meter",                    "Meter Fills",                            "%",    30, 300, 5,       {    100,    100,    100,     86,     92,    104 } },
    [EMPTY]             = { "empty",            "Meter",                    "Meter Empty: Strength",                  "%",    50, 100, 1,       {    100,    100,    100,     86,     82,     80 } },
    [EMPTY_SHORT]       = { "empty-short",      "Meter",                    "Meter Empty: Shorter By",                "cm",   0, 400, 10,       {      0,      0,      0,    150,    150,    150 } },
    [EMPTY_SPREAD]      = { "empty-spread",     "Meter",                    "Meter Empty: Spread",                    "x",    1, 4, 0.1,        {   1.0f,   1.0f,   1.0f,   1.9f,   1.9f,   1.8f } },
    [EMPTY_SPIN]        = { "empty-spin",       "Meter",                    "Meter Empty: Loses Spin",                "%",    0, 80, 5,         {      0,      0,      0,      0,      0,      0 } },

    // Contact
    [LOSES_LOW]         = { "loses-low",        "Contact",                  "Loses at 25 cm",                         "%",    0, 60, 1,         {      8,      4,      0,     36,     34,      0 } },
    [LOSES_HIGH]        = { "loses-high",       "Contact",                  "Loses at 2 m",                           "%",    0, 60, 1,         {     36,     46,      6,     36,     14,     16 } },
    [LOSES_STRETCHED]   = { "loses-stretched",  "Contact",                  "Loses at Full Stretch",                  "%",    0, 60, 1,         {     16,     16,      0,     26,     44,     14 } },
    [HARD_SPIN]         = { "hard-spin",        "Contact",                  "Bad Height: Loses Spin",                 "%",    0, 100, 5,        {      0,      0,      0,      0,      0,      0 } },
    [LEAST_STRENGTH]    = { "least-strength",   "Contact",                  "Never Weaker Than",                      "%",    0, 100, 5,        {      0,      0,      0,      0,      0,      0 } },

    // How It Fails
    [MISTIMED_SPREAD]   = { "mistimed-spread",  "How It Fails",             "Badly Timed: Spread",                    "x",    1, 8, 0.1,        {      4,    5.2,    4.5,    4.6,    4.8,    4.5 } },
    [MISTIMED_STRENGTH] = { "mistimed-strength","How It Fails",             "Badly Timed: Loses",                     "%",    0, 60, 1,         {     24,     10,      8,     26,     14,      8 } },
    [MISTIMED_SPIN]     = { "mistimed-spin",    "How It Fails",             "Badly Timed: Loses Spin",                "%",    0, 100, 5,        {      0,     30,     60,      0,     25,     45 } },
    [MISTIMED_SHORT]    = { "mistimed-short",   "How It Fails",             "Badly Timed: Shorter By",                "cm",   -200, 500, 10,    {      0,      0,      0,      0,      0,      0 } },
    [MISTIMED_MIDDLE]   = { "mistimed-middle",  "How It Fails",             "Badly Timed: To the Middle",             "%",    0, 100, 5,        {     25,     50,     50,     15,     40,     40 } },
    [MISTIMED_WIDE]     = { "mistimed-wide",    "How It Fails",             "Badly Timed: Wider By",                  "cm",   0, 300, 10,       {      0,      0,      0,      0,      0,      0 } },
    [MISTIMED_HIGH]     = { "mistimed-high",    "How It Fails",             "Badly Timed: Floats Higher By",          "cm",   0, 300, 2,       {      0,      0,     60,      0,      0,     60 } },
    [EARLY_LONG]        = { "early-long",       "How It Fails",             "Too Early: Higher Over the Net",                  "cm",   0, 300, 2,       {     60,     44,     60,    112,     40,     30 } },
    [LATE_LOW]          = { "late-low",         "How It Fails",             "Too Late: Lower Over the Net",           "cm",   0, 150, 2,        {     44,     16,    150,     50,     44,     95 } },
    [FRAMES]            = { "frames-it",        "How It Fails",             "Worst Timing: Hits the Frame",           "%",    0, 100, 5,        {      0,      0,      0,      0,      0,      0 } },
    [RUN_SHORT]         = { "run-short",        "How It Fails",             "On the Run or Stretched: Shorter By",    "cm",   0, 600, 10,       {    200,    150,     40,    200,    200,    200 } },
    [RUN_MIDDLE]        = { "run-middle",       "How It Fails",             "On the Run or Stretched: To the Middle", "%",    0, 100, 5,        {     40,     30,     15,     45,     35,     50 } },

    // Feet and Breath After It
    [RECOVERS]          = { "recovers",         "Feet and Breath After It", "Feet Free Sooner After It",              "%",    0, 60, 5,         {      0,      0,      0,      0,      0,      0 } },
    [TIRES]             = { "tires",            "Feet and Breath After It", "Tires Him",                              "%",    0, 300, 10,       {    100,    100,    100,    140,    160,    120 } },
};

// ---- of all of them ----

const LabWord LAB_RULE_WORD[LAB_RULES] = {
    // Timing
    [DYNAMIC]           = { "dynamic",              "All Shots: Timing",          "Timing Follows the Shot That Comes",                   "%",      0, 200, 10,     { 100 } },
    [SITTER_TICKS]      = { "sitter",               "All Shots: Timing",          "Perfect on a Sitter",                                  "frames", 5, 19, 1,       { 11 } },
    [GIFTS]             = { "gifts",                "All Shots: Timing",          "A Badly Timed Ball Is a Sitter for the Other",         "%",      0, 100, 5,      { 100 } },
    [LEAST_PERFECT]     = { "least-perfect",        "All Shots: Timing",          "Fewest Perfect Frames (Below 1: Nobody Can)",          "frames", -3, 7, 1,       { 1 } },
    [MOST_PERFECT]      = { "most-perfect",         "All Shots: Timing",          "Most Perfect Frames",                                  "frames", 5, 25, 1,       { 25 } },
    [IDEAL_TICKS]       = { "ideal",                "All Shots: Timing",          "Best Moment to Let Go, Before the Ball",               "frames", 8, 30, 1,       { 20 } },
    [EARLY_SHARE]       = { "early-share",          "All Shots: Timing",          "Of the Perfect Frames, Before the Ideal One",          "%",      0, 100, 5,      { 50 } },
    [VERY_GOOD]         = { "very-good",            "All Shots: Timing",          "Very Good, of the Way From Perfect to Good",           "%",      0, 100, 5,      { 40 } },
    [GOOD_TICKS]        = { "good",                 "All Shots: Timing",          "Good Beyond Perfect",                                  "frames", 2, 16, 1,       { 4 } },
    [POOR_TICKS]        = { "poor",                 "All Shots: Timing",          "Poor Beyond Good",                                     "frames", 1, 12, 1,       { 4 } },
    [WORST_TICKS]       = { "worst",                "All Shots: Timing",          "Worst Beyond Good",                                    "frames", 2, 24, 1,       { 8 } },
    [PENALTY]           = { "penalty",              "All Shots: Timing",          "Bad Timing Costs Late (Above 1) or at Once",           "",       0.3, 3, 0.1,    { 0.8 } },
    [CONTACT_TICKS]     = { "contact-frames",       "All Shots: Timing",          "Frames Lost on the Worst Contact",                     "",       0, 8, 0.5,      { 0 } },
    [RUN_TICKS]         = { "run-frames",           "All Shots: Timing",          "Frames Lost at Full Run",                              "",       0, 8, 0.5,      { 0 } },
    [SPEED_TICKS]       = { "speed-frames",         "All Shots: Timing",          "Frames Lost to a Very Fast Ball",                      "",       0, 8, 0.5,      { 1 } },
    [SPIN_TICKS]        = { "spin-frames",          "All Shots: Timing",          "Frames Lost to Very Heavy Topspin",                    "",       0, 8, 0.5,      { 0 } },
    [LOW_SPIN_TICKS]    = { "slice-frames",         "All Shots: Timing",          "Frames Lost to Very Heavy Slice",                      "",       0, 8, 0.5,      { 0 } },
    [RISE_TICKS]        = { "rising-frames",        "All Shots: Timing",          "Frames Lost on a Rising Ball",                         "",       0, 8, 0.5,      { 0 } },
    [FALL_TICKS]        = { "falling-frames",       "All Shots: Timing",          "Frames Lost on a Dropping Ball",                       "",       0, 8, 0.5,      { 0 } },
    [HALF_TICKS]        = { "half-volley-frames",   "All Shots: Timing",          "Frames Lost Right After the Bounce",                   "",       0, 8, 0.5,      { 0 } },
    [RUSH_TICKS]        = { "rushed-frames",        "All Shots: Timing",          "Frames Lost With Little Time",                         "",       0, 8, 0.5,      { 0 } },
    [REACH_TICKS]       = { "reach-frames",         "All Shots: Timing",          "Frames Lost at Full Stretch",                          "",       0, 8, 0.5,      { 0 } },
    [BALANCE_TICKS]     = { "balance-frames",       "All Shots: Timing",          "Frames Lost Off Balance",                              "",       0, 8, 0.5,      { 0 } },
    [TIRED_TICKS]       = { "tired-frames",         "All Shots: Timing",          "Frames Lost Exhausted",                                "",       0, 8, 0.5,      { 0 } },
    // Meter
    [FULL_TICKS]        = { "full",                 "All Shots: Meter",           "Full Meter, Standing Still",                           "frames", 20, 90, 5,      { 55 } },
    [METER_AT_1]        = { "meter-1",              "All Shots: Meter",           "Meter Fills, Moving at 1 m/s",                         "%",      0, 100, 5,      { 95 } },
    [METER_AT_2]        = { "meter-2",              "All Shots: Meter",           "Meter Fills, Moving at 2 m/s",                         "%",      0, 100, 5,      { 35 } },
    [METER_AT_3]        = { "meter-3",              "All Shots: Meter",           "Meter Fills, Moving at 3 m/s",                         "%",      0, 100, 1,      { 8 } },
    [METER_AT_5]        = { "meter-5",              "All Shots: Meter",           "Meter Fills, Moving at 5 m/s",                         "%",      0, 100, 1,      { 1 } },
    [TAP_TICKS]         = { "tap",                  "All Shots: Meter",           "Longest Tap",                                          "frames", 4, 20, 1,       { 11 } },
    [RING_CLOSES]       = { "ring-closes",          "All Shots: Meter",           "Ring Closes At",                                       "%",      30, 100, 5,     { 80 } },
    [RED_BONUS]         = { "red",                  "All Shots: Meter",           "Red Bonus",                                            "%",      0, 30, 1,       { 10 } },
    [METER_CURVE]       = { "meter-curve",          "All Shots: Meter",           "Charge Pays Late (Above 1) or at Once",                "",       0.3, 3, 0.1,    { 1 } },
    [METER_WANES]       = { "meter-wanes",          "All Shots: Meter",           "Lost Again at Full Run, a Second",                     "%",      0, 200, 10,     { 0 } },
    [PLANTED]           = { "planted",              "All Shots: Meter",           "Fills Faster With Planted Feet",                       "%",      0, 100, 5,      { 0 } },
    [OVER_LOSES]        = { "overcharge",           "All Shots: Meter",           "Held Half a Second Past Full: Loses",                  "%",      0, 60, 5,       { 0 } },
    [TIRED_METER]       = { "tired-meter",          "All Shots: Meter",           "Fills Slower When Exhausted",                          "%",      0, 100, 5,      { 0 } },
    // Contact
    [COMFORT_LOW]       = { "comfort-low",          "All Shots: Contact",         "Comfortable From",                                     "cm",     60, 130, 5,     { 100 } },
    [COMFORT_HIGH]      = { "comfort-high",         "All Shots: Contact",         "Comfortable Up To",                                    "cm",     100, 170, 5,    { 125 } },
    [STATURE]           = { "stature",              "All Shots: Contact",         "Goes by the Player's Own Height",                      "%",      0, 100, 10,     { 100 } },
    [FOREHAND_HIGH]     = { "forehand-high",        "All Shots: Contact",         "High Balls Hurt a Forehand",                           "%",      0, 200, 10,     { 100 } },
    [TWO_HANDED_HIGH]   = { "two-handed-high",      "All Shots: Contact",         "High Balls Hurt a Two-Handed Backhand",                "%",      0, 200, 10,     { 100 } },
    [ONE_HANDED_HIGH]   = { "one-handed-high",      "All Shots: Contact",         "High Balls Hurt a One-Handed Backhand",                "%",      0, 200, 10,     { 100 } },
    [HARD_SPREAD]       = { "hard-spread",          "All Shots: Contact",         "All Its Strength Lost: Spread",                        "x",      1, 4, 0.1,      { 3 } },
    [HARD_SHORT]        = { "hard-short",           "All Shots: Contact",         "All Its Strength Lost: Shorter By",                    "cm",     0, 500, 10,     { 250 } },
    [REACH_EASY]        = { "reach-easy",           "All Shots: Contact",         "Easy Reach",                                           "cm",     60, 200, 5,     { 110 } },
    [REACH_FAR]         = { "reach-far",            "All Shots: Contact",         "Full Stretch",                                         "cm",     120, 350, 5,    { 210 } },
    [JAM_LOSES]         = { "jam-loses",            "All Shots: Contact",         "Ball Into the Body: Loses",                            "%",      0, 60, 5,       { 0 } },
    [HALF_LOSES]        = { "half-volley-loses",    "All Shots: Contact",         "Hit Right After the Bounce: Loses",                    "%",      0, 60, 5,       { 0 } },
    [RISE_LOSES]        = { "rising-loses",         "All Shots: Contact",         "Hit on the Rise: Loses",                               "%",      0, 60, 5,       { 0 } },
    [FORWARD_GAINS]     = { "forward-gains",        "All Shots: Contact",         "Moving Into the Ball: Gains",                          "%",      0, 40, 2,       { 0 } },
    [RUN_SPREAD]        = { "run-spread",           "All Shots: Contact",         "Hit at Full Run: Spread",                              "x",      1, 4, 0.1,      { 1.3f } },
    [RUN_LOSES]         = { "run-loses",            "All Shots: Contact",         "Hit at Full Run: Loses",                               "%",      0, 60, 1,       { 14 } },
    [STUMBLE_SPREAD]    = { "stumble-spread",       "All Shots: Contact",         "Hit Falling Back: Spread",                             "x",      1, 4, 0.1,      { 1.5f } },
    [STUMBLE_LOSES]     = { "stumble-loses",        "All Shots: Contact",         "Hit Falling Back: Loses",                              "%",      0, 60, 1,       { 15 } },
    // Court Position
    [ANGLE_FROM_DEEP]   = { "angle-from-deep",      "All Shots: Court Position",  "Short Angle Left, 3 m Behind the Baseline",            "%",      0, 100, 5,      { 30 } },
    [CLOSER_LOWER]      = { "closer-lower",         "All Shots: Court Position",  "From the Service Line: Lower Over the Net",            "%",      0, 90, 5,       { 45 } },
    [SLOW_BALL]         = { "slow-ball",            "All Shots: Court Position",  "A Slow Ball, as It Is Met",                            "km/h",   10, 80, 1,      { 30 } },
    [FAST_BALL]         = { "fast-ball",            "All Shots: Court Position",  "A Fast Ball, as It Is Met",                            "km/h",   20, 100, 1,     { 48 } },
    [AWAY]              = { "away",                 "All Shots: Court Position",  "Aims Further From the Opponent By",                    "cm",     0, 200, 10,     { 0 } },
    [BASE_MARGIN]       = { "baseline-margin",      "All Shots: Court Position",  "Perfect Never Nearer to the Baseline",                 "cm",     0, 200, 5,      { 12 } },
    [SIDE_MARGIN]       = { "sideline-margin",      "All Shots: Court Position",  "Perfect Never Nearer to the Sideline",                 "cm",     0, 200, 5,      { 24 } },
    // Movement
    [RUN_SPEED]         = { "run-speed",            "Movement",        "Running Speed",                                        "%",      60, 140, 1,     { 100 } },
    [FORWARD]           = { "forward",              "Movement",        "Speed Forward",                                        "%",      60, 140, 1,     { 100 } },
    [SIDEWAYS]          = { "sideways",             "Movement",        "Speed Sideways",                                       "%",      60, 140, 1,     { 100 } },
    [BACKWARD]          = { "backward",             "Movement",        "Speed Backward",                                       "%",      60, 140, 1,     { 100 } },
    [GETS_GOING]        = { "gets-going",           "Movement",        "Slower to Get Going",                                  "%",      0, 60, 5,       { 0 } },
    [WRONG_FOOTED]      = { "wrong-foot",           "Movement",        "Slowed When Wrong-Footed",                             "%",      0, 100, 5,      { 0 } },
    [RECOVERY]          = { "recovery",             "Movement",        "Speed Back to Position",                               "%",      60, 140, 1,     { 100 } },
    [TO_NET]            = { "to-net",               "Movement",        "Speed to the Net",                                     "%",      60, 160, 1,     { 100 } },
    [ASSIST_TICKS]      = { "assist",               "Movement",        "Assisted Movement Lasts",                              "frames", 0, 120, 2,      { 54 } },
    // Ratings
    [EQUAL_PLAYERS]     = { "equal",                "Ratings",         "Equal Players, No Talents",                            "",       0, 1, 1,        { 0 } },
    [SKILL_SPREAD]      = { "skill-spread",         "Ratings",         "Rating Tightens the Spread",                           "%",      0, 200, 10,     { 100 } },
    [SKILL_TIMING]      = { "skill-timing",         "Ratings",         "Rating Widens the Timing",                             "%",      0, 200, 10,     { 50 } },
    [SPIN_BY_RATING]    = { "spin-by-rating",       "Ratings",         "Rating Adds Spin",                                     "%",      0, 200, 10,     { 0 } },
    [SLOWEST]           = { "slowest",              "Ratings",         "Speed: Slow End, for Everybody -",                     "%",      0, 30, 1,       { 8 } },
    [SPEED_BY_RATING]   = { "speed-by-rating",      "Ratings",         "Speed: Fast End, Best Over Worst",                     "%",      0, 100, 2,      { 48 } },
    [PRESSURE]          = { "pressure",             "Ratings",         "Rating Lost on a Game Point",                          "%",      0, 40, 5,       { 0 } },
    // Stamina
    [RUN_TIRES]         = { "run-tires",            "Stamina",         "Running Tires",                                        "%",      0, 300, 10,     { 100 } },
    [STROKES_TIRE]      = { "strokes-tire",         "Stamina",         "Hard Movements Tire",                                  "%",      0, 300, 10,     { 100 } },
    [RESTS]             = { "rests",                "Stamina",         "Rest Between Points",                                  "%",      0, 100, 5,      { 100 } },
    [TIRED_RATING]      = { "tired",                "Stamina",         "Rating Lost When Exhausted",                           "%",      0, 80, 5,       { 30 } },
    [TIRED_SPEED]       = { "tired-speed",          "Stamina",         "Speed Lost When Exhausted",                            "%",      0, 50, 5,       { 0 } },
    // Luck
    [PERFECT_LUCK]      = { "perfect-luck",         "Luck",            "Spread Left After Perfect Timing",                     "%",      0, 150, 5,      { 80 } },
    [LONGEST_MISS]      = { "longest-miss",         "Luck",            "Furthest From the Middle, in Spreads",                 "x",      0.5, 3, 0.1,    { 1.6 } },
    [EVEN_LUCK]         = { "even-luck",            "Luck",            "Scatters Evenly Instead of Bunching",                  "%",      0, 100, 10,     { 0 } },
    [SPEED_LUCK]        = { "speed-luck",           "Luck",            "Speed Varies",                                         "%",      0, 200, 10,     { 100 } },
    [NET_LUCK]          = { "net-luck",             "Luck",            "Height Over the Net Varies",                           "%",      0, 200, 10,     { 100 } },
    [CORD]              = { "cord",                 "Luck",            "Width of the Net Cord",                                "cm",     0, 10, 0.5,     { 2 } },
    // Court
    [COURT_BOUNCE]      = { "court-bounce",         "Court",           "Court: Bounce",                                        "%",      60, 140, 1,     { 100 } },
    [COURT_SPEED]       = { "court-speed",          "Court",           "Court: Speed Off the Ground",                          "%",      70, 130, 1,     { 100 } },
    [COURT_KICK]        = { "court-kick",           "Court",           "Sidespin Takes",                                       "%",      0, 300, 10,     { 100 } },
    [AIR]               = { "air",                  "Court",           "Air Resistance",                                       "%",      0, 200, 5,      { 100 } },
    // Returns
    [RETURN_STROKES]    = { "return-strokes",       "Returns",         "Returns Are the Six Shots Too",                        "",       0, 1, 1,        { 1 } },

    [CPU_CLEVER]        = { "computer-clever",      "The Computer",    "Looks for the Best Shot",                              "%",      0, 100, 5,      { 100 } },
    [CPU_TIMING]        = { "computer-timing",      "The Computer",    "Off the Ideal Moment, Most Often Within",              "frames", 0, 10, 0.5,     { 2 } },
    [CPU_SAMENESS]      = { "computer-varies",      "The Computer",    "Takes the Second Best Now and Then",                   "%",      0, 30, 1,       { 3 } },
    [CPU_DARES]         = { "computer-dares",       "The Computer",    "Minds a Miss",                                         "%",      0, 300, 10,     { 100 } },
    [CPU_NET]           = { "computer-net",         "The Computer",    "Comes In Behind a Good Shot",                          "%",      0, 100, 5,      { 60 } },
    [CPU_REACTS]        = { "computer-reacts",      "The Computer",    "Sees Where It Goes After",                             "frames", 0, 40, 1,       { 4 } },
};

// ---- a shot against a shot ----

const LabWord LAB_MATCH_WORD[LAB_MATCHES] = {
    [MATCH_PERFECT]  = { "meets",    "Frames for Perfect, With This Shot Against",     "Perfect Against",   "frames", 1, 19, 1, { 0 } },
    [MATCH_PRECISE]  = { "against",  "Precision, With This Shot Against",              "Precision Against", "%", 50, 250, 5, { 0 } },
    [MATCH_STRENGTH] = { "strength", "Strength, With This Shot Against",               "Strength Against",  "%", 50, 150, 1, { 0 } },
    [MATCH_CALM]     = { "calm",     "Bad Height Hurts Less, With This Shot Against",  "Calm Against",      "%", 0, 100, 5, { 0 } },
    [MATCH_BORROWS]  = { "takes",    "Takes More of Their Speed, With This Shot Against", "Takes Against",  "%", 0, 60, 1, { 0 } },
};

// The answer:                                 tap: flat topspin slice    held: flat topspin slice
static const float USUAL_MATCH[LAB_MATCHES][LAB_SHOTS][LAB_SHOTS] = {
    [MATCH_PERFECT] = { // before DYNAMIC. Every shot has one that is made to answer it
        /* tap flat     */ {    5,    5,    8,            4,    7,    8 },
        /* tap topspin  */ {    5,    5,    3,           10,   12,    3 },
        /* tap slice    */ {    4,   10,    4,            9,    6,    4 },
        /* held flat    */ {   11,    3,    6,            2,    3,    5 },
        /* held topspin */ {    4,    2,    9,            3,    3,   11 },
        /* held slice   */ {    4,    8,    4,            8,    2,    4 },
    },
    [MATCH_PRECISE] = {
        /* tap flat     */ {   95,   95,  115,           90,  110,  110 },
        /* tap topspin  */ {   90,   95,   90,          115,  118,   90 },
        /* tap slice    */ {   90,  115,  100,          115,  100,   95 },
        /* held flat    */ {  125,   95,  110,           85,   90,  100 },
        /* held topspin */ {   85,   85,  115,           90,   90,  125 },
        /* held slice   */ {   85,  112,   95,          110,   80,   95 },
    },
    [MATCH_STRENGTH] = {
        /* tap flat     */ {  100,  100,  100,          100,  100,  100 },
        /* tap topspin  */ {   95,  100,   95,          108,  120,   95 },
        /* tap slice    */ {  100,  108,  100,          106,  100,  100 },
        /* held flat    */ {  118,   95,  105,           95,   95,  100 },
        /* held topspin */ {   95,   95,  110,           95,   95,  118 },
        /* held slice   */ {  100,  100,  100,          100,  100,  100 },
    },
};

// ---- every other stroke ----

const char *const LAB_OTHER_NAME[LAB_OTHERS] = { "serve", "second-serve", "return", "volley", "lob", "drop", "smash" };

const LabWord LAB_OTHER_WORD[LAB_OTHER_NUMBERS] = {
    [OTHER_SPEED]    = { "speed",    "", "Speed",                          "%",  60, 140, 1,   { 100 } },
    [OTHER_ERRORS]   = { "errors",   "", "Errors",                         "%",  0, 300, 10,   { 100 } },
    [OTHER_FORGIVES] = { "forgives", "", "Timing Forgives",                "%",  50, 300, 10,  { 100 } },
    [OTHER_DEEPER]   = { "deeper",   "", "Deeper By",                      "cm", -300, 300, 10, { 0 } },
    [OTHER_MISTIMED_DEEPER] = { "mistimed-deeper", "", "Badly Timed: Deeper By", "cm", -400, 400, 10, { 0 } },
    [OTHER_FROM_DEEP] = { "from-deep", "", "From 2 m Behind the Baseline: Deeper By", "cm", -400, 400, 10, { 0 } },
    [OTHER_LOWER]    = { "lower",    "", "Lower Over the Net",             "%",  -60, 80, 5,   { 0 } },
    [OTHER_BENDS]    = { "bends",    "", "Bends Aside and Kicks",          "%",  0, 300, 10,   { 100 } },
    [OTHER_BOUNCE]   = { "bounce",   "", "Bounce Height",                  "%",  50, 150, 1,   { 100 } },
    [OTHER_ANSWERED] = { "answered", "", "Frames for a Perfect Answer to It", "frames", 1, 15, 1, { 5 } },
    [OTHER_MIDDLE]   = { "middle", "", "Less to the Side", "%", 0, 100, 5, { 0 } },
    [OTHER_SKID]     = { "skid",     "", "Speed Off the Bounce",           "%",  50, 130, 1,   { 100 } },
};

// clang-format on

// ---- what is usual ----

static const struct {
    LabOther stroke;
    LabOtherNumber number;
    float is;
} OTHERWISE[] = {
    { LAB_RETURN, OTHER_SPEED, 80 }, // a return is hit with less swing than a stroke in a rally,
    { LAB_RETURN, OTHER_ERRORS, 180 }, // and less well placed
    { LAB_RETURN, OTHER_MIDDLE, 30 }, // nor so far to the side
    { LAB_SERVE, OTHER_ANSWERED, 4 }, // a first serve is hard to return,
    { LAB_SECOND_SERVE, OTHER_ANSWERED, 6 }, // a second one is not
    { LAB_LOB, OTHER_ANSWERED, 8 }, // whoever gets to a lob or a drop shot in time has it easy
    { LAB_DROP, OTHER_ANSWERED, 8 },
    { LAB_DROP, OTHER_MISTIMED_DEEPER, 260 }, // a bad drop shot sits up,
    { LAB_DROP, OTHER_FROM_DEEP, 200 }, // and so does one from far away
    { LAB_LOB, OTHER_MISTIMED_DEEPER, -200 }, // a bad lob falls short
};

Lab lab_usual(void)
{
    Lab l = { 0 };
    for (int n = 0; n < LAB_RULES; ++n) l.rule[n] = LAB_RULE_WORD[n].usual[0];
    for (int k = 0; k < LAB_SHOTS; ++k)
        for (int n = 0; n < LAB_NUMBERS; ++n) l.shot[k][n] = LAB_WORD[n].usual[k];
    for (int k = 0; k < LAB_OTHERS; ++k)
        for (int n = 0; n < LAB_OTHER_NUMBERS; ++n) l.other[k][n] = LAB_OTHER_WORD[n].usual[0];
    for (size_t i = 0; i < sizeof OTHERWISE / sizeof *OTHERWISE; ++i) l.other[OTHERWISE[i].stroke][OTHERWISE[i].number] = OTHERWISE[i].is;
    memcpy(l.match, USUAL_MATCH, sizeof l.match);
    return l;
}

// ---- by name ----

static int named(const char *name, const char *const names[], int count)
{
    for (int i = 0; i < count; ++i)
        if (!strcmp(name, names[i])) return i;
    return -1;
}

static float *among(const LabWord *words, int count, const char *what, float *values)
{
    for (int n = 0; n < count; ++n)
        if (!strcmp(what, words[n].name)) return &values[n];
    return NULL;
}

static float *in_match(Lab *l, int answer, const char *what) // "meets-tap-flat"
{
    for (int m = 0; m < LAB_MATCHES; ++m) {
        const char *name = LAB_MATCH_WORD[m].name;
        const size_t length = strlen(name);
        if (strncmp(what, name, length) || what[length] != '-') continue;
        const int comes = named(what + length + 1, LAB_SHOT_NAME, LAB_SHOTS);
        if (comes >= 0) return &l->match[m][comes][answer];
    }
    return NULL;
}

static float *place_of(Lab *l, const char *shot, const char *what) // NULL: there is no such thing
{
    if (!strcmp(shot, "all")) return among(LAB_RULE_WORD, LAB_RULES, what, l->rule);
    const int other = named(shot, LAB_OTHER_NAME, LAB_OTHERS), k = named(shot, LAB_SHOT_NAME, LAB_SHOTS);
    if (other >= 0) return among(LAB_OTHER_WORD, LAB_OTHER_NUMBERS, what, l->other[other]);
    if (k < 0) return NULL;
    float *of_shot = among(LAB_WORD, LAB_NUMBERS, what, l->shot[k]);
    return of_shot ? of_shot : in_match(l, k, what);
}

bool lab_read(Lab *l, const char *text)
{
    bool is_fine = true;
    for (const char *line = text; *line; line += strcspn(line, "\n"), line += *line == '\n') {
        char shot[32], what[32];
        float value;
        if (*line == '#' || *line == '\n') continue;
        float *to = sscanf(line, "%31s %31s %f", shot, what, &value) == 3 ? place_of(l, shot, what) : NULL;
        if (to) *to = value;
        is_fine = is_fine && to;
    }
    return is_fine;
}

// ---- all there is ----

typedef struct Room {
    char *out;
    int at, most;
} Room;

static void writes(Room *r, const char *shot, const LabWord *w, const char *versus, float usual)
{
    const char *line = "%s|%s%s%s|%s|%s%s%s|%s|%g|%g|%g|%g\n", *dash = *versus ? "-" : "", *space = *versus ? " " : "";
    const int left = r->most - r->at;
    const int length = snprintf(r->out + r->at, (size_t)left, line, shot, w->name, dash, versus, w->group, w->label, space, versus, w->unit,
        (double)w->from, (double)w->to, (double)w->step, (double)usual);
    if (length < left) r->at += length;
}

static bool counts(LabOther stroke, LabOtherNumber n) // some things only some strokes have
{
    const bool is_serve = stroke == LAB_SERVE || stroke == LAB_SECOND_SERVE;
    if (stroke == LAB_RETURN) return n == OTHER_SPEED || n == OTHER_ERRORS || n == OTHER_MIDDLE; // the rest is that of the six shots
    switch (n) {
    case OTHER_MIDDLE: return false;
    case OTHER_ANSWERED: return stroke != LAB_SMASH;
    case OTHER_BENDS: return is_serve;
    case OTHER_FROM_DEEP: return stroke == LAB_LOB || stroke == LAB_DROP;
    default: return true;
    }
}

static bool has(int shot, LabNumber n) // a tap has no meter, and costs no breath
{
    const bool is_of_power = n == EMPTY || n == EMPTY_SHORT || n == EMPTY_SPREAD || n == EMPTY_SPIN || n == CHARGE_RATE || n == TIRES;
    return shot >= LAB_TAPS || !is_of_power;
}

int lab_write(char *out, int most)
{
    const Lab l = lab_usual();
    Room r = { out, 0, most };
    for (int k = 0; k < LAB_SHOTS; ++k) {
        for (int n = 0; n < LAB_NUMBERS; ++n)
            if (has(k, (LabNumber)n)) writes(&r, LAB_SHOT_NAME[k], &LAB_WORD[n], "", l.shot[k][n]);
        for (int m = 0; m < LAB_MATCHES; ++m)
            for (int comes = 0; comes < LAB_SHOTS; ++comes)
                writes(&r, LAB_SHOT_NAME[k], &LAB_MATCH_WORD[m], LAB_SHOT_NAME[comes], l.match[m][comes][k]);
    }
    for (int n = 0; n < LAB_RULES; ++n) writes(&r, "all", &LAB_RULE_WORD[n], "", l.rule[n]);
    for (int k = 0; k < LAB_OTHERS; ++k)
        for (int n = 0; n < LAB_OTHER_NUMBERS; ++n)
            if (counts((LabOther)k, (LabOtherNumber)n)) writes(&r, LAB_OTHER_NAME[k], &LAB_OTHER_WORD[n], "", l.other[k][n]);
    return r.at;
}
