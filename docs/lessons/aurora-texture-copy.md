# The battle-intro swirl shows the deck floor: aurora stretches texture copies

**Rule:** the console writes an EFB-to-texture copy one to one from the first texel;
the destination's size only sets the row stride. Aurora scaled the copy over the whole
destination. A port frame that looks like a zoomed-in corner of the right picture is
the tell; log GXSetTexCopySrc/Dst and GXCopyTex around it.

## Symptom

At port frame 8853 the battle-intro swirl showed the deck floor and the rail, where
Dolphin shows Vyse and Aika. Mean pixel difference against Dolphin was 21-26 per
channel over the swirl.

## Cause

fn_80226D14 captures the frame for the swirl: it copies the 640x480 EFB into a
1024x512 texture. The swirl (fn_800AF8F8) draws that texture with texture coordinates
up to 0.625 and 0.9375, which is exactly the 640x480 corner.

On the console GXCopyTex writes the source rectangle's pixels one to one from the
texture's first texel. GXSetTexCopyDst's width and height only give the texture's row
stride and size (without the mipmap box filter they are the source's own), and the
source is cut at the EFB's edge.

Aurora (GXFrameBuffer.cpp, `copy_tex`) instead scaled the source rectangle, clamped to
the EFB, over the whole destination. So the coordinates up to 0.625 and 0.9375 sampled
the frame's top-left 400x450 pixels, magnified.

## How it was found

The swirl's picture was a magnified top-left corner of the right frame, not a wrong
picture. Logging GXSetTexCopySrc, GXSetTexCopyDst and GXCopyTex around it showed the
640x480 source going into a 1024x512 destination.

## Evidence

| | Mean pixel difference against Dolphin, per channel |
| --- | --- |
| Before | 21-26 |
| After | 2-3 |

After the fix the swirl matches Dolphin, about two frames early.

Still open nearby: port frame 8854 is a black frame with a light-blue block, and there
is no Dolphin frame to compare it with.

## Fix

`src/sdk/gx_copy.cpp` adapts GXSetTexCopySrc/Dst and GXCopyTex in the port's own GX
layer; aurora is unchanged. When a colour copy without mipmaps does not fill its
destination, the adapter keeps aurora's copy (and its clear), then rebuilds the
destination as the console has it:

1. it snapshots the EFB before the copy (`aurora::gfx::resolve_pass`);
2. it draws the copied rectangle one to one into the top-left corner of an offscreen
   target of the destination's size (`create_pass` and a custom draw);
3. it copies that target into the destination with GXCopyTex, which converts it to the
   destination's format.

The rest of the texture is cleared; retail leaves whatever the memory held there, which
nothing samples. Every other copy is unchanged.
