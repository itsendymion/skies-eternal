/*
 * A map object's animated-texture actor (modlight_object_task's task: map_object_texture_setup sets it up,
 * map_object_step_texture steps it each frame, map_object_step_colour_keys and map_object_take_textures are their helpers,
 * route_task_release_models releases it).
 *
 * The actor is the task's 0x270-byte payload, which keeps its retail layout (decision
 * 0009, config/object_layouts.json), so its address slots hold guest addresses
 * (decision 0008, guest.h): the model (+0xE4), motion (+0xE8), texture list (+0x100),
 * texture resource (+0x1AC, the slot handle texture_slot_acquire returns), animation state
 * (+0x1B0, texture_slot_allocate_placeholder's block), field record (+0x1C8), and the three tables the
 * record's commands give (+0x25C alpha keys, +0x260 animation data, +0x264 colour
 * keys). The field record's parameter list (+0x10), chunk list (+0x1C) and texture
 * list (+0x20) words are guest addresses too (model_data.h).
 *
 * The record's parameter list is {u32 count; u32 words[count]}. These objects keep
 * twelve parameter words (+0x04..+0x30: the texture size at +0x28/+0x2C, the motion
 * duration at +0x30) and their commands {s16 length; s16 key; u32 words[length]} from
 * +0x34. src/formats/model_data.c looks for commands only from +0x24, so for these
 * lists it converts every word as a word: each retail halfword sits at offset ^ 2 and
 * each byte at offset ^ 3 within its word, in the command headers as in their
 * payloads. The views below declare the fields where that puts them.
 *
 * Port rule: preserve retail ABI and data assumptions (Endianness and
 * serialized data; see docs/override-changes.md); Decision 0008; Decision 0009.
 */

#ifndef SKIES_OVERRIDE_ANIM_TEXTURE_H
#define SKIES_OVERRIDE_ANIM_TEXTURE_H

#include "guest.h"

/* The actor payload, with the fields these units touch at their retail offsets. */
typedef struct AnimTextureActor {
    unsigned char pad_000[0x1C];
    float alpha_01C;            /* current alpha */
    float colour_020[3];        /* current colour */
    unsigned char pad_02C[0xB8];
    GuestPtr model_0E4;
    GuestPtr motion_0E8;
    unsigned char pad_0EC[0x14];
    GuestPtr textures_100;      /* texture list {GuestPtr entries; u32 count} */
    unsigned char pad_104[0x84];
    int flags_188;              /* 1 animation, 2 alpha, 4 colour, 8 texture range */
    unsigned char pad_18C[0x20];
    GuestPtr resource_1AC;      /* texture_slot_acquire's slot handle (host layout) */
    GuestPtr animation_1B0;     /* texture_slot_allocate_placeholder's state (host layout) */
    unsigned char pad_1B4[0x14];
    GuestPtr record_1C8;        /* the object's field record */
    unsigned char pad_1CC[0x30];
    short alpha_index_1FC;
    short alpha_phase_1FE;
    short colour_index_200;
    short colour_phase_202;
    short range_mode_204;
    short range_first_206;
    short range_second_208;
    unsigned char pad_20A[0x42];
    float alpha_target_24C;
    float colour_target_250[3];
    GuestPtr alpha_keys_25C;    /* AnimTextureAlphaTable */
    GuestPtr animation_data_260; /* AnimTextureFrames */
    GuestPtr colour_keys_264;   /* AnimTextureColourTable */
} AnimTextureActor;

_Static_assert(__builtin_offsetof(AnimTextureActor, alpha_01C) == 0x01C, "actor +0x1C keeps its retail offset");
_Static_assert(__builtin_offsetof(AnimTextureActor, model_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(AnimTextureActor, motion_0E8) == 0x0E8, "actor motion slot is retail +0xE8");
_Static_assert(__builtin_offsetof(AnimTextureActor, textures_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(AnimTextureActor, flags_188) == 0x188, "actor +0x188 keeps its retail offset");
_Static_assert(__builtin_offsetof(AnimTextureActor, resource_1AC) == 0x1AC, "actor resource slot is retail +0x1AC");
_Static_assert(__builtin_offsetof(AnimTextureActor, animation_1B0) == 0x1B0, "actor animation state slot is retail +0x1B0");
_Static_assert(__builtin_offsetof(AnimTextureActor, record_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(AnimTextureActor, alpha_index_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(AnimTextureActor, range_second_208) == 0x208, "actor +0x208 keeps its retail offset");
_Static_assert(__builtin_offsetof(AnimTextureActor, alpha_target_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(AnimTextureActor, alpha_keys_25C) == 0x25C, "actor alpha table slot is retail +0x25C");
_Static_assert(__builtin_offsetof(AnimTextureActor, colour_keys_264) == 0x264, "actor colour table slot is retail +0x264");
_Static_assert(sizeof(AnimTextureActor) <= 0x270, "the actor payload is 0x270 bytes");

/* The field record's words these units read (model_data.c's 0x68-byte record). */
typedef struct AnimTextureRecord {
    unsigned char pad_00[0x10];
    GuestPtr parameters_10;     /* AnimTextureParameters */
    unsigned char pad_14[8];
    GuestPtr chunks_1C;         /* {s32 count; u32 items[count]} */
    GuestPtr textures_20;       /* texture list {GuestPtr entries; u32 count} */
} AnimTextureRecord;

_Static_assert(__builtin_offsetof(AnimTextureRecord, parameters_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(AnimTextureRecord, chunks_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(AnimTextureRecord, textures_20) == 0x20, "record texture list is retail +0x20");

/* A command header; its retail halfwords length (+0x00) and key (+0x02) sit at
 * offset ^ 2. */
typedef struct AnimTextureCommand {
    short key_02;
    short length_00;
} AnimTextureCommand;

_Static_assert(__builtin_offsetof(AnimTextureCommand, length_00) == 0x02,
               "retail halfwords sit at offset ^ 2 in host order");

typedef struct AnimTextureParameters {
    unsigned int count_00;
    unsigned int words_04[9];
    int width_28;
    int height_2C;
    int duration_30;
    AnimTextureCommand commands_34[1];
} AnimTextureParameters;

_Static_assert(__builtin_offsetof(AnimTextureParameters, width_28) == 0x28, "parameter word at retail +0x28");
_Static_assert(__builtin_offsetof(AnimTextureParameters, commands_34) == 0x34, "commands from retail +0x34");

/* Command 2's payload: retail {s16 count; s16; entries}, the entries passed on to
 * keyframe_animation_start (which reads them in host order by words). */
typedef struct AnimTextureFrames {
    short pad_02;
    short count_00;
} AnimTextureFrames;

_Static_assert(__builtin_offsetof(AnimTextureFrames, count_00) == 0x02,
               "retail halfwords sit at offset ^ 2 in host order");

/* Command 3's payload, the alpha keys: retail {u8 count; u8 alpha; s16; then
 * {s16 alpha; s16 frames}[count]} from +0x04. */
typedef struct AnimTextureAlphaKey {
    short frames_02;
    short alpha_00;
} AnimTextureAlphaKey;

typedef struct AnimTextureAlphaTable {
    unsigned char pad_03[2];
    unsigned char alpha_01;
    unsigned char count_00;
    AnimTextureAlphaKey keys_04[1];
} AnimTextureAlphaTable;

_Static_assert(__builtin_offsetof(AnimTextureAlphaKey, alpha_00) == 0x02 &&
                   __builtin_offsetof(AnimTextureAlphaTable, count_00) == 0x03 &&
                   __builtin_offsetof(AnimTextureAlphaTable, alpha_01) == 0x02 &&
                   __builtin_offsetof(AnimTextureAlphaTable, keys_04) == 0x04,
               "retail bytes sit at offset ^ 3 and halfwords at offset ^ 2 in host order");

/* Command 4's payload, the colour keys: retail {u8 tag; u8 red, green, blue; s16
 * count; s16} then {u8 tag; u8 red, green, blue; s32 duration}[count] from +0x08. */
typedef struct AnimTextureColourKey {
    unsigned char blue_03;
    unsigned char green_02;
    unsigned char red_01;
    unsigned char tag_00;
    int duration_04;
} AnimTextureColourKey;

typedef struct AnimTextureColourTable {
    unsigned char blue_03;
    unsigned char green_02;
    unsigned char red_01;
    unsigned char tag_00;
    short field_06;
    short count_04;
    AnimTextureColourKey keys_08[1];
} AnimTextureColourTable;

_Static_assert(__builtin_offsetof(AnimTextureColourKey, red_01) == 0x02 &&
                   __builtin_offsetof(AnimTextureColourKey, duration_04) == 0x04 &&
                   __builtin_offsetof(AnimTextureColourTable, count_04) == 0x06 &&
                   __builtin_offsetof(AnimTextureColourTable, keys_08) == 0x08,
               "retail bytes sit at offset ^ 3 and halfwords at offset ^ 2 in host order");

/* Command 5's payload, the texture range: retail {s16 first; s16 second}. */
typedef struct AnimTextureRange {
    short second_02;
    short first_00;
} AnimTextureRange;

_Static_assert(__builtin_offsetof(AnimTextureRange, first_00) == 0x02,
               "retail halfwords sit at offset ^ 2 in host order");

#endif
