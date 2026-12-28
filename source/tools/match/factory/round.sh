#!/bin/sh
# One round of the factory: round.sh SHEET [POINTS]. Reads the sheet (tune.py), teaches the thinking player the game as it is then, inspects it.
set -e
cd "$(dirname "$0")/../../.."
sheet="$1"
lab="${sheet%.*}.lab"
python3 tools/match/factory/tune.py "$sheet"
python3 tools/match/factory/learn.py --rounds 2 --points "${LEARN:-200}" --lab "$lab" >"${sheet%.*}.learnt"
python3 tools/match/factory/inspection.py --points "${2:-100}" --lab "$lab" >"${sheet%.*}.inspected" || true
grep -v '^ ! spam\|^ ! computer:\|^ ! edges' "${sheet%.*}.inspected"
