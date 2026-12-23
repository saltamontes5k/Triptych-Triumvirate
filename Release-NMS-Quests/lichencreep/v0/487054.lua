local amulet = require("rof2_underfoot_amulet_admission")
local emblem = require("rof2_underfoot_emblem_admission")
function event_say(e)
    if amulet.say(e,"cunning") then return end
    if emblem.say(e,"cunning") then return end
end
