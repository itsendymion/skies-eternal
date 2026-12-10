# What the port changed in each imported function

Before the import (decision 0021, 2026-11-14) the port kept a hand-written host version
of 2,675 decomp units in `overrides/`. Those files are now ordinary sources under
`src/game`, `src/engine` and `src/musyx`, in their module's folder under the same file
name (`config/modules.json` says which). This table is the record of what each one
changed from the decomp unit and which entry of the decomp's `md`
the change rests on. Each file also says so in its header comment.

The table is history: it stops at the import. A change made after it is described in
the commit and, where it works out what a function does, in the function's doc comment
([docs/functions/](functions/README.md)).

Conventions the imported sources keep:

- A function with an 8- or 16-bit integer parameter takes an `int` there and narrows it
  on entry (`u16 value = (u16)value_wide;`), as the PowerPC callee did (decision 0013).
  `tools/port/prototypes.py check` fails on one that doesn't.
- The menu-screen sources share `menu_payload.h` (decision 0012): the screen table
  `lbl_80306F88` and the 0xC0-byte node payloads keep retail layout, with guest
  addresses in their address words.
- The memory-card menu's sources share `card_menu.h` (decision 0016): the menu task's
  0x270-byte payload keeps retail layout, with guest addresses in its file, backdrop,
  display, scan-task and descriptor words; a display task's panel record is its slot 1.
  The save writer and reader convert nothing themselves: the CARD adapters
  (`src/sdk/card.c`) put the save image in retail byte order on the card
  (`src/formats/save_data.c`).

The shared headers are in `src/game/include/`.

| Unit | Change | porting rules |
| --- | --- | --- |
| `fn_80005600` | heap check against host pointers | ABI and data assumptions to preserve now |
| `fn_80005954` | heap descriptor indexed at host size | ABI and data assumptions to preserve now |
| `fn_80005968` | heap creation with host pointers | ABI and data assumptions to preserve now |
| `fn_800059D4` | heap setup with host pointers; arena bounds kept as pointers | ABI and data assumptions to preserve now; Volatile current heap index — lbl_80346720 |
| `fn_80005A54` | in-place shrink through host cell and descriptor layouts | ABI and data assumptions to preserve now |
| `fn_80005AD8` | the decomp's free, with red zones in ASan builds | ABI and data assumptions to preserve now |
| `fn_80005B9C` | the decomp's allocation, with red zones in ASan builds | ABI and data assumptions to preserve now |
| `fn_80005D98` | C from its reference; host sprite record (pointers at +0x18/+0x20); s16/u8 fast casts as exact loads and saturating stores; 8- and 16-bit parameters taken as int and narrowed on entry | Assembly-owned replacement boundaries; Decision 0013 |
| `fn_8000610C` | Whole-function asm written from its C reference; polygon descriptor of three host pointers | Assembly-owned replacement boundaries |
| `fn_80006A70` | Next key's address kept as a pointer instead of in the u32 count | ABI and data assumptions to preserve now |
| `fn_80006C00` | Next key's address kept as a pointer instead of in the u32 count | ABI and data assumptions to preserve now |
| `fn_80006CE0` | Motion sampler state at retail layout; +0x18 payload as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80006DA0` | Motion sampler cursors and key arrays as guest addresses; interpolator table indexed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80006F1C` | Motion sampler cursors and key arrays as guest addresses; interpolator table indexed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80007080` | Motion sampler cursors and key arrays as guest addresses; interpolator table indexed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80007528` | texture list as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80007640` | texture list and cache record/slot as guest addresses; key as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8000775C` | texture list as guest addresses; cache key as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8000785C` | texture list and descriptor as guest addresses; keys as u32; GCIX tag read big-endian; deterministic magic | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008 |
| `fn_800079AC` | texture list and cache records as guest addresses; GVR header to host order; tag read big-endian | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80007EC0` | lbl_803478C8 declared as a pointer | ABI and data assumptions to preserve now |
| `fn_80008194` | lbl_803478D8 kept as a pointer, not cut through a u32 | ABI and data assumptions to preserve now |
| `fn_80008530` | entry table passed as a pointer instead of an int (here and in both prototypes) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800085EC` | entry table passed as a pointer instead of an int | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80008694` | entry table passed as a pointer instead of an int; null node as a null pointer | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80008800` | resource entries at retail 0x10 stride; payload as a guest address; match nodes allocated at host sizeof | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80008938` | match node allocated at its host sizeof instead of 0x10; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_800089F0` | resource entries at retail 0x10 stride; payload as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80008C00` | battle actor's task slot 0 read at host +0x28 (SkiesTask); battle state at host +0x50; entry table as a pointer; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_800091E0` | battle globals' entry tables as guest addresses; model node a guest address; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800093C0` | registry walked at host stride; resource entries at retail 0x10 stride with guest-address payload; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008; Decision 0010; Decision 0013 |
| `fn_80009500` | registry at host entry layout; owner id stored as an int | Recovered 2026-09-27 (batch 11); ABI and data assumptions to preserve now; Decision 0010 |
| `fn_800095D0` | resource table put into host order on arrival; entries at retail layout with guest-address payload | Recovered 2026-09-27 (batch 11); ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800096BC` | battle globals' entry tables and match trees as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80009800` | resource entries at retail 0x10 stride; payload as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80009860` | .std record at retail layout; +0x04 word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80009874` | battle task list walked through SkiesTask's next_58 with the kill flag at +0x18, instead of the parent pointer and the priority | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80009E5C` | whole-function asm written from its C reference; u8 fast casts as saturating stores | Assembly-owned replacement boundaries |
| `fn_80009FD8` | battle task list walked through SkiesTask's next_58 with the kill flag at +0x18, instead of the parent pointer and the priority | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8000A118` | pointer globals (battle state, battle task, gauge HUD task lbl_8034731C) declared as pointers | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8000A3A4` | owner block allocated at its host size (0x18) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8000A3FC` | model file header, record lists and items through guest addresses; lbl_80346AA4 a pointer; state 3 skips retail's no-op free of the slot handle read from the freed entry; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8000AA08` | model file's records word and texture list read through guest addresses on release | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8000AA58` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8000B320` | path record at retail layout; distance and point arrays as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000B5F4` | stage model reference words as guest addresses; registry node model at host +0x08 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000B6F0` | stage model reference's model word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000B77C` | whole-function asm from its C reference; Ninja object, model and vertex-list words as guest addresses | Assembly-owned replacement boundaries; ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8000B8E4` | Ninja model links as guest addresses; host-order vertex words; alpha nodes at host sizeof; zero stride as no vertices | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000BB28` | stage object at host sizeof, extra at host +0x50; stage entries and extra at retail layout with guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8000BE28` | .sst command and stage entry words as guest addresses; object at host sizeof, payload at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000BF48` | .sst command data word as a guest address; object at host sizeof, payload at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000C014` | .sst command and stage entry words as guest addresses; object at host sizeof, payload at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000C19C` | .sst commands, stage entries and records at retail layout with guest addresses; objects at host sizeof, payload at +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000C7C0` | command buffer at retail layout; payload words and end word as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8000C8AC` | resource node allocated at host sizeof; archive data word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000CB44` | .sml/.sst archives put into host order; data offsets relocated to guest addresses; stage slot node as guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000CEE8` | path payload at retail layout with guest-address words; payload at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000CF94` | Ninja model and vertex list words as guest addresses; chunk header from the host-order word's high half | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000CFFC` | path payload at retail layout with guest-address words; payload at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000D734` | glide payload's object word as a guest address, payload at host +0x50; control record +0x24 as 32 bits | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000D8FC` | payload's object word as a guest address, payload at host +0x50; model data words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000DB88` | model and mesh words as guest addresses; cell record at host +0x50; flush length as a byte difference | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000DDFC` | payload's target word as a guest address, payload at host +0x50; target read at retail offsets | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000DEC8` | payload's target word as a guest address, payload at host +0x50; target read at retail offsets | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000DF50` | payload's target word as a guest address, payload at host +0x50; target read at retail offsets | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000E02C` | battle object model word as a guest address; payload at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000E0D8` | model word as a guest address; work record at host +0x50 with path arrays as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000E258` | battle object model words as guest addresses; stage extra at host +0x50 with guest-address alpha tree | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000E664` | battle object model words as guest addresses; stage extra at host +0x50, +0x44 as 32 bits | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000E968` | battle object model words as guest addresses; stage extra at host +0x50, +0x44 as 32 bits; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8000EDE4` | battle object model words as guest addresses; stage extra at host +0x50, +0x44 as 32 bits | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000F168` | battle object model words as guest addresses; node name at host +0x10; texture list entries as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000F208` | battle object handle word as a guest address; node name at host +0x10 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000F2A0` | Ninja object links as guest addresses; colour passed as the low 32 bits of `value` | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8000FB4C` | battle state's child task slots as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000FBA8` | battle state's child task slots as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8000FC14` | model reference words, battle state slots and attachment record words as guest addresses; model id as 32 bits; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800102C8` | task slot 0 at host +0x28; state at host +0x50; attachment task slots as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80010584` | battle member's config slot at +0x110 as a guest address; config in host order; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80010A40` | battle member's config slot at +0x110 as a guest address; config in host order; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800110C8` | list parameter taken as a pointer, not a u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80011160` | task slot 0 at host +0x28 and battle state at +0x50 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80011394` | task slot 0 at host +0x28 and battle state at +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_800114AC` | battle object handle word as a guest address; node name at host +0x10; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80011984` | key animation record at retail layout with guest-address stream; stream and key tables as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80011B40` | key animation record at retail layout with guest-address streams; stream and key tables as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80012160` | lbl_80347394 declared as a pointer | ABI and data assumptions to preserve now |
| `fn_800121D8` | battle camera globals at retail layout; camera body slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800125A8` | whole-function asm from its C reference; camera in task slot 0 and host camera-work views; 8- and 16-bit parameters taken as int and narrowed on entry | Assembly-owned replacement boundaries; Decision 0009; Decision 0013 |
| `fn_80012F24` | task slot 0 at host +0x28 and battle state at +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80012F58` | battle object handle word as a guest address; node's entry table at host +0x38; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800136DC` | battle camera globals at retail layout; camera body slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80013FD0` | battle globals' +0x190 word read as a 32-bit guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80014474` | battle camera globals at retail layout; camera body slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80014784` | camera body allocated at its host sizeof (work pointer at host +0x70) | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_800149AC` | battle camera globals at retail layout; camera body slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80014A54` | battle camera globals at retail layout; camera body slots as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80014AB8` | battle camera globals at retail layout; camera body slots as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80014CC0` | battle actor's task slot 0 read at host +0x28 (SkiesTask); battle state at host +0x50 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80014D1C` | texture list words and entries as guest addresses; battle state records as a guest address; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800152A0` | battle state's owner task slot as a guest address; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80015344` | battle state's owner task slot as a guest address; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800154BC` | battle object handle word as a guest address; node name at host +0x10 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80015880` | battle object handle word as a guest address; node name at host +0x10; point table lbl_802DB110 declared as Vec3f[62] so it is swapped; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80015B94` | task slot 0 at host +0x28; secondary texture list word as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80015C30` | texture list at retail layout; entries and name words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80015CFC` | texture list at retail layout; entries and name words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80016580` | battle state's owner task slot as a guest address; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800168D8` | private task payload allocated at its host size; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_80016C54` | damage.std entry table and match tree as guest addresses; table passed as a pointer | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80016E1C` | common.std entry table and match tree as guest addresses; table passed as a pointer | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80017018` | battle state's records as a guest address; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001712C` | battle state's records as a guest address; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80017324` | battle object handle word as a guest address; node name at host +0x10; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80017430` | battle object handle word as a guest address; node name at host +0x10; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800176DC` | battle object handle word as a guest address; node name at host +0x10; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800177C0` | handle word as a guest address; node height at host +0x54; battle state records and node table as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80017B18` | battle object handle word as a guest address; node's entry table at host +0x38; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80017CB8` | resource word as a guest address; rotation words as 32-bit angles; battle state records as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80018084` | motion task payload allocated at its host size | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_800184F0` | battle object handle word as a guest address; node name at host +0x10; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80018798` | battle state's records as a guest address; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80018868` | model word as a guest address; battle state records as guest addresses; rotation words as 32-bit angles; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80018AFC` | battle state's clip and model as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80018CBC` | resource word as a guest address; battle state records as guest addresses; auxiliary model reference at retail layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800193B8` | battle globals' entry table and match tree, model node and state's +0x1DC/+0x298 as guest addresses; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001977C` | battle state at retail layout (record table as a guest address); state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80019D7C` | motion task payload allocated at its host size; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80019E44` | motion task payload allocated at its host size; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80019F0C` | battle globals' entry table and match tree, model node and state's match list as guest addresses; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001A4F0` | model handle as a guest address; state's and globals' tables and match lists as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001AB60` | model handle as a guest address; state's records, owner task and match list as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8001B1B0` | model handle and state's record table as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001BAC0` | battle state at retail layout (record table as a guest address); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001BCC8` | task slot 0 at host +0x28; battle object's state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8001BE2C` | battle state's owner task slot as a guest address; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001C12C` | model handle as a guest address to a host BattleResourceNode (name at host +0x10); state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001C410` | model handle as a guest address to a host BattleResourceNode; resource entry payload as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001C474` | battle globals as a GuestPtr table; model node and state's match list as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001C6CC` | model handle as a guest address to a host BattleResourceNode (name at host +0x10); state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001CAA8` | battle globals as a GuestPtr table; table passed as a pointer instead of an int; model node and match list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001CED0` | battle globals as a GuestPtr table (common.std entry table as a guest address) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001D14C` | battle state's owner task word as a guest address at its retail offset | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001D200` | battle state's node table as a guest address; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001D944` | model handle as a guest address to a host BattleResourceNode (name at host +0x10); state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001DCA0` | battle state's owner task word as a guest address at its retail offset | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001DF44` | object's and registry entries' task slot 0 read at host +0x28; battle state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8001E238` | battle state's node table as a guest address; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001E308` | battle state's node table as a guest address; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001E3D8` | battle state's record table as a guest address; state at host +0x50; object at task slot host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8001E910` | battle globals' entry table and match tree as guest addresses; state's .std entry list as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001EBA4` | battle state at retail layout (record table as a guest address); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001ECB4` | battle state's +0x5C record and record table as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001EE24` | battle state at retail layout (record table as a guest address); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001FA18` | both scene nodes' task slot 0 read at host +0x28; battle state at host +0x50 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8001FABC` | battle state at retail layout (record table as a guest address); fn_8006116C declared with its u16 parameter | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001FD7C` | battle state at retail layout (record table as a guest address) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8001FDD8` | battle state at retail layout (record table as a guest address); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8001FE44` | battle object allocated at host sizeof; model handle and .std record words as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80020094` | battle state's record table and callback (retail function address) as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80020250` | battle state +0xDC event records through a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80020470` | battle globals' +0x68 task as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800205B8` | task slot 0 at host +0x28; battle object's state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_800208F4` | battle state's owner word as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80021934` | battle globals' read-ahead file and .std record words as guest addresses; call pair allocated in MEM1 (BattleStdCall) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80021AE0` | .std header and records in host order; records word as a guest address; call pair allocated in MEM1 (BattleStdCall) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80021CBC` | task slot 0 at host +0x28; model reference words and animation record as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80021FCC` | model handle as a guest address; state's callback and record tables as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800221FC` | battle globals' +0x68 task and state's +0x1DC word as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80022850` | model handle as a guest address; state's callback and record tables as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80022AAC` | one-pointer payload allocated at host size | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80022B04` | sprite table of 14 host pointers | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80022F1C` | one-pointer payload allocated at host size | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80022F74` | sprite table of 28 host pointers per member | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8002356C` | sprite group entries word read through a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; fn_8002356C party status row views; Decision 0008; Decision 0013 |
| `fn_80023D14` | parameter taken as a pointer; payload of one host pointer | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_800240EC` | icon table allocated as host pointers | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8002468C` | battle menu text/help through guest addresses; sprite group +0x04 a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800250F4` | battle menu text/help through guest addresses; sprite group +0x04 a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80025518` | battle menu icon a sprite group at retail layout, entries a guest address (sprite.h) | ABI and data assumptions to preserve now |
| `fn_800255CC` | one-pointer payload allocated at host size | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80025624` | no address-range drop of the text pointer; sprite group +0x04 a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80026B20` | command menu record read at its host layout (selection +0x09, mode +0x0C) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80027C04` | lbl_8034731C a pointer; sprite table at its host size; sprite group +0x04 a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80029168` | status-window table indexed as host pointers, not by a 4-byte stride; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_800292F8` | status-window table indexed as host pointers, not by a 4-byte stride; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_8002969C` | status window texture list as a guest address at retail +0x74; owner at host +0x1F8; window allocated at host sizeof; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8002A574` | whole-function asm written from its C reference; fn_8002969C's host window; s16 casts saturating; 256/0 as 0; 8- and 16-bit parameters taken as int and narrowed on entry | Assembly-owned replacement boundaries; ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8002B124` | model file at retail layout (records word and texture list as guest addresses); read-ahead copy passed as a pointer | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8002B40C` | whole-function asm written from its C reference | Assembly-owned replacement boundaries |
| `fn_8002B584` | battle member's config slot as a guest address, config in host order; text table words as guest addresses; status-window texture list (+0x74) a guest address; kind at host +0x200 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8002BA8C` | battle member's config slot as a guest address; config in host order; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8002BC4C` | battle member's config slot as a guest address; config in host order; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8002C010` | member and slot-task tables indexed by element; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_8002C2B0` | member and slot-task tables indexed by element; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_8002C360` | member and slot-task tables indexed by element; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_8002C6B8` | member table indexed by element; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_8002DF0C` | battle state's owner word as a guest address; fn_80031580 declared with its prototype | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8002E48C` | battle state's owner word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8002E5D0` | battle state's owner word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8002EB4C` | the two reaction modes read as halfwords in retail order (0x0D, then 0x0C) | ABI and data assumptions to preserve now; Retail bugs the port must handle |
| `fn_8002ECA4` | battle state's owner word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8002EEB0` | battle state's owner word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8002F188` | battle state's owner word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8002F52C` | two-pass render state read and returned as s32 | ABI and data assumptions to preserve now |
| `fn_8002F6D4` | battle globals' history words and input record word as u32; state's held resource as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8002FD58` | grid piece task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8002FEB0` | deferred queue head as a guest address, node allocated into a local; nodes at host size | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8002FF70` | deferred queue head as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80030100` | pointer globals declared as pointers; entry table and stage state cleared at their host sizes | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80030280` | battle globals' character task as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800304DC` | battle globals' +0x68 task as a guest address; flags at retail +0x6C | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800308A8` | main task stored as a guest address in the battle globals | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800309E4` | battle globals' per-frame callback list as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80030B34` | battle globals' entry tables and match trees as guest addresses, passed as pointers instead of ints | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80030C94` | battle globals' entry tables and match trees as guest addresses, passed as pointers instead of ints | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80030E5C` | battle globals' entry table and match tree as guest addresses, passed as pointers instead of ints | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80031254` | retail header view replaced by SkiesTask; payload in slot 0, allocated at its host size | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_800312F0` | retail header view replaced by SkiesTask; payload in slot 0, allocated at its host size; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8003136C` | task slot 0 at host +0x28, battle state at +0x50; state +0x1DC read as a u32 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_800315FC` | model handle as a guest address to a host BattleResourceNode (name at host +0x10) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800316F8` | work item payload allocated at its host size; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_800317FC` | battle globals' tables passed as pointers instead of ints; model node and state's +0x1DC as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800325B8` | battle state's vertex table and its entries word as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003266C` | Ninja object child and sibling links as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80032C6C` | effect object's retail tail at host +0x58/+0x5C behind the host pointer at +0x50 | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80032E78` | model reference resource word as a guest address; +0x30 as s32; trailing parameters typed as the callee's; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80032FC4` | line colours passed as packed ARGB words | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_8003316C` | draw record colours passed as packed ARGB words | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_80033CF8` | draw record texture read as a u32 guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800342BC` | model reference at retail layout (model word as a guest address) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003440C` | model reference model and texture list as guest addresses; texture list at retail {entries, count} layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8003484C` | command payload at retail layout; model reference and motion records as guest addresses; full-screen quad colours stored as packed ARGB words | ABI and data assumptions to preserve now; Packed color conversion and equality contracts; Decision 0008; Decision 0010 |
| `fn_80034AF0` | model reference model and texture list as guest addresses; texture list at retail {entries, count} layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80034E6C` | model reference model and texture list as guest addresses; texture list at retail {entries, count} layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800350EC` | texture list at retail {entries, count} layout with guest-address entries; count at +0x04; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_800354DC` | texture list at retail {entries, count} layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80035918` | resource entries at retail 0x10 stride; payload as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003598C` | resource entries at retail 0x10 stride; payload as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80035C38` | resource table file in host order; entries at retail layout with guest-address payloads | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80035D4C` | battle globals' cached tables as guest addresses; entries at retail 0x10 stride; null old table and unset key defined | Retail bugs the port must handle; ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80035FC0` | table in host order; entries at retail 0x10 stride with guest-address payloads; null old table defined | Retail bugs the port must handle; ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003617C` | payload allocated into a local and stored as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036520` | model reference passed as a pointer instead of an int | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80036584` | battle actor's task slot 0 read at host +0x28; battle state at host +0x50; handle and state model table as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_800367E8` | match entry and context task passed as pointers instead of ints; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_80036880` | entry payload as a guest address; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036914` | entry payload as a guest address; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800369A4` | entry payload as a guest address; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036A38` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036AE4` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036B88` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036C1C` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036CB0` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036D5C` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036E18` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036EC4` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80036F70` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003701C` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800370C8` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003716C` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80037250` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800377FC` | payload allocated into a local, stored as a guest address at entry +0xC (retail 0x10 entry) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80037918` | private payload at host layout (0x10, owner at +0x08); battle state at host +0x50; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80037AF0` | battle state at retail layout, +0x5C record as a guest address; private payload in host view, owner at +0x08 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80037EB4` | registry entries' task slot 0 read at host +0x28; battle state at host +0x50; battle flags at retail +0x6C | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80038078` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038140` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038208` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800382D0` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038398` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038460` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038534` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038654` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038774` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038848` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003891C` | private payload allocated at host size 0x40 (actor +0x30, params +0x38); params word read as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_800389F0` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038AC4` | params as a guest address; object-shaped payload, actor task a guest address at +0x04, params host pointer at +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038B98` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038CB8` | private payload allocated at callback's host size 0x38, wait record at +0x30; params word read as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80038D8C` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038EAC` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80038F80` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800390A0` | params as a guest address; payload at retail 0x58 layout, actor and params as guest addresses at +0x50/+0x54 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039174` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039280` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800393AC` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800394E4` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039604` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800396D8` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800397AC` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039880` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039954` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039A28` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039AFC` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039C38` | private payload allocated at host size 0x28 (actor +0x08, params +0x20); params word read as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80039D0C` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039DE0` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039EB4` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80039F88` | params as a guest address; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003A070` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003A190` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003A264` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003A370` | config as a guest address, +0x08 word as a model id; object-shaped payloads, state at host +0x50, retail tail at +0x58 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003A75C` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003A830` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003A904` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003A9D8` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003AAAC` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003ABCC` | params as a guest address; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003AD14` | params as a guest address; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003AE54` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003AF7C` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003B09C` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003B1D8` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003B2E0` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003B464` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003B584` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003B708` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003B884` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003BA08` | params as a guest address; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003BB50` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003BC58` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003BD78` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003BE98` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003BF74` | params as a guest address, +0x08 word a model id; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003C094` | params as a guest address; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003C1F0` | params as a guest address; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003C2D8` | params as a guest address; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003C400` | params as a guest address; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003C550` | params as a guest address; object-shaped payload, child record at host +0x50 (sizeof(BattleObject)) at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003C690` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003C764` | private payload allocated at host size 0x30 (actor +0x18, params +0x28); params word read as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8003C838` | private payload allocated at host size 0x18 (actor +0x08, params +0x10); params word read as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8003C90C` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003C9E0` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003CB20` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003CC30` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003CD04` | params as a guest address in the retail 0x10 resource entry; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003CDD8` | command params as the retail 0x10 entry's guest-address payload; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003CEAC` | command params and model handle as guest addresses (node name at host +0x10); 0x3C task payload at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003D040` | command params as the retail 0x10 entry's guest-address payload; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003D14C` | entry params as guest address; payload at sizeof(BattleObject) with child at host +0x50; 0x70 child at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003D2E4` | entry params and model handle as guest addresses; payload at sizeof(BattleObject) with child at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003D520` | entry params as guest address; payload at sizeof(BattleObject) with record at host +0x50; 0xC4 record at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003D640` | entry params as guest address; payload at sizeof(BattleObject) with child at host +0x50; 0x1C4 child at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003D780` | command params as the retail 0x10 entry's guest-address payload; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003D854` | command params as the retail 0x10 entry's guest-address payload; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003D928` | command params as the retail 0x10 entry's guest-address payload; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003D9FC` | command params as the retail 0x10 entry's guest-address payload; task payload at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003DEE0` | battle globals at retail layout; stream slot handle as u32 instead of `void *`; 0xAC payload at retail layout | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8003DFE0` | battle globals at retail layout; sample-bank buffers as guest addresses, returned as host pointers | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003E2B4` | battle globals at retail layout with guest-address sample-bank buffers and two names; 0xAC payload at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003E624` | grid piece task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8003EB1C` | battle globals at retail layout; stream slot handle as u32, keeping the retail 0x10 slot stride | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8003EBE0` | battle globals at retail layout; stream slot handle as u32; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8003ECF4` | model handle as guest address (node name at host +0x10, entry table at +0x38); state match list as guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8003F228` | model handle as guest address; registry node name at host +0x10 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003F2C0` | model handle as guest address; registry node name at host +0x10 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003F358` | model handle as guest address; registry node name at host +0x10 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003F3F0` | model handle as guest address; registry node name at host +0x10 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003F484` | model handle as guest address; registry node name at host +0x10; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003F890` | battle globals at retail layout; stream slot handle as u32; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_8003FA70` | battle globals at retail layout: sample-bank buffers as guest addresses, stream handles as u32; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003FD40` | model handle as guest address; registry node name at host +0x10 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8003FE54` | model handle as guest address (node entry table at host +0x38); entries at retail 0x10 stride with guest-address payload | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800400D8` | battle state at retail layout with guest-address model table; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80040150` | rotation word as s32 angle instead of a pointer; battle state model table as guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80040508` | payload at sizeof(BattleObject) with particle at host +0x50; 0x1F0 particle at retail layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800405EC` | texture as guest address; record at host +0x50, tail at +0x58; record at retail layout with 32-bit id; 32-bit packet roll; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80040AA0` | record at host +0x50, tail at +0x58; 0x38 record at retail layout with guest-address slots; projectiles at host size; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80040DC4` | texture and +0x30 words as 4-byte guest slots; record at host +0x50, tail at +0x58; 0x38 record at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80041238` | record at host +0x50, tail at +0x58; 0x8C record at retail layout; projectiles at host size; cleanup at host offsets | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80041664` | model reference words as guest addresses; record at host +0x50, tail at +0x58; 0xAC record at retail layout with 32-bit id | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80041E64` | task view replaced by SkiesTask; resource and child owner/table words as guest addresses; child at sizeof(BattleObject) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_800422D0` | record at host +0x50, tail at +0x58; 0x48 record at retail layout with guest-address owner task and params | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004281C` | 0x2C command payload at retail layout with guest-address owner and partner tasks; states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80042B10` | texture as guest address; emitter at host +0x50, tail at +0x58; emitter at retail layout; children at sizeof(BattleObject) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8004335C` | record at host +0x50, 32-bit tail id at +0x58; 0xE0 record at retail layout; fn_80047A68 argument order | ABI and data assumptions to preserve now; Caller-side parameter interleaving; Decision 0008; Decision 0010 |
| `fn_80043730` | particle at host +0x50 (retail layout), tail at +0x58; 32-bit packet roll; fn_80047A68 argument order | ABI and data assumptions to preserve now; Caller-side parameter interleaving; Decision 0008; Decision 0010 |
| `fn_80043C24` | texture as guest address; record at host +0x50, tail at +0x58; record at retail layout with 32-bit id; 32-bit packet roll; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80044178` | texture as guest address; record at host +0x50, tail at +0x58; record at retail layout with 32-bit id; 32-bit packet roll | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800445D4` | texture and +0x30 words as guest addresses; record at host +0x50, tail at +0x58; 0x6C record at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80044B24` | model reference words as guest addresses; record at host +0x50, tail at +0x58; 0x1C0 record at retail layout with 32-bit id | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_800454A0` | model reference words as guest addresses; record at host +0x50, tail at +0x58; 0x1C4 record at retail layout with 32-bit id | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80045CD8` | model reference words as guest addresses; record at host +0x50, tail at +0x58; 0x6C record at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80046704` | texture as guest address; record at host +0x50, tail at +0x58; record params as guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80046DE4` | model handle as guest address (node records at host +0x30); rotation words as 32-bit angles; battle state at retail layout; the render-state record on its stack is the 0x28 bytes fn_801CAD3C fills, not 0x24 | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0010 |
| `fn_800472DC` | texture and handle as guest addresses; emitter at host +0x50; fragment and piece records at retail layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80047A68` | fragment container at retail 8 bytes with guest-address records; 0x3C records with guest-address buffers; fragment alpha set in each colour word's most significant byte | ABI and data assumptions to preserve now; Packed color conversion and equality contracts; Decision 0008; Decision 0010 |
| `fn_80047CF0` | fragment container at retail 8 bytes with guest-address records; records at retail 0x3C stride | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80047EDC` | fragment container at retail 8 bytes with guest-address records; 0x3C records with guest-address buffers and texture index | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80047F9C` | chunk cursors as host pointers to 16-bit units instead of u32 locals | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80048040` | fragment container at retail 8 bytes with guest-address records; records at retail 0x3C stride; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800481F4` | Ninja objects at retail 0x34 layout with guest-address model and child/sibling links | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800482E0` | fragment container at retail 8 bytes with guest-address records; records at retail 0x3C stride | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800483EC` | Ninja objects at retail 0x34 layout with guest-address links; fragment container at retail 8 bytes | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80048654` | 0x3C fragment records at retail layout with guest-address point, colour and texture-pair buffers; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80048B08` | object model word as guest address; chunk header halfwords read from host-order vertex words; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80048C40` | payload at sizeof(BattleObject) with emitter at host +0x50; 0x44 emitter at retail layout with guest-address matrix; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80048E58` | trail payload at sizeof(BattleObject), record at host +0x50, 32-bit tail at +0x58; trail and source records at retail layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80049130` | trail payload at sizeof(BattleObject), record at host +0x50, 32-bit tail at +0x58; trail and source records at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800492C0` | trail payload at sizeof(BattleObject), record at host +0x50, 32-bit tail at +0x58; trail and source records at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80049464` | texture as guest address; record at host +0x50, tail at +0x58; 0x40 record at retail layout; 32-bit draw texture word | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800498F0` | texture as guest address; record at host +0x50, tail at +0x58; record params and params copy as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80049DC0` | 0x64 payload at retail layout with guest-address slots; texture and handle as guest addresses; state at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004A260` | texture lists as guest addresses; states at host +0x50; 0x124 record at retail layout with guest-address owner task | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004A40C` | model reference words as guest addresses; record at host +0x50, tail at +0x58; trail copies at sizeof(BattleObject) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004AD38` | 0x3C payload at retail layout with guest-address tasks; entry through a host local; null-entry store skipped | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004AFD8` | 0x3C payload at retail layout with guest-address tasks; attachment record at host +0x50; trail copies at host size | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004B458` | model reference words as guest addresses; record at host +0x50, tail at +0x58; 0x48 record at retail layout with 32-bit id | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004B7C4` | 0x5C payload at retail layout with guest-address owner task and matrix; battle state model table as guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004C070` | 0x6C command payload at retail layout with guest-address owner task; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004C1E4` | texture as guest address; child at host +0x50, 32-bit tail at +0x58; 0x70 child at retail layout; host-offset layout checks | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004CF14` | model and texture as guest addresses; emitter at host +0x50, tail at +0x58; 0x44 emitter at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004D378` | texture as guest address; record at host +0x50, tail at +0x58; 0x54 record at retail layout; params id as 32 bits | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004D828` | 0x10 command payload at retail layout with guest-address owner task and params; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004DB90` | texture lists at retail 8 bytes with guest-address entries, allocated through host locals; work record at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004DE48` | model reference words as guest addresses; control record at host +0x50 in retail layout; host pointers to helpers | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8004E474` | payload at retail object shape with guest-address owner task and params; actor states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004E7F0` | handle as guest address; record at host +0x50, tail at +0x58; 0xC4 record at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004EEF0` | 0xF0 command payload at retail layout with guest-address owner task and params | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004F868` | 0xAC command payload at retail layout with guest-address slots; matrix through a host local | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8004FF8C` | 0x24 command payload at retail layout with guest-address owner task and params; states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800506B0` | 0x34 command payload at retail layout with guest-address tasks and params; states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80050B88` | 0x10 command payload at retail layout with guest-address owner task and params | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80050DB0` | battle globals at retail layout with guest-address entry tables and match trees; model node as guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80051264` | 0x17C camera body at retail layout with guest-address owner task and params; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005174C` | 0x17C camera body at retail layout with guest-address owner task; states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800519F4` | 0x17C camera body at retail layout with guest-address owner task and params; states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80052058` | 0x17C camera body at retail layout with guest-address owner task and params | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800521C4` | camera body at retail layout with guest-address owner task and params; owner slot 0 at host +0x28; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8005259C` | camera body at retail layout with guest-address owner and params; model handle and match list as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80052B24` | camera body at retail layout with guest-address owner task and params; battle object states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80052ECC` | camera body at retail layout with guest-address owner task and params; battle object states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800534B0` | camera body at retail layout with guest-address owner task and params; battle object states at host +0x50; fn_8006116C declared with its u16 parameter | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80053964` | camera body at retail layout with guest-address owner task and params; battle object states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80053C48` | camera body at retail layout with guest-address owner and params; camera globals' retail body at +0x88; states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80053F38` | camera body allocated at retail layout; owner task and command record stored as guest addresses; state at host +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800540DC` | camera body at retail layout with guest-address owner task; battle object states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800541E0` | battle globals at retail layout; entry table and match tree as guest addresses; slot 0 at host +0x28; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800544C4` | written in C from its reference (asm unit); work record at retail layout with guest-address task, matrices and params | Assembly-owned replacement boundaries; ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80054B74` | command payload at retail layout with guest-address task, state and params words; model handle as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80054DD8` | command payload at retail layout with guest-address task, state and params words; model handle as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80055058` | work record at host +0x50, at retail layout with guest-address target task and params | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800553FC` | task's and target task's slot 0 read at host +0x28; battle state at host +0x50; work payload at its host view | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80055558` | command payload at retail layout with guest-address owner task and params; battle object states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80055A38` | command payload at retail layout with guest-address owner and source; model handle as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80055EB8` | task's slot 0 read at host +0x28; payload's block pointer read at host +0x50 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80055F0C` | texture word as a guest address; work record at host +0x50 at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800565B0` | command payload at retail layout with guest-address owner, matrix and config; battle state model table as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80056B6C` | command payload at retail layout; model record motion and node words, input block and params as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80057038` | work record at host +0x50 at retail layout with guest-address owner and config; retail tail at +0x58 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800576B0` | command payload at retail layout with guest-address owner task and params; battle object states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80057BD0` | command payload at retail layout with guest-address owner, matrix and config; battle state matrix word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80057DFC` | command payload at retail layout with guest-address owner task and params; battle object state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800581B8` | command payload at retail layout with guest-address owner task and params; battle object states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800583D4` | payload owner word as a guest address, config at host +0x50; model handle and match list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800586F4` | texture word as a guest address; work record at host +0x50, retail tail at +0x58; draw packet roll as 32 bits | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80058E20` | task flags at host header +0x18; work record at host +0x50 with guest-address slots; particles at sizeof(BattleObject) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_800593AC` | payload allocated at its host size; model handle as a guest address; slot 0 at host +0x28; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800594CC` | battle globals at retail layout with guest-address read-ahead files; slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80059788` | battle globals at retail layout with guest-address task, entry table, files and match tree; payload at host size | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80059D6C` | model reference words as guest addresses; work record at host +0x50 at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005A694` | command payload at retail layout with guest-address owner, node and command; battle state node table as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005A7B8` | resource word as a guest address; work record at host +0x50; retail tail at +0x58 with a 32-bit model id | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005ACD4` | model reference words as guest addresses; work record at host +0x50 at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005B094` | command payload at retail layout with guest-address owner and settings; model word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005B2C8` | command payload at retail layout with guest-address slots; model handle, state records and texture list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005B648` | command payload at retail layout with guest-address model, owner, input-block models and params | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005BAA0` | command payload at retail layout; model record's registry node as a guest address; node flags at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005BBC4` | model reference words as guest addresses; work record at host +0x50 at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005BF30` | command payload at retail layout with guest-address owner task and params | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005C188` | command payload at retail layout with guest-address owner task and params; battle object state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005C328` | command payload at retail layout with guest-address owner task and params; battle object state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005C480` | command payload at retail layout with guest-address owner task and params; stream slots as sound handles | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005C73C` | command payload at retail layout with guest-address owner task and params; battle object states at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005CAF4` | model handle as a guest address (host registry node); battle state node table as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8005CBA4` | command payload at retail layout with a guest-address params word | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005CCB0` | command payload at retail layout with a guest-address params word | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005CDF0` | camera body at retail layout with guest-address target, matrix and params; matrix via a host local | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005D108` | camera body at retail layout with guest-address target, matrix and params; target state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005D47C` | camera body at retail layout with guest-address target, matrix and params | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005D614` | command payload at retail layout with guest-address owner, render object and params; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005D8F8` | render object and model words as guest addresses; rotation as 32-bit ints; battle state records as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005DB1C` | command payload at retail layout with a guest-address params word | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005DEB8` | command payload at retail layout with guest-address owner task and params | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005E42C` | command payload at retail layout with guest-address owner, matrices, pose records and config; state pose records as guest | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005E9D4` | model reference words as guest addresses; work record at host +0x50 with guest-address slots; 32-bit model id at +0x58 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005F640` | model words as guest addresses; work record at host +0x50 with guest-address slots; state node table as guest | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8005F8D8` | command payload at retail layout with guest-address owner task and params | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800601C0` | command payload at retail layout with guest-address target and config; battle state records as a guest address; atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8006065C` | command payload at retail layout with guest-address owner, key buffer and config; state node table as guest | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80060950` | glow colour read as a packed u32 instead of a pointer | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80061FCC` | command payload at retail layout with a guest-address params word | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80062318` | command payload at retail layout with guest-address owner task; battle state animation record as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80062444` | command payload at retail layout with a guest-address owner task | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800624FC` | command payload at retail layout with a guest-address owner task | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80062674` | command payload at retail layout with a guest-address owner task | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80062E94` | command payload at retail layout with a guest-address owner task | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80062F70` | command payload at retail layout with guest-address owner task; battle state animation record as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800631B0` | command payload at retail layout with guest-address owner and matrix; state animation record and matrix as guest; acos declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80064AC8` | command payload at retail layout with a guest-address owner task | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80064C00` | task slot 0 read at host +0x28 (SkiesTask); payload at retail layout | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80064CA4` | command payload at retail layout with a guest-address owner task | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80064E38` | command payload at retail layout with a guest-address owner task | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80064FE0` | command payload at retail layout with a guest-address owner task | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800651D0` | command payload at retail layout with a guest-address owner task; store past values_20 as a byte offset | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800656A8` | cut record task, resource and secondary texture words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800657A0` | battle state at retail layout; animation record and records as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80065AB0` | resource word as a guest address; battle state records, node table, model and matrix as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80065F1C` | model handle as a guest address; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80066028` | model handle as a guest address; state at host +0x50; battle state owner task as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800662BC` | model handle as a guest address; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_800670E4` | battle state records as a guest address; callback stored as a retail function address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8006721C` | battle state records as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8006782C` | model handle as a guest address; battle state callback, record tables and model as guest addresses; cut task as guest | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80067CA4` | object allocated at sizeof(BattleObject) with state at host +0x50; .std and state records as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80067E8C` | .std file in host order; record words as guest addresses; call pair allocated in MEM1 instead of on the stack | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80068128` | target and parsed value as ints, matching its caller | ABI and data assumptions to preserve now |
| `fn_80069008` | grid piece task slot 0 at host +0x28; piece +0x3C copied as an s32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80069070` | grid piece task slot 0 at host +0x28; piece +0x3C copied as an s32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_800692D8` | battle member at retail 0x114 layout; config slot as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8006A70C` | grid piece task slot 0 at host +0x28; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8006A774` | grid piece task slot 0 at host +0x28; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8006AB04` | grid piece task slot 0 at host +0x28; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8006AC00` | grid piece task slot 0 at host +0x28; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8006AD44` | grid piece task slot 0 at host +0x28; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8006AFD0` | battle member at retail 0x114 layout; config slot as a guest address; config read in host order; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8006B46C` | light registry at host layout (0x20-byte slots); value compared on its low 32 bits | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8006B6A4` | value taken as s32 and widened into the host pointer-sized registry slot | ABI and data assumptions to preserve now |
| `fn_8006B71C` | light registry cleared at its host size | ABI and data assumptions to preserve now |
| `fn_8006B774` | light list entries at retail 0x68 stride with +0x64 as a guest address; task slot 0 read at host +0x28 (SkiesTask) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8006BDB4` | light task payload allocated and cleared at its host size | ABI and data assumptions to preserve now |
| `fn_8006BEFC` | model archives byte-swapped on arrival; payload at host layout; cursor as a host pointer | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8006C124` | loader claim and archive item payloads as guest addresses; archive byte-swapped once; host BattleLoader payload | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8006C5B4` | host registry entries with an int owner; BattleLoader payload allocated at its sizeof | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8006C710` | host registry entries with an int owner; BattleLoader payload allocated at its sizeof; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8006C9E4` | Ninja object child and sibling links as guest addresses (retail 0x34 layout); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8006CEEC` | model records word and +0x1C list as guest addresses at retail 0x68 stride; value stored as a u32 | Recovered 2026-09-27 (batch 11); ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8006CF28` | model records word, chunk list and item as guest addresses; item returned as a host pointer | Recovered 2026-09-27 (batch 11); ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8006CF54` | host resource node; model records and chunk words as guest addresses; record counter u32 instead of u8 | Recovered 2026-09-27 (batch 11); ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8006D080` | host resource node; model records, chunk and texture list words as guest addresses; `child` starts null | Recovered 2026-09-27 (batch 11); ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8006D7CC` | MLD reference records at host layout (previous link after next) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8006D954` | MLD reference record allocated at its host sizeof; previous link after next | Recovered 2026-09-27 (batch 11); ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8006DB94` | registry entries walked at host sizeof instead of retail 0x1C stride | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8006DBDC` | BattleLoader payload allocated at its sizeof; task slot 0 read at host +0x28 (SkiesTask) | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8006DC6C` | BattleLoader payload allocated at its sizeof; task slot 0 read at host +0x28 (SkiesTask) | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8006DCFC` | loader payload allocated at host sizeof and filled by field instead of retail offsets; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_8006DDBC` | battle globals' twelve cached tables as guest addresses and keys as s32 words; registry owner read as s32 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8006E00C` | host BattleLoader and registry entries; task slot 0 at host +0x28; character files byte-swapped on arrival | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8006E244` | resource node allocated at host sizeof; archive entry data and model file words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8006E4CC` | archive entry offsets relocated to guest addresses; loop re-derived after relocation | ABI and data assumptions to preserve now; Loop re-derivation after relocation calls — fn_8006E4CC / fn_8006C124; Decision 0008 |
| `fn_8006E640` | archive entry offsets relocated to guest addresses; cursor as a host pointer in BattleLoader; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8006E6E4` | read-ahead archive byte-swapped first; entry offsets relocated to guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8006E75C` | host registry entries; owner as an int id instead of an address | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0010 |
| `fn_8006E924` | resource node allocated at host sizeof instead of 0x44; fields at host offsets | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8006EA70` | model passed as a pointer instead of an int; reference count returned | ABI and data assumptions to preserve now |
| `fn_8006EA90` | returns fn_8006E924's reference count (retail leaves it in r3 from a void function) | Recovered 2026-09-27 (batch 11) |
| `fn_8006EB04` | list heads allocated at host sizes; registry sized for 0x81 host entries | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0010 |
| `fn_8006EB88` | battle globals' read-ahead model file as a guest address; name key in an s32 local | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8006F020` | battle result +0x1C a host pointer; lbl_803474D8 a pointer | ABI and data assumptions to preserve now |
| `fn_8006FD6C` | member config slot +0x110 as a guest address in host order; slot task flags and state at SkiesTask offsets | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_800708C0` | grid piece next callback (+0x10) stored as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80072190` | battle state's rebuilt track at retail layout with guest-address tracks and key block words | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80072318` | animation records at retail 0xC layout with a guest-address keys word; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80072770` | battle state animation words, rebuilt track and node table as guest addresses; fn_80072B3C called in definition order | ABI and data assumptions to preserve now; Caller-side parameter interleaving; Decision 0008; Decision 0010 |
| `fn_80072B3C` | animation record track word as a guest address, swapped in with GUEST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80072F10` | battle globals' sample-bank buffers as guest addresses; two-name view | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80073164` | sample-bank buffer, object model node and state words as guest addresses; state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80073DD0` | Ninja object model word and links as guest addresses; model words saved and copied as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_800740D0` | Ninja object child/sibling links (+0x2C/+0x30) as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800743BC` | copied 0x34-byte Ninja nodes link their copies as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800749DC` | Ninja child link compared with the guest address of the current node; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80074A3C` | Ninja object model and child/sibling links as guest addresses (retail 0x34 layout) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80074E2C` | 0x4C model reference at retail layout with guest-address words; +0x40 as an s32 status; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80075060` | Ninja object child and sibling links as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8007578C` | Ninja object model word (+0x04) and links as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80075C70` | battle state at retail layout; records word (+0xDC) as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80075DAC` | model handle as a guest address; state at host +0x50; state animation and model reference words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80075F2C` | battle state at retail layout; records word (+0xDC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80075FCC` | battle state at retail layout; records word (+0xDC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80075FF0` | battle state at retail layout; records word (+0xDC) as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800760EC` | task slot 0 at host +0x28; state at host +0x50; records word as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80076170` | battle state animation, blend snapshot and records words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80076344` | GetMotMat node in the host view {next, payload, mapped, state}, so state is at +0x18 and the toggle no longer flips a byte of `mapped` | ABI and data assumptions to preserve now |
| `fn_80076478` | list node allocated at its host size; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8007651C` | GetMotMat node declared in the same host view as its siblings; no behaviour change, since this unit only clears the head's `next`, but lbl_80309E14 now has a single host view | ABI and data assumptions to preserve now |
| `fn_800770B8` | battle member config slot (+0x110) as a guest address; config in host order | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80077228` | battle member slot (+0x110) as the party record's guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_80077428` | loaded battle files byte-swapped; fifth enemy kind's config looked up uncached; formation copy bounded to 0x24 | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80077B88` | returns a pointer instead of a u32; loaded config byte-swapped; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_800783A8` | battle member config slot (+0x110) as a guest address read in host order | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80078AD4` | length scan stops at an odd-offset terminator instead of reading past the message | Retail bugs the port must handle |
| `fn_80078EFC` | lbl_8034730C declared as a pointer | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80079F74` | battle menu entry +0x08/+0x0C stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8007B010` | battle menu entry +0x08/+0x0C stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8007B5B0` | battle menu entry +0x08 a guest address at the retail 0x10 stride | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8007BC6C` | battle menu entry +0x08/+0x0C stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8007BEB4` | lbl_80347304 declared as a pointer | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8007C194` | battle menu entry words as guest addresses; lbl_802F6918 +0xF0/+0xF4 as host entries 60/61 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8007C344` | lbl_80347300 declared as a pointer | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8007CAB0` | command menu allocated at its host size; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_8007DEE0` | retail .std record, stage entry and 0x4C records with guest-address words; object at host sizeof, work at +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8007DFC0` | retail .std record, stage entry and 0x4C records with guest-address words; object at host sizeof, work at +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8007E118` | .std record +0x0C data word as a guest address (src/game/include/battle_resource.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8007E13C` | retail .std record, stage entry and 0x4C records with guest-address words | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8007E44C` | battle object node word as a guest address; work record at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8007E4F8` | battle object node word as a guest address; work at host +0x50; path record tables as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8007E690` | battle object model and resource words as guest addresses; work record at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8007E88C` | battle object model and resource words as guest addresses; work record at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8007E9E0` | stage entry and 0x4C records with guest-address words; object at host sizeof with stage extra at +0x50; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_800801A8` | task view at SkiesTask offsets; piece callback (+0x10) installed through its guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80080278` | task view at SkiesTask offsets; piece callback (+0x10) installed through its guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80080438` | grid piece task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_800804B8` | task view at SkiesTask offsets; piece callback (+0x10) installed through its guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80082340` | grid piece task slot 0 at host +0x28; path walk bounded by the piece (retail walks an unbuilt path past it) | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0009; Decision 0010 |
| `fn_80082D8C` | grid piece member (+0x08) read through its guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8008328C` | grid piece member (+0x08) read through its guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80083398` | grid piece member (+0x08) read through its guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80083558` | grid piece member (+0x08) read through its guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_800840BC` | stage cell map word (lbl_80309E5C +0x24) read as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800842A0` | grid piece at retail shape (sizeof); member stored as a guest address; callback word cleared; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_800849A8` | lbl_80347354 and lbl_80347350 declared as pointers and cleared whole | ABI and data assumptions to preserve now |
| `fn_80086C68` | task view at SkiesTask offsets; piece member through its guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8008A424` | battle member config slot (+0x110) as a guest address read in host order; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_8008A738` | battle member config slot (+0x110) as a guest address read in host order | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8008B9E0` | grid piece member as a guest address; later piece fields at retail offsets | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8008C98C` | grid piece member as a guest address; later piece fields at retail offsets | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8008CBB8` | grid piece member as a guest address; later piece fields at retail offsets | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8008D3B0` | grid piece member as a guest address; later piece fields at retail offsets | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8008D610` | grid piece task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8008D960` | grid piece +0x08 member as a guest address, so the phase byte stays at +0x50 (src/game/include/battle_piece.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8008DEEC` | grid piece member as a guest address; later piece fields at retail offsets | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8008E2B0` | grid piece next callback (+0x10) stored as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8008E338` | grid piece next callback (+0x10) stored as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8008E3BC` | afterimage payload at retail layout with guest-address words; state clip and node table as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8008E6F4` | knock-off payload at retail layout with guest-address words; state node table as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8008EC84` | fade payload at retail layout with guest-address words; object +0x2C as an int rotation; state matrix as guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8008F084` | resource entry params as a guest address; payload words stored with GUEST(); state at host +0x50 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8008F138` | resource entry params as a guest address; payload words stored with GUEST(); pointer prototype for fn_8006C9AC | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8008F1F8` | resource entry params as a guest address; state at host +0x50; payload words stored with GUEST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8008F5E0` | list node allocated at its host size (0x28); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8008F760` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009090C` | effect quad inline arrays at host +0x08, after the 8-byte texture pointer (src/game/include/effect_quad.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80090DBC` | whole-function asm written from its C reference; s32 result | Assembly-owned replacement boundaries |
| `fn_800912FC` | collision volume position as a guest address; overlap result tested as a pointer | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80091CBC` | retail layout with guest addresses in its pointer slots, including the camera marker at +0x128; atan2 declared with double parameters; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80092878` | collision volume position, match context and camera marker (+0x128) as guest addresses; atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80093668` | collision volume position, match context and camera marker (+0x128) as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800939A4` | ground query results at their retail 0x24 stride | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80094144` | collision volume position and camera marker (+0x128) as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80094B20` | camera yaw (+0x74) as an s32 angle; ground query result at its full 0x18 bytes; atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80094E50` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80094F90` | task header at host layout; actor and script state at retail layout; camera gaze task (+0xEC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80095110` | player collision slot (+0x1B8) and ground pool node rotation pointers as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009519C` | player actor's script state slot (+0x1D8) and the state's +0x08 actor as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009564C` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80095910` | actor and script state at retail layout with guest-address slots; camera main resource as a guest address, s32 input step at +0x10C; ground query result at its full 0x18 bytes | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80095DFC` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8009623C` | camera main resource (+0x108) as a guest address; motion word back at +0x12C | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80096570` | collision volume callback and position as guest addresses; camera state at retail layout, resources at +0x108/+0x128 as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80096DA4` | camera state at retail layout (`camera_state.h`); resources at +0x108/+0x128 as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80097B0C` | template polygon list put in host order once, before the first draw; s32 selection | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80097CA4` | returns fn_80097B0C's result; s32 selection | Recovered 2026-09-27 (batch 11); ABI and data assumptions to preserve now |
| `fn_80097CEC` | effect record and vertex records at retail layout with guest-address words; command list read through HOST() | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80098084` | effect record, batches, instances and commands at retail layout with guest-address words; vertex size from the header's high half; material colours as host-order units; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_800986C8` | record's instance word and instances' object words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8009877C` | effect record and vertex records at retail layout with guest-address words; vertex count from word 1's high half; s32 mode argument | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80098DA4` | whole-function asm from its C reference; scene root and pieces at retail layout with guest-address words | Assembly-owned replacement boundaries; ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8009944C` | object, model and batch list words and cursors as guest addresses; vertex chunk counts in host-order words; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_800996D8` | batch vertex cursor (+0x15C) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800998F4` | task slot 0 at host +0x28 (task.h); actor model, texture list and field record slots, the record's parameter list, the model word and the vertex list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80099F28` | task slot 0 at host +0x28 (task.h); actor model, texture list and field record slots, the record's parameter list, the model word and the vertex list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009A700` | task slot 0 at host +0x28 (task.h); actor model, texture list and field record slots, the record's parameter list, the model word and the vertex list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009B3F4` | task header at host layout; actor and script state at retail layout with guest-address slots; key table header halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009B4C0` | task header at host layout; actor and script state at retail layout with guest-address slots; key table header halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009B58C` | key table (+0x260) stored as a guest address; payload header halfwords where word conversion puts them; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8009B5D4` | key table (+0x264) stored as a guest address; payload header halfwords where word conversion puts them; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8009B61C` | model slot (+0xE4) as a guest address; payload halfwords where word conversion puts them; fn_800D5210's four handler arguments | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009B6B8` | model (+0xE4) and record (+0x25C) slots as guest addresses, the new record stored with GUEST(); fn_800D5210's four handler arguments | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009B8F0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009B9B0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009BED8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009C3D0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009C518` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8009D294` | Ninja object model, polygon list and child/sibling words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8009D400` | Ninja object model, polygon list and child/sibling words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8009D5BC` | Texture coordinate table sized from its host structs | ABI and data assumptions to preserve now |
| `fn_8009D67C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009D6C0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009D760` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8009D994` | task header at host layout; actor and script state at retail layout with guest-address slots; texture list local at function scope | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009DC58` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8009DDA8` | chunk model vertex list word as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8009DEF0` | Ninja model and child/sibling words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8009E49C` | whole-function asm written from its C reference (GQR2 u8 saturation) | Assembly-owned replacement boundaries |
| `fn_8009E4B8` | whole-function asm written from its C reference; 8- and 16-bit parameters taken as int and narrowed on entry | Assembly-owned replacement boundaries; Decision 0013 |
| `fn_8009E4D4` | whole-function asm written from its C reference (GQR2 u8 saturation) | Assembly-owned replacement boundaries |
| `fn_8009E578` | particle tasks walked on the host task header | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8009E630` | callback cleared as a whole host pointer | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8009E63C` | child tasks unlinked on the host task header | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8009E71C` | child tasks unlinked on the host task header | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8009E8B0` | slot list allocated at its host size | ABI and data assumptions to preserve now |
| `fn_8009E9D8` | Ninja child/sibling links as guest addresses; output record as host pointers | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8009ED04` | Ninja model, polygon list and child/sibling words as guest addresses; output record as host pointers; material word from 16-bit host order | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8009F22C` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A0028` | actor and script state at retail layout with guest-address slots; a stale pose cache's freed resource is not read | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0009 |
| `fn_800A0E1C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A1AE8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A1B50` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A1BA4` | sprite quad fade scales the packed colour word's most significant byte | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_800A1EB0` | vertex colours stored as packed ARGB words | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_800A2264` | vertex colours stored as packed ARGB words | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_800A25E0` | draw input texture list word (+0x1C) as a guest address; quad colour drawn as the packed ARGB word of its bytes | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A2830` | draw input texture list word (+0x1C) as a guest address; quad colour drawn as the packed ARGB word of its bytes | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A2D2C` | draw input texture list word (+0x1C) as a guest address; vertex colours stored as packed ARGB words | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A322C` | vertex colours stored as packed ARGB words | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_800A363C` | pose cache cleared through its host layout (pointers as null pointers) | ABI and data assumptions to preserve now |
| `fn_800A3680` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A3744` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A37E8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A38E4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A39E0` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A3C68` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A3ED4` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800A40B0` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800A432C` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800A4924` | task header at host layout; actor and script state at retail layout with guest-address slots; render context in a game-heap block instead of the stack | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A619C` | task header at host layout; actor and script state at retail layout with guest-address slots; trail vertex colours stored as packed ARGB words | ABI and data assumptions to preserve now; Packed color conversion and equality contracts; Decision 0008; Decision 0009 |
| `fn_800A6F30` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A7860` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A816C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A8A80` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A8FE0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A9708` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800A9D24` | task header at host layout; actor and script state at retail layout with guest-address slots; corner colours written by byte significance | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800AB280` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800ABFD4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800AC474` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800AC728` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800ACBC8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800AD330` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800AD6D8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800ADA60` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800AE000` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800AF8F8` | lbl_80303650 at its generated host layout (list at host +0x50, as fn_800B016C writes it); list, name record, cache record, slot and texels followed as guest addresses (src/game/include/screen_transition.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800B016C` | screen-transition render state lbl_80303650 at its generated host layout; texture list entries word as a guest address; name record, list and descriptor at their retail shape (src/game/include/screen_transition.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800B1108` | actor +0x100/+0x1C8/+0x1D8/+0x25C and record parameters as guest addresses; frame table inline at retail +0x18C; corner colours packed into ARGB words before the draw | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B2428` | actor and record parameter slots as guest addresses; texture list at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B2588` | as fn_800B29AC, plus parameter word 2 as a u32 id and the resolved actor's +0x268 as a guest address; clock colour stored as the packed 0xFFRRGGBB word | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B2800` | actor record and +0x268 slots and record parameters as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B2B34` | record parameters, +0x1D8 and +0x268 as guest addresses; output allocated at its host size | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B2C1C` | record parameters, +0x1D8 and +0x268 as guest addresses; node link at the allocator's host offset | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B2DA0` | actor output slot as a guest address; output +0x78 stored as a 32-bit word | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B2DC0` | actor output slot as a guest address; node next link at the allocator's host offset | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B2E84` | actor output slot as a guest address; node next link at the allocator's host offset | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B2EEC` | vertex and blend colours read as packed 0xAARRGGBB words by significance | ABI and data assumptions to preserve now |
| `fn_800B304C` | actor script state slot as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B3D78` | radial mesh node links at fn_800B45D4's host offsets (parent +0x78, child +0x80, next +0x88); current ring at host +0x118 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B4184` | radial mesh current ring at host +0x118 (was the first ring at +0x110); node links spelled at host +0x78/+0x88 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B45D4` | record parameters and +0x268 as guest addresses; ring nodes allocated at their host size; packet vertex colours packed as 0xAARRGGBB words by significance | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B4EEC` | record parameters, +0x1D8 and +0x268 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B5064` | record parameters, +0x1D8 and +0x268 as guest addresses; script-state callbacks stored with GUEST; output at host size | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B5A04` | record parameters and trail slot as guest addresses; node colour red/green/blue tested and filled by byte; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800B63A4` | actor slots and record parameters as guest addresses; script-state callbacks stored with GUEST | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B676C` | texture list, record parameters and +0x25C as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B6F00` | record parameters and +0x25C as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B7900` | actor slots and record parameters as guest addresses; script-state callbacks stored with GUEST | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B847C` | record parameters and trail slot as guest addresses; trail nodes allocated at their host size | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B88F8` | actor slots and record parameters as guest addresses; script-state callbacks stored with GUEST | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B8CB8` | task header at host layout; actor slots, record parameters and parent runtime state frame table as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800B96D8` | task header at host layout; actor and child slots and record parameters as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BA564` | actor texture/trail slots and pose context frame table as guest addresses; trail node at its host size | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BA820` | actor animation/trail slots and pose context frame table as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BAC88` | actor model/animation/texture slots and pose context frame table as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BB3DC` | actor slots, record parameters and pose context frame table as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BB574` | actor record slot and parameters as guest addresses; pose context frame table stored as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BBEAC` | actor slots, record parameters and texture list entries as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BC02C` | record slot and parameter list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BC0B8` | actor slots, record parameters and snapshot frame table as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BC960` | task header at host layout; actor slots, record parameters and snapshot frame table as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BD904` | actor from host task slot 0; record and parameters as guest addresses; snapshot frame table stored as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BD9E4` | task header at host layout; actor slots and record parameters as guest addresses; script-state callbacks stored with GUEST | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BDF14` | actor slots, record parameters and runtime state frame table as guest addresses; particle frame as s32 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BE430` | actor model/record slots and parameters as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BE6EC` | task header at host layout; actor slots, record parameters and runtime state frame table as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BF194` | actor slots and record parameters as guest addresses; runtime state at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800BF9A0` | task header at host layout; actor slots and record parameters as guest addresses; script-state callbacks stored with GUEST | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C09E4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C23CC` | owned and pending tables indexed as host pointers; .enp copy bounded by the converted file's length | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_800C24CC` | .ect and .enp byte-swapped right after load; the world map's .ect path given the route retail's missing argument took from r6 | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0010 |
| `fn_800C2EAC` | discovery archive's model file records word and texture list read through guest addresses on release | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C2F4C` | model file's records word and texture list read through guest addresses; archive entry kept as a pointer, not an s32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C3054` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C32D8` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C3348` | model file's records word and texture list read through guest addresses; archive entry kept as a pointer | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C3428` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C34C8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C355C` | model list, items and mesh as guest addresses; texture count as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C35C4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C381C` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C3B58` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C3F80` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C41D0` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C43A0` | camera path chunks (+0x110, +0x11C) as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C4584` | camera main resource (+0x108) as a guest address; field record chunk list as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C48C4` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C4B90` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C4C54` | camera marker (+0x128) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C5014` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C51BC` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C540C` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C5530` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C56AC` | pad-record table indexed by element | ABI and data assumptions to preserve now |
| `fn_800C5940` | camera main resource (+0x108) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800C5B58` | actor +0xE4/+0x1B0 as guest addresses; the command-5 range halfwords read at offset ^2 (src/game/include/anim_texture.h) | ABI and data assumptions to preserve now; Endianness and serialized data; Decision 0008; Decision 0009 |
| `fn_800C5C14` | actor +0x264 colour table as a guest address; the table's count and colour bytes read in word order (src/game/include/anim_texture.h) | ABI and data assumptions to preserve now; Endianness and serialized data; Decision 0008; Decision 0009 |
| `fn_800C5D78` | actor +0xE4/+0xE8/+0x1B0/+0x25C as guest addresses; the alpha-key table's count byte and key halfwords read in word order (src/game/include/anim_texture.h) | ABI and data assumptions to preserve now; Endianness and serialized data; Decision 0008; Decision 0009 |
| `fn_800C5EE8` | actor +0xE4/+0x100/+0x1AC/+0x1B0/+0x1C8/+0x25C/+0x260/+0x264 and record +0x10/+0x1C/+0x20 as guest addresses; the commands from parameter-list +0x34 are read in word order (halfwords at ^2, bytes at ^3). A local lookup walks the headers that way, because fn_800D51C0 would read the key as the length (src/game/include/anim_texture.h) | ABI and data assumptions to preserve now; Endianness and serialized data; Decision 0008; Decision 0009 |
| `fn_800C6890` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C69CC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C6B04` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C7398` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C79C4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C81BC` | request result in the queue's host layout | ABI and data assumptions to preserve now |
| `fn_800C81F0` | host task header (`task.h`); actor at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C86EC` | host task header (`task.h`); actor at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C879C` | host task header (`task.h`); actor at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C88E4` | pointer globals declared as pointers | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_800C8EC0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C8F3C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C8FCC` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800C9144` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800C926C` | task header at host layout; actor and script state at retail layout with guest-address slots; atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800C9E40` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800CA3C0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800CAF6C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800CB1D0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800CB610` | spawner sequence (+0x260) and spec (+0x268) slots as guest addresses; sequence count halfword where word conversion puts it; owner as a pointer and fn_800D5210's four handler arguments; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800CB68C` | scatter spec slot (+0x264) as a guest address; payload halfwords where word conversion puts them; fn_800D5210's four handler arguments | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800CB90C` | task header at host layout; actor and script state at retail layout with guest-address slots; spec halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800CBBBC` | task header at host layout; actor and script state at retail layout with guest-address slots; spec halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800CBE98` | task header at host layout; actor and script state at retail layout with guest-address slots; spec halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800CC3D4` | burst sequence halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_800CC4F0` | task header at host layout; actor and script state at retail layout with guest-address slots; sequence entry halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800CC770` | task header at host layout; actor and script state at retail layout with guest-address slots; sequence entry halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800CD16C` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800CD1F0` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800CE2B4` | ship records at their retail 0x20-byte layout, route names read through HOST() | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800CE4B4` | ship records at their retail 0x20-byte layout, first route name a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800CFDF0` | whole-function asm from its asm; ship steering and collision slots as guest addresses | Assembly-owned replacement boundaries; ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D07F8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D0970` | task header at host layout; actor and script state at retail layout with guest-address slots; ship records at their retail 0x20-byte layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D0CC8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D0E78` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D1018` | task's actor read from slot 0 at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_800D1B5C` | task header at host layout; actor and script state at retail layout with guest-address slots; ship records at their retail 0x20-byte layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D1E58` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D2048` | fog colour passed to GXSetFog by value, built from the colour word | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_800D208C` | fog colour passed to GXSetFog by value | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_800D20FC` | fog colour passed to GXSetFog by value, built from the colour word | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_800D29B4` | generation stored as s32; registry node in its host layout | ABI and data assumptions to preserve now |
| `fn_800D2B1C` | light state at retail layout with guest-address record and file slots; record lists as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800D2BF0` | light state at retail layout with guest-address record and file slots; record lists as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800D2CC4` | light state at retail layout with guest-address record and file slots; record lists as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800D2E60` | registry node in its host layout; records word as a guest address; shared fade state extern | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D42B8` | task header at host layout; actor at retail layout; ground pool node (`ground_pool.h`) bound through guest-address transform pointers | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D4F00` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D5584` | texture slot handle allocated at its host size (0x38); view matches fn_801DDECC's host layout; command-3 frame table halfwords at offset ^ 2 (host order by words) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D57E8` | texture slot handle view matches fn_801DDECC's host layout; frame table halfwords at offset ^ 2 (host order by words) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D59CC` | task header at host layout; actor and script state at retail layout with guest-address slots; quad colour packed from its channel bytes; frame table flags halfword where word conversion puts it | ABI and data assumptions to preserve now; Packed color conversion and equality contracts; Decision 0008; Decision 0009 |
| `fn_800D5CF4` | task header at host layout; actor and script state at retail layout with guest-address slots; colour table bytes and halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D5E78` | task header at host layout; actor and script state at retail layout with guest-address slots; alpha table bytes and halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D5F94` | task header at host layout; actor and script state at retail layout with guest-address slots; texture table halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D6088` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D6138` | colour table (+0x264) stored as a guest address; payload bytes and halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D6240` | alpha table (+0x25C) stored as a guest address; payload bytes and halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D62DC` | texture list (+0x100) and texture table (+0x260) slots as guest addresses, texture name and cache records at retail layout; payload halfwords where word conversion puts them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D6390` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D6618` | collision volume list header +0x04 pair word as a guest address, so +0x14/+0x16 stay at their retail offsets; the actor slots stay guest addresses, as the transforms already had them | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D6974` | actor at retail layout; ground pool node path (+0x0C) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D6C04` | actor at retail layout; ground pool node path (+0x0C) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D6E1C` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D701C` | actor at retail layout; ground pool node transform pointers as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D7190` | task header at host layout; actor at retail layout; ground pool node path (+0x0C) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D7B28` | caption colour packed with its alpha in the top byte; sprite groups read from the retail image (guest-address words, `sprite.h`) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800D8214` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D84AC` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_800D8924` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D8E1C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D934C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800D99B4` | task header at host layout; actor at retail layout; ground pool node transform pointers bound and unbound as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800DBB4C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800DC828` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800DCB78` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800DD5B4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800DDE98` | whole-function asm written from its C reference | Assembly-owned replacement boundaries |
| `fn_800DE00C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800DE664` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800DE9BC` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800DF74C` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800E126C` | route entries read through their host layout (label pointer at +0x08) | ABI and data assumptions to preserve now |
| `fn_800E1A58` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800E1E9C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800E23B0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800E2924` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800E29CC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800E3058` | task header at host layout; actor and script state at retail layout with guest-address slots; marker frame table declared as frame records (host-order halfwords) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800E3554` | pointer globals declared as pointers | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_800E7934` | sprite group's entries word (+0x04) read through its guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_800E7D0C` | result block kept retail: fade records 0x18 (colour a u32); sprite group entries a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_800EB754` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800EBD20` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800EC488` | model file's records word and texture list read through guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_800EDB70` | world map block kept retail; +0x48, +0xDEC and +0xDF0..+0xDF8 as guest addresses; model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800EDF38` | model file pointer lbl_80346E10 declared a pointer instead of an int | ABI and data assumptions to preserve now |
| `fn_800EDFA8` | world map block sprite resources +0xDF0..+0xDF8 as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800EE51C` | world map block stage record's model path a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800EFAF4` | world map block +0xDF8 a guest address; model file's records word and texture list read through guest addresses; group and texture list passed as pointers | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800F0200` | world map block +0xDF8 a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800F04C8` | world map block +0xDF8 a guest address; model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_800F0860` | model files' records word and texture list read through guest addresses; text object read as a retail-layout sprite group; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_800F0EF4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800F1010` | route setup: actor slots as guest addresses; packet bytes and halfwords where word conversion puts them; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800F113C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800F1264` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800F13F0` | route messages: path and packet slots as guest addresses; curve header halfwords back in retail order; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800F1598` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800F1644` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800F1780` | task header at host layout; actor and script state at retail layout with guest-address slots; route path read in fn_801DF450's host header (count after a host pointer) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800F1E5C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800F2464` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800F5064` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800F5704` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800F5C6C` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800F642C` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800F78C0` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800F850C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800F8A50` | task header at host layout; actor and script state at retail layout with guest-address slots; texture key widened into the `void *` lbl_803467A0; atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800F9D58` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800FA9EC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800FB6F4` | task header at host layout; actor and script state at retail layout with guest-address slots; texture key widened into the `void *` lbl_803467A0; atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800FC8EC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800FD63C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_800FE354` | task header at host layout; actor and script state at retail layout with guest-address slots; acos and atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800FE688` | task header at host layout; actor and script state at retail layout with guest-address slots; acos and atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800FEAF4` | task header at host layout; actor and script state at retail layout with guest-address slots; acos and atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_800FFB24` | field directory passed to `%s` as `char *`; route name table entry's name as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801005F8` | records word as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8010062C` | records word as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801006C0` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8010085C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8010092C` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80100BF8` | record parameter list, +0x1C list and task slot as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_80100E68` | records word as a guest address; "comm" name word read big-endian | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80101158` | stage state's files as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80101264` | pointer globals declared as pointers | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80101378` | pointer globals (route global, deferred callback lbl_80347490) declared as pointers | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80101494` | pointer globals declared as pointers | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80101828` | stage state at retail layout; map and player files as guest addresses; handles pointer-sized | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801034BC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80104D64` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80105058` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80105800` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80105DD0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80106428` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8010690C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8010699C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80106EE0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801073B4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80108E30` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_80109118` | registry node in its host layout; file records word and index slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801091F8` | caller's file word holds a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801092C0` | caller's file word holds a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80109404` | registry node in its host layout | ABI and data assumptions to preserve now |
| `fn_80109468` | records word and object slot as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801094C8` | registry node in its host layout | ABI and data assumptions to preserve now |
| `fn_8010953C` | registry node in its host layout; file records word and index slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8010961C` | registry node in its host layout; file records word and index slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801096FC` | registry node in its host layout (`field_lookup.h`), allocated at host size | ABI and data assumptions to preserve now |
| `fn_80109868` | registry node in its host layout; file records word and index slots as guest addresses; head re-checked for null, missing owner node skipped | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008 |
| `fn_80109B8C` | registry node in its host layout; record object slot as a guest address; node id as an int; texture-scroll slots keyed on the file's models freed and detached before the file is freed | ABI and data assumptions to preserve now; Decision 0008; Retail bugs the port must handle |
| `fn_80109D74` | registry node in its host layout | ABI and data assumptions to preserve now |
| `fn_80109DCC` | request result in the queue's host layout; registry node in its host layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80109E7C` | request owner in the node's pending pointer; id passed to the queue as a pointer-sized context | ABI and data assumptions to preserve now |
| `fn_80109EEC` | registry node in its host layout | ABI and data assumptions to preserve now |
| `fn_80109F90` | registry node in its host layout | ABI and data assumptions to preserve now |
| `fn_8010A0C0` | registry node in its host layout; file records word and index slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8010A164` | index slots and object slot as guest addresses; lookup result read at host layout | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8010A214` | index slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8010A240` | index slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8010A278` | records, parameter and chunk lists, object slot as guest addresses; spawn parents and scratch tasks as pointers, scratch at host size | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8010AC00` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8010AE90` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8010B038` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8010B258` | task record cursor as a guest address; window selection object (+0x24) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8010B88C` | text node sized for its host header; window list tail read at the host offsets its siblings use | ABI and data assumptions to preserve now |
| `fn_8010C0E4` | speaker name at host +0x5E after the node list pointers | ABI and data assumptions to preserve now |
| `fn_8010C384` | text node colour at the host offset its siblings use; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8010C5BC` | text node's second word declared as the pointer its builders store; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8010CB3C` | backdrop fade scales the packed colour word's most significant byte | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_8010CC74` | speaker name read at host +0x5E; name alpha in the colour word's top byte | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_8010CF78` | window selection object (+0x24) as a guest address, keeping the cursor and list at +0x38/+0x40 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8010D458` | window state list head and tail as host pointers, colour at host +0x50 as its siblings have it | ABI and data assumptions to preserve now |
| `fn_8010E5BC` | feet read in the retail image (lbl_802E4CB0) instead of a generated header; actor collision slot as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8010F648` | task header at host layout; actor at retail layout; ground pool node transform pointers as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8010F924` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8010FA70` | task header at host layout; actor and script state at retail layout with guest-address slots; volume list position and rotation words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80110AA0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801117C4` | task header at host layout; actor and script state at retail layout with guest-address slots; volume list owner (+0x04) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80111DE8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8011226C` | task header at host layout; actor and script state at retail layout with guest-address slots; stop (volume list) owner (+0x04) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80112498` | task header at host layout; actor and script state at retail layout with guest-address slots; stop (volume list) owner and rotation words as guest addresses, type at retail +0x12 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80113630` | task header at host layout; actor and script state at retail layout with guest-address slots; volume list owner (+0x04) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80113934` | actor animation slot (+0xE8) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80113AF0` | actor animation slot (+0xE8) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80113E28` | actor at retail layout with guest-address slots; stop volume words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80114138` | actor collision slot (+0x1B8) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80114950` | task header at host layout; actor and script state at retail layout with guest-address slots; query candidate at the full 0x34 bytes fn_802256A0 copies | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801157E4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80115A4C` | local query candidate at the full 0x34 bytes fn_802256A0 copies | ABI and data assumptions to preserve now |
| `fn_80115EAC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8011622C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80117290` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8011753C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80117748` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80117BE4` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8011816C` | collision volume list transform words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801186D8` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80118AA4` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80119744` | Motion node data and key array words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80119FF4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8011A2A8` | returns the request handle | ABI and data assumptions to preserve now; Retail bugs the port must handle |
| `fn_8011B128` | `<stdarg.h>` varargs | ABI and data assumptions to preserve now |
| `fn_8011B448` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8011BAD0` | fade-wipe task lbl_80346EB0 cleared as a pointer | ABI and data assumptions to preserve now |
| `fn_8011C858` | trail data allocated at its 0x40 host size (retail 0x30), declared to match fn_8011BD5C's view (points +0x28, world points +0x30) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8011CA68` | task header at host layout; actor and script state at retail layout with guest-address slots; render record at retail layout (screen_fx.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8011CE6C` | render record at retail layout with guest-address texel buffers and texture list (screen_fx.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8011D02C` | render record at retail layout with a guest-address texel buffer (screen_fx.h); grey path samples the framebuffer | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008 |
| `fn_8011D2D8` | render record at retail layout (screen_fx.h); texel buffers, texture list entries and cache record as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8011D958` | parameter list, texture chain and effect buffer as guest addresses; list items as u32; packed colour built with shifts | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8011DD9C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8011E250` | whole-function asm from its C reference; streak quad array as a guest address | Assembly-owned replacement boundaries; ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8011E72C` | task header at host layout; actor and script state at retail layout with guest-address slots; atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8011F000` | state slot, its target and the owner's +0x25C block as guest addresses; owner null test before reading +0x25C; the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8011F274` | the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8011F44C` | the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8011F560` | the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8011F8A8` | the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8011FC10` | particle colour built as a packed 0xAARRGGBB word by significance, draws in retail order; the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8011FE2C` | the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801202C4` | the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012048C` | the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012061C` | the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012092C` | the render-state record on its stack is the 0x28 bytes fn_801CAD3C fills, not 0x24 (found by scanning every caller's record size); the discovery effect state (effect_state.h) at retail layout: its arrays, key table and owner as guest addresses | Retail bugs the port must handle; ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80120A90` | effect state allocated and cleared at its host size; owner at host +0x88 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80120C64` | sb_tama00 effect state in fn_80120A90's 0x90-byte host layout: bounds at host +0x40 and range at +0x58 (retail +0x58/+0x54, padding), so the stored stack address no longer overwrites the node pointer at host +0x60; target stays at host +0x70 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_801213F0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80121918` | sb_tama01 effect state allocated and cleared at its 0xA0 host size (fn_8012239C layout); resource at host +0x38, so the done/kill paths no longer free the model body at +0x30; owner at host +0x98 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80121B24` | sb_tama01 effect state in fn_8012239C's host layout: output at +0x40, range/bounds in the free host words +0x58/+0x60, frame (identifier) at +0x90 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8012239C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80122508` | sb_tama01 effect state in fn_8012239C's host layout: end at +0x40, ids +0x6C, pointers +0x70..+0x97, owner +0x98 (0xA0 bytes) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80122778` | pad vibration state at its retail 0x98 layout: 32-bit channel word, count at +0x0A, entries from +0x1C, as fn_801228A0 builds it | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80122A00` | pad vibration state at its retail 0x98 layout (32-bit channel word, count at +0x0A, as fn_80122B34 polls it) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80122B34` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80122D5C` | pad vibration state at its retail 0x98 layout (32-bit channel word, count at +0x0A, as fn_80122B34 polls it) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80122ED8` | trail end objects (+0x73C/+0x740) read as guest addresses; trail stays 0x744 bytes | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801231F8` | trail end objects (+0x73C/+0x740) stored as guest addresses of fn_8015F180's actors; trail stays 0x744 bytes | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801237EC` | trail end objects (+0x73C/+0x740) as guest addresses, so the trail keeps its retail 0x744-byte allocation (fn_80123A44) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80123CBC` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80123F30` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801243C4` | actor work slot +0x23C as a guest address (fn_80124108 stores the 0xAF0 work block there) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80124428` | effect pending word set in the shared host route owner (route_owner.h) instead of raw +0x61C | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_801248C4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80124C68` | actor at retail layout with a guest-address animation slot; event buffer read where its writer's host view stores it | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80124CE4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80125D40` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80126118` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80126354` | actor motion slot (+0xE8) tested as a 4-byte guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012645C` | actor work slot +0x23C as a guest address; the work slot's transform is its second host pointer (fn_80125D40) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801278F0` | ship-battle record's aux block (+0x08) as a guest address; hit counters at retail +0x3C/+0x3E and row flags at +0x2E4/+0x2F0 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80127994` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80127BC0` | actor work slot +0x23C as a guest address; the motion is the work slot's third host pointer (fn_80125D40) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80129058` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012910C` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80129814` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012A634` | route table lbl_80308F98 cleared as 32 host entries (two s32 and a pointer) instead of four 0x60-byte s32 blocks | ABI and data assumptions to preserve now |
| `fn_8012A900` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012A954` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012A9A8` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012AA8C` | model files' records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012AB84` | model files' records word and texture list read through guest addresses; allocations and archive entries kept as pointers | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012ADB4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012ADC4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012ADE8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012AE28` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012AE68` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012AEA8` | task header at host layout; gauge mode stored as the payload's s32 at +0x10 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8012AEB8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012AED0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012AF54` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012B054` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012B47C` | sprite group entries word through its guest address, entry colour as u32; gauge payload colours at +0x30/+0x38 as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012BAA8` | sprite group entries word through its guest address; entry and request colour as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012C390` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8012C3DC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012C3F0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012C454` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012C464` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012C4E8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012C5DC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012C5FC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012C614` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012C648` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012CA4C` | command wheel sprite groups' entries word read as a guest address through HOST(), with the gauge colour as the u32 at entry +0x14 (src/game/include/sprite.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012DFE0` | command wheel resource table allocated as host pointers | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8012E404` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E414` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E424` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E434` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E498` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E4FC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E560` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E570` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E580` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E590` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E5A0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E5B0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E5C0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E640` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012E970` | battle list payload at retail layout; entries read as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012ECF8` | sprite group entries word through its guest address; entry texture word as s32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012F13C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012F2EC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012F458` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012F468` | task header at host layout; caption text stored as a host pointer at host +0x08 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8012F478` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012F4A0` | caption payload allocated at its host sizeof (0x10) | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8012F4F8` | caption record allocated one host pointer wide for the sprite group; host caption payload (text at +0x08) | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8012F61C` | sprite group texture word as a 4-byte guest address (origin at retail +0x14) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8012F6C4` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8012F6E0` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8012F6F8` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8012F710` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8012F75C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012F958` | cursor record allocated one host pointer wide; label words read through guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8012FF48` | rank panel table stored by element, in task slot 1; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_801303D0` | rank panel table in task slot 1 (host +0x30); host pointers | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801305E4` | rank icon stored by element; table in task slot 1 | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80130FB4` | sprite group entries word through its guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80131598` | panel task's record in slot 0 at host +0x28 (panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801315A8` | panel task's record in slot 0 at host +0x28 (panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801315EC` | panel task's record in slot 0 at host +0x28 (panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801315FC` | panel task's record in slot 0 at host +0x28 (panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8013160C` | choice grid record read from task slot 0 at host +0x28, not 8 bytes at raw +0x24 (src/game/include/panel_task.h); int params narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_80131658` | choice grid record read from task slot 0 at host +0x28, not 8 bytes at raw +0x24 (src/game/include/panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80131734` | resource pair allocated two host pointers wide | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80131820` | sprite group entries word as a 4-byte guest address (count at retail +0x08) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80131A04` | sprite group entries word through its guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80132400` | panel record allocated at its host size (0xB0) | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80132458` | panel record in fn_801326B0's host view; resource table as host pointers (no u32 cut); model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_801326B0` | sprite group entries word through its guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8013306C` | task header at host layout; stats record taken as a pointer, stored as a guest address in payload word 6 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80133084` | task header at host layout (payload in slot 0 at host +0x28) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8013309C` | task header at host layout (payload in slot 0 at host +0x28) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801330B4` | task header at host layout (payload in slot 0 at host +0x28) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801330CC` | task header at host layout (payload in slot 0 at host +0x28) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801331AC` | handle table at retail layout; sprite groups stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80133478` | handle table words and sprite group entries word as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80133750` | payload word 6 (stats record) read as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80133900` | handle table words and sprite group entries word read through guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80133BE0` | sprite group entries word through its guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80140A14` | stats record passed to fn_8013306C as a pointer, not truncated through s32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80141610` | stats record passed to fn_8013306C as a pointer, not truncated through s32; fn_8012AEA8 prototyped; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80142C78` | party menu list task's slots 0 and 1 cleared as pointers at host +0x28/+0x30, where fn_80141610 binds them; the decomp's u32s cleared the unused word and half of slot 0 (src/game/include/task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80142F18` | party menu state lbl_80306738 cleared through its host layout (Fn80141610Menu) instead of retail byte offsets | ABI and data assumptions to preserve now |
| `fn_80142F88` | party menu list task's slots 0 and 1 cleared as pointers at host +0x28/+0x30, where fn_80141610 binds them; the decomp's u32s cleared the unused word and half of slot 0 (src/game/include/task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80143060` | party menu list task's slots 0 and 1 cleared as pointers at host +0x28/+0x30, where fn_80141610 binds them; the decomp's u32s cleared the unused word and half of slot 0 (src/game/include/task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80143158` | handle lbl_80346F74 cleared as a pointer; lbl_80306738's task pointer cleared at its host place | ABI and data assumptions to preserve now |
| `fn_80143200` | ship-battle table side +0x20 read as a guest address (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80143734` | ship-battle table side +0x24 as a guest address, count byte at retail +0x28; fn_80145844 called with its two parameters, the target being the slot, as retail r4 still holds it at the call (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80143928` | ship-battle table sides +0x20/+0x24 as guest addresses, flag bytes at retail +0x29/+0x2A; clash sides through HOST() (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80143FA4` | ship-battle table side +0x20 read as a guest address (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8014419C` | ship-battle table sides +0x20/+0x24 as guest addresses; slot rows at retail +0x2E, score records at +0x124/+0x5A4 (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80144400` | ship-battle table side +0x20 as a guest address, count byte at retail +0x28 (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801447A0` | ship-battle table sides +0x20/+0x24 as guest addresses, flag bytes at retail +0x29/+0x2A (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801453D0` | ship-battle table keeps retail layout: side pointers at +0x20/+0x24 stored as guest addresses, setting byte at retail +0x28 (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80145844` | ship-battle table sides +0x20/+0x24 read as guest addresses (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80145E0C` | ship-battle table sides +0x20/+0x24 as guest addresses, card rows at retail +0x2C (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8014654C` | ship-battle table sides +0x20/+0x24 read as guest addresses, not 8-byte loads (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80146828` | ship-battle table sides +0x20/+0x24 as guest addresses, flags at retail +0x29/+0x2A, card rows at +0x2C (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80146BF4` | ship-battle table sides +0x20/+0x24 read as guest addresses, not 8-byte loads (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80146FD4` | ship-battle table sides +0x20/+0x24 read as guest addresses, not 8-byte loads (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80147054` | ship-battle table sides +0x20/+0x24 read as guest addresses (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80147184` | ship-battle table sides +0x20/+0x24 read as guest addresses (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80147600` | ship-battle table sides +0x20/+0x24 read as guest addresses (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801477A8` | ship-battle table sides +0x20/+0x24 read as guest addresses (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80147CC8` | ship-battle table sides +0x20/+0x24 as guest addresses, flag byte at retail +0x29 (src/game/include/ship_table.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80148228` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014836C` | one variadic prototype for the logger fn_801DBE1C; actor motion and aux slots and the aux block's linked ship as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_80148640` | route table lbl_80308F98 indexed at its host entry size instead of 12 bytes | ABI and data assumptions to preserve now |
| `fn_80148E08` | current route lbl_803472A8 cleared as a pointer | ABI and data assumptions to preserve now |
| `fn_80149070` | 500-slot table lbl_80346F88 entries as 4-byte guest addresses; no 8-byte stores past the 0x7D0 block (guest.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8014912C` | 500-slot table lbl_80346F88 entries as 4-byte guest addresses; no reads past the 0x7D0 block (guest.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801491CC` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801493EC` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801497CC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80149870` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014996C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014A1FC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014A7EC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014B09C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014B510` | draw input texture list word (+0x1C) as a guest address; quad colour drawn as the packed ARGB word of its bytes | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014B6F8` | work allocated and cleared at its host size (0x168) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014BD90` | work allocated and cleared at its host size (0x1A8); actor, field record and leader aux block at retail layout with guest-address slots; route owner's record and transform through route_owner.h; display controls at retail layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8014D1F4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014D398` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014D658` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014D9FC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014DDF4` | work allocated and cleared at its host size (0x28) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014ED5C` | actor +0xE8 animation slot as a guest address, so +0x18C/+0x190/+0x198 keep their retail offsets | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014EE4C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014EF34` | ship-battle record at retail layout: task (+0x00) and aux block (+0x08) as guest addresses; the 0xA8 row's +0x44 is an s32 flag word; the owner task is passed to the effect callees as a host pointer, with prototypes matching their definitions | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_8014F99C` | task header at host layout; actor and script state at retail layout with guest-address slots; route owner's mode 0 actor read from the shared host owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8014FA10` | ship-battle record's aux block (+0x08), the aux block's partner task (+0x10) and the partner actor's aux slot (+0x1E4) read as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8014FCF0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8014FDFC` | camera manager allocated and cleared at its host size (0x468); auto-camera table cleared at host size | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80150014` | camera manager's 128 slots as host pointers; pose output at host +0x418 | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80150258` | route owners' work blocks read from the shared host owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8015073C` | camera selection values typed s32, matching fn_80150800/A80/B24 | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80150800` | route owners' work blocks read from the shared host owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80150A80` | route owners' work blocks read from the shared host owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_801512DC` | task header at host layout; actor and script state at retail layout with guest-address slots; route owner's primary and mode 0 actor read from the shared host owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_801515F8` | camera track reference words taken as pointers and stored as guest addresses | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008 |
| `fn_8015184C` | camera track at retail layout: the five reference words at +0x154..+0x164 as guest addresses, so `initialized` and the eye stay at retail +0x168/+0x1A8 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80152538` | effect slot cleared at its host sizeof (route_owner.h) instead of 0x38 bytes past the owner's end; index, mode and owner task stored with the caller's real parameter types | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8015259C` | gun display control at retail layout (display_control.h): id ranges as ints, emitter state as a guest address | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008 |
| `fn_801525F8` | display control at retail layout (display_control.h): bound task and counter block as guest addresses; actor at task slot 0 (host +0x28) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015271C` | display control's emitter state as a guest address at retail +0x6C (display_control.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8015275C` | display control at retail layout (display_control.h): effect task (+0x44) and emitter state (+0x6C) as guest addresses; actor at task slot 0 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801528AC` | display control at retail layout (display_control.h): bound and effect tasks, counter block and emitter state as guest addresses; fn_80158200 declared with its definition's three parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80152AFC` | display control's emitter state and bound task as guest addresses (display_control.h); actor at task slot 0 (host +0x28) instead of raw +0x24 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80152B58` | task header at host layout; actor and script state at retail layout with guest-address slots; route owner's work block read from the shared host owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80152EF0` | cannon display control at retail layout (display_control.h): id ranges as ints, emitter state as a guest address | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008 |
| `fn_80152F4C` | impact-spell record word 0 as an int; context and quiet flag typed as fn_80153790's definition | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80153324` | smode record word 0 as an int, so bytes +5/+6/+0x0A keep their retail offsets | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801533C4` | smode record word 0 as an int and enable byte at +4; returns the effect number as an int | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80153428` | smode and sub-table record word 0 read and returned as an int | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80153BBC` | whole host records copied from input to output in the shared host route owner (route_owner.h) instead of six words | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80153DC8` | task header at host layout; actor and script state at retail layout with guest-address slots; route owner's primary and matrices read from the shared host owner (route_owner.h); work record allocated at its host size | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_801540D0` | motion records in the shared host route owner's banks (route_owner.h) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_801541D8` | task header at host layout; actor and script state at retail layout with guest-address slots; output actors, mean offset and valid flag in the shared host route owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_8015432C` | task header at host layout; actor and script state at retail layout with guest-address slots; output actors read from the shared host route owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80154404` | output and input records' pending words cleared in the shared host route owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_801545AC` | output record's actor and pending word in the shared host route owner (route_owner.h) instead of raw retail stride | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_801545EC` | task header at host layout; actor and script state at retail layout with guest-address slots; output actors, mean offset and valid flag read from the shared host route owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80154CC4` | combination tables read in the retail image at lbl_802E6B30, declared with their real type (records swapped as words, byte maps in place), instead of the generated header | ABI and data assumptions to preserve now; Decision 0005 |
| `fn_8015519C` | the caller's triplet and pair buffers taken and passed on to fn_801552B0 as pointers instead of s32 | ABI and data assumptions to preserve now |
| `fn_80155438` | rumble payload at its retail 0x198 layout as fn_801552B0/fn_80155624 write it: 32-bit channel word, index +0x08, packet +0x1C, entries +0x24, pairs +0xA0 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801560FC` | lbl_80347008 cleared as a pointer; route owners allocated at their host sizeof (route_owner.h) instead of 0x62C | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80156250` | effect slots passed as members of the shared host route owner (route_owner.h) instead of raw +0x604 | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_801562A4` | effect slot passed as a member of the shared host route owner (route_owner.h) instead of raw +0x604 | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80156324` | route owners' work blocks read from the shared host owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_8015635C` | route owners' work blocks read from the shared host owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_801566B4` | lbl_80346FC8 defined as the shared host route owner table (route_owner.h); matrices and saved copies at its host offsets | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80156768` | mean offset read from the shared host route owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80156994` | registration stored in the shared host route owner (route_owner.h); effect slot passed as a member instead of raw +0x604; fn_80152538 declared with its override's parameter types | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80156CC4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80156DA0` | actor at retail layout with guest-address model and texture list slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80156E54` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80157360` | board read from the shared host route owner's work block (route_owner.h) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80157530` | format taken as `char *`, as the callers pass it; sprintf (fn_8025CB24) called with its named format | ABI and data assumptions to preserve now |
| `fn_801577CC` | mean offset read from the shared host route owner (route_owner.h) | ABI and data assumptions to preserve now; Decision 0010 |
| `fn_80157EA8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80158250` | emitter state at retail layout (display_control.h): record block, output and owner task as guest addresses; actor at task slot 0 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80158358` | emitter state configured at retail layout: output and owner task taken as pointers and stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80158708` | field window allocated and cleared at the host window size (0x210); texture list +0x74 a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015887C` | field window in the shared host shape: texture list words +0x74/+0x98 as guest addresses, effect timer at host +0x204 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801589BC` | window texture list +0x74 read as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80158B7C` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80159610` | field window texture list (+0x74) a guest address; alpha back at retail +0x1F0 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80159948` | side-entry card value (+0x0C) and entry value (+0x08) read as 32-bit words, not 8-byte pointers; passed to fn_8012F6C4 as numbers | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80159D48` | ship-battle command pool names read by element from lbl_802E6F58's and lbl_802E7018's host layouts | ABI and data assumptions to preserve now |
| `fn_8015A888` | party record index read as the s32 at the head of lbl_802E6F58; `fn_80145CA4` declared as defined | ABI and data assumptions to preserve now |
| `fn_8015ADCC` | ship-battle command pool read by label instead of the generated header: item names by element from lbl_802E6F58's host layout, maps from lbl_802E7008 and lbl_802E7018; 8-bit parameter taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0005; Decision 0013 |
| `fn_8015B358` | actor +0x1E4 aux slot as a guest address, read through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015C1E4` | actor +0x1E4 aux slot as a guest address; the aux block's +0x10 partner stored as a GUEST() word, where the 8-byte store used to run into +0x14 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015C644` | field directory passed to `%s` as `char *` | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8015C928` | actor script state slot and state words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015C95C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015CC20` | actor and script state at retail layout with guest-address slots; Ninja object child (+0x2C) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015D340` | actor and script state at retail layout with guest-address slots, including both actors' +0x1BC node | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015D464` | actor and script state at retail layout with guest-address slots, including the target's +0x1BC node | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015D768` | task header at host layout; actor and script state at retail layout with guest-address slots; ground query result at its full 0x18 bytes | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015D910` | task header at host layout; actor and script state at retail layout with guest-address slots; ground query result at its full 0x18 bytes | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015DACC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015DBE4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015DC8C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015E314` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015E470` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015E600` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015EB8C` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015EBF4` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015ED90` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015F218` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015F3B0` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015FBE4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015FCF8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015FE60` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8015FF98` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8016022C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8016058C` | task header at host layout; actor and script state at retail layout with guest-address slots; ground query result at its full 0x18 bytes | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801607A0` | spline path state and tables allocated at their host sizes | ABI and data assumptions to preserve now |
| `fn_80160A4C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801611BC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801614E0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80161C20` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80161F04` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80161FDC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801621D4` | task header at host layout; actor and script state at retail layout with guest-address slots; curve entries at their retail 0x30 stride with a 4-byte gate word; jump config at fn_801FA630's retail layout, its gate words 4-byte flags | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80162F24` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80163680` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80163D8C` | task header at host layout; actor and script state at retail layout with guest-address slots; curve entries at their retail 0x30 stride with a 4-byte gate word | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801644C8` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80164748` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801649BC` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_80164E40` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801650C4` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801654BC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80165C84` | path state read at the builders' host layout | ABI and data assumptions to preserve now |
| `fn_80165EE4` | spline path state and tables allocated at their host sizes | ABI and data assumptions to preserve now |
| `fn_80166220` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801664A4` | actor and script state at retail layout with guest-address slots; collision volume words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80166EC4` | actor at retail layout; collision volume words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801671C0` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80167244` | Ninja object and model links as guest addresses; material word from the 16-bit host order | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80167428` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8016748C` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80167578` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80167604` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80167690` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801677D0` | task header at host layout; emitter state as the shared host sound-effect payload (sound_emitter.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_801679A4` | task header at host layout; emitter state as the shared host sound-effect payload (sound_emitter.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010 |
| `fn_80167C34` | owner task's slot 0 at host +0x28 (SkiesTask); emitter state as the shared host sound-effect payload (sound_emitter.h); atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_801680B4` | task header as SkiesTask; payload as the shared host sound-effect payload (sound_emitter.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80168398` | task header as SkiesTask; payload as the shared host sound-effect payload (sound_emitter.h), allocated at its host size | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_801684E8` | task header as SkiesTask, owner's kill flag at +0x18; payload as the shared host sound-effect payload (sound_emitter.h) with the u32 handle at +0x00; slot table lbl_80306F58 cleared through its host layout; fn_80217FF4's widened prototype kept | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_801687E0` | task header as SkiesTask; payload as the shared host sound-effect payload (sound_emitter.h), allocated at its host size | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80168A04` | task header as SkiesTask; payload as the shared host sound-effect payload (sound_emitter.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80168B7C` | list walked through SkiesTask and the shared host sound-effect payload (sound_emitter.h); the script value compared with the sequence number at +0x04 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80168BD4` | owner task's slot 0 at host +0x28 (SkiesTask); payload as the shared host sound-effect payload (sound_emitter.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80168E54` | task header as SkiesTask; payload as the shared host sound-effect payload (sound_emitter.h), links at host +0x38/+0x40 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80169144` | task header as SkiesTask; payload as the shared host sound-effect payload (sound_emitter.h), allocated at its host size | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80169294` | list walked through SkiesTask and the shared host sound-effect payload (sound_emitter.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_801692F8` | positional sound-effect slot table lbl_80306F58 cleared through its host layout (task pointer, state) instead of six u32 words | ABI and data assumptions to preserve now |
| `fn_80169360` | task header as SkiesTask; payload as the shared host sound-effect payload (sound_emitter.h); slot table lbl_80306F58 cleared through its host layout | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_801694FC` | task header as SkiesTask; payload as the shared host sound-effect payload (sound_emitter.h), allocated at its host size | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_80169608` | task header at host layout; actor record, buffer, record list, texture list and collision slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8016AA9C` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8016AAF0` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8016AB44` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8016AB98` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8016AD08` | model files' records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8016ADD4` | model files' records word and texture list read through guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8016B1E4` | the panel's sprite groups at retail layout, their entries word read through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8016B4F0` | panel task's record and group array in slots 0 and 1 at host +0x28/+0x30 (panel_task.h); group array of three host pointers allocated at its host size | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8016B638` | panel task's record in slot 0 at host +0x28 (panel_task.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_8016B96C` | panel task's record in slot 0 at host +0x28 (panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8016B998` | panel task's record in slot 0 at host +0x28 (panel_task.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_8016B9B0` | panel task's record in slot 0 at host +0x28 (panel_task.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_8016C2C0` | panel task's record and group array in slots 0 and 1 at host +0x28/+0x30 (panel_task.h); group array of five host pointers allocated at its host size | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8016C4C8` | panel task's record in slot 0 at host +0x28 (panel_task.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_8016C61C` | panel task's record in slot 0 at host +0x28 (panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8016C780` | panel task's record in slot 0 at host +0x28 (panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8016C7AC` | panel task's record in slot 0 at host +0x28 (panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8016C7D8` | panel task's record in slot 0 at host +0x28 (panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8016C7F0` | panel task's record in slot 0 at host +0x28 (panel_task.h) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8016C808` | panel task's record in slot 0 at host +0x28 (panel_task.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_8016C870` | panel task's record in slot 0 at host +0x28 (panel_task.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_8016CAB4` | the panel's sprite groups at retail layout, their entries word read through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8016CED8` | panel task's record and group array in slots 0 and 1 at host +0x28/+0x30 (panel_task.h); group array of five host pointers allocated at its host size | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8016D034` | panel task's record in slot 0 at host +0x28 (panel_task.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_8016D114` | panel task's record in slot 0 at host +0x28 (panel_task.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_8016E1D8` | ship position taken and passed as a pointer, not a u32; cell output as the 8-byte {x, y} fn_8016DBAC writes | ABI and data assumptions to preserve now |
| `fn_8016E220` | menu payload at retail layout; kind's record (+0xBC) as a guest address; record kept at retail 0x1C layout | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8016E52C` | menu payload at retail layout; kind's record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8016E6E8` | kind's record (+0xBC) as a guest address; record label words +0x00/+0x08 read through guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8016E878` | draw state at retail 0x48 layout; layer arrays and sprite-group words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8016E96C` | draw state at retail 0x48 layout; layer arrays and sprite-group words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8016EA60` | draw state at retail 0x48 layout; layer arrays and sprite-group words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8016EB4C` | draw state at retail 0x48 layout; layer arrays and sprite-group words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8016EC3C` | draw state at retail 0x48 layout; layer arrays and sprite-group words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8016EE2C` | node payload is task slot 0 at host +0x28 (task.h), not raw +0x24 | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_8016EF10` | menu payload's kind record (+0xBC) and its member entry word (+0x08) as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8016F0D4` | member panel record at retail 0x20 bytes; member entry word (+0x08) as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8016F21C` | draw state at retail 0x48 layout; layer arrays and sprite-group words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8016F594` | menu payload at retail layout; kind's record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8016F6A4` | screen table node words and the kind's record (+0xBC) as guest addresses; menu root holder at host +0x28 | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8016FB2C` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8016FD10` | screen table node words as guest addresses; menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80170450` | menu root holder read at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_801705B8` | screen table node words and the kind's record (+0xBC) as guest addresses | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0012 |
| `fn_80170704` | screen table node words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0012; Decision 0013 |
| `fn_80170C64` | menu root holder read at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_80170DCC` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80171124` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80171484` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8017172C` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801719D0` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80171B64` | node 0x27 as a guest address; node payload at host +0x28; layer word array and sprite group as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_80171C80` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801720EC` | screen table node words and the kind's record (+0xBC) as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801723A4` | screen table node words and the kind's record (+0xBC) as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801726B4` | screen table node words and the panel record (+0xBC) as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801729D0` | screen table node words and the kind's record (+0xBC) as guest addresses; member index read as s32 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80172B54` | screen table node words and the kind's record (+0xBC) as guest addresses; node payload at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80172C60` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80172E8C` | screen table node words and the kind's record (+0xBC) as guest addresses; node payload at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80173104` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801732C8` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80173688` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8017379C` | screen table node words and the kind's record (+0xBC) as guest addresses; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801739B8` | screen table node words as guest addresses; task slot 0 at host +0x28; unassigned record words set to 0 | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80173F30` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80174444` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80174518` | screen table nodes and kind's record (+0xBC) as guest addresses; slot 0 at host +0x28; fn_801F48AC's text through HOST() | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80174A18` | screen table node words as guest addresses; fn_801F48AC's u32 text passed through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80174CB0` | menu root holder read at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_80174E18` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80174F40` | screen table node words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8017519C` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801752F4` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801753D4` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80175520` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8017567C` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80175774` | screen table node words as guest addresses; record's +0x14 stored directly past the empty stub fn_80195B34 | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008; Decision 0012 |
| `fn_801759F0` | screen table nodes and kind's record (+0xBC) as guest addresses; slot 0 at host +0x28; query help word through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80175DC4` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80175EE8` | screen table node words as guest addresses (node 0x63 at retail +0x19C); query help word passed through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801763B8` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801764E4` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801766C4` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80176868` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80176A44` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80176B3C` | screen table node words as guest addresses; menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80176D70` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80177134` | node 0x33 as a guest address; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80177348` | screen table nodes as guest addresses; root holder at host +0x28; query entries at the 0x14 stride, help word through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017796C` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80177AC8` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80177BD4` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80177C98` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80177D7C` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80177EFC` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801780C8` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801784D8` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801786C0` | screen table node words as guest addresses; query rows at the retail 0x14 stride, help word through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80178A60` | menu root holder read at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_80178BC8` | screen table nodes and kind's record (+0xBC) as guest addresses; slot 0 at host +0x28; query row words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Menu-query selector width (fn_80195EA4) |
| `fn_80178D2C` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_80178F6C` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801790C8` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801791E0` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801792A4` | screen table node words as guest addresses; node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80179388` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80179554` | screen table node words as guest addresses; query rows at the retail 0x14 stride with a guest-address entry word | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Menu-query selector width (fn_80195EA4) |
| `fn_80179760` | screen table node words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80179BA4` | screen table node words as guest addresses; name buffer starts empty for unwritten modes | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0012 |
| `fn_8017A040` | screen table node words as guest addresses; task slot 0 at host +0x28; option table help word through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017A510` | option table lbl_802E9908 at retail layout; help word passed through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8017A754` | screen table node words as guest addresses (MENU_WORD); node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017A8A8` | screen table node words as guest addresses (MENU_WORD); node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017A9FC` | screen table node words as guest addresses (MENU_WORD); node payload at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017AB38` | screen table node words read through MENU_AT(); node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017AFA0` | screen table node words as guest addresses (MENU_NODE) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017B19C` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017B2AC` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017B3BC` | screen table node words as guest addresses; node payload and menu root holder at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017B4E4` | screen table node words as guest addresses (HOST(MENU_WORD())); node payload at task slot 0, host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017B5EC` | screen table node words as guest addresses (HOST(MENU_WORD())); node payload at task slot 0, host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017B6F4` | screen table nodes, payload slot and kind's record (+0xBC) as guest addresses; fn_801F48AC's text through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017BB1C` | screen table word 1 (the selection record) as a guest address, not an 8-byte pointer at host +0x08 | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8017BBC8` | screen table node words as guest addresses via MENU_AT(); state words at retail offsets; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017BCA8` | screen table node words as guest addresses; fn_801F48AC's u32 text passed through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017BF14` | screen table node words as guest addresses (HOST(MENU_WORD())); node payload at task slot 0, host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017C0EC` | screen table node words as guest addresses (HOST(MENU_WORD())); node payload at task slot 0, host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017C2C4` | screen table node words as guest addresses via MENU_AT() and MENU_WORD(); task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017C510` | screen table node words as guest addresses (HOST(MENU_WORD())); node payload already at task slot 0 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017C6BC` | screen table node words as guest addresses; task slot 0 at host +0x28; menu root holder read at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017C948` | screen table record and node words as guest addresses; root holder at host +0x28; fn_801F48AC's text through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017CC70` | screen table node words as guest addresses via MENU_AT(); task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017CD88` | screen table record and node words as guest addresses; slot 0 at host +0x28; fn_801F48AC's text through HOST() | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017D250` | screen table node words as guest addresses via MENU_AT(); task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017D35C` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017D534` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017D7C0` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017DA28` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017DCB4` | screen table node words as guest addresses (HOST(MENU_WORD())); node payload at task slot 0, host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017DF14` | screen table node words as guest addresses, not 8-byte pointers; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017E174` | screen table node words as guest addresses, not 8-byte pointers at host +8k | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8017E260` | menu root lbl_8034710C's selection holder read from task slot 0 at host +0x28, not raw +0x24 (src/game/include/task.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_8017E4E4` | screen table nodes +0x1F8/+0x20C as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017E5FC` | screen table node words as guest addresses; menu root holder at host +0x28; state record cursor/page masks as u32 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017EAEC` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017EBD8` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017EE48` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017F07C` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017F310` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017F540` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017F644` | screen table node +0x1A0 as a guest address; task slot 0 and root holder at host +0x28; null pointer, not int | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017F840` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8017F9D8` | screen table node words and the kind's record (+0xBC) as guest addresses; label texts via GUEST(); help word via HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8018006C` | menu root holder read at host +0x28 (task.h); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0012; Decision 0013 |
| `fn_80180174` | screen table node words as guest addresses, not 8-byte pointers; task slot 0 at host +0x28; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_801802AC` | menu root holder read at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_80180414` | screen table node words and the kind's record (+0xBC) as guest addresses; label texts via GUEST(); help word via HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80180694` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_801808D4` | screen table node words as guest addresses, not 8-byte pointers; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80180A84` | screen table node words as guest addresses, not 8-byte pointers; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80180B80` | screen table node words as guest addresses, not 8-byte pointers; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80180CCC` | screen table node words as guest addresses; party count +0x0C read as the table's s8 | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80180EA0` | screen table node words and the kind's record (+0xBC) as guest addresses; count label texts stored via GUEST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8018126C` | returns the mode-2 query's s32 +0x0C instead of an 8-byte pointer; query sized for its six rows (0x88) | ABI and data assumptions to preserve now; Menu-query selector width (fn_80195EA4); Decision 0012 |
| `fn_80181318` | screen table node words as guest addresses in a retail view; query rows at the retail 0x14 stride; help word via HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801818EC` | screen table node words walked as guest addresses, not 8-byte pointers | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80181D94` | screen table node words as guest addresses, not 8-byte pointers | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80181F58` | screen table node words as guest addresses via MENU_AT(); task slot 0 at host +0x28; party count at retail +0x0C | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801822A0` | screen table node words as guest addresses via MENU_AT(); task slot 0 at host +0x28; party count at retail +0x0C | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801825D8` | screen table node words as guest addresses via MENU_AT(); task slot 0 and root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80182A3C` | menu root holder at host +0x28; query help word passed through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80182DF4` | screen table party member list (+0x00) as a guest address; s8 party count at retail +0x0C; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_80183750` | screen table party member list (+0x00) and ship record (+0x04) as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8018394C` | menu root holder read at host +0x28 (task.h); screen table state words at retail offsets | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_80183C54` | screen table element nodes (ids 6..10) as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80183D90` | screen table node words as guest addresses at retail +0x10 + 4 * id, not 8-byte pointers | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801841DC` | menu root holder read at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_80184330` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80184558` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801847F0` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80184A78` | screen table node words as guest addresses; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80184CE8` | screen table node words as guest addresses; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80184E2C` | element nodes and draw-state layer and sprite-group words as guest addresses; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80184F68` | screen table node words as guest addresses, walked as 4-byte words; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801852F8` | screen table node words as guest addresses at retail +0x10 + 4 * id, not 8-byte pointers | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801854B8` | screen table nodes 0x1E/0x20 as guest addresses, not 8-byte words at host +8k | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80185724` | screen table node words as guest addresses, walked as 4-byte words; task slot 0 and root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80185864` | screen table node words as guest addresses, walked as 4-byte words; task slot 0 and root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801859BC` | screen table node words as guest addresses, walked as 4-byte words; task slot 0 and root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80185AFC` | screen table node words (+0x78.., +0x88) as guest addresses; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80185C00` | model file's records word and texture list read through guest addresses; screen table state words in place | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801861F8` | screen table node words as guest addresses; task slot 0 and menu root holder at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80186348` | model file's records word and texture list read through guest addresses on release | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801863E8` | model files' records words and texture lists read through guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801866B4` | model file's records word and texture list read through guest addresses; archive entry kept as a pointer, not an s32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801867B8` | menu root holder read at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_80186908` | draw state at retail layout; second layer's arrays and sprite-group word as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80186A60` | menu payload at retail layout; kind's record at +0xBC as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80186D2C` | draw state at retail layout; layer arrays, sprite-group words and +0x44 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80186E20` | output record at retail 0x0C bytes; descriptor row (+0x08) as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_80186E4C` | menu payload at retail layout; kind's record at +0xBC as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80186F58` | menu payload at retail layout; draw mode and flags as u32; record, descriptor and sprite-group words as guest addresses | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0012 |
| `fn_8018796C` | menu payload at retail layout; draw mode and flags as u32; kind's record and its descriptor word as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80187D78` | draw state at retail layout; layer arrays, sprite-group words and +0x44 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80187E68` | draw state at retail layout; layer arrays, sprite-group words and +0x44 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80187F30` | selection record at retail 0x08 bytes; object word (+0x00) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80188098` | menu payload at retail layout; draw mode and flags as u32; kind's record and its row word as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80188274` | draw state at retail layout; draw mode and flags as u32 | ABI and data assumptions to preserve now; Decision 0012 |
| `fn_801884C4` | draw state at retail layout; layer arrays, sprite-group words and +0x44 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018858C` | menu root holder read at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_8018873C` | draw state at retail layout; second layer's arrays and sprite-group word as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801887EC` | menu payload at retail layout; kind's record (+0xBC) as a guest address; screen table node word via MENU_WORD | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80188A18` | whole-function asm from its C reference; menu payload and list state at retail layout with guest-address words | Assembly-owned replacement boundaries; ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80189214` | draw state at retail layout; layer arrays and sprite-group words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801895C0` | draw state at retail layout; first layer's arrays and sprite-group words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018968C` | draw state at retail layout; first layer's arrays and sprite-group words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_80189788` | draw state at retail layout; first layer's arrays and sprite-group word as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80189834` | draw state at retail layout; layer arrays, layer words and +0x44 sprite group as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80189B70` | menu payload at retail layout; kind's record (+0xBC) and its help text word +0x04 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80189CF0` | draw state at retail layout; layer arrays and sprite-group words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80189EA0` | kind's record (+0xBC) as a guest address; option table lbl_802E9908 at retail layout, texts through HOST() | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018A07C` | draw state at retail layout; layer arrays, layer words and +0x44 sprite group as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8018A16C` | menu payload at retail layout; kind's status record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018A2D8` | menu payload at retail layout; kind's status record (+0xBC) and its equipment name words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018B278` | menu payload at retail layout; layer arrays, sprite-group words and the kind's record (+0xBC) as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8018C00C` | menu payload at retail layout; layer arrays, sprite-group words and the kind's record (+0xBC) as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8018C6A8` | draw state at retail layout; layer arrays, layer words and +0x44 sprite group as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018C8B4` | kind's status record (+0xBC) as a guest address; record slots at retail layout as s32 pairs | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018D250` | kind's status record (+0xBC) as a guest address; record numbers as s32, equipment name words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018DABC` | status panel record at retail 0xB4 bytes; equipment and title name words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8018DD24` | menu root holder read at host +0x28 (task.h) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_8018DEFC` | draw state at retail layout; second layer's arrays and sprite-group word as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018DFC4` | text scale from fn_8018E73C passed to fn_8018E0A8 as its second argument | Retail bugs the port must handle; ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8018E0A8` | kind's record (+0xBC) and actor texture words as guest addresses; selected row as an int; discovery names through HOST() | Retail bugs the port must handle; ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8018E3D0` | discovery table lbl_802ED258 at retail layout; names read through HOST(); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8018E73C` | kind's record (+0xBC) as a guest address; returns the depth for mode 2 and unknown modes | Retail bugs the port must handle; ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018E82C` | kind's choice record (+0xBC) and screen table ship word +0x04 as guest addresses; fn_80194ECC returns s16 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8018EB3C` | screen table ship and party record words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018EECC` | draw mode and flags as u32; kind's record (+0xBC) as a guest address; crew index word as an int | Additional numeric and dispatch contracts; ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8018F434` | screen table party and window node words and the kind's record (+0xBC) as guest addresses; draw mode and flags as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_801900F8` | screen table ship word +0x04 as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8019082C` | draw mode and flags as u32 instead of void * | Retail bugs the port must handle; ABI and data assumptions to preserve now; Decision 0012 |
| `fn_80190C58` | screen table ship and party record words as guest addresses; draw mode and flags as u32; fn_80194ECC returns s16 | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801913BC` | screen table party record word +0x08 as a guest address; draw mode and flags as u32 | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801918C4` | screen table ship word +0x04 as a guest address; fn_80194028's max HP taken as s32 | Recovered 2026-09-27 (batch 11); ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80191A04` | draw state at retail layout; first and third layers' arrays, layer words and +0x44 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80191D78` | draw state at retail layout; first and third layers' arrays, layer words and +0x44 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80191EC8` | menu root holder allocated at the host pointer's size; close walk follows the host next link | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_801920AC` | task header at host layout (task index, slot 0); holder allocated at host pointer size; screen table at retail layout; menu sound handles lbl_80308088 cleared and passed as pointers; controller index lbl_80347154 kept in its pointer-width slot | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_801925D8` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801926B8` | archive header and directory to host order on arrival (`archive_data.h`); model file's records word and texture list read through guest addresses; archive entry kept as a pointer | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80193F58` | screen table node word +0x278 and the kind's record (+0xBC) as guest addresses; task slot 0 at host +0x28 | Retail bugs the port must handle; ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80194028` | screen table ship word +0x04 as a guest address; returns the max HP as s32 instead of void | Recovered 2026-09-27 (batch 11); ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801949AC` | selected row computed from the retail s32 words +0x784/+0x7C4 and returned as an int | ABI and data assumptions to preserve now; Decision 0012 |
| `fn_801949F8` | returns fn_8021A11C's value instead of void | Additional numeric and dispatch contracts |
| `fn_8019520C` | sprite group's entry list (+0x04) read through a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008; Decision 0013 |
| `fn_80195410` | query request sized for its six 0x14-byte rows (0x88 bytes) | ABI and data assumptions to preserve now; Decision 0012 |
| `fn_801954D0` | screen table node word +0x190, the kind's record (+0xBC) and its text word as guest addresses; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801954EC` | menu root holder read at host +0x28 (task.h) | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0009; Decision 0012 |
| `fn_80195658` | screen table node words as guest addresses; task slot 0 at host +0x28; payload mode cleared as a 32-bit store | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801957D8` | screen table node words and the kind's record (+0xBC) as guest addresses; task slot 0 at host +0x28; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_80195804` | screen table node words and the kind's record (+0xBC) as guest addresses; task slot 0 at host +0x28; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_80195900` | screen table node words as guest addresses; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80195960` | screen table node words as guest addresses; task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80195B38` | stat-row descriptor's item record (+0x08) as a guest address; fn_801F4AE4 declared returning a pointer; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_80195F9C` | sprite groups at retail layout with the entry list word as a guest address; draw mode and flags as u32 | ABI and data assumptions to preserve now; Field-menu clock and pulse semantics (fn_80195F9C); Decision 0008 |
| `fn_801968B8` | screen table node words as guest addresses; state byte at host task header +0x19 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80196B08` | node published to the screen table as a guest address; kind's label record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80196C10` | nodes published to the screen table words as guest addresses; kinds' records (+0xBC) as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80196E20` | nodes published to the screen table as guest addresses; kind's label record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80196F58` | nodes published to the screen table as guest addresses; kind's panel record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80197088` | node and kind's record (+0xBC) as guest addresses; menu root holder read at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_8019717C` | node and kind's record (+0xBC) as guest addresses; read-back through task slot 0 at host +0x28 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_80197270` | nodes and kind's panel records (+0xBC) as guest addresses; member index passed as an s32 | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801974B4` | screen table nodes and kind's record (+0xBC) as guest addresses; member query sized for its six rows (0x88) | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80197654` | nodes published to the screen table as guest addresses; kind's output record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80197838` | node published to the screen table as a guest address; +0xBC stored as a 32-bit 0; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_80197998` | nodes published to the screen table as guest addresses; kind's list state record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80197B1C` | nodes published to the screen table as guest addresses; kind's list state record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80197CC4` | nodes published to the screen table as guest addresses; kind's list state record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80197E48` | nodes published to the screen table as guest addresses; kind's list state record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80197FCC` | nodes published to the screen table as guest addresses; kind's index record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80198118` | nodes published to the screen table as guest addresses; kinds' records (+0xBC) as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8019844C` | nodes published to the screen table as guest addresses; kinds' records (+0xBC) as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801986BC` | nodes published to the screen table as guest addresses; kinds' records (+0xBC) as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801988F8` | node published to the screen table as a guest address; kind's list state record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80198A0C` | nodes published to the screen table as guest addresses; kind's record (+0xBC) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80198B80` | screen table node words and the kind's record (+0xBC) stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80198CF4` | screen table node words and the kind's record (+0xBC) stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80198E90` | screen table node words and the kind's record (+0xBC) stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80199024` | screen table node words and the kind's record (+0xBC) stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801991EC` | screen table node words and the kind's record (+0xBC) stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8019936C` | screen table node words and the kind's record (+0xBC) stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80199508` | screen table node words and the kind's record (+0xBC) stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80199678` | screen table node words and the kind's record (+0xBC) stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801998B8` | screen table node word and the kind's record (+0xBC) stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801999B4` | screen table node words and the kind's record (+0xBC) stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80199B60` | screen table descriptor words +0x00/+0x04/+0x08 stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80199BC4` | menu payload at retail layout; layer arrays and sprite-group words as guest addresses; draw mode and flags as u32 | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80199F58` | menu payload at retail layout; kind's record (+0xBC) and layer arrays freed as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_80199FFC` | draw state at retail layout; layer arrays as guest addresses; sprite-group word kept as a u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8019A15C` | draw state at retail layout; layer arrays stored as guest addresses, counts at retail offsets; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_8019AA18` | sprite group entries word through its guest address; glyph lookups return pointers; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8019AB94` | fn_801D68C4 returns a pointer, returned untruncated; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8019AC94` | fn_801D68C4 returns a pointer, returned untruncated; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8019AE84` | kind's record (+0xBC) and sprite-group entries word as guest addresses; draw mode and flags as u32; ratio defined | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008; Decision 0012 |
| `fn_8019B36C` | draw state at retail layout; layer arrays and sprite-group words as guest addresses; fn_801D68C4 returns a pointer | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8019B42C` | sequence record at retail 0x0C bytes; row index as an s32; table word (+0x04) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8019B44C` | kind's record (+0xBC) and its handle word +0x08 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8019B59C` | kind's record (+0xBC) and its sequence word +0x08 as guest addresses; callee prototypes match their definitions | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Retail bugs the port must handle; Decision 0008; Decision 0012 |
| `fn_8019BD2C` | draw state at retail layout; layer arrays and sprite-group words as guest addresses; fn_801D68C4 returns a pointer | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_8019BED8` | actor collision and record slots and the record's parameter list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8019C190` | actor collision slot (+0x1B8) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8019C424` | task slot 0 at host +0x28; actor model, texture, record and collision slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8019CB80` | spray child fields after the draw record at fn_8019C424's host offsets (velocity +0x3C, lifetime +0x5C) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8019CCB8` | task slot 0 at host +0x28; actor and player slots as guest addresses; sprite records in the child payload (host +0x80) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8019D168` | task flags and state at host +0x18/+0x19; sprite record in fn_8019CCB8's and fn_80090664's host view | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8019D330` | task header at host layout; actor record, record lists and collision slot as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8019D598` | ripple child is the host effect quad (scale at host +0x8C) with its lifetime at host +0x98 (src/game/include/effect_quad.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8019DF70` | task slot 0 at host +0x28; actor motion and record slots and the record's parameter list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8019E33C` | menu payload read from task slot 0 at host +0x28 at retail layout; backdrop task +0x208 as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019E448` | menu payload at retail layout from task slot 0; display tasks +0x20C + 4k as guest addresses, their panel record from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019E5F0` | menu payload at retail layout from task slot 0; display 0 (+0x20C) as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019E6F8` | menu payload at retail layout from task slot 0; displays +0x220/+0x224 as guest addresses; results per channel at retail +0x25C | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019E96C` | menu payload at retail layout from task slot 0; displays +0x220/+0x224 as guest addresses; results per channel at retail +0x25C | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019EAD4` | menu payload at retail layout from task slot 0; display tasks +0x20C + 4k as guest addresses, created ones stored with GUEST(); results per channel at retail +0x25C | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019EE4C` | menu payload at retail layout from task slot 0; display +0x210 as a guest address; results per channel at retail +0x25C | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019EFF8` | menu payload at retail layout from task slot 0; displays +0x210/+0x220/+0x224 and descriptor +0x258 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019F28C` | card menu payload at retail layout; displays 1, 3, 4 and the slot rows as guest addresses read through their task's slot 0 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019F44C` | card menu payload at retail layout; displays 1, 5, 6 and the descriptor as guest addresses; channel results at +0x25C; fn_801C36FC given its prototype (f32 was passed as a double) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019F730` | card menu payload at retail layout; displays 1, 5, 6 and the descriptor as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019F930` | card menu payload at retail layout; displays 1, 5, 6 as guest addresses; descriptor stored with GUEST(); channel results at +0x25C | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019FDB0` | card menu payload at retail layout; displays 5 and 6 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019FE64` | card menu payload at retail layout; displays 5 and 7 tested as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_8019FF38` | card menu payload at retail layout; displays 3 and 4 as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A0018` | card menu payload at retail layout; display array as guest addresses; channel results at +0x25C | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A0214` | payload at retail layout; display words +0x210 and +0x20C+4(i+7) as guest addresses; display panel record read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A038C` | payload at retail layout; display words from +0x20C as guest addresses, stored with GUEST(); display panel record read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A0B18` | payload at retail layout; display word +0x210 as a guest address; display panel record read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A0C3C` | payload at retail layout; +0x14 an s32 count; display word +0x210 as a guest address; +0x250/+0x25C/+0x26C at retail offsets; display panel record read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A0E7C` | payload at retail layout; display word +0x210 and scan task +0x24C as guest addresses; display panel record read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A0FD8` | payload at retail layout; display words +0x210/+0x21C as guest addresses; display panel record read from task slot 1; fn_801C37D4 declared in its own parameter order | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A11B0` | payload at retail layout; display words +0x218/+0x21C as guest addresses; results at retail +0x25C/+0x260; display panel record read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A15CC` | payload at retail layout; display words +0x20C..+0x21C stored as guest addresses; results at retail +0x25C/+0x260; display panel record read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A1834` | backdrop task stored in the payload's retail +0x208 as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A18FC` | menu payload read from task slot 0 (host +0x28), where the decomp read eight bytes at retail +0x24 | ABI and data assumptions to preserve now; Decision 0009; Decision 0016 |
| `fn_801A1958` | slot rows (displays 7..13) read as guest addresses, their panel record from task slot 1; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013; Decision 0016 |
| `fn_801A1B98` | display tasks stored and read as guest addresses at retail +0x20C + 4k, their panel record from task slot 1; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013; Decision 0016 |
| `fn_801A1FBC` | resource root indexed by retail word as host pointers; event colour source as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801A20AC` | slot buttons (displays 3/4) read as guest addresses, their panel record from task slot 1; channel results read at retail +0x25C/+0x260 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A21F8` | card menu payload at retail layout; the sixteen display words cleared as 4-byte guest addresses, not 8-byte pointers past the block; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013; Decision 0016 |
| `fn_801A2304` | card menu payload at retail layout; the sixteen display words cleared as 4-byte guest addresses, not 8-byte pointers past the block | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A2D60` | task flags and state at host +0x18/+0x19 | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801A343C` | scan-complete flag at retail +0x250 cleared as an s32, not an 8-byte pointer | ABI and data assumptions to preserve now; Decision 0009; Decision 0016 |
| `fn_801A388C` | the status's game code and maker compared as characters, not as host-order word and halfword loads (no save was ever found) | Particle callback resource and render contracts (fn_80057038); Decision 0016 |
| `fn_801A3B30` | card menu payload at retail layout (descriptor +0x258 as a guest address, +0x264/+0x268 at retail offsets); TPL entries and records as guest addresses; the module's shared objects declared extern | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A4070` | card menu payload at retail layout (descriptor +0x258 stored as a guest address, +0x264 at its retail offset); the module's shared objects declared extern; the read's callback a pointer | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A49B8` | freed block taken as a pointer | ABI and data assumptions to preserve now |
| `fn_801A49E0` | TPL relocated at retail layout: big-endian header, table, record and data words become guest addresses in host order; pixel and palette bytes left in disc order | ABI and data assumptions to preserve now; Decision 0008; Decision 0016 |
| `fn_801A4B40` | task flags and state at host +0x18/+0x19 | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801A4FFC` | resource root indexed by retail word as host pointers; item lists lbl_802B4DB8 read as guest addresses with u32 counts; task flags and state at host +0x18/+0x19; fn_801C4308 called with its own parameter order | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801A54AC` | task flags and state at host +0x18/+0x19; fn_801C4308 called with its own parameter order | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801A58A0` | resource root indexed by retail word as host pointers | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801A5D08` | task flags and state at host +0x18/+0x19; fn_801C4308 called with its own parameter order | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801A5FD8` | choice table's item lists read as guest addresses with u32 counts; task flags and state at host +0x18/+0x19; fn_801C4308 called with its own parameter order | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801A6344` | task flags and state at host +0x18/+0x19; fn_801C4308 called with its own parameter order | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801A64B4` | payload read from task slot 0 (host +0x28); help display as a guest address, its panel record from task slot 1; message table word converted with HOST() and stored as the record's host text pointer (host +0x50); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013; Decision 0016 |
| `fn_801A64E0` | the 16 displays read as guest addresses at a 4-byte stride, their panel record from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A6554` | the 16 displays read as guest addresses at a 4-byte stride, their panel record from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A65D4` | the 16 displays read and cleared as guest addresses, not past the payload | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A6650` | display read and cleared as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013; Decision 0016 |
| `fn_801A6824` | location file at retail +0x204 read as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A686C` | location file stored at retail +0x204 as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0016 |
| `fn_801A6A88` | shop state's child task words as guest addresses; child visual read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801A6BDC` | shop state's child task words as guest addresses; description text through HOST(); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_801AACB0` | shop state's child task words as guest addresses; child visual read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801AAFAC` | shop state's child task words as guest addresses; child visual read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801AB094` | shop state's child task words as guest addresses; child visual read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801AB328` | shop state's child task words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801AB580` | shop table records at their host layout (items at +0x10); list read from task slot 2 (host +0x38) | ABI and data assumptions to preserve now; Decision 0009; Decision 0012 |
| `fn_801AB98C` | widget cursor read from task slot 3 (retail +0x30, host +0x40, task.h) instead of slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801ABA30` | sprite group words as 4-byte guest addresses (count at retail +0x08); task flags and state at host +0x18/+0x19 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801AC2E4` | discovery table lbl_802ED258 at retail layout; texts read through HOST() | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801AC87C` | discovery table texts read through HOST(); discovery root's slot 2 at host +0x38 (task.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801AD1D4` | menu pool lbl_802B6A18 read in the retail image at the unit's offsets instead of the generated header; shop state names read through HOST() from the party slots' and ship's guest addresses (src/game/include/shop_state.h); fn_801E2EE4/fn_801E2B4C declared with s32 positions, narrowed to s16 at the call | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801AFAA4` | item lists lbl_802B79E4 read as guest addresses with u32 counts; fn_801C4308 called with its own parameter order | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801AFD34` | panel window record read from task slot 1 (host +0x30, task.h) instead of slot 0; callees declared with their definitions' parameters, x column narrowed to s16 at the call | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801B0014` | panel window record read from task slot 1 (host +0x30, task.h) instead of slot 0; callees declared with their definitions' parameters, x column narrowed to s16 at the call | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801B02F4` | item list table read as guest addresses with u32 counts; fn_801C4308 called with its own parameter order | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B057C` | shop state party slots at the retail 0x24 stride; member name read through HOST() from the slot's guest address (src/game/include/shop_state.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B06CC` | shop state party slots at the retail 0x24 stride; member name read through HOST() from the slot's guest address; retail +0x2C cleared as the whole task slot 2 (src/game/include/shop_state.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B0838` | panel window record read from task slot 1 (host +0x30, task.h) instead of slot 0; shop state party slots kept at retail 0x24 stride (asserted) | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B0B2C` | panel window record read from task slot 1 (host +0x30, task.h) instead of slot 0 | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B0B9C` | menu pool lbl_802B6A18 read in the retail image at the unit's offsets instead of the generated header; option lists' item words read as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B11EC` | menu pool lbl_802B6A18 read in the retail image at the unit's offsets instead of the generated header; display modes' item lists read as guest addresses; fn_801E2B4C declared with s32 positions, x narrowed to s16 at the stat rows | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801B1B3C` | rows' item list table read as guest addresses with u32 counts; fn_801C4308 called with its own parameter order | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B1EA0` | shop item lists at the retail 0x144 group stride; entries read as guest addresses through HOST(); fn_801B6BB4 declared with its definition's int parameters (src/game/include/shop_state.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B2310` | task header as SkiesTask: flags at +0x18, slot k at host +0x28 + 8k | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801B2430` | shop state price and balance read as u32 at retail +0x11C/+0x120; fn_801C3C40 and fn_801C4308 called with their own parameter order (src/game/include/shop_state.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B28D4` | menu pool lbl_802B6A18 read in the retail image at the unit's offsets instead of the generated header (cursor lists as guest addresses; stat positions curated as words, lbl_802B8E20); party slots read through src/game/include/shop_state.h, names through HOST(); 16-bit parameters of fn_801C2CBC, fn_801E2EE4, fn_801E2B4C declared as int | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801B42F8` | comparison window record read from task slot 1 (host +0x30, task.h) instead of slot 0; callees declared with their definitions' parameters, s16 values narrowed at the call | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801B5644` | window read from task slot 1 (host +0x30); 16-bit parameter taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0013 |
| `fn_801B5C4C` | task header as SkiesTask: flags at +0x18, slot k at host +0x28 + 8k | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_801B60E8` | widget window record (position) read from task slot 1 (host +0x30, task.h) instead of slot 0 | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B6400` | shop state's child task words as guest addresses; child visual read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801B6420` | window table lbl_802EC01C read through its host layout (text pointer, f32 offset) | ABI and data assumptions to preserve now |
| `fn_801B6838` | lbl_802ED218 records declared as four text pointers (0x20 host bytes), as fn_801B9B48 declares them, so the loader converts all four words | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B6BB4` | resource root indexed by retail word as host pointers | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801B6E5C` | detail tables read from lbl_802EBF7C (strings, then resources) and lbl_802EBFBC (attachments), the host objects that hold them, instead of past the end of lbl_802EBF60; table helpers take an int index narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801B7624` | shop state's child task words as guest addresses; item lists read from task slot 3; description text through HOST(); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_801B914C` | task slots through SkiesTask; shop state's child task word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801B93E8` | task slots through SkiesTask; shop state's child task word as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801B95C8` | shop buy-back list words stored as guest addresses with GUEST(); the 110 words fit the 0x6CC lists block as in retail | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B9810` | shop item list words stored as guest addresses with GUEST(); callees declared with their definitions' s32 parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801B9B48` | shop state's child task words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_801BA9CC` | shop state's child task words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_801BC490` | shop state's child task words as guest addresses; child visual read from task slot 1; model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801BCAF4` | sprite group texture and entries words through their guest addresses; model files' records and texture list through guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801BCFAC` | sprite group texture and entry words read as guest addresses through HOST() (src/game/include/sprite.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801BCFD0` | shop state's child task words as guest addresses; model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801BD5A4` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801BD644` | model file's records word and texture list read through guest addresses; archive entry kept as a pointer | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801BE17C` | discovery table lbl_802ED258 at retail layout; texts returned through HOST(); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801BE670` | shop state's task words as guest addresses; task index read from the host header; lbl_803471B8 declared a pointer | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801BECA8` | shop state's child task words as guest addresses; child visual read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801BFC84` | shop state's child task words as guest addresses; child visual read from task slot 1 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801C0FBC` | shop state read through task slot 0 (host +0x28), not the raw retail +0x24 (src/game/include/task.h, src/game/include/shop_state.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801C1364` | shop state party slots at the retail 0x24 stride; member record word stored as a guest address (src/game/include/shop_state.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801C1E48` | shop state ship fields at retail offsets; ship name word at +0xC8 stored as a guest address (src/game/include/shop_state.h) | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801C2FA0` | shop state's child task words as guest addresses; child slots 1 and 2 through SkiesTask | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801C3050` | shop state's child task words as guest addresses; child slots 1 and 2 through SkiesTask | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012 |
| `fn_801C3A90` | shop state's child task words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0012; Decision 0013 |
| `fn_801C3C40` | resource root indexed by retail word as host pointers; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801C3F5C` | resource root's texture table read from word 4 (host slot) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C3FFC` | resource root's texture table stored in word 4 (host slot) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C402C` | resource root's texture table released from word 4 (host slot) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C4074` | sprite group words and texture list chain through guest addresses; key as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C4228` | resource root indexed by retail word; owner list's retail address mapped to its host slot; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801C4308` | fn_801D68C4 returns a pointer, passed on untruncated; resource root indexed by retail word; entry list's retail address mapped to its host slot | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C441C` | sprite group words and texture list chain through guest addresses; key as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C45D4` | sprite group words and texture list chain through guest addresses; key as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801C47E4` | sprite group words and texture list chain through guest addresses; key as u32; null list returns 0 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C4B88` | sprite group words and texture list chain through guest addresses; key as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C4D00` | sprite group words and texture list chain through guest addresses; key as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C516C` | model file's records word and texture list read through guest addresses; root as host pointers | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C5228` | model file's records word and texture list read through guest addresses; root as host pointers | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C5398` | the render-state record on its stack is the 0x28 bytes fn_801CAD3C fills, not 0x24 (ASan stack-buffer-overflow when the save menu opens) | Retail bugs the port must handle |
| `fn_801C5570` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801C5AB4` | actor record slot as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801C5B44` | actor record slot as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801C5BF4` | actor record slot and record motion list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801C5D88` | actor record slot and record motion list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801C5DEC` | actor at retail layout; collision volume list transform words as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801C6248` | loader record in the host layout (`loader.h`) | ABI and data assumptions to preserve now |
| `fn_801C6308` | loader record in the host layout | ABI and data assumptions to preserve now |
| `fn_801C6384` | loader record in the host layout | ABI and data assumptions to preserve now |
| `fn_801C63EC` | loader record in the host layout; failed open frees it | ABI and data assumptions to preserve now; Retail bugs the port must handle |
| `fn_801C64DC` | loader record in the host layout; AKLZ header read big-endian; failed open frees it | ABI and data assumptions to preserve now; Retail bugs the port must handle |
| `fn_801C6714` | loader record in the host layout; AKLZ header read big-endian | ABI and data assumptions to preserve now |
| `fn_801C6BC8` | loader record in the host layout | ABI and data assumptions to preserve now |
| `fn_801C6C7C` | loader record in the host layout | ABI and data assumptions to preserve now |
| `fn_801C6E14` | loader record in the host layout | ABI and data assumptions to preserve now |
| `fn_801C6F1C` | loader record in the host layout | ABI and data assumptions to preserve now |
| `fn_801C74D0` | loader record in the host layout | ABI and data assumptions to preserve now |
| `fn_801C7D0C` | retail layout with guest addresses in its 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C8828` | POF0 pointer words relocated to guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C8994` | Model handle is a u32 guest address stepped in place | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801C8CC0` | texture list, name records and cache slot read through guest addresses; texture key passed as a u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801C8DF0` | model files' records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801CACEC` | render-state record passed on as a pointer | ABI and data assumptions to preserve now |
| `fn_801CB12C` | Ninja vertex list read as host-order 32-bit words | ABI and data assumptions to preserve now |
| `fn_801CB1AC` | Ninja vertex list read as host-order 32-bit words | ABI and data assumptions to preserve now |
| `fn_801CB244` | Ninja vertex list read as host-order 32-bit words | ABI and data assumptions to preserve now |
| `fn_801CB380` | Ninja vertex list read as host-order 32-bit words | ABI and data assumptions to preserve now |
| `fn_801CB8E0` | fade quads written from their C reference (asm unit) | Assembly-owned replacement boundaries |
| `fn_801CBD48` | request queue's host layout; output slot and priority in the loader's host record | ABI and data assumptions to preserve now |
| `fn_801CBE38` | request queue's host layout; length and priorities from the loader's host record; next link read before the request is freed | ABI and data assumptions to preserve now; Retail bugs the port must handle |
| `fn_801CC0A0` | request owner taken as its handle | ABI and data assumptions to preserve now |
| `fn_801CC0E4` | request queue's host layout; owner taken as its handle | ABI and data assumptions to preserve now |
| `fn_801CC1A4` | request owner taken as its handle; path word tested whole | ABI and data assumptions to preserve now |
| `fn_801CC1B4` | request queue's host layout; host-size allocations; owner returned as a handle | ABI and data assumptions to preserve now |
| `fn_801CC2A0` | request queue's host layout; host-size allocations; owner returned as a handle | ABI and data assumptions to preserve now |
| `fn_801CC3C4` | loader record in the host layout; failed allocation frees it | ABI and data assumptions to preserve now |
| `fn_801CC600` | loader result slot kept as a pointer | ABI and data assumptions to preserve now; Retail bugs the port must handle |
| `fn_801CED24` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CED60` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CED9C` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CEDD8` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CEE14` | render flags as a u32 | ABI and data assumptions to preserve now |
| `fn_801CEE4C` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CEE84` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CEEBC` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CEEF4` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CEF30` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CEF6C` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CEFA8` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CEFE4` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF020` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF058` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF090` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF0C8` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF0F8` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF128` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF158` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF188` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF1B8` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF1E8` | render stager takes and stages its arguments as pointers | ABI and data assumptions to preserve now |
| `fn_801CF218` | Pointer argument and source slot as `void *`, as its siblings | ABI and data assumptions to preserve now |
| `fn_801CF248` | staged arguments cleared as whole pointers | ABI and data assumptions to preserve now |
| `fn_801D0B50` | arena base and cursor as pointers | ABI and data assumptions to preserve now |
| `fn_801D0BA8` | returns the arena cursor as a pointer | ABI and data assumptions to preserve now |
| `fn_801D0BC0` | sort nodes at retail layout with guest links; list address as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D0DCC` | arena size and total as u32; length passed as an int | ABI and data assumptions to preserve now |
| `fn_801D0ED4` | recording opened with an int length and mode | ABI and data assumptions to preserve now |
| `fn_801D0F80` | deferred lists replayed through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D129C` | list heads and sentinel nodes as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D1434` | display-list arena four times its retail size | ABI and data assumptions to preserve now |
| `fn_801D184C` | Model handle as a guest address; recorded list size in its own variable | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D1C04` | TV format names read as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D24D0` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D25DC` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D2A64` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D30DC` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D3360` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D3574` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D38D4` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D3BC8` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D4A2C` | sprite group and capture texture list chain read through guest addresses (sprite_quads.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D4C9C` | as fn_801D4A2C, with the render-state push | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D4F54` | as fn_801D4A2C, with the render-state push | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D51C4` | model file's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D5210` | menu sprite model's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D525C` | menu sprite model's records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D52A8` | draw mode and flags as u32; emitter declared as defined; menu sprite model's texture list through guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801D52F4` | pcwindow.mld texture list through guest addresses; called with fn_801D5DD8's six floats | ABI and data assumptions to preserve now; Caller/callee prototype width mismatches; Decision 0008 |
| `fn_801D5340` | command.mld texture list through guest addresses; called with fn_801D5DD8's six floats | ABI and data assumptions to preserve now; Caller/callee prototype width mismatches; Decision 0008 |
| `fn_801D538C` | C from its reference; group words as guest addresses; host sprite records in the ring | Assembly-owned replacement boundaries; Decision 0008 |
| `fn_801D56C8` | as fn_801D538C, with the render-state push | Assembly-owned replacement boundaries; Decision 0008 |
| `fn_801D5A50` | as fn_801D56C8 | Assembly-owned replacement boundaries; Decision 0008 |
| `fn_801D5DD8` | as fn_801D56C8 (angle in s16 units, mode from lbl_80347620) | Assembly-owned replacement boundaries; Decision 0008 |
| `fn_801D616C` | sprite group at retail layout, texture records and entries guest addresses (sprite.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D61F4` | C from its reference; group words as guest addresses; saturating s16 | Assembly-owned replacement boundaries; Decision 0008 |
| `fn_801D6398` | as fn_801D61F4, always allocated | Assembly-owned replacement boundaries; Decision 0008 |
| `fn_801D6528` | whole-function asm written from its C reference | Assembly-owned replacement boundaries |
| `fn_801D65B4` | C from its reference; saturating u8 | Assembly-owned replacement boundaries |
| `fn_801D668C` | menu sprite model's records word and texture list read through guest addresses on release | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D66D4` | menu sprite model's records word and texture list read through guest addresses; model path lbl_802C4478 declared as bytes | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D6738` | model files' records word and texture list read through guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_801D67DC` | model files' records word and texture list through guest addresses; resources at sizeof(SpriteResource) | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_801D6850` | sprite ring 8 bytes longer for host-size records | ABI and data assumptions to preserve now |
| `fn_801D68C4` | sprite resource data and offset table read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D68DC` | sprite resource table and file freed through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D6944` | sprite resource table freed through its guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D6998` | sprite file converted to host order; resource and relocated group words as guest addresses | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008 |
| `fn_801D6A74` | ARAM sprite file converted to host order; resource and relocated group words as guest addresses | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008 |
| `fn_801D6B58` | sprite file read by path converted; resource and relocated group words as guest addresses | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008 |
| `fn_801D6E58` | pad read written from its C reference (asm unit) | Assembly-owned replacement boundaries |
| `fn_801D72A0` | whole-function asm written from its C reference | Assembly-owned replacement boundaries |
| `fn_801D732C` | whole-function asm written from its C reference; full int result | Assembly-owned replacement boundaries |
| `fn_801D73F0` | whole-function asm written from its C reference | Assembly-owned replacement boundaries |
| `fn_801D78EC` | triangle/box record at its 0x30-byte layout: enabled word at +0x08, colour at +0x0C | ABI and data assumptions to preserve now |
| `fn_801D7C44` | texture list, name record and cache slot words as guest addresses; key as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D7ED4` | sprite group at retail layout, texture records and entries guest addresses, origin at +0x14 (sprite.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D80A0` | texture list, name records and cache slot read through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D8118` | sprite group and owner passed as pointers instead of s32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_801D81C0` | sprite group at retail layout (sprite.h); sprite records in the host layout fn_80005D98 reads | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D843C` | sprite group, texture list, name and cache records at retail layout with guest addresses (sprite.h, sprite_quads.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801D8818` | sprite group and texture list passed as pointers instead of u32 | ABI and data assumptions to preserve now |
| `fn_801DA484` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DA51C` | chunk header in host order; resolved offsets as guest addresses; 'g' mark on the host word's high byte | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DA6A8` | relocated to guest addresses (signed relative offsets) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DA748` | relocated to guest addresses (signed relative offsets) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DAA5C` | relocated to guest addresses (signed relative offsets) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DAE18` | model texture list to host order, relocated to guest addresses; base as a host pointer | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DAEB8` | model file to host order (`model_data.h`), relocated to guest addresses; second relocation skipped | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008 |
| `fn_801DB124` | texture table reached by host pointer arithmetic | ABI and data assumptions to preserve now |
| `fn_801DB1A4` | texture table reached by host pointer arithmetic | ABI and data assumptions to preserve now |
| `fn_801DB244` | texture table reached by host pointer arithmetic | ABI and data assumptions to preserve now |
| `fn_801DB2C8` | work record at retail layout with guest addresses; host pointer arithmetic | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DB528` | work record at retail layout with guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DB818` | work record at retail layout with guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DBA0C` | task table cleared as sixteen pointers | ABI and data assumptions to preserve now |
| `fn_801DBA70` | `<stdarg.h>` varargs; no PPC back-chain walk | ABI and data assumptions to preserve now; Diagnostic stack-frame boundary: fn_8023369C |
| `fn_801DC62C` | boot written from its C reference (asm unit); heaps and buffers doubled; no GQR setup; display-list heap four times its retail size | Assembly-owned replacement boundaries; ABI and data assumptions to preserve now |
| `fn_801DD7D8` | keyframe value and delay halfwords at offset ^ 2 (host order by words) | ABI and data assumptions to preserve now |
| `fn_801DD8EC` | keyframe value and duration halfwords at offset ^ 2 (host order by words); step stored in the host state layout (+0x1A) | ABI and data assumptions to preserve now |
| `fn_801DDC48` | texture lists at retail layout with guest-address entries and cache-record words | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DDF48` | texture list, cache record and slot at retail layout with guest-address links; 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801DE504` | slot's texture lists at retail layout with guest-address entries; model handle passed as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DE5F8` | slot's texture lists at retail layout with guest-address entries; model handle passed as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801DF450` | route path header at its host size, keyframes after it; a spare keyframe for retail's store past the last | ABI and data assumptions to preserve now; Retail bugs the port must handle |
| `fn_801DF500` | vertex set records at retail 0xC bytes with guest addresses; Ninja object tree at retail layout (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DF600` | Ninja object tree at retail layout, model vertex list a guest address (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DF94C` | vertex set header at retail 0x50 bytes, records slot a guest address (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DF988` | vertex set built in retail layout: 0x50 header, 0xC records, 0x1C entries, guest-address slots (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DFA9C` | vertex set records with guest addresses; vertex chunk headers from host-order words (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DFB7C` | vertex set records with guest addresses; vertex chunk headers from host-order words (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DFC5C` | vertex set records with guest addresses; vertex chunk headers from host-order words (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801DFDB0` | vertex set header at retail 0x50 bytes, records slot a guest address (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E04E8` | Ninja object tree and vertex set records at retail layout; vertex chunk headers from host-order words (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E06E0` | vertex set header at retail 0x50 bytes, tree and records slots guest addresses (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E0AC0` | Ninja object tree and vertex set records at retail layout; vertex chunk headers from host-order words (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E0CB8` | vertex set header at retail 0x50 bytes, tree and records slots guest addresses (vertex_set.h) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E1138` | arena node header at retail layout; value and links as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E13B0` | arena list heads at retail layout; node value and link as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E15FC` | arena node links and list head as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E184C` | arena node header at retail layout; value and links as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E1AC8` | arena list heads at retail layout; node data and link as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801E1CCC` | arena list drain through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E1D30` | arena list drain through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E1D94` | arena list drain through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E1DF8` | arena list heads and node links as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E1F3C` | text record link as a guest address; heap index as s32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E203C` | character code stored lead byte first; GXColor passed by value; FIFO stores via `skies_fifo_f32` | ABI and data assumptions to preserve now; GX FIFO render boundaries |
| `fn_801E236C` | text record at retail layout with its link as a guest address; colour stored as an RGBA word | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E26E0` | font tables, glyph tables and bitmaps reached through guest addresses; a code in no table returns no glyph; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Retail bugs the port must handle; Decision 0013 |
| `fn_801E2800` | heap index as s32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_801E2944` | heap index as s32 | ABI and data assumptions to preserve now |
| `fn_801E2A60` | text record link as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E2B4C` | text record link as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801E2DB4` | text record link as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E2EE4` | text record link as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E3010` | `<stdarg.h>` varargs; text record link as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801E31B4` | returns the advanced destination, as retail's r3 does for fn_8010C0E4; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_801E33C8` | FontData.US converted to host byte order; offsets relocated to guest addresses; magic bytes taken from the value | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11) |
| `fn_801E34C8` | text list head and tail cleared as whole pointers | ABI and data assumptions to preserve now |
| `fn_801E3718` | font scratch buffer kept as a pointer; text list tail cleared as a whole pointer | ABI and data assumptions to preserve now |
| `fn_801E3874` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801E3BB4` | track state at retail layout; cursors and table words as guest addresses | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008 |
| `fn_801E3D20` | track state at retail layout; cursors and table words as guest addresses | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008 |
| `fn_801E448C` | Next key's address kept as a pointer instead of in the u32 count | ABI and data assumptions to preserve now |
| `fn_801E461C` | Next key's address kept as a pointer instead of in the u32 count | ABI and data assumptions to preserve now |
| `fn_801E48A8` | directory record address computed on the archive pointer instead of a u32 | ABI and data assumptions to preserve now |
| `fn_801E4984` | archive passed and offset as a pointer instead of an s32 | ABI and data assumptions to preserve now |
| `fn_801E49D8` | archive header and directory to host order right after the load (`archive_data.h`) | ABI and data assumptions to preserve now |
| `fn_801E4CB0` | Guest model handle; hooks and renderer stages get the host pointer | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E5148` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801E583C` | actor and script state at retail layout with guest-address slots; texture list local at function scope | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801E5DF0` | actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801E5F8C` | actor at retail layout with guest-address motion and animation state slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801E6B5C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801E6C3C` | Ninja object model and child/sibling words as guest addresses; stages get the host pointer | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E6F88` | Guest model handle; blend records passed as host pointers, their motion words converted | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E7194` | Guest model handle; motions passed as host pointers without u32 casts | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E735C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801E74D0` | boot work buffer passed on as a pointer | ABI and data assumptions to preserve now |
| `fn_801E7580` | Ninja child/sibling links as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E75C0` | Ninja child/sibling links as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E7600` | Ninja child/sibling links as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E7654` | Motion header at retail layout; node data and key array words as guest addresses; unset cursors skip the stepped lookups | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E78C8` | Motion header at retail layout; node data words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E7B2C` | Motion header at retail layout; node data words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E7E5C` | Table texture units loaded and stored big-endian; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801E8004` | Table texture units loaded and stored big-endian; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801E81AC` | Ninja object words as guest addresses; texture units copied big-endian into the host table | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E8360` | Ninja object model, polygon list and child/sibling words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E84C0` | Texture coordinate table sized from its host structs | ABI and data assumptions to preserve now |
| `fn_801E85BC` | Table texture units read and written big-endian; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801E86A0` | Ninja object model, polygon list and child/sibling words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E89D0` | Ninja object words as guest addresses; strip texture units loaded and stored big-endian | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801E8CA4` | task header at host layout; actor and script state at retail layout with guest-address slots; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_801EA2DC` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801EA974` | line colour passed as its packed ARGB word; the second vertex given the same colour where retail read uninitialised stack | ABI and data assumptions to preserve now; Packed color conversion and equality contracts; Retail bugs the port must handle |
| `fn_801EAF00` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801EB01C` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801EC854` | task header at host layout; actor and script state at retail layout with guest-address slots | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801F01E4` | growth tables (experience words, skill grade halfwords) converted to host byte order after the raw copy | ABI and data assumptions to preserve now |
| `fn_801F1590` | query rows at retail layout; item record (+0x0C) and description text (+0x10) as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801F1F80` | query rows at the retail 0x14 stride; data (+0x0C) and text (+0x10) words as guest addresses | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0008; Decision 0012 |
| `fn_801F224C` | query rows at the retail 0x14 stride; entry and text words as guest addresses; fill bounded to six rows; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801F2518` | query rows at the retail 0x14 stride; name and text words as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0012; Decision 0013 |
| `fn_801F48AC` | description text read from its own table by category and returned as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0012 |
| `fn_801F5468` | the discovery request block and its effect state (effect_state.h) at retail layout: the block's +0x1C and the state's arrays as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F570C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F57F8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F58B8` | task record cursor (+0x1C) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F593C` | task record cursor (+0x1C) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F59C0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F5A74` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F5B14` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F5BB4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F5C30` | return stack and task-record cursor as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F5CCC` | jump offset added as s32; record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F5D08` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F5D7C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F5EB4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F5F50` | jump offsets added as s32; record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F6044` | jump offset added as s32; record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F60C4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F7158` | script file to host order before the copies (`script_data.h`); body, cursor and entry-table slots as guest addresses; no read past the staging block | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008 |
| `fn_801F72F8` | script body, task records and entry table as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F7500` | camera path slot as a guest address; path word +0x04 as a u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F773C` | camera path slot as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F7958` | cursor, task records, lazy buffer and camera path as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F7B14` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F7C18` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F7CD8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F7D2C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F7F98` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F8158` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801F8608` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F88D4` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801F8D0C` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F8F7C` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F9120` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F934C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F9454` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F95C0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F9614` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F9668` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F9708` | effect handle as a u32; task-record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F984C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F98E8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F9988` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F9C18` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801F9EA8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FA060` | effect handle as a u32; task-record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FA1D0` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FA290` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FA398` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FA4C0` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FA630` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FABDC` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801FB120` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801FB664` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801FBBA8` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FBD9C` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FBF90` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FC184` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FC408` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FC68C` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FCAAC` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801FCFF0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FD1D0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FD264` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FD44C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FD54C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FD584` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FD668` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FD850` | Task record cursor (+0x1C) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FDC70` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FDCDC` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FDDB0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FDE70` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FDF0C` | task record cursor as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801FDFB8` | task record cursor as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801FE06C` | task record cursor as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801FE21C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FE310` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FE560` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FE7A0` | task record cursor as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_801FE960` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FEB08` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FEB40` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FEB78` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FEBFC` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FEC80` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FED04` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FEDD0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FEE54` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FEF48` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FEF80` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FF05C` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FF0F8` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FF13C` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FF210` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FF380` | task record cursor as a guest address; relative offset added signed; task object from host slot 0, script state slot as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801FF470` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801FF604` | task record cursor as a guest address; task object from host slot 0; actor record and parameter list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_801FF714` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FF8D4` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FFA60` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FFC20` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FFDB4` | Task record cursor (+0x1C) as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FFE3C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FFEF0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_801FFFA4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802000A0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020014C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802001F8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80200460` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80200634` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802007C0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802009C4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80200B90` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80200CE4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80200DF4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80200F88` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80200FC4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80201228` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80201458` | task record cursor as a guest address; relative offset added signed; script state and target slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020184C` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_802019F8` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80201B6C` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80201CE0` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80201E54` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80202004` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_802021B8` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_802023BC` | task record cursor as a guest address; camera read at retail offsets | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80202DEC` | camera path slot and task-record cursor/object as guest addresses; camera read at retail offsets | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802034B0` | task cursor and path as guest addresses; camera eye (+0x08) read as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80203FFC` | task cursor and path as guest addresses; camera eye (+0x08) read as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802049BC` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80204BE8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80204CD0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80204E28` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80204F04` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802051D0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020527C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802056A8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802057E0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802058F8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80205A3C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80205C24` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80205E48` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80205F14` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802060D4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020623C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80206424` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020660C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80206904` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80206AB0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80206EA8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80206FF4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207130` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020726C` | task record cursor as a guest address; camera read at retail offsets | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020731C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207368` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802073B4` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207428` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802074B0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207554` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207630` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207738` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207830` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207A40` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207C2C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207CD0` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80207ED0` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80208044` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80208234` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80208424` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802085CC` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80208774` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802088D8` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80208A20` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80208C08` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80208D9C` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80208F30` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80209028` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80209238` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80209330` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80209548` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_802097C0` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80209974` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80209B94` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80209D74` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80209ED8` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8020A048` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020A168` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020A2C8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020A338` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020A584` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020A734` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020A938` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020AAA8` | task record cursor and posted object as guest addresses; post words as u32; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020AE04` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020B4AC` | task record cursor and posted object as guest addresses; post words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020B670` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020B80C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020B8AC` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020B94C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020B9EC` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020BAE0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020BB8C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020BC38` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020BCF4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020BDB0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020BEE8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020C390` | retail-image event pool; task record cursor, chest actor record and record list as guest addresses | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020CBA4` | task-record cursor and return stack as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8020CEB4` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020D1C0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020D2A8` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8020D488` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8020D668` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8020D848` | task record cursor and posted object as guest addresses; post words as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8020DA2C` | discovery table name and the actor's texture list (+0x100) read through guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry; text node colour as the packed 0xAARRGGBB word | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8020DBC4` | task record at its retail 0x34 bytes (the object words as guest addresses, not shifting type and cursor 8 bytes); the request block and its effect state at retail layout | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020DD1C` | task record words and discovery entry list as guest addresses; message handle as u32; scpteve pool from the retail image; discovery table at retail layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0005; Decision 0008; Decision 0009; Decision 0013 |
| `fn_8020EAF4` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020EEE8` | effect handle as a u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020EF30` | task record at its retail 0x34 bytes (the object words as guest addresses, not shifting type and cursor 8 bytes; the Pirate's Grave discovery ran the script `if` on it) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020F154` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020F278` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020F3D4` | `<stdarg.h>` varargs; task records in the retail layout (object and cursor as guest addresses, post result as u32); path object allocated at retail 0x44 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020F7F8` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020F934` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8020F998` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020FB10` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020FC7C` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020FDE0` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8020FF44` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80210064` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802100C8` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_8021026C` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80210450` | script body, cursor and entry table as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80210550` | script body, cursor and entry table as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8021067C` | script body and entry table as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802107A4` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80210860` | task records in the retail layout (object and cursor as guest addresses, post result as u32) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802109E8` | task records at retail layout behind a guest address; object as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_80210B44` | task records at retail layout behind a guest address; object as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0013 |
| `fn_80210CE4` | task records behind a guest address; callback entry at host layout | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80210D7C` | task records at retail layout behind a guest address; object as a guest address; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80210EA4` | task records behind a guest address; callback entry at host layout | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80210F74` | task records behind a guest address; linked object as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80211058` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802110E8` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8021116C` | task records behind a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80211298` | cursor slot taken as `GuestPtr *`; task-record link and cursor as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802114AC` | lazy buffer and its cursors as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80211D90` | pad channel handle as an s32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80212130` | script body, cursor, task records, lazy buffer and entry table as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_802126C8` | script body, cursor and entry table as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802137D0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802138A0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802138E0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80213920` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802139F8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80213DD0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80213FE8` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214270` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214908` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214954` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214994` | task record cursor as a guest address; relative offset added signed | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802149E0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214A20` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214A60` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214AA0` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214B28` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214C04` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214CDC` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214D6C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214DFC` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214E8C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214F1C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80214FAC` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8021503C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8021507C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802150BC` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802150FC` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8021528C` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80215368` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80215444` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80215590` | task record cursor as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802159E0` | stream pool at retail layout; partners, owner and channel names as guest addresses; .dsp headers put into host order | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80215EA0` | stream path passed on as a pointer | ABI and data assumptions to preserve now |
| `fn_80215F14` | stream path passed on as a pointer; handle widened from the u32 channel id | ABI and data assumptions to preserve now |
| `fn_80216030` | stream slot read callback through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802163FC` | stream slot callback takes its slot as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80216744` | stream refill through guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802168CC` | paired stream open; partners, owner, buffer and path as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80216A9C` | stream slot setup through guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80216CA4` | current track tested as a whole pointer | ABI and data assumptions to preserve now |
| `fn_80217790` | playback slot handles as u32 | ABI and data assumptions to preserve now |
| `fn_80217830` | stream pool at retail layout (from `port/nonmatching`) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80217B98` | playback slot handles as u32 | ABI and data assumptions to preserve now |
| `fn_80217C24` | playback slot handles as u32 | ABI and data assumptions to preserve now |
| `fn_80217CB0` | stream pool at retail layout | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80217FF4` | track table and playback slots at retail layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_802182F4` | `<stdarg.h>` varargs, the first (kind, mode) pair included, as every caller declares it; each narrowed to s8 | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80218678` | stream pool and track table at retail layout (from `port/nonmatching`); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80218DDC` | stream pool at retail layout | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802193BC` | track table at retail layout; bank and sample blocks as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80219834` | track table at retail layout; bank block as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80219B7C` | track at retail layout; bank converted to host byte order before the MusyX push | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80219C84` | sound shutdown reads guest addresses from the block | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80219D78` | stream buffers and the stream callback's user word as guest addresses; fn_8026F33C's stack-passed 8-bit parameters declared int, as its widened definition takes them | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8021A044` | audio free hook takes a pointer | ABI and data assumptions to preserve now |
| `fn_8021A06C` | audio allocation hook returns its block | ABI and data assumptions to preserve now |
| `fn_8021BF80` | digit task payload is the host WindowEffect at sizeof; owner task at host +0x1F8; payload in task slot 0; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8021C0BC` | texture list at retail {entries, count} layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8021C62C` | window box's texture list (+0x98) a guest address; icon payloads (host WindowEffect) at host size; fn_8021BF80 in definition order; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0009; Decision 0010; Decision 0013 |
| `fn_8021D648` | texture list at retail {entries, count} layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8021D8D8` | texture list at retail {entries, count} layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8021DC68` | texture list at retail {entries, count} layout | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8021E75C` | texture list at retail {entries, count} layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8021EDE0` | texture list keeps its retail 8 bytes {GuestPtr entries; u32 count}, so the count is read at +0x04 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8021EE1C` | texture list at retail layout; entries and name words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8021EF80` | frame written into the host payload; sprite record's texture list and frame table as host pointers (no (u32) cut); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0010; Decision 0013 |
| `fn_8021F0EC` | host WindowEffect payload (sprite record at +0x18); fn_8021EEF4 in definition order | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8021F330` | host WindowEffect payload; effect timer at host +0x204; child copy at sizeof with its own frame table; fn_8021EEF4 in definition order | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8021F8A8` | host WindowEffect payload; window effect timer at host +0x204 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_8021FC5C` | host WindowEffect payload; window effect timer at host +0x204 | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80220074` | host WindowEffect payload; effect timer at host +0x204; child copies at sizeof with their own frame table | ABI and data assumptions to preserve now; Decision 0009; Decision 0010 |
| `fn_80222010` | capsule volume at retail layout with guest-address vector words; capsule words as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80222128` | volume at retail layout with guest-address vector words | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80222224` | collision volume at retail 0x11C with its vector words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022291C` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80222B30` | volume list words as u32; match context at retail layout with guest-address volume words | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80222C80` | guest addresses for 4-byte pointer slots (see the header); the name's value stored as its big-endian halves, mask at +0x10 and id at +0x12 | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_80222E00` | guest addresses for 4-byte pointer slots (see the header); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80222F14` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008; Decision 0009 |
| `fn_802233EC` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802234D4` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80223628` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022377C` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802239A4` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80223A34` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80223B88` | retail layout with guest addresses in its 4-byte pointer slots (see the header); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80223FB4` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80224040` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802241B0` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022436C` | retail layout with guest addresses in its 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022445C` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80224588` | retail layout with guest addresses in its 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80224674` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80224768` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80224884` | retail layout with guest addresses in its 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802249CC` | guest addresses for 4-byte pointer slots (see the header); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80224D08` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80224F28` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802250E4` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80225330` | retail layout with guest addresses in its 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802254A0` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802256A0` | retail layout with guest addresses in its 4-byte pointer slots (see the header); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80225958` | guest addresses for 4-byte pointer slots (see the header); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80225B74` | guest addresses for 4-byte pointer slots (see the header); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80225CAC` | retail layout with guest addresses in its 4-byte pointer slots (see the header); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80225E58` | guest addresses for 4-byte pointer slots (see the header); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80225EDC` | guest addresses for 4-byte pointer slots (see the header) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80225F58` | guest addresses for 4-byte pointer slots (see the header); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80226120` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80226170` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80226354` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8022638C` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_8022642C` | host task header (`task.h`); a freed task detaches its children (keeping their inherited 0x20 flag) | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11); Decision 0009 |
| `fn_80226670` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80226704` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_802267AC` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80226848` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_802268E8` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80226AE8` | host task header (`task.h`) | ABI and data assumptions to preserve now; Decision 0009 |
| `fn_80226BD0` | whole-function asm from its C reference; capture state at retail layout | Assembly-owned replacement boundaries; ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80226D14` | capture list, name record, cache record and slot chain as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80226DC4` | cache records (and capture list and name) as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80226EFC` | cache records (and capture list and name) as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80227068` | cache records (and capture list and name) as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80227268` | cache records (and capture list and name) as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_802273E0` | texture archive table by host arithmetic; name/record/slot words as guest addresses; binding released while the node is live | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008 |
| `fn_802275A4` | texture lists, name records and cache records as guest addresses; host node layout; heap index as s32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80227810` | texture lists, name records and cache records as guest addresses; host node layout; heap index as s32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80227AF0` | texture archive to host order; host pointer arithmetic; host node layout; heap index as s32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80227D5C` | GVR image to host order; descriptor on the heap; name record and list as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80227E84` | cache records (and capture list and name) as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802280D4` | cache records (and capture list and name) as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802281DC` | cache records (and capture list and name) as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022839C` | interpolation set's tracks word (+0x18 of the hard-coded 0x1C-byte header) stores GUEST(header + 0x1C) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80228418` | interpolation set tracks word (word 6, +0x18) is read as a guest address through HOST() | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022842C` | interpolation set tracks word (+0x18) and each track's output word (+0x0C) are guest addresses; tracks stay at the retail 0x5C stride | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802285AC` | interpolation track's output word (+0x0C) is a guest address written through HOST(); track stays at its retail 0x5C bytes | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802287BC` | interpolation set tracks word (+0x18) is a guest address read through HOST(); tracks at the retail 0x5C stride | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802287F4` | interpolation set tracks word (+0x18) is a guest address read through HOST(); header stays at the retail 0x1C bytes | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80228C50` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80228E00` | model record and texture list words as guest addresses; music handle as u32; path as a pointer | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80229124` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802293E0` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802295D0` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022975C` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802297C4` | model records, lists, wrappers and meshes as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80229D74` | model records, lists, wrappers and meshes as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80229E54` | model records, lists, wrappers and meshes as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022A2E4` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022A38C` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022A46C` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022A548` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022A854` | cache directory entries keep retail size; ARAM upload completes at once | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11) |
| `fn_8022ACA8` | cache read from ARAM completes at once | ABI and data assumptions to preserve now; Recovered 2026-09-27 (batch 11) |
| `fn_8022AE94` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022B0B8` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022B808` | model record and texture list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022B960` | matrix stack base and top copied as pointers | ABI and data assumptions to preserve now |
| `fn_8022C56C` | camera input lbl_803118DC +0x3C (the pending field-of-view transition, the address of another 0x40-byte camera input) is a guest address read through HOST(); input stays at its retail 0x40 bytes | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022C9D4` | camera input lbl_803118DC +0x3C (the pending field-of-view transition, the address of another 0x40-byte camera input) is a guest address read through HOST(); input stays at its retail 0x40 bytes | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022CE28` | camera input lbl_803118DC +0x3C (the pending field-of-view transition, the address of another 0x40-byte camera input) is a guest address read through HOST(); input stays at its retail 0x40 bytes | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022D384` | camera at retail layout; eye (+0x08) and rotation (+0x0C) as guest addresses; matrix stack base and top copied as pointers; atan2 declared with double parameters | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8022D9C4` | camera and current request at retail layout; position/context words copied guest to guest | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022DAE8` | current request and camera at retail layout; caller's position/context stored and compared as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022DBC8` | current request at retail layout; saved position/context stored as guest addresses; module statics extern | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022DCC4` | current request at retail layout; default position/context stored as guest addresses; module statics extern | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022E258` | material words accessed as retail words over host-order 16-bit units; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8022E4CC` | material words accessed as retail words over host-order 16-bit units; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8022E734` | object model and list words as guest addresses; vertex chunk halfwords indexed ^1 in host-order words; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8022E964` | Ninja object child and sibling links as guest addresses; inline helper made `static inline` | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022F0CC` | Ninja object child and sibling links as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8022F408` | material words accessed as retail words over host-order 16-bit units; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8022F580` | chunk cursors as pointers to the polygon list's 16-bit units instead of u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_8022F6B8` | Ninja object links as guest addresses; inline's chunk cursors as 16-bit unit pointers | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022FCE4` | chunk cursors as pointers to the polygon list's 16-bit units instead of u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8022FDA0` | path record distance and point arrays and object model word as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Decision 0013 |
| `fn_802301A0` | object model word as a guest address; vertex chunk header halves read from host-order words | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80230280` | path point array and model word as guest addresses; host-order vertex header halves; count starts at 0 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Retail bugs the port must handle |
| `fn_80230634` | path distance array and model word as guest addresses; host-order vertex header halves; count starts at 0 | ABI and data assumptions to preserve now; Decision 0008; Decision 0010; Retail bugs the port must handle |
| `fn_80230BD4` | object model and list words as guest addresses; vertex chunk type and size from host-order word halves; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80230D10` | object model and list words as guest addresses; vertex chunk type and size from host-order word halves; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80230E48` | path record point array as a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0010 |
| `fn_80230FCC` | chunk model's vertex and polygon list words as guest addresses; radius at retail +0x14 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8023109C` | current-command record's data and target kept as pointers | ABI and data assumptions to preserve now |
| `fn_8023152C` | whole-function asm from its C reference; GXColor by value to the bridge | Assembly-owned replacement boundaries |
| `fn_80252E4C` | TPL table at retail layout, its entries a guest address | ABI and data assumptions to preserve now; Decision 0008; Decision 0016 |
| `fn_80252E5C` | TPL slot freed as the host pointer it holds, not a u32 | ABI and data assumptions to preserve now; Decision 0016 |
| `fn_8025ECBC` | the store as retail; reports the seed to --trace-seeds (host tooling) | ABI and data assumptions to preserve now |
| `fn_80267934` | sequence lists walked as host SEQ_INSTANCEs; public id a u32; next link read before seqStop | ABI and data assumptions to preserve now; Retail bugs the port must handle |
| `fn_80267990` | sequence lists walked as host SEQ_INSTANCEs; public id a u32; next link read before seqStop | ABI and data assumptions to preserve now; Retail bugs the port must handle |
| `fn_8026A888` | retail synth voice byte offsets mapped to host members (midiSet, section) | ABI and data assumptions to preserve now |
| `fn_8026A8BC` | retail synth voice byte offsets mapped to host members (portamento) | ABI and data assumptions to preserve now |
| `fn_8026ED50` | stream table walked as host StreamInfo entries (`musyx_stream.h`) | ABI and data assumptions to preserve now |
| `fn_8026F1C8` | stream mix bytes written by member on the host StreamInfo; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8026F20C` | stream table walked as host StreamInfo entries; voice and mix members | ABI and data assumptions to preserve now |
| `fn_8026F7D8` | stream table walked as host StreamInfo entries; ADPCM coefficient members | ABI and data assumptions to preserve now |
| `fn_802717C4` | stream table walked as host StreamInfo entries | ABI and data assumptions to preserve now |
| `fn_802729D0` | sample directory entries keep their disc size (address as u32) | ABI and data assumptions to preserve now |
| `fn_80272B58` | sample directory entries keep their disc size (address as u32) | ABI and data assumptions to preserve now |
| `fn_80272E20` | sample upload from a host pointer; ARAM address kept as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80272EF8` | sample directory entries keep their disc size (address as u32); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80273790` | macro subtable entries read at host layout | ABI and data assumptions to preserve now |
| `fn_8027383C` | ADPCM extra data reached through a host pointer; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80273974` | sound-bank table at its host entry size; local search key; data returned as a pointer; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_802739D0` | sound-bank table at its host entry size; local search key; data returned as a pointer; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80273A3C` | sound-bank layer table at its host entry size; local search key; data returned as a pointer; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8027556C` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_80275670` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_80275774` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_80275878` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_8027597C` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_80275A80` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_80275B84` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_80275C88` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_80275D8C` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_80275E90` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_80275F94` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_80276098` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_8027619C` | retail synth voice offsets mapped to host members (`musyx_channel_apply.h`) | ABI and data assumptions to preserve now |
| `fn_802766FC` | retail synth voice pad view replaced by the host voice (local_vars); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80276764` | retail synth voice pad view replaced by the host voice (local_vars); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80276984` | retail synth voice pad view replaced by the host voice (addr, curAddr, local_vars); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80276D14` | retail synth voice and VID list pad views replaced by host layouts; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80276D94` | retail synth voice pad view replaced by the host voice | ABI and data assumptions to preserve now |
| `fn_8027889C` | 0x404 voice stride replaced by the host voice size | ABI and data assumptions to preserve now |
| `fn_80279EF4` | 0x404 voice stride replaced by the host voice size | ABI and data assumptions to preserve now |
| `fn_80279FB8` | 0x404 voice stride replaced by the host voice size; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8027A060` | 0x404 voice stride replaced by the host voice size | ABI and data assumptions to preserve now |
| `fn_8027C028` | each voice's ITD buffer kept as a host pointer; DSP-only address words keep the low 32 bits; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8027C644` | studio table indexed as host DspStudio records | ABI and data assumptions to preserve now |
| `fn_8027EFAC` | message user value read from the DspVoice member | ABI and data assumptions to preserve now |
| `fn_80280434` | emitters read at the host SND_EMITTER layout | ABI and data assumptions to preserve now |
| `fn_802804EC` | emitters read at the host SND_EMITTER layout | ABI and data assumptions to preserve now |
| `fn_80281310` | emitter, listener, room and door list roots as pointers | ABI and data assumptions to preserve now |
| `fn_80282830` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_80282878` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_802828C0` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_80282908` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_80282950` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_80282998` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_802829E0` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_80282A28` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_80282A70` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_80282AB8` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_80282B00` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_80282B48` | retail synth voice offsets mapped to host members (midi, midiSet, dirty flags, input) | ABI and data assumptions to preserve now |
| `fn_80282FEC` | retail synth voice offsets mapped to host members (lfo value, midi, midiSet); 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_802835CC` | message callback slot cleared as a function pointer | ABI and data assumptions to preserve now |
| `fn_802836C8` | voice array indexed as host DspVoice records; state member | ABI and data assumptions to preserve now |
| `fn_802836E8` | message callback stored as a function pointer | ABI and data assumptions to preserve now |
| `fn_802836F0` | voice array indexed as host DspVoice records; priority member | ABI and data assumptions to preserve now |
| `fn_802838B8` | voice array indexed as host DspVoice records; state, startup-break and changed members | ABI and data assumptions to preserve now |
| `fn_80283AB4` | voice array indexed as host DspVoice records; loop-buffer address and length members, length a u32 | ABI and data assumptions to preserve now |
| `fn_80283AD4` | voice array indexed as host DspVoice records; in-loop-buffer member | ABI and data assumptions to preserve now |
| `fn_80283AE8` | voice array indexed as host DspVoice records; sample compression-type member | ABI and data assumptions to preserve now |
| `fn_80283AFC` | voice array indexed as host DspVoice records; sample id member | ABI and data assumptions to preserve now |
| `fn_80283B10` | voice array indexed as host DspVoice records; stream loop predictor/scale member; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80283B24` | voice array indexed as host DspVoice records; start offset member | ABI and data assumptions to preserve now |
| `fn_80283B60` | voice array indexed as host DspVoice records; changed member | ABI and data assumptions to preserve now |
| `fn_80283B88` | voice array indexed as host DspVoice records; changed, pitch and last pitch members | ABI and data assumptions to preserve now |
| `fn_80283C00` | voice array indexed as host DspVoice records; source type and coefficient members; selection tables declared as u16[4]; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80283C58` | voice array indexed as host DspVoice records; ITD shift and flags members; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80283F74` | voice array indexed as host DspVoice records; the voice handed to salDeactivateVoice | ABI and data assumptions to preserve now |
| `fn_80283FA0` | aux callbacks stored as host pointers in the host studio layout; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80284008` | studio table indexed as host DspStudio records; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8028403C` | studio table indexed as host DspStudio records; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80284114` | stream upload address computed as a pointer; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_802843E8` | MusyX allocation hooks kept as host function pointers | ABI and data assumptions to preserve now |
| `fn_80284408` | voice array indexed as host DspVoice records; virtual sample id and state members | ABI and data assumptions to preserve now |
| `fn_80284430` | voice array indexed as host DspVoice records; state member | ABI and data assumptions to preserve now |
| `fn_802844F0` | ARAM upload copies into aurora's ARAM at once; callback queued as an interrupt | ABI and data assumptions to preserve now |
| `fn_802846CC` | waits on the host transfer count, delivering interrupts | ABI and data assumptions to preserve now |
| `fn_802846E4` | ARAM setup through the host upload | ABI and data assumptions to preserve now |
| `fn_802849F4` | ARAM store through the host upload | ABI and data assumptions to preserve now |
| `fn_80284F94` | stream buffer table indexed as host records; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8028541C` | mails the list buffer's guest address | ABI and data assumptions to preserve now |
| `fn_80285610` | reverb HI callback on the host work area; buffer pointers kept whole; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_8028566C` | reverb HI update on the host work area | ABI and data assumptions to preserve now |
| `fn_802856C4` | reverb HI setup on the host work area | ABI and data assumptions to preserve now |
| `fn_80285704` | reverb HI shutdown on the host work area, then released | ABI and data assumptions to preserve now |
| `fn_80285E48` | crosstalk kernel written from its C reference (asm unit) | Assembly-owned replacement boundaries |
| `fn_80285FD8` | reverb kernel written from its C reference (asm unit); pre-delay keeps retail's observable behaviour | Assembly-owned replacement boundaries |
| `fn_80286680` | chorus resampler written from the retail instructions (no source) | Assembly-owned replacement boundaries |
| `fn_80286818` | chorus resampler written from the retail instructions (no source) | Assembly-owned replacement boundaries |
| `fn_80286A04` | chorus callback on the host work area; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80286CC0` | chorus setup on the host work area, parameters copied in | ABI and data assumptions to preserve now |
| `fn_80286EC0` | chorus shutdown on the host work area, then released | ABI and data assumptions to preserve now |
| `fn_80286EE8` | scene light update written from the retail instructions (no source) | Assembly-owned replacement boundaries |
| `fn_802873BC` | Chunk model vertex and polygon list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80287C14` | model list words as guest addresses; defined return 0 | ABI and data assumptions to preserve now; Retail bugs the port must handle; Decision 0008 |
| `fn_80288F90` | effect buffer kept as a pointer | ABI and data assumptions to preserve now |
| `fn_802890A4` | Chunk model vertex and polygon list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8028AB48` | Chunk model vertex and polygon list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80290A60` | `<stdarg.h>` varargs; FIFO stores through `skies_fifo_*` | ABI and data assumptions to preserve now; GX FIFO render boundaries |
| `fn_80291C90` | matrix stack base kept as a pointer | ABI and data assumptions to preserve now |
| `fn_802936E4` | Motion dispatch record at retail layout (`njmotion.h`) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80293C68` | Motion dispatch cursors and key arrays as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80293CD8` | Motion dispatch cursors and key arrays as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80293D48` | Motion dispatch cursors and key arrays as guest addresses; interpolator slot called through HOST() | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80293DC0` | Motion dispatch cursors and key arrays as guest addresses; interpolator slot called through HOST() | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80293E38` | Motion dispatch cursors and key arrays as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80293EA8` | Motion dispatch cursors and key arrays as guest addresses; interpolator slot called through HOST() | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802949A4` | motion link words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802951D4` | Motion dispatch readers as guest addresses, called through HOST() | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8029557C` | Motion dispatch readers stored as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80295EB8` | stream state at retail layout; record and key addresses as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802960A8` | vertex stream address as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802960FC` | vertex stream address as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80296130` | object model and child/sibling words as guest addresses; stream state at retail layout | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8029638C` | Model callback kept as a function pointer, in its caller's argument position | ABI and data assumptions to preserve now |
| `fn_80296680` | stream state at retail layout; resource stream tables as guest addresses; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_802968BC` | material colour passed to GXSetChanMatColor by value | ABI and data assumptions to preserve now; Packed color conversion and equality contracts |
| `fn_80296B60` | material colour passed to GXSetChanMatColor by value | ABI and data assumptions to preserve now; Packed renderer color: fn_80296B60; Packed color conversion and equality contracts |
| `fn_80296FA0` | render state at retail layout; clears the host-side texture list | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297558` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297804` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297864` | current texture list kept as a host pointer; lists, records and slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802978F4` | texture list and name records at retail layout; words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297AC0` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297B5C` | texture cache key as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297BD8` | current texture list kept as a host pointer; lists, records and slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297CC0` | current texture list kept as a host pointer; lists, records and slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297DA4` | descriptor and texel addresses as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297DB4` | descriptor and texel addresses as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297DC8` | texture cache key as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80297E3C` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80298144` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802981B8` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80298210` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802982F0` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80298544` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80298694` | slot texture's image as a guest address; sizes and offsets as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802986C8` | slot texture's image as a guest address; sizes and offsets as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8029873C` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80298798` | chunk tags read big-endian; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0013 |
| `fn_80298A04` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80298BF8` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80298C78` | texture cache records, slots and lists as guest addresses; keys as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80298CAC` | texture cache records, slots and lists as guest addresses; keys as u32; 8- and 16-bit parameters taken as int and narrowed on entry | ABI and data assumptions to preserve now; Decision 0008; Decision 0013 |
| `fn_80298ED0` | current texture list kept as a host pointer; lists, records and slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80298FE4` | current texture list kept as a host pointer; lists, records and slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80299040` | current texture list kept as a host pointer; lists, records and slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802994B8` | slot texture's image as a guest address; sizes and offsets as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_80299500` | texture heap index read from its `void *` slot | ABI and data assumptions to preserve now |
| `fn_8029954C` | slot texture's image as a guest address; sizes and offsets as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8029959C` | slot texture's image as a guest address; texture heap index read from its `void *` slot; sizes and offsets as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802995CC` | slot texture's image as a guest address; sizes and offsets as u32 | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8029976C` | texture image word as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8029CF7C` | texture image word as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8029D000` | LOD hook stored as a function pointer, not an int | ABI and data assumptions to preserve now |
| `fn_8029D0F4` | current texture list kept as a host pointer; lists, records and slots as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_8029EE28` | C from its reference; GQR1 u8 x256 store as a saturating conversion | Assembly-owned replacement boundaries |
| `fn_8029EE50` | C from its reference; GQR1 u8 /256 load | Assembly-owned replacement boundaries |
| `fn_802A1160` | Chunk model vertex and polygon list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802A21C4` | C from its reference; paired-single fused order | Assembly-owned replacement boundaries |
| `fn_802A5A58` | C from its reference; paired-single fused order | Assembly-owned replacement boundaries |
| `fn_802A5AD0` | as fn_802A5A58 | Assembly-owned replacement boundaries |
| `fn_802A5B48` | C from its reference; paired-single fused order | Assembly-owned replacement boundaries |
| `fn_802A5D20` | as fn_802A5B48 | Assembly-owned replacement boundaries |
| `fn_802A5F2C` | C from its reference; retail normal accumulation kept | Assembly-owned replacement boundaries |
| `fn_802A6184` | object and model words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802A7680` | Chunk model vertex and polygon list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802A7FA0` | Chunk model vertex and polygon list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802A8AE4` | display list played from a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802A8D64` | recorded display list address as a guest address; recorder given the room left after the header | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802A8E50` | recorded display list address as a guest address; recorder given the room left after the header | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802A8FA0` | stream buffer kept as a pointer | ABI and data assumptions to preserve now |
| `fn_802A93CC` | shape key value arrays as guest addresses; morphed list returned as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802A9714` | shape motion cursors, key arrays and vertex lists as guest addresses (`njmotion.h`) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802A9870` | motion link words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802A9C20` | shape key value arrays as guest addresses; morphed list returned as a guest address | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802AA110` | shape motion cursors, key arrays and vertex lists as guest addresses (`njmotion.h`) | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802AB2C4` | object and model words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802AC31C` | Chunk model vertex and polygon list words as guest addresses | ABI and data assumptions to preserve now; Decision 0008 |
| `fn_802AC5E8` | Host-order positions through skies_gx_set_host_array; indices through skies_fifo_u16 | ABI and data assumptions to preserve now |
| `fn_802AC694` | guarded memcpy from its reference | Assembly-owned replacement boundaries |

porting rules has no entry of its own for CodeWarrior's varargs: these units build a
`va_list` with `__builtin_va_info` and read it with `__va_arg`, both CodeWarrior
internals with no host equivalent. The formatting calls they make go to the host's
`vsnprintf`, bounded by the destination buffer, where retail's `vsprintf` was not.

The heap overrides share `heap.h`, which describes the allocator's host layout. The
units they work with (`fn_80005B9C`, `fn_80005AD8`, `fn_80005CEC`) already use
that layout and compile unchanged.

`fn_80288F90`, `fn_80291C90` and `fn_802A8FA0` are the boot path's instances of
a pattern found across the decomp. A unit takes a pointer as a 32-bit integer and
stores it in a global, and other units read that global as a pointer. A 64-bit
host loses the upper half, so each such writer needs the pointer kept whole.

The MusyX aux effect overrides share `musyx_aux.h`. The sound manager keeps the
reverb HI and chorus structs in its retail block, with their parameters after the
work area; the work areas hold pointers and outgrow their retail slots on a 64-bit
host. The effect units keep the retail struct as the key and run the effect on a
host work area of its own (`src/host/audio.c`).

`fn_8028541C` (salCtrlDsp) mails the command list's guest address. The list names
everything else (parameter blocks, patch buffers, studio buffers) by 32-bit addresses
that a 64-bit host truncates; all of it is salMalloc'd in MEM1, so the host DSP
(`src/host/dsp.c`) places each truncated address within MEM1 and runs the list as
the microcode would.

The MusyX ARAM overrides share `musyx_aram.h`. Retail queues ARAM transfers as ARQ
requests whose source is a u32, in queues that the units building them, the ARQ
completion and the busy-wait each describe with a different struct; the layouts agree
only at 32-bit pointer width. The host copies into aurora's emulated ARAM at once and
queues each completion callback as an interrupt (`src/host/audio.c` has the rest
of the audio hardware).

`fn_80219B7C` converts each loaded sound bank to host byte order before it pushes the
bank to MusyX (`musyx_data.h`, `src/formats/musyx_data.c`). MusyX is compiled for
the host and reads the bank natively, so the pool, project, sample directory, ADPCM
data and songs become host order in place, once. The sample payloads stay big-endian.

The sound manager's overrides (`fn_802159E0` to `fn_80219D78`) work on its state
block, which keeps retail's layout so that the units that read it at retail offsets
compile unchanged (decision 0008). A pointer field in it holds a guest address
(`guest.h`); a field the decomp declares as a pointer but that holds a MusyX handle
is a `u32`.

`fn_80286680`, `fn_80286818` (MusyX kernels) and `fn_80286EE8` (the scene light update)
have no unit in the decomp: it has neither source nor a C reference for them. Their overrides follow the retail
instructions, and the build compiles an override of a retail function that no unit
owns like any other (`tools/port/xform.py`).

The sprite overrides (`fn_80005D98`, `fn_801D538C` to `fn_801D5DD8`, `fn_801D61F4`,
`fn_801D6398`) share `sprite.h`: sprite groups keep retail layout with guest
addresses, and sprite records use the host layout the C callers build.

The file request queue overrides (`fn_801CBD48`, `fn_801CBE38`, `fn_801CC0E4`,
`fn_801CC1B4`, `fn_801CC2A0`) share `request_queue.h`: the queue's owner and request
records are private to these units, so they get one host layout and host-size
allocations.

The field engine's task overrides share `task.h`: every task keeps one host header,
`SkiesTask`, with its payload at +0x80; actor payloads and their script state keep
retail layout with guest addresses (decision 0009).

The Ninja motion sampler overrides (`fn_80006CE0`, `fn_80006DA0`, `fn_80006F1C`,
`fn_80007080`) share `motion_state.h`: the sampler state `lbl_80316940` keeps retail
layout, and its table cursors are guest addresses into the motion chunk, whose body
`src/formats/model_data.c` converts.

The Ninja motion engine overrides (`fn_802936E4`, `fn_80293C68` .. `fn_80293EA8`,
`fn_802951D4`, `fn_8029557C`) share `njmotion.h`: the two dispatch records
`lbl_803456D0` keep retail layout, their node and key cursors are guest addresses into
the motion chunk, and their interpolator and reader slots hold the functions' retail
addresses. `njmotion.h` also holds the shape motion records (`lbl_80346690`), the vertex
stream states (`lbl_80345770`) and the motion link; the shape overrides swap a model's
vertex list word for the morphed list's guest address while the callback draws.

MusyX's hardware layer and synth units that the decomp wrote with retail-offset views
are overridden to use the decomp's MusyX types, whose host layouts match the vendored
sources' (`DspVoice`/`DSPvoice`, `DspStudio`, `MusyxSynthVoice`/`SYNTH_VOICE`,
`StreamInfo`). The stream table overrides share `musyx_stream.h`; the channel-apply
units share `musyx_channel_apply.h`.

The field camera overrides share `camera_state.h`: the camera state `lbl_80302F18` keeps
retail layout, and its gaze task (+0xEC), resources (+0x108, +0x128) and mode-7 paths
(+0x110, +0x11C) are guest addresses.

The ground collision overrides share `ground_pool.h`: the pool's 0x90-byte nodes
(fn_80223B88) keep retail layout, and their entry, path and five transform pointers are
guest addresses.

The file loader overrides share `loader.h`. Retail allocates the loader record as
0xA0 bytes and each unit that touches it describes it with its own struct; five of
its fields hold pointers, and two units keep them in s32 fields. `loader.h` is the
one host layout they all use: everything up to +0x60 stays at its retail offset,
because units outside the set read the load length, count and buffer in place, and
the other pointers move to the end. The AKLZ header those loaders read from the
disc is big-endian.

`fn_8022A854` fills the resource cache in ARAM from 16 files at boot and
`fn_8022ACA8` reads an entry back. Their 0x204-byte directory is checksummed and
indexed in 0x20-byte entries, so the host keeps it at retail size and stores no
main-memory pointer in it. Both transfers are synchronous, as porting rules allows
for the completion flag `fn_8022AE88` raises.
