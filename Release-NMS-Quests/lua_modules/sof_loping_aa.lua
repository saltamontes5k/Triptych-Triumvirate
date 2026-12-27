-- sof_loping_aa.lua -- Loping Plains: ability points for two Secrets of
-- Faydwer story tasks (fork fix, FORK_FIXES.md F115).
--
-- The givers carried these rewards in NPC-script event_task_complete
-- handlers, but EVENT_TASK_COMPLETE only reaches player scripts, so nobody
-- was ever paid. lopingplains/player.lua grants them on completion (both
-- tasks end in Loping Plains), and the givers grant them on hail to anyone
-- who finished a task before that. A character bucket keeps each to once.

local M = {}

M.POINTS = {
	[302000] = 2, -- Vrald's Lost Brother (#Vrald, 443155)
	[302009] = 3, -- It Ends Now (Dwinn Axeheaver, 443164)
}

function M.grant(client, task_id)
	local points = M.POINTS[task_id]
	if points == nil then
		return false
	end
	local key = "sof.loping.aa." .. task_id
	if client:GetBucket(key) ~= "" then
		return false
	end
	client:SetBucket(key, "1")
	client:AddAAPoints(points)
	return true
end

-- Hail catch-up for a giver: pays a finished task that was never paid.
function M.catch_up(client, task_id)
	if client:IsTaskCompleted(task_id) then
		M.grant(client, task_id)
	end
end

return M
