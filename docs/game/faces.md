# Faces

Skies of Arcadia Legends never moves a mouth. Every face is a single painted texture with
the eyes and the mouth drawn into it, and characters change expression by swapping that
texture for another. In dialogue the swap happens once per line, as the line begins. While
the text types out, the face holds still: no lip movement, and no blinking either.

What follows comes from the decomp, from a survey of the disc's model files made with
`tools/textures/pack.py index`, and from the opening route
(`tools/routes/opening-second-battle.txt`, Alfonso's bridge speech and his room with Vyse
and Aika, port frames 3,500 to 16,600) played in the port with a temporary trace and in
Dolphin with the same presses (2026-11-15).

## One texture per face

- **Party faces** are named `tkCCCVVV`. `CCC` is the party member: 000 Vyse, 001 Aika,
  002 Fina, 003 Drachma, 004 Enrique, 005 Gilder (Enrique before Gilder, checked by eye
  against the faces and by which lines set them). `VVV` 000 is the neutral face, and the 100s are expressions.
  In the field they are 128 by 128 texels (GX CMPR, compressed). The battle models carry
  their own smaller 64 by 64 set.
- There are 376 distinct party faces on the disc: 73 for Vyse, 84 for Aika, 56 for Fina,
  36 for Enrique, 46 for Gilder and 14 for Drachma. `field/player.mld`, the walking Vyse,
  has only two of them, the neutral face and a smile. Each event's model file
  (`field/aNNNxxNN.mld`) brings the expressions that scene uses.
- Some event models carry a second party set, `htCCCVVV`, also 128 by 128. In the
  opening's deck scenes Vyse wears `ht000101`, `ht000116`, `ht000130` and `ht000131`, and
  Aika `ht001130` and `ht001131`; the `tk` faces show in Alfonso's room and in the field.
- **NPC faces** are mostly 64 by 64 and named `tcNNNN10`, with alternates at `11` and `12`.
  The naming isn't a rule, though: Alfonso's faces are `tc900120` to `tc900134`, and his
  `tc900110` to `112` are a jewel, his hair and an ear.
- The mouth is small. On the 128-texel faces the lips sit around x 40 to 87 and y 70 to
  105 for Vyse, and x 48 to 79 and y 70 to 110 for Aika and Fina. The closed mouth itself
  is a line about 25 to 40 texels wide and 3 to 8 tall.
- Many expressions already have an open mouth: shouts, "O" shapes, open smiles. For four
  of the party there is also a face that is the neutral face with only the mouth opened,
  with the eyes left identical: Vyse `tk000115`, Aika `tk001114`, Fina `tk002115` and
  Enrique `tk004112`. Each sits in an event file. Drachma and Gilder have no such face.

## How a scene changes a face

Every character and NPC in these scenes is drawn as an animated route object
(`fn_801E676C`, then `fn_801E583C`) with its own texture list at actor `+0x100`. One entry
of that list is the face.

Script command 3 (`fn_8015DACC`) sets the expression. The scene's model file lists the
expressions it uses, in the actor's field record (`+0x1C8`, then the record's `+0x20`
list). The command copies one of them over the face entry. It finds the face entry the
first time by name prefix (`fn_8016748C`) and keeps it in the script state at `+0x74`. In
the trace, Vyse went from `tk000000` to `tk000192` to `tk000183`, changing at frame 16,329,
one frame after his line started typing at 16,328. An lldb watchpoint on Alfonso's face
entry stopped in `fn_8015DACC`.

In Dolphin, Alfonso's face is pixel-identical across 39 captures through his line (every
other frame from 16,424 to 16,500). Vyse's face changes once, when his line starts, from an
open "O" to gritted teeth, and then holds.

The field has a second texture-swapping mechanism that faces don't use. Script command
0x64, named "TextChange" in the game's own messages but really a texture change
(`fn_80208C08`, handled by `fn_8015C928`), picks a frame of an actor's frame-table texture
animation. Only route actors set up with a table use it (route data kind 0xD or more). In
the opening's scenes no actor had a table, and the command was never posted.

## In battle

Battle characters have a face slot too: the first texture-list entry named `tk...` or
`tx...` (`fn_80015CFC`). Battle command 0x0E, `FACECHANGE` (task `fn_8004A260`), copies
frames from a table into it, and that is how a hit or a cast changes the face. The `tx`
faces belong to the S-moves, and several of them have wide-open mouths. The S-move cut-in
textures `tw010000` to `tw010005`, which `fn_800656A8` swaps in, aren't faces at all. They
are one swirl-and-glow texture in the six element colours, and `tw010006` is a white flare.

## The port's lip sync

`--lip-sync` ([docs/lip-sync.md](../lip-sync.md)) adds what the console never did. While a
line types out, the speaker's face swaps between the expression the script chose and a
painted open-mouth version of the same face, in time with the text.
