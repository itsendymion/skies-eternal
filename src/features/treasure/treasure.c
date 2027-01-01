#include "treasure.h"

#include <string.h>

int treasure_mode(const char *value, TreasureMode *mode) {
    if (!value) {
        *mode = TREASURE_OFF;
    } else if (!strcmp(value, "menu")) {
        *mode = TREASURE_MENU;
    } else if (!strcmp(value, "brief")) {
        *mode = TREASURE_BRIEF;
    } else if (!strcmp(value, "always")) {
        *mode = TREASURE_ALWAYS;
    } else {
        return 0;
    }
    return 1;
}

/* A route's base name is aNNNx. route_loader.c adds one letter for a streamed room. */
int treasure_file(const char *name, const char *base) {
    size_t n = strlen(base);
    if (strncmp(name, base, n)) {
        return 0;
    }
    name += n;
    if (*name >= 'a' && *name <= 'z') {
        ++name;
    }
    return !strcmp(name, ".mld");
}

/* script_cmd_treasure uses parameter 8, not the object's key or its actor id. */
int treasure_add(TreasureField *field, const SkiesMapObjects *objects) {
    for (uint32_t i = 0; i < objects->count; ++i) {
        const SkiesMapObject *object = &objects->objects[i];
        if (strcmp(object->name, "treasure")) {
            continue;
        }
        const SkiesMapList *params = &object->lists[SKIES_MAP_PARAMS];
        if (!params->present || !params->items || params->count <= 8 || params->items[8] >= TREASURE_SLOTS) {
            return 0;
        }
        uint32_t slot = params->items[8];
        uint32_t bit = 1u << (slot % 32);
        uint32_t *word = &field->slots[slot / 32];
        if (!(*word & bit)) {
            *word |= bit;
            ++field->total;
        }
    }
    return 1;
}

int treasure_opened(const TreasureField *field, const uint32_t *flags) {
    int count = 0;
    for (size_t i = 0; i < sizeof(field->slots) / sizeof(field->slots[0]); ++i) {
        uint32_t taken = flags[0x800 / 32 + i] & field->slots[i];
        for (; taken; taken &= taken - 1) {
            ++count;
        }
    }
    return count;
}

/* Real milliseconds. A pickup sets the bit before its message closes, so arm the
 * notice immediately but start its four seconds only once walking is possible. */
float treasure_opacity(TreasureNotice *notice, TreasureMode mode, TreasureView view, int field, int opened,
                       int total, uint64_t now) {
    if (!total || mode == TREASURE_OFF) {
        *notice = (TreasureNotice){0};
        return 0;
    }
    if (notice->field != field || notice->opened != opened) {
        *notice = (TreasureNotice){field, opened, 1, 0};
    }
    if (view == TREASURE_HIDDEN) {
        return 0;
    }
    if (view == TREASURE_PAUSED || mode == TREASURE_ALWAYS) {
        return 1;
    }
    if (mode != TREASURE_BRIEF) {
        return 0;
    }
    if (notice->pending) {
        notice->pending = 0;
        notice->until = now + 4000;
    }
    if (now >= notice->until) {
        return 0;
    }
    uint64_t left = notice->until - now;
    return left > 3800 ? (4000 - left) / 200.0f : left < 300 ? left / 300.0f : 1.0f;
}
