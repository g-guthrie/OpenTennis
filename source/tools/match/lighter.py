#!/usr/bin/env python3
"""Make the packs light enough to be loaded in a moment: packs/light, which web_data.py lays out for the browser.

  sh tools/match/often.sh && python3 tools/match/lighter.py packs

Pictures become AVIF, and each lies there twice: a small one within the pack, that a match can begin with, and the full one in a file beside it
(NAME-full.bin) that comes after. The movements are put in the order in which they are likely to be wanted (often.sh).
Needs avifenc and magick. What has been made before is taken from light/made.
"""
import concurrent.futures
import hashlib
import os
import struct
import subprocess
import sys
import tempfile

FULL, SMALL = ["-q", "70"], ["-q", "50"]
SMALLER = 8                       # times, each way
BEGINS_WITH = 3 << 20             # bytes of movements, beside what describes them all


def run(*what): subprocess.run(what, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def is_grey(picture):
    if picture[:4] == b"\x89PNG":
        return False
    at = 2
    while True:
        mark, size = struct.unpack_from(">HH", picture, at)
        if 0xFFC0 <= mark <= 0xFFC2:
            return picture[at + 9] == 1
        at += 2 + size


def avif(picture, made):
    """(small, full) of a JPEG or PNG"""
    name = hashlib.sha256(picture + repr((FULL, SMALL, SMALLER)).encode()).hexdigest()[:24]
    paths = [os.path.join(made, name + end) for end in (".small", ".full")]
    if not all(map(os.path.exists, paths)):
        how = ["-s", "4", "-j", "1", "-d", "8", "--qalpha", "90", "-y", "400" if is_grey(picture) else "444"]
        with tempfile.TemporaryDirectory() as d:
            whole, small = os.path.join(d, "whole" + (".png" if picture[:4] == b"\x89PNG" else ".jpg")), os.path.join(d, "small.png")
            with open(whole, "wb") as f:
                f.write(picture)
            run("magick", whole, "-strip", "-filter", "box", "-resize", "%f%%" % (100 / SMALLER), small)
            for source, quality, path in ((small, SMALL, paths[0]), (whole, FULL, paths[1])):
                run("avifenc", *quality, *how, source, os.path.join(d, "out.avif"))
                os.replace(os.path.join(d, "out.avif"), path)
    return [open(p, "rb").read() for p in paths]


def lay(pictures):
    """The table of where each lies, and all of them."""
    table, at = b"", 0
    for p in pictures:
        table += struct.pack("<II", at, len(p))
        at += len(p) + -len(p) % 4
    return table, b"".join(p + b"\0" * (-len(p) % 4) for p in pictures)


def places(data):
    """Where in a pack the table of its pictures is, how many there are, and where the pictures begin: model.c, stadium.c"""
    if data[:4] == b"TS4P":
        tables = [struct.unpack_from("<II", data, 8 + 8 * i) for i in range(6)]
        return tables[4][0], tables[4][1], tables[5][0]
    assert data[:4] == b"TS4S"
    corners, indices, parts, pictures, kinds, seats, slides = struct.unpack_from("<7I", data, 8)
    end = 80 + 32 * corners + 4 * indices + 52 * parts + 20 * kinds + 32 * seats + 72 * slides    # the head, and the records of stadium.c
    return end, pictures, end + 8 * pictures


def lighten(source, target, made, pool):
    with open(source, "rb") as f:
        data = f.read()
    table, count, start = places(data)
    pictures = [data[start + at:start + at + size] for at, size in (struct.unpack_from("<II", data, table + 8 * i) for i in range(count))]
    both = list(pool.map(lambda p: avif(p, made), pictures))
    rows, small = lay([b[0] for b in both])
    out = bytearray(data[:start]) + small
    out[table:table + len(rows)] = rows
    if data[:4] == b"TS4P":
        struct.pack_into("<I", out, 8 + 8 * 5 + 4, len(small))
    rows, full = lay([b[1] for b in both])
    with open(target + ".bin", "wb") as f:
        f.write(out)
    with open(target + "-full.bin", "wb") as f:
        f.write(struct.pack("<I", count) + rows + full)
    print("%-24s %5.2f MB: %5.2f to begin with, %5.2f of pictures after it" % (os.path.basename(source), len(data) / 1e6, len(out) / 1e6, len(full) / 1e6))


def order(source, target, lists):
    """recordings.ts4r with the same recordings, laid in the order of the lists. At 16 in the file: how much of it a match can begin with."""
    with open(source, "rb") as f:
        data = bytearray(f.read())
    count = struct.unpack_from("<I", data, 8)[0]
    rows = [list(struct.unpack_from("<4I", data, 20 + 16 * i)) for i in range(count)]
    starts = sorted(r[3] for r in rows)
    ends = dict(zip(starts, starts[1:] + [len(data)]))
    wanted, seen = [], set()
    for path in lists:
        for line in open(path):
            at = int(line.split()[0])
            if at not in seen:
                seen.add(at)
                wanted.append(at)
    wanted += [at for at in starts if at not in seen]
    to, at, parts = {}, starts[0], []
    enough = 0
    for old in wanted:
        to[old] = at
        parts.append(data[old:ends[old]])
        at += ends[old] - old
        if at - starts[0] <= BEGINS_WITH:
            enough = at
    for i, r in enumerate(rows):
        struct.pack_into("<I", data, 20 + 16 * i + 12, to[r[3]])
    struct.pack_into("<I", data, 16, enough)
    with open(target, "wb") as f:
        f.write(data[:starts[0]] + b"".join(parts))
    assert at == len(data)
    print("a match can begin with %.1f of %.1f MB of movements" % (enough / 1e6, len(data) / 1e6))


def main():
    packs = sys.argv[1]
    light, made = os.path.join(packs, "light"), os.path.join(packs, "light", "made")
    for d in ("players", "courts", "made"):
        os.makedirs(os.path.join(light, d), exist_ok=True)
    order(os.path.join(packs, "recordings.ts4r"), os.path.join(light, "recordings.ts4r"), sys.argv[2:4])
    with concurrent.futures.ThreadPoolExecutor(6) as pool:
        for kind, end in (("players", ".ts4p"), ("courts", ".ts4s")):
            for name in sorted(os.listdir(os.path.join(packs, kind))):
                if name.endswith(end):
                    lighten(os.path.join(packs, kind, name), os.path.join(light, kind, name[:-5]), made, pool)


if __name__ == "__main__":
    main()
