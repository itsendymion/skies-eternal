/*
 * WorldmapScreenState: what worldmap_screen_state points at.
 * The world map screen's state (0xDFC bytes)
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto worldmap_screen_state itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_WORLDMAP_SCREEN_STATE_H
#define SKIES_WORLDMAP_SCREEN_STATE_H

#include "guest.h"

typedef struct WorldmapScreenState {
    int route;
    unsigned char pad_04[0x8];
    int offset_x_0C;
    int offset_y_10;
    int row_14;
    int zero;
    int index;
    int edge_flags_20;
    int adjusted_x;
    int adjusted_y;
    short mode;
    short status_2E;
    int selected;
    short current;
    short cell_36;
    short stage_38;
    short category_3A;
    int raw_x_3C;
    int raw_y_40;
    unsigned char pad_44[0x4];
    GuestPtr resource;
    float route_x[5];
    float route_y[5];
    unsigned char edges[12][14][4];
    unsigned char flags_314[32];
    unsigned char pad_334[0x148];
    unsigned char map[2016];
    unsigned int fade;
    unsigned char pad_C60[0x4C];
    unsigned int fade4_CAC;
    unsigned char pad_CB0[0x30];
    float scale;
    unsigned char pad_CE4[0x4];
    float offset;
    unsigned char pad_CEC[0x10];
    unsigned int fade8_CFC;
    unsigned char pad_D00[0x30];
    float box_alpha;
    unsigned char pad_D34[0x4C];
    float text_alpha;
    unsigned char pad_D84[0x4C];
    float height;
    unsigned char pad_DD4[0xC];
    int count;
    unsigned char pad_DE4[0x8];
    GuestPtr archive;
    GuestPtr fade_data_DF0;
    GuestPtr fade_data_DF4;
    GuestPtr fade_data;
} WorldmapScreenState;

_Static_assert(__builtin_offsetof(WorldmapScreenState, route) == 0x0, "worldmap_screen_state +0x0");
_Static_assert(__builtin_offsetof(WorldmapScreenState, offset_x_0C) == 0xC, "worldmap_screen_state +0xC");
_Static_assert(__builtin_offsetof(WorldmapScreenState, offset_y_10) == 0x10, "worldmap_screen_state +0x10");
_Static_assert(__builtin_offsetof(WorldmapScreenState, row_14) == 0x14, "worldmap_screen_state +0x14");
_Static_assert(__builtin_offsetof(WorldmapScreenState, zero) == 0x18, "worldmap_screen_state +0x18");
_Static_assert(__builtin_offsetof(WorldmapScreenState, index) == 0x1C, "worldmap_screen_state +0x1C");
_Static_assert(__builtin_offsetof(WorldmapScreenState, edge_flags_20) == 0x20, "worldmap_screen_state +0x20");
_Static_assert(__builtin_offsetof(WorldmapScreenState, adjusted_x) == 0x24, "worldmap_screen_state +0x24");
_Static_assert(__builtin_offsetof(WorldmapScreenState, adjusted_y) == 0x28, "worldmap_screen_state +0x28");
_Static_assert(__builtin_offsetof(WorldmapScreenState, mode) == 0x2C, "worldmap_screen_state +0x2C");
_Static_assert(__builtin_offsetof(WorldmapScreenState, status_2E) == 0x2E, "worldmap_screen_state +0x2E");
_Static_assert(__builtin_offsetof(WorldmapScreenState, selected) == 0x30, "worldmap_screen_state +0x30");
_Static_assert(__builtin_offsetof(WorldmapScreenState, current) == 0x34, "worldmap_screen_state +0x34");
_Static_assert(__builtin_offsetof(WorldmapScreenState, cell_36) == 0x36, "worldmap_screen_state +0x36");
_Static_assert(__builtin_offsetof(WorldmapScreenState, stage_38) == 0x38, "worldmap_screen_state +0x38");
_Static_assert(__builtin_offsetof(WorldmapScreenState, category_3A) == 0x3A, "worldmap_screen_state +0x3A");
_Static_assert(__builtin_offsetof(WorldmapScreenState, raw_x_3C) == 0x3C, "worldmap_screen_state +0x3C");
_Static_assert(__builtin_offsetof(WorldmapScreenState, raw_y_40) == 0x40, "worldmap_screen_state +0x40");
_Static_assert(__builtin_offsetof(WorldmapScreenState, resource) == 0x48, "worldmap_screen_state +0x48");
_Static_assert(__builtin_offsetof(WorldmapScreenState, route_x) == 0x4C, "worldmap_screen_state +0x4C");
_Static_assert(__builtin_offsetof(WorldmapScreenState, route_y) == 0x60, "worldmap_screen_state +0x60");
_Static_assert(__builtin_offsetof(WorldmapScreenState, edges) == 0x74, "worldmap_screen_state +0x74");
_Static_assert(__builtin_offsetof(WorldmapScreenState, flags_314) == 0x314, "worldmap_screen_state +0x314");
_Static_assert(__builtin_offsetof(WorldmapScreenState, map) == 0x47C, "worldmap_screen_state +0x47C");
_Static_assert(__builtin_offsetof(WorldmapScreenState, fade) == 0xC5C, "worldmap_screen_state +0xC5C");
_Static_assert(__builtin_offsetof(WorldmapScreenState, fade4_CAC) == 0xCAC, "worldmap_screen_state +0xCAC");
_Static_assert(__builtin_offsetof(WorldmapScreenState, scale) == 0xCE0, "worldmap_screen_state +0xCE0");
_Static_assert(__builtin_offsetof(WorldmapScreenState, offset) == 0xCE8, "worldmap_screen_state +0xCE8");
_Static_assert(__builtin_offsetof(WorldmapScreenState, fade8_CFC) == 0xCFC, "worldmap_screen_state +0xCFC");
_Static_assert(__builtin_offsetof(WorldmapScreenState, box_alpha) == 0xD30, "worldmap_screen_state +0xD30");
_Static_assert(__builtin_offsetof(WorldmapScreenState, text_alpha) == 0xD80, "worldmap_screen_state +0xD80");
_Static_assert(__builtin_offsetof(WorldmapScreenState, height) == 0xDD0, "worldmap_screen_state +0xDD0");
_Static_assert(__builtin_offsetof(WorldmapScreenState, count) == 0xDE0, "worldmap_screen_state +0xDE0");
_Static_assert(__builtin_offsetof(WorldmapScreenState, archive) == 0xDEC, "worldmap_screen_state +0xDEC");
_Static_assert(__builtin_offsetof(WorldmapScreenState, fade_data_DF0) == 0xDF0, "worldmap_screen_state +0xDF0");
_Static_assert(__builtin_offsetof(WorldmapScreenState, fade_data_DF4) == 0xDF4, "worldmap_screen_state +0xDF4");
_Static_assert(__builtin_offsetof(WorldmapScreenState, fade_data) == 0xDF8, "worldmap_screen_state +0xDF8");

#endif
