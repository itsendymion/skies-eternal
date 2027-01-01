#ifndef SKIES_AUTO_ADVANCE_H
#define SKIES_AUTO_ADVANCE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Port-owned state. The one field message window keeps its original layout. */
int skies_auto_dialogue_set(const char *speed);
int skies_auto_dialogue_enabled(void);
void skies_auto_dialogue_reset(void);
void skies_auto_dialogue_input(int blocked, int down);
int skies_auto_dialogue_wait(unsigned int flags, unsigned int characters);
/* 0 outside a countdown, -1 while paused, otherwise the fraction of time left. */
float skies_auto_dialogue_progress(void);

/* Unmapped shortcuts (dialogue_log.cpp) and frame-exact confirmations (pad.c). */
int skies_auto_dialogue_shortcut(void);
int skies_pad_dialogue_confirm(int due);

#ifdef __cplusplus
}
#endif
#endif
