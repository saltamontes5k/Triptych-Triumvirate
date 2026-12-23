local raid = require("rof2_underfoot_amulet_raid")
function event_enter_zone(e) raid.arrival(e,"fungal") end
function event_item_click_client(e) raid.click(e) end
function event_say(e) raid.fungal_use(e) end
function event_item_click_cast_client(e)
    return (e.item_id==51755 or e.item_id==51758) and 1 or 0
end
function event_forage_success(e) raid.forage(e) end
