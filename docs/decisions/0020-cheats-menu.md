# 0020: A cheats menu the controller drives, recorded with the session

Status: accepted (2026-10-23)

Endymion plays with random battles off (a `--cheat` file that set the encounter
scheduler's off bit every frame). The story then reached a place where enemies drop
items needed to go on, so random battles had to come back on in the middle of a
session. The after-parity list (docs/milestone-3-plan.md, section 5) already asked for a
cheats menu built into the game, with separate encounter toggles for the world map and
on foot.

**Decision:** an overlay menu (aurora's Dear ImGui, drawn before the frame is
presented) that controller 1 opens with L + R + Start and drives with the D-pad, A and
B. Its first lines are the two encounter toggles. `--no-encounters` starts both off, and
`tools/run/play.sh` passes it in place of the cheat file.

## Why the controller, and why the game is blinded while it is open

The menu reads controller 1 exactly as the game would (after `--replay-pad`, `--press`
and the autopilot, after `--record-pad` has written it), and the game sees the
controller released while the menu has it. So a recorded session replays its menu use
frame for frame, which keeps the playthrough recordings usable for soak tests and crash
reproductions. A keyboard shortcut or a mouse click would not be in the recording. The
flags that set the menu's starting state go in `argsN.txt` beside the recording.

L + R + Start stays clear of the game's own buttons: the field opens its menus with X,
Start and Y and B + X + Start resets, but Start only reaches the game here without L and
R held. Save anywhere (decision 0017) has L + R + Z.

## Why an overlay first

Endymion suggested the empty slot in the game's own menu page (under Journal) as the
place for it. That is the better home, and it is planned as a follow-up, but it means
adding an entry, its plate and label, and a page to the game's menu code. The overlay
works now, and the toggles it sets are the same ones that page will show.

## The encounter toggles

`fn_800C1C24`, the encounter scheduler, returns at once while bit 2 of `lbl_80310B3C +
0x80` is set; nothing else reads the bit, and `fn_801F72F8` clears it. Once a toggle has
been turned off, the menu owns the bit and writes it every frame for the current route
(99 is the world map). Until then it leaves the bit alone, so a run that never uses the
menu plays as retail does.
