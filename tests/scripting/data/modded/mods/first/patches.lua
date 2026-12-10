-- Made up patches.
patch.enemy(files.battle.ecinit001, 0, { stats = { hp = 99 } })
patch.formations(files.field.a001a_ep, { [2] = { id = 9 } })
patch.enemy(files.battle.ecinit001, 7, { stats = { hp = 1 } }) -- no enemy 7: reported, skipped
