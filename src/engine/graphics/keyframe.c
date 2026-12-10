/*
 * keyframe: a keyframe animation, a list of (frame count, value) entries played
 * forwards or backwards. keyframe_animation_start starts one and keyframe_animation_advance advances it a frame.
 */

typedef signed short s16;
typedef signed int s32;

typedef struct Entry {
    s16 delay;
    s16 value;
} Entry;

typedef struct AnimState {
    s16 value;
    s16 count;
    Entry *entries;
    int changed;
    s16 index;
    s16 delay;
    s16 field_10;
    s16 step;
} AnimState;

typedef struct KeyframeEntry {
    s16 duration;
    s16 value;
} KeyframeEntry;

typedef struct KeyframeStart {
    s16 value;
    s16 count;
    const KeyframeEntry *entries;
    s32 elapsed;
    s16 index;
    s16 duration;
    s16 field_10;
    s16 step;
} KeyframeStart;

_Static_assert(__builtin_offsetof(Entry, value) == 0x02, "retail halfwords sit at offset ^ 2 in host order");
_Static_assert(__builtin_offsetof(KeyframeEntry, value) == 0x02,
               "retail halfwords sit at offset ^ 2 in host order");

void keyframe_animation_advance(AnimState *state);
void keyframe_animation_start(KeyframeStart *state, const KeyframeEntry *entries, s32 count, s32 direction);

/* --- 0x801DD7D8: advance a keyframe animation --- */

/*
 * Departure from the decomp: the keyframes are a field record's command-2 payload (see
 * keyframe_animation_start), in host order by words (model_data.c), so each entry's retail
 * halfwords value (+0x00) and delay (+0x02) sit at offset ^ 2. The decomp read the
 * delay as the value on the host, and its -2 stop and negative endpoint tests looked
 * at the value.
 * Port rule: preserve retail ABI and data assumptions (Endianness and
 * serialized data; see docs/override-changes.md).
 *
 * When the cached delay runs out, steps the index (wrapping at both ends and setting
 * the change word) and caches the entry's value and delay. A negative delay is an
 * endpoint: -2 stops the step (backing the index up one entry), any other jumps to
 * the far end; the entry there is cached and the change word set.
 */

/* skies: host order by words (model_data.c): retail halfwords sit at offset ^ 2. */

/*
 * keyframe_animation_advance: advances a value-duration keyframe animation by one frame.
 *
 * Game: the field's keyframed animations (a record's command-2 keyframes, as on the animated
 *   textures and route animations).
 * In: the animation state (value, count, entries, change word, index, delay, step).
 * Out: nothing.
 * Side effects: when the cached delay runs out, steps the index (wrapping), caches the entry's
 *   value and delay and sets the change word; a negative delay is an endpoint: -2 stops
 *   (backing up one entry), any other jumps to the far end.
 * Confirmed: keyframe animations stalled until the entries were read at offset ^ 2 (the delay
 *   had been read as the value); byte-order sweep, docs/lessons/byte-order-sweep.md, bug 2.
 */
void keyframe_animation_advance(AnimState *state)
{
    s16 delay;
    Entry *entries;

    entries = state->entries;
    if (entries == 0) {
        return;
    }

    state->delay--;
    if (state->delay > 0) {
        return;
    }

    state->index += state->step;
    if (state->index < 0) {
        state->index = state->count - 1;
        state->changed = 1;
    } else if (state->count <= state->index) {
        state->index = 0;
        state->changed = 1;
    }

    entries = &entries[state->index];
    state->value = entries->value;
    delay = entries->delay;
    state->delay = delay;
    if (delay >= 0) {
        return;
    }

    if (entries->delay == -2) {
        state->step = 0;
        if (state->index > 0) {
            state->index--;
        }
    } else if (state->step < 0) {
        state->index = state->count - 1;
    } else {
        state->index = 0;
    }

    entries = &state->entries[state->index];
    state->value = entries->value;
    state->delay = entries->delay;
    state->changed = 1;
}

/* --- 0x801DD8EC: start a keyframe animation --- */

/*
 * Departure from the decomp: the keyframes are a field record's command-2 payload (animated_texture_actor_setup, and
 * map_object_texture_setup), which lies in the parameter list that model_data.c puts in host
 * order by words, so each entry's retail halfwords value (+0x00) and duration
 * (+0x02) sit at offset ^ 2. The decomp read them in retail order and took the
 * duration as the value on the host. The state is the 0x14-byte block texture_slot_allocate_placeholder
 * allocates, in the host layout keyframe_animation_advance and the route animation units declare
 * (the table pointer at +0x08, so the step moves from retail +0x12 to host +0x1A);
 * the decomp stored the direction at its raw retail offset, inside the change word
 * on the host, so the step stayed 0 and the animation never advanced.
 * Port rule: preserve retail ABI and data assumptions (Endianness and
 * serialized data; pointer width and alignment; see docs/override-changes.md).
 *
 * With a table and a positive count, records the table, count and direction, clears
 * the change word, starts at entry 0 (or the last entry for a negative direction)
 * and caches that entry's value and duration; otherwise clears the value.
 */

/* skies: host order by words (model_data.c): retail halfwords sit at offset ^ 2. */

/* The host layout keyframe_animation_advance declares (retail +0x00..+0x12). */

/*
 * keyframe_animation_start: starts a value-duration keyframe animation.
 *
 * Game: the field's keyframed animations (command-2 keyframes of animated_texture_actor_setup and
 *   map_object_texture_setup).
 * In: the 0x14-byte state (texture_slot_allocate_placeholder's block); the keyframe table; count; direction.
 * Out: nothing.
 * Side effects: with a table and a positive count stores the table, count and step (host
 *   +0x1A), clears the change word, and caches entry 0's (or the last entry's, for a negative
 *   direction) value and duration; otherwise clears the value.
 * Confirmed: keyframe animations stalled: the duration was read as the value, and the step
 *   stored at the raw retail +0x12 landed in the change word, so it stayed 0; byte-order sweep,
 *   docs/lessons/byte-order-sweep.md, bug 2.
 */
void keyframe_animation_start(KeyframeStart *state, const KeyframeEntry *entries, s32 count, s32 direction)
{
    s32 index;

    if (entries != 0 && count > 0) {
        state->entries = entries;
        state->count = count;
        state->step = direction; /* skies: retail +0x12, the step keyframe_animation_advance reads */
        state->elapsed = 0;
        if (direction >= 0) {
            index = 0;
        } else {
            index = state->count - 1;
        }
        state->index = index;
        state->value = entries[state->index].value;
        state->duration = entries[state->index].duration;
    } else {
        state->value = 0;
    }
}
