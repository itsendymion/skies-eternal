-- Made up: loads before first's, so first's stats patch comes after this one.
patch.enemy(files.battle.ecinit001, 0, {
  stats = { gold = 5 },
  ai = function(self, battle, party, enemies) return attack(target.random_party()) end,
})
