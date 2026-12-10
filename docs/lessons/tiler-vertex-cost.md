# Vertex work on a tiler: the byte-by-byte vertex fetch and the tiny draws

Found on 2026-11-23, hill-climbing the Odin 2 Portal (Adreno 740, Android 13) toward a steady
120 pictures a second. Aurora commit `8b3dc00` (itsendymion/aurora, branch skies/render-perf,
merged into skies/toon-lighting).

## The symptom

With the frame-rate governor in place (`govern_tick`, [android-bring-up.md](android-bring-up.md#frame-rate)),
the game ran at full speed everywhere, but a busy village settled at one picture a tick
(30 a second) with cel shading on. Its scene cost about 19 ms of GPU a picture at the
GPU's top clock (680 MHz), where 60 a second needs under 16.7 ms and 120 under 8.3 ms.

## How it was measured

Every number is GPU time a drawn picture from aurora's timestamp queries
(`AURORA_GPU_TIMES`, read by `tools/android/bench.py`), at 680 MHz, with the governor off
(`SKIES_FPS=govern=0`) and hidden frames drawn (`AURORA_HIDDEN_FRAMES=draw`), so every
step compares the same pictures. Each scene loads a save at the same spot and stands
still for 25 seconds after 15 of warm-up. The configs are cbase (`--widescreen --fps 120`),
cel (`+ --cel-shade`) and all (`+ --bump-map=subtle` and the HD pack).

The question was which side of the GPU the time was on:

- **Narrow pictures.** 4:3 instead of 16:9 draws a quarter fewer pixels. The rift went
  16.15 to 15.92 ms and the sky 6.26 to 6.11: the time did not follow the pixels.
- **A flat fragment shader** (`AURORA_DEBUG_FRAGMENT=flat`, every fragment one grey):
  the village with cel went 12.9 to 10.5 ms. Texturing and the TEV stages were not most of it.
- **One-pixel draws** (`AURORA_DEBUG_DRAWS=pixel`: every draw scissored to one pixel, so
  the vertex work and the draw set-up stay and the fragments go): 8.46 ms of the
  village's 18.75 was left with no pixels drawn at all.
- **No draws** (`AURORA_DEBUG_DRAWS=none`) leaves only the passes' clears and resolves,
  the floor the other numbers sit on.

So about half of the village's picture was vertex work and per-draw cost. On a tiler
that is paid more than once: Adreno runs a binning pass over every draw (the vertex
shader's position work, to find which bins each triangle touches), then for each bin
runs the draws that touch it again, vertex shader included. Per-vertex cost is
multiplied by the number of bins a draw lands in, and per-draw set-up is paid in the
binning pass and again in each bin.

## The cause

GX vertices are packed bytes in the game's display lists, with strides like 13 or 34
bytes. Aurora uploads the stream as it is to a storage buffer (`vbuf`) and the vertex
shader decodes it. The decode read every component separately: for each attribute it
computed the byte address, loaded the one or two 32-bit words that hold it, guarded the
second load, shifted and masked, and branched on the vertex's alignment at run time (a
34-byte stride puts each vertex at another alignment). A vertex with a
position, a normal and a texture coordinate made several guarded word loads an attribute,
with branches, and every indexed attribute's index was fetched the same way before its
array element was. The generated shaders can be read with `AURORA_DUMP_SHADERS=<dir>`.

## The fix

The vertex window (aurora `8b3dc00`, `VertexWindow` in `lib/gx/shader.cpp`): with one
vertex an invocation (no line or point expansion), the shader loads the words holding
the vertex once, `vw0..vwN` from `vbuf[vbyte/4]`, and realigns them to the vertex's first
byte with one funnel shift each (`va<i> = (vw<i> >> vsh) | ((vw<i+1> << 1) << (31 - vsh))`).
Every direct attribute and every index is then read from `va<i>` at a byte offset known
when the shader is built, so the per-component work is a shift and a mask with no
branches. Same bytes through the same conversions, so the pictures are identical.
`AURORA_VERTEX_WINDOW=0` builds the old loads, for comparing.

A second, smaller fix in the same climb: aurora set the index buffer before every
indexed draw. It now binds it once a render pass and passes each draw's first index
(`AURORA_INDEX_REBIND=1` restores the old binding).

## Before and after

Odin, GPU ms a drawn picture:

| scene   | config | before | vertex window | + index bound once |
|---------|--------|-------:|--------------:|-------------------:|
| village | cbase  | 18.75  | 13.26         | 13.05              |
| village | cel    | 19.74  | 13.90         | 13.71              |
| village | all    | 22.13  | 16.69         |                    |
| Soltis  | cbase  |  9.21  |  6.86         |  6.79              |
| Soltis  | cel    | 11.47  |  8.12         |  8.03              |
| Soltis  | all    | 13.48  | 10.44         |                    |

One-pixel draws (vertex work and set-up only): village 8.46 to 6.41 ms, Soltis 5.36 to
4.77 ms. With the governor on and `--fps 120`, the village with cel went from 1 picture a
tick to 2 (60 a second), and Soltis held 4 (106 a second).

Mac (M-series, Metal), GPU ms a frame, median of 33 to 34 logged spans of 120 frames:

| scene   | config | window off | window on | + index bound once |
|---------|--------|-----------:|----------:|-------------------:|
| village | cbase  | 8.35       | 8.90      | 8.22               |
| village | cel    | 6.30       | 6.69      | 6.47               |
| village | all    | 6.49       | 6.64      | 6.44               |
| Soltis  | cbase  | 8.21       | 8.07      | 8.20               |
| Soltis  | cel    | 7.40       | 7.47      | 7.37               |
| Soltis  | all    | 8.55       | 8.61      | 8.36               |

The Mac is not vertex-bound and these spans vary by more than the change: neutral. Its
pictures were byte-identical with the window on and off: village, Soltis, the sky and the
rift, 1,318 pictures (`build/macbench/ab.sh`, `SKIES_CAPTURE=pictures`).

## Then the draws themselves: merging, and why it isn't byte-identical

With the fetch fixed, the village still made 3,085 draws a picture of about ten vertices
each, and aurora merged none of them. Counting why (the `AURORA_GPU_TIMES` line lists the
dirty state of every draw recorded) showed about 2,650 of the 3,086 had nothing dirty but the
immediates, and in every one of those an array's upload had moved: the game calls
`GXInvalidateVtxCache` before every primitive, which drops aurora's cached array uploads,
and points `GX_VA_TEX0` at a few coordinates of the primitive's own (18 to 66 bytes,
stride 6). Every draw uploaded its arrays again at a new offset, so no two had the same
immediates.

`aurora_gx_merge_small_draws` (`--merge-draws` in the port, Graphics: Fewer draws) does
three things: an array whose bytes are those of its last upload reuses that upload; a
texture coordinate array of at most 512 bytes is carried in the vertex stream instead (each
index replaced by its element's bytes, big-endian as the stream's are, read by the shader as
a direct attribute with the same conversion); and a draw whose only dirty state is the
immediates, and whose immediates come out the same, merges with the draw before. The
village went to 443 draws, and its GPU time with cel shading from 13.7 to 5.6 ms.

Odin, `--fps 120` with the governor on, after the option was cleaned up (step 9):

| scene   | cel shading, option off | cel shading, option on | + bump maps and HD pack, on |
|---------|------------------------:|-----------------------:|----------------------------:|
| village | 60 (2 a tick)           | 118.5                  | 118.0                       |
| Soltis  | 106                     | 118.3                  | 118.5                       |
| rift    | 85 (3 a tick)           | 118.5                  | 118.3                       |
| sky     |                         | 118.5                  | 118.5                       |

Pictures a second, every scene at full game speed; with the option the GPU was 57 to 92%
busy, often below its top clock. The Mac is not draw-bound: Soltis with `--fps 120`, three
runs each way alternating, 7.18 to 7.28 ms of GPU a frame without the option and 6.82 to
7.19 with it. (One pair of runs had put the option 6 ms behind; the Mac's GPU time moves by
that much between runs, so compare there only by alternating.)

On the Mac the merged pictures were not byte-identical: 26 pixels along one stone step's
edge in the village, by up to 9 levels. Bisecting found it:

- Upload reuse alone (no merge) was identical, so the data was right.
- Merging only triangle lists, quads or fans was identical; merging triangle strips was not.
- Merging the first 725 strips of each picture was identical and 726 was not: an 18-vertex
  strip merged onto a draw of 50 vertices. Its bytes, its bind group generation and its
  state were all the same as when drawn alone.
- With every fragment flat grey (`AURORA_DEBUG_FRAGMENT=flat`), merged and unmerged were
  identical: same coverage, same depth. With the fragment showing texture coordinate 0
  (`=uv`), identical: same interpolation. With it showing that coordinate's screen
  derivatives (`=deriv`), different, in the same pictures.

Across the four bench scenes on the Mac (cel shading, bump maps and the HD pack, 2560x1440,
121 pictures each, `--merge-draws` against without):

| scene   | pictures that differ | pixels a picture (median, max) | most levels |
|---------|---------------------:|-------------------------------:|------------:|
| village | 71                   | 72, 92                         | 13          |
| Soltis  | 76                   | 43, 115                        | 57          |
| sky     | 29                   | 2, 6                           | 1           |
| rift    | 76                   | 195, 237                       | 52          |

Out of 3.7 million pixels. The larger level differences are a few pixels each: in Soltis,
short runs along the edge of the glowing light shaft, which side by side look the same.

So the difference is the texture's level of detail along an edge where a merged triangle
meets an earlier one. A GPU shades fragments in 2x2 quads to take derivatives, and may put
fragments of two triangles of the same draw in one quad; across draws it cannot. The
pictures differ by a mip level's blend at a few edge pixels, which aurora's own merging of
draws with no state change at all already does. It is off by default for that reason.

## The rule

On a tile-based GPU, vertex work and per-draw cost are paid in the binning pass and again
in every bin a draw touches. Before optimising fragments, scissor every draw to one pixel
and see what is left. A vertex fetch that decodes packed bytes should load each vertex's
words once and take its fields at offsets fixed when the shader is built. Merging draws
changes texture detail along shared edges (derivatives are taken across the quads of one
draw), so a pixel-exact port can only offer it as an option; to find what a merge changes,
compare flat, coordinate and derivative fragments.
