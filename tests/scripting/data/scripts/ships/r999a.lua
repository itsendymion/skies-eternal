-- Made up for the tests: not from any disc.
ship_ai {
  source = { program = 0x5151 },
  turns = {
    -- turn 1
    {
      cannon(1),
      function(self, party, battle) if roll_at_most(50) then return cannon(2, { lands_in = 2 }) end return focus() end,
      function(self, party, battle) if self.hull_at_most(30) then return magic(spells.sacri) end return guard() end,
      cannon(0),
    },
    -- turn 2
    {
      rule(30, 4, guard(), nothing({ kind = 4 })),
      function() return 7 end,
      function(self, party, battle)
        if roll_at_most(10) and roll_at_most(20) then return guard() end
        return focus()
      end,
      function(self, party, battle) if battle.previous_round_26_is(plays.magic) then return guard() end return focus() end,
    },
  },
}
