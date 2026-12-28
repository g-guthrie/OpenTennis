// A player on the way to the ball: which place on its path they are going for, and whether there is time.
#ifndef GAME_ON_THE_WAY_H
#define GAME_ON_THE_WAY_H

#include "between.h"
#include "table.h"

// Ticks left over at the place when the player runs on as now. Where the way ahead does not come near enough, the rest is
// run at 10 cm a tick.
float ticks_to_spare(Spot goal, Spot place, const ComingWay *way, int ticks_to_ball);

bool has_strayed(Spot place, Spot chosen_from, bool is_settled); // almost 2 m from where the place was chosen
Push push_to(Spot goal, Spot place);

// Does the ball come on the side of the player where z falls? Far off to one side the place says it, else where the ball's line passes.
typedef struct BallLine {
    Spot from, to;
} BallLine;

float beside_line(Spot place, const BallLine *ball); // how far to the side the ball passes; all in the world
bool comes_on_low_side(const Spot *goal, Spot place, bool is_far, const BallLine *ball);

// A jog that gets slower step by step. (all steps are 0, so it never does)
// Where a player stands, in the choice of a clip.
typedef struct Zone {
    bool at_net, not_at_net, far_back, wide[2];
} Zone; // wide: out to one side and to the other

Zone zone_of(Spot soon, bool is_turned); // is_turned: the sides are the other way round

typedef enum CourtPart { PART_AS_BEFORE, PART_VOLLEY, PART_BASELINE } CourtPart;

CourtPart court_part(const Box *volley, const Box *baseline, Spot place);

// A way to run, and when to be there.
typedef struct Dash {
    Spot goal, place;
    const Lately *lately;
    int ticks_to_ball;
    float held_back; // ticks lost before he gets going
} Dash;

// How fast to run so as to be there in time, when turning towards the place costs time too.
float pace_to(const Dash *d, const Table *turning, const Table *pace);

#endif
