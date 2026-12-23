local coin = require("rof2_underfoot_coin_admission")
local underfoot = require("rof2_underfoot_tier67")
function event_say(e)
    if coin.public_say(e, "unburrowing") then return end
 underfoot.contact(e) end
