# 0018: Offer the Dreamcast soundtrack, rendered from the user's own discs

Status: proposed (2026-10-07)

The GameCube release's music sounds worse than the Dreamcast original. Endymion wants
the port to fix that, and its installer to offer importing the Dreamcast audio.

What the discs show (`tools/dcaudio/README.md`): both versions use the same song names,
and the GameCube songs are MusyX conversions of the Dreamcast's sequences. The
GameCube carries more instrument data, not less, so the loss is in the conversion and
the synth. The title and ending music are the same recordings, stored on the Dreamcast
as 44.1 kHz PCM and on the GameCube as 22.05 kHz 4-bit ADPCM; the GameCube title's
error against the Dreamcast is 28 to 32 dB SNR, which is audible hiss.

Decision:

- Music from the Dreamcast is rendered offline, on the user's machine, from their own
  discs, by running the game's own sound driver on an emulated AICA
  (`tools/dcaudio`). The renderer links Highly Theoretical (GPLv3) and stays a
  separate program; the port links none of it.
- The rendered files stay on the user's machine with the rest of the disc-derived data.
  The installer will offer this step; without it the port plays the GameCube music.
- The port will play a rendered song in place of the MusyX sequence of the same name,
  honouring the game's volume, fade, pause and stop requests.

Alternatives: an AICA emulator inside the port (most faithful to the game's dynamic
music control, but GPL code in the port); swapping Dreamcast instruments into MusyX
(still without the AICA's filters and effects DSP).

Songs the game changes while they play (2026-10-07, docs/audio.md "How the game plays
music"): the game changes music only by starting and stopping whole segments. The
m0460/m0462 battles switch between a bank's segments by the party's and the enemies' HP.
So the port plays one rendered file per segment, keyed by bank and segment: a request's
list plays its entries back to back and loops from its second entry (a single entry
repeats), and a new list cuts the current one. Segments must be rendered to their own
end, not a fixed length, so the list plays without gaps. The one change to part of a
playing sequence is the world-map songs' tracks 10 to 17, set from the ship's position;
those songs stay on MusyX until they have stems.

Loop points and segment ends (2026-10-08): `tools/dcaudio` cuts each song where its
sequence ends, or parks, or after the intro and one loop pass, and lists the points in
`manifest.json` (its README).

Playback (2026-10-08): `--dreamcast-music <dir>` (docs/audio.md, "Dreamcast music";
`src/features/music/dc_music.c`). The game's sequence calls go through a player that plays a
recording for each song the directory has and passes the rest to MusyX, so the game's
own sound manager still chains, repeats and fades the pieces. The world map changes
tracks 10 to 17 of its field music as it plays; those songs come as stems (2026-10-09:
the song without its layers and each layer alone), mixed by the game's levels.

Import (2026-11-24): Endymion chose a one-click import for now and a live driver in the game
later, once the release's licence is chosen (the live driver would put GPL code in the
port, or need a helper process to talk to). The launcher's Sound section runs the
renderer on the player's discs, `.chd` or `.gdi`, with a progress bar, and points the
Dreamcast soundtrack at the result (docs/launcher.md, "The Dreamcast soundtrack's
import"). So that every platform can run it without Python, numpy, git or a compiler,
`tools/dcaudio` became one native C program, built beside the game and shipped beside
it: `dcaudio`, `dcaudio.exe`, and `libdcaudio.so` in the Android app's native library
folder. It stays a separate GPLv3 program that the game starts and whose files it reads,
and it ships with its licence and its source (`dcaudio-source.tar.gz`, with Highly
Theoretical and libchdr at the commits built).

FLAC (2026-11-24): Endymion asked for the recordings to take less room. dcaudio writes
FLAC, from an encoder of its own (`tools/dcaudio/flac.c`), and the game plays it with
dr_flac, which is public domain or MIT No Attribution and so fits whatever licence the
port takes. It is lossless: the game plays the same samples as from the WAVs, which a
folder from an older import still holds and the game still plays.

Open: per-song levels and the `.P04` streams.
