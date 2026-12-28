#!/usr/bin/env python3
"""Lay the packed files out for the browser: what a match needs to begin, then the rest of the movements in pieces, and two files for every
player and court, of which the second has the full pictures. Players, courts and movements are taken from light/ (lighter.py).

  python3 tools/match/web_data.py packs work/match/web/data

movements.json says how the movements were cut. A piece can be used as soon as it is there, so none is large. Standard library only.
"""
import gzip
import hashlib
import json
import os
import shutil
import struct
import sys

PLAIN = {"screen.ts4u": "screen", "players.txt": "players", "actions.txt": "actions", "tuning.txt": "tuning", "shots.txt": "shots",
         "targets.txt": "targets", "swings.txt": "swings"}
PIECE = 6 << 20


def put(path, data):
    """What gets much smaller is packed with gzip; files.js looks at how a file begins."""
    small = gzip.compress(data, 9, mtime=0)
    with open(path, "wb") as f:
        f.write(small if len(small) < 0.9 * len(data) else data)


def by_columns(data, tables):
    """Tables pack better when the same byte of every row lies together. tables: (bytes of a row, rows, whether each row only says by how
    much it differs from the one before), one after the other from the start; files.js puts it back."""
    head, out, at = struct.pack("<4sI", b"ROWS", len(tables)), [], 0
    for row, rows, is_difference in tables:
        part = data[at:at + row * rows]
        at += row * rows
        head += struct.pack("<3I", row, rows, is_difference)
        if is_difference:
            numbers = struct.unpack("<%dI" % rows, part)
            part = struct.pack("<%dI" % rows, *((b - a) & 0xFFFFFFFF for a, b in zip((0,) + numbers, numbers)))
        out += [part[k::row] for k in range(row)]
    return head + b"".join(out) + data[at:]


def put_file(source, path):
    with open(source, "rb") as f:
        put(path, f.read())


def read_sounds(path):
    with open(path) as f:
        rows = [line.split("#")[0].split() for line in f]
    return {w[0]: {"loud": float(w[1]), "loops": w[2] == "loop", "clips": w[3:]} for w in rows if w}


def pack_sounds(folder, out):
    """A file for every list of sounds: the length of a head, the head (JSON: the sounds, and the name and size of each clip), the clips.
    Clips that more than one list has lie in shared.bin, once, whatever they are called."""
    lists = {n[:-4]: read_sounds(os.path.join(folder, n)) for n in sorted(os.listdir(folder)) if n.endswith(".txt")}
    data, wanted = {}, {}
    for name, sounds in lists.items():
        for sound in sounds.values():
            for i, clip in enumerate(sound["clips"]):
                with open(os.path.join(folder, "clips", clip), "rb") as f:
                    whole = f.read()
                sound["clips"][i] = key = "c" + hashlib.sha256(whole).hexdigest()[:10]  # a name of digits alone would lose its place in JavaScript
                data[key] = whole
                wanted.setdefault(key, set()).add(name)
    lists["shared"] = {}
    for name, sounds in lists.items():
        here = [k for k in data if wanted[k] == {name} or (len(wanted[k]) > 1 and name == ("all" if "all" in wanted[k] else "shared"))]
        head = json.dumps({"sounds": sounds, "sizes": {k: len(data[k]) for k in here}}).encode()
        with open(os.path.join(out, name + ".bin"), "wb") as f:
            f.write(struct.pack("<I", len(head)) + head + b"".join(data[k] for k in here))


def main():
    packs, out = sys.argv[1:]
    os.makedirs(os.path.join(out, "players"), exist_ok=True)
    for name, short in PLAIN.items():
        (shutil.copyfile if name.endswith(".txt") else put_file)(os.path.join(packs, name), os.path.join(out, short + (".txt" if name.endswith(".txt") else ".bin")))
    shutil.copyfile(os.path.join(packs, "faces.jpg"), os.path.join(out, "faces.jpg"))
    os.makedirs(os.path.join(out, "courts"), exist_ok=True)
    light = os.path.join(packs, "light")
    for kind in ("courts", "players"):
        for name in os.listdir(os.path.join(light, kind)):
            with open(os.path.join(light, kind, name), "rb") as f:
                data = f.read()
            if data[:4] == b"TS4S":
                corners, indices = struct.unpack_from("<2I", data, 8)
                data = by_columns(data, [(80, 1, 0), (32, corners, 0), (4, indices, 1)])
            put(os.path.join(out, kind, name), data)
    with open(os.path.join(packs, "moves.ts4l"), "rb") as f:
        data = f.read()
    put(os.path.join(out, "moves.bin"), by_columns(data, [(4, len(data) // 4, 0)]))
    os.makedirs(os.path.join(out, "sounds"), exist_ok=True)
    pack_sounds(os.path.join(packs, "sounds"), os.path.join(out, "sounds"))
    with open(os.path.join(light, "recordings.ts4r"), "rb") as f:
        data = f.read()
    count, _, enough = struct.unpack_from("<3I", data, 8)
    described = min(struct.unpack_from("<I", data, 32 + 16 * i)[0] for i in range(count))    # from there on they are movements
    cuts = [0, enough] + list(range(enough + PIECE, len(data), PIECE)) + [len(data)]
    for i, (a, b) in enumerate(zip(cuts, cuts[1:])):
        put(os.path.join(out, "movements%d.bin" % i), data[a:b] if i else by_columns(data[a:b], [(4, described // 4, 0)]))
    with open(os.path.join(out, "movements.json"), "w") as f:
        json.dump({"size": len(data), "pieces": len(cuts) - 1}, f)


if __name__ == "__main__":
    main()
