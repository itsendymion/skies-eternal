/* Y on the party page. The menu still draws and advances its animations
 * while the panel owns the cursor. All changes happen on the game tick. */
#include "heal.h"
#include "platform.h"
#include "../savestate/save_state.h"
#include "../../game/include/field_menu_access.h"
#include "../../game/include/game_progress.h"
#include "../../game/include/item_record.h"
#include "../../game/include/magic_record.h"
#include "../../game/include/main_mode.h"

#include <dolphin/pad.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

extern int main_mode, field_menu_open, field_menu_screen, screen_fading;
extern int party_use_from_menu(int slot, int first, int kind, int value, int all);
extern void field_menu_resolve_resource_slot(int slot);

static HealPreview preview;
static int enabled, showing, loads, notice_ticks;
static unsigned int wait_release;
static char notice[96];

static void dismiss(void) {
    showing = notice_ticks = 0;
    wait_release = 0;
    loads = skies_state_loads;
}

void skies_quick_heal_enable(int on) {
    enabled = on;
    dismiss();
}

/* Four matching pairs of Sacri, Sacres, Sacrum and Sacrulen. Accept edited
 * strength and price but never substitute a different effect or target.
 * The item's consumption chance must guarantee the cost in the preview. */
static int power(int kind, int effect, int target, int amount) {
    if (target != (kind == 2 ? 2 : 1)) {
        return 0;
    }
    if (kind == 3) {
        return effect == 32 ? SHRT_MAX : 0;
    }
    return effect == 31 && amount > 0 && amount <= SHRT_MAX - 9999 ? amount : 0;
}

static int snapshot(HealParty *p) {
    memset(p, 0, sizeof(*p));
    for (int k = 0; k < HEAL_KINDS; k++) {
        const MagicRecord *spell = &magic_records[HEAL_SPELL + k];
        const ItemRecord *item = &item_records[k];
        p->spells[k].power = power(k, spell->effect, spell->target, spell->power);
        p->spells[k].all = spell->target == 2;
        if ((item->usable & 4) && item->value_14 == 100) {
            p->items[k].power = power(k, item->effect, item->target, item->power);
            p->items[k].price = item->price;
            p->items[k].all = item->target == 2;
        }
    }
    for (int i = 0; i < 80; i++) {
        const InventoryCell *cell = &game_progress.cells_714[i];
        int k = cell->id - HEAL_CRYSTAL;
        if (k >= 0 && k < HEAL_KINDS && cell->count > 0) {
            if (p->stock[k]) {
                return 0;
            }
            p->stock[k] = cell->count;
        }
    }
    int seen = 0;
    for (int i = 0; i < HEAL_PARTY; i++) {
        int id = game_progress.party[i];
        HealMember *m = &p->member[i];
        m->id = id;
        if (id == -1) {
            continue;
        }
        if (id < 0 || id >= 6 || (seen & (1 << id))) {
            return 0;
        }
        seen |= 1 << id;
        const CharacterRecord *c = &game_progress.characters[id];
        if (c->max_hp <= 0 || c->max_hp > 9999 || c->hp < 0 || c->hp > c->max_hp ||
            c->mp < 0 || c->mp > c->max_mp) {
            return 0;
        }
        memcpy(m->name, c->name, sizeof(c->name));
        m->hp = c->hp;
        m->max_hp = c->max_hp;
        m->mp = c->mp;
        m->max_mp = c->max_mp;
        for (int k = 0; k < HEAL_KINDS; k++) {
            if (field_menu_knows_spell(i, HEAL_SPELL + k)) {
                m->learned |= 1 << k;
            }
        }
    }
    return seen != 0;
}

static void message(const char *text, int sound) {
    showing = 0;
    notice_ticks = 75;
    snprintf(notice, sizeof(notice), "%s", text);
    field_menu_resolve_resource_slot(sound);
    skies_log(SKIES_LOG_DEBUG, "skies::quickheal", "%s", text);
}

static void recalculate(void) {
    heal_plan(&preview.plan, &preview.before, preview.method, preview.use_all);
    skies_log(SKIES_LOG_DEBUG, "skies::quickheal", "preview method %d, reserve %d, missing %d -> %d, %d actions",
              preview.method, !preview.use_all, heal_missing(&preview.before),
              heal_missing(&preview.plan.after), preview.plan.count);
}

static void confirm(void) {
    HealParty actual, expected = preview.before;
    if (!snapshot(&actual) || memcmp(&actual, &expected, sizeof(actual))) {
        message("Party changed. Check again.", 3);
        return;
    }
    if (!preview.plan.count) {
        field_menu_resolve_resource_slot(3);
        return;
    }
    int first = 0;
    while (first < HEAL_PARTY && expected.member[first].id < 0) {
        first++;
    }
    if (first == HEAL_PARTY) {
        message("Quick Heal unavailable", 3);
        return;
    }
    for (int i = 0; i < preview.plan.count; i++) {
        HealAction a = preview.plan.actions[i];
        int value = (a.item ? HEAL_CRYSTAL : HEAL_SPELL) + a.kind;
        /* party_use_from_menu takes character IDs, and 0 for magic, 1 for
         * items (the opposite of the member page's cursor values). */
        int all = (a.item ? expected.items : expected.spells)[a.kind].all;
        int source = expected.member[a.item ? first : a.caster].id;
        int target = expected.member[all ? first : a.target].id;
        heal_predict(&expected, a);
        party_use_from_menu(source, target, a.item, value, all ? 2 : 1);
        if (!snapshot(&actual)) {
            message("Healing stopped. Check your party.", 3);
            return;
        }
        if (memcmp(&actual, &expected, sizeof(actual))) {
            char text[80];
            snprintf(text, sizeof(text), "Stopped after %d HP. Check your party.",
                     heal_missing(&preview.before) - heal_missing(&actual));
            message(text, 3);
            return;
        }
    }
    int left = heal_missing(&actual);
    char text[80];
    snprintf(text, sizeof(text), "%s   +%d HP", left ? "Partial heal" : "Party healed",
             heal_missing(&preview.before) - left);
    message(text, left ? 20 : 21);
}

static int ready(void) {
    FieldMenuView view;
    return main_mode == MAIN_MODE_FIELD && field_menu_open && field_menu_screen == FIELD_MENU_PARTY &&
           !screen_fading && field_menu_view(&view) && view.ready;
}

int skies_quick_heal_input(unsigned int held, unsigned int pressed) {
    if (!enabled) {
        return 0;
    }
    if (loads != skies_state_loads || !ready()) {
        dismiss();
        return 0;
    }
    if (notice_ticks) {
        notice_ticks--;
    }
    wait_release &= held;
    if (wait_release) {
        return 1;
    }
    if (!showing) {
        if (!(pressed & PAD_BUTTON_Y) || (held & (PAD_TRIGGER_L | PAD_TRIGGER_R | PAD_BUTTON_X))) {
            return 0;
        }
        notice_ticks = 0;
        if (!snapshot(&preview.before)) {
            message("Quick Heal unavailable", 3);
        } else if (!heal_missing(&preview.before)) {
            message("Party already at full HP", 3);
        } else {
            showing = 1;
            preview.use_all = preview.row = 0;
            recalculate();
            field_menu_resolve_resource_slot(2);
        }
    } else if (pressed & PAD_BUTTON_B) {
        showing = 0;
        field_menu_resolve_resource_slot(5);
    } else if (pressed & PAD_BUTTON_A) {
        confirm();
    } else if (pressed & (PAD_BUTTON_UP | PAD_BUTTON_DOWN)) {
        if (preview.method != ITEMS_ONLY) {
            preview.row ^= 1;
            field_menu_resolve_resource_slot(4);
        }
    } else if (pressed & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
        if (preview.row) {
            preview.use_all ^= 1;
        } else {
            int step = (pressed & PAD_BUTTON_RIGHT) ? 1 : -1;
            preview.method = (preview.method + HEAL_METHODS + step) % HEAL_METHODS;
        }
        recalculate();
        field_menu_resolve_resource_slot(4);
    }
    if (!showing) {
        wait_release = held & (PAD_BUTTON_A | PAD_BUTTON_B);
    }
    return 1;
}

void skies_quick_heal_draw(void) {
    if (!enabled) {
        return;
    }
    if (loads != skies_state_loads || !ready()) {
        dismiss();
        return;
    }
    if (!skies_cheat_menu_open()) {
        skies_quick_heal_paint(showing ? &preview : NULL, notice_ticks ? notice : NULL);
    }
}
