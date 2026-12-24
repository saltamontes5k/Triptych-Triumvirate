local t9 = require("rof2_underfoot_hatchlings")
function event_death(e) return t9.chest_death(e) end
function event_death_complete(e) t9.chest_death_complete(e) end
