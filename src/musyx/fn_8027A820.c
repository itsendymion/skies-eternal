typedef unsigned char u8;

typedef struct Record {
    u8 field_00;
    u8 active_01;
} Record;

typedef unsigned int u32;

extern u32 fn_8027A5B4(Record* record);

/*
 * adsrSetup: start an envelope from its first stage.
 *
 * Game: MusyX's voice code (hw_dspctrl.c) sets up a voice's volume envelope and deactivates
 *   the voice when this reports it already finished.
 * In: record, the envelope.
 * Out: adsrHandle's result (fn_8027A5B4): nonzero when the envelope is done.
 * Side effects: clears the record's active byte (+0x01), then as fn_8027A5B4.
 * Confirmed: retail tail-calls fn_8027A5B4, so its r3 is the result; MusyX's synth.h declares
 *   `u32 adsrSetup(ADSR_VARS *)` and hw_dspctrl.c tests it. The copy was declared void and
 *   returned it only while the host compiler made the same tail call; it returns it outright
 *   since the function trace build (docs/lessons-learned.md, "Host runtime and aurora";
 *   2026-11-16).
 */
u32 fn_8027A820(Record* record) {
    record->active_01 = 0;
    return fn_8027A5B4(record);
}
