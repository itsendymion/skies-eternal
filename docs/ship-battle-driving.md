# Driving a ship battle unattended

How to get through a ship battle from a replay (`--replay-pad`) and a cheat file, for
soak tests and for reaching a scene past one. What a ship battle is and how it works:
[game/ship-battles.md](game/ship-battles.md). Written from the first battle (the
Blackbeard, 2026-10-09/10).

## Pick the cheat for the job

- `--easy-battles`: the party's ship HP and spirit stay full and the enemy's ship HP is
  held at 1, so the first volley sinks it. Use it to get past a battle. It ends before
  a C! turn comes up.
- `--invincible`: only the party is held (HP and spirit full). The enemy takes real
  damage, so the battle runs its full length, with C! turns, the enemy's specials and
  every phase. Use it to test the battle itself.

The ship's HP that counts is its crew entry value in `lbl_80308EF8`, not the hull word
(`docs/cheats.md`, [lessons/first-ship-battle.md](lessons/first-ship-battle.md)).

## The menu, as the pad sees it

Pad words in a replay file are the button bits: A `0x0100`, B `0x0200`, Start `0x1000`,
Down `0x0004`, Up `0x0008`. A press is a line with the bits at frame N and a line of
`0000` four or five frames later.

- Each turn has a row per crew member and a column per phase. The menu asks each crew
  member in turn (Vyse, Aika, Drachma in the first battle) for each of its cells.
- **The ring.** Each choice starts on the command ring. Down rotates it (Attack,
  Magic, Focus, ...), and it remembers each crew member's last command, so the same
  pad input lands on different commands from turn to turn. A confirms.
- **The weapon list.** Attack opens it at its first entry. Down and Up move the cursor
  and wrap. A picks; A on a greyed entry (already used this turn, or more spirit than
  is left) does nothing and leaves the menu where it was.
- **Spirit.** Each cannon costs spirit (a Main Cannon 4). The battle starts with 2 of
  25, so with no cheat the first cells must be Focus. Both cheats keep it full.
- **C! cells.** When the grid's header marks a column C!, the ring shows "S-Cannon" for
  that column's cells. In the first battle, with the ring held on Attack, those cells
  still opened the Main and Standard Cannon list, and the shots fired; Little Jack has
  no special cannon yet. Forcing the ring byte to 5, 6 or 7 instead leaves the menu
  stuck (5 and 6 keep the cannon list open with no pick, 7 spins the Item ring), so
  don't drive the ring by writing that byte to anything but 3.

## Holding the ring on Attack

The ring's choice is the battle menu record's byte `lbl_80306738 + 0x03` (3 is Attack).
Holding it from the battle's first frame makes every choice open the weapon list:

```
9000+ 8 0x8030673B 0x03
```

With that hold, a group of A, Down × (k mod 4), A every 20 frames, 40 frames apart,
fills every cell with a different cannon and finishes each turn; the Blackbeard battle
then plays through its three phases to Baltor's retreat. The hold also keeps the ring
off S-Cannon, so lift it (one line per frame up to the turn, instead of `N+`) to test
the C! turn.

## Where the first battle's frames are (Endymion's save, `drive.txt`)

- 9000: the battle's first menu.
- About 10,250: Drachma explains the C! column.
- About 10,500 to 10,860: the second turn's menu, with C! cells.
- About 11,000 to 12,500: the turn plays out, then the second phase's dialogue
  ("What will you do?").
- About 17,500 under `--invincible`: the Blackbeard sinks; the results screen and the
  cabin scene follow.

## Watching it

Capture every 250 frames over the battle first (`--capture`), then every 20 to 30
frames around the turn you care about. Put the captures on a contact sheet (PIL,
5 × 3 at 400 × 300) to read 15 frames at once, and delete the captures afterwards.

## After the battle

End the replay, or hand the pad back (`--pace-after-replay`), when the world map
returns: presses meant for the results screens carry on into it, and Down there
switches the world map camera to the view from under the ship (Up twice restores it,
[game/world-map.md](game/world-map.md)).
