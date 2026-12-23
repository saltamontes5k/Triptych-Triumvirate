local raid=require("rof2_underfoot_emblem_raid")
function event_say(e) raid.guide(e,"masked") end
function event_timer(e) raid.timer(e) end
