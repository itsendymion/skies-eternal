# Milestone 2 close-out

Milestone 2 ([plan](milestone-2-plan.md)) set out to run the decomp's own `main` on the
host and play the boot sequence from the user's disc to the title screen. It closed on
2026-10-07 on macOS arm64, well past that goal: New Game plays through the opening, both
scripted battles, Alfonso's ship, the Antonio fight and the Little Jack to the world map,
compared frame by frame with Dolphin. The owner chose to close it on macOS and carry the
Windows and Android device runs into milestone 3.

## Exit criteria

| Criterion | Status | Evidence |
| --- | --- | --- |
| 1. `--disc` runs the decomp's `main`, boot returns 1, the frame loop runs | Met | Every run since PR #3 |
| 2. The boot sequence plays as in Dolphin: logo, warning, attract script, title | Met | Compared frame by frame from PR #12 on (decision 0011); the attract movie plays to the title screen (PR #21) |
| 3. The title menu responds to a gamepad on every platform, the keyboard on desktop | Met on macOS | Keyboard: PR #50, tried by the owner on 2026-10-07. Until then the keyboard did nothing, because no run had used a real key (lessons log). A physical controller goes through aurora's SDL gamepad support and has not been tried by hand |
| 4. Ten minutes of attract under ASan on desktop, and on an Android device | Met on macOS | 36,000 frames of boot and attract under ASan with no input, exit 0, no report (2026-10-07). ASan routes also cover 35,000 frames of New Game |
| 5. Sound banks and the title stream load; the game never waits on audio; silent | Met | Decision 0006; PRs #17 and #34 |
| 6. Every function comes from decomp source, an override or a shim; anything missing stops with its name | Met | `config/units.json`: 2,278 decomp, 998 decomp with transforms, 2,828 overrides, 8 traps, 818 excluded SDK/runtime units. `src/host/trap.c` names any missing function |
| Platforms: Windows x64 and Android arm64 run it; Linux x64 builds in CI | Builds only | The first Build run since 2 October (run 37656792685) failed on all three; PR #52 fixed them (Windows `mkdir`, the runner's NDK 30, a stale inventory), and run 37659575843 built Windows x64 and Android arm64, with Linux x64 failing only on the inventory refresh #52 applied. Running the game on Windows and on an Android device moves to milestone 3 |

## Beyond the plan

The plan's "not in scope" list included gameplay after the title, saving to a memory card
and enhancements. Milestone 2 did these anyway, because the running game was the only
practical check that each fix preserved behaviour:

- **Gameplay** from New Game to the world map: field tasks and actors (decision 0009),
  battle objects (0010), menus at retail layout (0012), floating-point fidelity (0013),
  disc read timing (0015). Routes in `tools/routes/` replay each stretch.
- **Saves**: memory-card saves byte-compatible with retail in both directions (0016) and
  `--save-anywhere` (0017).
- **Dolphin as the oracle** (0011): `tools/oracle/oracle.py` drives a Dolphin build with
  an automation socket for frames, memory, call logs and cheats; seeds are matched and
  random-number streams compared call by call.
- **Tooling**: `--fast` (a virtual clock for reproducible runs), `--press`, `--capture`,
  `--cheat`, `--background`, `tools/run/run.py` and `oracle.py launch`/`stop`.
- **Layout checks in CI** (`tools/port/layoutcheck.py`): `tables`, `views`, `heap` and
  `endian`, which found dozens of latent bugs before they crashed (64 in PR #38 alone).
- **Lessons**: `docs/lessons-learned.md` and the case files in `docs/lessons/`.

## Carried into milestone 3

- Decision 0014: layout-driven transforms and declarative converters, the first work of
  milestone 3.
- Windows x64 and Android arm64 device runs; a physical controller on each platform.
- Audible audio (in progress in its own thread, with the Dreamcast soundtrack option of
  decision 0018).
- A true save anywhere that restores the player where they saved, not where the scene's
  script places them after a load.
- Plan section 9, owning the game code after boot (decision 0007).
- Open differences from Dolphin:
  - the world map's translucent cloud wall is missing (its actors match; the difference is
    in drawing);
  - the Antonio intro runs about 3 frames late under `--fast`
    ([case](lessons/boss-intro-load-lag.md)): a decision amending 0015;
  - one battle-2 reaction comes 11 frames later in Dolphin;
  - port frame 8854, a black frame with a light-blue block, has no Dolphin frame to compare.
- Known hazards: 81 overrides spell CodeWarrior's `#pragma fp_contract on`, which clang
  ignores; about 120 callers of fn_801CAD3C have unchecked stack record sizes; the four
  `heap` known bugs in fn_800C6310's object; 73 narrow return types.
