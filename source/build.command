#!/bin/sh
# Builds the game again from this folder into the one above. Needs Emscripten: brew install emscripten
set -e
cd "$(dirname "$0")"
here="$PWD"
PACKS="$here/packs" sh tools/match/build_web.sh "${1:-$here/..}"
