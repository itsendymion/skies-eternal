/*
 * A battle slot's command record: battle_command_records[12], 0x20 bytes each, retail
 * layout. The command menus and the enemy AI (battle_ai_assign_enemy_command) fill it;
 * battle_phase_build_turn_order orders the round by it and battle_action_dispatch plays
 * it. The kinds at +0x00 are battle_access.h's BATTLE_COMMAND_* (docs/game/battles.md,
 * "The seven commands").
 */

#ifndef SKIES_BATTLE_COMMAND_H
#define SKIES_BATTLE_COMMAND_H

typedef struct BattleCommandRecord {
    int kind;                           /* +0x000 BATTLE_COMMAND_* (battle_access.h) */
    signed char target;                 /* +0x004 the target slot (battle_command_target) */
    unsigned char handler_05;           /* +0x005 */
    short value;                        /* +0x006 the move, spell or item (battle_command_value, battle_enemy_move_name) */
    signed char result_08;              /* +0x008 */
    signed char reaction_09;            /* +0x009 */
    unsigned char linked_0A;            /* +0x00A */
    signed char target_0B;              /* +0x00B */
    unsigned char flag_0C;              /* +0x00C */
    unsigned char field_0D;             /* +0x00D */
    unsigned char field_0E;             /* +0x00E */
    unsigned char pad_0F;
    int prior_kind;                     /* +0x010 */
    signed char prior_target;           /* +0x014 */
    unsigned char pad_15;
    short prior_value;                  /* +0x016 */
    signed char menu_target_18;         /* +0x018 the target menu preselects it for magic and S-moves (battle_slot_refund_pending_cost's state 0, the target menu task); the only named write is board_ai's clear at piece set-up */
    unsigned char pad_19;
    short item_value;                   /* +0x01A */
    signed char item_target;            /* +0x01C */
    unsigned char pad_1D[3];
} BattleCommandRecord;

_Static_assert(sizeof(BattleCommandRecord) == 0x20, "a command record keeps retail's 0x20 bytes");

#endif
