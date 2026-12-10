# 0006: Compile MusyX from the decomp over a host DSP

Status: accepted (2026-10-02)

351 of the game's 354 MusyX functions are decomp source. The port compiles them and
replaces only the hardware under them:

- **AI DMA:** four 0x280-byte buffers at 32 kHz, with a callback as each is consumed.
- **DSP:** MusyX starts a task with its own microcode and sends command lists by
  mailbox. The host never runs the microcode. A host "DSP" executes the command lists
  that `salBuildCommandList`, itself decomp C, produces.
- **ARAM:** aurora's emulated AR and ARQ.

Dusklight does the same for JAudio. The alternative, AxioDL's amuse, is a
MusyX-compatible engine that would replace the game's audio behaviour rather than
run it.

Milestone 2 ships the silent version: the host DSP acknowledges each command list and
outputs nothing, while AI callbacks arrive at the hardware rate so bank loads, streams
and sequence timing keep moving. The mixer, the asm reverb and crosstalk kernels and the
two unsourced chorus kernels are milestone 3.

Update (2026-10-05): acknowledging the command lists was not enough to keep streams
moving. MusyX feeds a stream (streamHandle, fn_8026E41C) only as the voice's playback
position advances, and it reads that position back from the parameter block the DSP
writes. The silent DSP now plays every voice the command list links, without output:
per 32-sample sub-frame it applies the voice's patches and advances its current
address by 32 times its pitch ratio, in its sample format's units, wrapping at a loop
and stopping at the end of a sample without one (`src/host/audio.c`, "Voices").
The override of salCtrlDsp (fn_8028541C) hands it the linked blocks, whose 32-bit
addresses in the list a 64-bit host truncates. Decoding and mixing stay milestone 3.
The DSP's resume must also reach MusyX before the next AI interrupt, as it does on the
console, where the DSP finishes a list well inside a buffer's 5 ms (2026-10-06). An AI
callback (salCallback, fn_802850C4) that finds the DSP busy does no sound frame; it
only marks one as owed, which the resume (fn_8028517C) does, so interrupts delivered
back to back while the resume waited in the queue lost all but one of their frames
(61% of sound frames done under `--fast`, every stream and sequence slow). The host
now delivers one AI interrupt at a time and queues the next behind the resume the
callback posted, and the real-time AI clock counts buffers on a schedule kept from the
DMA's start, not one per timer wake-up.

Update (2026-10-07): the host DSP now mixes (`src/host/dsp.c`, docs/audio.md),
ahead of milestone 3's plan. MusyX's microcode is the first AX microcode, so the host
DSP runs each command list with the semantics of Dolphin's AX HLE: the accelerator
(DSP-ADPCM, PCM16, PCM8, loops), polyphase/linear sample-rate conversion with the
filter tables Dolphin ships, the volume envelope, the main and aux buses with their
ramps and depop, the aux hand-off to MusyX's effects, and the output, which goes to
SDL at 32 kHz (`src/host/audio_output.c`). It follows the list itself rather than
a voice list the override passes: every address in a list is the low half of a
salMalloc'd host pointer in MEM1, which places it, so the override of salCtrlDsp only
mails the list's guest address. The asm reverb, crosstalk and chorus kernels were
already in place. The title screen matches Dolphin's DSP dump to within 3 LSB, and
the New Game opening's field song to within 0.05 dB with per-window sample
correlation of 0.97-0.99. Getting there fixed three bugs that the silent DSP hid:
the SRC type and polyphase filter selection tables read byte-swapped (fn_80283C00,
fn_80283C2C), and MusyX state that the selection units kept apart from the retail labels the other units use
(synthJobTable, synthMasterFader, the aux callbacks and eleven more,
config/musyx_bindings.json), which left every synth voice unstarted or silent
(docs/lessons-learned.md, "Audio").
