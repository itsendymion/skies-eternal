#!/bin/zsh
# Puts Phase 0's VPKs, the benchmark's songs and its settings on the Vita over
# VitaShell's FTP server (VitaShell: SELECT starts it once SELECT is set to FTP).
#
#     scratch/vita-phase0/upload.sh VITA_IP [song=m0430] [seconds=60] [mhz=444]
#     scratch/vita-phase0/upload.sh VITA_IP --results     fetch results back to build/vita-results/
#
# The songs come from the disc (~/projects/skiesrebuilt-direct/orig/GEAE8P/sound): they
# go to the Vita only, never into git.
set -e
here=${0:A:h}
ip=$1; shift
ftp="ftp://$ip:1337"
if [[ $1 == --results ]]; then
    mkdir -p $here/build/vita-results
    for f in $(curl -s "$ftp/ux0:/data/skies-phase0/" | awk '{print $NF}'); do
        [[ $f == *.txt || $f == *.wav ]] && curl -s -o $here/build/vita-results/$f "$ftp/ux0:/data/skies-phase0/$f" && echo "got $f"
    done
    exit 0
fi
song=${1:-m0430}; seconds=${2:-60}; mhz=${3:-444}
sound=$HOME/projects/skiesrebuilt-direct/orig/GEAE8P/sound
put() { curl -s --ftp-create-dirs -T "$1" "$ftp/$2" && echo "sent ${1:t} -> $2"; }
for v in hello probe triangle; do put $here/build/$v/$v.vpk ux0:/data/skies-phase0/$v.vpk; done
[[ -f $here/build/thirdparty/ShaRKBR33D.vpk ]] && put $here/build/thirdparty/ShaRKBR33D.vpk ux0:/data/skies-phase0/ShaRKBR33D.vpk
for s in $song m0231; do
    put $sound/$s.info ux0:/data/skies-phase0/sound/$s.info
    put $sound/$s.samp ux0:/data/skies-phase0/sound/$s.samp
done
print "$song $seconds $mhz 0" > $here/build/song.txt
put $here/build/song.txt ux0:/data/skies-phase0/song.txt
