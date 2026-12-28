#!/bin/sh
# Do two computers far apart play the very same match (match/online.h)? Fast and slow lines, lost messages, Original and New. Half a minute.
set -e
cd "$(dirname "$0")/../.."
packs="${PACKS:-packs}"; out=work/match/same; mkdir -p $out
clang -std=gnu11 -O2 -ffp-contract=off -Wall -Wextra -Wno-unused-parameter -Igame -o $out/online game/match/match.c game/match/score.c game/match/online.c game/player/*.c game/flight/*.c game/move/*.c game/swing/*.c game/point/*.c game/play/*.c game/rules/*.c game/rules/shots/*.c tools/match/check_online.c -lm
$out/online "$packs" 12000 0 0 1 & $out/online "$packs" 12000 2 5 2 & $out/online "$packs" 12000 4 20 3 & NEW=1 $out/online "$packs" 12000 3 10 4 & NEW=1 $out/online "$packs" 12000 8 30 5 &
wait
