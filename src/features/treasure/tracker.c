/* The current field, including rooms route_loader.c may not have streamed in yet.
 * Cache only membership. The save's flags remain the sole source of progress. */
#include "treasure.h"
#include "map_files.h"
#include "platform.h"
#include "../../game/include/main_mode.h"
#include "../saves/auto_save.h"
#include "../savestate/save_state.h"

#include <SDL3/SDL_timer.h>
#include <dolphin/dvd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::treasure"

extern int32_t main_mode, field_menu_open, field_menu_screen, screen_fading, save_requested;
extern int32_t player_input_diverted;
extern int16_t dialog_window_state;
extern void *shop_screen_task, *battle_results_state;
extern uint8_t party_route[];
extern uint32_t event_flag_bits[];
int ship_battle_running(void);

enum { WORLD_MAP = 99, SHIP_ROUTES = 500, FIELD_RUNNING = 8 };
typedef struct Index {
    int ready;
    TreasureField field;
} Index;

static Index fields[SHIP_ROUTES][26];
static TreasureMode mode;
static TreasureNotice notice;
static const TreasureField *current;
static int key, loads;

void skies_treasure_reset(void) {
    current = NULL;
    notice = (TreasureNotice){0};
}

int skies_treasure_configure(const char *value) {
    TreasureMode next;
    if (!treasure_mode(value, &next)) {
        return 0;
    }
    if (mode != next) {
        mode = next;
        skies_treasure_reset();
    }
    return 1;
}

static int add_map(TreasureField *field, int entry) {
    size_t size;
    unsigned char *file = skies_disc_read_whole(entry, &size);
    SkiesMapObjects disc;
    char error[256];
    if (!file || !skies_map_objects_read(file, size, &disc, error, sizeof(error))) {
        free(file);
        return 0;
    }
    SkiesMapFile *edit = skies_map_objects_edit(skies_map_objects_fingerprint(file, size), &disc, 0);
    int ok = treasure_add(field, edit ? &edit->objects : &disc);
    skies_map_objects_free(&disc);
    free(file);
    return ok;
}

static void index_field(Index *index, int route, char letter) {
    char base[16];
    snprintf(base, sizeof(base), "a%03d%c", route, letter);
    DVDDir dir;
    DVDDirEntry entry;
    int found = 0;
    uint64_t start = SDL_GetTicksNS();
    index->ready = 1;
    if (DVDOpenDir("/field", &dir)) {
        while (DVDReadDir(&dir, &entry)) {
            if (entry.isDir || !treasure_file(entry.name, base)) {
                continue;
            }
            if (!add_map(&index->field, entry.entryNum)) {
                skies_log(SKIES_LOG_WARNING, MODULE, "%s: unreadable map or invalid chest, hiding %s", entry.name, base);
                index->field = (TreasureField){0};
                DVDCloseDir(&dir);
                return;
            }
            if (entry.name[strlen(base)] == '.') {
                found = 1;
            }
        }
        DVDCloseDir(&dir);
    }
    if (!found) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: no base map, hiding treasure", base);
        index->field = (TreasureField){0};
        return;
    }
    skies_log(SKIES_LOG_DEBUG, MODULE, "%s: %d chests indexed in %.1f ms", base, index->field.total,
              (SDL_GetTicksNS() - start) / 1e6);
}

/* Once a game tick, outside the drawing passes. Route number and letter are
 * established by field_mode_setup before the field starts running. */
void skies_treasure_poll(void) {
    if (!mode) {
        return;
    }
    if (loads != skies_state_loads || main_mode == MAIN_MODE_RESET || main_mode == MAIN_MODE_TITLE) {
        loads = skies_state_loads;
        notice = (TreasureNotice){0};
    }
    current = NULL;
    if (main_mode != MAIN_MODE_FIELD || main_mode_states[MAIN_MODE_FIELD] != FIELD_RUNNING) {
        return;
    }
    int32_t route;
    memcpy(&route, party_route + 4, sizeof(route));
    int letter = party_route[8];
    if (route < 0 || route >= SHIP_ROUTES || route == WORLD_MAP || route == 299 || letter < 'a' || letter > 'z') {
        notice = (TreasureNotice){0};
        return;
    }
    Index *index = &fields[route][letter - 'a'];
    if (!index->ready) {
        index_field(index, route, (char)letter);
    }
    key = route * 256 + letter;
    current = &index->field;
}

static TreasureView view(void) {
    if (screen_fading || save_requested || shop_screen_task || battle_results_state || ship_battle_running() ||
        skies_cheat_menu_open() || skies_dialogue_log_open() || skies_photo_active() ||
        (dialog_window_state >= 2 && dialog_window_state < 8)) {
        return TREASURE_HIDDEN;
    }
    if (field_menu_open) {
        return field_menu_screen == 1 ? TREASURE_PAUSED : TREASURE_HIDDEN;
    }
    return player_input_diverted || skies_save_anywhere_refusal() ? TREASURE_HIDDEN : TREASURE_WALKING;
}

void skies_treasure_draw(float below) {
    /* A state can load between a poll and this picture, even into a different field. */
    if (!current || loads != skies_state_loads || main_mode != MAIN_MODE_FIELD ||
        main_mode_states[MAIN_MODE_FIELD] != FIELD_RUNNING) {
        return;
    }
    int opened = treasure_opened(current, event_flag_bits);
    if (current->total && (notice.field != key || notice.opened != opened)) {
        skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: a%03d%c, %d / %d", skies_vi_frames(), key / 256, key % 256,
                  opened, current->total);
    }
    float opacity = treasure_opacity(&notice, mode, view(), key, opened, current->total, SDL_GetTicks());
    if (opacity > 0 && !skies_background_mode()) {
        skies_treasure_paint(opened, current->total, opacity, below);
    }
}
