#!/bin/zsh
# Puts the frame player and the recorded frames on the Vita over VitaShell's FTP server, and
# fetches what it wrote.
#
#     scratch/vita-gles/upload.sh VITA_IP              the app, then the recordings
#     scratch/vita-gles/upload.sh VITA_IP --app        the program alone, into the app installed already
#     scratch/vita-gles/upload.sh VITA_IP --results    results.txt, log.txt and the pictures
#
# The recordings are the game's data: they go to the owner's Vita only, never into git.
set -e
build=${0:A:h}/../../build/vita-gles
ftp="ftp://$1:1337/ux0:/data/skies-vita"
put() { curl -sS --ftp-create-dirs -T "$1" "$ftp/$2" && echo "sent $2"; }
if [[ $2 == --results ]]; then
    mkdir -p $build/vita-results/shots
    for f in results.txt log.txt; do curl -sS -o $build/vita-results/$f "$ftp/$f" && echo "got $f"; done
    for f in $(curl -sS "$ftp/shots/" | awk '{print $NF}'); do
        [[ $f == *.ppm ]] && curl -sS -o $build/vita-results/shots/$f "$ftp/shots/$f" && echo "got $f"
    done
    exit 0
fi
if [[ $2 == --app ]]; then
    installed="ftp://$1:1337/ux0:/app/SKYP00005/eboot.bin"
    curl -sS -T $build/app/eboot.bin $installed
    curl -sS $installed | cmp - $build/app/eboot.bin && echo "updated the app"
    put $build/app/frames.vpk frames.vpk
    exit 0
fi
put $build/app/frames.vpk frames.vpk
for f in shop/900 shop/2220 opening/3000 opening/6195 opening/22500 opening/34600 s35-sail/14000 s35-sail/15600; do
    put $build/${f:h}/frame_${f:t}.gxr frames/${f:h}_${f:t}.gxr
done
