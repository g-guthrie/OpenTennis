# V3 tennis tuning reference

**Codex • 50-frame build**  |  December 27, 2026  |  Source defaults, before saved overrides

Use **1–8** to change Codex, **9** to control the experiment, **10** for the original 660-field tuning factory, **11** for the playable Shot Lab, **12** for shared movement and player data, and **13** for changes still under consideration. The modes share names and parts of the engine. Their defaults and formulas differ. Adding their counts would double-count many concepts.

**Fast lookup**

| If you want to change… | Start here | Check for side effects |
| --- | --- | --- |
| Which balls earn power | §4 · stationary rate, movement curve, red threshold, reward split | Hold duration, actual charge at release, red and full frequency |
| How often a difficult ball produces Perfect | §5 · arrival pressure, stroke sensitivity, sitter rule, fatigue | Window size and actual grade by shot and incoming height |
| How much a mistimed ball costs | §5 and §7 · grade cost, directional bias, spread, pace and spin loss | Net, long, wide and attackable short replies separately |
| Where the average ball lands | §2 · intended target, then §6 · feasible flight | Aim → reachable target → actual landing, including misses |
| How tightly balls cluster | §7 · axis noise, pressure, accuracy, speed and spin variance | Side and depth percentiles, covariance and outliers |
| Whether a flat block beats a big serve | §3, §5–7 · Return blend, borrowed pace, time allowance, block cap and aim | Unanswered returns by serve direction and receiver side |
| Whether a player can reach a drop | §8 and §12 · rebound, skid, intercept and give-up conditions | Time to second bounce, reachable contacts, reply quality |
| Which shot counters another | §5 · Codex sensitivities, §10 · explicit Rally Lab pair tables | Same incoming ball, same dice, swapped sides, full point outcome |
| How net play, recovery or fatigue feels | §3, §8 and §12 · volley height, reach, exit, movement and stamina | Time to first step, pass, lob and next-ball outcomes |

**Contents**

- [1. Codex menu controls](#1-codex-menu-controls)
- [2. Shot selection and aim](#2-shot-selection-and-aim)
- [3. Player ratings and contact](#3-player-ratings-and-contact)
- [4. Preparation and charge](#4-preparation-and-charge)
- [5. Dynamic timing](#5-dynamic-timing)
- [6. Speed, spin and clearance](#6-speed-spin-and-clearance)
- [7. Placement and execution error](#7-placement-and-execution-error)
- [8. Bounce, pursuit and recovery](#8-bounce-pursuit-and-recovery)
- [9. Tuning factory controls](#9-tuning-factory-controls)
- [10. Rally Lab and all 660 fields](#10-rally-lab-and-all-660-fields)
- [11. Shot Lab and all 321 fields](#11-shot-lab-and-all-321-fields)
- [12. Shared engine and roster](#12-shared-engine-and-roster)
- [13. Experiments and design options](#13-experiments-and-design-options)

**Reading the tables.** At 60 Hz one tick is 16.67 ms. Depth is measured from the net into the opponent’s court. The baseline is 1,189 cm away and each singles line is 411 cm from center. Positive RPM denotes topspin. A negative release offset means early. A zero is a real setting. A dash indicates no separate value or unit. Numerical coefficients in §§2–8 are source settings unless §1 lists a slider. Observed speeds and landing distributions emerge from several controls working together.

## 1. Codex menu controls

The ten settings in **Settings → Codex** apply across profiles. The readout and CSV export are measurement tools. The values below come from the shipped settings and source defaults. A saved session can differ.

| Key | Menu setting | Default | Range / step | What changes |
| --- | --- | --- | --- | --- |
| `chargeFrames` | Full meter standing still | 50 ticks | 20–120 / 5 | Time to full while set. Blends toward a separate moving rate. |
| `redShare` | Reward earned in red | 50% | 20–80 / 5% | Share of the charge reward earned in the last fifth. Raising it moves benefit later. |
| `timing` | Dynamic timing | 100% | 0–200 / 10% | Scales deviation from a five-frame reference before fatigue. |
| `ceiling` | Perfect on a sitter | 21 frames | 9–25 / 2 | Easy-ball target and upper limit on span before fatigue. |
| `pace` | Launch speed | 100% | 80–120 / 2% | Scales requested speed before the cap and flight solve. |
| `spin` | Spin | 100% | 50–150 / 5% | Scales requested topspin and backspin before limits. |
| `scatter` | Execution error | 100% | 0–200 / 10% | Scales random errors and systematic timing biases. |
| `bounce` | Bounce height | 100% | 80–120 / 2% | Scales retained vertical velocity. Peak height responds nonlinearly. |
| `recovery` | Recovery advantage | 100% | 0–200 / 10% | Scales how much follow-through can be cut short. |
| `precision` | Full meter spread reduction | 20% | 0–50 / 5% | Maximum reduction of random execution noise at full charge. |

**Other menu modes.** New exposes standing fill, red bonus, fastest flat, power-topspin bounce, sitter ceiling, dynamic timing, height, tapped-flat borrowing and wrong-foot slowdown. New Simple exposes standing fill, red bonus, dynamic timing, power-flat height sensitivity, tap-flat corner targeting, tap-topspin angles, power-topspin bounce and low power slice. Original uses legacy rules. Each setting belongs to its own mode.

**Match context.** Record court surface, movement assist, game mode, player selection, equal-player setting where supported, server, side, first or second serve, and fatigue. Camera, ball highlight, bars, scoreboard and sound can affect a human playtest. They do not change the native launch coefficients.

## 2. Shot selection and aim

**The sequence** is button and direction → projected contact and preparation → release timing → actual contact and stroke capability → feasible clean flight → execution error → ball flight and bounce → recovery. The next player faces the resulting ball.

J, K and L request flat, topspin and slice. I requests lob and U requests drop. In single-player mode the default movement keys are arrows or WASD. Space approaches and H retreats. The first shot choice is retained. Aim locks at release or forced commitment. A later press cannot replace a committed release. Axis thresholds are ±0.35. Raw aim is read separately from assisted steering.

Serve takes priority, then smash, explicit lob or drop, volley, return, and finally ordinary tap or hold. Held and tapped returns or volleys use the same six compact profiles with different preparation and timing. Chip is the slice return. Moonball has no dedicated profile.

### Nine keyboard targets

Each cell gives **depth / distance from center in cm**. The sign follows left or right from the hitter’s perspective. Each left/right pair uses mirror geometry. Middle targets have zero lateral offset. These are starting points before adjustments.

| Profile | ↑ 8 | ↖ 7 / ↗ 9 | Neutral 5 | ← 4 / → 6 | ↓ 2 | ↙ 1 / ↘ 3 |
| --- | --- | --- | --- | --- | --- | --- |
| Finesse flat | 1090 | 1050 / 349 | 930 | 840 / 356 | 690 | 670 / 322 |
| Finesse topspin | 1000 | 955 / 320 | 870 | 730 / 340 | 580 | 550 / 346 |
| Finesse slice | 970 | 935 / 265 | 835 | 785 / 284 | 635 | 610 / 262 |
| Power flat | 1085 | 1045 / 310 | 960 | 895 / 320 | 770 | 755 / 282 |
| Power topspin | 1100 | 1070 / 296 | 960 | 875 / 307 | 710 | 675 / 306 |
| Power slice | 1065 | 1030 / 301 | 925 | 870 / 318 | 715 | 695 / 290 |
| Flat return · block | 1050 | 1010 / 314 | 913 | 865 / 321 | 735 | 710 / 275 |
| Topspin return · lift | 1020 | 975 / 299 | 876 | 786 / 311 | 650 | 610 / 320 |
| Slice return · chip | 945 | 920 / 244 | 805 | 748 / 264 | 580 | 530 / 251 |
| Flat volley · punch | 1045 | 985 / 325 | 840 | 775 / 346 | 515 | 452 / 305 |
| Topspin volley · dip | 932 | 890 / 300 | 740 | 685 / 338 | 405 | 365 / 342 |
| Slice volley · touch | 875 | 840 / 294 | 645 | 560 / 325 | 330 | 285 / 300 |
| Lob | 1100 | 1045 / 253 | 965 | 918 / 285 | 825 | 780 / 235 |
| Drop | 525 | 485 / 273 | 372 | 373 / 309 | 270 | 245 / 305 |
| Smash | 1035 | 1000 / 329 | 872 | 716 / 329 | 525 | 478 / 288 |

- **Serves** share a box center 202 cm to the relevant side. First serve depth is 505 ± 80 cm with a 151 cm lateral step. Second serve is 485 ± 58 cm with a 117 cm lateral step. The box mirrors by service side.
- **Short diagonals through chip** respond to court position, crosscourt geometry and stretch. Forward position scales over 550 cm from the baseline, limited to −0.6 through 1. Crosscourt opening starts 100 cm off center and ramps over 330 cm with weight 0.45. Full stretch removes the extra opening.
- **Angle multipliers** are 1 for finesse topspin, 0.22 for power flat and 0.48 for the other eligible shots. Per unit of opening, subtract 145 cm of depth and add 29 cm of width times that multiplier. Width caps at 386 cm.
- **Balance** pulls non-serve targets shorter by up to the smaller of 12% of depth or 110 cm, and narrows width by up to 22%. Skill influences achievable flight and precision. There is no separate skill offset in the raw nine-target table.
- **Readout** shows requested aim, physically reachable destination and actual landing. If the first two disagree, inspect pace, RPM and margin before changing dispersion.

### Which profile to tune first

The roles below are design goals. The tables give the current implementation. Test each goal on matched contacts before changing the other profiles.

| Intended role | Main controls | Failure to watch |
| --- | --- | --- |
| Finesse flat · redirect pace | Borrow, redirection cost, depth and lateral spread | Fast returns win without a rally |
| Finesse topspin · create angles | Short diagonal opening, RPM, margin and dispersion | Extreme angles from behind the baseline |
| Finesse slice · reset | Height tolerance, spin sensitivity, float and recovery | Safe resets repeatedly produce unattackable balls |
| Power flat · finish | Cap, borrowed speed, low net preference, early and late bias | Easy winners from low or stretched contacts |
| Power topspin · pressure | Base speed, red spin increment, kick, time and lift at reply | The sitter blend rewards slow high-spin arrivals |
| Power slice · keep it low | Skid, net preference, contact height and retained spin | Low risk without enough pressure to justify a hold |
| Returns · survive or counter | Block borrowing, chip forgiveness, lift, compact holds | Return winners on one serve-direction pairing |
| Net play · close space | Volley height, approach speed, exit, pass and lob reach | Unreachable volleys or automatic putaways |
| Drop and lob · punish position | Clearance-first solve, landing depth, bounce, pursuit | Repeating the same target beats an anticipating defender |

## 3. Player ratings and contact

| Context | Weight in Codex stroke skill | Other levers |
| --- | --- | --- |
| Groundstroke, ordinary lob or drop | 100% hitting wing | Forehand or backhand from the contact side |
| Serve | 100% Serve | Toss hold, serve type, first or second serve, service side |
| Returner | 50% Return + 50% wing | Returner status takes precedence in the rating blend |
| Volley or smash outside return | 70% Volley + 30% wing | Contact geometry and available animation |
| Movement | Speed and body geometry | Travel, reach, setup time and the meter through measured speed |
| Endurance | Stamina → vigor | Timing width, legs and recovery between points |

Weights apply to normalized skill. Codex assigns the same skill to its pace calculation. The separate Power rating and special talents remain in the roster for other modes. They provide no independent Codex shot bonus.

| Roster curve | Rating → normalized skill, interpolated |
| --- | --- |
| Forehand, Backhand | 30 → 0 · 60 → 0.30 · 80 → 0.75 · 100 → 1 |
| Return | 30 → 0 · 50 → 0.30 · 80 → 0.80 · 100 → 1 |
| Serve, Volley, Speed, Stamina | 30 → 0 · 50 → 0.20 · 80 → 0.80 · 100 → 1 |
| Legacy Power | 30 → 0 · 50 → 0.30 · 75 → 0.55 · 85 → 0.75 · 100 → 1 |

### Height, balance and spacing

Below 83 cm the low-ball factor ramps to maximum over 65 cm. The high-ball threshold is 141 cm on a forehand, 129 cm on a two-handed backhand and 111 cm on a one-handed backhand. It ramps over 68 cm. Multiply by the sensitivity for the chosen shot. Higher numbers mean a larger penalty.

| Shot | Low weight | High weight |
| --- | --- | --- |
| Finesse flat | 0.76 | 0.78 |
| Finesse topspin | 0.25 | 0.4 |
| Finesse slice | 0.12 | 0.15 |
| Power flat | 1 | 1 |
| Power topspin | 0.43 | 0.31 |
| Power slice | 0.22 | 0.66 |
| Flat return · block | 0.57 | 0.6 |
| Topspin return · lift | 0.19 | 0.38 |
| Slice return · chip | 0.1 | 0.12 |
| Lob | 0.18 | 0.18 |
| Drop | 0.18 | 0.75 |
| Volleys | Below 104 cm over 85 cm | — |
| Smash | Below 187 cm over 100 cm | — |
| Serves | — | — |

- **Jam** starts inside 46 cm of lateral room and reaches maximum at 8 cm. The release forecast accounts for lateral movement.
- **Stumble** takes the worse of running backward and still being wrong-footed. Backward speed ramps from 0.3 to 3 m/s. **Balance cost** takes the worse of stumble and stretch.
- **Timing** uses the projected meeting. **Physical execution** reads contact again at impact. Height changes both. A shorter meter cannot correct a high one-handed backhand.

## 4. Preparation and charge

The first 11 held ticks still qualify as finesse. A longer press selects a held stroke. Charge accrues from the first down tick. The first release locks the meter. A new ball resets it. Moving faster slows accrual without draining existing charge. Stamina has no separate charge multiplier.

| Feet m/s | 0–0.5 | 1 | 1.5 | 2 | 2.5 | 3 | 4 | 5+ |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| % of meter per tick at default | 2.000 | 1.900 | 1.167 | 0.400 | 0.160 | 0.067 | 0.027 | 0.013 |

Interpolate between knots. Let S = 1 / standing ticks and M = 1 / 75. Rates are S, 0.95S, 0.35(S + M), 0.30M, 0.12M, 0.05M, 0.02M and 0.01M. The standing slider has no direct effect at 2 m/s or faster.

| Meter | 0% | 20% | 40% | 60% | 80% | 90% | 100% |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Stationary ticks | 0 | 10 | 20 | 30 | 40 | 45 | 50 |
| Reward earned | 0% | 12.5% | 25% | 37.5% | 50% | 75% | 100% |
| Random noise reduction on eligible shots | 0% | 2.5% | 5% | 7.5% | 10% | 15% | 20% |

The ring closes at 80%. Ordinary progress is charge divided by 0.8, clipped to 0–1. Red progress starts at 0.8 and reaches 1 at full. Weight the two by 1 minus red share and red share. This reward governs additional pace and reduced random error. Spin has separate ordinary and red increments. The existing power profile already supplies the zero-charge base.

## 5. Dynamic timing

Codex grades a signed release against the ball the player is facing. The human ideal is the smaller of 20 ticks before projected contact or half the available incoming time. A previous opponent grade, an aim key and a shot-name matchup bonus are absent from the Codex timing formula. The current stroke selects how incoming physics is weighted.

For each ramp below, the factor starts at zero and reaches one at the second endpoint. Multiply by the weight and subtract from the available span. Reductions below apply to the named strokes.

| Input | Ramp or source | Frames of pressure at full weight |
| --- | --- | --- |
| Incoming pace | 38 → 93 km/h at meeting | 2.10 · volleys 0.85 · flat block or chip 1.20 |
| Time pressure | 68 → 29 ticks available | 1.75 · volleys 0.55 · flat block or chip 0.95 |
| Height | §3 sensitivity | 1.55 × height cost |
| Vertical speed | Absolute rise or fall 1 → 6 m/s | 0.85 · volleys 0.15 |
| Fresh bounce | 10 → 0 ticks since bounce | 0.95 · pre-bounce reads use 99 ticks |
| Jammed contact | 46 → 8 cm lateral room | 1.20 |
| Feet | 1.25 → 5.5 m/s | 1.10 |
| Off balance | Max of stretch and stumble | 2.30 |
| Incoming topspin | Negative lift magnitude 0.035 → 0.205 | 1.85 flat, power flat and block · 0.18 finesse slice and chip · 0.91 otherwise |
| Incoming backspin | Positive lift 0.035 → 0.185 | 0.25 finesse slice and chip · 0.42 finesse topspin · 1.12 otherwise |

**Base span** is 7.9 + stroke allowance + 2.5 × (skill − 0.65) − pressure. Finesse slice and chip get +1.35, finesse topspin +0.65, drop −0.85 and power groundstrokes −0.80. Other profiles start at zero allowance. Returns add 1.40. Held returns and volleys subtract 1.10.

**Easy ball.** Blend the base toward the sitter ceiling. Multiply the speed factor (44 → 28 km/h), time factor (67 → 89 ticks), remaining balance or foot-speed allowance using the worse of the two, and remaining height, spacing, vertical-speed and bounce allowances. Each remaining allowance is 1 minus the cost. The blend has no explicit spin or fatigue input. A slow, spinning ball can still receive a generous window. A smash uses time from 58 → 95 ticks, remaining balance and height only.

**Serves.** Replace the incoming-ball calculation with 4.5 + 2.5 × (Serve skill − 0.65) + 1.8 on second serve. Human serve timing converts the native toss timing to an estimated frame offset using a factor of 20.

**Final span.** Scale the deviation from five by Dynamic timing, clamp between zero and the ceiling, then multiply by the interpolated vigor factor. At zero Dynamic timing, fatigue still applies.

| Vigor | 0% | 10% | 25% | 50% | 75% | 100% |
| --- | --- | --- | --- | --- | --- | --- |
| Timing span retained | 33% | 45% | 67% | 89% | 100% | 100% |

**Grade bands.** Perfect half-width is (final span − 1) / 2. A negative value removes Perfect. Count whole release ticks inside the interval for the displayed opportunity. Good extends beyond the nonnegative edge by 2.1 + 0.16 × min(span, 8) − 1.25 × sitter × dynamic, with a floor of 1.2. Serve extension is 3. Very Good extends 46% of that distance.

**Execution cost.** Inside Perfect, cost is 0.025 × absolute offset / max(Perfect half-width, 1). With no Perfect, the center floor is 0.025 + 0.15 × the amount the half-width fell below zero. The next bands interpolate to 0.13 at the Very Good edge and 0.34 at the Good edge. Five additional ticks take cost to 1. Early and late bias then comes from the profile in §7. The displayed grade alone does not determine the miss.

## 6. Speed, spin and clearance

Each row is a separate source profile. Base and cap are nominal km/h, rounded to two decimals where authored in mph. Borrow is the fraction of arrival speed before redirection. The two net columns are clean preferences in cm. Post-error balls can clip the net, go long or clear the preferred band.

| Shot | Base | Cap | Cap mph | Base RPM | Borrow | Net min | Net high |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Finesse flat | 107.83 | 141.62 | 88 | 1200 | 40% | 23 | 79 |
| Finesse topspin | 120 | 154 | 95.7 | 3050 | 8.5% | 58 | 138 |
| Finesse slice | 87 | 116 | 72.1 | -2060 | 10% | 34 | 106 |
| Power flat | 122.31 | 162.54 | 101 | 1230 | 20% | 12 | 63 |
| Power topspin | 117.48 | 136.79 | 85 | 3300 | 0% | 80 | 137 |
| Power slice | 94.95 | 119.09 | 74 | -2150 | 4% | 21 | 65 |
| Flat return · block | 88 | 150 | 93.2 | 1430 | 46% | 19 | 91 |
| Topspin return · lift | 104 | 149 | 92.6 | 2540 | 22% | 19 | 138 |
| Slice return · chip | 73 | 111 | 69 | -1740 | 21% | 34 | 96 |
| Flat volley · punch | 83 | 137 | 85.1 | -690 | 33% | 19 | 98 |
| Topspin volley · dip | 83 | 133 | 82.6 | 1330 | 23% | 19 | 108 |
| Slice volley · touch | 58 | 105 | 65.2 | -1320 | 18% | 19 | 100 |
| Lob | 88 | 122 | 75.8 | 1530 | 2% | 320 | — |
| Drop | 59 | 95 | 59 | -1760 | 4% | 19 | — |
| Smash | 144 | 186 | 115.6 | 720 | 0% | 19 | 90 |
| Flat serve | 181 | 223 | 138.6 | 1060 | 0% | 15 / 31 | — |
| Kick serve | 155 | 193 | 119.9 | 3250 | 0% | 15 / 31 | — |
| Slice serve | 165 | 202 | 125.5 | 1240 | 0% | 15 / 31 | — |

### Power gains

| Power profile | Added speed at full | RPM to ring | Extra RPM in red |
| --- | --- | --- | --- |
| Power flat | 16 mph | 210 | 210 |
| Power topspin | 12 mph | 520 | 430 |
| Power slice | 12 mph | -230 | -230 |

- **Skill reference.** Power groundstrokes and finesse flat use skill − 1. Others use skill − 0.65. Scale speed potential by 1 + 0.24 × that difference and spin by 1 + 0.33 × it.
- **Contact.** Speed multiplies by (1 − 0.39 × height cost) and (1 − 0.14 × balance cost − 0.06 × jam). Spin multiplies by 1 − 0.19 × height cost.
- **Compact holds.** Return and volley speed starts at 0.95 of base for a hold, adding 0.16 by ring closure and 0.08 in red. A tap uses 1. Serve factor is 0.81 + 0.19 × toss hold, multiplied by 0.83 for second serve. Second serves multiply spin by 1.24.
- **Borrowing.** Redirection ramps over 0.12–0.58 radians of angular difference and removes up to 35% of borrowed speed. Borrowed pace is added after the contact multiplier. Finesse flat adds 25 RPM per borrowed mph up to 21 mph.
- **Distance.** Except serves, lob and smash, requested speed scales by the square root of shot length divided by 2,170 cm. Limits are 0.64 to 1 for power and finesse flat and 0.64 to 1.045 for others. Requested speed floors at 42 km/h. Non-power caps taper by up to 9% between 2,950 and 4,800 absolute RPM.
- **Spin envelope.** Clean spin clamps to −3,450 through +4,800 RPM. Executed spin clamps to −3,600 through +4,900. Side components before handedness are +1,450 for slice serve, −520 for kick and +290 for power slice. The bend changes sign for left-handers.
- **Feasibility.** The solver chooses the lower playable arc. It can trade pace for net clearance. Lob and drop solve for margin directly. An excessively high arc can pull the target in, up to six corrections of at most 82 cm each, with a 480 cm depth floor for that correction. These preferences do not define observed clearance percentiles.
- **Flight.** Drag is 0.037. Lift uses 85% of launch speed converted to m/s, a surface-speed coefficient of 0.00345575 per RPM and force scale 0.00207. The net profile, ball radius and court lines affect clearance and calls. After launch error, forward physics determines the landing without recentering it. A negative gap or failure to cross is a net miss. A gap below 2 cm after that check enters the cord branch.

## 7. Placement and execution error

Codex generates the landing cloud through launch variation. Vertical and lateral table entries are divided by 1,000 to produce radians. Early and late give signed vertical bias at maximum cost and default scatter. The last two columns are fractions subtracted at that cost. A negative loss adds speed.

| Profile | Vertical | Lateral | Early | Late | Speed loss | Spin loss |
| --- | --- | --- | --- | --- | --- | --- |
| Finesse flat | 4 | 8 | 34 | -28 | 0.12 | 0.08 |
| Finesse topspin | 5 | 11 | 8 | -7 | 0.21 | 0.08 |
| Finesse slice | 6 | 13 | 45 | 19 | 0.19 | 0.65 |
| Power flat | 6.8 | 12 | 63 | -46 | 0.12 | 0.18 |
| Power topspin | 6.1 | 12 | 18 | -10 | 0.23 | 0.46 |
| Power slice | 5.4 | 12 | 28 | -29 | 0.12 | 0.39 |
| Flat return · block | 5.5 | 12 | 38 | -28 | 0.13 | 0.12 |
| Topspin return · lift | 6 | 14 | 14 | -10 | 0.18 | 0.2 |
| Slice return · chip | 6.2 | 14 | 39 | 13 | 0.17 | 0.54 |
| Flat volley · punch | 8.5 | 16 | 44 | -35 | 0.2 | 0.18 |
| Topspin volley · dip | 8 | 16 | 21 | -12 | 0.19 | 0.24 |
| Slice volley · touch | 9 | 17 | 40 | 16 | 0.11 | 0.54 |
| Lob | 8 | 15 | 32 | -18 | 0.19 | 0.33 |
| Drop | 6 | 13 | 49 | 25 | -0.07 | 0.63 |
| Smash | 7.8 | 14 | 55 | -36 | 0.12 | 0.1 |
| Flat serve | 4 | 12 | 28 | -33 | 0.08 | 0.19 |
| Kick serve | 4.8 | 13 | 18 | -20 | 0.08 | 0.22 |
| Slice serve | 4.4 | 13 | 24 | -23 | 0.09 | 0.24 |

- **Random shape.** Each independent bell draw sums six uniform values from −0.5 to +0.5 and scales by √2. Vertical, horizontal, speed and independent spin are drawn separately. The spin draw combines 0.35 × speed draw with 0.93675 × independent spin draw.
- **Directional risk.** Start at 1. Add 0.42 × redirect, 0.70 × balance cost, 0.34 × jam and 0.38 × height cost. Subtract 0.47 × (skill − 0.65). Second serve scales this by 0.64.
- **Placement pressure.** Lateral spread grows by up to 22% as width rises from 225 to 360 cm. Vertical spread grows by up to 20% as depth rises from 925 to 1,105 cm. Extreme aim has no direct timing tax.
- **Angular spread.** Multiply the profile noise by directional risk, remaining meter noise, global scatter and (0.64 + 2.25 × timing cost). Add early or late vertical bias separately, scaled by timing cost and scatter. Full charge reduces random noise for power groundstrokes and held compact shots. It leaves directional timing bias intact.
- **Pace and RPM.** The speed noise coefficient is 0.033 × (0.75 + cost). Spin uses 0.048 × (0.70 + cost). Each random term scales with remaining meter noise. Subtract the corresponding loss × cost, scale the total change by scatter, then add 1. Speed factor clamps to 0.50–1.16 and spin to 0.10–1.20. The speed cap still applies.
- **Measure** the median, 10th and 90th percentiles and joint depth/width distribution for each aim, timing band, charge bucket and wing. Report misses with their own denominators. A narrow in-court cluster can hide a high error rate.

## 8. Bounce, pursuit and recovery

Vertical retention controls upward velocity. Horizontal retention controls speed across the court. Recovery is the source coefficient for earlier movement after the hit. Hard-court values below assume the default global bounce setting.

| Shot | Vertical offset | Vertical retained | Skid offset | Horizontal retained | Recovery |
| --- | --- | --- | --- | --- | --- |
| Finesse flat | 0 | 0.785 | 0.01 | 0.775 | 0.22 |
| Finesse topspin | 0.073 | 0.858 | 0 | 0.765 | 0.19 |
| Finesse slice | 0.075 | 0.86 | -0.03 | 0.735 | 0.19 |
| Power flat | 0 | 0.785 | 0.02 | 0.785 | 0.04 |
| Power topspin | 0.135 | 0.92 | 0 | 0.765 | 0.07 |
| Power slice | 0.045 | 0.83 | 0.045 | 0.81 | 0.1 |
| Flat return · block | 0 | 0.785 | 0.01 | 0.775 | 0.24 |
| Topspin return · lift | 0.04 | 0.825 | 0 | 0.765 | 0.18 |
| Slice return · chip | 0.035 | 0.82 | -0.03 | 0.735 | 0.26 |
| Flat volley · punch | -0.06 | 0.725 | 0.02 | 0.785 | 0.25 |
| Topspin volley · dip | 0.01 | 0.795 | 0 | 0.765 | 0.18 |
| Slice volley · touch | -0.1 | 0.685 | -0.1 | 0.665 | 0.24 |
| Lob | 0.05 | 0.835 | 0 | 0.765 | 0.1 |
| Drop | -0.18 | 0.605 | -0.24 | 0.525 | 0.17 |
| Smash | 0.03 | 0.815 | 0.06 | 0.825 | 0.04 |
| Flat serve | 0 | 0.785 | 0.03 | 0.795 | 0 |
| Kick serve | 0.11 | 0.895 | 0 | 0.765 | 0 |
| Slice serve | -0.05 | 0.735 | 0.01 | 0.775 | 0 |

- **Surface.** Add 0.035 vertical on clay before the global vertical multiplier. Subtract 0.045 horizontal on clay. Vertical retention clamps to 0.42–0.99 and horizontal to 0.46–0.88. Spin retention is 0.36 on hard court and 0.43 on clay. Side force turns the bounce using a 0.42 factor. Outgoing speed caps at 98% of incoming speed.
- **Footwork.** Assisted pursuit starts from at least 1,128 cm behind the net on the player’s side, lasts up to 54 ticks and stops inside 60 cm of the chosen position. It targets 70 cm beside the ball. Net approach overrides assistance. Stick dead zone is 0.40. Reach, swing availability, pull-up and stopping rules are separate.
- **Giving up.** The running check begins after 40 run ticks. An expired chosen intercept or a required speed above 10 m/s after the reach allowance can cause a miss before the second bounce. The idle-input threshold is 600 ticks. See §12 for the individual keys.
- **Wrong-footing.** Direction and movement at the opponent’s hit determine severity. After turning, maximum movement slowdown is 45% for the first 12 ticks, tapering to zero at 24. The separate balance cost remains through tick 20 and fades to zero by tick 55.
- **Follow-through.** Profile recovery × global recovery × (1 − 0.72 × balance cost) × (1 − 0.50 × timing cost) determines the early exit allowance. Animation restrictions still apply.
- **Stamina.** Stroke effort adds 0.12 + 0.84 × load + 0.18 × clipped foot speed / 5, with the speed fraction capped at 1. Running, exertion, match length, rests and the Stamina rating determine remaining vigor. Vigor affects timing and movement. The shot formula has no separate direct fatigue reduction to launch speed.

## 9. Tuning factory controls

**Experiment controls** change the sample or the simulated players. Keep them separate from balance changes. The following defaults are from the 660-field factory interface. The Codex studies use a separate native driver with the same standard timing model and per-run overrides. The original factory defaults to a fixed flat return. The controlled Codex comparison used a deep-middle finesse topspin return.

### Point setup

| Field | Default | Range | What it controls |
| --- | --- | --- | --- |
| `a` | 0 | 0 to 24 | Server roster index |
| `b` | 0 | 0 to 24 | Receiver roster index |
| `serve` | 0 | 0 to 2 | 0 flat, 1 kick, 2 slice |
| `direction` | 0 | -1 to 1 | Lateral serve direction |
| `ad` | 0 | 0 to 1 | Deuce or ad side |
| `release` | 138 | 90 to 190 | Serve release tick |
| `clay` | 0 | 0 to 1 | Hard or clay |
| `cap` | 80 | 2 to 320 | Decision limit |
| `serveSeed` | 7 | 1 to 2147483647 | Opening serve seed |
| `follow` | 0 | 0 to 1 | Follow serve to net |
| `fixedReturn` | 0 | -1 to 7 | −1 lets the policy choose, 0–7 force a return request |
| `second` | 0 | 0 to 1 | First or second serve |

### Each simulated player

| Field | Default | Range | What it controls |
| --- | --- | --- | --- |
| `policy` | 8 | 0 to 15 | Decision policy index |
| `target` | 10 | 0 to 10 | 0 varied, 1–9 keypad, 10 open corner |
| `lag` | 5 | 1 to 32 | Decision lag in ticks |
| `aim` | 8 | 0 to 32 | Ticks before release when steering switches to aim |
| `depth` | 1280 | 250 to 1800 | Recovery target in cm from net |
| `center` | 3.4 | 0 to 12 | Early and late peak distance in ticks |
| `sigma` | 1.45 | 0 to 8 | Timing standard deviation |
| `bias` | 0 | -10 to 10 | Signed release bias |
| `late` | 0.5 | 0 to 1 | Probability of the late peak |
| `lapse` | 0.02 | 0 to 1 | Large-error probability |
| `tail` | 6 | 0 to 17 | Additional ticks on a lapse |
| `drift` | 0.3 | 0 to 4 | Size of correlated timing drift |
| `noise` | 1 | 0 to 8 | Decision-score noise |

### Rally Lab preview inputs

| Field | Default | Range | What it controls |
| --- | --- | --- | --- |
| `depth` | 1249 | 250 to 1800 | Origin depth |
| `side` | 100 | -700 to 700 | Origin lateral position |
| `height` | 105 | 10 to 255 | Contact height |
| `meter` | 0.8 | 0 to 1 | Charge |
| `incoming` | 45 | 0 to 165 | Incoming speed |
| `cost` | 0 | -1 to 1 | Signed execution input |
| `skill` | 76 | 0 to 100 | Skill rating |
| `power` | 80 | 0 to 100 | Power rating |
| `vigor` | 1 | 0 to 1 | Vigor |
| `stretch` | 0 | 0 to 1 | Stretch |
| `running` | 0 | 0 to 1 | Running |
| `stumble` | 0 | 0 to 1 | Stumble |
| `precision` | 1 | 0 to 1 | Precision input |
| `wing` | 0 | 0 to 2 | Wing selector |

**Other comparisons.** Each seat can override forehand, backhand, power, speed, stamina, return, serve and volley. −1 retains the roster. Swap sides and repeat identical seeds. The Codex driver also supports tactical policy 16, replay prefixes and a choice of timing distributions. Drift carries 0.74 of its previous value with new noise weighted by 0.673. The simulated error is rounded and clipped to ±17 ticks. A player chooses a shot and target before the draw. Measure the actual release as well as the requested offset. The simulation uses nine aim zones but can steer continuously while traveling.

**In-game CPU.** Its separate release model uses opposing peaks at ±(4.6 − 1.95 × skill), six uniform draws from −1 to 1, and a 2% chance of six more ticks away from center. Policy, decision delay, approach tendency and recovery are separate from this timing model.

**Comparison outputs.** Track attempts and forced conversions, preparation time, charge, red/full frequency, target and actual depth, landing width, miss direction, launch and arrival speeds, RPM, net clearance, time to first and second bounces, peak height, contact height, grade and release error. Also track replies reached, weak replies, net approaches, winners, errors, points won after each pattern, rally length and unresolved points. Compare like-for-like opportunities. A shot selected only on floaters will look unusually strong.

## 10. Rally Lab and all 660 fields

**330 per-shot values + 180 matchup cells + 94 shared settings + 56 additional stroke settings = 660.** These are the defaults exported by the pinned Rally Lab runner. This is the earlier tuning factory. Its explicit matchup cells do not drive Codex.

**Column key for §§10–11**

| Code | Stroke | Exact scope |
| --- | --- | --- |
| FF | Finesse flat | `tap-flat` |
| FT | Finesse topspin | `tap-topspin` |
| FS | Finesse slice | `tap-slice` |
| PF | Power flat | `held-flat` |
| PT | Power topspin | `held-topspin` |
| PS | Power slice | `held-slice` |

A field is identified by its scope and name separated by a space, such as `held-topspin spin`. The number in the shot column is its default. The `follows` setting selects the dependent flight variable. 0 solves for speed, 1 for clearance and 2 for spin. Under speed-follows the speed field mainly seeds the solver. A 100% multiplier typically preserves the underlying quantity. A zero additive bonus preserves the base. Use an appropriate scenario when testing conditional fields.

### Individual shot fields · 330

**Speed and Flight**

| Field | Effect | Unit | Min–max / step | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `speed` | Speed | km/h | 60–180 / 1 | 104 | 104 | 92 | 128 | 115 | 108 |
| `most-speed` | Never Faster Than | km/h | 80–250 / 5 | 185 | 185 | 185 | 185 | 185 | 185 |
| `speed-gains` | Extra Strength Into Speed | % | 0–300 / 10 | 80 | 50 | 60 | 70 | 50 | 60 |
| `clearance` | Over the Net | cm | 5–300 / 5 | 140 | 172 | 88 | 50 | 128 | 42 |
| `short-clearance` | Over the Net, Aimed Short | cm | 5–300 / 5 | 55 | 70 | 60 | 40 | 80 | 28 |
| `spread-clearance` | Height Over the Net Varies | cm | 0–60 / 0.5 | 5 | 8 | 8 | 6 | 7 | 4.5 |
| `follows` | What Follows From the Rest | — | 0–2 / 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `borrows` | Takes of Their Speed | % | 0–80 / 1 | 41 | 0 | 5 | 0 | 0 | 0 |

**Spin and Bounce**

| Field | Effect | Unit | Min–max / step | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `spin` | Topspin (Below 0 — Slice) | rpm | -5500–5500 / 50 | 1200 | 2700 | -2400 | 1100 | 3200 | -3000 |
| `spin-gains` | Extra Strength Into Spin | % | 0–600 / 10 | 50 | 400 | 300 | 100 | 380 | 250 |
| `sidespin` | Sidespin, Bending Outward | rpm | -3000–3000 / 50 | 0 | 0 | 0 | 0 | 0 | 0 |
| `side-kick` | Kicks Aside Off the Bounce | % | 0–300 / 10 | 100 | 100 | 100 | 100 | 100 | 100 |
| `bounce` | Bounce Height | % | 50–150 / 1 | 100 | 100 | 80 | 100 | 110 | 76 |
| `skid` | Speed Off the Bounce | % | 70–130 / 1 | 100 | 100 | 100 | 100 | 100 | 105 |
| `spin-kept` | Spin Kept After the Bounce | % | 0–200 / 5 | 100 | 100 | 100 | 100 | 100 | 100 |

**Where It Comes Down**

| Field | Effect | Unit | Min–max / step | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `deep-depth` | Aimed Deep — Depth | cm | 700–1185 / 5 | 1130 | 1035 | 1025 | 1080 | 1125 | 1105 |
| `deep-side` | Aimed Deep — Side | cm | 0–405 / 5 | 360 | 356 | 305 | 328 | 315 | 335 |
| `middle-depth` | Aimed Sideways — Depth | cm | 400–1185 / 5 | 930 | 800 | 900 | 900 | 930 | 930 |
| `middle-side` | Aimed Sideways — Side | cm | 0–405 / 5 | 370 | 370 | 300 | 335 | 320 | 340 |
| `short-depth` | Aimed Short — Depth | cm | 250–1000 / 5 | 485 | 325 | 560 | 615 | 500 | 525 |
| `short-side` | Aimed Short — Side | cm | 0–405 / 5 | 345 | 375 | 300 | 320 | 330 | 325 |
| `free-depth` | No Direction Pressed — Depth | cm | 400–1185 / 5 | 1030 | 917 | 962 | 990 | 1027 | 1017 |
| `wide-short` | Deep and Wide — Shorter By | cm | 0–400 / 10 | 0 | 0 | 0 | 0 | 0 | 0 |

**How Tightly It Clusters**

| Field | Effect | Unit | Min–max / step | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `spread-depth` | Spread in Depth | cm | 0–250 / 5 | 12 | 25 | 25 | 15 | 15 | 15 |
| `spread-side` | Spread to the Sides | cm | 0–200 / 5 | 20 | 30 | 45 | 34 | 38 | 34 |
| `short-spread` | Spread When Aimed Short | % | 30–250 / 5 | 110 | 40 | 100 | 150 | 150 | 120 |
| `slow-spread` | Spread Off a Slow Ball | x | 1–4 / 0.1 | 2.4 | 1 | 1 | 1 | 1 | 1 |
| `cross-spread` | Across the Court — Spread | x | 0.3–3 / 0.1 | 1 | 1 | 1 | 1 | 1 | 1 |
| `line-spread` | Down the Line — Spread | x | 0.3–3 / 0.1 | 1 | 1 | 1 | 1 | 1 | 1 |
| `change-spread` | Sent Another Way Than It Came — Spread | x | 0.3–3 / 0.1 | 1 | 1 | 1 | 1 | 1 | 1 |

**Timing**

| Field | Effect | Unit | Min–max / step | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `own-frames` | Perfect Frames, More or Fewer | — | -4–8 / 0.5 | 0 | 0 | 0 | 0 | 0 | 0 |

**Meter**

| Field | Effect | Unit | Min–max / step | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `charge-rate` | Meter Fills | % | 30–300 / 5 | 100 | 100 | 100 | 100 | 100 | 100 |
| `empty` | Meter Empty — Strength | % | 50–100 / 1 | 100 | 100 | 100 | 86 | 82 | 80 |
| `empty-short` | Meter Empty — Shorter By | cm | 0–400 / 10 | 0 | 0 | 0 | 150 | 150 | 150 |
| `empty-spread` | Meter Empty — Spread | x | 1–4 / 0.1 | 1 | 1 | 1 | 1.9 | 1.9 | 1.8 |
| `empty-spin` | Meter Empty — Loses Spin | % | 0–80 / 5 | 0 | 0 | 0 | 0 | 0 | 0 |

**Contact**

| Field | Effect | Unit | Min–max / step | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `loses-low` | Loses at 25 cm | % | 0–60 / 1 | 8 | 4 | 0 | 34 | 12 | 0 |
| `loses-high` | Loses at 2 m | % | 0–60 / 1 | 36 | 46 | 3 | 36 | 10 | 58 |
| `loses-stretched` | Loses at Full Stretch | % | 0–60 / 1 | 16 | 16 | 6 | 30 | 26 | 24 |
| `hard-spin` | Bad Height — Loses Spin | % | 0–100 / 5 | 0 | 0 | 0 | 0 | 0 | 0 |
| `least-strength` | Never Weaker Than | % | 0–100 / 5 | 0 | 0 | 0 | 0 | 0 | 0 |

**How It Fails**

| Field | Effect | Unit | Min–max / step | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `mistimed-spread` | Mistimed — Spread | x | 1–8 / 0.1 | 3.3 | 5.2 | 4 | 3.6 | 4.2 | 4 |
| `mistimed-strength` | Mistimed — Loses | % | 0–60 / 1 | 14 | 18 | 14 | 9 | 20 | 13 |
| `mistimed-spin` | Mistimed — Loses Spin | % | 0–100 / 5 | 0 | 10 | 60 | 0 | 35 | 45 |
| `mistimed-short` | Mistimed — Shorter By | cm | -200–500 / 10 | 0 | 0 | 0 | 0 | 0 | 0 |
| `mistimed-middle` | Mistimed — To the Middle | % | 0–100 / 5 | 25 | 50 | 50 | 15 | 40 | 40 |
| `mistimed-wide` | Mistimed — Wider By | cm | 0–300 / 10 | 0 | 0 | 0 | 0 | 0 | 0 |
| `mistimed-high` | Mistimed — Floats Higher By | cm | 0–300 / 2 | 0 | 0 | 110 | 0 | 0 | 40 |
| `early-long` | Too Early — Higher Over the Net | cm | 0–300 / 2 | 56 | 14 | 10 | 72 | 22 | 30 |
| `late-low` | Too Late — Lower Over the Net | cm | 0–150 / 2 | 62 | 30 | 10 | 70 | 34 | 30 |
| `frames-it` | Worst Timing — Hits the Frame | % | 0–100 / 5 | 0 | 0 | 0 | 0 | 0 | 0 |
| `run-short` | On the Run or Stretched — Shorter By | cm | 0–600 / 10 | 200 | 150 | 200 | 200 | 200 | 200 |
| `run-middle` | On the Run or Stretched — To the Middle | % | 0–100 / 5 | 40 | 30 | 60 | 45 | 35 | 50 |

**Feet and Breath After It**

| Field | Effect | Unit | Min–max / step | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `recovers` | Feet Free Sooner After It | % | 0–60 / 5 | 0 | 0 | 0 | 0 | 0 | 0 |
| `tires` | Stroke fatigue | % | 0–300 / 10 | 100 | 100 | 100 | 100 | 100 | 100 |

### Matchups · 180

Read **your reply down the left** and **the incoming shot across the top**. Combine the reply scope, one space, the prefix and the incoming scope. For example, `tap-flat meets-held-topspin` controls the base Perfect window for a finesse flat against power topspin. Each cell is one field.

**Perfect window in frames** · `meets-` · frames · 1–19 / 1

| Reply ↓ / incoming → | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- |
| FF | 6 | 5 | 4 | 7 | 3 | 3 |
| FT | 6 | 5 | 8 | 5 | 2 | 7 |
| FS | 7 | 5 | 5 | 7 | 7 | 5 |
| PF | 6 | 5 | 6 | 3 | 2 | 4 |
| PT | 6 | 7 | 5 | 5 | 4 | 5 |
| PS | 6 | 5 | 5 | 5 | 3 | 5 |

**Precision multiplier** · `against-` · % · 50–250 / 5

| Reply ↓ / incoming → | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- |
| FF | 100 | 100 | 90 | 120 | 95 | 95 |
| FT | 100 | 100 | 115 | 100 | 95 | 115 |
| FS | 110 | 100 | 100 | 100 | 110 | 100 |
| PF | 90 | 100 | 100 | 95 | 95 | 90 |
| PT | 100 | 115 | 95 | 100 | 100 | 100 |
| PS | 100 | 100 | 100 | 105 | 95 | 100 |

**Strength multiplier** · `strength-` · % · 50–150 / 1

| Reply ↓ / incoming → | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- |
| FF | 100 | 100 | 100 | 100 | 100 | 100 |
| FT | 100 | 100 | 100 | 100 | 100 | 100 |
| FS | 100 | 100 | 100 | 100 | 100 | 100 |
| PF | 100 | 100 | 100 | 100 | 100 | 100 |
| PT | 100 | 100 | 100 | 100 | 100 | 100 |
| PS | 100 | 100 | 100 | 100 | 100 | 100 |

**Height penalty relief** · `calm-` · % · 0–100 / 5

| Reply ↓ / incoming → | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- |
| FF | 0 | 0 | 0 | 0 | 0 | 0 |
| FT | 0 | 0 | 0 | 0 | 0 | 0 |
| FS | 0 | 0 | 0 | 0 | 0 | 0 |
| PF | 0 | 0 | 0 | 0 | 0 | 0 |
| PT | 0 | 0 | 0 | 0 | 0 | 0 |
| PS | 0 | 0 | 0 | 0 | 0 | 0 |

**Extra pace borrowed** · `takes-` · % · 0–60 / 1

| Reply ↓ / incoming → | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- |
| FF | 0 | 0 | 0 | 0 | 0 | 0 |
| FT | 0 | 0 | 0 | 0 | 0 | 0 |
| FS | 0 | 0 | 0 | 0 | 0 | 0 |
| PF | 0 | 0 | 0 | 0 | 0 | 0 |
| PT | 0 | 0 | 0 | 0 | 0 | 0 |
| PS | 0 | 0 | 0 | 0 | 0 | 0 |

### Shared fields · 94

Use the scope `all` before the field name. The range includes the advertised step. Field values use the displayed units.

**Timing**

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `dynamic` | Timing Follows the Shot That Comes | 100 | % | 0–200 / 10 |
| `sitter` | Perfect on a Sitter | 11 | frames | 5–19 / 1 |
| `least-perfect` | Fewest Perfect Frames (Below 1 — Nobody Can) | 1 | frames | -3–7 / 1 |
| `most-perfect` | Most Perfect Frames | 25 | frames | 5–25 / 1 |
| `ideal` | Best Moment to Let Go, Before the Ball | 20 | frames | 8–30 / 1 |
| `early-share` | Of the Perfect Frames, Before the Ideal One | 50 | % | 0–100 / 5 |
| `very-good` | Very Good, of the Way From Perfect to Good | 40 | % | 0–100 / 5 |
| `good` | Good Beyond Perfect | 6 | frames | 2–16 / 1 |
| `poor` | Poor Beyond Good | 4 | frames | 1–12 / 1 |
| `worst` | Worst Beyond Good | 8 | frames | 2–24 / 1 |
| `penalty` | Bad Timing Costs Late (Above 1) or at Once | 1 | — | 0.3–3 / 0.1 |
| `contact-frames` | Frames Lost on the Worst Contact | 0 | — | 0–8 / 0.5 |
| `run-frames` | Frames Lost at Full Run | 0 | — | 0–8 / 0.5 |
| `speed-frames` | Frames Lost to a Very Fast Ball | 2 | — | 0–8 / 0.5 |
| `spin-frames` | Frames Lost to Very Heavy Topspin | 0 | — | 0–8 / 0.5 |
| `slice-frames` | Frames Lost to Very Heavy Slice | 0 | — | 0–8 / 0.5 |
| `rising-frames` | Frames Lost on a Rising Ball | 0 | — | 0–8 / 0.5 |
| `falling-frames` | Frames Lost on a Dropping Ball | 0 | — | 0–8 / 0.5 |
| `half-volley-frames` | Frames Lost Right After the Bounce | 0 | — | 0–8 / 0.5 |
| `rushed-frames` | Frames Lost With Little Time | 0 | — | 0–8 / 0.5 |
| `reach-frames` | Frames Lost at Full Stretch | 0 | — | 0–8 / 0.5 |
| `balance-frames` | Frames Lost Off Balance | 0 | — | 0–8 / 0.5 |
| `tired-frames` | Frames Lost Exhausted | 0 | — | 0–8 / 0.5 |

**Meter**

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `full` | Full Meter, Standing Still | 55 | frames | 20–90 / 5 |
| `meter-1` | Meter Fills, Moving at 1 m/s | 95 | % | 0–100 / 5 |
| `meter-2` | Meter Fills, Moving at 2 m/s | 35 | % | 0–100 / 5 |
| `meter-3` | Meter Fills, Moving at 3 m/s | 8 | % | 0–100 / 1 |
| `meter-5` | Meter Fills, Moving at 5 m/s | 1 | % | 0–100 / 1 |
| `tap` | Longest Tap | 11 | frames | 4–20 / 1 |
| `ring-closes` | Ring Closes At | 80 | % | 30–100 / 5 |
| `red` | Red Bonus | 10 | % | 0–30 / 1 |
| `meter-curve` | Charge Pays Late (Above 1) or at Once | 1 | — | 0.3–3 / 0.1 |
| `meter-wanes` | Lost Again at Full Run, a Second | 0 | % | 0–200 / 10 |
| `planted` | Fills Faster With Planted Feet | 0 | % | 0–100 / 5 |
| `overcharge` | Held Half a Second Past Full — Loses | 0 | % | 0–60 / 5 |
| `tired-meter` | Fills Slower When Exhausted | 0 | % | 0–100 / 5 |

**Contact**

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `comfort-low` | Comfortable From | 100 | cm | 60–130 / 5 |
| `comfort-high` | Comfortable Up To | 125 | cm | 100–170 / 5 |
| `stature` | Goes by the Player's Own Height | 100 | % | 0–100 / 10 |
| `forehand-high` | High Balls Hurt a Forehand | 100 | % | 0–200 / 10 |
| `two-handed-high` | High Balls Hurt a Two-Handed Backhand | 100 | % | 0–200 / 10 |
| `one-handed-high` | High Balls Hurt a One-Handed Backhand | 100 | % | 0–200 / 10 |
| `hard-spread` | All Its Strength Lost — Spread | 3 | x | 1–4 / 0.1 |
| `hard-short` | All Its Strength Lost — Shorter By | 250 | cm | 0–500 / 10 |
| `reach-easy` | Easy Reach | 110 | cm | 60–200 / 5 |
| `reach-far` | Full Stretch | 210 | cm | 120–350 / 5 |
| `jam-loses` | Ball Into the Body — Loses | 0 | % | 0–60 / 5 |
| `half-volley-loses` | Hit Right After the Bounce — Loses | 0 | % | 0–60 / 5 |
| `rising-loses` | Hit on the Rise — Loses | 0 | % | 0–60 / 5 |
| `forward-gains` | Moving Into the Ball — Gains | 0 | % | 0–40 / 2 |
| `run-spread` | Hit at Full Run — Spread | 1.3 | x | 1–4 / 0.1 |
| `run-loses` | Hit at Full Run — Loses | 14 | % | 0–60 / 1 |
| `stumble-spread` | Hit Falling Back — Spread | 1.5 | x | 1–4 / 0.1 |
| `stumble-loses` | Hit Falling Back — Loses | 15 | % | 0–60 / 1 |

**Court Position**

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `angle-from-deep` | Short Angle Left, 3 m Behind the Baseline | 30 | % | 0–100 / 5 |
| `closer-lower` | From the Service Line — Lower Over the Net | 60 | % | 0–90 / 5 |
| `slow-ball` | A Slow Ball, as It Is Met | 30 | km/h | 10–80 / 1 |
| `fast-ball` | A Fast Ball, as It Is Met | 48 | km/h | 20–100 / 1 |
| `away` | Aims Further From the Opponent By | 0 | cm | 0–200 / 10 |
| `baseline-margin` | Perfect Never Nearer to the Baseline | 12 | cm | 0–200 / 5 |
| `sideline-margin` | Perfect Never Nearer to the Sideline | 12 | cm | 0–200 / 5 |

**Movement**

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `run-speed` | Running Speed | 100 | % | 60–140 / 1 |
| `forward` | Speed Forward | 100 | % | 60–140 / 1 |
| `sideways` | Speed Sideways | 100 | % | 60–140 / 1 |
| `backward` | Speed Backward | 100 | % | 60–140 / 1 |
| `gets-going` | Slower to Get Going | 0 | % | 0–60 / 5 |
| `wrong-foot` | Slowed When Wrong-Footed | 0 | % | 0–100 / 5 |
| `recovery` | Speed Back to Position | 100 | % | 60–140 / 1 |
| `to-net` | Speed to the Net | 100 | % | 60–160 / 1 |
| `assist` | Assisted Movement Lasts | 54 | frames | 0–120 / 2 |

**Ratings**

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `equal` | Equal Players, No Talents | 0 | — | 0–1 / 1 |
| `skill-spread` | Rating Tightens the Spread | 100 | % | 0–200 / 10 |
| `skill-timing` | Rating Widens the Timing | 50 | % | 0–200 / 10 |
| `spin-by-rating` | Rating Adds Spin | 0 | % | 0–200 / 10 |
| `slowest` | Speed — Slow End, for Everybody - | 8 | % | 0–30 / 1 |
| `speed-by-rating` | Speed — Fast End, Best Over Worst | 36 | % | 0–100 / 2 |
| `power-share` | Speed — Power's Share, the Rest Is the Stroke | 50 | % | 0–100 / 5 |
| `pressure` | Rating Lost on a Game Point | 0 | % | 0–40 / 5 |

**Stamina**

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `run-tires` | Running Tires | 100 | % | 0–300 / 10 |
| `strokes-tire` | Hard Movements Tire | 100 | % | 0–300 / 10 |
| `rests` | Rest Between Points | 100 | % | 0–100 / 5 |
| `tired` | Rating Lost When Exhausted | 30 | % | 0–80 / 5 |
| `tired-speed` | Speed Lost When Exhausted | 0 | % | 0–50 / 5 |

**Luck**

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `perfect-luck` | Spread Left After Perfect Timing | 100 | % | 0–150 / 5 |
| `longest-miss` | Furthest From the Middle, in Spreads | 1.6 | x | 0.5–3 / 0.1 |
| `even-luck` | Scatters Evenly Instead of Bunching | 0 | % | 0–100 / 10 |
| `speed-luck` | Speed Varies | 100 | % | 0–200 / 10 |
| `net-luck` | Height Over the Net Varies | 100 | % | 0–200 / 10 |
| `cord` | Width of the Net Cord | 2 | cm | 0–10 / 0.5 |

**Court**

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `court-bounce` | Court — Bounce | 100 | % | 60–140 / 1 |
| `court-speed` | Court — Speed Off the Ground | 100 | % | 70–130 / 1 |
| `court-kick` | Sidespin Takes | 100 | % | 0–300 / 10 |
| `air` | Air Resistance | 100 | % | 0–200 / 5 |

**Returns**

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `return-strokes` | Returns Are the Six Shots Too | 1 | — | 0–1 / 1 |

### Seven additional stroke groups · 56

Column scopes in order are `serve`, `second-serve`, `return`, `volley`, `lob`, `drop`, `smash`. Each cell has its own setting even where all defaults match. The return routing switch determines which return rules apply.

| Field | Effect | Unit | Min–max / step | Serve | 2nd | Return | Volley | Lob | Drop | Smash |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `speed` | Speed | % | 60–140 / 1 | 100 | 100 | 88 | 100 | 100 | 100 | 100 |
| `errors` | Errors | % | 0–300 / 10 | 100 | 100 | 150 | 100 | 100 | 100 | 100 |
| `forgives` | Timing Forgives | % | 50–300 / 10 | 100 | 100 | 100 | 100 | 100 | 100 | 100 |
| `deeper` | Deeper By | cm | -300–300 / 10 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `lower` | Lower Over the Net | % | -60–80 / 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `bends` | Bends Aside and Kicks | % | 0–300 / 10 | 100 | 100 | 100 | 100 | 100 | 100 | 100 |
| `bounce` | Bounce Height | % | 50–150 / 1 | 100 | 100 | 100 | 100 | 100 | 100 | 100 |
| `skid` | Speed Off the Bounce | % | 50–130 / 1 | 100 | 100 | 100 | 100 | 100 | 100 | 100 |

## 11. Shot Lab and all 321 fields

**204 per-shot values + 72 matchup cells + 45 shared settings = 321 stored fields.** The separate Shot Lab in the V3 Codex copy hides the three empty-meter fields for each tap stroke. This leaves 312 visible values. It uses the same scope codes and `follows` choices as §10. Check which menu mode is active before applying a number from these tables. These values came from the playable copy’s native `lab_write` export.

### Shot Lab preview only

These nine controls describe one hypothetical incoming ball and player. They sit outside the 321 stored fields.

| Key | Scenario input | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `behind` | Behind the Baseline | 60 | cm | -500–400 / 10 |
| `wide` | Drawn Wide, Hit Crosscourt | 100 | cm | -400–600 / 10 |
| `height` | Contact Height | 105 | cm | 20–230 / 5 |
| `meter` | Meter | 80 | % | 0–100 / 5 |
| `incoming` | Speed of Their Ball, as It Is Met | 45 | km/h | 15–100 / 5 |
| `timing` | How Badly Timed | 0 | % | 0–100 / 5 |
| `rating` | Rating of This Side | 76 | — | 30–100 / 1 |
| `power` | Power | 80 | — | 30–100 / 1 |
| `stamina` | Stamina Left | 100 | % | 0–100 / 5 |

### Individual shot fields · 204

| Field | Effect | Unit | Min–max / step | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `deep-depth` | Aimed Deep — Depth | cm | 700–1185 / 5 | 1130 | 1035 | 1025 | 1080 | 1125 | 1105 |
| `deep-side` | Aimed Deep — Side | cm | 0–405 / 5 | 360 | 356 | 305 | 328 | 315 | 335 |
| `middle-depth` | Aimed Sideways — Depth | cm | 400–1185 / 5 | 930 | 800 | 900 | 900 | 930 | 930 |
| `middle-side` | Aimed Sideways — Side | cm | 0–405 / 5 | 370 | 370 | 300 | 335 | 320 | 340 |
| `short-depth` | Aimed Short — Depth | cm | 250–1000 / 5 | 485 | 325 | 560 | 615 | 500 | 525 |
| `short-side` | Aimed Short — Side | cm | 0–405 / 5 | 345 | 375 | 300 | 320 | 330 | 325 |
| `spread-depth` | Spread in Depth | cm | 0–250 / 5 | 32 | 90 | 70 | 52 | 30 | 42 |
| `spread-side` | Spread to the Sides | cm | 0–200 / 5 | 20 | 32 | 58 | 40 | 55 | 38 |
| `short-spread` | Spread When Aimed Short | % | 30–250 / 5 | 110 | 40 | 100 | 150 | 150 | 120 |
| `follows` | What Follows From the Rest | — | 0–2 / 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `speed` | Speed | km/h | 60–180 / 1 | 104 | 104 | 92 | 128 | 115 | 108 |
| `clearance` | Over the Net | cm | 5–300 / 5 | 145 | 166 | 88 | 76 | 113 | 43 |
| `short-clearance` | Over the Net, Aimed Short | cm | 5–300 / 5 | 60 | 65 | 60 | 45 | 70 | 28 |
| `spin` | Topspin (Below 0 — Slice) | rpm | -5500–5500 / 50 | 1500 | 2600 | -2400 | 1800 | 2900 | -3000 |
| `speed-gains` | Extra Strength Into Speed | % | 0–300 / 10 | 80 | 50 | 60 | 70 | 50 | 60 |
| `spin-gains` | Extra Strength Into Spin | % | 0–600 / 10 | 50 | 400 | 300 | 100 | 380 | 250 |
| `spread-clearance` | Spread Over the Net | cm | 0–60 / 1 | 18 | 23 | 18 | 19 | 20 | 13 |
| `bounce` | Bounce Height | % | 50–150 / 1 | 100 | 100 | 100 | 100 | 117 | 86 |
| `skid` | Speed Off the Bounce | % | 70–130 / 1 | 100 | 100 | 100 | 100 | 100 | 105 |
| `borrows` | Takes of Their Speed | % | 0–80 / 1 | 41 | 0 | 5 | 0 | 0 | 0 |
| `slow-spread` | Spread Off a Slow Ball | x | 1–4 / 0.1 | 2.4 | 1 | 1 | 1 | 1 | 1 |
| `empty` | Meter Empty — Strength | % | 50–100 / 1 | 100 | 100 | 100 | 84 | 79 | 76 |
| `empty-short` | Meter Empty — Shorter By | cm | 0–400 / 10 | 0 | 0 | 0 | 220 | 230 | 230 |
| `empty-spread` | Meter Empty — Spread | x | 1–4 / 0.1 | 1 | 1 | 1 | 2.3 | 2.3 | 2.2 |
| `loses-low` | Loses at 25 cm | % | 0–60 / 1 | 8 | 4 | 0 | 26 | 44 | 4 |
| `loses-high` | Loses at 2 m | % | 0–60 / 1 | 36 | 46 | 3 | 36 | 10 | 58 |
| `loses-stretched` | Loses at Full Stretch | % | 0–60 / 1 | 16 | 16 | 6 | 30 | 26 | 24 |
| `mistimed-spread` | Mistimed — Spread | x | 1–8 / 0.1 | 3.3 | 5.2 | 4 | 3.6 | 4.2 | 4 |
| `mistimed-strength` | Mistimed — Loses | % | 0–60 / 1 | 24 | 20 | 16 | 28 | 24 | 24 |
| `mistimed-short` | Mistimed — Shorter By | cm | -200–500 / 10 | 300 | 300 | 300 | 0 | 300 | 300 |
| `mistimed-middle` | Mistimed — To the Middle | % | 0–100 / 5 | 50 | 50 | 50 | 0 | 50 | 50 |
| `early-long` | Too Early — Longer By | cm | 0–300 / 10 | 0 | 0 | 0 | 120 | 0 | 0 |
| `late-low` | Too Late — Lower Over the Net | cm | 0–150 / 5 | 0 | 0 | 0 | 40 | 0 | 25 |
| `recovers` | Feet Free Sooner After It | % | 0–60 / 5 | 0 | 0 | 0 | 0 | 0 | 0 |

### Matchups · 72

Read **your reply down the left** and **the incoming shot across the top**. Combine the reply scope, one space, the prefix and the incoming scope. For example, `tap-flat meets-held-topspin` controls the base Perfect window for a finesse flat against power topspin. Each cell is one field.

**Perfect window in frames** · `meets-` · frames · 1–19 / 1

| Reply ↓ / incoming → | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- |
| FF | 7 | 5 | 3.5 | 11 | 3 | 3 |
| FT | 7 | 5 | 8 | 5 | 1 | 9 |
| FS | 9 | 6 | 5 | 7 | 8 | 5 |
| PF | 7 | 5 | 13 | 3 | 2 | 5 |
| PT | 7 | 11 | 4 | 5 | 3 | 5 |
| PS | 7 | 5 | 5 | 5 | 3 | 5 |

**Precision multiplier** · `against-` · % · 50–250 / 5

| Reply ↓ / incoming → | FF | FT | FS | PF | PT | PS |
| --- | --- | --- | --- | --- | --- | --- |
| FF | 100 | 100 | 82 | 125 | 95 | 95 |
| FT | 100 | 100 | 105 | 100 | 95 | 115 |
| FS | 110 | 100 | 100 | 100 | 110 | 100 |
| PF | 90 | 100 | 120 | 95 | 95 | 95 |
| PT | 100 | 115 | 95 | 100 | 100 | 100 |
| PS | 100 | 100 | 100 | 105 | 95 | 100 |

### Shared fields · 45

Use the scope `all` before the field name. The range includes the advertised step. Field values use the displayed units.

| Field | Effect | Default | Unit | Min–max / step |
| --- | --- | --- | --- | --- |
| `full` | Full Meter, Standing Still | 55 | frames | 20–90 / 5 |
| `meter-1` | Meter Fills, Moving at 1 m/s | 95 | % | 0–100 / 5 |
| `meter-2` | Meter Fills, Moving at 2 m/s | 35 | % | 0–100 / 5 |
| `meter-3` | Meter Fills, Moving at 3 m/s | 8 | % | 0–100 / 1 |
| `meter-5` | Meter Fills, Moving at 5 m/s | 1 | % | 0–100 / 1 |
| `red` | Red Bonus | 10 | % | 0–30 / 1 |
| `dynamic` | Timing Follows the Shot That Comes | 130 | % | 0–200 / 10 |
| `sitter` | Perfect on a Sitter | 13 | frames | 5–19 / 1 |
| `good` | Good Beyond Perfect | 6 | frames | 2–16 / 1 |
| `contact-frames` | Frames Lost on the Worst Contact | 0 | — | 0–8 / 0.5 |
| `run-frames` | Frames Lost at Full Run | 0 | — | 0–8 / 0.5 |
| `early-share` | Of the Perfect Frames, Before the Ideal One | 50 | % | 0–100 / 5 |
| `one-handed-high` | High Balls Hurt a One-Handed Backhand | 100 | % | 0–200 / 10 |
| `hard-spread` | All Its Strength Lost — Spread | 3 | x | 1–4 / 0.1 |
| `hard-short` | All Its Strength Lost — Shorter By | 250 | cm | 0–500 / 10 |
| `run-spread` | Hit at Full Run — Spread | 1.3 | x | 1–4 / 0.1 |
| `run-loses` | Hit at Full Run — Loses | 5 | % | 0–60 / 1 |
| `stumble-spread` | Hit Falling Back — Spread | 1.5 | x | 1–4 / 0.1 |
| `stumble-loses` | Hit Falling Back — Loses | 15 | % | 0–60 / 1 |
| `angle-from-deep` | Short Angle Left, 3 m Behind the Baseline | 30 | % | 0–100 / 5 |
| `slow-ball` | A Slow Ball, as It Is Met | 30 | km/h | 10–80 / 1 |
| `fast-ball` | A Fast Ball, as It Is Met | 48 | km/h | 20–100 / 1 |
| `skill-spread` | Rating Tightens the Spread | 100 | % | 0–200 / 10 |
| `skill-timing` | Rating Widens the Timing | 50 | % | 0–200 / 10 |
| `tired` | Rating Lost When Exhausted | 30 | % | 0–80 / 5 |
| `slowest` | Speed — Slow End, for Everybody - | 8 | % | 0–30 / 1 |
| `speed-by-rating` | Speed — Fast End, Best Over Worst | 36 | % | 0–100 / 2 |
| `power-share` | Speed — Power's Share, the Rest Is the Stroke | 50 | % | 0–100 / 5 |
| `court-bounce` | Court — Bounce | 100 | % | 60–140 / 1 |
| `court-speed` | Court — Speed Off the Ground | 100 | % | 70–130 / 1 |
| `run-speed` | Running Speed | 100 | % | 60–140 / 1 |
| `wrong-foot` | Slowed When Wrong-Footed | 0 | % | 0–100 / 5 |
| `equal` | Equal Players, No Talents | 0 | — | 0–1 / 1 |
| `serve-speed` | Serve — Speed | 100 | % | 60–140 / 1 |
| `serve-errors` | Serve — Errors | 100 | % | 0–300 / 10 |
| `return-speed` | Return — Speed | 100 | % | 60–140 / 1 |
| `return-errors` | Return — Errors | 100 | % | 0–300 / 10 |
| `volley-speed` | Volley — Speed | 100 | % | 60–140 / 1 |
| `volley-errors` | Volley — Errors | 100 | % | 0–300 / 10 |
| `lob-speed` | Lob — Speed | 100 | % | 60–140 / 1 |
| `lob-errors` | Lob — Errors | 100 | % | 0–300 / 10 |
| `drop-speed` | Drop Shot — Speed | 100 | % | 60–140 / 1 |
| `drop-errors` | Drop Shot — Errors | 100 | % | 0–300 / 10 |
| `smash-speed` | Smash — Speed | 100 | % | 60–140 / 1 |
| `smash-errors` | Smash — Errors | 100 | % | 0–300 / 10 |

## 12. Shared engine and roster

These data files live under the playable copy’s `source/packs`. They include shared mechanics, legacy behavior and presentation. Codex replaces various timing, targeting and launch rules. Presence in a file does not guarantee that every mode consumes a setting.

### Roster levers

Raw ratings in `players.txt`. See §3 for conversion and weights. The Power column is for legacy comparisons. Handedness, backhand style, height, animation sets, computer style and talents can also be edited in the roster.

| Player | cm | Hand | BH type | FH | BH | Serve | Return | Volley | Speed | Stamina | Power |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Federer | 186 | right | one-handed | 93 | 63 | 60 | 62 | 64 | 65 | 74 | 79 |
| Nadal | 185 | left | two-handed | 82 | 74 | 61 | 61 | 40 | 83 | 92 | 73 |
| Djokovic | 188 | right | two-handed | 83 | 78 | 62 | 77 | 40 | 67 | 74 | 74 |
| Murray | 190 | right | two-handed | 84 | 74 | 55 | 83 | 46 | 74 | 71 | 68 |
| Roddick | 188 | right | two-handed | 71 | 61 | 90 | 54 | 46 | 59 | 68 | 91 |
| Davydenko | 178 | right | two-handed | 73 | 78 | 72 | 63 | 39 | 66 | 91 | 73 |
| Simon | 180 | right | two-handed | 80 | 70 | 56 | 65 | 50 | 72 | 76 | 66 |
| Blake | 185 | right | one-handed | 74 | 59 | 79 | 68 | 53 | 65 | 70 | 82 |
| Wawrinka | 183 | right | one-handed | 72 | 77 | 67 | 54 | 64 | 61 | 77 | 68 |
| Tomic | 193 | right | two-handed | 71 | 61 | 74 | 52 | 40 | 50 | 70 | 75 |
| Agassi | 180 | right | two-handed | 91 | 81 | 57 | 80 | 39 | 70 | 74 | 68 |
| Sampras | 185 | right | one-handed | 77 | 57 | 83 | 69 | 90 | 56 | 57 | 71 |
| Borg | 180 | right | two-handed | 80 | 80 | 57 | 52 | 39 | 75 | 80 | 72 |
| Becker | 190 | right | one-handed | 78 | 68 | 79 | 62 | 71 | 51 | 63 | 83 |
| Courier | 185 | right | two-handed | 77 | 67 | 74 | 63 | 41 | 62 | 80 | 76 |
| Rafter | 189 | right | one-handed | 60 | 60 | 81 | 79 | 89 | 61 | 60 | 55 |
| Chang | 178 | right | two-handed | 82 | 62 | 52 | 67 | 44 | 92 | 80 | 61 |
| Lendl | 187 | right | one-handed | 81 | 61 | 64 | 55 | 40 | 68 | 78 | 72 |
| Williams | 175 | right | two-handed | 75 | 75 | 80 | 69 | 41 | 59 | 76 | 80 |
| Wozniacki | 177 | right | two-handed | 79 | 74 | 51 | 72 | 47 | 73 | 80 | 69 |
| Ivanovic | 186 | right | two-handed | 79 | 69 | 61 | 59 | 43 | 74 | 82 | 73 |
| Safina | 185 | right | two-handed | 70 | 60 | 79 | 64 | 46 | 51 | 72 | 83 |
| Jankovic | 177 | right | two-handed | 79 | 84 | 57 | 57 | 43 | 82 | 79 | 69 |
| Zvonareva | 172 | right | two-handed | 73 | 73 | 51 | 71 | 52 | 71 | 77 | 67 |
| Bouchard | 179 | right | two-handed | 76 | 66 | 64 | 62 | 52 | 71 | 71 | 63 |

### Shared data sources

| File | Control families | Where they matter |
| --- | --- | --- |
| actions.txt | Movement direction, enter and stay thresholds, strength limits, transition delays, footwork choices, play areas, action conditions and exits | Native locomotion and action availability |
| swings.txt | Released, big and in-time swing lists, selection order, predicates, fallback clips, immediate starts and reach priority | Which swing can reach the ball |
| targets.txt | Near-net versus backcourt interpolation, distance from center, safe, bold, line, out and neutral coordinates, four corners and mirrored sides | Legacy aim templates. Codex uses §2 for shot targets. |
| shots.txt | Target and return links, formula selection, five swing grades, power, aiming, error ranges, strong/weak flight curves, lift, push, bend, drag, slowing, unspin, rise and turn | Legacy shot flight and behavior. Codex launch and bounce use §§6–8. |
| tuning.txt | Reach, intercept scoring, chase, stopping, preparation, swing, serve, net and point rules | Full key and value index below |

**37 legacy shot records**  
`TopSpinFinesse`, `SliceFinesse`, `FlatFinesse`, `LobFinesse`, `TopSpinMedium`, `SliceMedium`, `FlatMedium`, `LobMedium`, `TopSpinPowerful`, `SlicePowerful`, `FlatPowerful`, `LobPowerful`, `TopSpinRisky`, `SliceRisky`, `FlatRisky`, `LobRisky`, `TopSpinVolley`, `SliceVolley`, `DropVolley`, `FlatVolley`, `Serve_TopSpinMedium`, `Serve_TopSpinPowerful`, `Serve_TopSpinFinesse`, `Serve_SliceMedium`, `Serve_SlicePowerful`, `Serve_SliceFinesse`, `Serve_FlatMedium`, `Serve_FlatPowerful`, `Serve_FlatFinesse`, `Serve_AdvancedTopSpin`, `Serve_AdvancedSlice`, `Serve_AdvancedFlat`, `DropShotNormal`, `SmashNormal`, `DefensiveShot`, `Wood`, `WoodDown`

**25 legacy target records**  
`ServeNormal`, `ServeSlice`, `ServeAdvanced`, `ServeRisky`, `FlatNormal`, `FlatReturn`, `FlatVolley`, `FlatFinesse`, `FlatRiskyFinesse`, `FlatRisky`, `TopSpinNormal`, `PowerVolley`, `TopSpinFinesse`, `TopSpinRiskyFinesse`, `TopSpinRisky`, `SliceNormal`, `SliceVolley`, `DropVolley`, `SliceFinesse`, `SliceRisky`, `DropShotNormal`, `LobNormal`, `DefensiveShot`, `SmashNormal`, `SmashBaselineNormal`

### Native tuning index

Each row is one named key in `tuning.txt`. Values preserve their source order. Curve entries are x–y pairs with linear interpolation between knots. Repeated rows beginning with “at” are slices through a surface. By-build series run from smallest to tallest. Distances generally use cm, speeds m/s and time 60 Hz ticks. Timing and charge rows here include legacy defaults. The active Codex rules are in §§4–5.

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

## 13. Experiments and design options

**Lab only.** The following changes were isolated in native experiments. None was installed in the playable build. The first four rows use the same 192 simulated points per case, with a centered flat serve, fixed deep-middle topspin return, both serving roles, signed release dice and repeated up + drop against the tactical driver.

| Test | Changed lever | Attacker wins | Median strokes |
| --- | --- | --- | --- |
| Current | Vertical retention 0.605, ordinary pursuit | 157/192 · 81.8% | 6 |
| Pursuit | Skip the late speed and expired-intercept check against drops | 115/192 · 59.9% | 10 |
| Rebound | Vertical retention 0.700 | 119/192 · 62.0% | 11.5 |
| Combined | Pursuit and rebound together | 94/192 · 49.0% | 14 |

A 0.700 vertical coefficient moved the median peak from about 32 to 41 cm on matched clean drops. The two interventions overlap. An eight-tick grace period alone rescued zero of 198 unanswered drops. The bypass rescued 64. A more selective check for a later reachable intercept remains a design option. In a separate free-return test the tactical receiver hit 47 unanswered flat blocks in 72 receiving points against the centered flat serve. Keep return results separate from rally balance.

Other experimental levers included vertical coefficients 0.650, 0.745 and 0.785, horizontal retention 0.765, drop margin 35 or 50 cm, lateral error doubled, alternate trajectory solve, earlier hold, forced drop response, assist off or extended, manual forward or diagonal pursuit, earlier net input, later aim, and recovery to 12.8, 8.8 or 5.9 m. The counter-strategy test switched to an open-corner drive or lob when the defender came inside 9 m. These numbers belong to the specific tests.

### Additional design levers discussed

| Idea | What it would change | Current status |
| --- | --- | --- |
| Shot-specific immunity | Zero out a chosen timing or physical coefficient, independently | Codex has reduced sensitivity in several matchups. Finesse slice still feels incoming spin and height. |
| Direct asymmetric counters | Add a reward or penalty for a particular incoming and outgoing pair | Explicit in §10. Codex responds to arrival conditions and chosen stroke. |
| Skill-dependent target centers | Move the ideal short angle or safe line depth directly with rating | Codex adjusts capability and precision. Separate aim centers by skill remain an option. |
| Dedicated speed–spin envelope | Choose from a two-dimensional feasible boundary per wing, stroke and rating | Current profiles use caps, gains, taper and an arc solve. |
| Miss distributions by shot | Change skew, tails, excess short or long misses, correlation and error floors separately | Codex shares the bell generator and varies profile weights and bias. |
| Full-meter step bonus | Add a discontinuous payoff at exactly 100% | Current reward increases continuously through red. |
| Partial-charge wager or decay | Make a held stroke lose extra quality beneath a threshold or drain while running | Current Codex accrues and locks earned charge. Earlier wager rules were set aside. |
| Special abilities and new ratings | Introduce spin, timing, poison slice, return or approach modifiers | Codex talents are disabled. Legacy talent names remain in the player data. |
| Dedicated moonball or approach | Add independent selection, targets, flight and recovery | Lob and drop exist. Approach currently combines shot choice with movement. |
| Real player calibration | Fit timing peaks, input delays and trajectory distributions from observed play | Simulated timing is synthetic. A spread setting requires validation against actual outcomes. |

### Source and verification

The reference covers the 50-frame **V3 Codex** copy and the pinned **Rally Lab**. The two live lab schemas were read from separate native exports. Every scope and key was checked for exactly one cell in its own inventory. A declaration establishes that a value is stored. Conditional paths, clipping and flight constraints can mask its effect.

- **Menu and input** — `settings.js`, `lab.js`, `play/keys.c`, `play/rally.c`.
- **Stroke profiles and timing** — `play/codex.c`, `play/codex_play.c`, `play/roster.c`.
- **Trajectory and contact** — `flight/codex_flight.c`, `flight/fly.c`, `play/gone.c`, `play/receive.c`, `play/run_states.c`.
- **Movement, recovery and fatigue** — `play/court.c`, `play/acts.c`, `play/form.c`, `packs/tuning.txt`.
- **Factory and labs** — `Rally Lab/runner schema`, `runs/schema.txt`, `factory.py`, `engine/play/lab_words.c`, and the playable copy’s `play/lab.c`. The earlier development inventory captured a different working tree. The §10 defaults here match the factory executable and its saved schema.
- **Experiments** — Codex meter study and Drop shot study. Reported point outcomes describe the specified simulated players and openings.
