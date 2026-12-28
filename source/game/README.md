# OpenTennis engine

The C engine runs both [Original](../docs/what-decides.md) and [New](../docs/shot-lab.md). Keyboard and touch input enter through [the browser adapter](platform/web/main.c).

## One frame, from a key to the picture

Sixty times a second, in this order. Every step is one function; read them in turn and you have read the game.

| | Function | What happens |
|---|---|---|
| 1 | `keys_now()` and `pad_of()` in `platform/web/main.c` | The keys become a `CourtPad`: direction, shot buttons, "to the net". |
| 2 | `match_tick()` in `match/match.c` | The next point is begun if it is time; then the court plays on. |
| 3 | `court_tick()` in `play/court.c` | A sixtieth of a second of tennis: steps 4 to 8, for both players. |
| 4 | `player_hears_pad()` in `play/keys.c`, `mind_runs()` in `play/mind.c` | What he is after now: he serves, plays a ball, waits for one, or reacts to the end of the point. The computer decides in the same places, by `rules/computer_styles.c`. |
| 5 | `think()` in `play/run.c` | Where on the ball's way he will meet it (`choosing.c`), and how he gets there (`run_states.c`, `run_enter.c`). |
| 6 | `swing_goes_on()` in `play/receive.c` | From the button to the swing: charge, let go, find the swing that fits now (`search.c`). |
| 7 | `strike()` in `play/striker.c` | The racket meets the ball: how well, where to, in or out (`aiming.c`), and the flight that takes it there (`launching.c`). |
| | `rally.c`, `lab_play.c`, `lab_mind.c` in `play/` | In the new game these take over from 6 and 7 for the strokes from the ground: the meter and the timing, the shot, the computer's choice. |
| 8 | `ball_flies()` in `play/ball.c`, `player_moves_body()` in `play/player.c` | The ball moves on, bounces, hits the net; `umpire.c` says when it is over. The bodies move on. |
| 9 | `display_tick()`, `camera_tick()` in `match/` | Score, stamina, icons; the camera follows. |
| 10 | `sounds_tick()` in `match/sounds.c` | What is to be heard of all this: it compares the match with how it was a tick ago and asks for sounds by name. |
| 11 | `draw()` in `platform/web/main.c` | The court, the people, the ball, the display. |

Everything a player is, knows and does stands in one record, `Competitor` (`play/player.h`); the numbers the formulas look at are in its `s`
(`play/state.h`), in named groups: `p->s.run.place`, `p->s.timing.at`. Every group belongs to one part of him (legs, racket, waiting,
form, keys), which alone may change it: `state.h` says to whom, and `tools/match/owners.py` sees to it. Everything about the point is in `struct Court` (`play/court_state.h`).
Nothing is copied from one record to another, and nothing is called through a pointer but the formulas in `rules/`.

## The folders

A folder only uses the ones above it in this list, and `names.h`; `rules/` also reads the player's record, `play/state.h`.

| Folder | What it is |
|---|---|
| `player/` | a body: which clip follows which, bones, feet, how a swing is bent to the ball. Begin with `live.h` |
| `move/` | reckons with places and paces: where a ball can be met, how fast to run. Numbers in, numbers out, as in the next three |
| `flight/` | the ball: air, spin, bounce, net. `fly.h` |
| `point/` | the serve, what is in and out, tiredness, the book of the match |
| `swing/` | which shot, how it is aimed, where it can go |
| `rules/` | the formulas: how good a shot is, what the computer likes. `shots/` has a table of numbers for every shot |
| `play/` | a point with two whole players. `court.h` is all that others need |
| `screen/` | plays the scenes of the display. `scene.h` |
| `match/` | a match for whoever shows it: score, pauses, cameras, drawing, sound |
| `platform/web/` | the browser: `main.c` the clock and the picture, `files.js` what is loaded, `pictures.js` unpacks pictures, `link.js` and `wires.js` two people who play each other, `server/` the server they meet at, `menu.js` the pause menu, `lab.js` the levers of the new game, `keys.js`, `settings.js`, `sound.js` |

Lengths are cm, angles radians, times ticks of 1/60 second, unless a comment says otherwise. x runs along the court with the net at 0.
"His own view" is the court turned so that he stands where x is below 0.

## Two people

Each computer plays the whole match itself. They tell each other only the keys (`platform/web/link.js`). What the other one presses is guessed until it
is known; after a wrong guess everything is put back as it was before that tick, and played again (`match/online.h`). So whatever changes in a
tick has to be among the parts that are kept: `match_parts()`, `court_parts()`, `live_parts()` list them. All that works because the same seed and the same keys make the same match: nothing in `play/` may look at the clock, the screen or the
browser's dice. Every second both compare `match_mark()`. The second player is shown `match_turned()`, the match with its two ends changed over.

## Changing the game

Edit the source files below, then [rebuild the browser game](../../README.md#rebuild).

| Source | What it controls |
|---|---|
| [players.txt](../packs/players.txt) | Roster, ratings, handedness and player styles |
| [tuning.txt](../packs/tuning.txt) | [150 native settings](../docs/tuning-reference.md) for movement, timing, serves and other engine behavior |
| [actions.txt](../packs/actions.txt) and [swings.txt](../packs/swings.txt) | Movement transitions and available swings |
| [shots.txt](../packs/shots.txt), [targets.txt](../packs/targets.txt) and [shot rules](rules/shots/) | Original shot behavior and target data |
| [lab_words.c](play/lab_words.c) | [652 New settings](../docs/new-mode.md) and defaults |
| [Sound lists and clips](../packs/sounds/) | Match audio |

The [packs](../packs/) include player and court models, movement definitions in `moves.ts4l`, animation recordings in `recordings.ts4r` and optimized versions in `light/`.

## Regression checks

From `source/`, run `sh tools/match/same.sh note` before a change to record a baseline. Run `sh tools/match/same.sh` afterward to compare 1,800 Original points and 400 New points. Run `sh tools/match/online.sh` to test multiplayer synchronization.
