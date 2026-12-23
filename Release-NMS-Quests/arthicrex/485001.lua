local emblem=require("rof2_underfoot_emblem_admission")
-- Disabledsource; existingworldGrogalddefinition/class/spawnpreserved.
local entry = require("rof2_arthicrex_sporali_entry")
function event_say(e)
    if emblem.say(e,"hive") then return end
 entry.say(e) end
