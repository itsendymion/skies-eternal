/* Pure field healing arithmetic. Planning never runs a menu action or rolls
 * the game's item consumption chance. */
#include "heal.h"
#include <limits.h>

static int less(int a, int b) { return a < b ? a : b; }

static int missing(const HealMember *m) {
    return m->max_hp - m->hp;
}

int heal_missing(const HealParty *party) {
    int sum = 0;
    for (int i = 0; i < HEAL_PARTY; i++) {
        sum += missing(&party->member[i]);
    }
    return sum;
}

void heal_predict(HealParty *party, HealAction action) {
    HealCure cure;
    if (action.item) {
        cure = party->items[action.kind];
        party->stock[action.kind]--;
    } else {
        cure = party->spells[action.kind];
        party->member[action.caster].mp--;
    }
    for (int i = 0; i < HEAL_PARTY; i++) {
        HealMember *m = &party->member[i];
        if (cure.all || action.target == i) {
            m->hp += less(missing(m), cure.power);
        }
    }
}

static void append(HealPlan *plan, HealAction action) {
    plan->actions[plan->count++] = action;
    heal_predict(&plan->after, action);
}

/* All field spells cost one MP. Prefer useful HP, then remaining MP, then
 * party order. Check the reserve before every cast, even a group heal. */
static int cast(HealPlan *plan, int use_all) {
    const HealParty *party = &plan->after;
    HealAction best = {0};
    int gain = 0, most_mp = 0;
    for (int slot = 0; slot < HEAL_PARTY; slot++) {
        const HealMember *m = &party->member[slot];
        if (m->mp <= (use_all ? 0 : (m->max_mp + 1) / 2)) {
            continue;
        }
        for (int k = 0; k < HEAL_KINDS; k++) {
            HealCure spell = party->spells[k];
            if (!(m->learned & (1 << k)) || !spell.power) {
                continue;
            }
            int target = 0, amount = 0;
            for (int i = 0; i < HEAL_PARTY; i++) {
                int hp = less(missing(&party->member[i]), spell.power);
                if (spell.all) {
                    amount += hp;
                } else if (hp > amount) {
                    amount = hp;
                    target = i;
                }
            }
            if (amount > gain || (amount == gain && m->mp > most_mp)) {
                best = (HealAction){0, k, slot, target};
                gain = amount;
                most_mp = m->mp;
            }
        }
    }
    if (gain) {
        append(plan, best);
    }
    return gain;
}

enum { SACRI, SACRES, SACRUM, SACRULEN };

typedef struct Basket {
    int used[HEAL_KINDS][HEAL_PARTY];
    int cost, count, left;
} Basket;

/* Given the other three crystals, assign Sacri where it restores most.
 * Each target has zero or more full increments and at most one remainder.
 * This maximizes healing for every possible number of Sacri available. */
static void fill(const HealParty *p, Basket *best, Basket basket, const int need[HEAL_PARTY]) {
    int power = p->items[SACRI].power, stock = p->stock[SACRI], remainder[HEAL_PARTY];
    int *used = basket.used[SACRI];
    if (power) {
        for (int i = 0; i < HEAL_PARTY; i++) {
            used[i] = less(stock, need[i] / power);
            stock -= used[i];
            remainder[i] = need[i] % power;
            basket.left -= used[i] * power;
        }
        while (stock > 0) {
            int largest = 0;
            for (int i = 1; i < HEAL_PARTY; i++) {
                if (remainder[i] > remainder[largest]) {
                    largest = i;
                }
            }
            if (!remainder[largest]) {
                break;
            }
            basket.left -= remainder[largest];
            remainder[largest] = 0;
            used[largest]++;
            stock--;
        }
        basket.count += p->stock[SACRI] - stock;
        basket.cost += (p->stock[SACRI] - stock) * p->items[SACRI].price;
    }
    if (basket.left < best->left || (basket.left == best->left &&
        (basket.cost < best->cost || (basket.cost == best->cost && basket.count < best->count)))) {
        *best = basket;
    }
}

/* Enumerate useful Sacres allocations, at most four levels deep. */
static void distribute(const HealParty *p, Basket *best, Basket basket, int *need, int slot, int stock) {
    if (!best->left && basket.cost > best->cost) {
        return;
    }
    HealCure cure = p->items[SACRES];
    if (slot == HEAL_PARTY || !stock || !cure.power) {
        fill(p, best, basket, need);
        return;
    }
    /* Edited tables can make both crystals very weak. If one target
     * can take every remaining point, no other split can improve it. */
    int original = need[slot];
    if (original >= stock * cure.power + p->stock[SACRI] * p->items[SACRI].power) {
        basket.used[SACRES][slot] = stock;
        basket.left -= stock * cure.power;
        basket.count += stock;
        basket.cost += stock * cure.price;
        need[slot] -= stock * cure.power;
        fill(p, best, basket, need);
        need[slot] = original;
        return;
    }
    for (int n = 0;; n++) {
        basket.used[SACRES][slot] = n;
        distribute(p, best, basket, need, slot + 1, stock - n);
        if (n == stock || !need[slot]) {
            break;
        }
        int gain = less(need[slot], cure.power);
        need[slot] -= gain;
        basket.left -= gain;
        basket.count++;
        basket.cost += cure.price;
    }
    need[slot] = original;
}

/* Group healing commutes with every single heal. A full heal can always
 * go to the largest deficit: swapping its target with any smaller deficit
 * leaves the remaining crystals at least as effective. */
static void crystals(HealPlan *plan) {
    const HealParty *p = &plan->after;
    Basket best = {.left = INT_MAX};
    for (int group = 0; group <= p->stock[SACRUM]; group++) {
        int need[HEAL_PARTY];
        Basket basket = {0};
        basket.used[SACRUM][0] = basket.count = group;
        basket.cost = group * p->items[SACRUM].price;
        for (int i = 0; i < HEAL_PARTY; i++) {
            int lost = missing(&p->member[i]);
            need[i] = lost - less(lost, group * p->items[SACRUM].power);
            basket.left += need[i];
        }
        int done = !basket.left || !p->items[SACRUM].power;
        for (int full = 0;; full++) {
            distribute(p, &best, basket, need, 0, p->stock[SACRES]);
            if (!basket.left || full == p->stock[SACRULEN] || !p->items[SACRULEN].power) {
                break;
            }
            int target = 0;
            for (int i = 1; i < HEAL_PARTY; i++) {
                if (need[i] > need[target]) {
                    target = i;
                }
            }
            basket.used[SACRULEN][target]++;
            basket.cost += p->items[SACRULEN].price;
            basket.count++;
            basket.left -= need[target];
            need[target] = 0;
        }
        if (done) {
            break;
        }
    }
    for (int k = HEAL_KINDS - 1; k >= 0; k--) {
        for (int i = 0; i < HEAL_PARTY; i++) {
            for (int n = 0; n < best.used[k][i]; n++) {
                append(plan, (HealAction){1, k, 0, i});
            }
        }
    }
}

void heal_plan(HealPlan *plan, const HealParty *party, int method, int use_all) {
    plan->after = *party;
    plan->count = 0;
    if (method != ITEMS_ONLY) {
        while (cast(plan, use_all)) {
        }
    }
    if (method != MAGIC_ONLY && heal_missing(&plan->after)) {
        crystals(plan);
    }
}
