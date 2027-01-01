/* Field treasure. The counting and display rules also run without a disc or the renderer. */
#ifndef SKIES_TREASURE_H
#define SKIES_TREASURE_H

#include "map_objects.h"

enum { TREASURE_SLOTS = 119 }; /* script_statistics_text_build, statistic 7 */
typedef struct TreasureField {
    uint32_t slots[(TREASURE_SLOTS + 31) / 32];
    int total;
} TreasureField;

typedef enum TreasureMode { TREASURE_OFF, TREASURE_MENU, TREASURE_BRIEF, TREASURE_ALWAYS } TreasureMode;
typedef enum TreasureView { TREASURE_HIDDEN, TREASURE_WALKING, TREASURE_PAUSED } TreasureView;

typedef struct TreasureNotice {
    int field, opened, pending;
    uint64_t until;
} TreasureNotice;

int treasure_mode(const char *value, TreasureMode *mode);
int treasure_file(const char *name, const char *base);
int treasure_add(TreasureField *field, const SkiesMapObjects *objects);
int treasure_opened(const TreasureField *field, const uint32_t *flags);
float treasure_opacity(TreasureNotice *notice, TreasureMode mode, TreasureView view, int field, int opened,
                       int total, uint64_t now);

/* Game thread and host overlays, respectively. */
int skies_treasure_configure(const char *value);
void skies_treasure_reset(void);
void skies_treasure_poll(void);
void skies_treasure_draw(float below);
void skies_treasure_paint(int opened, int total, float opacity, float below);

#endif
