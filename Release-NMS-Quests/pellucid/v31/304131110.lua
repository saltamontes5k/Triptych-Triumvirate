local raid = require("rof2_underfoot_coin_raid")
function event_say(e) raid.guide(e, "unburrowing") end
function event_timer(e) raid.timer(e) end
