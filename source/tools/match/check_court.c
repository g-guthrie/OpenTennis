// Lets the two players of game/play play points against each other and says what came of it.
//   cc -O2 -ffp-contract=off -Igame -o check_court tools/match/check_court.c game/play/*.c ... && ./check_court work/match/next 20 [show]
#include "play/court_state.h"
#include "play/roster.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *all_of(const char *dir, const char *name, size_t *size)
{
    char path[500]; snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); exit(1); }
    fseek(f, 0, SEEK_END); *size = (size_t)ftell(f); rewind(f);
    void *b = malloc(*size); if (fread(b, 1, *size, f) != *size) exit(1);
    fclose(f); return b;
}
// With PLACES=1: every place a player had for the ball he gave up.
static void dump_places(Court *c, int who)
{
    const Competitor *p = &c->who[who];
    const Mover *m = &p->move;
    printf("      gives up: tick %d, at %.0f %.0f, bounce %d of %d, state %d, least %g %g\n", c->tick, p->s.place.x, p->s.place.z, p->path.bounce, p->path.count, p->s.run.now, m->found[0].least, m->found[1].least);
    for (int i = 0; i < p->path.count; i += 6) printf("      %3d tick %d ball %.0f %.0f %.0f | %.0f %.0f %08X %.3g | %.0f %.0f %08X %.3g\n", i, p->path.at[i].tick, p->path.at[i].at.x, p->path.at[i].at.y, p->path.at[i].at.z,
        m->store[0].at[i].x, m->store[0].at[i].z, m->store[0].kind[i], m->store[0].speed[i], m->store[1].at[i].x, m->store[1].at[i].z, m->store[1].kind[i], m->store[1].speed[i]);
}
// One number for all that is to be seen of a tick: the ball, the score of the moment and every bone of both.
static uint64_t seen_so_far = 14695981039346656037u;
static void sees(const void *what, size_t size) { const unsigned char *b = what; for (size_t i = 0; i < size; ++i) seen_so_far = (seen_so_far ^ b[i]) * 1099511628211u; }
static void sees_tick(const CourtView *v)
{
    const int plain[] = { v->phase, v->call, v->winner, v->hitter, v->tick, v->serve_begun, v->in_hand }; sees(plain, sizeof plain);
    const float ball[] = { v->ball.x, v->ball.y, v->ball.z, v->ball_speed, v->miss }; sees(ball, sizeof ball);
    for (int i = 0; i < 2; ++i) {
        const CourtPlayer *p = &v->who[i]; int count; const Bone *bones = live_bones(p->body, &count); const Spot at = live_place(p->body);
        const int is[] = { p->serves, p->asks, p->struck, p->aims, p->lets_go, count }; sees(is, sizeof is);
        const float has[] = { p->charge, p->timing, p->vigor, p->stamina, at.x, at.y, at.z }; sees(has, sizeof has);
        for (int k = 0; k < count; ++k) { const Bone *b = &bones[k]; const float f[] = { b->at.x, b->at.y, b->at.z, b->turn.x, b->turn.y, b->turn.z, b->turn.w, b->size.x, b->size.y, b->size.z }; sees(f, sizeof f); }
    }
}
typedef struct Tally { CourtScore s; } Tally;                          // a made-up score: four points a game, ends change every other game
static CourtScore tally(void *keeper, int winner, CourtCall call)
{
    Tally *k = keeper; CourtScore *s = &k->s;
    s->second_serve = winner < 0 && (call == CALL_FAULT || s->second_serve);
    if (winner >= 0) { ++s->points[winner]; s->to_left_court = !s->to_left_court; }
    if (s->points[0] + s->points[1] == 4) { ++s->games[s->points[1] > s->points[0]]; s->points[0] = s->points[1] = 0; s->server = !s->server; if ((s->games[0] + s->games[1]) % 2) s->far = !s->far; }
    if (s->games[0] + s->games[1] == 8) s->games[0] = s->games[1] = 0;
    return *s;
}
int main(int argc, char **argv)
{
    const char *dir = argv[1]; const int points = argc > 2 ? atoi(argv[2]) : 10, show = argc > 3 ? atoi(argv[3]) : 0; size_t z;
    setvbuf(stdout, NULL, _IOLBF, 0);
    CourtFiles f = { .players = { .recordings = all_of(dir, "recordings.ts4r", &z) } };
    f.players.moves = all_of(dir, "moves.ts4l", &f.players.moves_size);
    RuleFiles *r = &f.rules; char trouble[LONGEST_TROUBLE];
    r->actions.text = all_of(dir, "actions.txt", &r->actions.size);
    r->tuning.text = all_of(dir, "tuning.txt", &r->tuning.size); r->shots.text = all_of(dir, "shots.txt", &r->shots.size);
    r->targets.text = all_of(dir, "targets.txt", &r->targets.size); r->swings.text = all_of(dir, "swings.txt", &r->swings.size);
    static Roster roster; const void *players = all_of(dir, "players.txt", &z);
    if (!read_roster(&roster, players, z)) { printf("players.txt, line %d: not understood\n", roster.bad_line); return 1; }
    Court *c = court_open(&f, &roster.who[0], &roster.who[1], 20261224u, trouble); if (!c) { puts(trouble); return 1; }
    static const char *const CALL[] = { "", "out", "fault", "net", "let", "missed" };
    int rallies = 0, hits = 0, none = 0;
    if (getenv("NEW")) { Lab lab = lab_usual(); lab.is_on = true; court_plays(c, &lab); } // the new game, as it is tuned
    if (getenv("CLAY")) court_clay(c, true);
    if (getenv("HUMAN")) court_human(c, 0, true);                             // the near one is played by the simple hand below
    static Tally kept = { .s = { .games_to_win = 6, .most_sets = 3 } }; court_scores(c, tally, &kept); court_fresh(c, &kept.s);
    const int swaps = getenv("SWAP") ? atoi(getenv("SWAP")) : 0;      // SWAP=n: two others from the roster every n points, every other time in the middle of a point
    int next = getenv("FIRST") ? atoi(getenv("FIRST")) : 0;
    for (int n = 0; n < points; ++n) {
        if (swaps && n % swaps == 0) {
            if (n / swaps % 2) { CourtPad idle[2] = { { 0 } }; court_begins(c); for (int t = 0; t < 150 + 37 * (n % 7); ++t) court_tick(c, idle); }
            const int a = next % roster.count, b = (next * 7 + 3) % roster.count; ++next;
            if (!court_changes(c, 0, &roster.who[a]) || !court_changes(c, 1, &roster.who[b])) return 1;
            printf("%s against %s\n", roster.name[a], roster.name[b]);
        }
        CourtPad pads[2] = { { 0 } }; CourtView v; memset(&v, 0, sizeof v); int t, last = -1, stroke = 0;
        court_begins(c);
        for (t = 0; t < 3000; ++t) {
            if (getenv("HUMAN")) {                                            // serves flat, runs to where the ball will pass, holds topspin until it is near
                const Competitor *p = &c->who[0]; CourtPad *k = &pads[0]; memset(k, 0, sizeof *k); int near = -1; float best = 1e9f;
                if (c->phase == PHASE_SERVE && c->server == 0) k->flat = t > 60 && t < (getenv("RELEASE") ? atoi(getenv("RELEASE")) : 140);
                else if (c->turn == 0 && c->way.count) {
                    for (int i = 0; i < c->way.count; ++i) { const float d = fabsf(own_view(c->way.moment[i].at, p->is_far).x - p->s.place.x); if (d < best) { best = d; near = i; } }
                    const float ball = own_view(c->way.moment[near].at, p->is_far).z, side = p->s.place.z - (ball + (ball < p->s.place.z ? 70.0f : -70.0f)); const int left = c->way.moment[near].tick - c->tick;
                    k->right = side > 25 ? 1 : side < -25 ? -1 : 0; k->topspin = left > 45; k->to_net = getenv("NET") != NULL;
                }
            }
            if (getenv("NET") && c->turn != 0 && c->phase == PHASE_RALLY) { pads[0].to_net = true; pads[0].up = 0.7f; pads[0].right = t / 25 % 2 ? 0.7f : -0.7f; }       // comes in, and changes its mind all the time
            if (getenv("SIDE") && c->turn != 0 && c->phase == PHASE_RALLY) { pads[0].right = (float)atof(getenv("SIDE")); pads[0].up = 0; pads[0].to_net = false; }
            court_tick(c, pads); court_view(c, &v); sees_tick(&v);
            for (int i = 0; i < 2; ++i) {                                      // jumps, and pushes that nobody follows
                static Spot was[2]; static int still[2]; const Competitor *p = &c->who[i]; const float step = t ? spot_length(spot_sub(p->s.place, was[i])) : 0; was[i] = p->s.place;
                if (step > 20) printf("    %4d %d jumps %.0f cm\n", t, i, step);
                still[i] = i == 0 && hypotf(pads[0].right, pads[0].up) > 0.9f && step < 1.0f && c->phase == PHASE_RALLY && !v.who[0].asks ? still[i] + 1 : 0;
                if (still[i] == 20) printf("    %4d %d stands still although pushed: at %.0f %.0f clip %08X\n", t, i, p->s.place.x, p->s.place.z, live_plays(p->body));
            }
            if (show && t % show == 0) for (int i = 0; i < 2; ++i) {
                const Competitor *p = &c->who[i]; const Act *act = newest_act(&p->acts);
                printf("  %4d %d act %s %-3d run %2d swing %d chosen %3d at %7.0f %6.0f clip %08X sw %d ball %6.0f %4.0f %6.0f steered %d push %.2f %5.2f feet %.2f %5.2f held %.2f pad %.1f %.1f turn %d\n", t, i, act->action->name, p->acts.count, p->s.run.now, p->s.swing.state, p->s.run.place, p->s.place.x, p->s.place.z, live_plays(p->body), live_contact(p->body), v.ball.x, v.ball.y, v.ball.z, (int)p->s.steered, p->s.steer.way.strength, p->s.steer.way.heading, p->s.steer.feet.strength, p->s.steer.feet.heading, p->s.steer.held.strength, pads[i].right, pads[i].up, c->turn);
            }
            for (int i = 0; i < 2; ++i) if (v.who[i].struck) { printf("    %4d %d plans %08X rules %08X verdict %d power %.2f to %.0f %.0f\n", t, i, c->who[i].s.shot.type, name_sum(SHOT_FORMULAS[c->who[i].s.shot.rule - 1].name), kept_shot(&c->who[i])->fate, c->plan.power, c->who[i].s.aim.target.x, c->who[i].s.aim.target.z); }
            static int state[2]; for (int i = 0; i < 2; ++i) { const int now = c->who[i].s.swing.state; if (getenv("PLACES") && ((now == SWING_MISSES && state[i] != now) || (atoi(getenv("PLACES")) == t && i == 0))) dump_places(c, i); state[i] = now; }
            if (c->sent_by) { ++stroke; last = v.hitter; printf("    %4d %d hits, miss %.0f\n", t, v.hitter, v.miss); }
            if (v.phase == COURT_OVER) break;
        }
        printf("point %d: %d ticks, %d hits, last %d, %s, winner %d, seen %016llx\n", n, t, stroke, last, CALL[v.call], v.winner, (unsigned long long)seen_so_far);
        if (stroke > 1) ++rallies; hits += stroke; none += t == 3000;
    }
    printf("%d points, %d hits, %d rallies, %d that never ended\n", points, hits, rallies, none);
    court_close(c);
    return 0;
}
