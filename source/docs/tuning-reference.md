# Native engine settings

The engine loads these 150 keys from [data/tuning.txt](../../data/tuning.txt). Edit [source/packs/tuning.txt](../packs/tuning.txt) and [rebuild](../../README.md#rebuild) to keep changes across builds.

Both modes use the movement and contact system. [Original](what-decides.md) uses the native shot rules. For **New**, use the [New settings table](new-mode.md) for shot timing, charge and matchup adjustments. For example, the stationary fill time in New is `all full`.

## Native tuning index

Distances generally use centimeters, speeds use m/s and times use ticks at 60 Hz. Values follow the order in the file. Curves interpolate between adjacent points. Repeated “at” entries describe slices of a surface. Build-dependent values run from the smallest player to the tallest.

**Getting to the ball — where a player can stand to hit it**

| Key | Default or curve | Function |
| --- | --- | --- |
| `beside-forehand` | 94 97 100 103 106 | by build — how far beside the ball the body is for a forehand |
| `beside-backhand` | -79 -82 -85 -88 -91 | the same for a backhand |
| `beside-smash-forehand` | 46 48 50 52 54 | the same for a smash |
| `beside-smash-backhand` | -46 -48 -50 -52 -54 | the same for a smash on the backhand side |
| `court-played-on` | 1650 0 750 | how far out a ball is still gone for — from the net, up, from the middle |
| `lowest-ball` | 200 220 | a ball up to this height is met low, then the same for a volley |
| `smash-from` | 260 230 | height from which a ball can be smashed, at the net |
| `smash-to` | 280 280 | height up to which it can, at the net |
| `volley-within` | 750 | this near to the net a ball out of the air is a volley |
| `half-volley` | -1000 0, -800 0, -500 10, 500 10, 800 0, 1000 0 | ticks since the bounce that still count as a volley, by where along the court the ball is |
| `too-far-round` | 150 | nobody runs round a ball that is further than this on the wrong side |

**Getting to the ball — how fast a player would have to be**

| Key | Default or curve | Function |
| --- | --- | --- |
| `volley-reach` | 100 250 | how far ahead, and to the side, a volley is reached without a step |
| `there-within` | 10 | this near to the place is there |
| `there-within-hurried` | 30 | the same in a hurry |
| `ready-before` | 10 | ticks a player wants to stand there before the ball comes |
| `ready-before-hurried` | 15 | the same in a hurry |
| `ready-before-volley` | 0 | the same for a volley |
| `turning-costs` | at 0.3: 0 10, 1 10 · at 2: 0 0, 3.14 15 · at 5: 0 0, 3.14 20 | ticks lost by turning — at this speed, by the angle in radians |
| `ball-line-costs` | 0 10, 150 5, 300 0 | ticks lost, by the distance from the ball's line |

**Getting to the ball — which place is chosen**

| Key | Default or curve | Function |
| --- | --- | --- |
| `run-round` | 3 -1 round | three ways to use a place — the speed that may be needed, the same for a volley (-1 — no volleys), and what this way is for |
| `run-steps` | 3 4.25 volleys | in steps |
| `run-jog` | 6 4.75 volleys | at a jog |
| `run-rush` | 10 7 volleys | in a rush |
| `run-smash` | 3 4 round volleys smash only-forehand | to a smash |
| `run-smash-backhand` | 2.5 3.5 round volleys smash only-backhand | to a smash on the backhand side |
| `side-by-way` | no | forehand or backhand goes by which is nearer |
| `side-by-worth` | yes | and by how good the shot will be |
| `side-worth` | 0 -1, 2.5 -1, 2.5 0, 3 1, 5 4, 10 9 | how much slower the other side has to be before it is taken |
| `stick-forward` | -2.5 0, -1.05 0, -1.05 1, 1.05 1, 1.05 0, 2.5 0 | 0 to 1, how well a place fits the stick when it points to the net — by the angle, in radians |
| `stick-back` | -2.5 1, -2.09 1, -2.09 0, 2.09 0, 2.09 1, 2.5 1 | the same when it points away from the net |
| `stick-there` | 0 1, 25 1, 100 0 | the same by how far the place is from the way the stick points |
| `stick-counts` | -0.6 1, -0.4 0.8, -0.2 0.1, 0 0, 0.2 0.1, 0.4 0.8, 0.6 1 | how much the stick counts at all, by the angle, in radians |
| `as-good` | 0 3.5, 3 1.5, 5 0.2, 8 0.1 | for a person — a place that needs only so much more speed than the best is as good, by the speed the best one needs |
| `choosy` | yes | whether that holds |
| `far-ball` | 200 | when places are weighed — further off than this is far |
| `stick-angle` | at -1100: -100 1, 0 0.8, 100 0.6, 300 0.4 · at -700: -100 2.1, 0 1.6, 100 0.95, 300 0.6 | radians the stick may be off and still mean the ball — at this place along the court |
| `ball-beside-return` | 300 | a return — a ball that passes this near is played without a run |
| `ball-beside-net` | 200 | the same at the net |
| `ball-beside` | 250 | the same anywhere else |
| `ball-soon-return` | 65 | and how soon |
| `ball-soon-net` | 35 | the same at the net |
| `ball-soon` | 50 | the same anywhere else |
| `means-by-distance` | at 50: 0 45, 90 45, 180 45 · at 200: 0 30, 90 30, 180 30 · at 400: 0 30, 90 30, 180 30 | degrees the stick may be off and still mean the ball — at this distance, by the angle |
| `means-by-side` | at 0: 0 15, 500 15 · at 500: 0 15, 200 30 | degrees more, by where the ball ends |
| `sure-after` | 10 | this long after setting off the shot to come counts as good |

**Getting to the ball — setting off and stopping**

| Key | Default or curve | Function |
| --- | --- | --- |
| `stop-round` | 50 100 120 | when a player running round the ball is close enough to stop |
| `stop-steps` | 80 150 300 | the same in steps |
| `stop-fast` | 50 200 200 | the same running |
| `stop-smash` | 35 250 250 | the same for a smash |
| `wait-to-go` | 80 150 300 | a player with time to spare waits before setting off |
| `wait-to-go-late` | 80 200 300 | the same after pressing late for the last swing |
| `keep-going` | 80 350 300 | one already moving goes on |
| `keep-going-late` | 80 400 300 | the same after pressing late |
| `wait-by-speed` | yes | whether waiting goes by the speed needed |
| `wait-slower-than` | 1 1.5 | the speed needed under which a player waits, the same after pressing late |
| `last-steps` | 300 | nearer than this the last steps begin |

**Getting to the ball — pace**

| Key | Default or curve | Function |
| --- | --- | --- |
| `pace-fast` | at 400: 0 1, 35 1, 35 0, 100 0 · at 600: 0 1, 56 1, 56 0, 121 0 · at 800: 0 1, 102 1, 102 0, 142 0 · at 1000: 0 1, 139 1, 139 0, 200 0 · at 1200: 0 1, 175 1, 175 0, 200 0 · at 1400: 0 1, 184 1, 184 0, 204 0 · at 1500: 0 1, 201 1, 201 0, 221 0 | 1 — run fast. At this distance, by the ticks left |
| `pace-fast-from` | 400 | from this distance on |
| `pace-jogging` | at 400: 0 1, 100 1, 100 0, 120 0 · at 500: 0 1, 118 1, 118 0, 138 0 · at 600: 0 1, 124 1, 124 0, 144 0 · at 800: 0 1, 156 1, 156 0, 186 0 · at 1000: 0 1, 188 1, 188 0, 208 0 · at 1200: 0 1, 219 1, 219 0, 239 0 · at 1400: 0 1, 255 1, 255 0, 265 0 · at 1600: 0 1, 285 1, 285 0, 305 0 | 1 — jog |
| `pace-jogging-from` | 2000 | from this distance on |
| `pace-slow` | at 200: 0 1, 71 1, 71 0, 81 0 · at 300: 0 1, 91 1, 91 0, 111 0 · at 400: 0 1, 110 1, 110 0, 120 0 · at 500: 0 1, 128 1, 128 0, 138 0 · at 600: 0 1, 144 1, 144 0, 154 0 · at 800: 0 1, 176 1, 176 0, 186 0 · at 1000: 0 1, 208 1, 208 0, 218 0 · at 1200: 0 1, 239 1, 239 0, 249 0 · at 1400: 0 1, 275 1, 275 0, 285 0 · at 1600: 0 1, 308 1, 308 0, 318 0 | 1 — go in steps |
| `pace-slow-from` | 175 | from this distance on |
| `breath-to-run-fast` | -1 | a player with less breath than this cannot run fast, -1 — everybody always can |
| `pace-last-steps` | at 200: 75 1, 140 0 · at 400: 115 1, 205 0 · at 600: 150 1, 290 0 · at 800: 180 1, 365 0 · at 1000: 215 1, 440 0 | how fast the legs go in the last steps — at this distance, by the ticks left |
| `pace-jog` | at 200: 61 1, 101 0 · at 400: 81 1, 121 0 · at 600: 104 1, 144 0 · at 800: 136 1, 176 0 · at 1000: 166 1, 208 0 · at 1200: 199 1, 239 0 · at 1400: 235 1, 275 0 · at 1600: 268 1, 308 0 | the same at a jog |
| `pace-run` | at 200: 61 1, 101 0.5 · at 400: 81 1, 121 0.5 · at 600: 104 1, 144 0.5 · at 800: 136 1, 176 0.5 · at 1000: 166 1, 208 0.5 · at 1200: 199 1, 239 0.5 · at 1400: 235 1, 275 0.5 · at 1600: 268 1, 308 0.5 | the same running |
| `near-ticks` | 60 | a ball that comes sooner than this counts as near |
| `early-ticks` | 20 | with more ticks than this left a player is early, with 20 fewer late |
| `late-ticks` | 40 | with fewer ticks than this left there is no time to change one's mind |

**Getting to the ball — the last step, fitted to the ball**

| Key | Default or curve | Function |
| --- | --- | --- |
| `chase-step-latest` | 15 | steps after a ball that is out of reach — ticks at the latest |
| `chase-step-earliest` | -5 | and at the earliest |
| `chase-step-off` | 60 80 | how far off they may end — ahead, to the side |
| `swing-step-from-bounce` | 100 | a last step that ends in the swing — the ball is at least this far from its bounce |
| `swing-step-height` | 50 200 | and this high — from, to |
| `swing-step-latest` | 0 0 | ticks at the latest, in a hurry |
| `swing-step-earliest` | 20 30 | ticks at the earliest, in a hurry |
| `swing-step-off` | 60 60 | how far off it may end — ahead, to the side |

**Waiting for the other one's shot**

| Key | Default or curve | Function |
| --- | --- | --- |
| `to-net-from` | -1100 -700 -400 400 | from inside this box pushing towards the net is enough to go there — along the court from, to, across it from, to |
| `wait-place-within` | 175 | this near to the waiting place is there |
| `points-to-net` | 40 | degrees off the net that still count as pushing towards it |
| `at-net-within` | 500 | no further from the net than this is at the net |
| `between-calls` | 5 | ticks before something else is asked of the legs |
| `too-late-to-go` | 20 | the ball is hit so soon that nobody sets off any more |
| `split-box` | -900 -400 -150 150 | where a player stops to be ready for the other one's shot — along from, to, across from, to |
| `split-heading` | 90 | degrees off the way to the net at which he still does |
| `split-speed` | 1 | how fast he may be going |
| `split-way` | 30 | how far he may still have to go |
| `split-from` | 15 | ticks before the shot at the latest |
| `split-to` | 45 | and at the earliest |
| `cut-volley` | 0.15 | a player who pushes runs out of a volley sooner — this much of the time between the hit and the moment the recording lets the feet go is left out, not at full stretch |
| `after-serve-ticks` | 40 | so long after a shot nobody goes further out than |
| `after-serve-most` | 100 | this |
| `breath-back` | 0.05 | breath that comes back each tick |
| `net-zone` | -600 0 -800 800 | at the net — along from, to, across from, to |
| `baseline-zone` | -700 0 -900 900 | at the baseline |

**Swinging — timing and charge**

| Key | Default or curve | Function |
| --- | --- | --- |
| `timing-least` | -1 | a swing starts by itself when it would be timed better than this |
| `timing-calm` | 10 1, 12 0.5, 15 0.25, 20 0, 25 -0.25, 30 -0.5, 40 -1 | 1 is far too early, 0 just right, -1 far too late — by the ticks to the ball |
| `timing-eager` | 10 1, 12 0.5, 15 0.25, 20 0, 25 -0.25, 30 -0.5, 40 -1 | the same for a player who is eager, in between, a mixture |
| `timing-ahead` | 50 | the ball is met this far before the body |
| `timing-volley-calm` | 10 1, 12 0.6, 15 0.3, 20 0, 25 -0.3, 30 -0.6, 40 -1 | the three for a volley |
| `timing-volley-eager` | 10 1, 12 0.6, 15 0.3, 20 0, 25 -0.3, 30 -0.6, 40 -1 | — |
| `timing-volley-ahead` | 50 | — |
| `charge` | 0 0, 1.25 1 | the power, 0 to 1, by the seconds a button is held |
| `charge-talent` | 0 0, 1.25 1 | the same for a player who charges quickly |

**Swinging — when a swing may start**

| Key | Default or curve | Function |
| --- | --- | --- |
| `press-within` | 5 10 15 | a new swing may start with so many ticks left — any swing, one while another runs, one in a hurry |
| `press-close` | 8 20 20 | and with fewer than this the ball is close |
| `computer-within` | 18 | the computer lets go of the button within so many ticks |
| `press-ahead` | 12 | a press so many ticks before the ball still hits it |
| `far-run` | 3.5 | a run faster than this is far |
| `very-far-run` | 4.5 | and this very far |
| `timing-perfect-to` | 0.1 | timing past which a swing no longer counts as perfect |
| `in-time` | -0.3 0.1 | timing that counts as in time — from, to |
| `swing-gone-by` | 0 200, 300 50 | how far a ball may have gone by and still be hit |
| `gives-up-standing` | 600 | a person who has not pushed the stick for so long lets the ball go |
| `gives-up-running` | 40 | Run ticks before testing the remaining intercept |
| `gives-up-speed` | 10 | Maximum required speed in m/s after the run threshold |
| `computer-answers-in` | 60 | ticks added to the time the computer has for holding a button |
| `stick-remembered` | 20 | how far back the stick counts |

**Hitting — the stick, the net and the lines**

| Key | Default or curve | Function |
| --- | --- | --- |
| `stick-rest` | 0.2 | a stick pushed less than this is held still |
| `stick-up` | 0 60 | up — the way it points, and how wide that is |
| `stick-low` | 90 110 | low — the same |
| `stick-high` | 270 110 | high |
| `stick-down` | 180 60 | down |
| `net-across` | -600 97, -500 95, -400 93.6, -300 91, -200 89.2, -100 87.8, 0 86.5, 100 87.8, 200 89.2, 300 91, 400 93.6, 500 95, 600 97 | the height of the net, across the court |
| `past-net` | 100 | the height over the net is measured this far behind it |
| `net-height` | 80 | a shot into the net gets there at this height |
| `out-near` | 50 100 | a shot that just misses lands this far past the lines, past the net |
| `out-far` | 100 200 | what is added for one that misses badly |
| `server-passed-cone` | 30 | a server on the way to the net can be passed — how far off the straight way he runs |
| `server-passed-speed` | 2.5 | and how fast at least |
| `by-height-man` | at 0: 0 0.1, 50 0, 95 0, 135 0, 235 -0.3 · at 1: 0 0.05, 52 0, 98 0, 140 0, 240 -0.2 · at 2: 0 0, 54 0, 102 0, 145 0, 245 0 · at 3: 0 -0.1, 57 0, 106 0, 151 0, 251 0 · at 4: 0 -0.2, 59 0, 111 0, 158 0, 258 0 | a curve for each build — how the height of the ball goes into the quality of a shot |
| `by-height-woman` | at 0: 0 0.1, 47 0, 86 0, 130 0, 230 -0.3 · at 1: 0 0.05, 49 0, 91 0, 136 0, 236 -0.2 · at 2: 0 0, 51 0, 94 0, 142 0, 242 0 · at 3: 0 -0.1, 52 0, 98 0, 146 0, 190 0 · at 4: 0 -0.2, 54 0, 101 0, 152 0, 252 0 | the same for a woman |

**Serving**

| Key | Default or curve | Function |
| --- | --- | --- |
| `serve-timing` | Default: 10 1, 12 0.5, 15 0.2, 20 0, 25 -0.2, 30 -0.4, 40 -1 · Swing_Serve_Style02: 12 1, 14 0.5, 16 0.2, 21 0, 26 -0.2, 31 -0.4, 41 -1 · Swing_ServeAndVolley_Deuce_Style02: 12 1, 14 0.5, 16 0.2, 21 0, 26 -0.2, 31 -0.4, 41 -1 · Swing_ServeAndVolley_Ad_Style02: 12 1, 14 0.5, 16 0.2, 21 0, 26 -0.2, 31 -0.4, 41 -1 · Swing_Serve_Djokovic: 12 1, 14 0.5, 16 0.2, 21 0, 26 -0.2, 31 -0.4, 41 -1 · Swing_Serve_Jankovic: 13 1, 15 0.5, 18 0.2, 23 0, 28 -0.2, 31 -0.4, 41 -1 · Swing_Serve_Ivanovic_OLD: 22 1, 24 0.5, 27 0.2, 32 0, 37 -0.2, 42 -0.4, 52 -1 · Swing_Serve_Safina: 21 1, 23 0.5, 25 0.2, 30 0, 35 -0.2, 40 -0.4, 50 -1 · Swing_Serve_Default: 22 1, 24 0.5, 26 0.2, 31 0, 36 -0.2, 41 -0.4, 51 -1 · Swing_Serve_Roddick: 12 1, 12 0.5, 14 0.2, 19 0, 24 -0.2, 29 -0.4, 39 -1 · Swing_ServeAndVolley_Deuce_Roddick: 12 1, 12 0.5, 14 0.2, 19 0, 24 -0.2, 29 -0.4, 39 -1 · Swing_ServeAndVolley_Ad_Roddick: 12 1, 12 0.5, 14 0.2, 19 0, 24 -0.2, 29 -0.4, 39 -1 · Swing_Serve_Nadal: 12 1, 12 0.5, 14 0.2, 19 0, 24 -0.2, 29 -0.4, 39 -1 · Swing_ServeAndVolley_Deuce_Nadal: 12 1, 12 0.5, 14 0.2, 19 0, 24 -0.2, 29 -0.4, 39 -1 · Swing_ServeAndVolley_Ad_Nadal: 12 1, 12 0.5, 14 0.2, 19 0, 24 -0.2, 29 -0.4, 39 -1 | for each kind of serve — how well it is timed, by ticks since the button was let go |
| `serve-wait-first` | 30 | ticks before a serve can begin |
| `computer-serve-moves` | 0 | chance that the computer serves from another place along the line |
| `computer-serve-from` | 100 300 | that place — least, most from the middle |

**A point — small times and lengths**

| Key | Default or curve | Function |
| --- | --- | --- |
| `beside-middle` | 300 | further out than this a player is beside the court |
| `court-most` | 1900 900 | nobody goes further than this — from the net, from the middle |
| `last-moment` | 12 | with fewer ticks than this left a serve is hit as it is |
| `leaves-line-before` | 20 | ticks before the serve is hit at which the returner may leave his place |
| `gives-up-far-ball` | 30 | a ball that will land far out is given up so many ticks before it does |

**After a point — how often a player shows it a little, somewhat, a lot**

| Key | Default or curve | Function |
| --- | --- | --- |
| `calm-high` | 0 0.7 0.3 | a calm one, in high spirits |
| `calm-medium` | 0.5 0.5 0 | in between |
| `calm-low` | 1 0 0 | in low ones |
| `usual-high` | 0 0.3 0.7 | one like most |
| `usual-medium` | 0.2 0.8 0 | — |
| `usual-low` | 1 0 0 | — |
| `fiery-high` | 0 0 1 | a fiery one |
| `fiery-medium` | 0 1 0 | — |
| `fiery-low` | 1 0 0 | — |
