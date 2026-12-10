-- Made up: replaces the retail file of the same path (and second's, which loads before).
enemy {
  source = { id = 0, program = 0x6002, record = 0x6102 },
  stats = { hp = 70 },
  ai = function(self, battle, party, enemies) return run() end,
}
