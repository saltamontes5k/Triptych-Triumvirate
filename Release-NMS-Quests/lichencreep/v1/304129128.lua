local t8 = require("rof2_underfoot_tier8")
function event_spawn(e) t8.protect_contact(e) end
function event_say(e) t8.guide_say(e,3) end
function event_trade(e) t8.trade(e) end
