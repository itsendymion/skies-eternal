# Align a pose difference by content before tracing it

**Rule:** near some scenes the port and Dolphin are a few frames apart, so frames with
equal numbers show different moments. Before tracing a difference, find the
best-matching Dolphin frame by content, frame by frame, and compare there.

## Vyse "sitting lower" on the post-battle deck

**Symptom.** A report had Vyse sitting lower on the post-battle deck at port frame
11450.

**Cause.** Near 11400 the frame offset drifts. The report paired port 11450 with a
Dolphin frame 4 frames later, mid crouch-to-stand.

**Evidence.** At the best-matching frame (mean pixel difference 2.5) the images and
every actor's payload (position, rotation, motion and phase) agree.

**Method note.** A frame-stepped Dolphin run also has to replay the route's presses
(`hold_gc_buttons`) and seeds, or it waits on the results screen.

## The opening explosion (4270 to 4320)

**Symptom.** At equal frame numbers the port's fireball looked bigger and pinker.

**Cause.** Port frame N is Dolphin's N+1 there, static frames included. The fireball's
shell grows and turns from yellow to pink every frame, so one frame of offset showed as
size and colour.

**Evidence.** The effect tasks' per-frame state (fn_800A816C) agreed exactly at N+1.
