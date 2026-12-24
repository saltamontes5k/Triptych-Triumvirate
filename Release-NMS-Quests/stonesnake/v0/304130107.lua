local t9 = require("rof2_underfoot_hatchlings")
function event_spawn(e) t9.public_actor_spawn(e) end
function event_timer(e) t9.public_actor_timer(e,304130005,12) end
function event_say(e) t9.arbiter_say(e) end
function event_death_complete(e) t9.public_kill(e,304130005,12) end
