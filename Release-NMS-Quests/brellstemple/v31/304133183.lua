local raid = require("rof2_underfoot_amulet_raid")
function event_damage_taken(e) return raid.damage(e) end
function event_death_complete(e) raid.death(e) end
