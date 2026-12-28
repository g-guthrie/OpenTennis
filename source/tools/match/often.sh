#!/bin/sh
# Plays matches of all kinds and writes which recordings they used: work/match/same/often.txt those of the two a match begins with,
# often_all.txt those of everybody. For lighter.py. A minute.
set -e
cd "$(dirname "$0")/../.."
packs="${PACKS:-packs}"; out=work/match/same; mkdir -p $out/often
rm -f $out/often/*
clang -std=gnu11 -O2 -ffp-contract=off -Igame -Dmix_recordings=mixes -c -o $out/often/recording.o game/player/recording.c
clang -std=gnu11 -O2 -ffp-contract=off -Igame -o $out/often_run tools/match/often.c $out/often/recording.o game/match/match.c game/match/score.c $(ls game/player/*.c | grep -v /recording.c) game/flight/*.c game/move/*.c game/swing/*.c game/point/*.c game/play/*.c game/rules/*.c game/rules/shots/*.c -lm
play() { $out/often_run "$packs" ${POINTS:-1000} $2 $3 $4 $5 > "$out/often/$1.txt" & }
play two1 -1 0 0 0; play two2 -1 0 1 0; play two3 -1 1 1 0; play two4 -1 0 1 1; wait
play all1 0 0 1 0; play all2 9 0 0 0; play all3 4 0 1 1; play all4 13 1 1 0; play all5 18 1 0 1; play all6 22 0 1 0; wait
sum() { awk '{ n[$1] += $2 } END { for (at in n) print at, n[at] }' "$@" | sort -k2nr -k1n; }
sum $out/often/two*.txt > $out/often.txt
sum $out/often/all*.txt > $out/often_all.txt
wc -l $out/often.txt $out/often_all.txt
