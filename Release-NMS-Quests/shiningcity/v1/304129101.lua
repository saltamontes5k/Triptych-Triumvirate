local t8 = require("rof2_underfoot_tier8")
function event_death(e) return t8.cache_death(e,1) end
function event_death_complete(e) t8.cache_death_complete(e,1) end
