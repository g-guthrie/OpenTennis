#!/bin/sh
# Builds the bench: build.sh [OUT]. By default work/match/factory/bench.
set -e
cd "$(dirname "$0")/../../.."
out="${1:-work/match/factory/bench}"
mkdir -p "$(dirname "$out")"
nice clang -std=gnu11 -O3 -flto -ffp-contract=off -Wall -Igame -o "$out" tools/match/factory/bench.c \
    game/player/*.c game/flight/*.c game/move/*.c game/swing/*.c game/point/*.c game/play/*.c game/rules/*.c game/rules/shots/*.c -lm
