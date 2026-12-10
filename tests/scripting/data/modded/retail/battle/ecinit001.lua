-- Made up: a retail-like file for the mods test.
enemy {
  source = { id = 0, program = 0x6001, record = 0x6101 },
  stats = { hp = 50 },
  ai = function(self, battle, party, enemies) return guard() end,
}
