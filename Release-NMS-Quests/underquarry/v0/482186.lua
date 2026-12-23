local emblem=require("rof2_underfoot_emblem_admission")
local underfoot = require("rof2_underfoot_tier67")
function event_say(e)
    if emblem.say(e,"brath") then return end
 underfoot.request(e, 5) end
