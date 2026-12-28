#!/usr/bin/env python3
"""Write the page itself, with a sum of every file beside it (index.html says what for): tools/match/web_index.py index.html OUT"""
import hashlib
import json
import os
import sys


def main():
    source, out = sys.argv[1:]
    sums = {}
    for folder, _, names in os.walk(out):
        for name in names:
            path = os.path.relpath(os.path.join(folder, name), out).replace(os.sep, "/")
            if path.startswith("data/") or path.endswith(".wasm") or (path.endswith(".js") and "/" not in path):
                with open(os.path.join(out, path), "rb") as f:
                    sums[path] = hashlib.sha256(f.read()).hexdigest()[:10]
    with open(os.path.join(out, "data", "movements.json")) as f:
        site = {"sums": dict(sorted(sums.items())), "movements": json.load(f)}
    with open(source) as f:
        page = f.read()
    empty = "const SITE = { sums: {}, movements: {} };"
    assert page.count(empty) == 1
    with open(os.path.join(out, "index.html"), "w") as f:
        f.write(page.replace(empty, "const SITE = " + json.dumps(site, separators=(",", ":")) + ";"))


if __name__ == "__main__":
    main()
