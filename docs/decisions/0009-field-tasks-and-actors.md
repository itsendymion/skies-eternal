# 0009: Field tasks keep a host header; actors keep retail layout

Status: accepted (2026-10-03)

The field engine runs everything (field, battle, menus, effects) as tasks. A task
is a 0x40-byte header followed by its kind's payload. The field engine's actors
carry a 0x270-byte payload, and an actor's script state is a 0x320-byte block
hanging off it. A survey of the decomp found 1,956 units touching one of the three,
with their declarations disagreeing on the host.

## Task header: one host layout

Most units declare the header with real pointers. 1,160 accesses read its first
slot as an 8-byte pointer at +0x28, and the flag and state bytes at their retail
offsets +0x18/+0x19. The header's size is set in only seven creator units. So the
header gets one host layout, `SkiesTask` in `src/game/include/task.h`: 0x80 bytes, with
host pointers for its links and slots, the flag and state bytes at their retail
offsets, and the payload at +0x80. About 320 units need an override for this,
against about 1,200 for a retail header. A task stored in a retail-layout slot
elsewhere is its guest address (decision 0008); tasks live in MEM1.

## Actor payload and script state: retail layout

The actor payload is a retail size in its creators, in the map-cell arrays and in a
0x270-byte copy, and units read it densely at retail offsets. It keeps retail
layout, and its address slots hold guest addresses (decision 0008). The same holds
for the script state at actor +0x1D8. Slots that hold functions keep the retail
function address, which is its guest address: `skies_guest_address` and
`skies_host_address` map every retail function the link defines both ways.

## Order of work

The overrides land in batches, crash-driven from the attract path outward. Batch 1
covers the scheduler and creators, the actor spawn chain and the actor update path.
