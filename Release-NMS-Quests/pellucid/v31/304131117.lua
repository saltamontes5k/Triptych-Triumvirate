local raid = require("rof2_underfoot_coin_raid")
function event_spawn(e) raid.spawn(e) end
function event_hp(e) raid.hp(e) end
function event_death_complete(e) raid.death(e) end
