-- translocators.lua - shared helper for the Academy of Arcane Sciences
-- translocators that stand in for the broken boats.
--
-- butcher/#Translocator_Fithop.lua, #Translocator_Gethia.lua and
-- #Translocator_Stumpeh.lua call require('translocators'), but this module was
-- never shipped, so all three scripts failed to load and the NPCs were silent
-- (their working .pl twins never run because .lua takes priority).
-- Fork fix: see FORK_FIXES.md. If upstream ships its own translocators.lua,
-- keep theirs and drop this one.
--
-- Usage: helper.hail_text(e, "Ocean of Tears", {zone=69, x=..., y=..., z=..., heading=...})

local prog = require("nms_progression")

local M = {}

-- Destinations that sit behind a progression stage. Mirrors the %atlas entries
-- in plugins/NMS_progression_utils.pl for the zones these NPCs can send you to
-- (Ocean of Tears is classic and ungated).
local STAGE_BY_ZONE = {
	[96] = "RoK", -- timorous
}

function M.hail_text(e, destination, loc)
	if e.message:findi("hail") then
		local link = eq.say_link("travel to " .. destination, false, "travel to " .. destination)
		e.self:Say("Hello there, " .. e.other:GetCleanName() .. ". There seem to be some strange problems with the boats in this area. The Academy of Arcane Sciences has sent a small team of us to investigate them. If you need to [" .. link .. "] in the meantime, I can transport you to my companion there.")
	elseif e.message:findi(destination) then
		local stage = STAGE_BY_ZONE[loc.zone]
		if stage and not prog.gate_stage(e.other, stage) then
			-- same message plugin::is_eligible_for_zone($client, $zone, 1) gives
			e.other:Message(263, "You are not yet ready to experience that memory.")
			return
		end
		e.self:Say("Off you go!")
		e.other:MovePC(loc.zone, loc.x, loc.y, loc.z, loc.heading or 0)
	end
end

return M
