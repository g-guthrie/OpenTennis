// A performer plays layers, each one clip long, one after another on a clock that counts frames. Where two overlap, the
// newer fades in over the older. The layers and the clock together are its timeline.
#ifndef GAME_TIMELINE_H
#define GAME_TIMELINE_H

#include <stdbool.h>
#include <stdint.h>

enum { NO_SWING = 0xFFFF, NO_SET = 0xFFFF, NO_LAYER = -1 };

typedef struct ClipEvent {
    uint32_t name;
    float phase; // 0 the clip's first frame, 1 its last
    float length;
    float value; // of a start of the way out: the turn it makes
} ClipEvent;

struct Motion;
struct OverlayKey;
struct Door;
struct ClassRange;

typedef struct Clip {
    uint32_t name;
    uint32_t family;
    float frames;
    float speed;        // of the clock, once what is played says how fast that is
    bool own_speed;     // nothing from outside changes it
    bool stays_put;     // it repeats on the spot
    const float *parts; // where the parts begin that its motion is made of, in frames
    int part_count;
    const struct OverlayKey *overlays;
    int overlay_count;     // recordings laid over it
    float turn_done, turn; // a turning jog: when it has turned, and by how much
    float turn_out;        // a turn into a run: by how much
    float fan[2];          // degrees between which a ball can leave the racket
    float toss;            // how long the ball is in the air before a serve; below zero: the usual time
    uint16_t swing;        // where the racket meets the ball, one spot for each stance; NO_SWING: it is none
    int racket;            // the way it points then, another spot
    const int *bounces;    // the same for a ball bounced by hand
    int bounce_count;
    const ClipEvent *events;
    int event_count;
    const struct Motion *motion;
    const struct Door *doors;
    int door_count;       // where it can be entered and left
    int index;            // in the library
    int setup;            // whose it is: 0 men, 1 women
    int set, kind;        // the set it belongs to, and what counts when one clip goes over into another; or NO_SET
    const uint32_t *tags; // some words of bits
    int rest;             // how often others have to come first before it may be played again
    const struct ClassRange *classes;
    int class_count; // of the clips that belong with it
} Clip;

// What a motion made of several is mixed by.
typedef struct Mix {
    float by[4]; // 0: by speed or heading, 1: the lean, 2: the lean wanted
} Mix;

// How fast a step goes with the player's freshness: at one end tired, at the other fresh.
typedef struct Freshness {
    float fresh, tired;
    float for_frames; // from the layer's begin...
    float over;       // ...and back to the usual over these
} Freshness;

enum { SPEED_ALLOW = 1, SPEED_TRANSITION = 2 };

// Why the layer is there: what was asked for and what came of it, and what its speed goes by.
typedef struct LinkRule {
    bool is_given;
    bool is_rush;
    int speed_kind; // SPEED_ALLOW, SPEED_TRANSITION or 0
    bool has_freshness;
    Freshness freshness;
    uint32_t asked;
    int choice;               // the request, and which of its choices (+8, +C)
    uint32_t set, group;      // the names of what the clip was picked from (+0, +4)
    int kind;                 // of the clip that was wanted; set_index the same
    bool is_link;             // it only leads there
    int link_kind, link_door; // the kind of the clip before it, and the door of the one wanted
} LinkRule;

// It fades in over the one before it in the list.
typedef struct Layer {
    const Clip *clip;
    const struct Motion *motion;
    int part;                   // the one last played (clip +8)
    float older_from, older_to; // phases of the older layer while this one fades in
    float phase, phase_to;      // of the clip, when the layer begins and when it has faded in
    float weight;               // as last played
    float begin, end;           // on the clock
    float fade;                 // frames it takes to fade in
    Mix mix;
    LinkRule why;
    int serial;
    int owner;  // which of the player's acts it belongs to (play/acts.h), 0: none
    int reason; // which of the act's notes it is (Kept): a number of its own
} Layer;

typedef struct Timeline {
    float step; // frames for this tick
    float now;
    Layer *layers; // oldest first
    int count;
    float end; // of the last of them
} Timeline;

// A swing that has to meet a ball.
typedef struct Meeting {
    uint32_t first_tick, last_tick; // while it is of interest
    float contact;                  // on the clock
    float hurry;                    // how much faster than by themselves the layers before it go
    int contact_tick;
} Meeting;

static inline float clip_length(const Clip *c) { return c->frames - 1.0f; } // from its first frame to its last

// When a phase of the layer's clip comes up on the clock, also outside of the layer; and the same within it, and back.
static inline float clock_at(const Layer *l, float phase) { return (phase - l->phase) * clip_length(l->clip) + l->begin; }

float phase_to_clock(const Layer *l, float phase);
float clock_to_phase(const Layer *l, float now);
const ClipEvent *clip_event(const Clip *c, uint32_t name);

bool layer_covers(const Layer *l, float now);
int first_layer_at(const Layer *layers, int count, float now);
int newest_layer_showing(const Layer *layers, int count, float now);
bool layers_cover(const Layer *layers, int count, float now);
int swing_layer(const Timeline *t);
int current_layer(const Timeline *t);
int current_serial(const Timeline *t);
float toss_time(const Timeline *t, float usual);

float clock_step(const Timeline *t, bool own_clock);
void hurry_to_meet(const Meeting *m, const Timeline *t, uint32_t tick, float *step);

void settle_layers(Timeline *t);
void drop_played(Timeline *t, Meeting *m);

// Where a span lies when another one is taken as 0 to 1, and the way back.
void span_within(const float whole[2], const float part[2], float out[2]);
void span_mapped(const float whole[2], const float part[2], float span[2]);

#endif
