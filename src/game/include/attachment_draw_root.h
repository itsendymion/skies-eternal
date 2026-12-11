/*
 * AttachmentDrawRoot: what attachment_draw_root points at.
 * The record whose attachment slots actor_draw_attachments is drawing, null outside that draw
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto attachment_draw_root itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_ATTACHMENT_DRAW_ROOT_H
#define SKIES_ATTACHMENT_DRAW_ROOT_H

typedef struct AttachmentDrawRoot {
    unsigned char pad_00[0x84];
    unsigned int child;
    unsigned int child_88;
    unsigned int child_8C;
    unsigned char pad_90[0x4];
    int enabled;
    unsigned char matrix[72];
    int enabled_E0;
    unsigned char matrix_E4[72];
    int enabled_12C;
    unsigned char matrix_130[72];
} AttachmentDrawRoot;

_Static_assert(__builtin_offsetof(AttachmentDrawRoot, child) == 0x84, "attachment_draw_root +0x84");
_Static_assert(__builtin_offsetof(AttachmentDrawRoot, child_88) == 0x88, "attachment_draw_root +0x88");
_Static_assert(__builtin_offsetof(AttachmentDrawRoot, child_8C) == 0x8C, "attachment_draw_root +0x8C");
_Static_assert(__builtin_offsetof(AttachmentDrawRoot, enabled) == 0x94, "attachment_draw_root +0x94");
_Static_assert(__builtin_offsetof(AttachmentDrawRoot, matrix) == 0x98, "attachment_draw_root +0x98");
_Static_assert(__builtin_offsetof(AttachmentDrawRoot, enabled_E0) == 0xE0, "attachment_draw_root +0xE0");
_Static_assert(__builtin_offsetof(AttachmentDrawRoot, matrix_E4) == 0xE4, "attachment_draw_root +0xE4");
_Static_assert(__builtin_offsetof(AttachmentDrawRoot, enabled_12C) == 0x12C, "attachment_draw_root +0x12C");
_Static_assert(__builtin_offsetof(AttachmentDrawRoot, matrix_130) == 0x130, "attachment_draw_root +0x130");

#endif
