/* Quick Heal uses party positions throughout. Only the game adapter translates them
 * to character IDs. No pointers into the live game survive a preview. */
#ifndef SKIES_HEAL_H
#define SKIES_HEAL_H

enum { HEAL_PARTY = 4, HEAL_KINDS = 4, HEAL_CRYSTAL = 240, HEAL_SPELL = 6 };
enum HealMethod { MAGIC_ONLY, ITEMS_ONLY, MAGIC_FIRST, HEAL_METHODS };

typedef struct HealMember {
    int id, hp, max_hp, mp, max_mp, learned;
    char name[12];
} HealMember;

typedef struct HealCure {
    int power, all, price;
} HealCure;

typedef struct HealParty {
    HealMember member[HEAL_PARTY];
    HealCure spells[HEAL_KINDS], items[HEAL_KINDS];
    int stock[HEAL_KINDS];
} HealParty;

typedef struct HealAction {
    unsigned char item, kind, caster, target;
} HealAction;

typedef struct HealPlan {
    HealParty after;
    int count;
    /* One action per MP or crystal at most. Both are signed bytes in the save. */
    HealAction actions[127 * (HEAL_PARTY + HEAL_KINDS)];
} HealPlan;

typedef struct HealPreview {
    HealParty before;
    HealPlan plan;
    int method, use_all, row;
} HealPreview;

int heal_missing(const HealParty *party);
void heal_plan(HealPlan *plan, const HealParty *party, int method, int use_all);
void heal_predict(HealParty *party, HealAction action);
void skies_quick_heal_paint(const HealPreview *preview, const char *notice);

#endif
