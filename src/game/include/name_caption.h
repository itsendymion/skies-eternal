/*
 * The name caption task's payload (task slot 0 of ship_name_caption). ship_name_caption_create_task creates
 * it, ship_name_caption_set_hidden / ship_name_caption_set_side / ship_name_caption_set_text set its fields, and ship_name_caption_task and
 * ship_name_caption_draw_frame read them. Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Retail allocates 8 bytes: the hidden flag (+0), the side byte (+2) and the text
 * pointer (+4). Only these six units touch it, so it takes the host layout and is
 * allocated at its sizeof (decision 0010's rule for private payloads). The text stays
 * a host pointer: its six callers (ship_command_menu_option, ship_command_menu_skill, ship_party_member_show_name, ship_command_menu_special_move,
 * ship_command_menu_item, ship_command_entry_menu) pass strings that may be anywhere in host memory, which a
 * guest address cannot name. The two bytes keep their retail offsets.
 */

#ifndef SKIES_OVERRIDE_NAME_CAPTION_H
#define SKIES_OVERRIDE_NAME_CAPTION_H

typedef struct NameCaption {
    unsigned char hidden_00;     /* retail +0x00: 1 hides the caption */
    unsigned char pad_01;
    signed char side_02;         /* retail +0x02: 1 puts it 100 units higher */
    unsigned char pad_03;
    const char *text_08;         /* retail +0x04 */
} NameCaption;

_Static_assert(__builtin_offsetof(NameCaption, side_02) == 0x02, "the side byte keeps retail +0x02");
_Static_assert(sizeof(NameCaption) == 0x10, "the host payload is 0x10 bytes");

#endif
