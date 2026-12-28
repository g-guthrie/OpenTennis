// A singles match for whoever shows it: the score, the pauses, and where everything is. The point itself, with both players, the
// ball and the computer's mind, is play/court.h.
#ifndef GAME_MATCH_H
#define GAME_MATCH_H

#include "../memory_part.h"
#include "../player/bones.h"
#include "../play/court.h"
#include "model.h"
#include "score.h"

typedef struct Athlete {
    const char *name;
    const struct PlayerWho *is;
    bool human;
    int number;   // 1 or 2, whoever looks
    Spot place;   // court, cm
    float facing; // of the bones, radians
    Bone bones[MODEL_MOST_BONES];
    CourtPlayer now; // what he is at
} Athlete;

typedef enum MatchPhase { MATCH_READY, MATCH_TOSS, MATCH_RALLY, MATCH_OVER } MatchPhase;

typedef struct Match {
    Court *court;
    CourtView view;
    Athlete who[2]; // the near one and the far one
    Score score;
    MatchPhase phase;
    int phase_ticks;
    bool second_serve;
    const char *call; // "Out", "Fault", ... or ""
    Spot ball_place;  // middle of the ball, court, metres
} Match;

typedef struct Entrant {
    const char *name;
    const struct PlayerWho *is;
} Entrant; // all of it has to stay

// human: who is played with a pad. The files must stay in memory. false: one of them is damaged, and `trouble` says which.
// The same seed and the same pads make the same match, on any machine.
bool match_open(
    Match *m, const CourtFiles *files, const Entrant who[2], const bool human[2], unsigned seed, char trouble[LONGEST_TROUBLE]);
void match_close(Match *m);
bool match_changes(Match *m, int who, const Entrant *e); // false: no room. match_again has to follow
void match_again(Match *m);                              // the point once more
void match_restarts(Match *m);
void match_tick(Match *m, const CourtPad pads[2]);

// The match as the far player sees it: he is the near one now, and everything is turned round. Only to be shown.
Match match_turned(const Match *m);
int match_parts(Match *m, MemoryPart *out); // what changes in it while it is played: how many (memory_part.h)
unsigned match_mark(const Match *m);        // a number for all that is on the court: two matches that have the same one are alike

#endif
