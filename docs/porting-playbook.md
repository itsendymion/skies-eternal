# Porting playbook

What seven weeks of Skies of Arcadia Eternal (first decision 2026-10-02, credits rolled
on the Mac 2026-11-20) taught about porting a GameCube game from its decompilation to
PC, written so the next port can start with it. The next one is Phantasy Star Online.

This is the distilled version. The cases, with their frames, addresses and numbers, are
in [lessons-learned.md](lessons-learned.md) and [lessons/](lessons/README.md); the
choices are in [decisions/](decisions/README.md). Where a line here names a decision or
a lesson, read that for the evidence. Tool names (`samecode.py`, `layoutcheck.py`,
`oracle.py`) are this repository's; the next port needs its own, and most of them are
small enough to carry over.

Sections: [the approach](#the-approach-in-short), [day one](#day-one),
[order of work](#order-of-work), [bug families](#bug-families-to-sweep-for-early),
[verifying](#verifying), [what we would do differently](#what-we-would-do-differently),
[working with agents](#working-with-agents-and-the-owner),
[notes for PSO](#notes-for-phantasy-star-online).

## The approach, in short

1. **Compile the decomp's C natively**, 64-bit and little-endian, on a GX/SDK
   replacement (aurora). No guest memory, no recompiler (decision 0003). The price is
   pointer width and byte order wherever code meets disc data; the gain is a game you
   can debug, restructure and extend.
2. **The decomp is scaffolding and a reference, never the product.** It stays pinned
   and read-only (0001). Boot first on its shape, then import the code once and make it
   the port's own: modules, shared headers, names (0007, 0021, 0022).
3. **Retail data comes from the user's disc at startup** (0005). Nothing from a disc is
   ever committed. Every check that gates a push runs from a clean clone without one.
4. **An emulator is the oracle for what is correct** (0011), and the port's own earlier
   build is the oracle for "did this change anything". They answer different questions
   and need different tools.
5. **Determinism is a feature you build first**: a virtual clock, recorded input,
   a traceable random chain. Everything else in verification stands on it.
6. **A bug is a member of a class.** After the second of a kind, stop fixing instances
   and write the check that finds them all, then gate pushes on it.
7. **Improve on the original once it is right.** Timing fidelity is a tool for
   correctness (0015), not a goal; widescreen, frame rate, mods and scripts came after
   parity and sit behind options.

## Day one

Set these up before chasing the first crash. Each one was added here later than it
should have been, and each paid for itself within days.

### Repository and rules

- **The agent guide (`CLAUDE.md`) with hard rules**: the decomp is read-only; no retail
  data in git; generated files are regenerated, never edited; a commit either moves
  code or changes behaviour, never both.
- **Decision records** (`docs/decisions/NNNN-title.md`) from the first choice. Thirty
  of them made it possible for a new session to know why the code is the way it is.
- **A lessons log** with a fixed shape: the rule in bold, then symptom, cause down to
  the field, how it was found, the evidence, the fix. Long hunts get their own file.
- **Function documentation in the same commit as the fix** (Game, In, Out, Side
  effects, Confirmed), and game behaviour written up by topic as it is explored
  (`docs/game/`). By the end these were the specification for modding and new features.
- **One script of local checks** (`tools/checks.sh`) that needs no disc and runs in a
  cloud session. It is the gate; CI is not (see below).
- **A `units-only` build**: compile every game source without the host libraries, so
  cloud sessions and Linux can type-check, run libclang tools and generate layouts.
- **Generated files must be identical on every machine.** Sort every unordered input,
  generate from one named build configuration, and treat a Mac-generated file as
  unverified until Linux agrees.

### Execution model decisions to make up front

- **For each shared object, decide once whether it keeps retail layout or gets host
  layout**, and convert every reader and writer in the same change (0008 to 0012).
  Retail-layout records keep pointers as 32-bit guest addresses with one stateless
  conversion (`GUEST()`/`HOST()`); only memory in the game's arena has one.
- **One definition per retail object.** A matching decomp declares the same private
  state `static` in many files. On the host each file gets its own copy (0008).
- **Floating point the way retail computed it** (0013): float against double in every
  prototype, and fused multiply-add where the original compiler fused. Mark each source
  that needs it; the marker must travel with the function.
- **Disc data is converted where it is loaded**, by converters described as tables
  wherever possible, each proven over every file on the disc and not only the files a
  route loads (0014).
- **Disc reads take the console drive's time** (0015), including the drive's
  read-ahead. Scripts in a console game are timed against loads; with instant reads the
  attract movie deadlocked two minutes in.
- **Soft reset, fatal screens and the memory card** behave as the console's do, or the
  game's own state machines stall waiting for them.

### Determinism and recording

- **A fast mode on a virtual clock** (`--fast`): game state repeats exactly from a
  fixed start. Anything another thread finishes (disc reads, shader pipelines, audio)
  must be delivered at its virtual time, never when the host happens to be done.
- **A paced mode** for people, fed by the same virtual clock. Real time has to follow
  the virtual clock everywhere the clock moves, not only at frame ends.
- **Input recording and replay from the first playable frame**, with the session's
  arguments saved beside the pad file. A pad only replays the same game with the same
  switches. Never overwrite a recording when its session crashes; that recording is the
  reproduction.
- **Trace options, off by default**: the random chain's state per frame, the player's
  position, disc reads, memory watches by frame (`--cheat` lines), frame captures from
  the renderer (not screen grabs).
- **A run wrapper** for unattended runs: background window, a cap on parallel runs
  across all sessions, cleanup by PID, and a scan of every log for FATAL and sanitizer
  reports. A fatal exit looks like a clean shutdown; trust a positive signal (the last
  frame number) and nothing else.
- **A watcher that outlives the session** for long runs, writing a status file and a
  notification when a run finishes, fails or goes quiet.
- **An ASan build as the boot loop.** ASan plus `--frames N` found most early crashes,
  and retail's own overruns.

### The oracle

- **An emulator build with an automation socket** (Dolphin here): frame stepping,
  memory reads and writes, log-only breakpoints, save states, frame dumps. Wrap launch
  and stop in a tool; stuck emulators and half-dead sockets cost many hours.
- **Replay the port's recordings into it**, synchronised on game state (loads, room
  changes, the card-work flag), not on frame numbers. Drive menus by their state, never
  by fixed frames or recorded presses.
- **The rule that goes with it:** nothing on screen is called correct, or "probably
  intended", without a same-moment comparison. Align frames by content before reading
  a difference; many "bugs" were a few frames of offset.

### Operations

- **CI minutes are money in a private repository.** macOS runners bill at ten times
  Linux; one afternoon of 19 four-platform runs used 1,128 of a month's 3,000 minutes.
  Platform builds run by hand, started by the owner; local checks gate pushes; fixes
  are batched into one push.
- **No pull requests for a one-owner project** once the checks are local. Push to
  main after the checks and say what was pushed.
- **One git worktree per session on the owner's machine**, and a tool that reports
  what deleting each one really frees. Sixty worktrees filled the disk.
- **Match processes by exact name or PID.** `pgrep -f` on arguments matches the
  shells and monitors that mention them, and launchers then wait on themselves forever.
- **Keep the things only the owner's machine has explicit**: the disc, the console
  font, the original compiler. Cloud sessions do everything else.

## Order of work

What the order was, and what it should have been where that differs.

1. **Inventory before code.** What SDK calls the game makes, which aurora provides,
   which hazards the source shows (a generated report, reproducible without a disc).
2. **Boot to the title screen** on the decomp's shape, by whatever means. Count the
   special cases as you go; the count is the exit test for the execution model (0003).
3. **Build the determinism and oracle tooling** as soon as there is a frame to compare.
4. **Sweep the ABI and layout bug families** (next section) across the whole tree,
   before playing further.
5. **Import and restructure** as soon as the title boots and a replay suite exists.
   Here it waited six weeks; see "what we would do differently".
6. **Give every subsystem an output early**: sound, real keyboard and controller
   input, saves. A silent subsystem hides its upstream bugs.
7. **Play the story for breadth**, the owner traversing with encounters off and easy
   battles, sessions recorded. Agents then soak each session with random encounters on,
   compare with the emulator, and fix.
8. **Count what has run, audit what has not**, after each new area.
9. **Features and modding after parity**, each behind an option, at seams (options
   table, named hooks, a game-state interface) and not by address.

## Bug families to sweep for early

Each of these produced several bugs that only showed when a scene reached them. All of
them can be found mechanically, most with a libclang pass, without running the game.
The count is what the sweep found here.

### Byte order

The console is big-endian. Data from the disc or the executable image must be swapped
by its real field widths, and the declared type is the only thing a generic loader has.

- **A table declared as bytes stays unswapped; a string declared as words is
  scrambled.** A file path swapped as words asked for a file that does not exist.
- **A value stored at one width and read at another** reads a different part of it on
  a little-endian host. The first `endian` sweep flagged 89 functions; 7 were real
  ([lessons/byte-order-sweep.md](lessons/byte-order-sweep.md)).
- **Colours built from bytes and read as words** (ARGB). Fix every producer.
- **Big-endian data kept for the renderer** (vertex and texture units) must never
  meet a host `+=`. A scroll step added in host order drew a ground effect as streaks.
- **Any file a function loads whole** is unconverted unless its load site converts
  it. The ship-battle AI rule files were never swapped: 62 of 63 enemies played with
  no magic, guard or second weapon for a month, through every soak and emulator check.
- **Tells:** a huge number that is a small one times 2^24; two bytes that look
  reversed; behaviour that is quietly off, since a wrong lookup table does not crash.
- **Sweep:** list every container format on the disc and check each has a converter;
  check every reader's access width against the loader's swap program; round-trip
  each converter over the whole disc.

### Pointer width

- **A pointer member in a retail-layout struct** moves every field after it and the
  stride. Lay every struct out at both widths and compare offsets; that found 25 views
  at once, one of which meant the battle teardown never killed its tasks.
- **Raw-offset reads of a record whose layout changed** (`*(T **)(p + 0x24)`), and
  macros that hide them from tools.
- **A host address through a 32-bit integer**: returns, arguments, sums. On macOS
  nothing below 4 GB is mapped, so a cut pointer faults on first use, which is a gift.
  Enable the cast warnings, read every site (166 here, 9 functions real), mark the
  harmless ones so the warning stays empty for new ones
  ([lessons/pointer-narrowing-triage.md](lessons/pointer-narrowing-triage.md)).
- **Allocations sized for 32-bit pointers.** One libclang survey of 1,064
  constant-size allocations found 24 overflows.
- **`sizeof` of a cast view is 8.** A reset shrank from 0x70 bytes to 8.
- **Half a pointer read as a value** made particle lifetimes depend on ASLR.

### Calling convention

PowerPC is forgiving where arm64 and x86-64 are not. Every one of these is silent
across translation units, and every one has a mechanical check.

- **Narrow integer parameters.** The PowerPC callee narrows; PC callees assume the
  caller did. About 1,790 declarations disagreed with their definitions; one hung the
  first battle. Fix at the definitions (take `int`, narrow on entry).
- **Narrow results.** Extended by the callee on PowerPC and Apple arm64, by nobody on
  x86-64. 60 declarations here, invisible on the Mac. They will bite on Windows.
- **float against double** in prototypes (64 declarations): the callee reads the
  wrong register. The battle camera sat tilted.
- **Variadic functions.** Apple's arm64 passes variadic arguments on the stack, so a
  definition must be variadic wherever its callers call it that way.
- **A `void` function whose callers use the result.** Retail returns whatever r3
  held, including a tail call's result. 25 places; one froze a battle.
- **A call through a cast to a function in the same file.** The optimiser converts
  arguments by position; unoptimised and ASan builds do not show it. Merging files
  creates these. 474 lesser mismatches still rely on separate float and integer
  registers and wait for the Windows build.
- **Order of evaluation.** Two draws from the random chain in one expression come out
  in clang's order, not the original compiler's. Give each draw its own statement.
- **Stack records shorter than what a callee fills**, and stack-passed arguments
  that move when a parameter's type changes.

### Clocks, loads and timing

- **Instant disc reads reorder script events** (0015). Model the drive.
- **The audio handshake.** The same number of interrupts as the emulator, delivered
  in batches, ran streams at 0.6 speed. Count both ends of a handshake per field.
- **A virtual clock that jumps inside a frame** while the host plays sound at real
  time: the battle music's gap (611 ms of virtual time in one 42 ms frame of loads)
  and the credits judder (a single status poll moving the clock). Neither shows in a
  game-time audio dump or a fast replay; both were found by the owner playing paced.
- **Anything stepped by host time** breaks repeatability (one torch flame did).
- **The game thread writing to a terminal** blocks when the terminal is slow: a
  30-second hang on the save screen. Log through a queue and a writer thread.
- **A timing fix moves every load after boot**, so every recording drifts. Timing
  changes need an option that keeps old recordings replayable.

### Renderer and stale data

- **The renderer reads a draw's textures and vertex arrays after the call returns.**
  What a draw points at must outlive its processing; the console consumed it at once.
- **Framebuffer copies**: stretched against one-to-one, alpha depending on the pixel
  format, a capture sampled in the frame that made it (a one-frame white block), a
  copy into part of a texture.
- **Texture identity is content, not address.** The game rebuilds some textures at a
  new address every tick; caches keyed by address grow or go stale. A texture outlived
  its file and a scroll slot pointed into a freed model.
- **Cached register writes**: state changed behind the renderer's back is not
  restored by setting the same value again.
- **Draws skipped while a pipeline compiles** make captures depend on host speed;
  the fast mode waits for the pipelines a frame draws with.
- **A NaN view matrix renders black with no log.** A marker pinned to the screen's
  corner is the tell.
- **One-frame glitches need every frame captured**, on both sides.

### Retail bugs the console survives

Use-after-free, reads past buffers, format strings missing an argument, `strcpy` into
buffers the translation outgrew, AI scripts that index rules the file does not have.
ASan finds them. Confirm with the emulator that retail does it too, then define the
behaviour (usually what the console's memory happened to hold) and cite the note.
Matching retail's arithmetic can wake a retail bug that wrong arithmetic had hidden.

### Code that has never run

A stub that traps still links; a family of functions that never ran can hide behind
one fault; a new gameplay system is a family that never ran. Sessions and the opening
reached 49% of the game's functions. Reading the 483 never-run units that held pointer
views found about 85 hazards before any scene reached them
([coverage.md](coverage.md)). Fixing data also opens code paths that had never run.

## Verifying

Four instruments, in the order they catch things.

| Question | Instrument |
| --- | --- |
| Did a refactor change the code? | Same-code check: per-function IR or machine code before and after. Runs anywhere. |
| Does this build play as that one did? | Replay suite: recorded sessions under the fast mode; random-chain trace, capture pixel hashes and card files must match. |
| Is the game right? | The emulator, same moment, same state: pictures, then values, then the random chain. |
| What breaks off the recorded path? | Soak tests: an autopilot wandering from a session's save with random encounters on. |

What made each one trustworthy:

- **Same-code** compares unoptimised code, so it misses what the optimiser does
  (calls through casts) and what only data shows (which declaration the loader swaps
  by). Read every reported difference; compare the generated layouts after every merge.
- **Replay suite** needs a noise allowance for the GPU and a pixel comparison done on
  RGB. It finds changes, not correctness.
- **Emulator comparisons** must compare decisions as well as pictures. List the
  enemy's move each round and compare the sets over a fight long enough to use the
  whole moveset. Cheats that keep enemies at 1 HP hide the enemy's behaviour; hold the
  party and leave the enemy at full health.
- **Random outcomes**: seeds come from the tick counter at every scene load, not only
  at battles. Match every seed, log every call on both sides (with the emulator's JIT
  branch following off, or it silently misses calls), diff the streams, and follow the
  first call that differs to a decision. When a follow drifts by a few draws, write the
  port's chain into the emulator each frame, except where random outcomes are the
  thing compared.
- **Nondeterminism**: hash memory per frame with host pointers masked, diff the first
  frame that differs, then watch the address.
- **Effects that change every frame**: compare the values that drive them, not
  pictures at the "same" frame.
- **Drawing questions**: trace the running game (skip probes, per-draw logs, a debug
  view of a pass's input) before reading which files a scene loads.
- **Soaks** need encounters on, free control at the start, a stretch where the route
  stays put, and a report that fails when no battle happened. A battle that "never
  ends" is often the autopilot.
- **A design's claims** each get one run before anything is built on them.
- **A function trace build** (every game function wrapped, per-session index of first
  frame, calls and callers, knock-outs) confirms what a function does and, as a side
  effect, exposed the whole void-result family.

## What we would do differently

Judgement, looking back; not rules Endymion set.

1. **Import the code much sooner.** The port carried 2,675 hand-written overrides
   (344,000 lines), each a full copy of a decomp unit, plus a transform pipeline, for
   six weeks. Copies drifted, the same rule was applied by hand hundreds of times, and
   slips entered with the copies (the Options screen crash was one extra dereference
   written into an override a month earlier). The pipeline is right only while the
   decomp is still moving. If the decomp is complete at the start, import it once the
   title boots and edit in place.
2. **Build shared headers before fixing layout bugs.** Most bugs came from two units
   disagreeing about one object. One definition per struct and one prototype per
   function removes whole families, and the consolidation took two days once started.
3. **Run every ABI check on day one.** Narrow parameters, narrow results, float and
   double, variadics, void results, pointer casts and evaluation order are all
   findable from source. Each was found here by a hang or a crash first.
4. **Write the class check after the second bug, not the eighth.** A week of layout
   bugs each waited for a run to reach its scene; the check then found 63 latent ones.
5. **Build coverage and the function trace in week one** and audit what has not run
   after each area.
6. **Start the replay suite with the first recorded session**, and settle the timing
   model before recordings pile up. The disc-poll fix on the last day would have
   drifted 44 sessions of recordings.
7. **Compare behaviour, not only pictures, from the first battle**, and distrust
   every cheat used to get through a comparison. The AI rule bug lived a month behind
   easy battles.
8. **Put the owner in paced, real-input play early and often.** The dead keyboard,
   the console-write hang, the music gap and the credits judder were all invisible to
   fast replays and scripted presses.
9. **Give audio an output in the first weeks.** Three bugs sat behind a silent mixer.
10. **Compile for the second platform early**, even if only `units-only` with a
    Windows target. Narrow results and the 474 cast calls are latent because only the
    Mac has ever run the game, and Windows has a 32-bit `long`.
11. **Survey the disc's formats on day one** and prove every converter over the whole
    disc. Per-route discovery of formats is how unswapped files hid.
12. **Budget disk, run slots and CI from the start**: worktree cleanup, a run cap, a
    watcher, manual platform builds.
13. **Keep the modding seams in mind while restructuring.** Converting formats to
    text and back, proven byte for byte over the disc, gave documentation, tests and
    mod support from one piece of work, and it was cheaper than expected.

What worked and should be kept as is: the read-only decomp with its porting and
decompiled source; decision records; the lessons log with specifics; move-or-change
commits proven by the same-code check; naming only what is understood, with the retail
address kept in a marker; an autopilot that reads game state; debug tooling added
freely behind options; the dev blog as a forcing function for understanding a find.

## Working with agents and the owner

- **Sweeping work and focused work are different jobs.** Architecture, surveys and
  triage across the tree suit one kind of session; a single bug and all implementation
  another. Research hands implementation to a separate thread.
- **Parallel agents need disjoint ownership and a handoff channel**: claim a unit
  before writing it, leave notes for units others own, reconcile at the end.
- **Triage a sweep's hits in parallel, read-only, then check every "real" verdict by
  hand** and turn the false positives into rules of the check.
- **The owner is on a phone.** A new message per milestone, a progress line at least
  every half hour during long runs, and the blocker stated first. Edits notify no one,
  and a hung run looks the same as a quiet one.
- **Sessions on the owner's machine** see only typed messages, need the plan handed
  to them, and each work in their own worktree. Standing permissions (builds, runs,
  pushes that are not forced) are worth setting up once and writing down.
- **Find bugs before the owner does.** Compare every checkpoint of a route with the
  emulator before reporting it working, and never ask the owner to relay text between
  sessions.
- **Rerun a reported difference on the current tree before tracing it**, and compare
  against a baseline from the same build and route, run again.

## Notes for Phantasy Star Online

Not researched for this document. These are considerations from general knowledge of
the game, to verify against its decomp and disc before relying on any of them.

- **How complete the decomp is decides the plan.** Skies started with every function
  but seven matching, with porting and decompiled source. If PSO's is partial, the
  pipeline era (decomp still moving) lasts longer, and the port needs a way to run
  unmatched functions; settle that before decision 0003's equivalent.
- **The language.** If the game is C++ (classes, virtual tables, static constructors,
  exceptions or RTTI), then object layout with a vtable pointer, member-function
  pointers and constructor order join the pointer-width family, and the one-function
  file shape will differ. Check what the same-code check and the libclang tools need.
- **Shared ancestry.** Both games came from the Dreamcast and Sega's Ninja library,
  so model, motion and texture formats may be related. Check before rewriting the
  converters, the model exporter and the texture pack path. The compression and
  archive formats are its own.
- **The audio library** may or may not be MusyX. If it is not, the host DSP and
  stream timing work carries over only as method: model the handshake, count both ends.
- **It is a real-time action game.** There is no turn structure to hang comparisons
  on. Replays depend on frame-exact input and timing far more than Skies did, so the
  virtual clock, the drive model and input recording must be right before recordings
  are trusted. An autopilot needs movement and combat, not menus. Expect comparisons
  with the emulator to lean on writing state (position, random chain) into it.
- **Random drops and enemy behaviour** are the game. Find every random source and its
  seeds first, and build the chain trace and the follow tools before the first soak.
- **Network code is a new seam.** The console's network adapter and socket library
  need a host replacement as the disc, pad and card did. Decide early what "online"
  means for the port (the original servers are gone; community servers exist) and keep
  offline and split-screen play as the first milestone. The wire protocol has its own
  byte order and packing, fixed by what servers expect and independent of the host:
  convert at the wire, explicitly, and never let a struct's host layout reach a packet.
  Anything encrypted or checksummed (packets, saves) needs its arithmetic matched
  exactly, widths and signedness included.
- **Network timing is not deterministic.** For replays, record received packets with
  their virtual times beside the pad file, and replay them through the same seam, as
  the drive model does for reads. An oracle comparison online needs a local server
  both sides can talk to.
- **Content arrives over the network** (quests, with their own script bytecode).
  That is disc data by another route: the same converters, the same whole-corpus
  proofs, and a place to load user files from. It is also input from an untrusted
  source, so define the overruns instead of reproducing them.
- **Endymion's online layer is meant to be generic** (see project memory,
  "online-mode-vision": a game-agnostic layer his own games can reuse). PSO's network
  seam is a natural first client for it; keep the game's protocol behind that seam.
- **Several local players** means several pads and split views from the start: test
  real controllers early, and check anything that assumed one viewport.
- **Saves** may be tied to the card and a serial in ways Skies' were not; read the
  save path against the emulator's memory before choosing a host format (0016).
- **Handhelds are tile-based GPUs, and GX draws are small.** On the Odin (Adreno 740) half
  of a busy Skies village's GPU time was vertex work and per-draw set-up, which a tiler
  pays in its binning pass and again in every bin: aurora's vertex fetch decoded GX's
  packed bytes a component at a time, and the game made about 3,000 draws of ten vertices
  a picture. Measure with every draw scissored to one pixel before touching fragment
  shaders, read each vertex's words once (aurora's vertex window), and expect a GX game's
  habits (invalidating the vertex cache before every primitive, a tiny array for each
  primitive) to defeat draw merging. Carrying those arrays in the vertex stream lets the
  draws merge, but merged triangles share 2x2 quads, so texture detail along shared edges
  changes: an option, not a free fix ([case](lessons/tiler-vertex-cost.md)).
- **Carry over as tools, not as code**: the run wrapper and watcher, the oracle
  driver, the replay suite, the same-code check, the prototype, call, void-result,
  evaluation-order and layout checks, the coverage and trace build, the disk and
  worktree report, the blog and docs habits.
