local survey=require("rof2_underfoot_convorteum")
function event_damage_taken(e) return survey.damage(e) end
function event_death_complete(e) survey.death(e) end
