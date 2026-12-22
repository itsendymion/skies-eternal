/*
 * Pathfinding on the game's own collision, for the autopilot's walkto and navmap steps
 * (docs/autopilot.md; how the game's collision works: docs/game/field-collision.md).
 *
 * A field's floors and walls are its collision meshes. The player stands wherever the
 * floor query finds a floor under its centre and its two footprint points (4 units to
 * each side, 6.8 ahead), within a step (3 units) of where it stood, on a face that isn't
 * a wall (flags 0x4800). floor_probe_sample_points(3, ...) is that test, the one the player's own
 * movement runs every frame (through player_floor_test_dispatch). This module asks it about a lattice of
 * points rather than guessing walls from where sessions walked:
 *
 * - The lattice starts at the player's position. A node is a place the player could
 *   stand, at the floor height the game snaps it to, keyed by column, row and a 12-unit
 *   height band, so a boardwalk and the road under it are different nodes.
 * - A step between neighbours is tested at every half-spacing with the centre alone
 *   (floor_probe_sample_points(1, ...)), and the node it reaches must fit the whole footprint facing
 *   some way: a narrow bridge only fits it facing along the bridge, which the lattice's
 *   eight directions rarely are. A step where the footprint doesn't fit facing the way it
 *   goes costs four times as much, so paths keep to the middle of walkways.
 * - A node must also be clear of the solid object volumes (people, railings, crates)
 *   that field_player_volume_push pushes the player out of after the floor test (solid_at).
 * - A* over the lattice gives the path. It is cut to the corners a straight walk can
 *   cut with 1.5 units to spare on each side and that end on the path's own level, then
 *   a point is put back every spacing along each straight, for the autopilot to steer
 *   at a point a little ahead of the player.
 *
 * The collision state starts as a copy of the player's (its +0x1B8 points to it) and is
 * carried from node to node, as the player's own is from frame to frame: the floor
 * query tries the mesh the player stands on, then that mesh's neighbours (ground_floor_pool_position).
 * Asked about every mesh at once, it returns the first that has a floor, which on
 * Pirate Isle's bridge is the ground 55 units below.
 *
 * Calls run on the game thread (the autopilot runs inside the game's pad read). The
 * footprint test writes floor_encounter_zone (the floor's encounter zone) and the samples at
 * floor_probe_accepted_samples when it accepts a point, and the volume test writes the match context
 * collision_match_context and moves the player's own volume: all are put back after each call.
 */

#include "bridge.h"
#include "platform.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MODULE "skies::navigate"
#define PI_F 3.14159265f
#define BAND 12.0f          /* height band of a node key: floors further apart are levels */
#define MAX_NODES (1 << 18) /* a plan gives up past this many nodes */

typedef struct {
    float x, y, z;
    unsigned char pad_0C[4];
    int angle_10;
} NavPosition; /* floor_probe_sample_points's Position: the point and the facing the footprint turns by */

typedef struct {
    unsigned char bytes[0x34];
} NavCollision; /* an actor's collision state (its +0x1B8 points to it) */

extern unsigned char *player_actor; /* the player actor */
extern unsigned short floor_encounter_zone;
extern unsigned char floor_probe_accepted_samples[];
extern float player_floor_probe_offsets[];
extern int player_footprint_points; /* the player's two footprint points (player_variant_footprint) */
extern int floor_probe_sample_points(int mode, NavPosition *position, float *offsets, NavCollision *collision);
extern int ground_floor_position(float *position, NavCollision *collision);
extern void *skies_host_address(unsigned int guest); /* guest.h */
FILE *skies_open_session_file(const char *path); /* trace.c */

static NavCollision base_collision;

/* Object volumes (people, railings, crates): the player's own volume (actor +0x1BC) is
 * moved to the point and tested against each solid one (flags 0x4800) in the volume list,
 * as field_player_volume_push does before pushing the player out. Only the overlap test runs, not the
 * volumes' callbacks (a trigger's callback would fire), and the volume and the match
 * context it writes are put back. */
extern void *collision_volume_list; /* the volume list's head */
extern unsigned char collision_match_context[0x24];
extern void collision_list_update_world(void *resource);
extern int collision_lists_touch(void *left, void *right);

static int solid_at(float x, float y, float z) {
    unsigned int guest;
    unsigned char *own, *candidate;
    float *position, saved[3];
    unsigned char saved_context[0x24];
    int hit = 0;
    memcpy(&guest, player_actor + 0x1BC, sizeof(guest));
    own = guest != 0 ? skies_host_address(guest) : NULL;
    if (own == NULL) {
        return 0;
    }
    memcpy(&guest, own + 0x18, sizeof(guest));
    position = guest != 0 ? skies_host_address(guest) : NULL;
    if (position == NULL) {
        return 0;
    }
    memcpy(saved, position, sizeof(saved));
    memcpy(saved_context, collision_match_context, sizeof(saved_context));
    position[0] = x;
    position[1] = y;
    position[2] = z;
    collision_list_update_world(own);
    for (candidate = collision_volume_list; candidate != NULL && !hit;) {
        short status;
        unsigned short flags;
        memcpy(&status, candidate + 0x14, sizeof(status));
        memcpy(&flags, candidate + 0x10, sizeof(flags));
        if (candidate != own && status >= 0 && (flags & 0x4800) == 0x4800 && collision_lists_touch(own, candidate) == 1) {
            hit = 1;
        }
        memcpy(&guest, candidate + 0x30, sizeof(guest));
        candidate = guest != 0 ? skies_host_address(guest) : NULL;
    }
    memcpy(position, saved, sizeof(saved));
    collision_list_update_world(own);
    memcpy(collision_match_context, saved_context, sizeof(saved_context));
    return hit;
}

/* Heading for a step along dx, dz: heading 0 faces +z and grows clockwise (65536 to a
 * turn), as the actor's +0x48 holds it. */
static int heading_for(float dx, float dz) {
    float world = atan2f(dz, dx);
    return (int)lrintf((PI_F / 2.0f - world) * (65536.0f / (2.0f * PI_F))) & 0xFFFF;
}

/* Can the player stand at x, z coming from height y, facing along dx, dz, with the
 * collision state `where` (the mesh it stands on)? With feet, its two footprint points
 * must find floor too; without, only its centre. On yes, *out_y is the floor height the
 * game snaps it to and `where` the mesh found there. */
static int trace_stand; /* skies_nav_line: log each test */

static int stand(float x, float y, float z, float dx, float dz, int feet, float *out_y, unsigned char where[8]) {
    NavPosition position;
    NavCollision collision = base_collision;
    unsigned short saved_flags = floor_encounter_zone;
    unsigned char saved_samples[0x24];
    int result;
    memset(&position, 0, sizeof(position));
    position.x = x;
    position.y = y;
    position.z = z;
    position.angle_10 = heading_for(dx, dz);
    memcpy(collision.bytes + 0x28, where, 8);
    memcpy(saved_samples, floor_probe_accepted_samples, sizeof(saved_samples));
    result = floor_probe_sample_points(feet ? 3 : 1, &position, player_floor_probe_offsets, &collision);
    floor_encounter_zone = saved_flags;
    memcpy(floor_probe_accepted_samples, saved_samples, sizeof(saved_samples));
    if (trace_stand) {
        unsigned short flags;
        memcpy(&flags, collision.bytes + 0x24, sizeof(flags));
        skies_log(SKIES_LOG_INFO, MODULE, "  stand %.2f %.2f from %.2f heading %d: result %d, y %.2f, flags %04x, mesh %02x",
                  x, z, y, position.angle_10, result, position.y, flags, collision.bytes[0x2A]);
    }
    if (result != 0) {
        return 0;
    }
    *out_y = position.y;
    memcpy(where, collision.bytes + 0x28, 8);
    return 1;
}

/* A straight walk from a to b, tested every `every` units. */
static int straight(float ax, float ay, float az, float bx, float bz, float every, int feet, float *out_y,
                    unsigned char where[8]) {
    float dx = bx - ax, dz = bz - az;
    float length = sqrtf(dx * dx + dz * dz);
    int count = (int)ceilf(length / every), i;
    float y = ay;
    for (i = 1; i <= count; i++) {
        float t = (float)i / (float)count;
        if (!stand(ax + dx * t, y, az + dz * t, dx, dz, feet, &y, where) ||
            (feet && solid_at(ax + dx * t, y, az + dz * t))) {
            return 0;
        }
    }
    *out_y = y;
    return 1;
}

/* A straight walk that still fits MARGIN to either side: the player drifts off a line
 * while it turns onto it, and a line that only just clears a railing then catches. */
#define MARGIN 1.5f
static int wide_straight(float ax, float ay, float az, float bx, float by, float bz, const unsigned char from[8]) {
    float dx = bx - ax, dz = bz - az, length = sqrtf(dx * dx + dz * dz), y;
    float nx = -dz / length * MARGIN, nz = dx / length * MARGIN;
    int side;
    for (side = -1; side <= 1; side++) {
        unsigned char where[8];
        memcpy(where, from, 8);
        if (!straight(ax + nx * (float)side, ay, az + nz * (float)side, bx + nx * (float)side, bz + nz * (float)side,
                      1.0f, 1, &y, where) ||
            fabsf(y - by) > 3.0f) {
            /* blocked, or it ends on another level than the path's point (the boardwalk
             * over the path's road) */
            return 0;
        }
    }
    return 1;
}

typedef struct {
    int ix, iz, band;
    float y;
    unsigned char where[8]; /* the collision state's mesh selectors there (+0x28) */
    int clear;              /* the whole footprint fits, facing some way: -1 not yet known */
    float g, f;
    int parent;
    int heap; /* index in the open heap, -1 when closed or not queued */
} Node;

static Node *nodes;
static int node_count;
static int *table; /* open addressing over node indexes, -1 empty */
static int table_size;
static int *heap;
static int heap_count;

static unsigned int key_hash(int ix, int iz, int band) {
    unsigned int h = (unsigned int)ix * 73856093u ^ (unsigned int)iz * 19349663u ^ (unsigned int)band * 83492791u;
    return h & (unsigned int)(table_size - 1);
}

static int find_node(int ix, int iz, float y, const unsigned char where[8], int create) {
    int band = (int)floorf(y / BAND);
    unsigned int slot = key_hash(ix, iz, band);
    while (table[slot] >= 0) {
        Node *n = &nodes[table[slot]];
        if (n->ix == ix && n->iz == iz && n->band == band) {
            return table[slot];
        }
        slot = (slot + 1) & (unsigned int)(table_size - 1);
    }
    if (!create || node_count == MAX_NODES) {
        return -1;
    }
    nodes[node_count].ix = ix;
    nodes[node_count].iz = iz;
    nodes[node_count].band = band;
    nodes[node_count].y = y;
    memcpy(nodes[node_count].where, where, 8);
    nodes[node_count].g = INFINITY;
    nodes[node_count].parent = -1;
    nodes[node_count].heap = -1;
    nodes[node_count].clear = -1;
    table[slot] = node_count;
    return node_count++;
}

static void heap_swap(int a, int b) {
    int t = heap[a];
    heap[a] = heap[b];
    heap[b] = t;
    nodes[heap[a]].heap = a;
    nodes[heap[b]].heap = b;
}

static void heap_up(int i) {
    while (i > 0 && nodes[heap[(i - 1) / 2]].f > nodes[heap[i]].f) {
        heap_swap(i, (i - 1) / 2);
        i = (i - 1) / 2;
    }
}

static int heap_pop(void) {
    int top = heap[0], i = 0;
    heap[0] = heap[--heap_count];
    nodes[heap[0]].heap = 0;
    nodes[top].heap = -1;
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < heap_count && nodes[heap[l]].f < nodes[heap[m]].f) {
            m = l;
        }
        if (r < heap_count && nodes[heap[r]].f < nodes[heap[m]].f) {
            m = r;
        }
        if (m == i) {
            break;
        }
        heap_swap(i, m);
        i = m;
    }
    return top;
}

static int prepare(void) {
    if (player_actor == NULL) {
        return 0;
    }
    {
        /* the actor's +0x1B8 holds its collision state's guest address */
        unsigned int guest;
        const void *state;
        memcpy(&guest, player_actor + 0x1B8, sizeof(guest));
        state = guest != 0 ? skies_host_address(guest) : NULL;
        if (state != NULL) {
            memcpy(&base_collision, state, sizeof(base_collision));
        } else {
            /* any mesh (ground_floor_position: pool selector 0xFFFF, indexes -1) */
            memset(&base_collision, 0, sizeof(base_collision));
            memset(base_collision.bytes + 0x28, 0xFF, 8);
        }
    }
    if (nodes == NULL) {
        table_size = MAX_NODES * 2;
        nodes = malloc(sizeof(*nodes) * MAX_NODES);
        table = malloc(sizeof(*table) * (size_t)table_size);
        heap = malloc(sizeof(*heap) * MAX_NODES);
        if (nodes == NULL || table == NULL || heap == NULL) {
            return 0;
        }
    }
    memset(table, 0xFF, sizeof(*table) * (size_t)table_size);
    node_count = 0;
    heap_count = 0;
    return 1;
}

static const int neighbours[8][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};

/* Expands a node: each lattice neighbour the player can step to. Calls visit with the
 * neighbour's node and the cost of the step. */
static void expand(int index, float ox, float oz, float spacing, void (*visit)(int from, int to, float cost)) {
    int k;
    for (k = 0; k < 8; k++) {
        Node from = nodes[index];
        int ix = from.ix + neighbours[k][0], iz = from.iz + neighbours[k][1], to;
        float fx = ox + (float)from.ix * spacing, fz = oz + (float)from.iz * spacing;
        float tx = ox + (float)ix * spacing, tz = oz + (float)iz * spacing, y;
        unsigned char where[8];
        memcpy(where, from.where, 8);
        /* half-steps, so a thin wall or a gap between lattice points isn't jumped */
        if (!straight(fx, from.y, fz, tx, tz, spacing * 0.5f, 0, &y, where)) {
            continue;
        }
        to = find_node(ix, iz, y, where, 1);
        if (to < 0) {
            continue;
        }
        if (nodes[to].clear < 0) {
            /* A narrow bridge only fits the footprint facing along it, which the
             * lattice's eight steps rarely do: a node is fine if any heading fits. */
            int turn;
            nodes[to].clear = 0;
            for (turn = 0; turn < 16 && !nodes[to].clear; turn++) {
                float angle = (float)turn * (PI_F / 8.0f), y2;
                unsigned char where2[8];
                memcpy(where2, nodes[to].where, 8);
                nodes[to].clear = stand(tx, nodes[to].y, tz, cosf(angle), sinf(angle), 1, &y2, where2);
            }
            if (nodes[to].clear && solid_at(tx, nodes[to].y, tz)) {
                nodes[to].clear = 0;
            }
        }
        if (!nodes[to].clear) {
            continue;
        }
        {
            /* A step where the footprint doesn't fit facing the way it goes costs more,
             * so a path keeps to the middle of a walkway, where a straight walk fits. */
            float cost = spacing * ((neighbours[k][0] && neighbours[k][1]) ? 1.41421356f : 1.0f), y2;
            unsigned char where2[8];
            memcpy(where2, nodes[to].where, 8);
            if (!stand(tx, nodes[to].y, tz, tx - fx, tz - fz, 1, &y2, where2)) {
                cost *= 4.0f;
            }
            visit(index, to, cost);
        }
    }
}

/* Dijkstra's order, for navmap: f is the distance walked. */
static void visit_flood(int from, int to, float cost) {
    float g = nodes[from].g + cost;
    if (g < nodes[to].g) {
        nodes[to].g = g;
        nodes[to].parent = from;
        nodes[to].f = g;
        if (nodes[to].heap < 0) {
            nodes[to].heap = heap_count;
            heap[heap_count++] = to;
        }
        heap_up(nodes[to].heap);
    }
}

static float plan_ox, plan_oz, plan_spacing;
static float goal_x, goal_z;

static float node_x(int i) { return plan_ox + (float)nodes[i].ix * plan_spacing; }
static float node_z(int i) { return plan_oz + (float)nodes[i].iz * plan_spacing; }

static void visit_heuristic(int from, int to, float cost) {
    float g = nodes[from].g + cost;
    if (g < nodes[to].g) {
        float dx = goal_x - node_x(to), dz = goal_z - node_z(to);
        nodes[to].g = g;
        nodes[to].parent = from;
        nodes[to].f = g + sqrtf(dx * dx + dz * dz);
        if (nodes[to].heap < 0) {
            nodes[to].heap = heap_count;
            heap[heap_count++] = to;
        }
        heap_up(nodes[to].heap);
    }
}

int skies_nav_plan(float tx, float tz, float radius, float spacing, float *points, int max_points) {
    float position[3];
    int start, goal = -1, count, i, path_count;
    int *path;
    clock_t began = clock();
    if (!prepare()) {
        return -1;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    plan_ox = position[0];
    plan_oz = position[2];
    plan_spacing = spacing;
    goal_x = tx;
    goal_z = tz;
    start = find_node(0, 0, position[1], base_collision.bytes + 0x28, 1);
    nodes[start].g = 0;
    nodes[start].f = 0;
    nodes[start].heap = 0;
    heap[heap_count++] = start;
    while (heap_count > 0) {
        int current = heap_pop();
        float dx = tx - node_x(current), dz = tz - node_z(current);
        if (sqrtf(dx * dx + dz * dz) <= fmaxf(radius, spacing)) {
            goal = current;
            break;
        }
        expand(current, plan_ox, plan_oz, spacing, visit_heuristic);
        if (node_count >= MAX_NODES) {
            break;
        }
    }
    if (goal < 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "no path from %.1f %.1f to %.1f %.1f (%d points tried)", position[0],
                  position[2], tx, tz, node_count);
        return 0;
    }
    /* the path, start to goal */
    path_count = 0;
    for (i = goal; i >= 0; i = nodes[i].parent) {
        path_count++;
    }
    path = malloc(sizeof(*path) * (size_t)path_count);
    if (path == NULL) {
        return -1;
    }
    for (i = goal, count = path_count; i >= 0; i = nodes[i].parent) {
        path[--count] = i;
    }
    /* Keep only the corners (from each kept point, the furthest one a straight walk
     * reaches with room to spare), then put a point every spacing along each straight,
     * for the autopilot to steer at a point a little ahead of the player. */
    count = 0;
    {
        int at = 0, corners = 0;
        float ax = position[0], ay = position[1], az = position[2];
        char text[512];
        int used = 0;
        text[0] = '\0';
        while (at < path_count - 1 && count < max_points) {
            int next = at + 1, j, steps, k;
            float bx, bz, length;
            for (j = path_count - 1; j > at + 1; j--) {
                if (wide_straight(ax, ay, az, node_x(path[j]), nodes[path[j]].y, node_z(path[j]),
                                  nodes[path[at]].where)) {
                    next = j;
                    break;
                }
            }
            bx = node_x(path[next]);
            bz = node_z(path[next]);
            length = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
            steps = (int)ceilf(length / spacing);
            for (k = 1; k <= steps && count < max_points; k++) {
                float t = (float)k / (float)steps;
                points[2 * count] = ax + (bx - ax) * t;
                points[2 * count + 1] = az + (bz - az) * t;
                count++;
            }
            ax = bx;
            az = bz;
            ay = nodes[path[next]].y;
            corners++;
            if (used < (int)sizeof(text) - 32) {
                used += snprintf(text + used, sizeof(text) - (size_t)used, " %.0f,%.0f,%.0f", ax, az, ay);
            }
            at = next;
        }
        skies_log(SKIES_LOG_INFO, MODULE,
                  "path from %.1f %.1f to %.1f %.1f: %d corners, %.0f long (%d points tried, %.0f ms):%s", position[0],
                  position[2], tx, tz, corners, nodes[goal].g, node_count,
                  (double)(clock() - began) * 1000.0 / CLOCKS_PER_SEC, text);
    }
    free(path);
    return count;
}

int skies_nav_dump(const char *path, float radius, float spacing) {
    float position[3];
    int start, i;
    FILE *file;
    if (!prepare()) {
        return 0;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    plan_ox = position[0];
    plan_oz = position[2];
    plan_spacing = spacing;
    start = find_node(0, 0, position[1], base_collision.bytes + 0x28, 1);
    nodes[start].g = 0;
    nodes[start].f = 0;
    nodes[start].heap = 0;
    heap[heap_count++] = start;
    /* breadth first by distance walked: f is g */
    while (heap_count > 0) {
        int current = heap_pop();
        if (nodes[current].g > radius) {
            continue;
        }
        expand(current, plan_ox, plan_oz, spacing, visit_flood);
        if (node_count >= MAX_NODES) {
            break;
        }
    }
    file = skies_open_session_file(path);
    if (file == NULL) {
        return 0;
    }
    fprintf(file, "# navmap from %.2f %.2f %.2f, spacing %.2f: x z y\n", position[0], position[1], position[2],
            spacing);
    for (i = 0; i < node_count; i++) {
        if (nodes[i].g <= radius) {
            fprintf(file, "%.2f %.2f %.2f\n", node_x(i), node_z(i), nodes[i].y);
        }
    }
    fclose(file);
    skies_log(SKIES_LOG_INFO, MODULE, "navmap: %d points within %.0f of %.1f %.1f written to %s", node_count, radius,
              position[0], position[2], path);
    return 1;
}

typedef struct {
    unsigned int allocation_00; /* guest address of its 0x90-byte resources */
    unsigned char pad_04[4];
    unsigned short selector_08;
    short resource_count_0A;
    unsigned int field_0C;
} NavPool; /* ground_floor_position's pool table entry */
extern short collision_pools_registered;
extern NavPool *collision_pool_table;

/* Logs every mesh with a floor under x, z from height y. */
static void probe_all(float x, float z, float y) {
    int i, r, active = collision_pools_registered;
    for (i = 0; i < 8 && active > 0; i++) {
        NavPool *pool = &collision_pool_table[i];
        const unsigned char *resources;
        if (pool->allocation_00 == 0) {
            continue;
        }
        active--;
        resources = skies_host_address(pool->allocation_00);
        for (r = 0; r < pool->resource_count_0A; r++) {
            NavCollision collision = base_collision;
            float point[3];
            unsigned short selector;
            short index = (short)i, resource = (short)r, flags;
            memcpy(&selector, resources + 0x90 * r + 0x8E, 2);
            memcpy(collision.bytes + 0x28, &pool->selector_08, 2);
            memcpy(collision.bytes + 0x2A, &selector, 2);
            memcpy(collision.bytes + 0x2C, &index, 2);
            memcpy(collision.bytes + 0x2E, &resource, 2);
            memcpy(&flags, collision.bytes + 0x30, 2);
            flags |= 2; /* this mesh alone, not its neighbours */
            memcpy(collision.bytes + 0x30, &flags, 2);
            point[0] = x;
            point[1] = y;
            point[2] = z;
            if (ground_floor_position(point, &collision)) {
                short children;
                memcpy(&children, resources + 0x90 * r + 0x8C, 2);
                skies_log(SKIES_LOG_INFO, MODULE, "  pool %d (selector %04x) mesh %d (selector %04x, %d neighbours): floor at %.2f",
                          i, pool->selector_08, r, selector, children, point[1]);
            }
        }
    }
}

/* Logs what the floor query and the footprint test say at x, z from height y, for
 * finding why a map stops where the player can walk on. */
void skies_nav_probe(float x, float z, float y) {
    float point[3];
    NavCollision collision;
    int hit, footprint;
    float fy = 0;
    if (!prepare()) {
        return;
    }
    point[0] = x;
    point[1] = y;
    point[2] = z;
    collision = base_collision;
    hit = ground_floor_position(point, &collision);
    {
        NavPosition position;
        NavCollision c2 = base_collision;
        unsigned short saved_flags = floor_encounter_zone;
        unsigned char saved_samples[0x24];
        memset(&position, 0, sizeof(position));
        position.x = x;
        position.y = y;
        position.z = z;
        memcpy(saved_samples, floor_probe_accepted_samples, sizeof(saved_samples));
        footprint = floor_probe_sample_points(3, &position, player_floor_probe_offsets, &c2);
        floor_encounter_zone = saved_flags;
        memcpy(floor_probe_accepted_samples, saved_samples, sizeof(saved_samples));
        fy = position.y;
    }
    {
        unsigned short floor_flags, found[4], player[4], player_flags;
        memcpy(&floor_flags, collision.bytes + 0x24, 2);
        memcpy(found, collision.bytes + 0x28, 8);
        memcpy(player, base_collision.bytes + 0x28, 8);
        memcpy(&player_flags, base_collision.bytes + 0x30, 2);
        skies_log(SKIES_LOG_INFO, MODULE,
                  "probe %.1f %.1f from %.1f: floor %d at %.2f (face flags %04x, pool %d mesh %d); footprint %d at %.2f; "
                  "player on pool %d mesh %d, query flags %04x",
                  x, z, y, hit, point[1], floor_flags, (short)found[2], (short)found[3], footprint, fy,
                  (short)player[2], (short)player[3], player_flags);
    }
    probe_all(x, z, y);
    {
        int volumes = 0, solid = 0;
        unsigned char *candidate;
        unsigned int guest;
        for (candidate = collision_volume_list; candidate != NULL; volumes++) {
            unsigned short flags;
            memcpy(&flags, candidate + 0x10, sizeof(flags));
            solid += (flags & 0x4800) == 0x4800;
            { /* every volume: a trigger's word at +0x10 holds its id with the flags */
                float *at;
                unsigned short id;
                short status;
                memcpy(&id, candidate + 0x12, sizeof(id));
                memcpy(&status, candidate + 0x14, sizeof(status));
                memcpy(&guest, candidate + 0x18, sizeof(guest));
                at = guest != 0 ? skies_host_address(guest) : NULL;
                if (at != NULL) {
                    skies_log(SKIES_LOG_INFO, MODULE, "  volume flags %04x id %u status %d at %.1f %.1f %.1f: solid there %d",
                              flags, id, status, at[0], at[1], at[2], solid_at(at[0], at[1], at[2]));
                }
            }
            memcpy(&guest, candidate + 0x30, sizeof(guest));
            candidate = guest != 0 ? skies_host_address(guest) : NULL;
        }
        memcpy(&guest, player_actor + 0x1BC, sizeof(guest));
        skies_log(SKIES_LOG_INFO, MODULE, "  %d volumes, %d solid; own volume %08x; solid here %d; max step %.3f, walk step %.3f, step check %s",
                  volumes, solid, guest, solid_at(x, fy, z), 3.0f, 1.7f, player_footprint_points ? "off" : "on");
    }
}

/* Logs a straight walk's tests from where the player stands to x, z. */
void skies_nav_line(float x, float z) {
    float position[3], y;
    unsigned char where[8];
    int ok;
    if (!prepare()) {
        return;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    memcpy(where, base_collision.bytes + 0x28, 8);
    trace_stand = 1;
    ok = straight(position[0], position[1], position[2], x, z, 1.0f, 1, &y, where);
    trace_stand = 0;
    skies_log(SKIES_LOG_INFO, MODULE, "line from %.1f %.1f to %.1f %.1f: %s", position[0], position[2], x, z,
              ok ? "clear" : "blocked");
}
