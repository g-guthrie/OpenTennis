#!/usr/bin/env python3
"""The settings of the tuning factory: try some, and keep them when they are good.

    python3 tools/match/factory/tune.py SHEET [--keep]

A SHEET says what is to be another than usual, one lever a line; what follows # is left out:
    spin 1200 2700 -2400 1100 3200 -3000      a lever of the shots: tap flat, tap topspin, tap slice, held flat, held topspin, held slice
    good 4                                    a lever of the whole game
    meets tf 4 5 9 4 8 8                      against a tapped flat, how many frames each of the six has (also: against, strength, calm, takes)
    return speed 80                           a lever of the other strokes
It writes SHEET with the ending .lab, as the bench and the inspection take it. --keep makes them the usual ones, in game/play/lab_words.c.
"""
import pathlib, re, sys

HOME = pathlib.Path(__file__).resolve().parents[3]
WORDS = HOME / "game/play/lab_words.c"
SHORT = ["tf", "tt", "ts", "hf", "ht", "hs"]
MATCH = dict(meets="PERFECT", against="PRECISE", strength="STRENGTH", calm="CALM", takes="BORROWS")
ROW = {"tf": "tap flat", "tt": "tap topspin", "ts": "tap slice", "hf": "held flat", "ht": "held topspin", "hs": "held slice"}


def names(source, table):
    return re.findall(r'"([\w-]+)"', re.search(rf"{table}\[\w+\] = \{{(.*?)\}};", source, re.S)[1])


def replaced(source, pattern, new, line):
    source, n = re.subn(pattern, lambda m: m[1] + new + m[2], source, count=1, flags=re.S)
    if n != 1:
        raise SystemExit(f"where is that kept? {line}")
    return source


def main():
    sheet, keeps, source = pathlib.Path(sys.argv[1]), "--keep" in sys.argv, WORDS.read_text()
    shots, others = names(source, "LAB_SHOT_NAME"), names(source, "LAB_OTHER_NAME")
    lines = []
    for line in sheet.read_text().splitlines():
        w = line.split("#")[0].split()
        if not w:
            continue
        if w[0] in MATCH:
            lines += [f"{shots[i]} {w[0]}-{shots[SHORT.index(w[1])]} {v}" for i, v in enumerate(w[2:])]
            source = replaced(source, rf"(USUAL_MATCH\[.*?\[MATCH_{MATCH[w[0]]}\] = \{{.*?/\* {ROW[w[1]]} *\*/ \{{)[^}}]*(\}})", "{:>5}, {:>4}, {:>4},         {:>4}, {:>4}, {:>4} ".format(*w[2:]), line)
        elif w[0] in others:
            lines.append(" ".join(w))
        elif len(w) == 7:
            lines += [f"{shots[i]} {w[0]} {v}" for i, v in enumerate(w[1:])]
            cells = [v + "f" if "." in v else v for v in w[1:]]
            source = replaced(source, rf'(\{{ "{w[0]}",[^\n]*?\{{)[^{{}}]*(\}} \}},\n)', " " + ", ".join(f"{v:>6}" for v in cells) + " ", line)
        elif len(w) == 2:
            lines.append(f"all {w[0]} {w[1]}")
            source = replaced(source, rf'(\{{ "{w[0]}",[^\n]*?\{{)[^{{}}]*(\}} \}},\n)', f" {w[1] + 'f' if '.' in w[1] else w[1]} ", line)
        else:
            raise SystemExit(f"what does that mean? {line}")
    sheet.with_suffix(".lab").write_text("\n".join(lines) + "\n")
    if keeps:
        WORDS.write_text(source)
        print(f"{len(lines)} settings are the usual ones now. To be sure, build the bench: with the sheet and without it must be the same match.")


if __name__ == "__main__":
    main()
