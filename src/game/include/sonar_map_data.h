/*
 * SonarMapData: what sonar_map_data points at.
 * The sonar map screen's data (0x4D58 bytes)
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto sonar_map_data itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SONAR_MAP_DATA_H
#define SKIES_SONAR_MAP_DATA_H

typedef struct SonarMapData {
    unsigned int mode;
    unsigned char pad_04[0x4];
    short value_08;
    short active;
    short cursor_0C;
    unsigned char pad_0E[0x1C86];
    short ping;
    short selection;
    unsigned char vector[80];
    unsigned char pad_1CE8[0x2F50];
    unsigned char slots[288];
} SonarMapData;

_Static_assert(__builtin_offsetof(SonarMapData, mode) == 0x0, "sonar_map_data +0x0");
_Static_assert(__builtin_offsetof(SonarMapData, value_08) == 0x8, "sonar_map_data +0x8");
_Static_assert(__builtin_offsetof(SonarMapData, active) == 0xA, "sonar_map_data +0xA");
_Static_assert(__builtin_offsetof(SonarMapData, cursor_0C) == 0xC, "sonar_map_data +0xC");
_Static_assert(__builtin_offsetof(SonarMapData, ping) == 0x1C94, "sonar_map_data +0x1C94");
_Static_assert(__builtin_offsetof(SonarMapData, selection) == 0x1C96, "sonar_map_data +0x1C96");
_Static_assert(__builtin_offsetof(SonarMapData, vector) == 0x1C98, "sonar_map_data +0x1C98");
_Static_assert(__builtin_offsetof(SonarMapData, slots) == 0x4C38, "sonar_map_data +0x4C38");

#endif
