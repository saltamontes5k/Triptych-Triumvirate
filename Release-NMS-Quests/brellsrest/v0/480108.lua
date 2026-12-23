local coin = require("rof2_underfoot_coin_admission")
local underfoot = require("rof2_underfoot_tier67")
function event_say(e)
    if coin.public_say(e, "fippy") then return end
 underfoot.request(e, 1) end
