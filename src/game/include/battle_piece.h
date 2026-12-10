/*
 * The battle grid piece (docs/decisions/0010-battle-objects-and-data.md, "Private
 * payloads"): the 0xD4-byte record battle_board_create_grid_piece allocates for each of the twelve
 * battle slots and hangs off slot 0 of the slot's piece task (battle_piece_tasks[index]).
 *
 * It is private to the battle units that create and read it, so decision 0010 sizes it
 * by sizeof. The shape chosen is retail's: about 140 units read it, nearly all through
 * scalar views at retail offsets (+0x3C, +0x44..+0x4A, +0x50 and the path bytes
 * +0x14..+0x19 most of all), and only two words hold addresses, so keeping every
 * scalar where those views put it and storing the two addresses as guest addresses
 * (decision 0008, guest.h) leaves the scalar views correct as they are. Only the units
 * that declare a pointer at +0x08 or +0x10 need an override:
 *   +0x08  the slot's battle member (battle_members[index], a MEM1 block): battle_board_create_grid_piece
 *          stores it; battle_piece_can_reach, battle_board_find_adjacent_cell, battle_piece_touches, battle_party_command_dispatch and
 *          battle_slot_task_choose_action read it.
 *   +0x10  the piece task's next callback, a retail function (guest address of
 *          battle_piece_task_idle, battle_party_command_dispatch, battle_slot_task_choose_action, battle_slot_callback_routing ...): battle_phase_start_acting_slot,
 *          battle_pieces_idle_all_except and battle_slots_route_all_except store it; battle_piece_task_wait_then_callback installs it into the
 *          task (a host function pointer, through HOST()) and clears it; battle_piece_task_idle
 *          and battle_piece_task_start_command test it. battle_board_create_grid_piece clears it (`state_10 = 0`).
 *
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md);
 * Decision 0008; Decision 0010.
 */

#ifndef SKIES_OVERRIDE_BATTLE_PIECE_H
#define SKIES_OVERRIDE_BATTLE_PIECE_H

#include "guest.h"

typedef struct BattlePiece {
    short index_00;             /* the battle slot */
    short kind_02;              /* battle_slot_characters[index] */
    unsigned int flags_04;
    GuestPtr member_08;         /* the slot's battle member (battle_data.h) */
    signed char x_0C;           /* grid cell */
    signed char y_0D;
    signed char previous_x_0E;
    signed char previous_y_0F;
    GuestPtr callback_10;       /* next task callback, a retail function, or 0 */
    unsigned char bytes_14[0x28]; /* path: count +0x14, cursor +0x15, pairs from +0x17 */
    int result_3C;              /* damage / result value */
    int value_40;
    short values_44[4];         /* result halfwords +0x44..+0x4A */
    unsigned int word_4C;
    unsigned char state_50;
    unsigned char bytes_51[0x83]; /* +0x53: the 11x11 reach grid */
} BattlePiece;

_Static_assert(sizeof(BattlePiece) == 0xD4, "the grid piece keeps retail's 0xD4 bytes");
_Static_assert(__builtin_offsetof(BattlePiece, member_08) == 0x08, "member at retail +0x08");
_Static_assert(__builtin_offsetof(BattlePiece, x_0C) == 0x0C, "cell at retail +0x0C");
_Static_assert(__builtin_offsetof(BattlePiece, callback_10) == 0x10, "callback at retail +0x10");
_Static_assert(__builtin_offsetof(BattlePiece, result_3C) == 0x3C, "result at retail +0x3C");
_Static_assert(__builtin_offsetof(BattlePiece, values_44) == 0x44, "halfwords at retail +0x44");
_Static_assert(__builtin_offsetof(BattlePiece, state_50) == 0x50, "state byte at retail +0x50");

#endif
