# Shot rules and tuning in New

Select **New** under **Pause → Game**. **Levers** opens the Shot Lab. See [all 652 settings](new-mode.md) for their defaults and ranges. [Original](what-decides.md) uses separate shot rules.

## Groundstrokes

| Shot | How to use it |
|---|---|
| Finesse flat | Redirect a fast incoming ball using its pace. |
| Finesse topspin | Lift a low ball or aim for a short angle. |
| Finesse slice | Buy time to recover with a slower, floating reply. |
| Power flat | Attack a comfortable ball. Low clearance leaves little room for error. |
| Power topspin | Use pace and bounce to pressure the next contact. |
| Power slice | Keep the bounce low to disrupt a full swing. |

At the default settings, a tap lasts up to 11 ticks. Longer holds select power. A stationary player reaches full charge in 55 ticks, and the ring closes at 80%. Movement slows the fill rate. Find these controls under [all](new-mode.md#all).

## Timing and contact

The incoming shot and the chosen reply select a matchup. The `meets-` fields set base Perfect windows. The `against-` and `strength-` fields adjust precision and strength. Contact height, reach, movement and fatigue can affect the result. The `gifts` setting controls how much a mistimed shot helps the next player.

For groundstrokes, the hitting wing supplies the stroke rating. The separate Power rating belongs to Original. In New, power shots still depend on preparation. Timing errors can change launch direction, speed and spin, which affect where the ball lands.

## Testing changes

The [tuning factory](../tools/match/factory/) runs points without the renderer. Run these commands from the repository root with Clang installed.

```sh
cd source
sh tools/match/factory/build.sh
work/match/factory/bench words
work/match/factory/bench packs points 10 any any
```

| Tool | Purpose |
|---|---|
| `bench.c` | Run points and compare alternative replies from the same situation. |
| `desk.py` | Choose shot and aim before the simulated timing error is drawn. |
| `inspection.py` | Test shot matchups and repeated strategies under different conditions. |
| `levers.py` | Check whether changing a field changes simulated outcomes. |
| `learn.py` | Estimate decision weights from alternative shots and point outcomes. |
| `tune.py` | Convert a settings sheet to a test configuration. Its `--keep` option updates defaults. |
| `round.sh` | Run a tuning, learning and inspection cycle. |
