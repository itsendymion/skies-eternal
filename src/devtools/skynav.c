/*
 * The ship's own sky test, asked about points it isn't at, for the autopilot's skymap
 * and skyto steps, and skyto's planner (docs/autopilot.md; how the sky blocks the ship: docs/game/world-map.md).
 *
 * Each frame the field ship's route update (field_ship_route_update) moves the ship, pushes it out of
 * walls (field_ship_push_axes, field_ship_settle_position, field_ship_push_out_volumes), then asks field_ship_may_hold whether the new
 * position is one the ship may hold. field_ship_may_hold looks for a sky surface above or below
 * (sky_surface_probe, through ground_floor_named_mesh on the two resources floor_mesh_id_pair names), refuses a
 * surface the ship's class can't pass (ship_class_barrier_test: surface types 1, 3, 5, 7 and 30 in
 * flags 0x8000, and on map 0x63 the altitude bounds lbl_80349E00 and lbl_80349E04,
 * each gated by a bit of the ship's bridge_ship_records entry), refuses a surface further away
 * than half the entry's limit, and refuses an overlap with a solid volume (flags 0x4800).
 * On a refusal the ship goes back to where it was that frame.
 *
 * This module moves the ship's position (actor +0x38) and its volume (the resource at
 * +0x1BC, whose +0x18 points to its position) to a point, runs the same test, and puts
 * both back. Calls run on the game thread, inside the game's pad read.
 */

#include "bridge.h"
#include "platform.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MODULE "skies::skynav"

typedef struct {
    float x, y, z;
} SkyVec;

typedef struct {
    unsigned char pad_00[0x24];
    unsigned short flags_24;
    unsigned char pad_26[0xA];
    unsigned short field_30;
    unsigned short pad_32;
} SkyCandidate; /* sky_surface_probe's collision candidate (0x34 bytes) */

typedef struct {
    float value_00;
    unsigned int flags_04;
    unsigned char pad_08[0x18];
} SkyClass; /* an bridge_ship_records entry: the ship class's reach and pass bits */

extern unsigned char *player_actor; /* the player actor: on the world map, the ship */
extern signed char script_byte_variables[];
extern SkyClass bridge_ship_records[];
extern unsigned char collision_match_context[0x24];
extern int field_ship_may_hold(void *object);
extern int sky_surface_probe(SkyVec *position, unsigned short *surface_flags, SkyCandidate *candidate);
extern void collision_list_update_world(void *resource);
extern void *skies_host_address(unsigned int guest); /* guest.h */
FILE *skies_open_session_file(const char *path);     /* trace.c */

typedef struct {
    int ok;               /* field_ship_may_hold's answer: the ship may hold this point */
    int surface;          /* sky_surface_probe found a surface */
    float surface_y;      /* the height sky_surface_probe snaps to */
    unsigned short flags; /* that surface's flags */
} SkyProbe;

static unsigned char *own_volume(float **position) {
    unsigned int guest;
    unsigned char *own;
    memcpy(&guest, player_actor + 0x1BC, sizeof(guest));
    own = guest != 0 ? skies_host_address(guest) : NULL;
    if (own == NULL) {
        return NULL;
    }
    memcpy(&guest, own + 0x18, sizeof(guest));
    *position = guest != 0 ? skies_host_address(guest) : NULL;
    return *position != NULL ? own : NULL;
}

static int sky_probe(float x, float y, float z, SkyProbe *out) {
    float *volume_position = NULL, saved_ship[3], saved_volume[3];
    unsigned char saved_context[0x24];
    unsigned char *own = own_volume(&volume_position);
    SkyVec where = {x, y, z};
    SkyCandidate candidate;
    unsigned short flags = 0;
    memcpy(saved_ship, player_actor + 0x38, sizeof(saved_ship));
    memcpy(saved_context, collision_match_context, sizeof(saved_context));
    if (own != NULL) {
        memcpy(saved_volume, volume_position, sizeof(saved_volume));
        volume_position[0] = x;
        volume_position[1] = y;
        volume_position[2] = z;
        collision_list_update_world(own);
    }
    memcpy(player_actor + 0x38, &where, sizeof(saved_ship));
    out->ok = field_ship_may_hold(player_actor) != 0;
    memset(&candidate, 0, sizeof(candidate));
    candidate.field_30 = 4;
    out->surface = sky_surface_probe(&where, &flags, &candidate) != 0;
    out->surface_y = where.y;
    out->flags = out->surface ? candidate.flags_24 : 0;
    memcpy(player_actor + 0x38, saved_ship, sizeof(saved_ship));
    if (own != NULL) {
        memcpy(volume_position, saved_volume, sizeof(saved_volume));
        collision_list_update_world(own);
    }
    memcpy(collision_match_context, saved_context, sizeof(saved_context));
    return out->ok;
}

int skies_sky_ok(float x, float y, float z) {
    SkyProbe probe;
    return player_actor != NULL && sky_probe(x, y, z, &probe);
}

/* Writes the test's answer over a square of points around the ship at height y (NAN: the
 * ship's own), as "x z ok surface surface_y flags" lines (tools/routes/skymap.py draws it). */
int skies_sky_dump(const char *path, float reach, float spacing, float y) {
    float position[3];
    int count = (int)ceilf(reach / spacing), i, j, ok = 0;
    signed char index;
    FILE *file;
    if (player_actor == NULL) {
        return 0;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    if (isnan(y)) {
        y = position[1];
    }
    file = skies_open_session_file(path);
    if (file == NULL) {
        return 0;
    }
    index = script_byte_variables[6];
    fprintf(file, "# skymap from %.2f %.2f %.2f at y %.2f, spacing %.2f; class %d: reach %.1f, flags %08x; bounds %.1f %.1f\n",
            position[0], position[1], position[2], y, spacing, index, bridge_ship_records[index].value_00 * 0.5f,
            bridge_ship_records[index].flags_04, -150.0f, 150.0f);
    fprintf(file, "# x z ok surface surface_y flags\n");
    for (j = -count; j <= count; j++) {
        for (i = -count; i <= count; i++) {
            SkyProbe probe;
            float x = position[0] + (float)i * spacing, z = position[2] + (float)j * spacing;
            sky_probe(x, y, z, &probe);
            ok += probe.ok;
            fprintf(file, "%.1f %.1f %d %d %.2f %04x\n", x, z, probe.ok, probe.surface, probe.surface_y, probe.flags);
        }
    }
    fclose(file);
    skies_log(SKIES_LOG_INFO, MODULE, "skymap: %d of %d points open at y %.1f around %.1f %.1f, written to %s", ok,
              (2 * count + 1) * (2 * count + 1), y, position[0], position[2], path);
    return 1;
}

/*
 * skyto's planner. A lattice of points `spacing` apart, starting at the ship, at one
 * altitude. A point is open when the test passes there and at four points CLEARANCE out
 * from it (the barrier walls are a few units thick, and the ship drifts while it turns);
 * a step between neighbours must pass every STEP_TEST units, so a diagonal can't slip
 * through a wall between two open points. Points are tested only when A* reaches them,
 * so open sky costs little. The path is then cut to the corners a straight flight can
 * cut with CLEARANCE to each side.
 */
#define CLEARANCE 10.0f
#define STEP_TEST 4.0f
#define SKY_MAX_NODES (1 << 18)

typedef struct {
    int ix, iz;
    signed char open; /* -1 not yet tested */
    float g, f;
    int parent;
    int heap;
} SkyNode;

static SkyNode *sky_nodes;
static int sky_node_count;
static int *sky_table, sky_table_size;
static int *sky_heap, sky_heap_count;
static float sky_ox, sky_oz, sky_y, sky_spacing;

static float sky_node_x(int n) { return sky_ox + (float)sky_nodes[n].ix * sky_spacing; }
static float sky_node_z(int n) { return sky_oz + (float)sky_nodes[n].iz * sky_spacing; }

static int sky_find(int ix, int iz) {
    unsigned int slot = ((unsigned int)ix * 73856093u ^ (unsigned int)iz * 19349663u) & (unsigned int)(sky_table_size - 1);
    while (sky_table[slot] >= 0) {
        SkyNode *n = &sky_nodes[sky_table[slot]];
        if (n->ix == ix && n->iz == iz) {
            return sky_table[slot];
        }
        slot = (slot + 1) & (unsigned int)(sky_table_size - 1);
    }
    if (sky_node_count == SKY_MAX_NODES) {
        return -1;
    }
    sky_nodes[sky_node_count].ix = ix;
    sky_nodes[sky_node_count].iz = iz;
    sky_nodes[sky_node_count].open = -1;
    sky_nodes[sky_node_count].g = INFINITY;
    sky_nodes[sky_node_count].parent = -1;
    sky_nodes[sky_node_count].heap = -1;
    sky_table[slot] = sky_node_count;
    return sky_node_count++;
}

static int clear_at(float x, float z) {
    static const float around[5][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int k;
    for (k = 0; k < 5; k++) {
        if (!skies_sky_ok(x + around[k][0] * CLEARANCE, sky_y, z + around[k][1] * CLEARANCE)) {
            return 0;
        }
    }
    return 1;
}

/* A straight flight from a to b, CLEARANCE wide when wide is set. */
static int sky_straight(float ax, float az, float bx, float bz, int wide) {
    float dx = bx - ax, dz = bz - az, length = sqrtf(dx * dx + dz * dz);
    int count = (int)ceilf(length / STEP_TEST), i, side;
    float nx = length > 0 ? -dz / length * CLEARANCE : 0, nz = length > 0 ? dx / length * CLEARANCE : 0;
    for (side = wide ? -1 : 0; side <= (wide ? 1 : 0); side++) {
        for (i = 1; i <= count; i++) {
            float t = (float)i / (float)count;
            if (!skies_sky_ok(ax + dx * t + nx * (float)side, sky_y, az + dz * t + nz * (float)side)) {
                return 0;
            }
        }
    }
    return 1;
}

static void sky_heap_swap(int a, int b) {
    int t = sky_heap[a];
    sky_heap[a] = sky_heap[b];
    sky_heap[b] = t;
    sky_nodes[sky_heap[a]].heap = a;
    sky_nodes[sky_heap[b]].heap = b;
}

static void sky_heap_up(int i) {
    while (i > 0 && sky_nodes[sky_heap[(i - 1) / 2]].f > sky_nodes[sky_heap[i]].f) {
        sky_heap_swap(i, (i - 1) / 2);
        i = (i - 1) / 2;
    }
}

static void sky_heap_push(int n) {
    if (sky_nodes[n].heap < 0) {
        sky_nodes[n].heap = sky_heap_count;
        sky_heap[sky_heap_count++] = n;
    }
    sky_heap_up(sky_nodes[n].heap);
}

static int sky_heap_pop(void) {
    int top = sky_heap[0], i = 0;
    sky_heap_swap(0, --sky_heap_count);
    sky_nodes[top].heap = -1;
    for (;;) {
        int l = 2 * i + 1, r = l + 1, best = i;
        if (l < sky_heap_count && sky_nodes[sky_heap[l]].f < sky_nodes[sky_heap[best]].f) best = l;
        if (r < sky_heap_count && sky_nodes[sky_heap[r]].f < sky_nodes[sky_heap[best]].f) best = r;
        if (best == i) break;
        sky_heap_swap(i, best);
        i = best;
    }
    return top;
}

static int sky_alloc(void) {
    int i;
    if (sky_nodes == NULL) {
        sky_table_size = SKY_MAX_NODES * 2;
        sky_nodes = malloc(sizeof(*sky_nodes) * SKY_MAX_NODES);
        sky_table = malloc(sizeof(*sky_table) * (size_t)sky_table_size);
        sky_heap = malloc(sizeof(*sky_heap) * SKY_MAX_NODES);
        if (sky_nodes == NULL || sky_table == NULL || sky_heap == NULL) {
            return 0;
        }
    }
    for (i = 0; i < sky_table_size; i++) {
        sky_table[i] = -1;
    }
    sky_node_count = 0;
    sky_heap_count = 0;
    return 1;
}

/* Plans a flight at altitude y (NAN: the ship's) from the ship to within radius of
 * tx, tz. Writes the corners, the last the target itself, as x, z pairs; returns how
 * many, or 0 when there is no path. */
int skies_sky_plan(float tx, float tz, float radius, float y, float spacing, float *points, int max_points) {
    static const int moves[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    float position[3];
    int start, goal = -1, count, i, n, *chain;
    clock_t began = clock();
    if (player_actor == NULL || !sky_alloc()) {
        return 0;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    sky_ox = position[0];
    sky_oz = position[2];
    sky_y = isnan(y) ? position[1] : y;
    sky_spacing = spacing;
    start = sky_find(0, 0);
    sky_nodes[start].open = 1; /* where the ship is, whatever its clearance */
    sky_nodes[start].g = 0;
    sky_nodes[start].f = hypotf(tx - sky_ox, tz - sky_oz);
    sky_heap_push(start);
    while (sky_heap_count > 0) {
        int current = sky_heap_pop(), k;
        float cx = sky_node_x(current), cz = sky_node_z(current);
        if (hypotf(tx - cx, tz - cz) <= fmaxf(radius, spacing)) {
            goal = current;
            break;
        }
        for (k = 0; k < 8; k++) {
            int next = sky_find(sky_nodes[current].ix + moves[k][0], sky_nodes[current].iz + moves[k][1]);
            float nx, nz, g;
            if (next < 0) {
                break;
            }
            nx = sky_node_x(next);
            nz = sky_node_z(next);
            g = sky_nodes[current].g + spacing * (k < 4 ? 1.0f : 1.41421356f);
            if (g >= sky_nodes[next].g) {
                continue;
            }
            if (sky_nodes[next].open < 0) {
                sky_nodes[next].open = (signed char)clear_at(nx, nz);
            }
            if (!sky_nodes[next].open || !sky_straight(cx, cz, nx, nz, 0)) {
                continue;
            }
            sky_nodes[next].g = g;
            sky_nodes[next].f = g + hypotf(tx - nx, tz - nz);
            sky_nodes[next].parent = current;
            sky_heap_push(next);
        }
        if (sky_node_count >= SKY_MAX_NODES) {
            break;
        }
    }
    if (goal < 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "skyto %.1f %.1f at y %.1f: no path from %.1f %.1f (%d points tested)", tx, tz,
                  sky_y, sky_ox, sky_oz, sky_node_count);
        return 0;
    }
    /* the chain from the start, then cut to corners */
    for (count = 0, n = goal; n >= 0; n = sky_nodes[n].parent) {
        count++;
    }
    chain = malloc(sizeof(*chain) * (size_t)count);
    if (chain == NULL) {
        return 0;
    }
    for (i = count - 1, n = goal; n >= 0; n = sky_nodes[n].parent) {
        chain[i--] = n;
    }
    {
        int at = 0, out = 0;
        float ax = position[0], az = position[2];
        while (at < count - 1 && out < max_points - 1) {
            int far = at + 1;
            for (i = count - 1; i > at + 1; i--) {
                if (sky_straight(ax, az, sky_node_x(chain[i]), sky_node_z(chain[i]), 1)) {
                    far = i;
                    break;
                }
            }
            ax = sky_node_x(chain[far]);
            az = sky_node_z(chain[far]);
            points[2 * out] = ax;
            points[2 * out + 1] = az;
            out++;
            at = far;
        }
        points[2 * out] = tx;
        points[2 * out + 1] = tz;
        out++;
        free(chain);
        skies_log(SKIES_LOG_INFO, MODULE,
                  "skyto %.1f %.1f at y %.1f: %d corners, %.0f units, %d points tested in %.2f s", tx, tz, sky_y,
                  out, sky_nodes[goal].g, sky_node_count, (double)(clock() - began) / CLOCKS_PER_SEC);
        for (i = 0; i < out; i++) {
            skies_log(SKIES_LOG_INFO, MODULE, "  corner %d: %.1f %.1f", i, points[2 * i], points[2 * i + 1]);
        }
        return out;
    }
}
