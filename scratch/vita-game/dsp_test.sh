#!/bin/zsh
# dsp_test.sh OLD_DSP.C: the mixer in src/host/dsp.c against an earlier copy, on random voices.
set -e
cd ${0:A:h}/../..
out=build/vita-game/dsp-test
flags=(-Isrc/host -Iinclude -Iextern/aurora/include -Isrc -DTARGET_PC -fsigned-char -fwrapv -fno-strict-aliasing -w)
clang -O2 $flags -Dskies_dsp_run=run_old -c $1 -o $out/old.o
for neon in "" -U__ARM_NEON; do
    clang -O2 $flags $neon -Dskies_dsp_run=run_new -c src/host/dsp.c -o $out/new.o
    clang -O2 -w scratch/vita-game/dsp_test.c $out/old.o $out/new.o -o $out/test && $out/test
done
