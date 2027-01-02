# Quick Heal

Turn on **Quick Heal** under **Gameplay** in the launcher or in-game Options,
or start with `--quick-heal`. It's off by default.

Open the field menu with **X** and press **Y** on the first page. On the default
keyboard layout these buttons are **C** and **S**. On WASD they're **F** and **R**.

The preview shows each party member's HP and MP before and after healing,
along with the crystals you'd spend. Use up and down to select a row and
left and right to change it. Press **A** to heal or **B** to cancel.

| Method | What it spends |
| --- | --- |
| Magic only | Learned healing spells, one MP per cast. This is the starting choice. |
| Items only | Sacri, Sacres, Sacrum and Sacrulen Crystals. |
| Magic first | Spells until the available MP runs out, then crystals for any remaining damage. |

Quick Heal remembers the method until you quit the game. Each time you open
the preview, **Keep half** protects half of each caster's maximum MP, rounded
up. A caster with a maximum of 5 MP keeps 3. Select **Use all MP** to let
Quick Heal spend those points for this visit.

A spell goes where it restores the most HP. A tie favours the caster with
more MP, then the earlier party member. Quick Heal picks the combination
of crystals that restores the most missing HP for the lowest total shop
price. No gold changes hands.

A **Partial heal** means someone will still be hurt. Change the method or
reserve to see if another choice helps. Previewing and cancelling cost
nothing. The shortcut leaves ship repairs, status cures, revival and MP
restoration to you.

Quick Heal uses the game's field-menu actions and existing save data.
It reads edited healing amounts and prices. It skips a cure if its effect
or target has changed, and skips crystals with a random consumption chance.
