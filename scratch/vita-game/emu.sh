#!/bin/zsh
# Starts the Vita build in Vita3K on this Mac, to see that it boots; its speeds mean nothing.
#     scratch/vita-game/emu.sh SECONDS ARGUMENT...
# Arguments go to the game one a line ("env NAME=VALUE" sets a variable). Needs build/vita-game/disc.iso.
build=${0:A:h}/../../build; build=${build:A}
home="$HOME/Library/Application Support/Vita3K/Vita3K"
data="$home/fs/ux0/data/skies-game"
limit=$1; shift
mkdir -p "$data" "$home/fs/ux0/app/SKYP00006"
[[ -e "$data/disc.iso" ]] || ln "$build/vita-game/disc.iso" "$data/disc.iso"
unzip -qo $build/vita-game/app/game.vpk -d "$home/fs/ux0/app/SKYP00006"
rm -f "$data"/{output,errors,ended,frames,rng}.txt
print -l -- --disc ux0:/data/skies-game/disc.iso "env VITA_FLUSH=1" "$@" > "$data/arguments.txt"
/Applications/Vita3K.app/Contents/MacOS/Vita3K --frontend sdl -c $build/vita-gles/emu/config.yml -r SKYP00006 > $build/vita-game/emu.log 2>&1 &
pid=$!
for i in {1..$limit}; do
    sleep 1
    kill -0 $pid 2>/dev/null || break
    [[ -s "$data/ended.txt" ]] && break
done
kill $pid 2>/dev/null; sleep 3   # time to write out its files
kill -9 $pid 2>/dev/null   # it ignores the polite signal and would go on writing to the log
echo "after $i s"
tail -n 30 "$data/errors.txt"; echo ---; tail -n 30 "$data/output.txt"
