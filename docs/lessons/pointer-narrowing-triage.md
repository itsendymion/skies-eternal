# Triage of the pointer-narrowing warnings (2026-11-15)

The restructure found two places in engine/render that added to a host address as a
32-bit integer (`fn_80298034`, and the seven indexed strip drawers for vertices with a
packed colour). Neither had crashed only because neither had run. The game sources are
built with every warning off except four that flag a cast between a pointer and a
narrower integer (`cmake/SkiesGame.cmake`), and a full `units-only` build printed them
at 166 places: 73 in game sources and 93 in the vendored MusyX `hw_dspctrl.c`. This is
the triage of all of them, read site by site against callers, callees and the data
layouts.

## The question asked of each site

A cast like `(u32)pointer` is a bug on a 64-bit host only when the 32 bits are later
used as an address, or stored where the game later reads one. On the Mac no host address
fits in 32 bits: `__PAGEZERO` reserves the first 4 GB, so a cut address faults if it is
ever followed. So each site was asked: what flows into the cast, where does the result
go, and is it ever dereferenced or handed to something that does?

## What they were

**Real, now fixed (9 functions; 8 warnings, since `fn_80298034` was fixed first).**

- `fn_80298034` (texture file name) and the strip drawers `fn_8029DEDC`, `fn_8029F0F8`,
  `fn_8029F680`, `fn_8029FE0C`, `fn_802A02E8`, `fn_802A07C0`, `fn_802A0DE8`: fixed by the
  restructure thread (15cd1d4 and 4221806), in docs/lessons-learned.md under "Host
  runtime and aurora".
- `fn_80150B24` (the ship battle camera's delayed follow-up shot): stored the current
  entry's address in the 32-bit word at retail +0x68 of the camera selection state.
  `fn_80150800` only tests that word for zero, so the low half was wrong but would only
  have failed for an entry exactly on a 4 GB boundary. It now holds the guest address.
  On the Mac it runs 11 times in the replay suite's s35 (its two ship battles), five of
  them arming a follow-up with words like 0x9178eb20, and all four replay sessions play the
  same as before (RNG traces identical).

**A 32-bit value carried through a pointer type (26 warnings).** The decomp declared a
parameter, field or global `void *` where the game passes a number, and the cast takes
the number back out unchanged. None is ever dereferenced:

- MusyX sequence ids handed to `sndSeqStop`, `sndSeqPause` and `sndSeqContinue`
  (`fn_8026DBD4`, `fn_8026DB9C`, `fn_8026DC54`, declared `void *` there and `u32` in the
  callees they wrap): `fn_80217554`, `fn_80217608`, `fn_8021768C`.
- Flags and keys: `fn_80035518`'s mode flags (`fn_800A2264`, `fn_800A2D2C`,
  `fn_800A322C`), the texture key `fn_80297B5C` releases (`fn_800B0900`), the battle
  registry's owner word (`fn_8000F8F8`), the free-look enable value `fn_80095630`
  publishes (`fn_801EB330`), a sound emitter's packed position (`fn_80153790`), an
  attachment id (`fn_801531DC`), a file size (`fn_80097720`).
- The pad channel: `fn_80212050` returns the controller in use (`lbl_8034757C`, an
  `s32` everywhere else) or -1, and `fn_801552B0` takes it as its "owner".
- Frame indices from `fn_800A10C4`, which returns word +0 of an 8-byte table entry as a
  pointer: `fn_800B522C` and `fn_800B8028` keep its low 16 bits. (The other twenty
  callers already cast through `__UINTPTR_TYPE__`; one function returning `u32` would be
  the real fix, for when game/field is consolidated.)
- `lbl_803467A0`, the world map's published texture key, laid out as a pointer on
  purpose (`fn_800F8A50`, `fn_800FB6F4`): `fn_8016BF54` tests its sign.
- Defaults that are never addresses in practice: `fn_801C87C8` returns an unknown
  vertex-format token itself (retail data has none), and `fn_80146EF4` keeps the
  selector's address as its default value for kinds it does not know (nothing in the
  decomp's source or data calls it).

**A pointer and an integer sharing one zero (19 warnings).** Retail reused one register for
"no record" and "not valid", and the matching source keeps both from one variable:
`record = (u8 *)result` with `result == 0`, or `valid = (s32)record` with
`record == 0`. The thirteen ship stat getters in engine/draw2d (`fn_8021A7B0` to
`fn_8021B91C`, 16 warnings), `fn_801353A8` and `fn_80135474`'s ship-card selection, and
`fn_80226060`'s `return (int)object` for a null task. `fn_8021A83C` keeps a ship index
in its pointer parameter and reads it back.

**Only the low bits (13 warnings).** Alignment tests, which a host address answers the
same way: `(u32)p & 3` in the memory copy and fill (`fn_801E0D7C`, `fn_801E0E4C`,
`fn_801E0FD4`), the 32-byte alignment checks on task nodes and buffers (`fn_8003DAD0`,
`fn_8003DB34`, `fn_80061F58`) and the disc streamer's DMA test (`fn_80007BFC`).

**Addresses only GameCube hardware reads (93 in `hw_dspctrl.c` and 7 more).** MusyX
writes the DSP command list and parameter blocks with `(u32)pointer`; the host DSP
(`src/host/dsp.c`, its "Addresses" note) places each low half back in MEM1, where
salMalloc put the block. Sample addresses (`fn_80284070`, `fn_8027ADD8`, and those in
`salBuildCommandList`) are ARAM offsets. The audio DMA address (`fn_802850C4`,
`fn_802851E0`) goes to `AIInitDMA`, which the host ignores, and the FIFO base
`fn_801D1ED4` hands `GXInit` comes from the port's `GXGetFifoBase`, which returns 0 (and
only the GPU-hang recovery asks).

**Dead.** `hw_dspctrl.c` is compiled twice, into `fn_8027CB9C` and `fn_8027CDF4`, which
keep one function each and rename the rest; its `salInitDspCtrl` stores the ITD buffer
as a narrowed pointer, but the port runs its own `fn_8027C028`, which keeps it a host
pointer. `pend` in `salBuildCommandList` only feeds `MUSY_ASSERT`, which is empty.

## What changed

- `fn_80150B24` stores a guest address (its own commit, documented above the function).
- Every harmless site in game sources now casts through `__UINTPTR_TYPE__` or
  `__INTPTR_TYPE__`, the form the port already used for values it had checked, so the
  warning stays for new casts. Those edits change no code: `samecode.py --asm` reports
  all functions identical.
- `hw_dspctrl.c` turns the four warnings off for itself, with the reason above.
- With the strip drawers' fix on main, a full `units-only` build prints none of the
  four. They are still warnings, not errors: Windows has a 32-bit `long`, so a cast such
  as `fn_8015519C`'s `(void *)(long)` would warn there and nobody has built Windows to
  see what else does.

## A wider net that caught nothing new

The four warnings only see explicit casts. A build that also enabled `-Wint-conversion`
(an implicit pointer-to-integer conversion, such as passing `&field` to a `u32`
parameter) and `-Wshorten-64-to-32` found no implicit conversions at all, and 27
narrowings of 64-bit values that are not addresses: differences of two pointers into
one buffer, `strlen` sums, and MusyX's 64-bit clock deltas, which retail narrows too.
The one exception worth knowing is `fn_801DBBF0`, the soft reset's clear of the static
data band, which takes the distance between two retail symbols: on the host they are
separate objects, so it would clear across unrelated memory. It never runs, because the
port restarts the process instead (`fn_801DC62C`, docs/functions/system.md).

The hazard these warnings cannot see is the one the earlier audits found many times: a
retail-layout record read through a host-layout struct, which needs no cast at all
(docs/coverage.md, "Auditing what hasn't run").

## Left open

- `fn_8015519C` builds the ship battle's rumble payload with `fn_801552B0(...)->source_24`
  without testing the result, and `fn_801552B0` returns 0 when the controller in use
  cannot rumble. Not a narrowing, and not checked further: which pad state the port
  reports there is worth a look before calling it a crash.
