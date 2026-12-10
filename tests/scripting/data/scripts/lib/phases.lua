-- A made-up helper module, to test require.
local phases = {}

function phases.angry(self)
  return self.hp_at_most(1/2)
end

return phases
