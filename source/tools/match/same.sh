#!/bin/sh
# Does the game still play exactly as it did, and does everybody change only his own part of a player's record (owners.py)? Plays 1,800 points of the original, 400 of them on clay, and 400 of the new game, with every pro, by the computer and by a simple hand, and compares
# every bone, the ball and the calls of every tick with what was noted before.
#   tools/match/same.sh note      before a change: note how it plays now
#   tools/match/same.sh           after it: "the same", or the first point that differs. About a minute.
set -e
cd "$(dirname "$0")/../.."
packs="${PACKS:-packs}"; out=work/match/same; mkdir -p $out/now
clang -std=gnu11 -O2 -ffp-contract=off -Wall -Wextra -Wno-unused-parameter -Igame -o $out/check game/player/*.c game/flight/*.c game/move/*.c game/swing/*.c game/point/*.c game/play/*.c game/rules/*.c game/rules/shots/*.c tools/match/check_court.c -lm
runs="computer1:FIRST=0,SWAP=8 computer2:FIRST=9,SWAP=8 computer3:FIRST=18,SWAP=8 hand1:FIRST=4,SWAP=8,HUMAN=1 hand2:FIRST=13,SWAP=8,HUMAN=1 hand3:FIRST=22,SWAP=8,HUMAN=1 net:FIRST=2,SWAP=6,HUMAN=1,NET=1 clay1:FIRST=6,SWAP=8,CLAY=1 clay2:FIRST=15,SWAP=8,HUMAN=1,CLAY=1 new1:FIRST=5,SWAP=8,NEW=1 new2:FIRST=14,SWAP=8,HUMAN=1,NEW=1"
for run in $runs; do env $(echo "${run#*:}" | tr , ' ') $out/check "$packs" 200 > $out/now/${run%%:*}.txt & done
wait
for run in $runs; do grep -q "^200 points" $out/now/${run%%:*}.txt || { echo "${run%%:*} did not get to its end"; exit 1; }; done
if [ "$1" = note ]; then rm -rf $out/noted; cp -R $out/now $out/noted; echo "noted: $(cat $out/noted/*.txt | grep -c '^point') points"; exit; fi
for run in $runs; do n=${run%%:*}; cmp -s $out/noted/$n.txt $out/now/$n.txt || { echo "NOT the same: $n"; diff $out/noted/$n.txt $out/now/$n.txt | head -4; bad=1; }; done
python3 tools/match/owners.py > $out/owners.txt || { cat $out/owners.txt; bad=1; }
[ -z "$bad" ] && echo "the same: $(cat $out/now/*.txt | grep -c '^point') points" || exit 1
