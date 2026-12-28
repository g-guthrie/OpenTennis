#!/usr/bin/env python3
"""Does every part of a player's record (game/play/state.h) belong to somebody, and does nobody else change it?

    python3 tools/match/owners.py        "every field has its owner", or who changes what is not theirs. A few seconds.

The owner stands in state.h behind each group or field: "By legs", "By court.c, ball.c". The parts are listed at the top of that file.
clang says what each function writes: assignments, ++ and --, and addresses given away that may be written through.
"""
import concurrent.futures, glob, json, os, re, subprocess, sys

sys.setrecursionlimit(100000)
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../.."))
ANYBODY = {"signal"}  # a signal may be raised by anyone
BIRTH = {("player.c", "open_player"), ("player.c", "player_plays_as")}


def owners():
    text = open("game/play/state.h").read()
    parts = {name: set(re.findall(r"\w+\.c", files)) for name, files in re.findall(r"^//   (\w+)((?: +\w+\.c)+)", text, re.M)}
    for name, file in re.findall(r"(\w+)  (\w+\.c)", re.search(r"^//   waiting.*$", text, re.M)[0]):
        parts[name] = {file}
    body = text[text.index("struct State {"):]
    body = body[:body.index("\n};")]
    owner, missing = {}, []
    depth = 0
    for line in body.split("\n")[1:]:
        field = re.search(r"(\w+)(?:\[\w+\])?;", line)
        depth += line.count("{") - line.count("}")
        if depth or not field or "{" in line:
            continue
        by = re.search(r"\bBy ([\w., ]+)", line)
        names = re.findall(r"\w+(?:\.c)?", by[1]) if by else []
        owner[field[1]] = set().union(*(parts.get(n, {n}) for n in names)) if names else set()
        if not names and field[1] not in ANYBODY:
            missing.append(field[1])
    return owner, missing


def writes(node, function, out, how):
    kind, inner = node.get("kind"), node.get("inner", [])
    if kind == "FunctionDecl":
        function = node.get("name")
    if (kind == "BinaryOperator" and node.get("opcode") == "=") or kind == "CompoundAssignOperator":
        writes(inner[0], function, out, "writes")
        return writes(inner[1], function, out, None)
    if kind == "UnaryOperator" and node.get("opcode") in ("++", "--"):
        return writes(inner[0], function, out, "writes")
    if kind == "UnaryOperator" and node.get("opcode") == "&":
        return writes(inner[0], function, out, None if "const" in node["type"]["qualType"] else "gives away")
    if kind == "ImplicitCastExpr" and node.get("castKind") == "BitCast" and "const" in node["type"]["qualType"]:
        return None  # memcpy from it
    if kind == "ArraySubscriptExpr":
        writes(inner[0], function, out, how)
        return writes(inner[1], function, out, None)
    if kind == "MemberExpr" and how:
        path, at = [], node
        while at.get("kind") in ("MemberExpr", "ArraySubscriptExpr", "ParenExpr", "ImplicitCastExpr"):
            if at["kind"] == "ImplicitCastExpr" and at.get("castKind") == "LValueToRValue":
                break
            if at["kind"] == "MemberExpr":
                path.append(at["name"])
                of = at["inner"][0].get("type", {})
                name = of.get("desugaredQualType", of.get("qualType", ""))
                if name.replace("struct ", "").strip(" *") == "State":
                    out.append((path[::-1], function, how))
                    break
            at = at["inner"][0]
        return None
    for i in inner:
        if i:
            writes(i, function, out, how if kind in ("ParenExpr", "ImplicitCastExpr", "ConditionalOperator") else None)


def of_file(file):
    made = subprocess.run(["clang", "-std=gnu11", "-w", "-Igame", "-Xclang", "-ast-dump=json", "-fsyntax-only", file], capture_output=True)
    if made.returncode:
        sys.exit(made.stderr.decode())
    out = []
    for d in json.loads(made.stdout)["inner"]:
        if d.get("kind") == "FunctionDecl" and any(x.get("kind") == "CompoundStmt" for x in d.get("inner", [])):
            writes(d, None, out, None)
    return os.path.basename(file), out


def main():
    owner, missing = owners()
    wrong = ["%s has no owner" % m for m in missing]
    files = glob.glob("game/play/*.c") + glob.glob("game/rules/**/*.c", recursive=True)
    with concurrent.futures.ThreadPoolExecutor(6) as pool:
        for file, out in pool.map(of_file, files):
            for path, function, how in out:
                if path[0] not in ANYBODY and file not in owner.get(path[0], set()) and (file, function) not in BIRTH:
                    wrong.append("%s: %s() %s %s, which belongs to %s" % (file, function, how, ".".join(path), ", ".join(sorted(owner.get(path[0], ["nobody"])))))
    print("\n".join(sorted(set(wrong))) or "every field has its owner")
    return bool(wrong)


if __name__ == "__main__":
    sys.exit(main())
