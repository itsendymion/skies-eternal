typedef unsigned int u32;

extern void fn_8026C48C(void *arg0, u32 arg1, u32 arg2);

/*
 * synthKeyStateUpdate: queue a voice's event job.
 *
 * Game: MusyX's MIDI controller and macro code call it when a voice's key state changes.
 * In: arg0, the voice.
 * Out: none (MusyX's synth.c declares it void; no caller reads a result).
 * Side effects: synthAddJob(voice, SYNTH_JOBTYPE_EVENT, 0) (fn_8026C48C).
 * Confirmed: read from code and MusyX's synth.c; it returned synthAddJob's result, which is
 *   defined void, until tools/port/voidresult.py flagged it (2026-11-16).
 */
void fn_8026C684(void *arg0) {
    fn_8026C48C(arg0, 2, 0);
}
