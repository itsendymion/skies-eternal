/*
 * --route <file>: the pilot. Plays a route of goals (docs/routes.md) by reading the
 * game's state every frame, so a run is not tied to the frames a session was played at:
 * dialogue, scenes, loads and battles are reflexes the pilot handles by itself, and the
 * route holds only what the player decided (where to walk, what to talk to, which exit
 * to take, which answer to give). tools/routes/extract.py writes a route from a
 * recorded session.
 *
 * Three layers, each frame (skies_pilot_pad, from the pad read):
 *
 *   sensing    the main mode, the no-control flag, the scheduler's limit, the dialog
 *              window's state, the battle phase, the player's position and action
 *              state, and the script entries the player started (events.c)
 *   reflexes   a battle: A every 20 frames (the party attacks; run with --easy-battles),
 *              and a game over (phase 8) fails the run; a choice: the route's next
 *              `choose`; a page waiting for the confirm button, or the game waiting for
 *              it outside the dialog (the discovery card): A; after a battle, until
 *              control comes back: A every 20 frames (the results); anything else
 *              without free control (a scene, a fade, a load): nothing
 *   goals      the route's lines, one at a time, only while the player has free control
 *
 * The goals (one a line, '#' starts a comment):
 *
 *   pad FILE              the session's --record-pad file, for clip
 *   clip A B              play the pad file's frames A to B from now, reflexes off
 *   map N L               wait until the route is number N with letter L (- for none)
 *   walk X Z [R]          walk within R (default 8) of X, Z
 *   interact ID X Z H     walk to X, Z, face heading H, press A while walking in; done
 *                         when the player starts entry ID
 *   exit ID X Z H         walk to X, Z, then on the way H faces, until entry ID starts, the
 *                         map changes or the player warps inside it (flown when the player
 *                         is the ship)
 *   reach X Z H           walk to X, Z, then on the way H faces, until the game takes
 *                         control (a trigger with no entry); if nothing happens in 60
 *                         frames there, done anyway
 *   climb SX SY H         face H and press A while walking in, unless already climbing;
 *                         then hold the stick at SX, SY until the player is back on the
 *                         ground
 *   choose N              the answer (0 the first) to the next choice; the choice
 *                         reflex takes it, so it never waits
 *   sail X Z [Y]          fly the ship to X, Z (radius 40), at altitude Y
 *   land ID X Z Y H       fly to X, Z at altitude Y, turn to heading H and press A until
 *                         entry ID starts or the map changes
 *   stop [shipbattle]     the route is done (with shipbattle, once a ship battle starts:
 *                         the route word 500 or more); the run ends with status 0
 *
 * A goal that gets no closer for STUCK_FRAMES frames of free control tries again by a
 * fixed ladder: a walk plans its way on the game's collision (navigate.c), an interact
 * or an exit first backs off a step and comes again; a walk point that still cannot be
 * reached is skipped when the next goal is a walk too (logged), and anything else fails.
 * A failure logs the frame, the goal, the line and the position, captures the next frame
 * (into --capture-dir) and ends the run with status 3. Nothing is skipped silently.
 *
 * --route-log <file> (default route-log.txt) gets a line per goal: "frame index line
 * kind result x z digest", the digest being the story state's (events.c), so two runs
 * compare goal by goal. The frame and position are the goal's end; the digest is taken
 * once control has been free for DIGEST_SETTLE frames in a row since then (the count
 * starts again whenever control is taken), or as the player starts the next script entry
 * (before it runs), or as the run ends. The game sets an entry's flags a frame after it
 * starts and toggles 0x43f, 0x740 and 0x742 for about 38 frames after a battle hands
 * control back: taken at once, or after free frames a battle interrupted, or after the
 * next entry had begun, the same goal's digest differed between runs with and without
 * random battles. The pilot does not wait for it.
 */

#include "bridge.h"
#include "platform.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::pilot"
#define PI_F 3.14159265f
#define STUCK_FRAMES 90      /* free frames with no progress before the next rung of the ladder */
#define HELD_LIMIT 40000     /* frames with no free control before the run is called stuck */
#define MAP_LIMIT 12000      /* frames a map line waits */
#define WALK_RADIUS 8.0f
#define SPOT_RADIUS 3.0f     /* interact, exit, reach, land: how close to the recorded spot */
#define PUSH_FRAMES 120      /* exit, reach: how long to walk on past the spot */
#define REACH_SETTLE 60      /* reach: free frames at the spot with nothing happening */
#define DIGEST_SETTLE 45     /* the log's digest: free frames in a row after the goal's end */
#define LOOKAHEAD 8          /* walk: later walk points to rejoin at */
#define NAV_MAX 8192
#define NAV_AHEAD 5.0f
#define CIRCLE_FRAMES 600    /* sail: the most a circle to the altitude takes */
#define CHOICE_GRACE 60      /* choose: free frames with no choice before it is unused */

typedef enum {
    GOAL_PAD, GOAL_CLIP, GOAL_MAP, GOAL_WALK, GOAL_INTERACT, GOAL_EXIT, GOAL_REACH, GOAL_CLIMB,
    GOAL_CHOOSE, GOAL_SAIL, GOAL_LAND, GOAL_STOP
} GoalKind;

static const char *const kind_names[] = {"pad", "clip", "map", "walk", "interact", "exit", "reach",
                                         "climb", "choose", "sail", "land", "stop"};

typedef struct {
    GoalKind kind;
    unsigned int line;
    unsigned int id;     /* interact, exit, land: the entry; map: the route number; clip: A */
    unsigned int until;  /* clip: B; map: the letter; stop: 1 for shipbattle */
    float x, z, y, radius;
    float heading;       /* a world angle, NAN when none */
    int stick_x, stick_y; /* climb */
    int answer;          /* choose */
    int used;            /* choose: taken by the reflex (or passed) */
} Goal;

typedef struct {
    unsigned int frame;
    PADStatus pad;
} PadLine;

extern int main_mode;            /* main mode: 3 title, 6 field, 7 battle */
extern int player_control_locked;            /* 1 while the player has no free control */
extern int task_index_limit;            /* the scheduler's limit: 0x7FFFFFFF when free */
extern unsigned char *player_actor; /* the player actor */
extern short dialog_window_state;          /* the dialog window's state: 4 a page, 6 a choice */
extern int current_battle_phase;            /* the battle phase: 8 the game over */
extern unsigned char party_route[]; /* the route: number +0, word +4, letter +8 */

float skies_autopilot_steer(float target);
void skies_autopilot_stick(PADStatus *pad, float stick);
float skies_autopilot_facing(void);
float skies_autopilot_turn(void);
int skies_autopilot_fly(PADStatus *pad, unsigned int frame, float tx, float tz, float radius, float y);
void skies_autopilot_leg(unsigned int frame);
int skies_nav_plan(float tx, float tz, float radius, float spacing, float *points, int max_points);

static Goal *goals;
static size_t goal_count, goal_next;
static int active;
static FILE *log_file;
static PadLine *pad_lines;
static size_t pad_count;

/* The goal in hand. */
static unsigned int goal_start;       /* the frame it began */
static unsigned int free_frames;      /* free frames since it began */
static unsigned int best_free;        /* free_frames at the last progress */
static float best_distance;
static int phase;                     /* where in the goal: see each goal */
static int tries;                     /* interact, land: A presses; the ladder's rung */
static unsigned int phase_free;       /* free_frames when the phase began */
static unsigned int entries_at_start; /* events.c's count of entries started, at the start */
static unsigned int jumps_at_start;   /* and of warps inside a route */
static int number_at_start, letter_at_start;
static int control_taken;             /* reach: the game took control since the goal began */
static int was_free;
static int climbing_seen;
static size_t clip_at;
static float back_x, back_z;          /* the step back the ladder walks to */
static int altitude_watch;            /* sail, land: at the point, watching the altitude */
static float altitude_error;          /* its error at the last progress */
static unsigned int altitude_free;    /* free_frames then */
static float path[2 * NAV_MAX];
static int path_count = -1, path_at;
static unsigned int skips_in_a_row;

/* The reflexes. */
static unsigned int held_frames;      /* frames in a row without free control */
static int after_battle;              /* left a battle, control not back yet */
static unsigned int pulse_frame;      /* a reflex's button pulse: started at, and which */
static u16 pulse_buttons;
static int failed;
static unsigned int exit_at;
static Goal *answering;               /* the choose the choice on screen takes */

static float world_angle(unsigned int heading) {
    return PI_F / 2.0f - (float)(heading & 0xFFFF) * (2.0f * PI_F / 65536.0f);
}

static float wrap(float angle) {
    while (angle > PI_F) {
        angle -= 2.0f * PI_F;
    }
    while (angle < -PI_F) {
        angle += 2.0f * PI_F;
    }
    return angle;
}

static int load_pad(const char *path) {
    FILE *file = fopen(path, "r");
    char line[256];
    size_t capacity = 0;
    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--route: cannot read the pad file %s", path);
        return 0;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        unsigned int frame, button;
        int v[8];
        PadLine entry;
        if (sscanf(line, "%u %x %d %d %d %d %d %d %d %d", &frame, &button, &v[0], &v[1], &v[2], &v[3], &v[4],
                   &v[5], &v[6], &v[7]) != 10) {
            continue;
        }
        memset(&entry, 0, sizeof(entry));
        entry.frame = frame;
        entry.pad.button = (u16)button;
        entry.pad.stickX = (s8)v[0];
        entry.pad.stickY = (s8)v[1];
        entry.pad.substickX = (s8)v[2];
        entry.pad.substickY = (s8)v[3];
        entry.pad.triggerLeft = (u8)v[4];
        entry.pad.triggerRight = (u8)v[5];
        entry.pad.analogA = (u8)v[6];
        entry.pad.analogB = (u8)v[7];
        entry.pad.err = PAD_ERR_NONE;
        if (pad_count == capacity) {
            capacity = capacity ? capacity * 2 : 4096;
            pad_lines = realloc(pad_lines, capacity * sizeof(*pad_lines));
        }
        pad_lines[pad_count++] = entry;
    }
    fclose(file);
    return 1;
}

int skies_pilot_open(const char *path, const char *log_path) {
    FILE *file = fopen(path, "r");
    char line[512];
    unsigned int number = 0;
    size_t capacity = 0;
    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--route: cannot read %s", path);
        return 0;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        char command[16], text[256];
        float a, b, c, d;
        unsigned int n, m;
        int fields;
        Goal goal;
        char *hash = strchr(line, '#');
        number++;
        if (hash != NULL) {
            *hash = '\0';
        }
        if (sscanf(line, "%15s", command) != 1) {
            continue;
        }
        memset(&goal, 0, sizeof(goal));
        goal.line = number;
        goal.heading = NAN;
        goal.y = NAN;
        goal.radius = WALK_RADIUS;
        if (strcmp(command, "pad") == 0 && sscanf(line, "%*s %255s", text) == 1) {
            if (!load_pad(text)) {
                fclose(file);
                return 0;
            }
            continue;
        } else if (strcmp(command, "clip") == 0 && sscanf(line, "%*s %u %u", &n, &m) == 2 && m >= n) {
            goal.kind = GOAL_CLIP;
            goal.id = n;
            goal.until = m;
        } else if (strcmp(command, "map") == 0 && sscanf(line, "%*s %u %255s", &n, text) == 2) {
            goal.kind = GOAL_MAP;
            goal.id = n;
            goal.until = text[0] == '-' ? 0 : (unsigned char)text[0];
        } else if (strcmp(command, "walk") == 0 && (fields = sscanf(line, "%*s %f %f %f", &a, &b, &c)) >= 2) {
            goal.kind = GOAL_WALK;
            goal.x = a;
            goal.z = b;
            goal.radius = fields == 3 ? c : WALK_RADIUS;
        } else if ((strcmp(command, "interact") == 0 || strcmp(command, "exit") == 0) &&
                   sscanf(line, "%*s %u %f %f %u", &n, &a, &b, &m) == 4) {
            goal.kind = command[0] == 'i' ? GOAL_INTERACT : GOAL_EXIT;
            goal.id = n;
            goal.x = a;
            goal.z = b;
            goal.heading = world_angle(m);
            goal.radius = SPOT_RADIUS;
        } else if (strcmp(command, "reach") == 0 && sscanf(line, "%*s %f %f %u", &a, &b, &m) == 3) {
            goal.kind = GOAL_REACH;
            goal.x = a;
            goal.z = b;
            goal.heading = world_angle(m);
            goal.radius = SPOT_RADIUS;
        } else if (strcmp(command, "climb") == 0 && sscanf(line, "%*s %f %f %u", &a, &b, &m) == 3) {
            goal.kind = GOAL_CLIMB;
            goal.stick_x = (int)a;
            goal.stick_y = (int)b;
            goal.heading = world_angle(m);
        } else if (strcmp(command, "choose") == 0 && sscanf(line, "%*s %u", &n) == 1) {
            goal.kind = GOAL_CHOOSE;
            goal.answer = (int)n;
        } else if (strcmp(command, "sail") == 0 && (fields = sscanf(line, "%*s %f %f %f", &a, &b, &c)) >= 2) {
            goal.kind = GOAL_SAIL;
            goal.x = a;
            goal.z = b;
            goal.y = fields == 3 ? c : NAN;
            goal.radius = 40.0f;
        } else if (strcmp(command, "land") == 0 && sscanf(line, "%*s %u %f %f %f %f", &n, &a, &b, &c, &d) == 5) {
            goal.kind = GOAL_LAND;
            goal.id = n;
            goal.x = a;
            goal.z = b;
            goal.y = c;
            goal.heading = world_angle((unsigned int)d);
            goal.radius = 20.0f;
        } else if (strcmp(command, "stop") == 0) {
            goal.kind = GOAL_STOP;
            goal.until = strstr(line, "shipbattle") != NULL;
        } else {
            skies_log(SKIES_LOG_ERROR, MODULE, "--route: %s line %u: cannot read \"%s\"", path, number, command);
            fclose(file);
            return 0;
        }
        if (goal_count == capacity) {
            capacity = capacity ? capacity * 2 : 256;
            goals = realloc(goals, capacity * sizeof(*goals));
        }
        goals[goal_count++] = goal;
    }
    fclose(file);
    if (log_path == NULL) {
        log_path = "route-log.txt";
    }
    log_file = fopen(log_path, "w");
    if (log_file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--route-log: cannot write %s", log_path);
        return 0;
    }
    fprintf(log_file, "# frame index line kind result x z digest (--route %s)\n", path);
    fflush(log_file);
    active = goal_count != 0;
    skies_log(SKIES_LOG_INFO, MODULE, "--route: %zu goals from %s, %zu pad lines", goal_count, path, pad_count);
    return 1;
}

/* --- sensing --- */

static int route_number(void) {
    int number;
    memcpy(&number, party_route, sizeof(number));
    return number;
}

static int route_word(void) {
    int word;
    memcpy(&word, party_route + 4, sizeof(word));
    return word;
}

static int route_letter(void) {
    return (signed char)party_route[8];
}

static int player_xz(float *x, float *z) {
    float position[3];
    if (player_actor == NULL) {
        return 0;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    if (fabsf(position[0]) > 1e6f || fabsf(position[2]) > 1e6f) {
        return 0;
    }
    *x = position[0];
    *z = position[2];
    return 1;
}

static int action_class(void) {
    unsigned short state;
    if (player_actor == NULL) {
        return -1;
    }
    memcpy(&state, player_actor + 0x170, sizeof(state));
    return state >= 5 && state <= 9 ? 1 : state >= 10 && state <= 14 ? 2 : state >= 15 && state <= 20 ? 3 : 0;
}

static int window_state(void) {
    return dialog_window_state;
}

static int window_waits(void) {
    unsigned short flags;
    unsigned char *block = skies_events_window();
    if (dialog_window_state != 4 || block == NULL) {
        return 0;
    }
    memcpy(&flags, block, sizeof(flags));
    return (flags & 0x50) == 0; /* not timed, not a pause */
}

static int has_free_control(void) {
    int window = window_state();
    float x, z;
    return main_mode == 6 && player_control_locked == 0 && task_index_limit == 0x7FFFFFFF && !(window >= 2 && window < 8) &&
           player_xz(&x, &z);
}

int skies_pilot_free_control(void) { return has_free_control(); } /* for follow.c */

/* --- the log --- */

/* Log lines waiting for their digest: the goal's end, and the free-frame count then. */
typedef struct {
    unsigned int frame, free_mark;
    size_t index;
    const char *result;
    float x, z;
    int have;
} PendingLine;

static PendingLine *pending;
static size_t pending_count, pending_capacity;
static unsigned int free_total; /* frames with free control since the run began */

/* The free frames a waiting line has counted start again: control was taken. */
static void restart_settle(void) {
    size_t i;
    for (i = 0; i < pending_count; i++) {
        pending[i].free_mark = free_total;
    }
}

/* Writes the waiting lines with the digest as it is now: those DIGEST_SETTLE free frames
 * old, or all of them when `all` (the run is ending, or an entry starts). */
static void flush_log(int all) {
    size_t done = 0;
    unsigned int digest = skies_events_story_digest();
    while (done < pending_count && (all || free_total - pending[done].free_mark >= DIGEST_SETTLE)) {
        const PendingLine *line = &pending[done++];
        const Goal *goal = &goals[line->index];
        if (log_file == NULL) {
            continue;
        }
        if (line->have) {
            fprintf(log_file, "%u %zu %u %s %s %.1f %.1f %08x\n", line->frame, line->index, goal->line,
                    kind_names[goal->kind], line->result, line->x, line->z, digest);
        } else {
            fprintf(log_file, "%u %zu %u %s %s - - %08x\n", line->frame, line->index, goal->line,
                    kind_names[goal->kind], line->result, digest);
        }
    }
    if (done != 0) {
        memmove(pending, pending + done, (pending_count - done) * sizeof(*pending));
        pending_count -= done;
        if (log_file != NULL) {
            fflush(log_file);
        }
    }
}

void skies_pilot_entry_starts(void) {
    if (pending_count != 0) {
        flush_log(1);
    }
}

static void log_goal(unsigned int frame, size_t index, const char *result) {
    PendingLine line;
    line.frame = frame;
    line.free_mark = free_total;
    line.index = index;
    line.result = result;
    line.x = line.z = 0;
    line.have = player_xz(&line.x, &line.z);
    if (pending_count == pending_capacity) {
        pending_capacity = pending_capacity ? pending_capacity * 2 : 64;
        pending = realloc(pending, pending_capacity * sizeof(*pending));
    }
    pending[pending_count++] = line;
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u %s %s at %.1f %.1f", frame, goals[index].line,
              kind_names[goals[index].kind], result, line.x, line.z);
}

static void begin_goal(unsigned int frame) {
    goal_start = frame;
    free_frames = best_free = phase_free = 0;
    best_distance = INFINITY;
    phase = 0;
    tries = 0;
    entries_at_start = skies_events_entries(NULL, NULL);
    jumps_at_start = skies_events_jumps();
    number_at_start = route_number();
    letter_at_start = route_letter();
    control_taken = 0;
    climbing_seen = 0;
    altitude_watch = 0;
    clip_at = 0;
    path_count = -1;
    skies_autopilot_leg(frame);
}

static void finish_goal(unsigned int frame, const char *result) {
    log_goal(frame, goal_next, result);
    goal_next++;
    begin_goal(frame);
    if (goal_next == goal_count) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the route is done", frame);
        flush_log(1);
        active = 0;
    }
}

static void fail(unsigned int frame, const char *why) {
    float x = 0, z = 0;
    player_xz(&x, &z);
    skies_log(SKIES_LOG_ERROR, MODULE, "frame %u: FAILED at line %u (%s): %s; at %.1f %.1f, map %d %c", frame,
              goals[goal_next].line, kind_names[goals[goal_next].kind], why, x, z, route_number(),
              route_letter() > ' ' ? route_letter() : '-');
    log_goal(frame, goal_next, "FAILED");
    flush_log(1);
    if (log_file != NULL) {
        fprintf(log_file, "# failed: %s\n", why);
        fflush(log_file);
    }
    skies_capture_request(frame + 1);
    failed = 1;
    exit_at = frame + 10;
}

/* --- the reflexes' presses --- */

/* A press of `buttons` for 3 frames, then 3 released, once `every` frames have passed
 * since the last: the game takes the confirm button on its press, not while held. */
static void pulse(PADStatus *pad, unsigned int frame, u16 buttons, unsigned int every) {
    if (pulse_buttons != buttons || frame - pulse_frame >= every) {
        pulse_frame = frame;
        pulse_buttons = buttons;
    }
    if (frame - pulse_frame < 3) {
        pad->button |= buttons;
    }
}

/* The next choose the choice reflex answers: the first not yet used. */
static Goal *pending_choice(void) {
    size_t i;
    for (i = 0; i < goal_count && i <= goal_next + 3; i++) {
        if (goals[i].kind == GOAL_CHOOSE && !goals[i].used) {
            return &goals[i];
        }
    }
    return NULL;
}

/* A choice on screen: DOWN until the cursor rests on the answer, then A. The choose it
 * takes is used once the window leaves the choice (skies_pilot_pad). */
static void choice_reflex(PADStatus *pad, unsigned int frame) {
    short cursor, count, delay;
    int answer;
    unsigned char *block = skies_events_window();
    if (block == NULL) {
        return;
    }
    if (answering == NULL) {
        answering = pending_choice();
        if (answering == NULL) {
            static Goal none;
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: a choice with no choose line ahead; answering 0", frame);
            none.kind = GOAL_CHOOSE;
            answering = &none;
        } else {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u answers %d", frame, answering->line,
                      answering->answer);
        }
    }
    answer = answering->answer;
    memcpy(&cursor, block + 0x1C, sizeof(cursor));
    memcpy(&count, block + 0x20, sizeof(count));
    memcpy(&delay, block + 0x22, sizeof(delay));
    if (delay > 0) {
        return;
    }
    if (answer >= count) {
        answer = count - 1;
    }
    if (cursor != answer) {
        pulse(pad, frame, PAD_BUTTON_DOWN, 8);
        return;
    }
    pulse(pad, frame, PAD_BUTTON_A, 8);
}

/* --- walking --- */

static float distance_to(float tx, float tz) {
    float x, z;
    if (!player_xz(&x, &z)) {
        return INFINITY;
    }
    return sqrtf((tx - x) * (tx - x) + (tz - z) * (tz - z));
}

static void steer_to(PADStatus *pad, float tx, float tz) {
    float x, z;
    if (!player_xz(&x, &z)) {
        return;
    }
    skies_autopilot_stick(pad, skies_autopilot_steer(atan2f(tz - z, tx - x)));
}

static void steer_along(PADStatus *pad, float angle) {
    skies_autopilot_stick(pad, skies_autopilot_steer(angle));
}

/* Progress towards a target: 1 if the player got 2 units closer since the last time, so
 * the ladder's clock starts again. */
static void note_progress(float distance) {
    if (distance < best_distance - 2.0f) {
        best_distance = distance;
        best_free = free_frames;
    }
}

static int stuck(void) {
    return free_frames - best_free > STUCK_FRAMES;
}

/* Walks to tx, tz: straight, or along a path planned on the collision once straight got
 * stuck. Returns 1 once within radius, -1 when the plan also got stuck, else 0. */
static int walk_to(PADStatus *pad, unsigned int frame, float tx, float tz, float radius) {
    float x, z, distance = distance_to(tx, tz);
    if (distance <= radius) {
        return 1;
    }
    if (!player_xz(&x, &z)) {
        return 0;
    }
    note_progress(distance);
    if (path_count < 0 && stuck()) {
        path_count = skies_nav_plan(tx, tz, radius, 2.0f, path, NAV_MAX);
        path_at = 0;
        best_distance = INFINITY;
        best_free = free_frames;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u no closer from %.1f %.1f; planned %d points", frame,
                  goals[goal_next].line, x, z, path_count);
        if (path_count <= 0) {
            return -1;
        }
    } else if (path_count >= 0 && stuck()) {
        return -1;
    }
    if (path_count > 0) {
        int k, nearest = path_at;
        float best = INFINITY;
        for (k = path_at; k < path_count && k < path_at + 12; k++) {
            float px = path[2 * k] - x, pz = path[2 * k + 1] - z, d = px * px + pz * pz;
            if (d < best) {
                best = d;
                nearest = k;
            }
        }
        path_at = nearest;
        for (k = path_at; k < path_count - 1; k++) {
            float px = path[2 * k] - x, pz = path[2 * k + 1] - z;
            if (px * px + pz * pz >= NAV_AHEAD * NAV_AHEAD) {
                break;
            }
        }
        if (k < path_count - 1) {
            steer_to(pad, path[2 * k], path[2 * k + 1]);
            return 0;
        }
    }
    steer_to(pad, tx, tz);
    return 0;
}

/* Moves to tx, tz as the player moves: flown when the player is the ship (a sky dungeon's
 * exit, a step back), else walked. As walk_to: 1 there, -1 stuck, else 0. */
static int move_to(PADStatus *pad, unsigned int frame, float tx, float tz, float radius) {
    if (skies_events_on_ship()) {
        return skies_autopilot_fly(pad, frame, tx, tz, radius < 20.0f ? 20.0f : radius, NAN);
    }
    return walk_to(pad, frame, tx, tz, radius);
}

/* Goes on the way `angle` faces: the ship turns with the stick's x and flies on with its y
 * once it points that way (autopilot.c, fly_toward); on foot, the stick that way. */
static void go_along(PADStatus *pad, float angle) {
    if (skies_events_on_ship()) {
        float error = wrap(angle - skies_autopilot_facing());
        float amount = fminf(1.0f, fabsf(error) / 0.5f);
        pad->stickX = (s8)lrintf(127.0f * amount * (error > 0 ? 1.0f : -1.0f));
        pad->stickY = fabsf(error) < 0.3f ? 127 : 0;
        return;
    }
    steer_along(pad, angle);
}

/* Turns the player on the spot to a world angle with one-frame taps of the stick.
 * Returns 1 once facing it. */
static int face(PADStatus *pad, unsigned int frame, float angle) {
    float turn = skies_autopilot_turn();
    float error = wrap(angle - skies_autopilot_facing());
    if (fabsf(error) < 0.15f || isnan(turn)) {
        return 1;
    }
    if (frame % 4 == 0) {
        float stick = wrap(turn - angle);
        pad->stickX = (s8)lrintf(127.0f * cosf(stick));
        pad->stickY = (s8)lrintf(127.0f * sinf(stick));
    }
    return 0;
}

static int entry_started(unsigned int id) {
    unsigned int number;
    unsigned int count = skies_events_entries(&number, NULL);
    return count != entries_at_start && number == id;
}

static int map_changed(void) {
    return route_number() != number_at_start || route_letter() != letter_at_start;
}

/* --- the goals --- */

/* How far the ship is off a sail point's altitude (0 when the point has none). */
static float altitude_off(const Goal *goal) {
    float position[3];
    if (isnan(goal->y) || player_actor == NULL) {
        return 0.0f;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    return fabsf(position[1] - goal->y);
}

/* Flies a tight circle with R (up) or L (down) held, towards a sail point's altitude. */
static void climb_circle(PADStatus *pad, const Goal *goal) {
    float position[3];
    memcpy(position, player_actor + 0x38, sizeof(position));
    pad->stickX = 127;
    pad->stickY = 127;
    if (position[1] < goal->y) {
        pad->button |= PAD_TRIGGER_R;
        pad->triggerRight = 0xFF;
    } else {
        pad->button |= PAD_TRIGGER_L;
        pad->triggerLeft = 0xFF;
    }
}

/* A sail or land point reached in x and z whose altitude has made no progress for 30 free
 * frames: the Dark Rift's ship changes altitude only while it flies on, so hovering at the
 * point with L or R held never gets there. 1 when so (logged). */
static int altitude_stalled(const Goal *goal, unsigned int frame) {
    float position[3], error;
    if (isnan(goal->y) || distance_to(goal->x, goal->z) > goal->radius) {
        altitude_watch = 0;
        return 0;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    error = fabsf(position[1] - goal->y);
    if (error < 4.0f) {
        return 0; /* fly_toward will call it there */
    }
    if (!altitude_watch || error < altitude_error - 0.5f) {
        altitude_watch = 1;
        altitude_error = error;
        altitude_free = free_frames;
        return 0;
    }
    if (free_frames - altitude_free <= 30) {
        return 0;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: at the point, altitude %.1f for %.1f", frame, goal->line,
              position[1], goal->y);
    altitude_watch = 0;
    return 1;
}

/* A walk: rejoin at a later walk point already reached (a battle or the game carried the
 * player there); 1 when done. */
static int walk_rejoin(unsigned int frame) {
    size_t ahead;
    float x, z;
    if (!player_xz(&x, &z)) {
        return 0;
    }
    for (ahead = goal_next + 1; ahead < goal_count && ahead <= goal_next + LOOKAHEAD && goals[ahead].kind == GOAL_WALK;
         ahead++) {
        float dx = goals[ahead].x - x, dz = goals[ahead].z - z;
        if (sqrtf(dx * dx + dz * dz) <= goals[ahead].radius) {
            while (goal_next < ahead) {
                log_goal(frame, goal_next, "passed");
                goal_next++;
            }
            begin_goal(frame);
            return 1;
        }
    }
    return 0;
}

/* Done-tests that hold even without free control (an entry starts as control goes). */
static int goal_done_anytime(Goal *goal, unsigned int frame) {
    switch (goal->kind) {
    case GOAL_INTERACT:
        return entry_started(goal->id);
    case GOAL_EXIT:
        /* a warp to another part of the same map ends an exit too */
        return entry_started(goal->id) || map_changed() || skies_events_jumps() != jumps_at_start;
    case GOAL_LAND:
        return entry_started(goal->id) || map_changed();
    case GOAL_REACH:
        return control_taken;
    case GOAL_CLIMB:
        return climbing_seen && action_class() == 0;
    case GOAL_MAP:
        return route_number() == (int)goal->id && (goal->until == 0 || route_letter() == (int)goal->until);
    case GOAL_STOP:
        return !goal->until || route_word() >= 500;
    default:
        (void)frame;
        return 0;
    }
}

/* One frame of the goal in hand with free control. Returns 0 to go on, 1 when done, -1
 * to fail (with *why set). */
static int run_goal(Goal *goal, PADStatus *pad, unsigned int frame, const char **why) {
    switch (goal->kind) {
    case GOAL_WALK: {
        int result;
        if (walk_rejoin(frame)) {
            return 0;
        }
        result = walk_to(pad, frame, goal->x, goal->z, goal->radius);
        if (result == -1) {
            if (goal_next + 1 < goal_count && goals[goal_next + 1].kind == GOAL_WALK && skips_in_a_row < 2) {
                skips_in_a_row++;
                log_goal(frame, goal_next, "skipped");
                goal_next++;
                begin_goal(frame);
                return 0;
            }
            *why = "the walk point cannot be reached, even by a planned path";
            return -1;
        }
        if (result == 1) {
            skips_in_a_row = 0;
        }
        return result;
    }
    case GOAL_INTERACT:
    case GOAL_EXIT:
    case GOAL_REACH: {
        /* phase 0: to the spot; 1: face and press A (interact) or walk on (exit, reach);
         * 2: back off a step, then 0 again */
        if (phase == 0) {
            int result = move_to(pad, frame, goal->x, goal->z, goal->radius);
            if (result == 1) {
                phase = 1;
                phase_free = free_frames;
                skies_autopilot_leg(frame);
                return 0;
            }
            if (result == -1) {
                *why = "the spot cannot be reached";
                return -1;
            }
            return 0;
        }
        if (phase == 1) {
            unsigned int in_phase = free_frames - phase_free;
            if (goal->kind == GOAL_INTERACT) {
                if (in_phase < 30 && !face(pad, frame, goal->heading)) {
                    return 0;
                }
                if (in_phase % 16 < 4) {
                    float turn = skies_autopilot_turn();
                    pad->button = PAD_BUTTON_A;
                    if (!isnan(turn)) {
                        float stick = wrap(turn - skies_autopilot_facing());
                        pad->stickX = (s8)lrintf(64.0f * cosf(stick));
                        pad->stickY = (s8)lrintf(64.0f * sinf(stick));
                    }
                }
                if (in_phase < 16 * 4) {
                    return 0;
                }
            } else {
                if (in_phase < PUSH_FRAMES) {
                    go_along(pad, goal->heading);
                    return 0;
                }
                if (goal->kind == GOAL_REACH && !control_taken) {
                    if (in_phase < PUSH_FRAMES + REACH_SETTLE) {
                        return 0;
                    }
                    skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u: nothing took control at the spot", frame,
                              goal->line);
                    return 1;
                }
            }
            /* Nothing started: back off a step and come again, twice. */
            if (++tries > 2) {
                *why = goal->kind == GOAL_INTERACT ? "A at the spot started nothing" : "walking on started nothing";
                return -1;
            }
            back_x = goal->x - 12.0f * cosf(isnan(goal->heading) ? 0.0f : goal->heading);
            back_z = goal->z - 12.0f * sinf(isnan(goal->heading) ? 0.0f : goal->heading);
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: nothing started; backing off to %.1f %.1f", frame,
                      goal->line, back_x, back_z);
            phase = 2;
            phase_free = free_frames;
            best_distance = INFINITY;
            best_free = free_frames;
            path_count = -1;
            return 0;
        }
        /* phase 2 */
        if (move_to(pad, frame, back_x, back_z, 4.0f) != 0 || free_frames - phase_free > 150) {
            phase = 0;
            best_distance = INFINITY;
            best_free = free_frames;
            path_count = -1;
        }
        return 0;
    }
    case GOAL_CLIMB: {
        int klass = action_class();
        if (klass > 0) {
            climbing_seen = 1;
        }
        if (!climbing_seen) {
            unsigned int in_phase = free_frames - phase_free;
            float turn = skies_autopilot_turn();
            if (in_phase < 30 && !face(pad, frame, goal->heading)) {
                return 0;
            }
            if (in_phase % 16 < 4) {
                pad->button = PAD_BUTTON_A;
                if (!isnan(turn)) {
                    float stick = wrap(turn - skies_autopilot_facing());
                    pad->stickX = (s8)lrintf(64.0f * cosf(stick));
                    pad->stickY = (s8)lrintf(64.0f * sinf(stick));
                }
            }
            if (in_phase > 16 * 6) {
                *why = "A while walking in did not get on";
                return -1;
            }
            return 0;
        }
        pad->stickX = (s8)goal->stick_x;
        pad->stickY = (s8)goal->stick_y;
        if (free_frames - phase_free > 3000) {
            *why = "still climbing after 3000 frames";
            return -1;
        }
        return 0;
    }
    case GOAL_SAIL: {
        float error = altitude_off(goal);
        /* phase 1: circling to the altitude (climb_circle) */
        if (phase == 1) {
            if (error < 4.0f || free_frames - phase_free > CIRCLE_FRAMES) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: circled to %.1f off the altitude", frame,
                          goal->line, error);
                phase = 2;
                best_distance = INFINITY;
                best_free = free_frames;
                skies_autopilot_leg(frame);
            } else {
                climb_circle(pad, goal);
                return 0;
            }
        }
        note_progress(distance_to(goal->x, goal->z));
        /* Far off the altitude and there in x and z, or blocked short of the point (a rock
         * the session flew over): the Rift's ship changes altitude only while it flies,
         * so circle up or down to it first, once. */
        if (phase == 0 && error >= 8.0f &&
            (altitude_stalled(goal, frame) || free_frames - best_free > STUCK_FRAMES)) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: %.1f off the altitude; circling", frame,
                      goal->line, error);
            phase = 1;
            phase_free = free_frames;
            climb_circle(pad, goal);
            return 0;
        }
        if (altitude_stalled(goal, frame)) {
            return 1;
        }
        switch (skies_autopilot_fly(pad, frame, goal->x, goal->z, goal->radius, goal->y)) {
        case 1:
            return 1;
        case -1:
            *why = "the ship got no closer in 1800 frames";
            return -1;
        default:
            return 0;
        }
    }
    case GOAL_LAND:
        if (phase == 0) {
            int result = altitude_stalled(goal, frame) ? 1 : skies_autopilot_fly(pad, frame, goal->x, goal->z, goal->radius, goal->y);
            if (result == -1) {
                *why = "the ship got no closer in 1800 frames";
                return -1;
            }
            if (result == 1) {
                phase = 1;
                phase_free = free_frames;
            }
            return 0;
        } else {
            unsigned int in_phase = free_frames - phase_free;
            float error = wrap(goal->heading - skies_autopilot_facing());
            if (fabsf(error) > 0.1f && in_phase < 300) {
                /* stick right turns the ship's world angle up (autopilot.c, fly_toward) */
                float amount = fminf(1.0f, fabsf(error) / 0.5f);
                pad->stickX = (s8)lrintf(127.0f * amount * (error > 0 ? 1.0f : -1.0f));
                return 0;
            }
            if (in_phase % 20 < 4) {
                pad->button = PAD_BUTTON_A;
            }
            /* and creep on the way H faces, every other try: some of what the session
             * "landed" at with A is a volume the ship flies into (the Rift's way out,
             * entry 6001), which A in place never starts */
            if (tries % 2 == 1 && fabsf(error) < 0.3f) {
                pad->stickY = 48;
            }
            if (in_phase > 300 + 20 * 10) {
                /* Nothing started: come again closer, at half the radius down to 5, three
                 * times (the Rift's deck boss answers A only within about 10 units). */
                if (++tries > 3) {
                    *why = "A at the island started nothing";
                    return -1;
                }
                goal->radius = fmaxf(5.0f, goal->radius * 0.5f);
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: nothing started; coming within %.0f", frame,
                          goal->line, goal->radius);
                phase = 0;
                skies_autopilot_leg(frame);
            }
            return 0;
        }
    case GOAL_CHOOSE:
        /* An entry's script can leave a frame or two of free control before its dialog
         * takes it, so a choose waits a moment before calling itself unused. */
        if (!goal->used && free_frames < CHOICE_GRACE) {
            return 0;
        }
        if (!goal->used) {
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u: no choice came", frame, goal->line);
            goal->used = 1;
            log_goal(frame, goal_next, "unused");
            goal_next++;
            begin_goal(frame);
            return 0;
        }
        return 1;
    case GOAL_MAP:
        if (frame - goal_start > MAP_LIMIT) {
            *why = "the map never came";
            return -1;
        }
        return 0;
    case GOAL_STOP:
    default:
        return 0;
    }
}

int skies_pilot_pad(PADStatus *pad) {
    unsigned int frame = skies_vi_frames();
    Goal *goal;
    int free_now;
    if (failed) {
        if (frame >= exit_at) {
            skies_exit(3);
        }
        return 0;
    }
    if (!active) {
        if (exit_at != 0 && frame >= exit_at) {
            skies_exit(0);
        }
        return 0;
    }
    memset(pad, 0, sizeof(*pad));
    pad->err = PAD_ERR_NONE;
    goal = &goals[goal_next];

    /* A clip plays the session's own input, with the reflexes off. */
    if (goal->kind == GOAL_CLIP) {
        unsigned int at = goal->id + (frame - goal_start);
        while (clip_at + 1 < pad_count && pad_lines[clip_at + 1].frame <= at) {
            clip_at++;
        }
        if (pad_count != 0 && pad_lines[clip_at].frame <= at) {
            *pad = pad_lines[clip_at].pad;
        }
        if (at >= goal->until) {
            finish_goal(frame, "done");
        }
        return 1;
    }
    if (goal->kind == GOAL_PAD) {
        finish_goal(frame, "done");
        return 1;
    }

    free_now = has_free_control();
    /* Back from a battle or a long scene: the ship's progress clock (autopilot.c's
     * fly_toward counts frames, not free ones) starts again, or a random battle in the
     * Rift fails the sail it interrupted at once. */
    if (free_now && !was_free && (after_battle || held_frames > 300)) {
        skies_autopilot_leg(frame);
    }
    if (was_free && !free_now && goal->kind == GOAL_REACH &&
        (phase >= 1 || distance_to(goal->x, goal->z) < 30.0f)) {
        control_taken = 1; /* at the trigger, not anywhere on the way */
    }
    was_free = free_now;
    if (free_now) {
        free_total++;
    } else {
        restart_settle();
    }
    flush_log(0);
    if (answering != NULL && window_state() != 6) {
        answering->used = 1;
        answering = NULL;
    }
    if (action_class() > 0 && goal->kind == GOAL_CLIMB) {
        climbing_seen = 1;
    }

    /* Done-tests that hold in any state. */
    while (active && goal_done_anytime(goal, frame)) {
        if (goal->kind == GOAL_STOP) {
            log_goal(frame, goal_next, "done");
            flush_log(1);
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the route is done (story digest %08x)", frame,
                      skies_events_story_digest());
            active = 0;
            exit_at = frame + 30;
            return 0;
        }
        finish_goal(frame, "done");
        if (!active) {
            exit_at = frame + 30;
            return 0;
        }
        goal = &goals[goal_next];
    }

    /* The reflexes. */
    if (main_mode == 7) {
        after_battle = 1;
        held_frames = 0;
        if (current_battle_phase == 8) {
            fail(frame, "a game over");
            return 1;
        }
        if (window_state() == 6) {
            choice_reflex(pad, frame);
        } else {
            pulse(pad, frame, PAD_BUTTON_A, 20);
        }
        return 1;
    }
    if (window_state() == 6) {
        choice_reflex(pad, frame);
        return 1;
    }
    if (window_waits()) {
        pulse(pad, frame, PAD_BUTTON_A, 8);
        return 1;
    }
    if (!free_now && skies_events_waits_press()) {
        pulse(pad, frame, PAD_BUTTON_A, 8); /* the discovery card */
        held_frames = 0;
        return 1;
    }
    if (!free_now) {
        if (after_battle) {
            pulse(pad, frame, PAD_BUTTON_A, 20); /* the results */
        }
        if (++held_frames > HELD_LIMIT) {
            fail(frame, "no free control for 40000 frames");
        }
        if (goal->kind == GOAL_MAP && frame - goal_start > MAP_LIMIT) {
            fail(frame, "the map never came");
        }
        return 1;
    }
    after_battle = 0;
    held_frames = 0;
    free_frames++;

    {
        const char *why = "?";
        int result = run_goal(goal, pad, frame, &why);
        if (result == 1) {
            finish_goal(frame, "done");
            if (!active) {
                exit_at = frame + 30;
            }
        } else if (result == -1) {
            fail(frame, why);
        }
    }
    return 1;
}
