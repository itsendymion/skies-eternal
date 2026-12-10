/*
 * MusyX sound banks in host byte order (src/formats/musyx_data.c), for the sound
 * manager's bank loader (override sound_bank_complete_load).
 *
 * The game loads each bank ("<name>.info") whole into a heap block and hands its
 * parts to MusyX's sndPushGroup (fn_8027B758). MusyX is decomp C compiled for the
 * host, so it reads the bank's headers and tables natively: on a little-endian host
 * they must be in host order before the push. Plan section 5.3 ("Byte order of disc
 * data"): one swap point per disc format, at the load boundary, in place. Sample
 * payloads (the separate ".samp" buffer, uploaded to ARAM for the DSP) stay
 * big-endian.
 *
 * Only plain C types here: the header is included both by overrides (with the decomp
 * prelude and their own typedefs) and by the runtime (with aurora's).
 */

#ifndef SKIES_OVERRIDE_MUSYX_DATA_H
#define SKIES_OVERRIDE_MUSYX_DATA_H

/*
 * Puts the bank `file` of `length` bytes (the file's length on the disc, not its
 * rounded allocation) into host byte order, in place. A file already converted (the
 * same block, length and converted header) is left alone, so a second call is
 * harmless. Fields outside `length` are never touched; a malformed structure is
 * logged and skipped. Game thread only.
 */
void skies_musyx_bank_to_host(void *file, unsigned int length);

#endif
