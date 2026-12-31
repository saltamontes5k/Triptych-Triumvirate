-- New numeric dispatcher; exact NPC-owner quest preimage is absent.
local legacy = require("legacy_sod_offers")

function event_say(e)
 require('rof2_sod_fieldofscale').say(e,'Trakanon',452079)
 legacy.say(e, 452079)
end
