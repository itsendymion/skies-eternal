/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * FLAC, the lossless audio format (https://xiph.org/flac/format.html), for dcaudio's
 * recordings: about half the size of the WAVs they replace, sample for sample the same.
 */
#pragma once

#include <stdint.h>
#include <stdio.h>

/* Writes `frames` frames of 16-bit stereo 44.1 kHz samples (left, right, interleaved) to f
 * as a FLAC stream with a seek table. Returns 0 when it runs out of memory or f fails; f
 * stays open. */
int dc_flac_write(FILE *f, const int16_t *pcm, long frames);
