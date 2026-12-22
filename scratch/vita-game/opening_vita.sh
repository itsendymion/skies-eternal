#!/bin/zsh
# opening_vita.sh [FRAMES [SECONDS [ARG…]]]: the opening on the Vita, its times and its random numbers against the Mac's.
cd ${0:A:h}/../..
F=${1:-3600}; S=${2:-200}; shift 2 2>/dev/null
python3 -B scratch/vita-game/play.py run --seconds $S "env VITA_PROBE=1" "$@" --cheat @tools/routes/opening-antonio-battle.cheat --frames $F --press "$(cat tools/routes/opening-pirate-isle.txt)" | grep "frames to\|over\|stopped\|crash\|still"
L=$(ls -d build/vita-game/runs/* | tail -1)
echo "$(wc -l < $L/rng.txt) frames of random numbers; differences from the Mac's:"
diff <(head -n $(($(wc -l < $L/rng.txt))) build/vita-game/compare/mac/rng.txt) $L/rng.txt | head -4
