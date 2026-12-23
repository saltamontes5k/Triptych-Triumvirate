local raid = require("rof2_underfoot_coin_raid")
function event_enter_zone(e) raid.arrival(e, "unburrowing") end
function event_item_click_cast_client(e) return raid.barrel(e) end
