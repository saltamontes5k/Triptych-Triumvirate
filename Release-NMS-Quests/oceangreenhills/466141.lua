-- EQS ID-named wrapper: local 466141.pl is an older plugin::SodTaskGiver stub and the
-- quest parser resolves local-by-NPC-ID before local-by-NPC-name, so the upstream
-- name-based script (Sergeant_Bronal_Cadran.lua) would never load. Dispatch the native Oceangreen
-- dialogue here; the .pl stays in place and is shadowed at runtime.
local og = require("rof2_sod_oceangreen")
function event_say(e) og.say(e, 466141) end
