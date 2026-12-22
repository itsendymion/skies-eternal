#!/bin/sh
# Builds the Mac frame player to build/vita-gles/play (or $GXR_OUT, with $GXR_CFLAGS).
cd "$(dirname "$0")" || exit 1
mkdir -p ../../build/vita-gles
clang $GXR_CFLAGS -std=c11 -O2 -g -Wall -Wextra -o ../../build/vita-gles/${GXR_OUT:-play} main_mac.c recording.c stream.c draw.c texture.c shader.c \
    -framework OpenGL
