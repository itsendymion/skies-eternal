-- A made-up file with a misspelt constant: the load-time check refuses it.
enemy {
  source = { id = 5, program = 0x5555 },
  ai = function(self, battle, party, enemies)
    return move(moves.rok_toss, target.random_party())
  end,
}
