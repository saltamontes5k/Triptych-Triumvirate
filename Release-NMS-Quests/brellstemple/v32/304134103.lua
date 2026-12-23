local fight = require("rof2_underfoot_audience")
function event_say(e) fight.relay(e) end
function event_aggro_say(e) fight.relay(e) end
