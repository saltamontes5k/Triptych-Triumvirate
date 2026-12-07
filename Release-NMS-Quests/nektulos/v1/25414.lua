local key_tasks = require("rof2_dodh_public_key_tasks")

function event_say(e) key_tasks.coldwind(e) end
function event_trade(e) return key_tasks.coldwind_trade(e) end
