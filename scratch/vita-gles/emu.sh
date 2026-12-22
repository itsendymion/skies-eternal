#!/bin/zsh
# Runs the Vita app in the Vita3K emulator on this Mac with one frame after another, and
# captures the emulator's window: whether it starts, its shaders compile and it draws right.
# Its speeds mean nothing.
#
#     scratch/vita-gles/emu.sh [SESSION/FRAME ...]      (default: the eight upload.sh sends)
#
# Needs libshacccg.suprx in the emulator's ur0/data. Writes build/vita-gles/look.png. The
# app's own pictures come out black here: the emulator leaves the GPU's picture on the GPU.
set -e
tools=${0:A:h}
build=$tools/../../build/vita-gles; build=${build:A}
home="$HOME/Library/Application Support/Vita3K/Vita3K"
data="$home/fs/ux0/data/skies-vita"
frames=($@)
(( $#frames )) || frames=(shop/900 shop/2220 opening/3000 opening/6195 opening/22500 opening/34600 s35-sail/14000 s35-sail/15600)
mkdir -p $build/emu "$data/frames" "$home/fs/ux0/app/SKYP00005"
[[ $build/emu/win -nt $tools/win.swift ]] || swiftc -O $tools/win.swift -o $build/emu/win
sed "s/^memory-mapping: .*/memory-mapping: ${EMU_MAPPING:-double-buffer}/" "$home/config.yml" > $build/emu/config.yml
unzip -qo $build/app/frames.vpk -d "$home/fs/ux0/app/SKYP00005"
rm -f $build/emu/*.png(N)
for f in $frames; do
    rm -f "$data"/frames/*(N) "$data/results.txt"
    ln -f $build/${f:h}/frame_${f:t}.gxr "$data/frames/${f:h}_${f:t}.gxr"
    /Applications/Vita3K.app/Contents/MacOS/Vita3K --frontend sdl -c $build/emu/config.yml -f -w -r SKYP00005 > $build/emu/emu.log 2>&1 &
    pid=$!
    # The emulator writes results.txt out only when the app ends, so capture all along and keep
    # the last picture from before the window shrinks away.
    shot=$build/emu/${f:h}_${f:t}.png
    for i in {1..150}; do
        sleep 0.3
        kill -0 $pid 2>/dev/null || break
        grep -q "^done" "$data/results.txt" 2>/dev/null && break
        window=($($build/emu/win $pid | head -1))
        (( $#window )) && screencapture -x -o -l$window[1] $build/emu/now.png 2>/dev/null || continue
        [[ $(sips -g pixelWidth $build/emu/now.png | tail -1) == *" 1920" ]] && mv $build/emu/now.png $shot
    done
    rm -f $build/emu/now.png
    kill $pid 2>/dev/null || true
    sleep 0.5
    kill -9 $pid 2>/dev/null || true # it can hang on its way out
    wait $pid 2>/dev/null || true
    grep "first play\|fps" "$data/results.txt" || echo "$f: no result"
    head -c 1500 "$data/log.txt"
done
python3 $tools/emu_sheet.py $build
