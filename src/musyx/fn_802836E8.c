/*
 * Override for src/matching/fn_802836E8.c (MusyX hwSetMesgCallback): takes and stores
 * the callback as a function pointer. Retail declares the slot (lbl_80347D90) and the
 * argument as int; on the host the slot holds an 8-byte pointer (its declared type in
 * fn_8027EFAC), so storing an int kept only the low half of the callback's address.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Installs the callback salSynthSendMessage (fn_8027EFAC) passes voice messages to.
 */

typedef unsigned int u32;

typedef int (*Fn8027EFACCallback)(u32 value, u32 field);

extern Fn8027EFACCallback lbl_80347D90;

void fn_802836E8(Fn8027EFACCallback value) {
    lbl_80347D90 = value;
}
