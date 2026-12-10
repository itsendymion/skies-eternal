# Audio functions

Decomp functions in this area that the port compiles from the decomp (directly or
through build-time transforms), so there is no hand-written copy to carry a doc
comment. Functions with a port copy are documented above their definition instead;
[README.md](README.md) lists both.

## fn_8007D42C: battle-music mood task

Unit: `src/matching/fn_8007D42C.c` (decomp+transform: widen)

Game: the music task of the boss battles whose banks are sets of segments (m0460, m0462). It
keeps one of three moods: even (state 2, the normal loop); danger (state 3: a party member under
25% HP or the party under 40%; back to even only once nobody is under 25% and the party is at
75% or more); winning (state 4: the enemies under 50% of their total HP). On a mood change it
cuts the music and queues a short transition segment (sting), then the mood's loop.
In: the task; the party's HP (members 0 to 3, +0x14 of +0x18 in lbl_80309DE4) and the enemies'
(members 4 to 11, against their configs' +0x24); lbl_803472E8 (set for m0462's layout).
Out: nothing.
Side effects: queues fn_802182F4 music lists: with lbl_803472E8 clear loops 0-3 (even), 4-5
(danger), 6-7 (winning) with transitions 8-13; with it set loops 0-7 (even and danger) and 8-11
(winning) with transitions 12-14. Allocates a 4-byte result slot in state 0.
Confirmed: from the decomp (the unit matches retail byte for byte); not seen in a run, as no
route reaches these battles. Found by listing every caller of fn_80218570/fn_802182F4 after the
music handle trace (`SKIES_SOUND_TRACE`) showed no change in ordinary battles at low HP. The
decomp's note calls it a "party recovery advisor"; its "items" are the enemy members and its
"prices" their max HP. docs/audio.md ("Battle mood"), docs/game/audio.md, docs/lessons-learned.md
("A decompiled source's name is a guess"); PRs #56 and #57.

## fn_80097720: battle sound loader and music start

Unit: `src/matching/fn_80097720.c` (decomp+transform: shared-state)

Game: loads a battle's sound bank (`/sound/m04%02d.samp`, the id fn_801010CC picks, opened by
fn_80097A1C in phase 0) and starts the battle music; the battle transition (fn_80097B0C) waits
for it to report ready. For the m0460/m0462 battles (`lbl_803474A8`) it queues the opening
music list (nine pairs for m0462, setting `lbl_803472E8`; else five or three by fn_801F4D14);
otherwise it starts the plain song (fn_80217830(1), fn_80218570(0, 4, 0)).
In: none; the phase `lbl_80346C50` and the loader's file infos and records.
Out: 1 once phase 6 is reached (ready), else 0.
Side effects: reads two files asynchronously into game-heap buffers (fn_801E1C7C), registers
them with the sound records (fn_80218D84), queues music (fn_802182F4).
Confirmed: read from code; docs/audio.md "Battle banks" and "Battle mood". Its callers'
variadic declaration of fn_802182F4 is why that override reads every pair with va_arg (PR #41;
docs/lessons/variadic-arguments-arm64.md).

## fn_8009CBBC: ambient levels from six positional sound sources

Unit: `src/matching/fn_8009CBBC.c` (decomp+transform: shared-state, widen)

Game: one of the per-mode handlers of the field ambience task fn_8009C518 (chosen for the
modes 6, 8 to 11 and 13 to 16 of `lbl_80310A1C`): sets the volume of part of the playing
background music by the player's distance to six points on the world map's 16800 x 14400 wrap,
the one place the game changes part of a playing sequence.
In: none; the player `lbl_80347450` (x +0x38, z +0x40); the sequence handle from fn_80218DC4.
Out: nothing.
Side effects: sndSeqSetMidiCtrl14 (fn_8026DD4C) controller 7 on tracks 10 to 15, level
`127 * volume`; nothing without a handle or with flag 0x40000 of `lbl_80310B3C`.
Confirmed: read from code (the decomp source writes track i + 10 for this six-point
handler); docs/audio.md "World-map layers". M0233's Dreamcast sequence starts tracks 10 to 15
silent, so 10 and 11 are layers this handler raises; the Dreamcast stems missed them until
2026-10-11. The field scripts me034b/c/h/i and me035h/i name M0233 as well as the world map's
me099j-q (read from the GameCube files). Lower Valua plays M0237, not M0233 (Endymion, in a
run, 2026-10-12).

## fn_8009CDB8: ambient levels from three positional sound sources

Unit: `src/matching/fn_8009CDB8.c` (decomp+transform: shared-state, widen)

Game: the field ambience task's handler for the modes 0 to 5, 7 and 12 of `lbl_80310A1C`: sets
the volume of tracks of the background music (the m02xx field songs) by the player's distance
to three points on the world map's 16800 x 14400 wrap.
In: none; the player `lbl_80347450` (x +0x38, z +0x40); the sequence handle from fn_80218DC4.
Out: nothing.
Side effects: sndSeqSetMidiCtrl14 (fn_8026DD4C) controller 7 on tracks 12, 13 and 14, and the
third level on track 17 too; nothing without a handle or with flag 0x40000 of `lbl_80310B3C`.
Confirmed: read from code; docs/audio.md "World-map layers". The world map plays M0231, which
the port loads at frame 34315 of opening-pirate-isle.txt; the level changes have not been
measured in a run.

## fn_801010CC: pick the battle sound bank

Unit: `src/matching/fn_801010CC.c` (decomp)

Game: chooses which `/sound/m04xx` bank a battle loads: m0458 (ordinary battles, the opening's),
m0459 (the warp-menu route, `lbl_80347464`), m0460 to m0462 by the area `lbl_803473CC` in mode 2
(m0461 for 0xA7..0xB5, m0460 for 0x48..0x100, the table `lbl_802E46E0` below 0x3B).
In: none; `lbl_80346E44`, `lbl_803473CC`, `lbl_80347464`.
Out: the bank id 0x3A..0x3E.
Side effects: none.
Confirmed: read from code; the opening's battles load m0458 in the port (docs/audio.md "Battle
banks"). Callers: fn_80097A1C (battle load) and the game-over retry (fn_80009874).

## fn_80155B78: prepare a PCM sound stream by file number

Unit: `src/matching/fn_80155B78.c` (decomp)

Game: the streamed sound of an impact spell in ship battles (fn_8014EF34 passes the spell's PCM
number from fn_80152FC4).
In: the stream number.
Out: 1, or 0 when no handle is available.
Side effects: builds "/SOUND/f71000NNs.p04" from the template lbl_802B3E6C (characters 13 and 14
are the number's two low digits); stops and clears any earlier handle in the ring slot
(fn_80217830); requests the stream (fn_80215F14, 0x5622 = 22050, plausibly the sample rate);
prints a message when no handle is free.
Confirmed: the byte-order sweep: the path template was swapped as words, so the request asked for
a scrambled file name and the stream never played; curated as bytes.
docs/lessons/byte-order-sweep.md, bug 6; the decompiled source.

## fn_80218570: queue one background-music request

Unit: `src/matching/fn_80218570.c` (decomp+transform: widen)

Game: starts a piece of background music: scene scripts call it through fn_801FA398, and the
port's sound test as fn_80218570(0, track, variant).
In: owner (unused); kind (the loaded track: m02xx field songs 2, m03xx 3, the battle bank 4);
variant (the song within the bank, song_0C + variant).
Out: 1.
Side effects: drops a request equal to the pending one (clearing lbl_8031545C's count);
otherwise fades the current sequence lbl_803477E0 out over 500 ms (or stops it for a list) and
copies the one-entry request into lbl_8031545C. When it ends, fn_80218678 starts it again from
the top.
Confirmed: from the decomp and runs with the music handle trace (`SKIES_SOUND_TRACE`): in an
ordinary battle the handle changed only for the victory fanfare. docs/audio.md ("How the game
plays music"), src/devtools/sound_test.c; PR #56.

## fn_80218DC4: the background music's handle while a field song plays

Unit: `src/matching/fn_80218DC4.c` (decomp)

Game: gives the world-map ambience its music handle: fn_8009C518 (through fn_8009CBBC and
fn_8009CDB8) turns tracks 10 to 17 of the field song (M0231 on the world map) up and down by the
ship's distance to points on the map.
In: none (the current track lbl_803477DC, the background music lbl_803477E0).
Out: lbl_803477E0 when the current track is 2 (the m02xx field songs), else -1.
Side effects: none.
Confirmed: read from code: one line of its body showed the handle is the background music, not a
separate ambience sound as the decompiled source's "protected stream handle" suggested;
docs/lessons-learned.md ("Read what a handle is before naming what it controls"), docs/audio.md;
the Dreamcast stems follow it (src/features/music/dc_music.c, PRs #79, #81).

## fn_80219378: load a sound bank and wait for it

Unit: `src/matching/fn_80219378.c` (decomp)

Game: blocking sound loads: the title loads /sound/m5000000.mlt (fn_80229E54), the game-over
screen m0367, scene scripts a named bank (fn_801FA1D0); boot loads two banks this way before the
first logo.
In: the path.
Out: nothing.
Side effects: starts the load (fn_802193BC(path, 0)), then pumps the loader (fn_801D168C,
fn_801D150C) until fn_80219B7C reports nothing pending.
Confirmed: read from code and the callers; the port's sound test calls
it as the game does (src/devtools/sound_test.c); milestone 2's silent DSP kept these loads moving
(docs/milestone-2-plan.md, section 5).

## fn_8026C48C: MusyX synthAddJob

Unit: `src/matching/fn_8026C48C.c` (decomp)

Game: schedules a synth voice's next job (macro events, key-offs); without it no synth voice starts.
In: voice; jobType; deltaTime, the delay.
Out: nothing.
Side effects: inserts or moves the job in the 32-slot timing queues of the game's synthJobTable
lbl_8032BBDC.
Confirmed: after New Game the port started no synth voices because the selection units kept their
own synthJobTable while this function queued into lbl_8032BBDC; found by watching voice 35's job
with lldb. Fixed by binding the MusyX names to the retail labels (config/musyx_bindings.json; PR #51,
docs/lessons-learned.md, "A silent subsystem hides its upstream bugs").

## fn_8026CF58: MusyX SetMasterVolume (master faders)

Unit: `src/matching/fn_8026CF58.c` (decomp+transform: long, widen)

Game: the master volume fades of music and effects (and the stop, pause or mute that goes with an
immediate change).
In: volume; time, the fade time; volumeGroup; sequenceMode, the action; sequenceId.
Out: nothing.
Side effects: sets the master faders in lbl_8032B59C and marks the groups active.
Confirmed: its faders went unread (ZeroOffsetHandler's own copy read 0) until synthMasterFader was
bound to lbl_8032B59C (config/musyx_bindings.json; PR #51, docs/lessons-learned.md).

## fn_8026E41C: MusyX streamHandle

Unit: `src/matching/fn_8026E41C.c` (decomp+transform: pointer-sum, uncached-byte, widen)

Game: services the playing audio streams (streamed music and voices) each sound frame: starts new
PCM or ADPCM streams and refills their circular buffers from the update callback.
In: none. Reads the MusyX stream records and voice positions.
Out: nothing.
Side effects: requests and flushes buffer ranges, starts voices, refreshes the ADPCM loop
predictor.
Confirmed: read from code and its decompiled source; it read an ADPCM header's first byte through the
uncached mirror as a big-endian word, which the uncached-byte transform rewrites
(docs/lessons-learned.md "Integer types truncate host addresses").

## fn_8026EEB0: MusyX sndStreamARAMUpdate

Unit: `src/matching/fn_8026EEB0.c` (decomp+transform: uncached-byte, widen)

Game: tells MusyX which part of a stream's buffer was just filled, so streamed audio keeps
playing.
In: the stream id and the written sample ranges.
Out: as MusyX's sndStreamARAMUpdate.
Side effects: submits the ranges, refreshes the ADPCM predictor byte, updates a live voice under
interrupt exclusion.
Confirmed: read from code and its decompiled source; same uncached-mirror byte read as fn_8026E41C,
rewritten by the uncached-byte transform (docs/lessons-learned.md "Integer types truncate host
addresses").

## fn_80276E70: MusyX macHandleActive

Unit: `src/matching/fn_80276E70.c` (decomp+transform: selection)

Game: runs one active synth macro until it waits or ends: the per-voice program behind every
note of music and effect.
In: the voice.
Out: nothing.
Side effects: macro command effects on the voice (key, pitch, priority, scheduling); frees ended
voices.
Confirmed: selecting the static macHandleActive as fn_80276E70 gave it internal linkage and left
callers trapping; the static copy got a private name and an external forwarder (commit ec3fe90;
docs/lessons-learned.md, "Selecting a static function as a retail symbol").

## fn_80278464: MusyX macStart

Unit: `src/matching/fn_80278464.c` (decomp+transform: selection)

Game: starts a synth voice on a macro (every note of music and effect).
In: 16 parameters (macro, priority, key, voice and controller settings).
Out: the new voice id (on failure the voice is stopped and freed).
Side effects: allocates and initialises a voice, links it for immediate or timed playback.
Confirmed: callers declaring u8 parameters passed its stack arguments at the wrong offsets on arm64
once the widen transform made the definition take int, and no name-keyed rule saw it under its
retail name; tools/port/prototypes.py now checks stack-passed parameters (docs/lessons-learned.md,
"Changing a callee's parameter types moves arguments that go on the stack").

## fn_8027CDF4: MusyX salBuildCommandList

Unit: `src/matching/fn_8027CDF4.c` (decomp+transform: selection)

Game: builds each sound frame's DSP command list: the voices, the studios and their mixes,
everything the player hears.
In: the frame argument and delay from salCtrlDsp (fn_8028541C).
Out: nothing.
Side effects: schedules studios and voices, advances ADSR and depop state, writes the AX command
list whose addresses are the low 32 bits of salMalloc'd host pointers in MEM1; the host DSP
(src/host/dsp.c) runs it as the microcode would.
Confirmed: the port's output from these lists matched Dolphin's DSP dump on the title screen to
within 3 LSB and the New Game opening's field song to within 0.05 dB
(docs/decisions/0006-musyx-over-host-dsp.md; docs/audio.md, "The host DSP"); PR #51.
