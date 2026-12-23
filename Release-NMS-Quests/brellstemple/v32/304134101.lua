local fight = require("rof2_underfoot_audience")
function event_damage_taken(e) return fight.damage(e) end
function event_death_complete(e) fight.death(e) end
