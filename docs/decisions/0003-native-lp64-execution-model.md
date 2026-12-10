# 0003: Run the decomp's C natively as 64-bit code

Status: accepted (2026-10-02)

The decomp's C assumes 32-bit big-endian PowerPC. The port compiles it natively for
64-bit little-endian hosts (LP64, and LLP64 on Windows) and fixes pointer width and
byte order where the code touches disc data, through overrides, build-time
transforms (0004) and platform shims. The alternatives were guest memory (32-bit
pointers and big-endian memory through wasm32 or a custom compiler pass, translating
at every SDK call) and static recompilation of the retail DOL.

- **Precedent on the same stack.** Dusklight ports the Twilight Princess decomp
  natively on aurora, reading big-endian data through helpers at the point of use.
- **Aurora is built for it.** It takes host pointers and reads GX data (vertex arrays,
  display lists, textures) as big-endian, so the largest disc payloads stay untouched.
  Only headers and tables the CPU reads need swapping.
- **Truncated pointers fail fast.** macOS reserves the low 4 GB of a 64-bit process,
  and aurora does the same for Windows debug builds, so a pointer that went through a
  `u32` faults on first use.
- **Debuggable.** lldb and Visual Studio show the game's structures directly.

Costs: in-place relocation of disc data in about 25 units, pointer truncation in the
game heap, and big-endian reads of CPU-side disc data, bounded by the formats the game
loads.

Exit: milestone 2's Phase 2 ends with a count of the overrides the title path needed.
If the projection passes roughly a fifth of the game's units, revisit guest memory
before Phase 3. See `docs/milestone-2-plan.md` section 3.
