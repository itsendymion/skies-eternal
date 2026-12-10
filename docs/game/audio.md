# Audio

## The music is played, not recorded

Almost none of the game's music is a recording. Each background song is a
**sequence**: note data, like a MIDI file, that plays a bank of short instrument
samples live, through Factor 5's MusyX sound engine. On the GameCube disc a song is a
pair of files in `/sound/`: `mXXXX.info` (the song and its instrument directory) and
`mXXXX.samp` (the instrument samples, DSP-ADPCM). There are 119 of these pairs.

Only a few things are real recordings, stored as stereo streams (`_L.dsp` and
`_R.dsp`): the intro and title music (`m01` to `m04`) and the voice clips. The title
music is a 22,050 Hz stream, 93.4 seconds long. The title screen times itself by it:
after about 92 seconds (0x1686B ms) it gives up waiting and plays the opening demo.

Because the songs are played live, the console mixes them at 32 kHz, and every
instrument is limited by the rate its sample was stored at. In `m0231`, half the
instrument samples are stored below 16 kHz, and some at 2 to 3 kHz.

## Boss battles score the fight

Ordinary battles play one song from start to victory. The port showed this: with Vyse
or the enemy set to 3 HP mid-battle, the music never changed until the victory fanfare.

The big battles are different. Each battle loads a battle bank, `m0458` to `m0462`,
and the banks `m0460` and `m0462` are not songs but **sets of segments**: 14 in
`m0460`, 15 in `m0462`. A music task (`fn_8007D42C`, which the decomp's notes call a
"party recovery advisor") watches everyone's HP every frame and keeps one of three
moods:

- **Even**: the normal battle loop.
- **Danger**: any party member under 25% HP, or the party under 40% overall. The music
  only calms down again once nobody is under 25% *and* the party is back to 75%. So a
  quick heal that just scrapes you out of danger doesn't flip the music back and forth.
- **Winning**: the enemies are down to under half their total HP.

When the mood changes, the game cuts the music and plays a short **sting**, then that
mood's loop, round and round:

| Bank | Even | Danger | Winning | Stings |
|---|---|---|---|---|
| m0460 | 0–3 | 4–5 | 6–7 | 8–13 |
| m0462 | 0–7 | (uses Even) | 8–11 | 12–14 |

That's the whole trick. The game never mutes instruments, changes tempo or
cross-fades: it only starts and stops whole segments. The one place it touches part of
a playing song is the world-map ambience (`fn_8009C518`), which turns six tracks up or
down by how close the ship is to points on the map.

This comes from the decomp (`fn_8007D42C` matches retail byte for byte). We haven't
seen it in a run yet, because no route reaches one of these battles.

**Which battle gets which bank.** `field_pick_battle_bank` picks the bank from the
encounter a script asks for (`request_battle`'s second number, kept in `lbl_803473CC`):
encounters 0xA7 to 0xB5 get `m0461`, 0x48 to 0x100 get `m0460`, and those below 0x3B look
the bank up in a byte table (`lbl_802E46E0`). So `m0461`, a single song, is shared by big
story fights: final Galcian (encounter 0x33) and the story fight with Vigoro in
Endymion's session 44 (encounter 0x1B, entry `K16mesloop2` of script `me126d`, the battle
starting at frame 63,700). That's why Vigoro's fight sounds like a final-boss theme, and
retail footage plays the same music there. The Dreamcast recording `m0461_0` is the same
piece as the GameCube's `m0461` (chroma similarity 0.95, against 0.85 or less for the other
battle banks). The table sends final Ramirez (encounters 0x1F, 0x32 and 0x35) to `m0462`.

The scripts have a slip here too, read from the disc's scripts rather than seen in a run:
the Wanted-bounty entry `new_battle_vigor` (scripts `me033a`, `me004a`) asks for
encounter 0xA7 to 0xB5 by the party's level, then runs on into the next entry,
`final_ramiles`, because it has no `return`. One frame later that entry asks for final
Ramirez's encounter on top of it.

## It all started on the Dreamcast

The GameCube game is a port of the 2000 Dreamcast original, and its sound is a
conversion of the Dreamcast's.

- **Same names.** Every GameCube song has a Dreamcast twin with the same name:
  `m0231.info` on the GameCube is `M0231.MLT` on the Dreamcast, and the title stream
  `m02` is `M02S.P16`. The GameCube code still asks for files like
  `/sound/m5000000.mlt`. `.mlt` is the Dreamcast's sound bank format, and the loader
  quietly throws the extension away and loads `.info` and `.samp` instead.
- **Same battle design.** The Dreamcast battle banks are split into segments the
  same way: 14 in `M0460` and 15 in `M0462`.
- **Different engines.** On the Dreamcast, music runs on the sound chip's own ARM7
  CPU, under Sega's driver `BONITO.DRV` ("bonito ver.2.00", dated 2000-02-07). The game
  writes 16-byte commands into sound memory ("play sequence 0 of bank 2 on port 0"),
  and the driver plays them on the chip's 64 voices at 44.1 kHz.
- **The GameCube has *more* sample data, not less.** `m0231.samp` is 504 KB, against
  62 KB for the Dreamcast song's own bank (plus 1.08 MB of instruments every song
  shares). So the one-disc GameCube release didn't squeeze the music for space. The
  quality difference comes from the conversion: samples re-encoded to DSP-ADPCM at odd
  rates, the 32 kHz mix, and an engine without the Dreamcast chip's per-voice filters.
- **The title music is the same master.** The Dreamcast stores it as plain 16-bit PCM
  at 44.1 kHz, the GameCube as 4-bit ADPCM at half the rate. Line them up and they
  match to a correlation of 0.9998, so it's the same recording. The GameCube copy
  carries ADPCM hiss, about 28 to 32 dB below the music. Neither version has much
  above 10.5 kHz.

[Decision 0018](../decisions/0018-dreamcast-music.md) plans an optional Dreamcast
music pack built from the player's own Dreamcast discs. Because the battles only switch
whole segments, a recording of each segment is enough to follow the fight.

## Sound effects made the trip almost untouched

The music lost quality in the conversion. The sound effects mostly didn't.

- **A sound effect is a tiny song.** Neither machine plays an effect as a bare sample.
  A cannon shot or a menu blip is a short sequence in an effect bank: notes on
  instruments, with envelopes and pitch, like a song a second long. The game asks for
  "sequence 14 of the bank in slot 8", and the GameCube kept the Dreamcast's numbering.
  `K8000000.MLT`'s sequence 0 on the Dreamcast is `k8000000`'s sequence 0 on the
  GameCube.
- **Same samples, same rates.** Nearly 1,800 effect samples on the GameCube are the
  Dreamcast's own: the same length to the sample, the same pitch, the same loops. The
  converter decoded the Dreamcast's 4-bit ADPCM and encoded it again as the
  GameCube's 4-bit ADPCM. The second pass added about a third more hiss than the
  first already had, roughly 1.3 dB. That is hard to hear. For comparison, the music
  had its whole engine swapped.
- **One shortcut: the `cr` banks.** Their samples were recorded at 44.1 kHz on the
  Dreamcast. The GameCube stores them at half that rate.
- **The voices were redone from the masters.** The voice and field streams are
  22,050 Hz on both machines. The GameCube's copies weren't converted from the
  Dreamcast's; they were encoded again from cleaner sources, and they are probably
  the cleaner of the two.
- **Legends added sounds.** About 330 samples (8.5 minutes) and 30 voice streams
  exist only on the GameCube. Most are in new banks (`e6m001` to `e6u001`, `stv34`
  to `stv73`) for the content Legends added.

So where do effects sound different? In the mix. The Dreamcast mixes at 44.1 kHz and
the GameCube at 32 kHz, so the top of a crash or a swish (above 16 kHz) is gone. The
Dreamcast's sound chip also gives every voice its own low-pass filter, and about a
fifth of the samples use it. Most of those only trim the top, but a few dozen sweep
it, and the GameCube has no such filter. Finally, the Dreamcast lets some enemy banks
bring their own reverb program, while the GameCube uses one reverb for everything.
Swapping in the Dreamcast's sample files would fix none of that. The details are in
[docs/audio.md](../audio.md) ("Sound effects").

Port details (the DSP mixer, the sound test, comparing with Dolphin) are in
[docs/audio.md](../audio.md). The Dreamcast renderer is described in
[tools/dcaudio/README.md](../../tools/dcaudio/README.md).
