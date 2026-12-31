-- EQS ID-named wrapper: local 466155.pl is an older plugin::SodTaskGiver stub and the
-- quest parser resolves local-by-NPC-ID before local-by-NPC-name, so the upstream
-- name-based script (#Elder_Mystic_Foppye.lua) would never load. Dispatch the native Oceangreen
-- dialogue here; the .pl stays in place and is shadowed at runtime.
local oceangreen = require("rof2_sod_oceangreen")

function event_say(e)
  oceangreen.say(e, 466155)
end
