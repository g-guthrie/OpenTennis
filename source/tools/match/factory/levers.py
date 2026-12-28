#!/usr/bin/env python3
"""Is every lever of the new game connected? Each is moved to the one end and to the other, and some points must then go another way.

    python3 tools/match/factory/levers.py [WORD ...]      only the levers with such a word in them
"""
import concurrent.futures, os, pathlib, subprocess, sys, tempfile

HOME = pathlib.Path(__file__).resolve().parents[3]
BENCH, PACKS = HOME / "work/match/factory/bench", HOME / "packs"
# Between them these matches have everything: all shots to all places, the net, lobs and drop shots, the tired, two-handed and one-handed players
MATCHES = [("any", "any", 14, {}), ("best", "computer", 14, {"WHO": "0,1"}), ("computer", "best", 14, {"WHO": "2,3", "TIRED": "0.3"}), ("lo", "drn", 10, {}),
           ("tfn", "lo", 10, {}), ("any", "computer", 24, {"WHO": "1,0", "SHARP": "1.6"}), ("counter", "best", 40, {}), ("any", "any", 220, {}), ("computer", "lo", 80, {}), ("ts", "hs", 60, {}), ("dr", "best", 60, {})]


def plays(k, line):
    near, far, points, settings = MATCHES[k]
    with tempfile.NamedTemporaryFile("w", suffix=".lab") as f:
        f.write(line + "\n")
        f.flush()
        env = dict(os.environ, LAB=f.name, SEED=str(3 + k), TELL="1", **settings)
        r = subprocess.run([BENCH, PACKS, "points", str(points), near, far], env=env, capture_output=True, text=True, cwd=HOME)
    if r.returncode:
        raise RuntimeError(line + ": " + r.stdout[-200:] + r.stderr[-200:])
    return r.stdout


def main():
    words = [l.split("|") for l in subprocess.run([BENCH, "words"], capture_output=True, text=True, check=True).stdout.splitlines()]
    words = [w for w in words if not sys.argv[1:] or any(a in w[0] + " " + w[1] for a in sys.argv[1:])]
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        usual = list(pool.map(lambda k: plays(k, "# as usual"), range(len(MATCHES))))

        def moves(w):
            ends = [v for v in (w[6], w[5]) if float(v) != float(w[8])]
            return any(plays(k, f"{w[0]} {w[1]} {v}") != usual[k] for k in range(len(MATCHES)) for v in ends)

        # Some do nothing until something else is set: then together with that
        with_ = {"side-kick": "sidespin 2000"}
        def moves_too(w):
            if w[1] not in with_:
                return False
            plus = f"{w[0]} {with_[w[1]]}\n"
            return plays(0, plus + f"{w[0]} {w[1]} {w[6]}") != plays(0, plus)

        dead = [w for w, does in zip(words, pool.map(moves, words)) if not does]
        dead = [w for w in dead if not moves_too(w)]
    print(f"{len(words)} levers, {len(words) - len(dead)} change the match")
    for w in dead:
        print(f" ! nothing comes of {w[0]} {w[1]} ({w[2]}: {w[3]})")
    return 1 if dead else 0


if __name__ == "__main__":
    sys.exit(main())
