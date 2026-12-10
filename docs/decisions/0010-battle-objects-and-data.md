# 0010: Battle objects and battle data

Status: accepted (2026-10-05)

The battle engine runs on the field engine's scheduler (decision 0009), with its
own objects, globals and disc files. A survey of the battle boot path, from
fn_8000A118 to the phase handlers in `lbl_802DAE50`, found the same split as in the
field: some objects are sized and indexed by retail, so they keep retail layout,
and others are private to a few units that agree on a host shape.

## Retail layout, with guest addresses in pointer slots (decision 0008)

- **Battle member, 0x114 bytes** (`lbl_80309DE4`). fn_80077428 and fn_800692D8
  allocate it at 0x114, and over 200 units read it at retail offsets. Its one
  pointer, the config at +0x110, is a guest address; on the host it would have
  grown the record past its allocation.
- **Battle globals `lbl_8030A10C`, 0x1D0 bytes.** It has about 266 units. The
  views that declare pointers move the scalars after them, and fn_80030100 clears
  0x1D0 bytes. It keeps retail layout, curated in `config/data_layouts.json`.
- **Battle state, 0x29C bytes**, allocated by fn_80061F58 in both object creators.
- **STD records (0x20) and resource entries (0x10).** Their counts come from disc
  files, which allocate them at retail strides.

## Host layout

- **Battle object, the slot-0 payload of a battle task.** Its creators are
  fn_8001FE44 and fn_80067CA4. About 336 views declare `u8 pad[0x4C]; State *`,
  which the host compiles to a state pointer at +0x50. So:
  - the object's first 0x4C bytes keep the retail model reference, with guest
    addresses (fn_80074E2C);
  - the state is a host pointer at +0x50;
  - the retail 8-byte tail follows at +0x58;
  - the object is allocated at 0x60.

  The overrides that read the state at raw +0x4C move to +0x50.
- **Private payloads.** These are the main battle task (0x204), the loaders
  (0xAC), the grid pieces (0xD4), the resource registry and its nodes. Their own
  units agree on them, so each is sized by `sizeof` and allocated by an override.

## Disc data

Battle files are converted to host byte order at the load boundary, as model and
script files are (plan section 5.3), in `src/formats/battle_data.c`. This covers:
- enemy configs (0x20C records, alone or in `epevent.evp` and the field's `.enp`
  encounter files);
- the `.mlk` model archives;
- the character `.std` record tables;
- the `common.std` and `damage.std` resource tables;
- the stage tables.

The MLD files inside them already go through `model_data.c` and
`texture_data.c`.
