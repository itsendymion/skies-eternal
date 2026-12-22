#!/bin/zsh
# The whole Vita build: widened sources, game code, runtime, link. `build.sh quick` skips the first two.
set -e -o pipefail
cd ${0:A:h}/../..
mkdir -p build/vita-game
# the game's objects are the profiler's or not, and a quick build would keep them as they are
kind=build/vita-game/objects-kind.txt
if [[ $1 == quick && "$(cat $kind 2>/dev/null)" != "profile=$VITA_PROFILE exact=$VITA_EXACT" ]]; then
    echo "the game's objects are of the other kind (profiler or plain): building them too"
    set --
fi
[[ $1 == quick ]] || rm -f $kind
python3 -B scratch/vita-game/sound_calls.py
[[ $1 == quick ]] || { python3 -B scratch/vita-game/widen.py | head -1; python3 -B scratch/vita-game/survey.py --widened --asserts game engine musyx; }
echo "profile=$VITA_PROFILE exact=$VITA_EXACT" > $kind
python3 -B scratch/vita-game/runtime.py | grep -v "^\["
python3 -B scratch/vita-game/link.py
python3 -B scratch/vita-game/sound_calls.py check
