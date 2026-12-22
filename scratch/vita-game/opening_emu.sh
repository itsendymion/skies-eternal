#!/bin/zsh
# opening_emu.sh [FRAMES [SECONDS]]: the opening in the emulator, its random numbers against the Mac's.
cd ${0:A:h}/../..
F=${1:-6000}
scratch/vita-game/emu.sh ${2:-70} ${EXTRA:+"$EXTRA"} --no-scripts --fast --mute --frames $F --trace-rng ux0:/data/skies-game/rng.txt --card-dir ux0:/data/skies-game/card \
    --cheat ux0:/data/skies-game/cheat.txt --press "$(cat tools/routes/opening-pirate-isle.txt)" 2>&1 | grep "frames to\|rror" | cut -c1-200 | tail -3
D="$HOME/Library/Application Support/Vita3K/Vita3K/fs/ux0/data/skies-game"
wc -l < "$D/rng.txt"
diff build/vita-game/compare/mac/rng.txt "$D/rng.txt" | head -6
