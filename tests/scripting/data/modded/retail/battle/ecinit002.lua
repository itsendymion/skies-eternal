-- Made up.
enemy {
  source = { id = 0, program = 0x6002, record = 0x6102 },
  stats = { hp = 60 },
  ai = function(self, battle, party, enemies) return guard() end,
}
