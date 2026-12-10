-- Made up for the tests: a misspelt play kind, which must fail when the file loads.
ship_ai {
  source = { program = 0x5252 },
  turns = { { function(self, party, battle) if battle.round_0e_is(plays.cannnon) then return guard() end return focus() end } },
}
