#!/usr/bin/env python3
"""The inspection of the tuning factory: does the new game, as it is tuned now, keep its promises?

    python3 tools/match/factory/inspection.py [--points N] [--only WORD ...] [--lab FILE] [--save FILE]

It plays thousands of points on the bench (bench.c; build.sh makes it) and holds the results against what the game promises:
    counters   every shot has an answer that beats it clearly, if one plays nothing but the one and the other nothing but the other
    spam       nobody who always does the same thing beats one who chooses, whatever the thing is: 6 shots, 9 places, net or not, lob, drop
    failing    perfect timing does not miss, bad timing does, by the height: flat shots are low over the net and pay for it, topspin has room
    points     how long they are, how they end, how often a hit is perfect; none goes on for ever
    edges      the same holds for the weakest and the strongest, the tired, on clay
    computer   and the computer beats them all
"""
import argparse, concurrent.futures, os, pathlib, re, subprocess, sys

HOME = pathlib.Path(__file__).resolve().parents[3]
BENCH, PACKS = HOME / "work/match/factory/bench", HOME / "packs"
SIX = ["tf", "tt", "ts", "hf", "ht", "hs"]
NAME = dict(tf="finesse flat", tt="finesse topspin", ts="finesse slice", hf="power flat", ht="power topspin", hs="power slice", lo="lob", dr="drop shot")
COUNTER_WINS, PREY_WINS, CHOICE_WINS, COMPUTER_WINS = 68, 60, 62, 68  # %


class Result:
    """Of all the points one hand played against another, from both ends of the court."""

    def __init__(self):
        self.won, self.lost, self.points, self.shots, self.endless, self.aces, self.returns = 0, 0, 0, 0.0, 0, 0, 0
        self.kinds = {}  # shot of the first hand: sums

    def add(self, text, first_is_near, points):
        m = re.search(r"won (\d+) (\d+) shots ([\d.]+) endless (\d+) aces (\d+) returns (\d+)", text)
        if not m:
            raise RuntimeError(text[:300])
        near, far = int(m[1]), int(m[2])
        self.won += near if first_is_near else far
        self.lost += far if first_is_near else near
        self.points += points
        self.shots += float(m[3]) * points
        self.endless, self.aces, self.returns = self.endless + int(m[4]), self.aces + int(m[5]), self.returns + int(m[6])
        for side, shot, rest in re.findall(r"^shot ([AB]) (\w+) (.*)$", text, re.M):
            if (side == "A") != first_is_near:
                continue
            words = rest.split()
            new = {k: float(v) for k, v in zip(words[::2], words[1::2])}
            old = self.kinds.setdefault(shot, dict.fromkeys(new, 0.0))
            for k, v in new.items():
                old[k] = max(old[k], v) if k == "fastest" else old[k] + (v * new["n"] if k in ("kmh", "deep", "meter") else v)

    @property
    def share(self):
        return 100 * self.won / max(1, self.won + self.lost)

    def total(self, what):
        return sum(k[what] for k in self.kinds.values())


def play(first, second, points, seed, lab, **settings):
    result = Result()
    for near in (True, False):
        for part in range(2):
            env = dict(os.environ, SEED=str(seed + 10 * part + near), **settings)
            if lab:
                env["LAB"] = str(lab)
            hands = [first, second] if near else [second, first]
            n = max(8, points // 4)
            run = subprocess.run([BENCH, PACKS, "points", str(n), *hands], env=env, capture_output=True, text=True, cwd=HOME)
            if run.returncode:
                raise RuntimeError(run.stdout[-300:] + run.stderr[-300:])
            text = run.stdout
            result.add(text, near, n)
    return result


class Inspection:
    def __init__(self, points, lab, workers):
        self.points, self.lab, self.pool = points, lab, concurrent.futures.ThreadPoolExecutor(workers)
        self.failed, self.lines, self.asked = [], [], {}

    def ask(self, first, second, share=1.0, **settings):
        key = (first, second, tuple(sorted(settings.items())))
        if key not in self.asked:
            self.asked[key] = self.pool.submit(play, first, second, int(self.points * share), 11, self.lab, **settings)
        return self.asked[key]

    def say(self, line=""):
        self.lines.append(line)
        print(line, flush=True)

    def holds(self, good, what):
        if not good:
            self.failed.append(what)
        return "   " if good else " ! "

    # ---- the promises ----

    def counters(self):
        table = {(a, b): self.ask(a, b) for i, a in enumerate(SIX) for b in SIX[i + 1:]}
        wins = {}
        for (a, b), f in table.items():
            r = f.result()
            wins[a, b], wins[b, a] = r.share, 100 - r.share
            if r.endless:
                self.holds(False, f"{r.endless} of {r.points} points never end: {a} against {b}")
        self.say("\nCOUNTERS: how often the shot on the left wins, if both play nothing else")
        self.say("      " + "".join(f"{b:>6}" for b in SIX) + "    all")
        for a in SIX:
            row = [wins[a, b] for b in SIX if b != a]
            self.say(f"   {a} " + "".join("     -" if a == b else f"{wins[a, b]:6.0f}" for b in SIX) + f"{sum(row) / 5:7.0f}")
        for a in SIX:
            best = max((b for b in SIX if b != a), key=lambda b: wins[b, a])
            prey = max((b for b in SIX if b != a), key=lambda b: wins[a, b])
            ok = wins[best, a] >= COUNTER_WINS and wins[a, prey] >= PREY_WINS
            mark = self.holds(ok, f"{a}: its counter {best} wins {wins[best, a]:.0f}%, it beats {prey} {wins[a, prey]:.0f}%")
            self.say(f"{mark}{NAME[a]:15} is beaten by {NAME[best]:15} {wins[best, a]:3.0f}%   beats {NAME[prey]:15} {wins[a, prey]:3.0f}%")

    def against_choice(self, title, hands, least, chooser="best", **settings):
        asked = [(h, self.ask(chooser, h, 0.7, **settings)) for h in hands]
        self.say(f"\n{title}")
        worst = []
        for h, f in asked:
            r = f.result()
            worst.append((r.share, h, r))
            if r.share < least or r.endless:
                self.holds(False, f"{title.split(':')[0].lower()}: {chooser} wins only {r.share:.0f}% against {h}" + (f", {r.endless} never end" if r.endless else ""))
        worst.sort(key=lambda w: w[0])
        for share, h, r in worst[:12]:
            self.say(f"{'   ' if share >= least else ' ! '}{h:9} {share:3.0f}%   {r.shots / r.points:4.1f} shots a point")
        if len(worst) > 12:
            self.say(f"   the other {len(worst) - 12}: {worst[12][0]:.0f}% to {worst[-1][0]:.0f}%")

    def spam(self):
        hands = SIX + [s + p for s in SIX for p in "79346"] + [s + "n" for s in SIX] + ["lo", "dr", "drn", "dr1", "dr3", "lo8", "any", "counter"]
        self.against_choice("SPAM: one who chooses against one who always does the same", hands, CHOICE_WINS)

    def failing(self):
        by, asked = {}, []
        for k, hands in enumerate([("any", "any"), ("best", "best"), ("counter", "any"), ("any", "best"), ("hf", "ht"), ("ts", "hs")]):
            env = dict(os.environ, TELL="1", SEED=str(40 + k), **({"LAB": str(self.lab)} if self.lab else {}))
            asked.append(self.pool.submit(subprocess.run, [BENCH, PACKS, "points", str(self.points), *hands], env=env, capture_output=True, text=True, cwd=HOME))
        for f in asked:
            for line in f.result().stdout.splitlines():
                w = line.split()
                if len(w) < 12 or w[0] not in "AB" or w[1] != "rally" or w[2] not in SIX:
                    continue
                when = w[3] if w[3] == "perfect" else "good" if "good" in w[3] else "early" if w[3] == "EARLY" else "late"
                v = dict(zip(w[4:-1:2], w[5:-1:2]))
                by.setdefault((w[2], when), []).append((w[-1], float(v["net"]), float(v["deep"]), float(v["kmh"])))
        self.say("\nFAILING: what timing does to a shot (out / into the net, height over the net, depth and speed of those that went in)")
        height = {}
        for shot in SIX:
            cells = []
            for when in ("perfect", "good", "early", "late"):
                v = by.get((shot, when), [])
                went_in = [x for x in v if x[0] == "in"] or [("in", 0, 0, 0)]
                n, out, net = max(1, len(v)), sum(x[0] == "OUT" for x in v), sum(x[0] == "NET" for x in v)
                mean = [sum(x[k] for x in went_in) / len(went_in) for k in (1, 2, 3)]
                cells.append(f"{when} {100 * out / n:2.0f}/{100 * net / n:2.0f}% {mean[0]:3.0f} cm {mean[1]:4.1f} m {mean[2]:3.0f}")
                if when == "perfect":
                    height[shot] = mean[0]
                    self.holds(out + net <= 0.03 * n, f"{NAME[shot]}: {100 * (out + net) / n:.0f}% of the perfect ones miss")
                short = sum(x[2] < 3.6 for x in went_in) / len(went_in)
                if when in ("early", "late"):
                    self.holds(short < 0.3, f"{NAME[shot]}: {100 * short:.0f}% of the {when} ones drop dead behind the net")
            self.say(f"   {shot}  " + " | ".join(cells))
        order = height["hf"] < height["tf"] < height["tt"] < height["ht"] and height["hs"] < height["tf"] < height["ts"]
        self.holds(order, "over the net it should be: power flat, finesse flat, finesse topspin, power topspin; the power slice low, the finesse slice floating over the finesse flat")

    def rallies(self):
        r = self.ask("best", "best", 2).result()
        n = r.total("n")
        perfect, winners, misses = 100 * r.total("perfect") / n, r.total("winners"), r.total("out") + r.total("net")
        self.say("\nPOINTS: between two who choose")
        chooses = self.ask("best", "any", 1.5).result().share
        for what, value, low, high, unit in [("one who chooses against one who does not care", chooses, 72, 97, "%"), ("shots a point", r.shots / r.points, 4.5, 9, ""), ("perfect hits", perfect, 18, 40, "%"),
                                             ("misses, of all shots", 100 * misses / n, 3, 12, "%"), ("winners, of all shots", 100 * winners / n, 5, 20, "%"),
                                             ("points won right off the return", 100 * r.returns / r.points, 0, 9, "%"), ("points without an end", r.endless, 0, 0, "")]:
            mark = self.holds(low <= value <= high, f"{what}: {value:.1f}{unit}, should be {low} to {high}")
            self.say(f"{mark}{what:46} {value:5.1f}{unit}")
        self.say("   what they choose: " + ", ".join(f"{k} {100 * v['n'] / n:.0f}%" for k, v in sorted(r.kinds.items(), key=lambda x: -x[1]["n"])))
        for k, v in sorted(r.kinds.items(), key=lambda x: -x[1]["n"]):
            self.say(f"      {k}  {v['kmh'] / v['n']:4.0f} km/h, fastest {v['fastest']:4.0f}, {v['deep'] / v['n'] / 100:4.1f} m deep, meter {v['meter'] / v['n']:3.0f}%, perfect {100 * v['perfect'] / v['n']:3.0f}%, "
                     f"misses {100 * (v['out'] + v['net']) / v['n']:3.0f}%, winners {100 * v['winners'] / v['n']:3.0f}%")

    def edges(self):
        for title, settings in [("on clay", dict(CLAY="1")), ("both tired", dict(TIRED="0.25")), ("unsure hands", dict(SHARP="1.5")), ("very sure hands", dict(SHARP="0.4"))]:
            self.against_choice(f"EDGES, {title}: one who chooses against one who always does the same", SIX, CHOICE_WINS - 4, **settings)

    def computer(self):
        self.against_choice("COMPUTER: against everybody", ["best", "any", "counter"] + SIX + ["hfn", "htn", "tsn", "dr", "lo"], COMPUTER_WINS, chooser="computer")


def main():
    ask = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ask.add_argument("--points", type=int, default=200)
    ask.add_argument("--only", nargs="*", default=["counters", "failing", "spam", "rallies", "edges", "computer"])
    ask.add_argument("--lab", type=pathlib.Path)
    ask.add_argument("--save", type=pathlib.Path)
    ask.add_argument("--workers", type=int, default=8)
    a = ask.parse_args()
    it = Inspection(a.points, a.lab and a.lab.resolve(), a.workers)
    for part in a.only:
        getattr(it, part)()
    it.say(f"\n{'PASSED' if not it.failed else 'FAILED: ' + str(len(it.failed))}")
    for f in it.failed:
        it.say(" ! " + f)
    if a.save:
        a.save.write_text("\n".join(it.lines) + "\n")
    return 1 if it.failed else 0


if __name__ == "__main__":
    sys.exit(main())
