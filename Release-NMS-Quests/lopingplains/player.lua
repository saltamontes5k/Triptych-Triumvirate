-- lopingplains/player.lua
-- Fork fix (FORK_FIXES.md F115): the ability points for "Vrald's Lost Brother"
-- (302000) and "It Ends Now" (302009). EVENT_TASK_COMPLETE only reaches player
-- scripts; both tasks finish in Loping Plains.
local loping_aa = require("sof_loping_aa")

function event_task_complete(e)
	loping_aa.grant(e.self, e.task_id)
end
