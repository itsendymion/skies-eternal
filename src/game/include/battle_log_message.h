/*
 * BattleLogMessage: what battle_log_message points at.
 * The battle log's message record, or null while nothing shows; its 16-character text at +0x0B
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto battle_log_message itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_BATTLE_LOG_MESSAGE_H
#define SKIES_BATTLE_LOG_MESSAGE_H

typedef struct BattleLogMessage {
    short state_00;
    unsigned char pad_02[0x2];
    short action;
    short target;
    short timer;
    unsigned char flag_0A;
    char message[17];
} BattleLogMessage;

_Static_assert(__builtin_offsetof(BattleLogMessage, state_00) == 0x0, "battle_log_message +0x0");
_Static_assert(__builtin_offsetof(BattleLogMessage, action) == 0x4, "battle_log_message +0x4");
_Static_assert(__builtin_offsetof(BattleLogMessage, target) == 0x6, "battle_log_message +0x6");
_Static_assert(__builtin_offsetof(BattleLogMessage, timer) == 0x8, "battle_log_message +0x8");
_Static_assert(__builtin_offsetof(BattleLogMessage, flag_0A) == 0xA, "battle_log_message +0xA");
_Static_assert(__builtin_offsetof(BattleLogMessage, message) == 0xB, "battle_log_message +0xB");

#endif
