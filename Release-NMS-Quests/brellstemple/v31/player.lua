local raid = require("rof2_underfoot_amulet_raid")
function event_enter_zone(e) raid.arrival(e,"trials") end
function event_combine_validate(e) return raid.combine_validate(e) end
function event_combine_success(e) raid.combine_success(e) end
