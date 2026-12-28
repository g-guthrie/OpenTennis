# What decides a point

What the game takes in to settle each thing that matters in a point: how well a ball is hit, how hard, whether it stays in, how a
player runs. Read from the code on 2026-12-26; the file that does it stands beside each. Nothing here is a plan or a wish.

60 ticks are a second. "Ease", "quality" and the like go from 0 to 1.

## The chain of one shot

1. The other one hits. The whole flight of the ball is known from that tick on, and every moment of it is judged: can he get there,
   and does he like the ball there (`play/judging.c`).
2. He runs to the moment that was chosen (`play/mover.c`, `play/run_states.c`).
3. The button is held and let go. That gives the **charge** and the **timing** (`play/receive.c`, `play/swinger.c`).
4. A swing is found that meets the ball from where his feet are (`play/search.c`).
5. As the racket touches: **ease**, then **quality**, **grade**, **power**, and the **chances** of a fault (`rules/shots/`).
6. Dice settle in, out or net. Only then the flight is worked out that takes the ball there (`swing/verdict.c`, `play/launching.c`).

So the ball never goes out because of how it flew. It is decided first, and flown to fit.

## At rest, in place, feet set

There is no single "at rest". There are four separate things, and each is used for something else.

| Name in the code | True when | What it changes |
|---|---|---|
| `meets.is_planted`: **feet set** | see below | quality or power of most shots, a little; which swings may start |
| `run.ticks_running` | starts again at 0 when his body is hardly being moved, or while a clip of standing ready begins; else counts up | only which clip he sets off with, a fresh or a weary one; no shot asks for it |
| `wait.ticks_in_place` | counts while he waits sideways no further than 50 cm from the stretch between the middle and his waiting place | the same, only which clip he sets off with |
| `run.now` is `RUN_THERE` | he has arrived: his last step ends less than 40 cm to the side of the place and some 20 to 30 cm before or behind it, more than 10 ticks before the ball | he stops looking for another place, and stands to swing |

**No rule asks "is he standing still?" when he hits.** A shot looks at three other things instead: were the feet set, how far and
how fast he had to run, and how far he has to stretch.

### What "feet set" means

It is one kind of last step, not a state of his body. While he runs or takes small steps to a ball, the game asks in every tick
whether there is a recorded last step that ends in the swing. All of this has to hold (`swing_wish` in `move/planner.c`, numbers in
`tuning.txt`):

- the ball that comes is going to be in
- he stands more than 100 cm from where it bounces (`swing-step-from-bounce`)
- he meets it between 50 and 200 cm high (`swing-step-height`)
- the place lies ahead of him, not more than about 100 degrees off straight towards the net
- the step ends in time: at the earliest 20 ticks before the ball, 30 in a hurry (`swing-step-earliest`), at the latest with it
- a recorded step fits from the foot he is on, and ends within 60 cm of the place (`swing-step-off`)

If there is one he takes it, and his feet count as set until the next ball. If he walked to the right place long before and just
stands there, they do **not** count as set: `RUN_THERE` alone gives nothing.

### What set feet are worth

| Shot | Worth |
|---|---|
| slice and topspin with finesse (a tap) | +0.10 quality |
| flat with finesse | +0.05, up to +0.10 with skill |
| the three usual strokes | +0.05 quality |
| slice with power | +0.10 power, nothing for the aim |
| topspin and flat with power | nothing |
| risk shots, topspin and slice | +0.10 quality and +0.10 power |
| risk shot, flat | +0.05, up to +0.10 with skill, quality only |
| drop shot and lob | +0.10 of what their power goes by |
| volleys, smashes, returns, serves | nothing |

They never lower the chance of a fault directly. They also open the list of big swings, and let the swing start without waiting for a
better one (`play/receive.c`, `play/search.c`).

## Timing

`timing.at`: -1 far too early, 0 perfect, 1 far too late. "Perfect" is from -0.1 to 0.1.

It takes in only the ticks between letting go of the button and the moment the ball crosses his line, measured 50 cm ahead of the body.
20 ticks before is exactly 0, so perfect is letting go some 18 to 22 ticks before, a window of about 0.07 seconds. For volleys the
numbers are nearly the same. The table for an eager player equals the one for a calm player, so today skill makes no difference to the
window itself; it only softens what bad timing costs. (`sees_timing` in `play/swinger.c`, `timing-calm` and the rest in `tuning.txt`)

The computer does not press. It draws its timing, and draws worse when the ball is far (2 to 6 m), when it has to run fast (2 to 6 m/s),
when it is tired and when the ball is fast (`rule_computer_lets_go`).

## Charge

Held for 1.25 seconds is full, in a straight line. Under 0.15 is a tap: finesse. From 0.7 it is a shot with power. In between it is the
usual stroke. A full charge makes a hard ball a little harder still to play and to keep in.

## Ease: how easy this ball is

Nearly everything about body and ball goes in here, and only then meets the timing (`ease_of_ball`, `ease_to_play` and
`ease_to_keep_in` in `rules/shots/parts.c`, numbers for each stroke in `rules/shots/stroke_numbers.c`). A ground stroke begins at 0.8 (a few at 0.7), and:

| Takes in | Effect |
|---|---|
| height of the ball | a low ball costs up to 0.2 to 0.4 |
| speed of the ball at contact, km/h | costs up to 0.1 to 0.6 as it nears 60 |
| stretching for it (the swing's own label) | costs 0.4 to 0.8; with the talent 0.2 to 0.3 |
| half volley: up to 20 ticks after the bounce | costs 0.2 to 0.5 at the bounce, 0.1 to 0.3 after 15 ticks; at most 0.3 with the talent |
| slow, comfortably high and well inside the court | adds 0.2: a ball that invites |
| out wide, more than 4 m from the middle | costs 0.2 to 0.3 at 5 m |
| worn out (vigor under 0.2, for some under 0.4) | costs up to 0.1 to 0.3 |
| low slice of one with that talent | costs up to 0.3 |
| heavy topspin of the other one | costs 0.1 to 0.2 |
| full charge | costs 0.05 to 0.15 |
| **how far and how fast he ran** | **meant to cost up to 0.6, does nothing: next section** |

### Running costs a ground stroke nothing

The penalty for a long run is written for 300 to 600, which must be centimetres. The number it is given is in metres, so it would have
to be a run of 300 metres. It is 0 for every ball. This is so in the original too: the function that measures the run was proven equal to
the original's (8868E248), and so were the rules that read it. We kept it.

It holds for the nine ground strokes, the drop shot and the lob. The following do count the run, because they were written for metres:

- volleys and risk shots, by `difficulty`: 2 to 6 m, 2 to 6 m/s, and how well he likes the place
- the chance of the net for slice and topspin: 2 to 8 m, 2 to 6 m/s
- the chance of the net for flat: 2 to 6 m/s

A long run still hurts a ground stroke in roundabout ways: he stretches, meets the ball low or late, has less time to charge, and tires.

## Quality and grade: how close to the lines

Takes in ease and timing together (an easy ball forgives bad timing, a hard one does not), then adds set feet, talents (at most 0.3
altogether) and a ball that asks to be put away. This is cut into five grades: 0.2, 0.4, 0.6, 0.8 and 1.

Then **dice**: every grade has a spread of outcomes, better with skill. A person at the keys gets up to 0.15 more for good timing in the
two best grades; the computer does not (`rule_strike_quality`, `rule_computer_strike_quality`).

The result picks how far out the target may be, from a small field in the middle of the court to the lines. The direction held picks the
spot on that field's edge; with nothing held it is the middle. A shot also falls short of its target, by dice, by up to 6 m when badly struck.
A shot that would pass near the opponent is moved further away from them, by grade and skill.

## Power

Takes in ease and timing again (with their own numbers), the rating for power, the skill of that side, and which stroke it is. A stroke
with power counts the charge most: 0.8 of it for the slice, with the timing the other 0.2. Against a fast ball, slice and flat without
power lose pace unless well timed.

## In, out or net

| Chance | Takes in |
|---|---|
| out | ease to keep it in, timing, skill (for power shots how full the charge was), the rally's length for one with that talent, and the range of errors that belongs to the swing |
| net, slice and topspin | run, speed of the ball, aiming short with a high ball, half volley, skill, timing |
| net, flat | speed of the run, aiming deep or short with a low ball, a ball that invites, timing |
| touches the cord and goes over | how closely it passes: 2 % at 40 cm over the net or less, 0 at 60 |
| off the frame | time to the ball, vigor, skill, dice; or out of reach and mistimed |

An error under a small limit counts as none at all. A shot cannot be sent out where his swing cannot send it: then it goes over the
nearest line within 2 m, or stays in.

## Other shots

| Shot | Takes in, besides timing |
|---|---|
| volleys | rating for volleys, speed and height of the ball, `difficulty`, whether it is his first volley of the point, how fast the stick was just pushed, the reflex clip, vigor. Not: set feet |
| returns | rating for returning, speed and height of the serve, aiming short, dice, points played in the game for one talent. Not: set feet, run |
| risk shots | `difficulty`, skill, speed of the ball, set feet, running round the ball, how fast the stick was just pushed |
| drop shot, lob | skill, charge, set feet, where he aims, where the opponent stands |
| serve | rating for serving and power, how far the stick is held, how long the button was held, the toss's timing, vigor, points in the game and who leads for two talents |

## Which swing he plays

Every kind of swing in `swings.txt` names one condition (`swing/suits.c`). They ask for: the metres a second he would need to reach the
ball on the easier side, timing now, charge, set feet, whether he runs round the ball, his place, a slice or a drop shot, time enough for
a good volley, talents. The swing then has to start from the clip he is in, on the right foot, and reach the ball: that is why the same
press can give another stroke.

## How fast he moves

| Thing | Takes in |
|---|---|
| liveliness and pace | rating for speed, vigor, how badly he has to hurry, time left |
| legs right after a shot | vigor, rating for speed, near the net (and rating for volleys), out of place: more than 3 m to the side, or between 6 and 11 m from the net |
| own pace at a walk or jog | vigor |
| how wearily he sets off | vigor, rating for returning, how far it is, the two "at rest" counts above, dice |

## Tiredness

`vigor`: 1 fresh, 0 worn out (`point/tiredness.c`). Within a point it takes in: running (hardest where he turns or speeds up; a steady
run costs next to nothing), every shot with power by how hard it was, and the label of each clip: low 4, medium 10, high 15. What he can
take goes by stamina. Between points it comes back up to a ceiling; that ceiling sinks when points end worn out again and again.

## What the computer goes by

One style of four (`rules/computer.h`). For every ball each of his plays says how well it suits, that is added to how much the style likes
it, and one is drawn. They look at both places, the outlook (how far, how fast, how long until the ball), how hard the other one gets to his
shot, vigor, the score, and dice.

## Everything a player carries

`game/play/state.h` is the whole list, one record in named groups. A rule is handed that record for both players, and besides it the
computer's own numbers, the talents, the labels of the clip that swings, the ball's place, and the hits of the rally (`Among` in `rules/rules.h`).
