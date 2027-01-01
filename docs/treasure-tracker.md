# Treasure tracker

Choose **Gameplay → Treasure tracker** in the launcher or the in-game Options menu.
A small chest and `2 / 5` mean you've opened two of the five chests in this field.
Side rooms that load as you enter them count from the start. A neighbouring field
in the same town or dungeon can have a different count.

| Setting | Command line | Where the count appears |
| --- | --- | --- |
| Off (default) | Omit the flag | Nowhere |
| Menu only | `--treasure-tracker menu` | On the first page of the field menu |
| Brief | `--treasure-tracker brief` | In the field menu and for four seconds when you arrive or collect treasure |
| Always | `--treasure-tracker always` | In the field menu and while you explore |

If all five are open, you still see `5 / 5`. Fields without chests and the world map
show nothing. A pickup notice waits until the message closes. If your inventory
is full and the chest stays closed, the count stays the same.

## What counts

The field is the current route number and letter. The tracker reads the field's
map and its single-letter room files from your disc, including validated
[map object edits](map-objects.md). Each `treasure` object's ninth parameter
identifies its reward slot. Two objects sharing one slot count once.
The total describes the field's objects, so a chest can count before the story
lets you reach it. The tracker doesn't reveal locations or contents.

The game already keeps one flag per slot, starting at 0x800. The tracker reads
the same 119 flags as the game's treasure statistic. Only the set of slots for
each field is cached. Existing saves, imported saves and save states supply
their own progress. No additional save files are needed.

If a map cannot be read or a chest uses an unsupported slot, the tracker hides
that field's count and writes a warning to the log.
