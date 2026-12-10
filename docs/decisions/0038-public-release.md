# 0038: The public release under itsendymion

Status: accepted (2026-12-08)

The port goes public with its first release, under a name that isn't its owner's
(Endymion, 2026-11-24 and 2026-12-08). The public account is **itsendymion** (Endymion, the
name the dev log already uses). The private repositories stay the working copies.

**Decision:**

1. **Fresh history, one commit per release.** Each release is exported from the private
   repositories by `tools/release/export_public.py` and committed to the public one as a
   single commit by Endymion. The private history is not rewritten or published: most of
   its commits carry the owner's name and address, and its files name him in hundreds of
   places. A snapshot can be checked whole; a rewritten history cannot.
2. **The decomp is published too** (Endymion, 2026-12-08), the same way, as
   itsendymion/skies-decompiled (Endymion, 2026-12-08; the port keeps it at
   `extern/skiesrebuilt-direct`), so the public port builds from a clean clone. The aurora
   fork is published as itsendymion/aurora, forked from encounter/aurora, with the port's
   changes as one commit on top of the upstream commit they last merged.
   The working fork the port develops aurora in goes private like the other working copies
   (Endymion, 2026-12-10): its commits carry the owner's name and address. CI reads it
   with the same token as the decomp.
3. **What leaves out and what is rewritten** is listed per repository in
   `release/export-*.json`: the agent guides, the retired `blog/` and the private
   workflow are left out; the owner's name, handle and home paths are rewritten or
   dropped. The export refuses to finish while anything on its denylist still matches.
4. **MIT** for the port's own code (`LICENSE`, Endymion, 2026-12-08). The game code in
   `src/game`, `src/engine` and `src/musyx` is reverse-engineered from SEGA's game and the
   project claims no rights over it; `tools/dcaudio` stays GPLv3.
5. **The Android package is `io.github.itsendymion.skieseternal`**, as the Mac app's
   bundle identifier already is (0036). Android treats a new package as a new app with its
   own folder, so this had to happen before the first public APK. An install of the old
   package keeps its saves in its own folder; copy them into the new one.
6. **The README is about the port** (Endymion, 2026-12-08): `release/README.md` becomes the
   public README.md, without a personal story section.

**Why not rewrite history:** 483 of the port's commits and nearly all of the decomp's are
authored under the owner's real name and address, every agent commit links a private
session, and the old file contents name him throughout. Filtering all of that and then
proving nothing was missed is harder than exporting a tree that a denylist can check.
