#!/bin/sh
# Builds the standalone match for a browser into work/match/web, or into the folder given. Needs emcc and the packed files in packs.
#   tools/match/build_web.sh && python3 -m http.server 8490 --bind 127.0.0.1 --directory work/match/web
# PACKS: where the packed files are, if not in packs.
set -e
here="$(cd "$(dirname "$0")" && pwd)"
cd "$here/../.."
out="${1:-work/match/web}"
packs="${PACKS:-packs}"
mkdir -p "$out/data"
python3 "$here/web_data.py" "$packs" "$out/data"
cp game/platform/web/*.js "$out/"
mkdir -p "$out/server"
cp game/platform/web/server/*.mjs game/platform/web/server/worker.js "$out/server/"
cp game/platform/web/server/wrangler.jsonc "$out/"
cp game/platform/web/server/assetsignore "$out/.assetsignore"
emcc -std=gnu11 -O3 -msimd128 -ffp-contract=off -Wall -Wextra -Wno-unused-parameter game/platform/web/main.c game/match/*.c game/player/*.c game/flight/*.c game/move/*.c game/swing/*.c game/point/*.c game/play/*.c game/rules/*.c game/rules/shots/*.c game/screen/*.c \
    -o "$out/match.js" -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=134217728 \
    -sSTACK_SIZE=1048576 -sEXPORTED_FUNCTIONS=_malloc -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAPU32,HEAPF32,UTF8ToString
python3 "$here/web_index.py" game/platform/web/index.html "$out"
ls -l "$out/match.js" "$out/match.wasm"
