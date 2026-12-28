// The bench of the tuning factory: points of the new game between two hands, without a picture and as fast as they can be reckoned.
// clang-format off
//
//   bench PACKS points N NEAR FAR      two hands against each other. One line for the match and one for every shot of each
//   bench PACKS trials N BEST FAR      for learn.py: at every ball that comes to the near one the match is copied, and each copy plays another shot
//                                      of those worth a thought, and then on to the end of the point; every shot twice, with other luck
//   bench PACKS turns NEAR FAR < CHOICES   one point by turns (desk.py): whoever is called `me` stands still at every ball until CHOICES says
//                                      what he plays; only then the dice say how early or late he lets go
//   bench PACKS tables                 how fast, how high and how far every shot goes, by the rating, and how often it goes wrong, by the timing
//   bench words                        every lever there is: shot|name|group|label|unit|from|to|step|usual
//
// A hand is one of
//   tf tt ts hf ht hs lo dr            tap or hold flat, topspin, slice; lob; drop shot: always this one, into the open side.
//     and after it 1-9                 always to this place, as on a keypad: 7 8 9 deep, 4 5 6 sideways, 1 2 3 short, left to right as he sees it
//     and after it n                   and follows it to the net
//   any                                whatever comes into its head
//   counter                            the shot the table calls the best answer to the one that came
//   best                               thinks as the computer does (game/play/lab_mind.c), but with a person's hands
//   computer                           the game's own
//
// Settings: LAB=FILE lines for lab_read(); SEED; WHO=A,B rows of players.txt; CLAY=1; TIRED=0..1 how much breath they begin with; TELL=1 every shot;
// SHARP=1 how far off a person's hands are, of what is usual.
//
// People let go a little early or a little late, and seldom just right: two humps, one to each side of the ideal moment.
// clang-format on
#include "play/court_state.h"
#include "play/roster.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

typedef enum Mode { ONE_SHOT, ANY, COUNTER, BEST, ME, COMPUTER } Mode;

typedef struct Hand {
    const char *name;
    Mode mode;
    int shot, place; // of ONE_SHOT: 0-5, LOBS or DROPS; 0: the open side
    bool follows;
    // for the ball that comes:
    int hit_at, lets_go;
    Kind kind;
    bool is_held, comes_in;
    float up, right;
} Hand;

enum { LOBS = LAB_SHOTS, DROPS, SHOTS_KNOWN };

static const char *const SHOT_NAME[SHOTS_KNOWN] = { "tf", "tt", "ts", "hf", "ht", "hs", "lo", "dr" };

enum { LATELY = 12, REACTS = 6, FAR_OFF = 200 }; // ticks; REACTS: until a hand has seen what comes

typedef struct Tally {
    CourtScore s;
    int won[2];
} Tally;

typedef struct Bench {
    Court *court;
    Hand hand[2];
    Tally tally;
    Spot was[2][LATELY];
    unsigned seed;
    int turns;
} Bench;

static float set(const char *name, float usual) { return getenv(name) ? (float)atof(getenv(name)) : usual; }

// ---- the hands' own luck, so that the match draws as ever ----

static unsigned luck = 1;
static float sharp = 1;

static float chance(void)
{
    luck = luck * 1664525u + 1013904223u;
    return (float)(luck >> 8) / 16777216.0f;
}

static const float USUALLY_OFF = 4.5f; // ticks, of the below

static int off_like_a_person(void) // ticks too early
{
    const float HUMP = 4, WIDE = 2.6f;
    const float bell = chance() + chance() + chance() + chance() - 2;
    return (int)lrintf(sharp * ((chance() < 0.5f ? HUMP : -HUMP) + bell * WIDE));
}

// ---- what he sees ----

static const BallMoment *meets_at(const Competitor *p) // where he has not yet settled that, or badly: as
                                                       // it comes down through his waist
{
    const float TOO_LOW = 0.3f, WAIST = 0.5f; // of his height
    const Forecast *way = &p->court->way;
    const float tall = (float)p->is->height;
    int best = p->s.run.place >= 0 ? p->s.run.place : p->reaches.count ? best_moment(&p->reaches) : -1;
    if (best >= 0 && best < way->count && way->moment[best].at.y > TOO_LOW * tall) return &way->moment[best];
    for (best = way->count - 1; best > 0; --best)
        if (way->moment[best].at.y > WAIST * tall) break;
    if (own_view(way->moment[best].at, p->is_far).x < 0) return &way->moment[best];
    best = way->count - 1; // that was still on the other side: it hardly bounces,
                           // and he takes it at the top
    for (int i = best; i >= 0 && own_view(way->moment[i].at, p->is_far).x < 0; --i)
        if (way->moment[i].at.y > way->moment[best].at.y) best = i;
    return &way->moment[best];
}

static float has_to_run(const Competitor *p)
{
    return spot_length(spot_flat(spot_sub(own_view(meets_at(p)->at, p->is_far), p->s.place)));
} // cm

static float meter_by_then(const Competitor *p) // 0 to 1, if he presses now
{
    const float STANDS_FROM = 90, CM_A_TICK = 8, *rule = p->court->lab.rule;
    const float left = (float)(meets_at(p)->tick - p->court->tick) - rule[IDEAL_TICKS];
    return as_share((left - at_least(has_to_run(p) - STANDS_FROM, 0) / CM_A_TICK) / rule[FULL_TICKS]);
}

static bool is_stroke(const ShotNote *n) { return !n->is_serve && !n->is_volley && !n->is_smash && n->kind <= TOPSPIN; }

static float open_side(const Competitor *p) { return p->s.other_place.z > 0 ? 1.0f : -1.0f; } // 1: right

// ---- what he does about it ----

static void takes(Hand *h, int shot)
{
    static const Kind KIND[LAB_TAPS] = { FLAT, TOPSPIN, SLICE };
    h->kind = shot == LOBS ? LOB : shot == DROPS ? DROP_SHOT : KIND[shot % LAB_TAPS];
    h->is_held = shot >= LAB_TAPS && shot < LAB_SHOTS;
}

static void places(Hand *h, int place)
{
    h->right = (float)((place - 1) % 3 - 1);
    h->up = (float)((place - 1) / 3 - 1);
}

static int answer_to(const Competitor *p) // by the table alone
{
    const ShotNote *came = &p->court->who[!p->who].note;
    const Lab *l = &p->court->lab;
    if (!is_stroke(came)) return LAB_TAPS - 2; // a tapped topspin
    const float meter = meter_by_then(p), WORTH_HOLDING = 0.3f;
    LabTiming t = { .comes = lab_shot((Kind)came->kind, came->is_power), .power = as_share(came->loaded) };
    int best = 0;
    float most = 0;
    for (t.answer = 0; t.answer < LAB_SHOTS; ++t.answer) {
        const float worth = lab_match(l, MATCH_PERFECT, &t, 5) * lab_match(l, MATCH_STRENGTH, &t, 100);
        if (worth <= most || (t.answer >= LAB_TAPS && meter < WORTH_HOLDING)) continue;
        most = worth;
        best = t.answer;
    }
    return best;
}

static void decides(Hand *h, Competitor *p)
{
    h->hit_at = p->side.hit_at;
    h->lets_go = (int)p->court->lab.rule[IDEAL_TICKS] + off_like_a_person();
    h->comes_in = h->follows;
    h->right = open_side(p);
    h->up = 1;
    if (h->mode == ONE_SHOT) {
        takes(h, h->shot);
        if (h->shot == DROPS) h->up = -1;
        if (h->place) places(h, h->place);
    } else if (h->mode == ANY) {
        takes(h, (int)(chance() * (LAB_SHOTS - 0.001f)));
        places(h, 1 + (int)(chance() * 8.999f));
    } else if (h->mode == COUNTER) {
        takes(h, answer_to(p));
    } else if (h->mode == BEST) {
        const LabIdea i = lab_best_idea(p, meter_by_then(p), USUALLY_OFF * sharp);
        takes(h, i.shot < 0 ? 1 : i.shot);
        h->up = i.aim.along;
        h->right = -i.aim.across; // seen from behind his own baseline
        h->comes_in = i.comes_in;
    }
}

static void plays(Hand *h, Competitor *p, CourtPad *k)
{
    enum { SERVE_FROM = 60, SERVE_TO = 138, A_TAP = 5, A_TAP_AGAINST_A_SERVE = 10, FOLLOWS_FROM = 40, AIMS_BEFORE = 8 }; // ticks

    const Court *c = p->court;
    *k = (CourtPad){ 0 };
    if (h->mode == COMPUTER) return;
    if (c->phase == PHASE_SERVE && c->server == p->who) {
        k->flat = c->tick > SERVE_FROM && c->tick < SERVE_TO;
        return;
    }
    if (c->turn != p->who || !c->way.count) { // back to the middle of the baseline
        const Spot me = p->s.place;
        h->hit_at = NEVER;
        if (c->phase != PHASE_RALLY) return;
        k->to_net = h->comes_in;
        k->up = k->to_net || me.x < -1330 ? 1 : me.x > -1230 ? -1 : 0;
        k->right = me.z > 60 ? 1 : me.z < -60 ? -1 : 0; // z: to his left
        return;
    }
    const int left = p->s.swing.ball_left;
    if (h->hit_at != p->side.hit_at) {
        if (c->tick < p->side.hit_at + REACTS || (h->mode == BEST && left > FAR_OFF)) return;
        decides(h, p);
    }
    const bool down = left > h->lets_go && (h->is_held || left <= h->lets_go + (is_returner(p) ? A_TAP_AGAINST_A_SERVE : A_TAP));
    if (left <= h->lets_go + AIMS_BEFORE) { // until then the direction would only
                                            // walk him away from the ball
        k->up = h->up;
        k->right = h->right;
    }
    k->to_net = h->comes_in && left <= h->lets_go + (h->is_held ? FOLLOWS_FROM : A_TAP);
    k->flat = down && h->kind == FLAT;
    k->topspin = down && h->kind == TOPSPIN;
    k->slice = down && h->kind == SLICE;
    k->lob = down && h->kind == LOB;
    k->drop = down && h->kind == DROP_SHOT;
}

static Hand hand_called(const char *name)
{
    Hand h = { .name = name, .hit_at = NEVER };

    static const struct {
        const char *name;
        Mode mode;
    } IS[] = { { "any", ANY }, { "counter", COUNTER }, { "best", BEST }, { "me", ME }, { "computer", COMPUTER } };

    for (size_t i = 0; i < sizeof IS / sizeof *IS; ++i)
        if (!strcmp(name, IS[i].name)) {
            h.mode = IS[i].mode;
            return h;
        }
    for (h.shot = 0; h.shot < SHOTS_KNOWN; ++h.shot)
        if (!strncmp(name, SHOT_NAME[h.shot], 2)) {
            const char *rest = name + 2;
            if (*rest >= '1' && *rest <= '9') h.place = *rest++ - '0';
            h.follows = *rest == 'n';
            return h;
        }
    fprintf(stderr, "no hand is called %s\n", name);
    exit(1);
}

// ---- the desk: he who is `me` says it himself ----

static int shot_of(const ShotNote *n)
{
    return n->kind == LOB ? LOBS : n->kind == DROP_SHOT ? DROPS : lab_shot((Kind)n->kind, n->is_power);
}

static const char *word_for(const Bench *b,
    const ShotNote *n) // off how far of the way from perfect to good
{
    const float PERFECT = 0.1f, EARLY = 0.3f, LATE = 0.2f, off = fabsf(n->timing), most = n->timing < 0 ? EARLY : LATE;
    if (off <= PERFECT) return "perfect";
    if (off > most + 0.001f) return n->timing < 0 ? "EARLY" : "LATE";
    return (off - PERFECT) / (most - PERFECT) <= b->court->lab.rule[VERY_GOOD] / 100 ? "very-good" : "good";
}

// WHO [return|volley|smash|serve] SHOT TIMING frames F kmh K meter M from H run
// R net N deep D side S FATE. Side: above 0 to the right as he sees it, m
static void tells_shot(const Bench *b, int who)
{
    static const char *const FATE[] = { "in", "OUT", "NET", "let" };
    const ShotNote *n = court_note(b->court, who);
    const char *as = n->is_serve ? "serve" : n->is_smash ? "smash" : n->is_volley ? "volley" : n->is_return ? "return" : "rally";
    printf("%c %s %s %s frames %.0f kmh %.0f meter %.0f from %.0f run %.1f net "
           "%.0f deep %.1f side %+.1f %s\n",
        who ? 'B' : 'A', as, SHOT_NAME[shot_of(n)], word_for(b, n), n->window, n->speed, 100 * n->loaded, n->from_height, n->pace,
        n->over_net, n->deep / 100, n->aside / 100, FATE[n->fate]);
}

static void stands_still(const Bench *b,
    int who) // all that one who plays would see
{
    const Court *c = b->court;
    const Competitor *p = &c->who[who], *q = &c->who[!who];
    const BallMoment *m = meets_at(p);
    const Spot at = own_view(m->at, p->is_far), moved = spot_sub(q->s.place, b->was[!who][(c->tick + 1) % LATELY]);
    const bool is_forehand = (at.z > p->s.place.z) == p->is->is_left;
    printf("? %c ticks %d height %.2f %s run %.1f meter %.0f me %.1f %+.1f "
           "breath %.0f other %.1f %+.1f going %+.1f frames",
        who ? 'B' : 'A', m->tick - c->tick, at.y / (float)p->is->height, is_forehand ? "FH" : "BH", has_to_run(p) / 100,
        100 * meter_by_then(p), -p->s.place.x / 100, -p->s.place.z / 100, 100 * p->s.tired.vigor, -q->s.place.x / 100,
        q->s.place.z / 100, moved.z / 100 * 60 / (LATELY - 1));
    for (int i = 0; i < LAB_SHOTS; ++i) { // if he were there in time
        const LabStrike how = {
            .charge = 1, .height = at.y / (float)p->is->height, .stature = (float)p->is->height, .precise = 1, .pace = 1
        };
        LabTiming with = lab_what_comes(p);
        with.answer = i;
        with.suits = lab_suits(&c->lab, i, &how);
        with.skill = p->s.meets.skill;
        printf(" %.0f", 2 * lab_window(&c->lab, &with).perfect + 1);
    }
    puts("");
}

static void other_luck(Bench *b, unsigned seed)
{
    luck = seed * 2654435761u;
    for (int i = 0; i < 3; ++i) chance();
    b->court->dice = (Random){ luck * 69069u + 1u, luck ^ 0x5bd1e995u };
}

static bool reads_choice(Bench *b,
    int who) // SHOT PLACE [n]; the dice of a turn are the
             // same whatever he plays
{
    char line[40], shot[8], then[8] = "";
    int place;
    if (!fgets(line, sizeof line, stdin) || sscanf(line, "%7s %d %7s", shot, &place, then) < 2) return false;
    Hand *h = &b->hand[who];
    const Hand like = hand_called(shot);
    other_luck(b, b->seed * 131u + (unsigned)++b->turns);
    h->mode = ONE_SHOT;
    h->shot = like.shot;
    h->place = place;
    h->follows = then[0] == 'n';
    decides(h, &b->court->who[who]);
    h->mode = ME;
    return true;
}

// ---- the match ----

static CourtScore counts(void *keeper, int winner,
    CourtCall call) // games of four points, for ever
{
    Tally *k = keeper;
    CourtScore *s = &k->s;
    s->second_serve = winner < 0 && (call == CALL_FAULT || s->second_serve);
    if (winner >= 0) {
        ++k->won[winner];
        ++s->points[winner];
        s->to_left_court = !s->to_left_court;
    }
    if (s->points[0] + s->points[1] == 4) {
        ++s->games[s->points[1] > s->points[0]];
        s->points[0] = s->points[1] = 0;
        s->server = !s->server;
        if ((s->games[0] + s->games[1]) % 2) s->far = !s->far;
    }
    if (s->games[0] + s->games[1] == 8) s->games[0] = s->games[1] = 0;
    return *s;
}

static bool is_new_ball(const Bench *b, int who)
{
    const Court *c = b->court;
    const Competitor *p = &c->who[who];
    return c->phase == PHASE_RALLY && c->turn == who && c->way.count && b->hand[who].hit_at != p->side.hit_at &&
        c->tick >= p->side.hit_at + REACTS;
}

static bool lets_it_go(Bench *b, int who) // he sees that, and lets it go
{
    enum { NEVER_LETS_GO = 1000 };

    if (b->court->who[!who].note.fate != 1 && b->court->who[!who].note.fate != 2) return false; // out, or into the net
    b->hand[who].hit_at = b->court->who[who].side.hit_at;
    b->hand[who].lets_go = NEVER_LETS_GO;
    b->hand[who].comes_in = false;
    return true;
}

static void ticks(Bench *b)
{
    CourtPad pads[2];
    for (int i = 0; i < 2; ++i)
        if (b->hand[i].mode == ME && is_new_ball(b, i) && !lets_it_go(b, i) && !reads_choice(b, i)) {
            stands_still(b, i);
            exit(0);
        }
    for (int i = 0; i < 2; ++i) plays(&b->hand[i], &b->court->who[i], &pads[i]);
    for (int i = 0; i < 2; ++i) b->was[i][b->court->tick % LATELY] = b->court->who[i].s.place;
    court_tick(b->court, pads);
}

// ---- the same ball, many shots: what is a shot worth? ----

typedef struct Tried {
    int count;
    float by[40];
    bool is_struck, is_in, has_won;
} Tried;

static Tried tries(Bench *b, unsigned which, unsigned dice) // in a copy
{
    enum { LONGEST = 5000, MANY = 35 }; // ticks; % of the point

    Tried t = { 0 };
    Hand *h = &b->hand[0];
    Competitor *p = &b->court->who[0];
    other_luck(b, which);
    const int seen = p->note.count, won = b->tally.won[0];
    const float loaded = meter_by_then(p), off = USUALLY_OFF * sharp;
    float *varies = &b->court->lab.rule[CPU_SAMENESS];
    const float usual = *varies;
    *varies = MANY;
    LabIdea i = lab_best_idea(p, loaded, off); // one of those that are worth a thought
    *varies = usual;
    if (chance() < 0.2f) i.comes_in = !i.comes_in;
    other_luck(b, dice);
    decides(h, p);
    takes(h, i.shot);
    h->up = i.aim.along;
    h->right = -i.aim.across;
    h->comes_in = i.comes_in;
    t.count = lab_judges_by(p, &i, loaded, off, t.by);
    for (int n = 0; n < LONGEST && b->court->phase != PHASE_OVER; ++n) {
        ticks(b);
        const ShotNote *s = court_note(b->court, 0);
        if (t.is_struck || s->count == seen) continue;
        t.is_struck = is_stroke(s) && shot_of(s) == i.shot;
        t.is_in = s->fate == 0;
        if (!t.is_struck || !t.is_in) return t;
    }
    t.has_won = b->tally.won[0] > won;
    return t;
}

static void trials(Bench *b, int points)
{
    enum { COPIES = 8 };

    for (int n = 0, balls = 0; n < points; ++n) {
        court_begins(b->court);
        while (b->court->phase != PHASE_OVER) {
            if (is_new_ball(b, 0) && !lets_it_go(b, 0)) {
                ++balls;
                const unsigned seed = (unsigned)(chance() * 16777216.0f);
                for (int k = 0; k < COPIES; ++k) {
                    int end[2];
                    if (pipe(end)) exit(1);
                    const pid_t copy = fork();
                    Tried t;
                    if (!copy) {
                        t = tries(b, seed + (unsigned)(k / 2) * 977u, seed + 5u + (unsigned)k * 1009u);
                        _exit(write(end[1], &t, sizeof t) == sizeof t ? 0 : 1);
                    }
                    close(end[1]);
                    if (copy < 0 || read(end[0], &t, sizeof t) != sizeof t) exit(1);
                    close(end[0]);
                    waitpid(copy, NULL, 0);
                    printf("%d %d %d %d %d", balls, k / 2, t.is_struck, t.is_in, t.has_won);
                    for (int i = 0; i < t.count; ++i) printf(" %.3g", t.by[i]);
                    puts("");
                }
            }
            ticks(b);
        }
    }
}

typedef struct Sum {
    int n, perfect, good, out, net, winners, held;
    float speed, fastest, deep, meter;
} Sum;

static void match(Bench *b, int points, bool tells)
{
    enum { LONGEST_POINT = 9000 }; // ticks

    static Sum sum[2][SHOTS_KNOWN];
    int shots = 0, endless = 0, aces = 0, returns_won = 0;
    for (int n = 0; n < points; ++n) {
        int seen[2] = { b->court->who[0].note.count, b->court->who[1].note.count }, whose = -1, in_point = 0;
        Sum *last = NULL;
        const int before = b->tally.won[0];
        court_begins(b->court);
        for (int i = 0; i < 2 && getenv("TIRED"); ++i) b->court->who[i].s.tired.vigor = set("TIRED", 1);
        int tick = 0;
        for (; tick < LONGEST_POINT && b->court->phase != PHASE_OVER; ++tick) {
            ticks(b);
            for (int i = 0; i < 2; ++i) {
                const ShotNote *s = court_note(b->court, i);
                if (s->count == seen[i]) continue;
                seen[i] = s->count;
                ++shots;
                ++in_point;
                if (tells) tells_shot(b, i);
                last = NULL;
                whose = i;
                if (!is_stroke(s) && s->kind != LOB && s->kind != DROP_SHOT) continue;
                Sum *u = &sum[i][shot_of(s)];
                const char *how = word_for(b, s);
                ++u->n;
                u->out += s->fate == 1;
                u->net += s->fate == 2;
                u->perfect += how[0] == 'p';
                u->good += how[0] == 'g' || how[0] == 'v';
                u->speed += s->speed;
                u->fastest = at_least(u->fastest, s->speed);
                u->deep += s->deep;
                u->meter += s->loaded;
                last = s->fate == 0 ? u : NULL;
            }
        }
        const int winner = b->tally.won[0] > before ? 0 : 1;
        if (tells) printf("= %c\n", winner ? 'B' : 'A');
        endless += tick == LONGEST_POINT;
        aces += in_point == 1;
        if (last && whose == winner) ++last->winners;
        returns_won += in_point == 2 && whose == winner;
    }
    printf("match %s %s won %d %d shots %.2f endless %d aces %d returns %d\n", b->hand[0].name, b->hand[1].name, b->tally.won[0],
        b->tally.won[1], (double)shots / points, endless, aces, returns_won);
    for (int i = 0; i < 2; ++i)
        for (int k = 0; k < SHOTS_KNOWN; ++k) {
            const Sum *u = &sum[i][k];
            const float all = (float)u->n;
            if (u->n)
                printf("shot %c %s n %d perfect %d good %d out %d net %d winners %d "
                       "kmh %.0f fastest %.0f deep %.0f meter %.0f\n",
                    i ? 'B' : 'A', SHOT_NAME[k], u->n, u->perfect, u->good, u->out, u->net, u->winners, u->speed / all,
                    u->fastest, u->deep / all, 100 * u->meter / all);
        }
}

// ---- to begin with ----

static void *all_of(const char *dir, const char *name, size_t *size)
{
    char path[500];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "rb");
    if (!f) {
        perror(path);
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    *size = (size_t)ftell(f);
    rewind(f);
    void *b = malloc(*size + 1);
    if (fread(b, 1, *size, f) != *size) exit(1);
    fclose(f);
    return b;
}

// ---- tables ----

// Every shot by a usual player and by the best there could be, timed perfectly at a good height, hit across the court.
static void tables(const Court *c)
{
    static const struct {
        const char *name;
        float stroke, charge, red;
    } HE[] = { { "worst   30", 30, 1, 0 }, { "usual   76", 76, 1, 0 }, { "Federer 93", 93, 1, 0 }, { "best   100", 100, 1, 1 } };

    static const struct {
        const char *name;
        float along;
    } TO[] = { { "deep", 1 }, { "sideways", 0 }, { "short", -1 } };

    const float LINE = 1189, STATURE = 185, THERE = 300; // cm; behind the bounce
    printf("%-13s %-13s %-9s %5s %8s %6s %5s %6s %8s %8s %7s\n", "shot", "player", "aimed", "km/h", "1 in 10", "net cm", "rpm",
        "deep", "spread", "flight s", "3 m on");
    for (int shot = 0; shot < LAB_SHOTS; ++shot)
        for (int i = 0; i < 4; ++i)
            for (int k = 0; k < (i == 3 ? 3 : 1); ++k) {
                enum { MOST = 400 };

                Spot at[MOST];
                LabFlight f;
                LabCluster to;
                const float skill = lab_skill(&c->lab, roster_skill("forehand", HE[i].stroke), 1);
                const LabPace pace = lab_pace(&c->lab, skill);
                const LabStrike how = { .charge = HE[i].charge,
                    .red = shot < LAB_TAPS ? 0 : HE[i].red,
                    .height = 105 / STATURE,
                    .skill = skill,
                    .incoming = 55,
                    .precise = 1,
                    .pace = lab_pace_drawn(&pace, 0) };
                const int n = court_lab_flight(
                    c, shot, (LabAim){ TO[k].along, 1 }, (Spot){ -LINE - 60, 105, -100 }, &how, &f, &to, at, MOST);
                int bounce = 1;
                while (bounce < n - 1 && at[bounce].y > 6) ++bounce;
                int there = bounce;
                while (there < n - 1 && at[there].x < at[bounce].x + THERE) ++there;
                printf("%-13s %-13s %-9s %5.0f %8.0f %6.0f %5.0f %6.0f %3.0f/%-3.0f %8.2f %7.0f\n", LAB_SHOT_NAME[shot],
                    HE[i].name, TO[k].name, f.speed, f.speed * pace.fastest / how.pace, f.clearance, f.turns, to.middle.x,
                    to.depth, to.side, bounce / 60.0f, at[there].y);
            }
}

static float beyond(float x) // how often a shot is further off to one side than that, in spreads
{
    const float MOST = 1.6f, SIGMA = 0.78f;
    return x >= MOST ? 0 : x <= -MOST ? 1 : 0.5f * erfcf(x / (SIGMA * 1.41421f));
}

// How often each shot of a usual player goes wrong, by how well he times it: deep and across the court, standing, at a good height.
static void failures(const Court *c)
{
    static const struct {
        const char *name;
        float costs, early;
    } AT[] = { { "perfect", 0.01f, 1 }, { "very good", 0.08f, 1 }, { "good, early", 0.23f, 1 }, { "good, late", 0.23f, -1 },
        { "early", 0.55f, 1 }, { "late", 0.55f, -1 }, { "far off", 1, 1 } };

    static const float CHARGE[] = { 1, 0.4f };
    const float BASELINE = 1189, SIDELINE = 411, STATURE = 185;
    printf("\n%-13s %-12s %6s | %5s %7s %6s %12s | %5s %5s %5s\n", "shot", "timing", "meter", "km/h", "net cm", "+-", "lands",
        "net", "long", "wide");
    for (int shot = 0; shot < LAB_SHOTS; ++shot)
        for (int m = 0; m < (shot < LAB_TAPS ? 1 : 2); ++m)
            for (size_t i = 0; i < sizeof AT / sizeof *AT; ++i) {
                Spot at[400];
                LabFlight f;
                LabCluster to;
                const LabStrike how = { .charge = CHARGE[m],
                    .height = 105 / STATURE,
                    .skill = 0.65f,
                    .incoming = 45,
                    .precise = 1,
                    .pace = 1,
                    .costs = AT[i].costs,
                    .early = AT[i].early };
                court_lab_flight(
                    c, shot, (LabAim){ .along = 1, .across = 1 }, (Spot){ -BASELINE - 60, 105, -100 }, &how, &f, &to, at, 400);
                const LabMiss h = lab_misses(&c->lab, shot, &how);
                printf("%-13s %-12s %6.0f | %5.0f %7.0f %6.0f %5.0f+-%-4.0f | %4.0f%% %4.0f%% %4.0f%%\n", LAB_SHOT_NAME[shot],
                    AT[i].name, 80 * CHARGE[m], f.speed, f.clearance, h.spread, to.middle.x, to.depth,
                    100 * beyond(f.clearance / h.spread), 100 * beyond((BASELINE - to.middle.x) / to.depth),
                    100 * beyond((SIDELINE - fabsf(to.middle.z)) / to.side));
            }
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "words")) { // every lever, as the page gets them
        static char words[1 << 17];
        fwrite(words, 1, (size_t)lab_write(words, sizeof words), stdout);
        return 0;
    }
    const bool is_trial = argc == 6 && !strcmp(argv[2], "trials"), is_match = argc == 6 && !strcmp(argv[2], "points"),
               is_desk = argc == 5 && !strcmp(argv[2], "turns");
    const bool is_table = argc == 3 && !strcmp(argv[2], "tables");
    if (!is_match && !is_trial && !is_desk && !is_table) {
        puts("bench PACKS points N NEAR FAR | bench PACKS trials N BEST FAR | "
             "bench PACKS turns NEAR FAR | bench PACKS tables");
        return 1;
    }
    const char *dir = argv[1];
    size_t size;
    char trouble[LONGEST_TROUBLE];
    CourtFiles f = { .players = { .recordings = all_of(dir, "recordings.ts4r", &size) } };
    f.players.moves = all_of(dir, "moves.ts4l", &f.players.moves_size);
    RuleFiles *r = &f.rules;
    r->actions.text = all_of(dir, "actions.txt", &r->actions.size);
    r->tuning.text = all_of(dir, "tuning.txt", &r->tuning.size);
    r->shots.text = all_of(dir, "shots.txt", &r->shots.size);
    r->targets.text = all_of(dir, "targets.txt", &r->targets.size);
    r->swings.text = all_of(dir, "swings.txt", &r->swings.size);
    static Roster roster;
    const void *players = all_of(dir, "players.txt", &size);
    if (!read_roster(&roster, players, size)) return 1;

    enum { ALWAYS_THIS_SERVE = 7 };

    static Bench b;
    int who[2] = { 0, 0 };
    if (getenv("WHO") && sscanf(getenv("WHO"), "%d,%d", &who[0], &who[1]) == 1) who[1] = who[0];
    b.seed = (unsigned)set("SEED", 7);
    luck = b.seed * 7919u;
    sharp = set("SHARP", 1);
    b.court = court_open(&f, &roster.who[who[0]], &roster.who[who[1]], is_desk ? ALWAYS_THIS_SERVE : b.seed, trouble);
    if (!b.court) {
        puts(trouble);
        return 1;
    }
    Lab lab = lab_usual();
    if (getenv("LAB")) {
        size_t bytes;
        char *text = all_of(getenv("LAB")[0] == '/' ? "" : ".", getenv("LAB"), &bytes);
        text[bytes] = 0;
        if (!lab_read(&lab, text)) {
            puts("the game does not know a line of that file");
            return 1;
        }
    }
    lab.is_on = true;
    court_plays(b.court, &lab);
    if (is_table) {
        tables(b.court);
        failures(b.court);
        return 0;
    }
    court_clay(b.court, set("CLAY", 0) > 0);
    b.tally.s = (CourtScore){ .games_to_win = 6, .most_sets = 3 };
    court_scores(b.court, counts, &b.tally);
    court_fresh(b.court, &b.tally.s);
    for (int i = 0; i < 2; ++i) {
        b.hand[i] = hand_called(argv[argc - 2 + i]);
        court_human(b.court, i, b.hand[i].mode != COMPUTER);
        court_assists(b.court, i, b.hand[i].mode != COMPUTER);
    }
    if (is_trial) {
        trials(&b, atoi(argv[3]));
        return 0;
    }
    match(&b, is_match ? atoi(argv[3]) : 1, is_desk || getenv("TELL"));
    court_close(b.court);
    return 0;
}
