-- #Vrald (443155) -- Secrets of Faydwer faction task (302000) plus the
-- Bloodmoon Keep group missions (Were-orc claws and Ancient Emerald Faycite
-- Bisections).
-- Giver shape follows the retired sof_content/gen_givers.py output; the
-- task's ability points moved from an event_task_complete handler here to
-- lopingplains/player.lua.
local TASKS = {302000, 301200, 301201, 301202, 301203, 301204, 301205, 301206}

local loping_aa = require("sof_loping_aa")

function event_say(e)
	if e.message:findi("hail") then
		loping_aa.catch_up(e.other, 302000) -- see lopingplains/player.lua
		e.self:Say("The Bloodmoon rises over the plains. Ask me about a [task] if you would hunt.")
	elseif e.message:findi("task") or e.message:findi("work") or e.message:findi("offer") or e.message:findi("jobs") then
		e.self:Say("These are the duties I can entrust to you, " .. e.other:GetCleanName() .. ".")
		eq.task_selector(TASKS)
	end
end

-- The 2 ability points for 302000 are granted by lopingplains/player.lua:
-- EVENT_TASK_COMPLETE never reaches an NPC script (FORK_FIXES.md F115).

local LAST_WORDS = 36636 -- Wegar's Last Words, the task's final hand-in

-- Fork fix (FORK_FIXES.md F115, second pass): the server credits a task
-- hand-in before this event runs and marks the item it credited, but a quest
-- NPC still has to keep that item itself, or ReturnHandinItems gives it back.
-- Vrald keeps every item his task steps credited (the journal, the charm, the
-- missing pages and the last words). The last hand-in is the task's final step
-- once utils/sql/fork/2026_12_17_loping_vrald_task.sql (core migration 9334)
-- fits 302000 in the loader's twenty steps. A character who finished the task
-- under the old data, when looting the last words completed it, may still
-- carry them: Vrald takes them then too, without a second reward.
function event_trade(e)
	local item_lib = require("items")
	for i = 1, 4 do
		local inst = e.trade["item" .. i]
		if inst.valid and inst:GetTaskDeliveredCount() > 0 then
			item_lib.check_turn_in(e.trade, {item1 = inst:GetID()})
		end
	end
	if e.other:IsTaskCompleted(302000) and item_lib.check_turn_in(e.trade, {item1 = LAST_WORDS}) then
		e.self:Say("Wegar's last words... Then my brother can rest at last. Thank you, " .. e.other:GetCleanName() .. ".")
	end
	item_lib.return_items(e.self, e.other, e.trade)
end
