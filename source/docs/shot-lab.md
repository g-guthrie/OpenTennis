# The new game: its levers and its tuning factory

"New" under "Game" in the pause menu: a game made of nothing but numbers, 652 levers, all of them on the screen while the match goes on (the Shot
Lab). The original game is not touched by any of it. `tools/match/same.sh` plays both: 1,800 points of the original and 400 of this one, bit by
bit the same. After it was tuned anew: `same.sh note`.

## What every shot is for

| shot | what it is | lives on | beaten by |
|---|---|---|---|
| Finesse flat | early and quick, takes the other one's speed along | power flat: it sends the speed back | power slice, finesse slice |
| Finesse topspin | safe and angled, lifts low balls | both slices | power topspin, power flat |
| Finesse slice | the floating recovery shot: 170 cm over the net, slow, deep, easy on the run. It buys time | whoever would rather end the point: it comes back once more | power flat and topspin, by one who stands well |
| Power flat | lowest over the net, fastest: ends points | balls that sit up, slow topspin | finesse flat |
| Power topspin | high over the net, heavy, kicks out of the comfortable height | finesse topspin, finesse flat | power slice |
| Power slice | low and skidding, takes the ball away from the feet of a big swing | power topspin, flat shots | finesse topspin |

Tapping is finesse, holding is power, and power has to be earned by standing still in time.

## What makes a choice matter

* **How it fails.** Bad timing takes from the speed and the spin that come off the racket and turns the way it leaves it a little up or down. Whether the
  ball then lands long, short or in the net follows from its flight. So a shot that is meant to pass low over the net is a dangerous one.
* **Gifts.** A badly timed ball is an easy one for the other player (`gifts`), whatever it was.
* **What comes decides the window.** For each of the six shots there is how many frames each answer has for a perfect hit (`meets-...`), how precise and how
  strong it is. A serve, a lob, a drop shot and a volley have their own number (`answered`).
* **The body.** Height, reach, running and falling back take from each shot what suits it: a power flat hates low balls, a two-handed topspin hates reaching.

## The computer

`play/lab_mind.c`. It tries all six shots to nine places in its head, with the very numbers they fly by, then looks at the best six again: on time, a little
early, a little late, and with and without going to the net. For each it sees twenty things (does the other one get there, how much time has he, is it to his
backhand, is it short and in the middle, does it leave me out of position ...). What each is worth was learnt, not guessed: `factory/learn.py`.
Because it goes by the lab's own numbers it plays accordingly when one is changed. It is off the ideal moment by 2 frames most often (`computer-timing`),
where a person is off by 4 or 5.

## The factory (`tools/match/factory`)

| | |
|---|---|
| `build.sh` | builds `bench.c`: points between two hands, without a picture, about 30 a second |
| `inspection.py` | thousands of points held against what the game promises: every shot has a clear enemy and a clear victim; perfect timing does not miss and bad timing does; none of 50 habits (each shot, each to five places, followed to the net, lobs, drop shots) beats one who chooses; also on clay, tired, with unsure and with very sure hands; the computer beats them all |
| `learn.py` | teaches the thinking player: the bench stops at a ball, copies the match, plays another shot in every copy and on to the end of the point. Only the shot differs, so only the shot can explain who won |
| `levers.py` | is every lever connected? Each is moved to both ends, and some points must go another way |
| `desk.py` | points played by hand, by turns, many boards at a time. One sees what a player sees, chooses, and only then the dice say how early or late he lets go |
| `tune.py` | a sheet of settings to try, and `--keep` to make them the usual ones |
| `round.sh` | a sheet: read, learnt, inspected |

After any change of the usual numbers: `round.sh`, then some points at the desk. The inspection says that something is wrong, the desk says why.

## Where it stood on 2026-12-26

`inspection.py --points 200`, of all points won if one plays nothing but the shot on the left and the other nothing but the one above:

| | tf | tt | ts | hf | ht | hs | all |
|---|---|---|---|---|---|---|---|
| finesse flat | | 39 | 36 | 72 | 42 | 30 | 44 |
| finesse topspin | 61 | | 60 | 38 | 30 | 90 | 56 |
| finesse slice | 64 | 40 | | 32 | 49 | 60 | 49 |
| power flat | 28 | 62 | 68 | | 61 | 41 | 52 |
| power topspin | 58 | 70 | 51 | 39 | | 34 | 51 |
| power slice | 70 | 10 | 40 | 59 | 66 | | 49 |

One who chooses, with a person's hands, wins 53 to 85 in a hundred against each of 50 habits (the sampling error is about 4). The computer wins 73 to 100
against everybody, 75 against the one who chooses. At the desk: 10 points to 0 against heavy topspin and power flat habits, 2 to 5 against the computer.

Not yet as it should be: somebody who hits drop shots all the time still wins 47 in a hundred against one who chooses, always power topspin to the open side
45; and all of it is for players of about the same rating as the first two of `players.txt`.

## No rating for power (2026-12-26)

A shot is as fast as the stroke is good: the forehand's rating, or the backhand's. Serve, return, volley and smash, which the original's rules make partly
of the power rating, go by their own rating here (`skill_of_stroke` in `play/lab_play.c`). The slowest, the usual and the best player hit as fast as before. Not as it should be: the best power flat, fully charged, comes to 180 km/h (`bench PACKS tables`), where 163 was meant. Played before and
after on the same 800 points each, one who chooses wins 56 to 74 in a hundred against six habits, 58 to 72 before. The original keeps the rating.
