#!/usr/bin/env python3
"""Teaches the thinking player of the new game what a shot is worth, with the numbers as they are tuned now.

    python3 tools/match/factory/learn.py [--rounds N] [--points N] [--lab FILE]

The bench stops at a ball, copies the match, and plays another shot in every copy, whichever, and then on to the end of the point (`trials`).
So the shot is all that is not the same, and all that can explain who won. What one looks at in a shot (lab_mind.c: Judging) gets a weight each
by comparing the shots at the same ball only. The weights are game/play/lab_mind_worth.h, and the bench is built anew with them. Run it after
every tuning.
"""
import argparse, concurrent.futures, math, os, pathlib, re, subprocess

HOME = pathlib.Path(__file__).resolve().parents[3]
BENCH, PACKS, WORTH = HOME / "work/match/factory/bench", HOME / "packs", HOME / "game/play/lab_mind_worth.h"
PULL = 60  # shots
OTHERS = ["best"] * 6 + ["computer"] * 6 + ["tf", "tt", "ts", "hf", "ht", "hs", "tf9", "ts6", "tt9", "hf7", "ht9", "any", "hfn", "counter"]


def plays(job):
    seed, other, points, lab = job
    env = dict(os.environ, SEED=str(seed))
    if lab:
        env["LAB"] = str(lab.resolve())
    r = subprocess.run([BENCH, PACKS, "trials", str(points), "best", other], env=env, capture_output=True, text=True, cwd=HOME)
    if r.returncode:
        raise RuntimeError(r.stdout[-300:] + r.stderr[-300:])
    balls = {}
    for line in r.stdout.splitlines():
        ball, which, struck, went_in, won, *by = line.split()
        if int(struck):
            balls.setdefault(ball, []).append((int(which), int(went_in), int(won), [float(b) for b in by]))
    return list(balls.values())


def stakes(balls):
    """How far apart the shots at one ball are in what they are worth: the standard deviation, in % of the point. Each was played twice with other luck,
    so what the two have in common is the shot. No model is in this."""
    sum_, n = 0.0, 0
    for ball in balls:
        twice = [[s[2] for s in ball if s[0] == which] for which in range(4)]
        twice = [t for t in twice if len(t) == 2]
        if len(twice) < 2:
            continue
        a, b = (sum(t[k] for t in twice) / len(twice) for k in (0, 1))
        sum_ += sum((t[0] - a) * (t[1] - b) for t in twice) / (len(twice) - 1)
        n += 1
    v = sum_ / n
    return 100 * math.copysign(math.sqrt(abs(v)), v)


def fit(balls, known):
    """Least squares on how each shot differs from the mean of the shots at its ball, in odds. It starts from what it knew: that counts like PULL shots."""
    count = len(balls[0][0][1])
    shots = [s for b in balls for s in b]
    mean = sum(won for won, _ in shots) / len(shots)
    means = [sum(by[k] for _, by in shots) / len(shots) for k in range(count)]
    bend, slope, all_, left = [[PULL * (i == j) for j in range(count)] for i in range(count)], [0.0] * count, 0.0, 0.0
    rows = []
    for ball in balls:
        n = len(ball)
        if n < 2:
            continue
        w = sum(won for won, _ in ball) / n
        m = [sum(by[k] for _, by in ball) / n for k in range(count)]
        rows += [(won - w, [a - b for a, b in zip(by, m)]) for won, by in ball]
    steep = mean * (1 - mean)
    for y, x in rows:
        y -= steep * sum(a * b for a, b in zip(known, x))
        for i, a in enumerate(x):
            if a:
                slope[i] += a * y
                for j in range(count):
                    bend[i][j] += a * x[j]
    w = [steep * k + d for k, d in zip(known, solve(bend, slope))]
    for y, x in rows:
        all_ += y * y
        left += (y - sum(a * b for a, b in zip(w, x))) ** 2
    w = [a / steep for a in w]
    w[0] = math.log(mean / (1 - mean)) - sum(a * b for a, b in zip(w[1:], means[1:]))
    return w, mean, 1 - left / all_, len(rows)


def solve(a, b):
    n, m = len(b), [row[:] + [y] for row, y in zip(a, b)]
    for i in range(n):
        k = max(range(i, n), key=lambda r: abs(m[r][i]))
        m[i], m[k] = m[k], m[i]
        for r in range(n):
            if r != i:
                f = m[r][i] / m[i][i]
                if f:
                    for c in range(i, n + 1):
                        m[r][c] -= f * m[i][c]
    return [m[i][n] / m[i][i] for i in range(n)]


def main():
    ask = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ask.add_argument("--rounds", type=int, default=2)
    ask.add_argument("--points", type=int, default=500)
    ask.add_argument("--lab", type=pathlib.Path)
    ask.add_argument("--stakes", action="store_true", help="only say how much the choice is worth")
    a = ask.parse_args()
    names = re.search(r"typedef enum Judging \{(.*?)JUDGINGS", (HOME / "game/play/lab_mind.c").read_text(), re.S)[1]
    names = re.findall(r"^\s*([A-Z_]+),", names, re.M)
    for turn in range(a.rounds):
        subprocess.run(["sh", HOME / "tools/match/factory/build.sh"], check=True, capture_output=True)
        jobs = [(1000 * turn + 7 * k, other, max(4, a.points // len(OTHERS)), a.lab) for k, other in enumerate(OTHERS)]
        with concurrent.futures.ThreadPoolExecutor(8) as pool:
            balls = [b for got in pool.map(plays, jobs) for b in got]
        worth = stakes(balls)
        if a.stakes:
            print(f"{len(balls)} balls: the choice is worth {worth:.1f}% of the point")
            return
        balls = [[(won, by) for _, went_in, won, by in b if went_in] for b in balls]
        known = [float(x) for x in re.findall(r"^(-?[\d.]+)f,", WORTH.read_text(), re.M)]
        known += [0.0] * (len(names) - len(known))  # what is new to it
        w, mean, explained, count = fit([b for b in balls if b], known)
        print(f"round {turn + 1}: {len(balls)} balls, {count} shots, won {100 * mean:.0f}%, the choice is worth about {worth:.0f}% of the point")
        print("   " + ", ".join(f"{n.lower()} {x:+.2f}" for n, x in zip(names, w)))
        WORTH.write_text("// Made by tools/match/factory/learn.py: what each sight of lab_mind.c is worth, in the order of its list.\n"
                         + "".join(f"{x:.3f}f, // {n.lower().replace('_', ' ')}\n" for n, x in zip(names, w)))
    subprocess.run(["sh", HOME / "tools/match/factory/build.sh"], check=True, capture_output=True)


if __name__ == "__main__":
    main()
