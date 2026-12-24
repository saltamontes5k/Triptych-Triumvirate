local t9 = require("rof2_underfoot_hatchlings")
function event_spawn(e) e.self:SetInvul(true); t9.guide_spawn(e) end
function event_timer(e) t9.guide_timer(e) end
function event_say(e) t9.guide_say(e) end
