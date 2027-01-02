#include "heal.h"
#include <stdio.h>
#include <string.h>

static int errors;
#define CHECK(test) do { if (!(test)) { fprintf(stderr, "line %d: %s\n", __LINE__, #test); errors++; } } while (0)

/* Independent brute force over small bags. Try every target, or skip the
 * crystal, with no assumptions about the best order or the game's prices. */
static int least, fewest, best;
static void search(HealParty party, int k, int cost, int count) {
    while (k < 4 && !party.stock[k]) {
        k++;
    }
    if (k == 4) {
        int left = heal_missing(&party);
        if (left < best || (left == best && (cost < least || (cost == least && count < fewest)))) {
            best = left;
            least = cost;
            fewest = count;
        }
        return;
    }
    search(party, k + 1, cost, count);
    for (int i = 0; i < (party.items[k].all ? 1 : 4); i++) {
        HealParty next = party;
        heal_predict(&next, (HealAction){1, k, 0, i});
        search(next, k, cost + party.items[k].price, count + 1);
    }
}

int main(void) {
    HealParty p = {0};
    HealPlan plan;
    p.spells[0] = (HealCure){500, 0, 0};
    p.spells[1] = (HealCure){1000, 0, 0};
    p.spells[2] = (HealCure){1000, 1, 0};
    p.spells[3] = (HealCure){9999, 0, 0};
    p.items[0] = (HealCure){500, 0, 20};
    p.items[1] = (HealCure){1000, 0, 60};
    p.items[2] = (HealCure){1000, 1, 600};
    p.items[3] = (HealCure){9999, 0, 200};
    p.member[0] = (HealMember){3, 1000, 1000, 3, 5, 15, "Drachma"};
    p.member[1] = (HealMember){0, 1000, 1000, 2, 3, 15, "Vyse"};
    heal_plan(&plan, &p, MAGIC_FIRST, 0);
    CHECK(!plan.count);
    p.member[0].hp = 10;
    p.member[1].hp = 50;
    p.stock[0] = 1;
    HealParty before = p;
    heal_plan(&plan, &p, MAGIC_ONLY, 0);
    CHECK(!plan.count);
    heal_plan(&plan, &p, MAGIC_FIRST, 0);
    CHECK(plan.count == 1 && plan.actions[0].item && plan.after.stock[0] == 0);
    CHECK(heal_missing(&plan.after) == 1440);
    heal_plan(&plan, &p, MAGIC_ONLY, 1);
    CHECK(plan.count == 1 && plan.actions[0].kind == 2 && plan.actions[0].caster == 0);
    CHECK(!heal_missing(&plan.after) && plan.after.member[0].mp == 2 && plan.after.stock[0] == 1);
    CHECK(!memcmp(&before, &p, sizeof(p)));

    p.member[0].learned = p.member[1].learned = 1;
    p.member[0].mp = 4;
    p.member[1].mp = 3;
    heal_plan(&plan, &p, MAGIC_FIRST, 0);
    CHECK(plan.count == 3 && plan.actions[0].caster == 0 && plan.actions[1].caster == 1);
    CHECK(plan.actions[2].item && plan.after.member[1].mp == 2);
    p.member[1].mp = 4;
    heal_plan(&plan, &p, MAGIC_ONLY, 0);
    CHECK(plan.actions[0].caster == 0 && plan.actions[1].caster == 1);
    p.member[0].learned = p.member[1].learned = 0;
    heal_plan(&plan, &p, MAGIC_ONLY, 1);
    CHECK(!plan.count);
    p.stock[0] = 4;
    p.stock[1] = 2;
    p.stock[2] = 1;
    heal_plan(&plan, &p, ITEMS_ONLY, 0);
    CHECK(!heal_missing(&plan.after) && plan.after.stock[0] == 0 && plan.after.stock[2] == 1);

    for (int sample = 0; sample < 160; sample++) {
        for (int i = 0; i < 4; i++) {
            p.member[i].max_hp = 4000;
            p.member[i].hp = 4000 - (sample * (i + 2) * 73 + i * 947) % 4000;
            p.stock[i] = (sample >> i) % (i < 2 ? 3 : 2);
            p.items[i].price = (sample * (17 + i) + i * 3) % 100;
        }
        p.items[0].power = 137 + sample * 3;
        p.items[1].power = 1300 - sample * 7;
        p.items[2].power = 43 + sample * 12;
        best = 99999;
        search(p, 0, 0, 0);
        heal_plan(&plan, &p, ITEMS_ONLY, 0);
        int cost = 0;
        for (int i = 0; i < 4; i++) {
            CHECK(plan.after.stock[i] >= 0 && plan.after.member[i].mp == p.member[i].mp);
            cost += (p.stock[i] - plan.after.stock[i]) * p.items[i].price;
        }
        CHECK(heal_missing(&plan.after) == best && cost == least && plan.count == fewest);
    }
    for (int i = 0; i < 4; i++) {
        p.member[i].hp = 1;
        p.member[i].max_hp = 9999;
        p.stock[i] = i == 3 ? 0 : 99;
        p.items[i].power = 1;
    }
    heal_plan(&plan, &p, ITEMS_ONLY, 0);
    CHECK(plan.count == 297 && heal_missing(&plan.after) == 4 * 9998 - 594);
    printf("Quick Heal: %d failed\n", errors);
    return errors != 0;
}
