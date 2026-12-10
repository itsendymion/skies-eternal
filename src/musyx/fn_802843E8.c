/*
 * Override for src/matching/fn_802843E8.c (MusyX: install the allocation hooks):
 * the hooks are host function pointers. Retail copies the caller's pair as two
 * ints into lbl_80347DBC and lbl_80347DC0, which fn_802855BC (malloc) and
 * fn_802855E4 (free) then call; the host keeps the pair whole in lbl_80347DBC,
 * laid out as two pointers (config/data_layouts.json).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 */

typedef struct HookPair {
    void *(*allocate)(unsigned int size);
    void (*release)(void *memory);
} HookPair;

extern HookPair lbl_80347DBC;

void fn_802843E8(HookPair *hooks)
{
    lbl_80347DBC = *hooks;
}
