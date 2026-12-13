local underfoot = require("rof2_underfoot_tier67")
function event_say(e)
    underfoot.contact(e)
    underfoot.request(e, 2)
end
