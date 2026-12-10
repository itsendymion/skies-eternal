# 0027: Models, animations and cameras as glTF, written back by patching the disc's file

Status: accepted (2026-11-18)

Endymion asked on 2026-11-18 to open up all of the game's data formats for modding
("let's do all of them"). This one covers the models, animations and cameras: the
disc's model files (`.mld`) and the archives of them (`.mlk`, `.sml`). They are also
the start of the model pipeline the world map work needs for better replicas
([design/world-map-scale.md](../design/world-map-scale.md)), and of smoothing low-poly
geometry.

**Decision:**

1. **glTF 2.0 is the exchange format.** It carries everything a 3D tool needs (node
   trees, skins, keyframe animations, cameras, PNG textures) and Blender, Maya and most
   engines read and write it. What glTF has no field for (the game's strip flags, blend
   factors, raw material and texture chunks, node flags, record numbers) rides in
   `extras`, as flat lists of numbers, which Blender's custom properties keep.
2. **Export shows what the game draws.** The exporter walks each tree as the game's
   chunk walker does (`chunk_cpu.c`): one shared vertex buffer, weighted vertices
   accumulating across nodes, the polygon list's cache and replay, and material state
   carried from node to node. Motions are sampled per frame, as the game's interpolators
   give them, so a tool sees the animation the game plays.
3. **Import patches the original file.** A model reference, motion or texture the glTF
   leaves as exported keeps its bytes; a changed one is written as a new chunk before
   the texture table (the game shrinks the block there) and its list item is pointed at
   it. A glTF imported unchanged gives back the original file byte for byte, so the
   object lists, collision and everything not yet understood survive any edit.
   Changed textures are written in the disc texture's own format at its size (the
   game's texture memory is the retail size; decision 0029's first test overflowed it
   with RGBA8), or as RGBA8, which is exact, with `--exact-textures`; the original GVR is kept
   otherwise.
4. **Proof is the game's view, on the whole disc.** `models.py roundtrip` rebuilds every
   model file from its glTF and compares the result with the disc's as the game would
   draw it (triangles in model space, texture coordinates, textures, colours, materials,
   every node at every frame of every motion, texture pixels). Byte equality is not the
   test for a rebuilt file, because a rebuilt tree is laid out differently.
5. **Tools only, nothing from the disc in git.** Everything runs on the player's own
   disc and writes under `build/`.

**Not covered yet:** `.mll` archives (cameras and shape motions are written back since 2026-11-18). (The
port plays a modded file from a mod's `files/` folder or `--files` since decision 0029.) A modded model file changes
words in the object section (model and motion list items), so decision 0026's
fingerprint of that section no longer matches it; the two need to agree on a fingerprint
before both kinds of mod can apply to one file.
