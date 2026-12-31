-- Native upstream dispatch plus the EQS legacy offers that the old .pl giver
-- provided (raids/missions/legacy chain) so both stay reachable.
local legacy = require("legacy_sod_offers")

function event_say(e)
  require('rof2_sod_rathe').say(e,'Ylatra',476110)
  legacy.say(e, 476110)
end
