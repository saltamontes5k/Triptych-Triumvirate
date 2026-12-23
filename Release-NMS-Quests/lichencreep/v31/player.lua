local raid = require("rof2_underfoot_amulet_raid")
function event_enter_zone(e) raid.arrival(e,"cunning") end
function event_click_door(e) return raid.door(e) end
