# 0008: One shared object per retail label, and guest addresses in 32-bit slots

Status: accepted (2026-10-03)

The first boot runs showed two hazards that 0003 and 0005 did not cover.

## Per-file copies of a translation unit's private state

The decomp splits each retail translation unit into one file per function. A file
that needs the unit's private state declares it `static` again, so the matching
build reproduces retail's section layout: fn_801D722C declares the pad records,
and ten files each declare the sound manager's 0xBF0-byte state block. Other files
reach the same objects through `extern`. Retail has one object. A host build gives
every defining file a copy of its own, and the externs bind to another.

**Decision:** the `shared-state` transform (decision 0004) turns every mutable
file-scope `static` retail label in a decomp unit into an `extern` declaration.
The one definition then comes from the retail data (0005), initial value included:

- a label that `symbols.txt` lists keeps its usual definition: the image, or its own
  layout;
- a label inside a larger zero-initialized `symbols.txt` object, which the decomp
  names by address (the reverb settings `lbl_80314E50` inside the sound manager's
  `lbl_80314B80`), sits at its retail place in the image when the containing object
  keeps retail's layout. Otherwise it gets zeroed storage of its own.

Constant tables stay as private copies, since nobody writes them. Labels with a
non-zero initializer that `symbols.txt` does not list stay `static`.

## Pointers in 32-bit slots of retail-layout records

Some records are shared between units that disagree about their types. In the sound
manager's block, one file declares a track's first field `void *` and another
declares it `u8 pad[0x10]`, and three units index the block from its base by retail
offsets. No single host layout satisfies all of them, so the block keeps retail's
layout (curated in `config/data_layouts.json`). A record field that holds a
pointer is then 4 bytes, too small for a host pointer.

**Decision:** an override keeps such a field as a **guest address**, a 32-bit
stand-in for the pointer (`src/game/include/guest.h`, `src/formats/retail_data.c`):

- a block in MEM1 becomes 0x90000000 plus its offset in MEM1;
- retail data and retail functions become their retail addresses;
- 0 is NULL both ways;
- converting a host address outside these ranges stops the game with a message.

The conversion is stateless, needs no table to keep in step with allocations, and a
slot reads in a debugger like it would on the console. Overrides that store into or
load from these slots use `GUEST()` and `HOST()`. Units that only touch the scalar
fields compile unchanged. Plan section 5.3 anticipated this ("where a 4-byte slot
cannot hold a host pointer"). Records whose units all agree on one host layout
still get that host layout through 0005 and need neither.

Objects the SDK owns inside such a record keep their retail size. MusyX's aux
effect work areas (reverb, chorus) are an example: they hold pointers and outgrow
their slots. Their host state lives in a side table keyed by the record's address.
The DVD bridge treats `DVDFileInfo` the same way.
