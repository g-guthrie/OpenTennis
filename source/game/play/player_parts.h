// Between the files a player is made of; nobody else needs it.
#ifndef GAME_PLAYER_PARTS_H
#define GAME_PLAYER_PARTS_H

#include "court_state.h"
#include "../names.h"

// Names the movements and the formulas go by.
enum {
    WORD_LOW = (int)NAME_LOW,
    WORD_USUAL_SORT = (int)NAME_END_OF_POINT,
    WORD_BASELINE = NAME_BASELINE,
    WORD_VOLLEY = NAME_VOLLEY,
    WORD_GOOD = (int)NAME_GOOD,
    WORD_MAN = NAME_MEN,
    WORD_WOMAN = (int)NAME_WOMEN,
    WORD_FOREHAND = (int)NAME_FH,
    WORD_DEUCE = NAME_DEUCE,
    WORD_AD = (int)NAME_AD
};

enum {
    SERVES_AND_COMES = NAME_FLAT_FOLLOW_NET,
    SERVE_AND_VOLLEY = NAME_SLICE_FOLLOW_NET,
    SERVES_FLAT = (int)NAME_FLAT,
    SOME_SERVE = NAME_DEFAULT
};

// serving.c
void begins_serving(Competitor *p);
void asks_for_serve(Competitor *p); // by the keys, or as the computer decides
void serves(Competitor *p);
void leaves_serving(Competitor *p);
void serve_hears_pad(Competitor *p);

// mind.c
void mind_starts(Competitor *p, MindPart part);
void mind_stops(Competitor *p, MindPart part);
void mind_runs(Competitor *p); // all he attends to

// senses.c
void body_knows(Competitor *p); // what the choice of a clip goes by

// judging.c: what each moment of the ball's way is worth to him
void judges_likes(Competitor *p);
void judges_reaches(Competitor *p);
float likes_moment(Competitor *p, const BallMoment *at); // to hit the ball there
float ease_of_answer(Competitor *p);                     // 0 to 1, how easily he gets to the shot that has just left
void looks_out(Competitor *p);                           // what he will find where he means to hit

void forgets_outlook(Competitor *p);
void awaits_outlook(Competitor *p);

// form.c: how tired he is, how lively, and how the match goes for him
void form_is_fresh(Competitor *p, const CourtScore *score);
void form_begins_point(Competitor *p);
void form_tires(Competitor *p);
void form_counts_shot(Competitor *p);
void form_counts_serve(Competitor *p);
void form_counts_point(Competitor *p, BookChange what); // and he gets his breath back

#endif
