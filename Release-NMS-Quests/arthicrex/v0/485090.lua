local underfoot = require("rof2_underfoot_tier67")
local sporali_prerequisites = require("rof2_arthicrex_prerequisites")

function event_say(e)
    sporali_prerequisites.say(e, "entricalla")
    underfoot.contact(e)
end
