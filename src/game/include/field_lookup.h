/*
 * The field data registry on the host (field_data_registry): one node per field data file
 * (map, object set or player model, all .mld model files) that field_data_register
 * registers before the file is requested. The publish step (field_data_publish_read,
 * field_data_publish_memory, field_data_load_sync) stores the loaded file in the node once its records are
 * set up, and the registry units walk the list to find a file by name, by block or
 * by record key, and to rebuild the 0x10000-entry record index field_record_index.
 *
 * Retail allocates a node as 0x34 bytes, and each unit describes it with its own
 * struct: some with pointers, some with padding at retail offsets (the request
 * owner at +0x08 is an int in one and a pointer in another). Nodes are private to
 * these units (callers only get a node back to test it, or read its file and
 * request words, which keep their order), so the host gives them one layout with
 * real pointers and allocates them at host size. It is the natural LP64 layout of
 * retail's fields, which the units that already agree on it (field_data_release_path,
 * named_file_take_if_loaded, field_data_registry_drain) read unchanged.
 *
 * The record index field_record_index keeps retail's size (0x10000 four-byte slots, the
 * 0x40000 the units allocate and clear): each slot holds the guest address
 * (guest.h) of a 0x68-byte record in a loaded file, or 0.
 *
 * Only plain C types here: the header is included by overrides with their own
 * typedefs.
 */

#ifndef SKIES_OVERRIDE_FIELD_LOOKUP_H
#define SKIES_OVERRIDE_FIELD_LOOKUP_H

#include "guest.h"

typedef struct LookupNode {
    int id_00;          /* the id the file was requested with; 0x7FFF for none */
    void *block_04;     /* the published file (its header), or 0 */
    void *pending_08;   /* the request owner's handle while the file loads */
    char key_0C[0x20];  /* the file's basename */
    int mode_2C;
    struct LookupNode *next_30;
} LookupNode;

/* field_data_release_path and named_file_take_if_loaded read the node through their own structs, which give
 * these offsets on an LP64 host. */
_Static_assert(__builtin_offsetof(LookupNode, block_04) == 8, "file after the id, pointer-aligned");
_Static_assert(__builtin_offsetof(LookupNode, pending_08) == 0x10, "request after the file");
_Static_assert(__builtin_offsetof(LookupNode, key_0C) == 0x18, "name after the request");
_Static_assert(__builtin_offsetof(LookupNode, next_30) == 0x40, "link after the name and mode");

extern LookupNode *field_data_registry;

/* The record index: 0x10000 guest addresses of records, keyed by record number. */
extern GuestPtr *field_record_index;

#endif
