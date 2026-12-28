#!/usr/bin/env python3
"""The desk of the tuning factory: points played by hand, by turns, many boards at a time.

    desk.py open SET AGAINST [--boards N] [--seed N] [--side A|B] [--who A,B] [--lab FILE]
                                begins N points against a hand of the bench (`best`, `ht9`, ...; `me`: one plays both). On odd boards he serves
    desk.py play SET 1:tt7 2:hf9n ...
                                the next shot on those boards: shot, place on the keypad as he sees it (789 deep, 456 sideways, 123 short), n: to the net
    desk.py show SET            all boards that wait for a choice
    desk.py sum [SET ...]       who won, and with which shots points were won and lost
    desk.py again SET           plays the same choices with the tuning as it is now: what has changed?

Nothing is drawn. The bench stops at every ball and tells what one who plays would see; the dice for the timing are thrown only after the choice.
A set is kept as a file of choices (work/match/factory/desk/SET.json), so every point can be looked at again and played on.
"""
import argparse, json, os, pathlib, re, subprocess
from concurrent.futures import ThreadPoolExecutor

HOME = pathlib.Path(__file__).resolve().parents[3]
BENCH, PACKS, DESK = HOME / "work/match/factory/bench", HOME / "packs", HOME / "work/match/factory/desk"


def load(name):
    return json.loads((DESK / f"{name}.json").read_text())


def keep(name, s):
    DESK.mkdir(parents=True, exist_ok=True)
    (DESK / f"{name}.json").write_text(json.dumps(s, indent=1))


def run(s, board):
    b = s["boards"][board]
    env = dict(os.environ, SEED=str(b["seed"]), WHO=s["who"])
    if s["lab"]:
        env["LAB"] = s["lab"]
    hands = ["me", s["against"]] if b["side"] == "A" else [s["against"], "me"]
    choices = "".join(f"{c[:2]} {c[2]} {c[3:]}\n" for c in b["choices"])
    r = subprocess.run([BENCH, PACKS, "turns", *hands], input=choices, env=env, capture_output=True, text=True, cwd=HOME)
    if r.returncode:
        raise SystemExit(r.stdout[-300:] + r.stderr[-300:])
    return [l for l in r.stdout.splitlines() if l[:1] in "AB?=" and not l.startswith("shot")]


def short(line):  # a shot in a few words
    w = line.split()
    v = dict(zip(w[4:-1:2], w[5:-1:2]))
    kind = "" if w[1] == "rally" else w[1] + " "
    meter = f" m{v['meter']}" if v["meter"] != "0" else ""
    run_ = f" run{v['run']}" if float(v["run"]) > 2 else ""
    where = w[-1] if w[-1] in ("OUT", "NET") else ""
    return f"{w[0]} {kind}{w[2]} {w[3]} {v['kmh']}km/h{meter} h{v['from']}{run_} -> {v['deep']}/{v['side']} {where}".rstrip()


def seen(line):
    w = line.split()
    v = {k: w[w.index(k) + 1] for k in ("ticks", "height", "run", "meter", "breath", "going")}
    me, other, f = w[w.index("me") + 1:][:2], w[w.index("other") + 1:][:2], w[w.index("frames") + 1:]
    frames = " ".join(f"{n}{x}" for n, x in zip(("tf", "tt", "ts", "hf", "ht", "hs"), f))
    return f"{w[1]}? {w[6]} h{v['height']} run{v['run']} meter{v['meter']} {v['ticks']}t | me {me[0]}/{me[1]} he {other[0]}/{other[1]} going{v['going']} | {frames}"


def tells(s, boards, since=2):
    with ThreadPoolExecutor(8) as pool:
        for n, lines in zip(boards, pool.map(lambda n: run(s, n), boards)):
            shots = [short(l) for l in lines if l[0] in "AB"]
            end = lines[-1] if lines else "?"
            b = s["boards"][n]
            b["won"] = None if end[0] != "=" else end[2] == b["side"] or s["against"] == "me" and end[2]
            print(f"{n}{b['side']} " + " ; ".join(shots[-since:]))
            print("     " + (("WON" if b["won"] is True else "lost" if b["won"] is False else f"{b['won']} wins") if end[0] == "=" else seen(end)))


def main():
    ask = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ask.add_argument("do", choices=["open", "play", "show", "sum", "again"])
    ask.add_argument("set", nargs="*")
    ask.add_argument("--boards", type=int, default=8)
    ask.add_argument("--seed", type=int, default=100)
    ask.add_argument("--side")
    ask.add_argument("--who", default="0,0")
    ask.add_argument("--lab", default="")
    a = ask.parse_args()
    if a.do == "open":
        name, against = a.set
        s = dict(against=against, who=a.who, lab=a.lab, boards={str(n + 1): dict(seed=a.seed + n, side=a.side or "BA"[n % 2], choices=[]) for n in range(a.boards)})
        tells(s, list(s["boards"]), 3)
        keep(name, s)
    elif a.do == "play":
        s = load(a.set[0])
        moved = []
        for word in a.set[1:]:
            n, choice = word.split(":")
            if not re.fullmatch(r"(tf|tt|ts|hf|ht|hs|lo|dr)[1-9]n?", choice):
                raise SystemExit(f"{word}?")
            s["boards"][n]["choices"].append(choice)
            moved.append(n)
        tells(s, moved)
        keep(a.set[0], s)
        ends = [b.get("won") for b in s["boards"].values()]
        print(f"won {sum(e is True or e == 'A' for e in ends)} lost {sum(e is False or e == 'B' for e in ends)} open {ends.count(None)}")
    elif a.do in ("show", "again"):
        s = load(a.set[0])
        tells(s, [n for n, b in s["boards"].items() if a.do == "again" or b.get("won") is None], 3 if a.do == "show" else 99)
    else:
        for name in a.set or sorted(p.stem for p in DESK.glob("*.json")):
            s = load(name)
            ends = [b.get("won") for b in s["boards"].values()]
            last = {}
            for b in s["boards"].values():
                if b.get("won") in (True, False) and b["choices"]:
                    k = last.setdefault(b["choices"][-1][:2], [0, 0])
                    k[0 if b["won"] else 1] += 1
            print(f"{name:14} against {s['against']:9} won {sum(e is True or e == 'A' for e in ends):2} lost {sum(e is False or e == 'B' for e in ends):2} open {ends.count(None)}   my last shot: "
                  + ", ".join(f"{k} {w}-{l}" for k, (w, l) in sorted(last.items())))


if __name__ == "__main__":
    main()
