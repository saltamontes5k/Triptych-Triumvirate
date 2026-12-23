local coin = require("rof2_underfoot_coin_admission")
local underfoot = require("rof2_underfoot_tier67")
function event_say(e)
    if coin.public_say(e, "beast") then return end

    underfoot.contact(e)
    underfoot.request(e, 2)
end
