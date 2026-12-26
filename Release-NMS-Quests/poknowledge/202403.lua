-- Frostfell (2012): #Santug_Claugg`s_Helper - Braxi Roundup
local FF = require("frostfell")

local function encourage(e)
	if e.other:IsTaskActive(FF.TASK.BRAXI) then
		if e.other:GetTaskActivityDoneCount(FF.TASK.BRAXI, 0) < 1 then
			FF.upd(e.other, FF.TASK.BRAXI, 0, 1)
		end
		if e.other:GetTaskActivityDoneCount(FF.TASK.BRAXI, 2) >= 1 then
			FF.upd(e.other, FF.TASK.BRAXI, 3, 1)
			e.self:Say("You caught one of the Braxi! Fine work - the keepers will sleep easier tonight.")
		else
			e.self:Say("The Braxi fled into Beasts' Domain. Speak with the harrowed Gigglegibber Goblin there.")
		end
	end
end

function event_say(e)
	if e.message:findi("hail") then
		if e.other:IsTaskActive(FF.TASK.BRAXI) then
			encourage(e)
		else
			e.self:Say("Happy Frostfell! The Braxi have escaped again. I wudd help if you will help me.")
		end
	elseif e.message:findi("wudd") or e.message:findi("help") then
		if not e.other:IsTaskActive(FF.TASK.BRAXI) then
			FF.assign(e.other, FF.TASK.BRAXI)
			if e.other:IsTaskActive(FF.TASK.BRAXI) then
				FF.upd(e.other, FF.TASK.BRAXI, 0, 1)
			end
		end
		e.self:Say("The Braxi fled into Beasts' Domain. Speak with the harrowed Gigglegibber Goblin there.")
	end
end
