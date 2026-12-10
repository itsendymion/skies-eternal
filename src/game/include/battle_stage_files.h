/*
 * battle_stage_files: the files the field reads ahead for the next battle's stage.
 *
 * battle_shared_state_init_for_index (game_over.c) sets the count to 3 and names the
 * files: the stage's .sml and .sst and the status icon model, stsicon.mld. The field's
 * encounter scheduler (effect_children.c) requests them, keeps each request in pending
 * and each file, once read, in owned, by the same index. The battle then takes them
 * over: battle_shared_buffers_load (stage_effects.c) owned[0] and owned[1], and
 * battle_shared_model_load (status_window.c) owned[2]; what is left is freed by
 * battle_shared_state_release_entries.
 *
 * Host layout: the tables hold host pointers, so owned starts at host +0x408 (retail
 * +0x404) and pending at +0x508 (retail +0x484), as effect_children.c asserts.
 */

#ifndef SKIES_BATTLE_STAGE_FILES_H
#define SKIES_BATTLE_STAGE_FILES_H

typedef struct BattleStageFiles {
    short count;                        /* +0x000 how many files are read ahead (3) */
    char names[3][0x20];                /* +0x002 the .sml, the .sst and the status icon model */
    char pad_062[0x3A2];
    void *owned[32];                    /* retail +0x404: each file once read */
    void *pending[32];                  /* retail +0x484: each file's read request */
} BattleStageFiles;

_Static_assert(__builtin_offsetof(BattleStageFiles, owned) == 0x408, "the read files are host +0x408 (retail +0x404)");
_Static_assert(__builtin_offsetof(BattleStageFiles, pending) == 0x508, "the requests are host +0x508 (retail +0x484)");

#endif
