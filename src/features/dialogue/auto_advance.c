/* --auto-dialogue: count only the ticks the completed page waits for the reader.
 * The window itself still chooses whether to scroll or close, and plays its sound. */
#include "auto_advance.h"

#include <string.h>

enum Speed { OFF, SLOW, NORMAL, FAST, FIXED };
static enum Speed speed;
static int paused, blocked, was_down;
static unsigned int elapsed, duration;

void skies_auto_dialogue_reset(void) {
    elapsed = duration = 0;
}

int skies_auto_dialogue_set(const char *value) {
    if (value == NULL || strcmp(value, "off") == 0) {
        speed = OFF;
    } else if (strcmp(value, "slow") == 0) {
        speed = SLOW;
    } else if (strcmp(value, "normal") == 0) {
        speed = NORMAL;
    } else if (strcmp(value, "fast") == 0) {
        speed = FAST;
    } else if (strcmp(value, "fixed") == 0) {
        speed = FIXED;
    } else {
        return 0;
    }
    skies_auto_dialogue_reset();
    paused = blocked = was_down = 0;
    return 1;
}

int skies_auto_dialogue_enabled(void) { return speed != OFF; }

void skies_auto_dialogue_input(int taken, int down) {
    blocked = taken;
    if (speed != OFF && !blocked && down && !was_down) {
        paused = !paused;
        skies_auto_dialogue_reset(); /* give the reader the whole delay on resuming */
    }
    was_down = down;
}

/* The game runs at 30 ticks per second. A character is a glyph, not a byte.
 * At normal speed allow one second plus one tick per character, up to five seconds. */
static unsigned int reading_ticks(unsigned int characters) {
    unsigned int normal = 30 + (characters < 120 ? characters : 120);
    switch (speed) {
    case SLOW: return (normal * 3 + 1) / 2;
    case FAST: return (normal * 2 + 2) / 3;
    case FIXED: return 90;
    default: return normal;
    }
}

int skies_auto_dialogue_wait(unsigned int flags, unsigned int characters) {
    /* Only the continue marker on a page break or close. Leave timed messages,
     * scripted pauses, no-skip text and empty control sequences to the game. */
    if (!(flags & 8) || !(flags & 0x280) || (flags & 0x1050) || !characters) {
        skies_auto_dialogue_reset();
        return 0;
    }
    if (speed != OFF && !blocked) {
        if (!duration) {
            duration = reading_ticks(characters);
        }
        if (!paused) {
            ++elapsed;
        }
    }
    return skies_pad_dialogue_confirm(duration && elapsed >= duration);
}

float skies_auto_dialogue_progress(void) {
    if (!duration || blocked) {
        return 0.0f;
    }
    return paused ? -1.0f : (float)(duration - elapsed) / (float)duration;
}
