# New mode settings

Choose **Pause → Game → New**, then open **Levers**. These 652 fields apply to New on desktop and mobile. The defaults come from [lab_words.c](../game/play/lab_words.c). Saved settings may differ.

The heading gives the scope and the first column gives the field. For example, `all full` sets the number of ticks a stationary player needs for full charge. In a matchup, the heading gives your reply and the field names the incoming shot.

- **Finesse** — [flat](#tap-flat), [topspin](#tap-topspin), [slice](#tap-slice)
- **Power** — [flat](#held-flat), [topspin](#held-topspin), [slice](#held-slice)
- **Shared within New** — [all](#all)
- **Other shots** — [serve](#serve), [second serve](#second-serve), [return](#return), [volley](#volley), [lob](#lob), [drop](#drop), [smash](#smash)

[New gameplay and testing](shot-lab.md) · [Native engine settings](tuning-reference.md)

## tap-flat

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Speed and Flight | Speed | km/h | 60 | 180 | 1 | 104 |
| `most-speed` | Speed and Flight | Never Faster Than | km/h | 80 | 250 | 5 | 185 |
| `speed-gains` | Speed and Flight | Extra Strength Into Speed | % | 0 | 300 | 10 | 80 |
| `clearance` | Speed and Flight | Over the Net | cm | 5 | 300 | 5 | 128 |
| `short-clearance` | Speed and Flight | Over the Net, Aimed Short | cm | 5 | 300 | 5 | 55 |
| `spread-clearance` | Speed and Flight | Height Over the Net Varies | cm | 0 | 60 | 0.5 | 5 |
| `follows` | Speed and Flight | What Follows From the Rest | — | 0 | 2 | 1 | 0 |
| `borrows` | Speed and Flight | Takes of Their Speed | % | 0 | 80 | 1 | 41 |
| `spin` | Spin and Bounce | Topspin (Below 0: Slice) | rpm | -5500 | 5500 | 50 | 1200 |
| `spin-gains` | Spin and Bounce | Extra Strength Into Spin | % | 0 | 600 | 10 | 50 |
| `sidespin` | Spin and Bounce | Sidespin, Bending Outward | rpm | -3000 | 3000 | 50 | 0 |
| `side-kick` | Spin and Bounce | Kicks Aside Off the Bounce | % | 0 | 300 | 10 | 100 |
| `bounce` | Spin and Bounce | Bounce Height | % | 50 | 150 | 1 | 100 |
| `skid` | Spin and Bounce | Speed Off the Bounce | % | 70 | 130 | 1 | 100 |
| `spin-kept` | Spin and Bounce | Spin Kept After the Bounce | % | 0 | 200 | 5 | 100 |
| `deep-depth` | Where It Comes Down | Aimed Deep: Depth | cm | 700 | 1185 | 5 | 1100 |
| `deep-side` | Where It Comes Down | Aimed Deep: Side | cm | 0 | 405 | 5 | 360 |
| `middle-depth` | Where It Comes Down | Aimed Sideways: Depth | cm | 400 | 1185 | 5 | 930 |
| `middle-side` | Where It Comes Down | Aimed Sideways: Side | cm | 0 | 405 | 5 | 370 |
| `short-depth` | Where It Comes Down | Aimed Short: Depth | cm | 250 | 1000 | 5 | 485 |
| `short-side` | Where It Comes Down | Aimed Short: Side | cm | 0 | 405 | 5 | 345 |
| `free-depth` | Where It Comes Down | No Direction Pressed: Depth | cm | 400 | 1185 | 5 | 1030 |
| `wide-short` | Where It Comes Down | Deep and Wide: Shorter By | cm | 0 | 400 | 10 | 0 |
| `spread-depth` | How Tightly It Clusters | Spread in Depth | cm | 0 | 250 | 5 | 12 |
| `spread-side` | How Tightly It Clusters | Spread to the Sides | cm | 0 | 200 | 5 | 20 |
| `short-spread` | How Tightly It Clusters | Spread When Aimed Short | % | 30 | 250 | 5 | 110 |
| `slow-spread` | How Tightly It Clusters | Spread Off a Slow Ball | x | 1 | 4 | 0.1 | 2.4 |
| `cross-spread` | How Tightly It Clusters | Across the Court: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `line-spread` | How Tightly It Clusters | Down the Line: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `change-spread` | How Tightly It Clusters | Sent Another Way Than It Came: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `own-frames` | Timing | Perfect Frames, More or Fewer | — | -4 | 8 | 0.5 | 0 |
| `loses-low` | Contact | Loses at 25 cm | % | 0 | 60 | 1 | 8 |
| `loses-high` | Contact | Loses at 2 m | % | 0 | 60 | 1 | 36 |
| `loses-stretched` | Contact | Loses at Full Stretch | % | 0 | 60 | 1 | 16 |
| `hard-spin` | Contact | Bad Height: Loses Spin | % | 0 | 100 | 5 | 0 |
| `least-strength` | Contact | Never Weaker Than | % | 0 | 100 | 5 | 0 |
| `mistimed-spread` | How It Fails | Badly Timed: Spread | x | 1 | 8 | 0.1 | 4 |
| `mistimed-strength` | How It Fails | Badly Timed: Loses | % | 0 | 60 | 1 | 24 |
| `mistimed-spin` | How It Fails | Badly Timed: Loses Spin | % | 0 | 100 | 5 | 0 |
| `mistimed-short` | How It Fails | Badly Timed: Shorter By | cm | -200 | 500 | 10 | 0 |
| `mistimed-middle` | How It Fails | Badly Timed: To the Middle | % | 0 | 100 | 5 | 25 |
| `mistimed-wide` | How It Fails | Badly Timed: Wider By | cm | 0 | 300 | 10 | 0 |
| `mistimed-high` | How It Fails | Badly Timed: Floats Higher By | cm | 0 | 300 | 2 | 0 |
| `early-long` | How It Fails | Too Early: Higher Over the Net | cm | 0 | 300 | 2 | 60 |
| `late-low` | How It Fails | Too Late: Lower Over the Net | cm | 0 | 150 | 2 | 44 |
| `frames-it` | How It Fails | Worst Timing: Hits the Frame | % | 0 | 100 | 5 | 0 |
| `run-short` | How It Fails | On the Run or Stretched: Shorter By | cm | 0 | 600 | 10 | 200 |
| `run-middle` | How It Fails | On the Run or Stretched: To the Middle | % | 0 | 100 | 5 | 40 |
| `recovers` | Feet and Breath After It | Feet Free Sooner After It | % | 0 | 60 | 5 | 0 |
| `meets-tap-flat` | Frames for Perfect, With This Shot Against | Perfect Against tap-flat | frames | 1 | 19 | 1 | 5 |
| `meets-tap-topspin` | Frames for Perfect, With This Shot Against | Perfect Against tap-topspin | frames | 1 | 19 | 1 | 5 |
| `meets-tap-slice` | Frames for Perfect, With This Shot Against | Perfect Against tap-slice | frames | 1 | 19 | 1 | 4 |
| `meets-held-flat` | Frames for Perfect, With This Shot Against | Perfect Against held-flat | frames | 1 | 19 | 1 | 11 |
| `meets-held-topspin` | Frames for Perfect, With This Shot Against | Perfect Against held-topspin | frames | 1 | 19 | 1 | 4 |
| `meets-held-slice` | Frames for Perfect, With This Shot Against | Perfect Against held-slice | frames | 1 | 19 | 1 | 4 |
| `against-tap-flat` | Precision, With This Shot Against | Precision Against tap-flat | % | 50 | 250 | 5 | 95 |
| `against-tap-topspin` | Precision, With This Shot Against | Precision Against tap-topspin | % | 50 | 250 | 5 | 90 |
| `against-tap-slice` | Precision, With This Shot Against | Precision Against tap-slice | % | 50 | 250 | 5 | 90 |
| `against-held-flat` | Precision, With This Shot Against | Precision Against held-flat | % | 50 | 250 | 5 | 125 |
| `against-held-topspin` | Precision, With This Shot Against | Precision Against held-topspin | % | 50 | 250 | 5 | 85 |
| `against-held-slice` | Precision, With This Shot Against | Precision Against held-slice | % | 50 | 250 | 5 | 85 |
| `strength-tap-flat` | Strength, With This Shot Against | Strength Against tap-flat | % | 50 | 150 | 1 | 100 |
| `strength-tap-topspin` | Strength, With This Shot Against | Strength Against tap-topspin | % | 50 | 150 | 1 | 95 |
| `strength-tap-slice` | Strength, With This Shot Against | Strength Against tap-slice | % | 50 | 150 | 1 | 100 |
| `strength-held-flat` | Strength, With This Shot Against | Strength Against held-flat | % | 50 | 150 | 1 | 118 |
| `strength-held-topspin` | Strength, With This Shot Against | Strength Against held-topspin | % | 50 | 150 | 1 | 95 |
| `strength-held-slice` | Strength, With This Shot Against | Strength Against held-slice | % | 50 | 150 | 1 | 100 |
| `calm-tap-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-flat | % | 0 | 100 | 5 | 0 |
| `calm-tap-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-topspin | % | 0 | 100 | 5 | 0 |
| `calm-tap-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-slice | % | 0 | 100 | 5 | 0 |
| `calm-held-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against held-flat | % | 0 | 100 | 5 | 0 |
| `calm-held-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against held-topspin | % | 0 | 100 | 5 | 0 |
| `calm-held-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against held-slice | % | 0 | 100 | 5 | 0 |
| `takes-tap-flat` | Takes More of Their Speed, With This Shot Against | Takes Against tap-flat | % | 0 | 60 | 1 | 0 |
| `takes-tap-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against tap-topspin | % | 0 | 60 | 1 | 0 |
| `takes-tap-slice` | Takes More of Their Speed, With This Shot Against | Takes Against tap-slice | % | 0 | 60 | 1 | 0 |
| `takes-held-flat` | Takes More of Their Speed, With This Shot Against | Takes Against held-flat | % | 0 | 60 | 1 | 0 |
| `takes-held-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against held-topspin | % | 0 | 60 | 1 | 0 |
| `takes-held-slice` | Takes More of Their Speed, With This Shot Against | Takes Against held-slice | % | 0 | 60 | 1 | 0 |

## tap-topspin

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Speed and Flight | Speed | km/h | 60 | 180 | 1 | 104 |
| `most-speed` | Speed and Flight | Never Faster Than | km/h | 80 | 250 | 5 | 185 |
| `speed-gains` | Speed and Flight | Extra Strength Into Speed | % | 0 | 300 | 10 | 50 |
| `clearance` | Speed and Flight | Over the Net | cm | 5 | 300 | 5 | 150 |
| `short-clearance` | Speed and Flight | Over the Net, Aimed Short | cm | 5 | 300 | 5 | 90 |
| `spread-clearance` | Speed and Flight | Height Over the Net Varies | cm | 0 | 60 | 0.5 | 8 |
| `follows` | Speed and Flight | What Follows From the Rest | — | 0 | 2 | 1 | 0 |
| `borrows` | Speed and Flight | Takes of Their Speed | % | 0 | 80 | 1 | 0 |
| `spin` | Spin and Bounce | Topspin (Below 0: Slice) | rpm | -5500 | 5500 | 50 | 2700 |
| `spin-gains` | Spin and Bounce | Extra Strength Into Spin | % | 0 | 600 | 10 | 400 |
| `sidespin` | Spin and Bounce | Sidespin, Bending Outward | rpm | -3000 | 3000 | 50 | 0 |
| `side-kick` | Spin and Bounce | Kicks Aside Off the Bounce | % | 0 | 300 | 10 | 100 |
| `bounce` | Spin and Bounce | Bounce Height | % | 50 | 150 | 1 | 100 |
| `skid` | Spin and Bounce | Speed Off the Bounce | % | 70 | 130 | 1 | 100 |
| `spin-kept` | Spin and Bounce | Spin Kept After the Bounce | % | 0 | 200 | 5 | 100 |
| `deep-depth` | Where It Comes Down | Aimed Deep: Depth | cm | 700 | 1185 | 5 | 1035 |
| `deep-side` | Where It Comes Down | Aimed Deep: Side | cm | 0 | 405 | 5 | 356 |
| `middle-depth` | Where It Comes Down | Aimed Sideways: Depth | cm | 400 | 1185 | 5 | 800 |
| `middle-side` | Where It Comes Down | Aimed Sideways: Side | cm | 0 | 405 | 5 | 370 |
| `short-depth` | Where It Comes Down | Aimed Short: Depth | cm | 250 | 1000 | 5 | 400 |
| `short-side` | Where It Comes Down | Aimed Short: Side | cm | 0 | 405 | 5 | 375 |
| `free-depth` | Where It Comes Down | No Direction Pressed: Depth | cm | 400 | 1185 | 5 | 917 |
| `wide-short` | Where It Comes Down | Deep and Wide: Shorter By | cm | 0 | 400 | 10 | 0 |
| `spread-depth` | How Tightly It Clusters | Spread in Depth | cm | 0 | 250 | 5 | 25 |
| `spread-side` | How Tightly It Clusters | Spread to the Sides | cm | 0 | 200 | 5 | 30 |
| `short-spread` | How Tightly It Clusters | Spread When Aimed Short | % | 30 | 250 | 5 | 85 |
| `slow-spread` | How Tightly It Clusters | Spread Off a Slow Ball | x | 1 | 4 | 0.1 | 1 |
| `cross-spread` | How Tightly It Clusters | Across the Court: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `line-spread` | How Tightly It Clusters | Down the Line: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `change-spread` | How Tightly It Clusters | Sent Another Way Than It Came: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `own-frames` | Timing | Perfect Frames, More or Fewer | — | -4 | 8 | 0.5 | 0 |
| `loses-low` | Contact | Loses at 25 cm | % | 0 | 60 | 1 | 4 |
| `loses-high` | Contact | Loses at 2 m | % | 0 | 60 | 1 | 46 |
| `loses-stretched` | Contact | Loses at Full Stretch | % | 0 | 60 | 1 | 16 |
| `hard-spin` | Contact | Bad Height: Loses Spin | % | 0 | 100 | 5 | 0 |
| `least-strength` | Contact | Never Weaker Than | % | 0 | 100 | 5 | 0 |
| `mistimed-spread` | How It Fails | Badly Timed: Spread | x | 1 | 8 | 0.1 | 5.2 |
| `mistimed-strength` | How It Fails | Badly Timed: Loses | % | 0 | 60 | 1 | 10 |
| `mistimed-spin` | How It Fails | Badly Timed: Loses Spin | % | 0 | 100 | 5 | 30 |
| `mistimed-short` | How It Fails | Badly Timed: Shorter By | cm | -200 | 500 | 10 | 0 |
| `mistimed-middle` | How It Fails | Badly Timed: To the Middle | % | 0 | 100 | 5 | 50 |
| `mistimed-wide` | How It Fails | Badly Timed: Wider By | cm | 0 | 300 | 10 | 0 |
| `mistimed-high` | How It Fails | Badly Timed: Floats Higher By | cm | 0 | 300 | 2 | 0 |
| `early-long` | How It Fails | Too Early: Higher Over the Net | cm | 0 | 300 | 2 | 44 |
| `late-low` | How It Fails | Too Late: Lower Over the Net | cm | 0 | 150 | 2 | 16 |
| `frames-it` | How It Fails | Worst Timing: Hits the Frame | % | 0 | 100 | 5 | 0 |
| `run-short` | How It Fails | On the Run or Stretched: Shorter By | cm | 0 | 600 | 10 | 150 |
| `run-middle` | How It Fails | On the Run or Stretched: To the Middle | % | 0 | 100 | 5 | 30 |
| `recovers` | Feet and Breath After It | Feet Free Sooner After It | % | 0 | 60 | 5 | 0 |
| `meets-tap-flat` | Frames for Perfect, With This Shot Against | Perfect Against tap-flat | frames | 1 | 19 | 1 | 5 |
| `meets-tap-topspin` | Frames for Perfect, With This Shot Against | Perfect Against tap-topspin | frames | 1 | 19 | 1 | 5 |
| `meets-tap-slice` | Frames for Perfect, With This Shot Against | Perfect Against tap-slice | frames | 1 | 19 | 1 | 10 |
| `meets-held-flat` | Frames for Perfect, With This Shot Against | Perfect Against held-flat | frames | 1 | 19 | 1 | 3 |
| `meets-held-topspin` | Frames for Perfect, With This Shot Against | Perfect Against held-topspin | frames | 1 | 19 | 1 | 2 |
| `meets-held-slice` | Frames for Perfect, With This Shot Against | Perfect Against held-slice | frames | 1 | 19 | 1 | 8 |
| `against-tap-flat` | Precision, With This Shot Against | Precision Against tap-flat | % | 50 | 250 | 5 | 95 |
| `against-tap-topspin` | Precision, With This Shot Against | Precision Against tap-topspin | % | 50 | 250 | 5 | 95 |
| `against-tap-slice` | Precision, With This Shot Against | Precision Against tap-slice | % | 50 | 250 | 5 | 115 |
| `against-held-flat` | Precision, With This Shot Against | Precision Against held-flat | % | 50 | 250 | 5 | 95 |
| `against-held-topspin` | Precision, With This Shot Against | Precision Against held-topspin | % | 50 | 250 | 5 | 85 |
| `against-held-slice` | Precision, With This Shot Against | Precision Against held-slice | % | 50 | 250 | 5 | 112 |
| `strength-tap-flat` | Strength, With This Shot Against | Strength Against tap-flat | % | 50 | 150 | 1 | 100 |
| `strength-tap-topspin` | Strength, With This Shot Against | Strength Against tap-topspin | % | 50 | 150 | 1 | 100 |
| `strength-tap-slice` | Strength, With This Shot Against | Strength Against tap-slice | % | 50 | 150 | 1 | 108 |
| `strength-held-flat` | Strength, With This Shot Against | Strength Against held-flat | % | 50 | 150 | 1 | 95 |
| `strength-held-topspin` | Strength, With This Shot Against | Strength Against held-topspin | % | 50 | 150 | 1 | 95 |
| `strength-held-slice` | Strength, With This Shot Against | Strength Against held-slice | % | 50 | 150 | 1 | 100 |
| `calm-tap-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-flat | % | 0 | 100 | 5 | 0 |
| `calm-tap-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-topspin | % | 0 | 100 | 5 | 0 |
| `calm-tap-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-slice | % | 0 | 100 | 5 | 0 |
| `calm-held-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against held-flat | % | 0 | 100 | 5 | 0 |
| `calm-held-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against held-topspin | % | 0 | 100 | 5 | 0 |
| `calm-held-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against held-slice | % | 0 | 100 | 5 | 0 |
| `takes-tap-flat` | Takes More of Their Speed, With This Shot Against | Takes Against tap-flat | % | 0 | 60 | 1 | 0 |
| `takes-tap-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against tap-topspin | % | 0 | 60 | 1 | 0 |
| `takes-tap-slice` | Takes More of Their Speed, With This Shot Against | Takes Against tap-slice | % | 0 | 60 | 1 | 0 |
| `takes-held-flat` | Takes More of Their Speed, With This Shot Against | Takes Against held-flat | % | 0 | 60 | 1 | 0 |
| `takes-held-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against held-topspin | % | 0 | 60 | 1 | 0 |
| `takes-held-slice` | Takes More of Their Speed, With This Shot Against | Takes Against held-slice | % | 0 | 60 | 1 | 0 |

## tap-slice

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Speed and Flight | Speed | km/h | 60 | 180 | 1 | 82 |
| `most-speed` | Speed and Flight | Never Faster Than | km/h | 80 | 250 | 5 | 185 |
| `speed-gains` | Speed and Flight | Extra Strength Into Speed | % | 0 | 300 | 10 | 60 |
| `clearance` | Speed and Flight | Over the Net | cm | 5 | 300 | 5 | 190 |
| `short-clearance` | Speed and Flight | Over the Net, Aimed Short | cm | 5 | 300 | 5 | 90 |
| `spread-clearance` | Speed and Flight | Height Over the Net Varies | cm | 0 | 60 | 0.5 | 8 |
| `follows` | Speed and Flight | What Follows From the Rest | — | 0 | 2 | 1 | 0 |
| `borrows` | Speed and Flight | Takes of Their Speed | % | 0 | 80 | 1 | 5 |
| `spin` | Spin and Bounce | Topspin (Below 0: Slice) | rpm | -5500 | 5500 | 50 | -2400 |
| `spin-gains` | Spin and Bounce | Extra Strength Into Spin | % | 0 | 600 | 10 | 300 |
| `sidespin` | Spin and Bounce | Sidespin, Bending Outward | rpm | -3000 | 3000 | 50 | 0 |
| `side-kick` | Spin and Bounce | Kicks Aside Off the Bounce | % | 0 | 300 | 10 | 100 |
| `bounce` | Spin and Bounce | Bounce Height | % | 50 | 150 | 1 | 98 |
| `skid` | Spin and Bounce | Speed Off the Bounce | % | 70 | 130 | 1 | 96 |
| `spin-kept` | Spin and Bounce | Spin Kept After the Bounce | % | 0 | 200 | 5 | 100 |
| `deep-depth` | Where It Comes Down | Aimed Deep: Depth | cm | 700 | 1185 | 5 | 1040 |
| `deep-side` | Where It Comes Down | Aimed Deep: Side | cm | 0 | 405 | 5 | 305 |
| `middle-depth` | Where It Comes Down | Aimed Sideways: Depth | cm | 400 | 1185 | 5 | 900 |
| `middle-side` | Where It Comes Down | Aimed Sideways: Side | cm | 0 | 405 | 5 | 300 |
| `short-depth` | Where It Comes Down | Aimed Short: Depth | cm | 250 | 1000 | 5 | 700 |
| `short-side` | Where It Comes Down | Aimed Short: Side | cm | 0 | 405 | 5 | 300 |
| `free-depth` | Where It Comes Down | No Direction Pressed: Depth | cm | 400 | 1185 | 5 | 962 |
| `wide-short` | Where It Comes Down | Deep and Wide: Shorter By | cm | 0 | 400 | 10 | 0 |
| `spread-depth` | How Tightly It Clusters | Spread in Depth | cm | 0 | 250 | 5 | 25 |
| `spread-side` | How Tightly It Clusters | Spread to the Sides | cm | 0 | 200 | 5 | 45 |
| `short-spread` | How Tightly It Clusters | Spread When Aimed Short | % | 30 | 250 | 5 | 100 |
| `slow-spread` | How Tightly It Clusters | Spread Off a Slow Ball | x | 1 | 4 | 0.1 | 1 |
| `cross-spread` | How Tightly It Clusters | Across the Court: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `line-spread` | How Tightly It Clusters | Down the Line: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `change-spread` | How Tightly It Clusters | Sent Another Way Than It Came: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `own-frames` | Timing | Perfect Frames, More or Fewer | — | -4 | 8 | 0.5 | 0 |
| `loses-low` | Contact | Loses at 25 cm | % | 0 | 60 | 1 | 0 |
| `loses-high` | Contact | Loses at 2 m | % | 0 | 60 | 1 | 6 |
| `loses-stretched` | Contact | Loses at Full Stretch | % | 0 | 60 | 1 | 0 |
| `hard-spin` | Contact | Bad Height: Loses Spin | % | 0 | 100 | 5 | 0 |
| `least-strength` | Contact | Never Weaker Than | % | 0 | 100 | 5 | 0 |
| `mistimed-spread` | How It Fails | Badly Timed: Spread | x | 1 | 8 | 0.1 | 4.5 |
| `mistimed-strength` | How It Fails | Badly Timed: Loses | % | 0 | 60 | 1 | 8 |
| `mistimed-spin` | How It Fails | Badly Timed: Loses Spin | % | 0 | 100 | 5 | 60 |
| `mistimed-short` | How It Fails | Badly Timed: Shorter By | cm | -200 | 500 | 10 | 0 |
| `mistimed-middle` | How It Fails | Badly Timed: To the Middle | % | 0 | 100 | 5 | 50 |
| `mistimed-wide` | How It Fails | Badly Timed: Wider By | cm | 0 | 300 | 10 | 0 |
| `mistimed-high` | How It Fails | Badly Timed: Floats Higher By | cm | 0 | 300 | 2 | 60 |
| `early-long` | How It Fails | Too Early: Higher Over the Net | cm | 0 | 300 | 2 | 60 |
| `late-low` | How It Fails | Too Late: Lower Over the Net | cm | 0 | 150 | 2 | 150 |
| `frames-it` | How It Fails | Worst Timing: Hits the Frame | % | 0 | 100 | 5 | 0 |
| `run-short` | How It Fails | On the Run or Stretched: Shorter By | cm | 0 | 600 | 10 | 40 |
| `run-middle` | How It Fails | On the Run or Stretched: To the Middle | % | 0 | 100 | 5 | 15 |
| `recovers` | Feet and Breath After It | Feet Free Sooner After It | % | 0 | 60 | 5 | 0 |
| `meets-tap-flat` | Frames for Perfect, With This Shot Against | Perfect Against tap-flat | frames | 1 | 19 | 1 | 8 |
| `meets-tap-topspin` | Frames for Perfect, With This Shot Against | Perfect Against tap-topspin | frames | 1 | 19 | 1 | 3 |
| `meets-tap-slice` | Frames for Perfect, With This Shot Against | Perfect Against tap-slice | frames | 1 | 19 | 1 | 4 |
| `meets-held-flat` | Frames for Perfect, With This Shot Against | Perfect Against held-flat | frames | 1 | 19 | 1 | 6 |
| `meets-held-topspin` | Frames for Perfect, With This Shot Against | Perfect Against held-topspin | frames | 1 | 19 | 1 | 9 |
| `meets-held-slice` | Frames for Perfect, With This Shot Against | Perfect Against held-slice | frames | 1 | 19 | 1 | 4 |
| `against-tap-flat` | Precision, With This Shot Against | Precision Against tap-flat | % | 50 | 250 | 5 | 115 |
| `against-tap-topspin` | Precision, With This Shot Against | Precision Against tap-topspin | % | 50 | 250 | 5 | 90 |
| `against-tap-slice` | Precision, With This Shot Against | Precision Against tap-slice | % | 50 | 250 | 5 | 100 |
| `against-held-flat` | Precision, With This Shot Against | Precision Against held-flat | % | 50 | 250 | 5 | 110 |
| `against-held-topspin` | Precision, With This Shot Against | Precision Against held-topspin | % | 50 | 250 | 5 | 115 |
| `against-held-slice` | Precision, With This Shot Against | Precision Against held-slice | % | 50 | 250 | 5 | 95 |
| `strength-tap-flat` | Strength, With This Shot Against | Strength Against tap-flat | % | 50 | 150 | 1 | 100 |
| `strength-tap-topspin` | Strength, With This Shot Against | Strength Against tap-topspin | % | 50 | 150 | 1 | 95 |
| `strength-tap-slice` | Strength, With This Shot Against | Strength Against tap-slice | % | 50 | 150 | 1 | 100 |
| `strength-held-flat` | Strength, With This Shot Against | Strength Against held-flat | % | 50 | 150 | 1 | 105 |
| `strength-held-topspin` | Strength, With This Shot Against | Strength Against held-topspin | % | 50 | 150 | 1 | 110 |
| `strength-held-slice` | Strength, With This Shot Against | Strength Against held-slice | % | 50 | 150 | 1 | 100 |
| `calm-tap-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-flat | % | 0 | 100 | 5 | 0 |
| `calm-tap-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-topspin | % | 0 | 100 | 5 | 0 |
| `calm-tap-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-slice | % | 0 | 100 | 5 | 0 |
| `calm-held-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against held-flat | % | 0 | 100 | 5 | 0 |
| `calm-held-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against held-topspin | % | 0 | 100 | 5 | 0 |
| `calm-held-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against held-slice | % | 0 | 100 | 5 | 0 |
| `takes-tap-flat` | Takes More of Their Speed, With This Shot Against | Takes Against tap-flat | % | 0 | 60 | 1 | 0 |
| `takes-tap-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against tap-topspin | % | 0 | 60 | 1 | 0 |
| `takes-tap-slice` | Takes More of Their Speed, With This Shot Against | Takes Against tap-slice | % | 0 | 60 | 1 | 0 |
| `takes-held-flat` | Takes More of Their Speed, With This Shot Against | Takes Against held-flat | % | 0 | 60 | 1 | 0 |
| `takes-held-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against held-topspin | % | 0 | 60 | 1 | 0 |
| `takes-held-slice` | Takes More of Their Speed, With This Shot Against | Takes Against held-slice | % | 0 | 60 | 1 | 0 |

## held-flat

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Speed and Flight | Speed | km/h | 60 | 180 | 1 | 128 |
| `most-speed` | Speed and Flight | Never Faster Than | km/h | 80 | 250 | 5 | 185 |
| `speed-gains` | Speed and Flight | Extra Strength Into Speed | % | 0 | 300 | 10 | 70 |
| `clearance` | Speed and Flight | Over the Net | cm | 5 | 300 | 5 | 46 |
| `short-clearance` | Speed and Flight | Over the Net, Aimed Short | cm | 5 | 300 | 5 | 40 |
| `spread-clearance` | Speed and Flight | Height Over the Net Varies | cm | 0 | 60 | 0.5 | 6 |
| `follows` | Speed and Flight | What Follows From the Rest | — | 0 | 2 | 1 | 0 |
| `borrows` | Speed and Flight | Takes of Their Speed | % | 0 | 80 | 1 | 0 |
| `spin` | Spin and Bounce | Topspin (Below 0: Slice) | rpm | -5500 | 5500 | 50 | 1100 |
| `spin-gains` | Spin and Bounce | Extra Strength Into Spin | % | 0 | 600 | 10 | 100 |
| `sidespin` | Spin and Bounce | Sidespin, Bending Outward | rpm | -3000 | 3000 | 50 | 0 |
| `side-kick` | Spin and Bounce | Kicks Aside Off the Bounce | % | 0 | 300 | 10 | 100 |
| `bounce` | Spin and Bounce | Bounce Height | % | 50 | 150 | 1 | 100 |
| `skid` | Spin and Bounce | Speed Off the Bounce | % | 70 | 130 | 1 | 100 |
| `spin-kept` | Spin and Bounce | Spin Kept After the Bounce | % | 0 | 200 | 5 | 100 |
| `deep-depth` | Where It Comes Down | Aimed Deep: Depth | cm | 700 | 1185 | 5 | 1080 |
| `deep-side` | Where It Comes Down | Aimed Deep: Side | cm | 0 | 405 | 5 | 328 |
| `middle-depth` | Where It Comes Down | Aimed Sideways: Depth | cm | 400 | 1185 | 5 | 900 |
| `middle-side` | Where It Comes Down | Aimed Sideways: Side | cm | 0 | 405 | 5 | 335 |
| `short-depth` | Where It Comes Down | Aimed Short: Depth | cm | 250 | 1000 | 5 | 615 |
| `short-side` | Where It Comes Down | Aimed Short: Side | cm | 0 | 405 | 5 | 320 |
| `free-depth` | Where It Comes Down | No Direction Pressed: Depth | cm | 400 | 1185 | 5 | 990 |
| `wide-short` | Where It Comes Down | Deep and Wide: Shorter By | cm | 0 | 400 | 10 | 0 |
| `spread-depth` | How Tightly It Clusters | Spread in Depth | cm | 0 | 250 | 5 | 15 |
| `spread-side` | How Tightly It Clusters | Spread to the Sides | cm | 0 | 200 | 5 | 34 |
| `short-spread` | How Tightly It Clusters | Spread When Aimed Short | % | 30 | 250 | 5 | 150 |
| `slow-spread` | How Tightly It Clusters | Spread Off a Slow Ball | x | 1 | 4 | 0.1 | 1 |
| `cross-spread` | How Tightly It Clusters | Across the Court: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `line-spread` | How Tightly It Clusters | Down the Line: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `change-spread` | How Tightly It Clusters | Sent Another Way Than It Came: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `own-frames` | Timing | Perfect Frames, More or Fewer | — | -4 | 8 | 0.5 | 0 |
| `charge-rate` | Meter | Meter Fills | % | 30 | 300 | 5 | 86 |
| `empty` | Meter | Meter Empty: Strength | % | 50 | 100 | 1 | 86 |
| `empty-short` | Meter | Meter Empty: Shorter By | cm | 0 | 400 | 10 | 150 |
| `empty-spread` | Meter | Meter Empty: Spread | x | 1 | 4 | 0.1 | 1.9 |
| `empty-spin` | Meter | Meter Empty: Loses Spin | % | 0 | 80 | 5 | 0 |
| `loses-low` | Contact | Loses at 25 cm | % | 0 | 60 | 1 | 36 |
| `loses-high` | Contact | Loses at 2 m | % | 0 | 60 | 1 | 36 |
| `loses-stretched` | Contact | Loses at Full Stretch | % | 0 | 60 | 1 | 26 |
| `hard-spin` | Contact | Bad Height: Loses Spin | % | 0 | 100 | 5 | 0 |
| `least-strength` | Contact | Never Weaker Than | % | 0 | 100 | 5 | 0 |
| `mistimed-spread` | How It Fails | Badly Timed: Spread | x | 1 | 8 | 0.1 | 4.6 |
| `mistimed-strength` | How It Fails | Badly Timed: Loses | % | 0 | 60 | 1 | 26 |
| `mistimed-spin` | How It Fails | Badly Timed: Loses Spin | % | 0 | 100 | 5 | 0 |
| `mistimed-short` | How It Fails | Badly Timed: Shorter By | cm | -200 | 500 | 10 | 0 |
| `mistimed-middle` | How It Fails | Badly Timed: To the Middle | % | 0 | 100 | 5 | 15 |
| `mistimed-wide` | How It Fails | Badly Timed: Wider By | cm | 0 | 300 | 10 | 0 |
| `mistimed-high` | How It Fails | Badly Timed: Floats Higher By | cm | 0 | 300 | 2 | 0 |
| `early-long` | How It Fails | Too Early: Higher Over the Net | cm | 0 | 300 | 2 | 112 |
| `late-low` | How It Fails | Too Late: Lower Over the Net | cm | 0 | 150 | 2 | 50 |
| `frames-it` | How It Fails | Worst Timing: Hits the Frame | % | 0 | 100 | 5 | 0 |
| `run-short` | How It Fails | On the Run or Stretched: Shorter By | cm | 0 | 600 | 10 | 200 |
| `run-middle` | How It Fails | On the Run or Stretched: To the Middle | % | 0 | 100 | 5 | 45 |
| `recovers` | Feet and Breath After It | Feet Free Sooner After It | % | 0 | 60 | 5 | 0 |
| `tires` | Feet and Breath After It | Tires Him | % | 0 | 300 | 10 | 140 |
| `meets-tap-flat` | Frames for Perfect, With This Shot Against | Perfect Against tap-flat | frames | 1 | 19 | 1 | 4 |
| `meets-tap-topspin` | Frames for Perfect, With This Shot Against | Perfect Against tap-topspin | frames | 1 | 19 | 1 | 10 |
| `meets-tap-slice` | Frames for Perfect, With This Shot Against | Perfect Against tap-slice | frames | 1 | 19 | 1 | 9 |
| `meets-held-flat` | Frames for Perfect, With This Shot Against | Perfect Against held-flat | frames | 1 | 19 | 1 | 2 |
| `meets-held-topspin` | Frames for Perfect, With This Shot Against | Perfect Against held-topspin | frames | 1 | 19 | 1 | 3 |
| `meets-held-slice` | Frames for Perfect, With This Shot Against | Perfect Against held-slice | frames | 1 | 19 | 1 | 8 |
| `against-tap-flat` | Precision, With This Shot Against | Precision Against tap-flat | % | 50 | 250 | 5 | 90 |
| `against-tap-topspin` | Precision, With This Shot Against | Precision Against tap-topspin | % | 50 | 250 | 5 | 115 |
| `against-tap-slice` | Precision, With This Shot Against | Precision Against tap-slice | % | 50 | 250 | 5 | 115 |
| `against-held-flat` | Precision, With This Shot Against | Precision Against held-flat | % | 50 | 250 | 5 | 85 |
| `against-held-topspin` | Precision, With This Shot Against | Precision Against held-topspin | % | 50 | 250 | 5 | 90 |
| `against-held-slice` | Precision, With This Shot Against | Precision Against held-slice | % | 50 | 250 | 5 | 110 |
| `strength-tap-flat` | Strength, With This Shot Against | Strength Against tap-flat | % | 50 | 150 | 1 | 100 |
| `strength-tap-topspin` | Strength, With This Shot Against | Strength Against tap-topspin | % | 50 | 150 | 1 | 108 |
| `strength-tap-slice` | Strength, With This Shot Against | Strength Against tap-slice | % | 50 | 150 | 1 | 106 |
| `strength-held-flat` | Strength, With This Shot Against | Strength Against held-flat | % | 50 | 150 | 1 | 95 |
| `strength-held-topspin` | Strength, With This Shot Against | Strength Against held-topspin | % | 50 | 150 | 1 | 95 |
| `strength-held-slice` | Strength, With This Shot Against | Strength Against held-slice | % | 50 | 150 | 1 | 100 |
| `calm-tap-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-flat | % | 0 | 100 | 5 | 0 |
| `calm-tap-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-topspin | % | 0 | 100 | 5 | 0 |
| `calm-tap-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-slice | % | 0 | 100 | 5 | 0 |
| `calm-held-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against held-flat | % | 0 | 100 | 5 | 0 |
| `calm-held-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against held-topspin | % | 0 | 100 | 5 | 0 |
| `calm-held-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against held-slice | % | 0 | 100 | 5 | 0 |
| `takes-tap-flat` | Takes More of Their Speed, With This Shot Against | Takes Against tap-flat | % | 0 | 60 | 1 | 0 |
| `takes-tap-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against tap-topspin | % | 0 | 60 | 1 | 0 |
| `takes-tap-slice` | Takes More of Their Speed, With This Shot Against | Takes Against tap-slice | % | 0 | 60 | 1 | 0 |
| `takes-held-flat` | Takes More of Their Speed, With This Shot Against | Takes Against held-flat | % | 0 | 60 | 1 | 0 |
| `takes-held-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against held-topspin | % | 0 | 60 | 1 | 0 |
| `takes-held-slice` | Takes More of Their Speed, With This Shot Against | Takes Against held-slice | % | 0 | 60 | 1 | 0 |

## held-topspin

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Speed and Flight | Speed | km/h | 60 | 180 | 1 | 115 |
| `most-speed` | Speed and Flight | Never Faster Than | km/h | 80 | 250 | 5 | 185 |
| `speed-gains` | Speed and Flight | Extra Strength Into Speed | % | 0 | 300 | 10 | 50 |
| `clearance` | Speed and Flight | Over the Net | cm | 5 | 300 | 5 | 164 |
| `short-clearance` | Speed and Flight | Over the Net, Aimed Short | cm | 5 | 300 | 5 | 100 |
| `spread-clearance` | Speed and Flight | Height Over the Net Varies | cm | 0 | 60 | 0.5 | 7 |
| `follows` | Speed and Flight | What Follows From the Rest | — | 0 | 2 | 1 | 0 |
| `borrows` | Speed and Flight | Takes of Their Speed | % | 0 | 80 | 1 | 0 |
| `spin` | Spin and Bounce | Topspin (Below 0: Slice) | rpm | -5500 | 5500 | 50 | 3200 |
| `spin-gains` | Spin and Bounce | Extra Strength Into Spin | % | 0 | 600 | 10 | 380 |
| `sidespin` | Spin and Bounce | Sidespin, Bending Outward | rpm | -3000 | 3000 | 50 | 0 |
| `side-kick` | Spin and Bounce | Kicks Aside Off the Bounce | % | 0 | 300 | 10 | 100 |
| `bounce` | Spin and Bounce | Bounce Height | % | 50 | 150 | 1 | 110 |
| `skid` | Spin and Bounce | Speed Off the Bounce | % | 70 | 130 | 1 | 100 |
| `spin-kept` | Spin and Bounce | Spin Kept After the Bounce | % | 0 | 200 | 5 | 100 |
| `deep-depth` | Where It Comes Down | Aimed Deep: Depth | cm | 700 | 1185 | 5 | 1125 |
| `deep-side` | Where It Comes Down | Aimed Deep: Side | cm | 0 | 405 | 5 | 315 |
| `middle-depth` | Where It Comes Down | Aimed Sideways: Depth | cm | 400 | 1185 | 5 | 930 |
| `middle-side` | Where It Comes Down | Aimed Sideways: Side | cm | 0 | 405 | 5 | 320 |
| `short-depth` | Where It Comes Down | Aimed Short: Depth | cm | 250 | 1000 | 5 | 500 |
| `short-side` | Where It Comes Down | Aimed Short: Side | cm | 0 | 405 | 5 | 330 |
| `free-depth` | Where It Comes Down | No Direction Pressed: Depth | cm | 400 | 1185 | 5 | 1027 |
| `wide-short` | Where It Comes Down | Deep and Wide: Shorter By | cm | 0 | 400 | 10 | 0 |
| `spread-depth` | How Tightly It Clusters | Spread in Depth | cm | 0 | 250 | 5 | 15 |
| `spread-side` | How Tightly It Clusters | Spread to the Sides | cm | 0 | 200 | 5 | 38 |
| `short-spread` | How Tightly It Clusters | Spread When Aimed Short | % | 30 | 250 | 5 | 150 |
| `slow-spread` | How Tightly It Clusters | Spread Off a Slow Ball | x | 1 | 4 | 0.1 | 1 |
| `cross-spread` | How Tightly It Clusters | Across the Court: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `line-spread` | How Tightly It Clusters | Down the Line: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `change-spread` | How Tightly It Clusters | Sent Another Way Than It Came: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `own-frames` | Timing | Perfect Frames, More or Fewer | — | -4 | 8 | 0.5 | 0 |
| `charge-rate` | Meter | Meter Fills | % | 30 | 300 | 5 | 92 |
| `empty` | Meter | Meter Empty: Strength | % | 50 | 100 | 1 | 82 |
| `empty-short` | Meter | Meter Empty: Shorter By | cm | 0 | 400 | 10 | 150 |
| `empty-spread` | Meter | Meter Empty: Spread | x | 1 | 4 | 0.1 | 1.9 |
| `empty-spin` | Meter | Meter Empty: Loses Spin | % | 0 | 80 | 5 | 0 |
| `loses-low` | Contact | Loses at 25 cm | % | 0 | 60 | 1 | 34 |
| `loses-high` | Contact | Loses at 2 m | % | 0 | 60 | 1 | 14 |
| `loses-stretched` | Contact | Loses at Full Stretch | % | 0 | 60 | 1 | 44 |
| `hard-spin` | Contact | Bad Height: Loses Spin | % | 0 | 100 | 5 | 0 |
| `least-strength` | Contact | Never Weaker Than | % | 0 | 100 | 5 | 0 |
| `mistimed-spread` | How It Fails | Badly Timed: Spread | x | 1 | 8 | 0.1 | 4.8 |
| `mistimed-strength` | How It Fails | Badly Timed: Loses | % | 0 | 60 | 1 | 14 |
| `mistimed-spin` | How It Fails | Badly Timed: Loses Spin | % | 0 | 100 | 5 | 25 |
| `mistimed-short` | How It Fails | Badly Timed: Shorter By | cm | -200 | 500 | 10 | 0 |
| `mistimed-middle` | How It Fails | Badly Timed: To the Middle | % | 0 | 100 | 5 | 40 |
| `mistimed-wide` | How It Fails | Badly Timed: Wider By | cm | 0 | 300 | 10 | 0 |
| `mistimed-high` | How It Fails | Badly Timed: Floats Higher By | cm | 0 | 300 | 2 | 0 |
| `early-long` | How It Fails | Too Early: Higher Over the Net | cm | 0 | 300 | 2 | 40 |
| `late-low` | How It Fails | Too Late: Lower Over the Net | cm | 0 | 150 | 2 | 44 |
| `frames-it` | How It Fails | Worst Timing: Hits the Frame | % | 0 | 100 | 5 | 0 |
| `run-short` | How It Fails | On the Run or Stretched: Shorter By | cm | 0 | 600 | 10 | 200 |
| `run-middle` | How It Fails | On the Run or Stretched: To the Middle | % | 0 | 100 | 5 | 35 |
| `recovers` | Feet and Breath After It | Feet Free Sooner After It | % | 0 | 60 | 5 | 0 |
| `tires` | Feet and Breath After It | Tires Him | % | 0 | 300 | 10 | 160 |
| `meets-tap-flat` | Frames for Perfect, With This Shot Against | Perfect Against tap-flat | frames | 1 | 19 | 1 | 7 |
| `meets-tap-topspin` | Frames for Perfect, With This Shot Against | Perfect Against tap-topspin | frames | 1 | 19 | 1 | 12 |
| `meets-tap-slice` | Frames for Perfect, With This Shot Against | Perfect Against tap-slice | frames | 1 | 19 | 1 | 6 |
| `meets-held-flat` | Frames for Perfect, With This Shot Against | Perfect Against held-flat | frames | 1 | 19 | 1 | 3 |
| `meets-held-topspin` | Frames for Perfect, With This Shot Against | Perfect Against held-topspin | frames | 1 | 19 | 1 | 3 |
| `meets-held-slice` | Frames for Perfect, With This Shot Against | Perfect Against held-slice | frames | 1 | 19 | 1 | 2 |
| `against-tap-flat` | Precision, With This Shot Against | Precision Against tap-flat | % | 50 | 250 | 5 | 110 |
| `against-tap-topspin` | Precision, With This Shot Against | Precision Against tap-topspin | % | 50 | 250 | 5 | 118 |
| `against-tap-slice` | Precision, With This Shot Against | Precision Against tap-slice | % | 50 | 250 | 5 | 100 |
| `against-held-flat` | Precision, With This Shot Against | Precision Against held-flat | % | 50 | 250 | 5 | 90 |
| `against-held-topspin` | Precision, With This Shot Against | Precision Against held-topspin | % | 50 | 250 | 5 | 90 |
| `against-held-slice` | Precision, With This Shot Against | Precision Against held-slice | % | 50 | 250 | 5 | 80 |
| `strength-tap-flat` | Strength, With This Shot Against | Strength Against tap-flat | % | 50 | 150 | 1 | 100 |
| `strength-tap-topspin` | Strength, With This Shot Against | Strength Against tap-topspin | % | 50 | 150 | 1 | 120 |
| `strength-tap-slice` | Strength, With This Shot Against | Strength Against tap-slice | % | 50 | 150 | 1 | 100 |
| `strength-held-flat` | Strength, With This Shot Against | Strength Against held-flat | % | 50 | 150 | 1 | 95 |
| `strength-held-topspin` | Strength, With This Shot Against | Strength Against held-topspin | % | 50 | 150 | 1 | 95 |
| `strength-held-slice` | Strength, With This Shot Against | Strength Against held-slice | % | 50 | 150 | 1 | 100 |
| `calm-tap-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-flat | % | 0 | 100 | 5 | 0 |
| `calm-tap-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-topspin | % | 0 | 100 | 5 | 0 |
| `calm-tap-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-slice | % | 0 | 100 | 5 | 0 |
| `calm-held-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against held-flat | % | 0 | 100 | 5 | 0 |
| `calm-held-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against held-topspin | % | 0 | 100 | 5 | 0 |
| `calm-held-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against held-slice | % | 0 | 100 | 5 | 0 |
| `takes-tap-flat` | Takes More of Their Speed, With This Shot Against | Takes Against tap-flat | % | 0 | 60 | 1 | 0 |
| `takes-tap-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against tap-topspin | % | 0 | 60 | 1 | 0 |
| `takes-tap-slice` | Takes More of Their Speed, With This Shot Against | Takes Against tap-slice | % | 0 | 60 | 1 | 0 |
| `takes-held-flat` | Takes More of Their Speed, With This Shot Against | Takes Against held-flat | % | 0 | 60 | 1 | 0 |
| `takes-held-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against held-topspin | % | 0 | 60 | 1 | 0 |
| `takes-held-slice` | Takes More of Their Speed, With This Shot Against | Takes Against held-slice | % | 0 | 60 | 1 | 0 |

## held-slice

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Speed and Flight | Speed | km/h | 60 | 180 | 1 | 108 |
| `most-speed` | Speed and Flight | Never Faster Than | km/h | 80 | 250 | 5 | 185 |
| `speed-gains` | Speed and Flight | Extra Strength Into Speed | % | 0 | 300 | 10 | 60 |
| `clearance` | Speed and Flight | Over the Net | cm | 5 | 300 | 5 | 60 |
| `short-clearance` | Speed and Flight | Over the Net, Aimed Short | cm | 5 | 300 | 5 | 34 |
| `spread-clearance` | Speed and Flight | Height Over the Net Varies | cm | 0 | 60 | 0.5 | 4.5 |
| `follows` | Speed and Flight | What Follows From the Rest | — | 0 | 2 | 1 | 0 |
| `borrows` | Speed and Flight | Takes of Their Speed | % | 0 | 80 | 1 | 0 |
| `spin` | Spin and Bounce | Topspin (Below 0: Slice) | rpm | -5500 | 5500 | 50 | -3000 |
| `spin-gains` | Spin and Bounce | Extra Strength Into Spin | % | 0 | 600 | 10 | 250 |
| `sidespin` | Spin and Bounce | Sidespin, Bending Outward | rpm | -3000 | 3000 | 50 | 0 |
| `side-kick` | Spin and Bounce | Kicks Aside Off the Bounce | % | 0 | 300 | 10 | 100 |
| `bounce` | Spin and Bounce | Bounce Height | % | 50 | 150 | 1 | 72 |
| `skid` | Spin and Bounce | Speed Off the Bounce | % | 70 | 130 | 1 | 106 |
| `spin-kept` | Spin and Bounce | Spin Kept After the Bounce | % | 0 | 200 | 5 | 100 |
| `deep-depth` | Where It Comes Down | Aimed Deep: Depth | cm | 700 | 1185 | 5 | 1080 |
| `deep-side` | Where It Comes Down | Aimed Deep: Side | cm | 0 | 405 | 5 | 335 |
| `middle-depth` | Where It Comes Down | Aimed Sideways: Depth | cm | 400 | 1185 | 5 | 930 |
| `middle-side` | Where It Comes Down | Aimed Sideways: Side | cm | 0 | 405 | 5 | 340 |
| `short-depth` | Where It Comes Down | Aimed Short: Depth | cm | 250 | 1000 | 5 | 525 |
| `short-side` | Where It Comes Down | Aimed Short: Side | cm | 0 | 405 | 5 | 325 |
| `free-depth` | Where It Comes Down | No Direction Pressed: Depth | cm | 400 | 1185 | 5 | 1017 |
| `wide-short` | Where It Comes Down | Deep and Wide: Shorter By | cm | 0 | 400 | 10 | 0 |
| `spread-depth` | How Tightly It Clusters | Spread in Depth | cm | 0 | 250 | 5 | 15 |
| `spread-side` | How Tightly It Clusters | Spread to the Sides | cm | 0 | 200 | 5 | 34 |
| `short-spread` | How Tightly It Clusters | Spread When Aimed Short | % | 30 | 250 | 5 | 100 |
| `slow-spread` | How Tightly It Clusters | Spread Off a Slow Ball | x | 1 | 4 | 0.1 | 1 |
| `cross-spread` | How Tightly It Clusters | Across the Court: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `line-spread` | How Tightly It Clusters | Down the Line: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `change-spread` | How Tightly It Clusters | Sent Another Way Than It Came: Spread | x | 0.3 | 3 | 0.1 | 1 |
| `own-frames` | Timing | Perfect Frames, More or Fewer | — | -4 | 8 | 0.5 | 0 |
| `charge-rate` | Meter | Meter Fills | % | 30 | 300 | 5 | 104 |
| `empty` | Meter | Meter Empty: Strength | % | 50 | 100 | 1 | 80 |
| `empty-short` | Meter | Meter Empty: Shorter By | cm | 0 | 400 | 10 | 150 |
| `empty-spread` | Meter | Meter Empty: Spread | x | 1 | 4 | 0.1 | 1.8 |
| `empty-spin` | Meter | Meter Empty: Loses Spin | % | 0 | 80 | 5 | 0 |
| `loses-low` | Contact | Loses at 25 cm | % | 0 | 60 | 1 | 0 |
| `loses-high` | Contact | Loses at 2 m | % | 0 | 60 | 1 | 16 |
| `loses-stretched` | Contact | Loses at Full Stretch | % | 0 | 60 | 1 | 14 |
| `hard-spin` | Contact | Bad Height: Loses Spin | % | 0 | 100 | 5 | 0 |
| `least-strength` | Contact | Never Weaker Than | % | 0 | 100 | 5 | 0 |
| `mistimed-spread` | How It Fails | Badly Timed: Spread | x | 1 | 8 | 0.1 | 4.5 |
| `mistimed-strength` | How It Fails | Badly Timed: Loses | % | 0 | 60 | 1 | 8 |
| `mistimed-spin` | How It Fails | Badly Timed: Loses Spin | % | 0 | 100 | 5 | 45 |
| `mistimed-short` | How It Fails | Badly Timed: Shorter By | cm | -200 | 500 | 10 | 0 |
| `mistimed-middle` | How It Fails | Badly Timed: To the Middle | % | 0 | 100 | 5 | 40 |
| `mistimed-wide` | How It Fails | Badly Timed: Wider By | cm | 0 | 300 | 10 | 0 |
| `mistimed-high` | How It Fails | Badly Timed: Floats Higher By | cm | 0 | 300 | 2 | 60 |
| `early-long` | How It Fails | Too Early: Higher Over the Net | cm | 0 | 300 | 2 | 30 |
| `late-low` | How It Fails | Too Late: Lower Over the Net | cm | 0 | 150 | 2 | 95 |
| `frames-it` | How It Fails | Worst Timing: Hits the Frame | % | 0 | 100 | 5 | 0 |
| `run-short` | How It Fails | On the Run or Stretched: Shorter By | cm | 0 | 600 | 10 | 200 |
| `run-middle` | How It Fails | On the Run or Stretched: To the Middle | % | 0 | 100 | 5 | 50 |
| `recovers` | Feet and Breath After It | Feet Free Sooner After It | % | 0 | 60 | 5 | 0 |
| `tires` | Feet and Breath After It | Tires Him | % | 0 | 300 | 10 | 120 |
| `meets-tap-flat` | Frames for Perfect, With This Shot Against | Perfect Against tap-flat | frames | 1 | 19 | 1 | 8 |
| `meets-tap-topspin` | Frames for Perfect, With This Shot Against | Perfect Against tap-topspin | frames | 1 | 19 | 1 | 3 |
| `meets-tap-slice` | Frames for Perfect, With This Shot Against | Perfect Against tap-slice | frames | 1 | 19 | 1 | 4 |
| `meets-held-flat` | Frames for Perfect, With This Shot Against | Perfect Against held-flat | frames | 1 | 19 | 1 | 5 |
| `meets-held-topspin` | Frames for Perfect, With This Shot Against | Perfect Against held-topspin | frames | 1 | 19 | 1 | 11 |
| `meets-held-slice` | Frames for Perfect, With This Shot Against | Perfect Against held-slice | frames | 1 | 19 | 1 | 4 |
| `against-tap-flat` | Precision, With This Shot Against | Precision Against tap-flat | % | 50 | 250 | 5 | 110 |
| `against-tap-topspin` | Precision, With This Shot Against | Precision Against tap-topspin | % | 50 | 250 | 5 | 90 |
| `against-tap-slice` | Precision, With This Shot Against | Precision Against tap-slice | % | 50 | 250 | 5 | 95 |
| `against-held-flat` | Precision, With This Shot Against | Precision Against held-flat | % | 50 | 250 | 5 | 100 |
| `against-held-topspin` | Precision, With This Shot Against | Precision Against held-topspin | % | 50 | 250 | 5 | 125 |
| `against-held-slice` | Precision, With This Shot Against | Precision Against held-slice | % | 50 | 250 | 5 | 95 |
| `strength-tap-flat` | Strength, With This Shot Against | Strength Against tap-flat | % | 50 | 150 | 1 | 100 |
| `strength-tap-topspin` | Strength, With This Shot Against | Strength Against tap-topspin | % | 50 | 150 | 1 | 95 |
| `strength-tap-slice` | Strength, With This Shot Against | Strength Against tap-slice | % | 50 | 150 | 1 | 100 |
| `strength-held-flat` | Strength, With This Shot Against | Strength Against held-flat | % | 50 | 150 | 1 | 100 |
| `strength-held-topspin` | Strength, With This Shot Against | Strength Against held-topspin | % | 50 | 150 | 1 | 118 |
| `strength-held-slice` | Strength, With This Shot Against | Strength Against held-slice | % | 50 | 150 | 1 | 100 |
| `calm-tap-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-flat | % | 0 | 100 | 5 | 0 |
| `calm-tap-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-topspin | % | 0 | 100 | 5 | 0 |
| `calm-tap-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against tap-slice | % | 0 | 100 | 5 | 0 |
| `calm-held-flat` | Bad Height Hurts Less, With This Shot Against | Calm Against held-flat | % | 0 | 100 | 5 | 0 |
| `calm-held-topspin` | Bad Height Hurts Less, With This Shot Against | Calm Against held-topspin | % | 0 | 100 | 5 | 0 |
| `calm-held-slice` | Bad Height Hurts Less, With This Shot Against | Calm Against held-slice | % | 0 | 100 | 5 | 0 |
| `takes-tap-flat` | Takes More of Their Speed, With This Shot Against | Takes Against tap-flat | % | 0 | 60 | 1 | 0 |
| `takes-tap-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against tap-topspin | % | 0 | 60 | 1 | 0 |
| `takes-tap-slice` | Takes More of Their Speed, With This Shot Against | Takes Against tap-slice | % | 0 | 60 | 1 | 0 |
| `takes-held-flat` | Takes More of Their Speed, With This Shot Against | Takes Against held-flat | % | 0 | 60 | 1 | 0 |
| `takes-held-topspin` | Takes More of Their Speed, With This Shot Against | Takes Against held-topspin | % | 0 | 60 | 1 | 0 |
| `takes-held-slice` | Takes More of Their Speed, With This Shot Against | Takes Against held-slice | % | 0 | 60 | 1 | 0 |

## all

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `dynamic` | All Shots: Timing | Timing Follows the Shot That Comes | % | 0 | 200 | 10 | 100 |
| `sitter` | All Shots: Timing | Perfect on a Sitter | frames | 5 | 19 | 1 | 11 |
| `gifts` | All Shots: Timing | A Badly Timed Ball Is a Sitter for the Other | % | 0 | 100 | 5 | 100 |
| `least-perfect` | All Shots: Timing | Fewest Perfect Frames (Below 1: Nobody Can) | frames | -3 | 7 | 1 | 1 |
| `most-perfect` | All Shots: Timing | Most Perfect Frames | frames | 5 | 25 | 1 | 25 |
| `ideal` | All Shots: Timing | Best Moment to Let Go, Before the Ball | frames | 8 | 30 | 1 | 20 |
| `early-share` | All Shots: Timing | Of the Perfect Frames, Before the Ideal One | % | 0 | 100 | 5 | 50 |
| `very-good` | All Shots: Timing | Very Good, of the Way From Perfect to Good | % | 0 | 100 | 5 | 40 |
| `good` | All Shots: Timing | Good Beyond Perfect | frames | 2 | 16 | 1 | 4 |
| `poor` | All Shots: Timing | Poor Beyond Good | frames | 1 | 12 | 1 | 4 |
| `worst` | All Shots: Timing | Worst Beyond Good | frames | 2 | 24 | 1 | 8 |
| `penalty` | All Shots: Timing | Bad Timing Costs Late (Above 1) or at Once | — | 0.3 | 3 | 0.1 | 0.8 |
| `contact-frames` | All Shots: Timing | Frames Lost on the Worst Contact | — | 0 | 8 | 0.5 | 0 |
| `run-frames` | All Shots: Timing | Frames Lost at Full Run | — | 0 | 8 | 0.5 | 0 |
| `speed-frames` | All Shots: Timing | Frames Lost to a Very Fast Ball | — | 0 | 8 | 0.5 | 1 |
| `spin-frames` | All Shots: Timing | Frames Lost to Very Heavy Topspin | — | 0 | 8 | 0.5 | 0 |
| `slice-frames` | All Shots: Timing | Frames Lost to Very Heavy Slice | — | 0 | 8 | 0.5 | 0 |
| `rising-frames` | All Shots: Timing | Frames Lost on a Rising Ball | — | 0 | 8 | 0.5 | 0 |
| `falling-frames` | All Shots: Timing | Frames Lost on a Dropping Ball | — | 0 | 8 | 0.5 | 0 |
| `half-volley-frames` | All Shots: Timing | Frames Lost Right After the Bounce | — | 0 | 8 | 0.5 | 0 |
| `rushed-frames` | All Shots: Timing | Frames Lost With Little Time | — | 0 | 8 | 0.5 | 0 |
| `reach-frames` | All Shots: Timing | Frames Lost at Full Stretch | — | 0 | 8 | 0.5 | 0 |
| `balance-frames` | All Shots: Timing | Frames Lost Off Balance | — | 0 | 8 | 0.5 | 0 |
| `tired-frames` | All Shots: Timing | Frames Lost Exhausted | — | 0 | 8 | 0.5 | 0 |
| `full` | All Shots: Meter | Full Meter, Standing Still | frames | 20 | 90 | 5 | 55 |
| `meter-1` | All Shots: Meter | Meter Fills, Moving at 1 m/s | % | 0 | 100 | 5 | 95 |
| `meter-2` | All Shots: Meter | Meter Fills, Moving at 2 m/s | % | 0 | 100 | 5 | 35 |
| `meter-3` | All Shots: Meter | Meter Fills, Moving at 3 m/s | % | 0 | 100 | 1 | 8 |
| `meter-5` | All Shots: Meter | Meter Fills, Moving at 5 m/s | % | 0 | 100 | 1 | 1 |
| `tap` | All Shots: Meter | Longest Tap | frames | 4 | 20 | 1 | 11 |
| `ring-closes` | All Shots: Meter | Ring Closes At | % | 30 | 100 | 5 | 80 |
| `red` | All Shots: Meter | Red Bonus | % | 0 | 30 | 1 | 10 |
| `meter-curve` | All Shots: Meter | Charge Pays Late (Above 1) or at Once | — | 0.3 | 3 | 0.1 | 1 |
| `meter-wanes` | All Shots: Meter | Lost Again at Full Run, a Second | % | 0 | 200 | 10 | 0 |
| `planted` | All Shots: Meter | Fills Faster With Planted Feet | % | 0 | 100 | 5 | 0 |
| `overcharge` | All Shots: Meter | Held Half a Second Past Full: Loses | % | 0 | 60 | 5 | 0 |
| `tired-meter` | All Shots: Meter | Fills Slower When Exhausted | % | 0 | 100 | 5 | 0 |
| `comfort-low` | All Shots: Contact | Comfortable From | cm | 60 | 130 | 5 | 100 |
| `comfort-high` | All Shots: Contact | Comfortable Up To | cm | 100 | 170 | 5 | 125 |
| `stature` | All Shots: Contact | Goes by the Player's Own Height | % | 0 | 100 | 10 | 100 |
| `forehand-high` | All Shots: Contact | High Balls Hurt a Forehand | % | 0 | 200 | 10 | 100 |
| `two-handed-high` | All Shots: Contact | High Balls Hurt a Two-Handed Backhand | % | 0 | 200 | 10 | 100 |
| `one-handed-high` | All Shots: Contact | High Balls Hurt a One-Handed Backhand | % | 0 | 200 | 10 | 100 |
| `hard-spread` | All Shots: Contact | All Its Strength Lost: Spread | x | 1 | 4 | 0.1 | 3 |
| `hard-short` | All Shots: Contact | All Its Strength Lost: Shorter By | cm | 0 | 500 | 10 | 250 |
| `reach-easy` | All Shots: Contact | Easy Reach | cm | 60 | 200 | 5 | 110 |
| `reach-far` | All Shots: Contact | Full Stretch | cm | 120 | 350 | 5 | 210 |
| `jam-loses` | All Shots: Contact | Ball Into the Body: Loses | % | 0 | 60 | 5 | 0 |
| `half-volley-loses` | All Shots: Contact | Hit Right After the Bounce: Loses | % | 0 | 60 | 5 | 0 |
| `rising-loses` | All Shots: Contact | Hit on the Rise: Loses | % | 0 | 60 | 5 | 0 |
| `forward-gains` | All Shots: Contact | Moving Into the Ball: Gains | % | 0 | 40 | 2 | 0 |
| `run-spread` | All Shots: Contact | Hit at Full Run: Spread | x | 1 | 4 | 0.1 | 1.3 |
| `run-loses` | All Shots: Contact | Hit at Full Run: Loses | % | 0 | 60 | 1 | 14 |
| `stumble-spread` | All Shots: Contact | Hit Falling Back: Spread | x | 1 | 4 | 0.1 | 1.5 |
| `stumble-loses` | All Shots: Contact | Hit Falling Back: Loses | % | 0 | 60 | 1 | 15 |
| `angle-from-deep` | All Shots: Court Position | Short Angle Left, 3 m Behind the Baseline | % | 0 | 100 | 5 | 30 |
| `closer-lower` | All Shots: Court Position | From the Service Line: Lower Over the Net | % | 0 | 90 | 5 | 45 |
| `slow-ball` | All Shots: Court Position | A Slow Ball, as It Is Met | km/h | 10 | 80 | 1 | 30 |
| `fast-ball` | All Shots: Court Position | A Fast Ball, as It Is Met | km/h | 20 | 100 | 1 | 48 |
| `away` | All Shots: Court Position | Aims Further From the Opponent By | cm | 0 | 200 | 10 | 0 |
| `baseline-margin` | All Shots: Court Position | Perfect Never Nearer to the Baseline | cm | 0 | 200 | 5 | 12 |
| `sideline-margin` | All Shots: Court Position | Perfect Never Nearer to the Sideline | cm | 0 | 200 | 5 | 24 |
| `run-speed` | Movement | Running Speed | % | 60 | 140 | 1 | 100 |
| `forward` | Movement | Speed Forward | % | 60 | 140 | 1 | 100 |
| `sideways` | Movement | Speed Sideways | % | 60 | 140 | 1 | 100 |
| `backward` | Movement | Speed Backward | % | 60 | 140 | 1 | 100 |
| `gets-going` | Movement | Slower to Get Going | % | 0 | 60 | 5 | 0 |
| `wrong-foot` | Movement | Slowed When Wrong-Footed | % | 0 | 100 | 5 | 0 |
| `recovery` | Movement | Speed Back to Position | % | 60 | 140 | 1 | 100 |
| `to-net` | Movement | Speed to the Net | % | 60 | 160 | 1 | 100 |
| `assist` | Movement | Assisted Movement Lasts | frames | 0 | 120 | 2 | 54 |
| `equal` | Ratings | Equal Players, No Talents | — | 0 | 1 | 1 | 0 |
| `skill-spread` | Ratings | Rating Tightens the Spread | % | 0 | 200 | 10 | 100 |
| `skill-timing` | Ratings | Rating Widens the Timing | % | 0 | 200 | 10 | 50 |
| `spin-by-rating` | Ratings | Rating Adds Spin | % | 0 | 200 | 10 | 0 |
| `slowest` | Ratings | Speed: Slow End, for Everybody - | % | 0 | 30 | 1 | 8 |
| `speed-by-rating` | Ratings | Speed: Fast End, Best Over Worst | % | 0 | 100 | 2 | 48 |
| `pressure` | Ratings | Rating Lost on a Game Point | % | 0 | 40 | 5 | 0 |
| `run-tires` | Stamina | Running Tires | % | 0 | 300 | 10 | 100 |
| `strokes-tire` | Stamina | Hard Movements Tire | % | 0 | 300 | 10 | 100 |
| `rests` | Stamina | Rest Between Points | % | 0 | 100 | 5 | 100 |
| `tired` | Stamina | Rating Lost When Exhausted | % | 0 | 80 | 5 | 30 |
| `tired-speed` | Stamina | Speed Lost When Exhausted | % | 0 | 50 | 5 | 0 |
| `perfect-luck` | Luck | Spread Left After Perfect Timing | % | 0 | 150 | 5 | 80 |
| `longest-miss` | Luck | Furthest From the Middle, in Spreads | x | 0.5 | 3 | 0.1 | 1.6 |
| `even-luck` | Luck | Scatters Evenly Instead of Bunching | % | 0 | 100 | 10 | 0 |
| `speed-luck` | Luck | Speed Varies | % | 0 | 200 | 10 | 100 |
| `net-luck` | Luck | Height Over the Net Varies | % | 0 | 200 | 10 | 100 |
| `cord` | Luck | Width of the Net Cord | cm | 0 | 10 | 0.5 | 2 |
| `court-bounce` | Court | Court: Bounce | % | 60 | 140 | 1 | 100 |
| `court-speed` | Court | Court: Speed Off the Ground | % | 70 | 130 | 1 | 100 |
| `court-kick` | Court | Sidespin Takes | % | 0 | 300 | 10 | 100 |
| `air` | Court | Air Resistance | % | 0 | 200 | 5 | 100 |
| `return-strokes` | Returns | Returns Are the Six Shots Too | — | 0 | 1 | 1 | 1 |
| `computer-clever` | The Computer | Looks for the Best Shot | % | 0 | 100 | 5 | 100 |
| `computer-timing` | The Computer | Off the Ideal Moment, Most Often Within | frames | 0 | 10 | 0.5 | 2 |
| `computer-varies` | The Computer | Takes the Second Best Now and Then | % | 0 | 30 | 1 | 3 |
| `computer-dares` | The Computer | Minds a Miss | % | 0 | 300 | 10 | 100 |
| `computer-net` | The Computer | Comes In Behind a Good Shot | % | 0 | 100 | 5 | 60 |
| `computer-reacts` | The Computer | Sees Where It Goes After | frames | 0 | 40 | 1 | 4 |

## serve

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Special strokes | Speed | % | 60 | 140 | 1 | 100 |
| `errors` | Special strokes | Errors | % | 0 | 300 | 10 | 100 |
| `forgives` | Special strokes | Timing Forgives | % | 50 | 300 | 10 | 100 |
| `deeper` | Special strokes | Deeper By | cm | -300 | 300 | 10 | 0 |
| `mistimed-deeper` | Special strokes | Badly Timed: Deeper By | cm | -400 | 400 | 10 | 0 |
| `lower` | Special strokes | Lower Over the Net | % | -60 | 80 | 5 | 0 |
| `bends` | Special strokes | Bends Aside and Kicks | % | 0 | 300 | 10 | 100 |
| `bounce` | Special strokes | Bounce Height | % | 50 | 150 | 1 | 100 |
| `skid` | Special strokes | Speed Off the Bounce | % | 50 | 130 | 1 | 100 |
| `answered` | Special strokes | Frames for a Perfect Answer to It | frames | 1 | 15 | 1 | 4 |

## second-serve

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Special strokes | Speed | % | 60 | 140 | 1 | 100 |
| `errors` | Special strokes | Errors | % | 0 | 300 | 10 | 100 |
| `forgives` | Special strokes | Timing Forgives | % | 50 | 300 | 10 | 100 |
| `deeper` | Special strokes | Deeper By | cm | -300 | 300 | 10 | 0 |
| `mistimed-deeper` | Special strokes | Badly Timed: Deeper By | cm | -400 | 400 | 10 | 0 |
| `lower` | Special strokes | Lower Over the Net | % | -60 | 80 | 5 | 0 |
| `bends` | Special strokes | Bends Aside and Kicks | % | 0 | 300 | 10 | 100 |
| `bounce` | Special strokes | Bounce Height | % | 50 | 150 | 1 | 100 |
| `skid` | Special strokes | Speed Off the Bounce | % | 50 | 130 | 1 | 100 |
| `answered` | Special strokes | Frames for a Perfect Answer to It | frames | 1 | 15 | 1 | 6 |

## return

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Special strokes | Speed | % | 60 | 140 | 1 | 80 |
| `errors` | Special strokes | Errors | % | 0 | 300 | 10 | 180 |
| `middle` | Special strokes | Less to the Side | % | 0 | 100 | 5 | 30 |

## volley

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Special strokes | Speed | % | 60 | 140 | 1 | 100 |
| `errors` | Special strokes | Errors | % | 0 | 300 | 10 | 100 |
| `forgives` | Special strokes | Timing Forgives | % | 50 | 300 | 10 | 100 |
| `deeper` | Special strokes | Deeper By | cm | -300 | 300 | 10 | 0 |
| `mistimed-deeper` | Special strokes | Badly Timed: Deeper By | cm | -400 | 400 | 10 | 0 |
| `lower` | Special strokes | Lower Over the Net | % | -60 | 80 | 5 | 0 |
| `bounce` | Special strokes | Bounce Height | % | 50 | 150 | 1 | 100 |
| `skid` | Special strokes | Speed Off the Bounce | % | 50 | 130 | 1 | 100 |
| `answered` | Special strokes | Frames for a Perfect Answer to It | frames | 1 | 15 | 1 | 5 |

## lob

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Special strokes | Speed | % | 60 | 140 | 1 | 100 |
| `errors` | Special strokes | Errors | % | 0 | 300 | 10 | 100 |
| `forgives` | Special strokes | Timing Forgives | % | 50 | 300 | 10 | 100 |
| `deeper` | Special strokes | Deeper By | cm | -300 | 300 | 10 | 0 |
| `mistimed-deeper` | Special strokes | Badly Timed: Deeper By | cm | -400 | 400 | 10 | -200 |
| `from-deep` | Special strokes | From 2 m Behind the Baseline: Deeper By | cm | -400 | 400 | 10 | 0 |
| `lower` | Special strokes | Lower Over the Net | % | -60 | 80 | 5 | 0 |
| `bounce` | Special strokes | Bounce Height | % | 50 | 150 | 1 | 100 |
| `skid` | Special strokes | Speed Off the Bounce | % | 50 | 130 | 1 | 100 |
| `answered` | Special strokes | Frames for a Perfect Answer to It | frames | 1 | 15 | 1 | 8 |

## drop

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Special strokes | Speed | % | 60 | 140 | 1 | 100 |
| `errors` | Special strokes | Errors | % | 0 | 300 | 10 | 100 |
| `forgives` | Special strokes | Timing Forgives | % | 50 | 300 | 10 | 100 |
| `deeper` | Special strokes | Deeper By | cm | -300 | 300 | 10 | 0 |
| `mistimed-deeper` | Special strokes | Badly Timed: Deeper By | cm | -400 | 400 | 10 | 260 |
| `from-deep` | Special strokes | From 2 m Behind the Baseline: Deeper By | cm | -400 | 400 | 10 | 200 |
| `lower` | Special strokes | Lower Over the Net | % | -60 | 80 | 5 | 0 |
| `bounce` | Special strokes | Bounce Height | % | 50 | 150 | 1 | 100 |
| `skid` | Special strokes | Speed Off the Bounce | % | 50 | 130 | 1 | 100 |
| `answered` | Special strokes | Frames for a Perfect Answer to It | frames | 1 | 15 | 1 | 8 |

## smash

| Field | Group | Effect | Unit | Min | Max | Step | Default |
|---|---|---|---|---|---|---|---|
| `speed` | Special strokes | Speed | % | 60 | 140 | 1 | 100 |
| `errors` | Special strokes | Errors | % | 0 | 300 | 10 | 100 |
| `forgives` | Special strokes | Timing Forgives | % | 50 | 300 | 10 | 100 |
| `deeper` | Special strokes | Deeper By | cm | -300 | 300 | 10 | 0 |
| `mistimed-deeper` | Special strokes | Badly Timed: Deeper By | cm | -400 | 400 | 10 | 0 |
| `lower` | Special strokes | Lower Over the Net | % | -60 | 80 | 5 | 0 |
| `bounce` | Special strokes | Bounce Height | % | 50 | 150 | 1 | 100 |
| `skid` | Special strokes | Speed Off the Bounce | % | 50 | 130 | 1 | 100 |

