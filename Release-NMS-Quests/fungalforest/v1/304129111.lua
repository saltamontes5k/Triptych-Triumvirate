local t8 = require("rof2_underfoot_tier8")
function event_death(e) return t8.cache_death(e,2) end
function event_death_complete(e) t8.cache_death_complete(e,2) end
