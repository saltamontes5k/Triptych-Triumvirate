local t9 = require("rof2_underfoot_hatchlings")
local prior = require("rof2_underfoot_tier67")
function event_enter_zone(e) t9.volska_enter(e) end
function event_zone(e) t9.clockwork_owner_exit(e) end
function event_death_complete(e) t9.clockwork_owner_exit(e) end
function event_click_door(e)
    local handled = t9.portal(e,489)
    if handled ~= 0 then return handled end
    return prior.door(e)
end
