/*
 * SonarMapMarkers: the record at sonar_map_markers.
 * The sonar map's three markers: a shown flag, then the row and column words
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto sonar_map_markers itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SONAR_MAP_MARKERS_H
#define SKIES_SONAR_MAP_MARKERS_H

typedef struct SonarMapMarkers {
    unsigned short shown;
    unsigned char pad_02[0x2];
    int row;
    int column;
} SonarMapMarkers;

_Static_assert(__builtin_offsetof(SonarMapMarkers, shown) == 0x0, "sonar_map_markers +0x0");
_Static_assert(__builtin_offsetof(SonarMapMarkers, row) == 0x4, "sonar_map_markers +0x4");
_Static_assert(__builtin_offsetof(SonarMapMarkers, column) == 0x8, "sonar_map_markers +0x8");

#endif
