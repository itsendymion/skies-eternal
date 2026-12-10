# 0029: Mods replace disc files through aurora's DVD overlay

Status: accepted (2026-11-18)

Decision 0027 made model files editable (export to glTF, import back into the disc's
file), but the port read every file from the disc image, so an edited model could not be
played. The other formats opened for modding so far (enemy scripts, field scripts, data
tables, map objects, effect files) each hook the point where the game uses the data;
a model file is used whole by many readers (the loader, the relocation, the chunk walker,
the texture code), and an edit changes its length, so it has to arrive as a file.

**Decision:**

1. **Whole files, served at the DVD layer.** A mod's file takes the place of the disc
   file with the same path, for every reader, through aurora's overlay API
   (`aurora_dvd_overlay_files`): aurora rebuilds its file table with the replacement,
   keeping the disc's entry numbers, and reads it through callbacks (a host `FILE`).
   The game sees the file's own length when it opens it, as it would a disc file's.
2. **The mods folder is the place.** Each mod's `files/` folder, laid out as the disc
   is, in the load order the enemy scripts' mods use (decision 0023, design step 5); then
   `--files <dir>` for trying a file without making a mod. A later folder wins, as a
   later mod does for scripts.
3. **After the converters.** The files are put in place after `skies_scripts_load`, so the
   converters that build the scripts folder from the disc read the disc's own files.
4. **Timing stays the disc's.** A replaced file keeps its entry number, so the drive model
   (decision 0015) times its reads at the disc file's place.

**Not covered:** a file that only adds to a disc file (a patch), which the per-format
hooks do; and a map object edit (decision 0026) on a model file a mod also replaces, when
the model edit changes the object section's fingerprint (`docs/modding/files.md`).
