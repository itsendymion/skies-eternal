/*
 * --replay-places <posN.txt>: keeps a recorded session (--replay-pad) on its own path in a
 * build that takes another number of frames over something the player only waits through.
 *
 * A replay puts each press at the frame it was recorded at, so a battle that lasts 168
 * frames longer than it did puts every later press 168 frames early. The recording's
 * --trace-pos file says where the player stood and when. This reads the replay's pad not at
 * the game's frame but at the recording's: the two differ by `shift`, and each time the
 * player is put somewhere the shift is checked against the recording.
 *
 *   following  the game makes each recorded place at its frame plus the shift. A place that
 *              comes a few frames early or late moves the shift by as much.
 *   lost       a place was not made in time, or is not the recorded one. The recorded pad
 *              stops. The presses are then the ones the game waits for: A on a page, the
 *              first answer to a choice, and in a battle the attack (run it with
 *              --easy-battles). As soon as the player has been put in places the recording
 *              has further on, in the same order and as many frames apart, the recorded pad
 *              goes on from there with the new shift.
 *   walking    lost on foot with free control (townspeople wander by the random numbers, and a
 *   back       battle that went differently leaves others, so the player bumps into someone
 *              the recording did not): the autopilot's steering walks to the next recorded
 *              place where the player stood still, and the recorded pad goes on from there.
 *   loose      after that the player is only near the recorded places (within LOOSE units):
 *              another walk back when further, and back to exact at the first place that is
 *              the recording's own (the next door or scene puts him on it).
 *
 * Every change is logged ("follow: ..."). A run that stays lost for LOST_LIMIT frames ends
 * with status 3, and one that reaches the recording's end ends with status 0. A run under
 * --fast repeats exactly, so --record-pad on it gives a pad that needs none of this.
 * Port only; the game's code is not touched. One write to the game's memory, when lost in a
 * ship battle: the command ring is held on Attack.
 */
#include "bridge.h"
#include "platform.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::follow"
#define NEAR 4              /* frames early or late that only move the shift */
#define WINDOW 30000        /* how far on in the recording a lost game looks, in frames */
#define LOST_LIMIT 40000
#define LOOSE 10.0f         /* units off the recorded place before walking back again */
#define SPOT 1.0f           /* how close the walk back comes to its target */
#define SEEN 4              /* the last places the game made, for the order test */

typedef struct {
    unsigned int frame;
    float at[3];
    int heading;
} Place;

extern int main_mode;             /* 3 title, 6 field, 7 battle */
extern short dialog_window_state; /* 4 a page, 6 a choice */
extern unsigned char party_route[];
extern unsigned char ship_battle_menu[];

static Place *places;
static size_t place_count, place_next;
static Place seen[SEEN];          /* newest first */
static int seen_count;
static int shift;                 /* the game's frame less the recording's */
static int lost;
static unsigned int lost_at;
static int after_battle;
static int loose;
static int walking;               /* walking back to places[target] */
static size_t target;
static float best;
static unsigned int best_at, free_since;
static int tries;
static size_t tried;              /* the place the last walk back started from */

int skies_pilot_free_control(void); /* pilot.c */
float skies_autopilot_steer(float angle);
void skies_autopilot_stick(PADStatus *pad, float stick);
static unsigned int pulse_start;
static unsigned int pulses;

int skies_follow_open(const char *path) {
    FILE *in = fopen(path, "r");
    char line[256];
    size_t capacity = 0;
    if (in == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--replay-places: cannot read %s", path);
        return 0;
    }
    while (fgets(line, sizeof(line), in) != NULL) {
        Place place;
        if (sscanf(line, "%u %f %f %f %d", &place.frame, &place.at[0], &place.at[1], &place.at[2], &place.heading) != 5) {
            continue;
        }
        if (place_count == capacity) {
            capacity = capacity ? capacity * 2 : 4096;
            places = realloc(places, capacity * sizeof(*places));
        }
        places[place_count++] = place;
    }
    fclose(in);
    skies_log(SKIES_LOG_INFO, MODULE, "follow: %zu places from %s", place_count, path);
    return place_count != 0;
}

static int same_place(const Place *a, const Place *b) {
    int i;
    for (i = 0; i < 3; i++) {
        /* a map load writes FLT_MAX; the file has one decimal */
        if (!(fabsf(a->at[i] - b->at[i]) <= 0.051f) && !(fabsf(a->at[i]) > 1e30f && fabsf(b->at[i]) > 1e30f)) {
            return 0;
        }
    }
    return a->heading == b->heading;
}

static int in_ship_battle(void) {
    int word;
    memcpy(&word, party_route + 4, sizeof(word));
    return word >= 500;
}

static void set_lost(unsigned int frame, const char *why) {
    if (place_next >= place_count) {
        place_next = place_count - 1;
    }
    lost = 1;
    walking = 0;
    free_since = 0;
    lost_at = frame;
    skies_log(SKIES_LOG_INFO, MODULE, "follow: frame %u (recorded %d): lost, %s; next is %u (%.1f %.1f %.1f %d), the player at: %.1f %.1f %.1f %d%s", frame,
              (int)frame - shift, why, places[place_next].frame, places[place_next].at[0], places[place_next].at[1],
              places[place_next].at[2], places[place_next].heading, seen[0].at[0], seen[0].at[1], seen[0].at[2], seen[0].heading,
              main_mode == 7 ? ", in a battle" : in_ship_battle() ? ", in a ship battle" : "");
}

/* The recorded place the newest one seen is, when that is sure: the two or more last ones seen
 * are the recording's in a row, as many frames apart; or every place in the window that is the
 * same comes within 100 frames of the first (session 23 was put on the world map twice in 38
 * frames) and no battle is on. place_count when there is none. */
static size_t find(void) {
    unsigned int until = places[place_next].frame + WINDOW;
    size_t i, only = place_count;
    int same = 0, spread = 0;
    for (i = place_next; i < place_count && places[i].frame <= until; i++) {
        int k, moved = 0;
        if (!same_place(&places[i], &seen[0])) {
            continue;
        }
        if (same++ == 0) {
            only = i;
        }
        spread = places[i].frame - places[only].frame > 100;
        for (k = 1; k < seen_count && (size_t)k <= i; k++) {
            if (!same_place(&places[i - k], &seen[k]) || places[i].frame - places[i - k].frame != seen[0].frame - seen[k].frame) {
                break;
            }
            moved = k;
        }
        if (moved >= 2) {
            return i;
        }
    }
    return same != 0 && !spread && main_mode != 7 && !in_ship_battle() ? only : place_count;
}

static float off_by(const Place *a, const float *at) {
    float x = a->at[0] - at[0], y = (a->at[1] - at[1]) * 0.5f, z = a->at[2] - at[2];
    return sqrtf(x * x + y * y + z * z);
}

/* Whether the recording puts the player elsewhere at i + 1: a door, a scene, a battle. */
static int jumps_after(size_t i) { return i + 1 >= place_count || off_by(&places[i + 1], places[i].at) > 40.0f; }

/* Where to walk back to from the recorded place `from`: the next one the player stood still
 * at, not past a jump. Close before a jump, the walk starts over from 45 frames earlier, so that the
 * press or the step that made the jump is played again. */
static size_t way_back(size_t from) {
    size_t i = from, k;
    for (k = from; k < place_count && k < from + 12; k++) {
        if (jumps_after(k)) {
            unsigned int before = places[k].frame - 45 - 15 * (unsigned int)(tries % 4);
            while (k > 0 && places[k].frame > before && !jumps_after(k - 1)) {
                k--;
            }
            return k;
        }
    }
    while (i < from + 90 && !jumps_after(i) && places[i + 1].frame - places[i].frame < 10) {
        i++;
    }
    return i;
}

static void walk_back(PADStatus *pad, unsigned int frame) {
    const float *at = seen[0].at;
    float distance;
    if (!walking) {
        size_t from = place_next > 0 ? place_next - 1 : 0;
        tries = from <= tried + 60 ? tries + 1 : 0;
        tried = from;
        target = way_back(from);
        if (off_by(&places[target], at) > 250.0f) {
            return; /* not a bump: wait to be put on the path */
        }
        walking = 1;
        best = INFINITY;
        skies_log(SKIES_LOG_INFO, MODULE, "follow: frame %u: walks from %.1f %.1f %.1f back to recorded %u (%.1f %.1f %.1f), %.1f away, try %d",
                  frame, at[0], at[1], at[2], places[target].frame, places[target].at[0], places[target].at[1], places[target].at[2],
                  off_by(&places[target], at), tries);
    }
    distance = off_by(&places[target], at);
    if (distance < best - 1.0f) {
        best = distance;
        best_at = frame;
    }
    if (distance <= SPOT || (frame - best_at > 20 && distance <= 4.0f)) {
        shift = (int)frame + 1 - (int)places[target].frame;
        place_next = target + 1;
        skies_log(SKIES_LOG_INFO, MODULE, "follow: frame %u: back near recorded %u, %.1f off, shift now %d", frame, places[target].frame, distance, shift);
        walking = lost = 0;
        loose = 1;
        return;
    }
    if (frame - best_at > 60) {
        size_t next = way_back(target + 1 < place_count ? target + 1 : target);
        skies_log(SKIES_LOG_INFO, MODULE, "follow: frame %u: no closer than %.1f; on to recorded %u", frame, best, places[next].frame);
        target = next;
        best = INFINITY;
        best_at = frame;
    }
    skies_autopilot_stick(pad, skies_autopilot_steer(atan2f(places[target].at[2] - at[2], places[target].at[0] - at[0])));
}

/* skies_trace_pos_frame's place, each time it changes (trace.c). */
void skies_follow_place(unsigned int frame, const float *at, int heading) {
    Place now = {.frame = frame, .at = {at[0], at[1], at[2]}, .heading = heading};
    size_t found;
    if (place_next >= place_count) {
        return;
    }
    memmove(seen + 1, seen, sizeof(seen) - sizeof(seen[0]));
    seen[0] = now;
    if (seen_count < SEEN) {
        seen_count++;
    }
    if (!lost && loose) {
        /* The place the recording has by now; on the first that is its own, exact again. */
        while (place_next < place_count && (int)places[place_next].frame <= (int)frame - shift) {
            place_next++;
        }
        if (place_next > 0 && same_place(&places[place_next - 1], &now) && jumps_after(place_next - 2 < place_count ? place_next - 2 : 0)) {
            skies_log(SKIES_LOG_INFO, MODULE, "follow: frame %u: exactly on the path again", frame);
            loose = 0;
            return;
        }
        if (place_next > 0 && off_by(&places[place_next - 1], at) <= LOOSE) {
            return;
        }
        set_lost(frame, "too far off");
    }
    if (!lost) {
        int off = (int)frame - shift - (int)places[place_next].frame;
        if (same_place(&places[place_next], &now) && off >= -NEAR && off <= NEAR) {
            if (off != 0) {
                shift += off;
                skies_log(SKIES_LOG_INFO, MODULE, "follow: frame %u: shift %+d, now %d", frame, off, shift);
            }
            place_next++;
            return;
        }
        if (skies_events_on_ship() && off >= -NEAR && off <= NEAR && off_by(&places[place_next], at) <= LOOSE) {
            /* A ship a few units off its recorded place (a save made by a script, not by the
             * recording) flies the same strokes parallel to it: loose until a place is exact. */
            skies_log(SKIES_LOG_INFO, MODULE, "follow: frame %u: the ship is %.1f off recorded %u; loose", frame,
                      off_by(&places[place_next], at), places[place_next].frame);
            loose = 1;
            place_next++;
            return;
        }
        set_lost(frame, "another place");
    }
    found = find();
    if (found < place_count) {
        shift = (int)frame - (int)places[found].frame;
        skies_log(SKIES_LOG_INFO, MODULE, "follow: frame %u: found again after %u frames at recorded %u (%zu places left out), shift now %d",
                  frame, frame - lost_at, places[found].frame, found - place_next, shift);
        place_next = found + 1;
        lost = loose = walking = 0;
        after_battle = 0;
    }
}

#define AFTER_BATTLE 1200 /* frames after a battle in which its results may still want presses */
static unsigned int battle_seen_at; /* the last frame in a battle */

/* For the pad read: the recorded frame whose pad to play; -1 when lost, with the presses in *pad. */
int skies_follow_pad(PADStatus *pad, unsigned int frame) {
    unsigned char *window;
    unsigned int every = 20, step;
    unsigned short buttons = PAD_BUTTON_A;
    if (place_count == 0) {
        return (int)frame;
    }
    if (main_mode == 7 || in_ship_battle()) {
        battle_seen_at = frame;
    }
    if (!lost && loose && place_next > 0 && place_next < place_count) {
        while (place_next < place_count && (int)places[place_next].frame <= (int)frame - shift) {
            place_next++;
        }
        if (off_by(&places[place_next - 1], seen[0].at) > LOOSE) {
            set_lost(frame, "left behind");
        }
    }
    if (!lost && !loose && place_next < place_count && (int)frame - shift > (int)places[place_next].frame + NEAR) {
        set_lost(frame, "a place not made");
    }
    if (!lost) {
        return (int)frame - shift > 0 ? (int)frame - shift : 0;
    }
    if (frame - lost_at > LOST_LIMIT) {
        skies_log(SKIES_LOG_ERROR, MODULE, "follow: frame %u: lost for good since %u", frame, lost_at);
        skies_exit(3);
    }
    memset(pad, 0, sizeof(*pad));
    pad->err = PAD_ERR_NONE;
    /* A battle's results pages come after main_mode leaves 7 (session 20's Pyri fight
     * was lost on them, with nothing pressed): they count as the battle's for a while. */
    if (main_mode == 7 || in_ship_battle() || (battle_seen_at != 0 && frame - battle_seen_at < AFTER_BATTLE)) {
        after_battle = 1;
    }
    if (dialog_window_state == 4 || dialog_window_state == 6 || skies_events_waits_press()) {
        every = 12;
        window = skies_events_window();
        if (dialog_window_state == 6 && window != NULL) {
            short delay;
            memcpy(&delay, window + 0x22, sizeof(delay));
            if (delay > 0) {
                return -1;
            }
        }
    } else if (in_ship_battle()) {
        /* A, Down k times, A: a different cannon for each cell */
        ship_battle_menu[3] = 3;
        step = pulses % 10;
        buttons = step == 0 || step == 2 || step == 5 || step == 9 ? PAD_BUTTON_A : PAD_BUTTON_DOWN;
    } else if (skies_pilot_free_control() && !skies_events_on_ship()) {
        after_battle = 0;
        if (free_since == 0) {
            free_since = frame;
        }
        if (frame - free_since > 20) { /* a scene's own control comes and goes */
            walk_back(pad, frame);
        }
        return -1;
    } else if (!after_battle) {
        free_since = 0;
        walking = 0;
        return -1;
    }
    if (frame - pulse_start >= every) {
        pulse_start = frame;
        pulses++;
    }
    if (frame - pulse_start < 4) {
        pad->button = buttons;
    }
    return -1;
}

/* Whether the replay has played out at the recorded frame `last`. */
int skies_follow_ends(void) { return place_count != 0; }
