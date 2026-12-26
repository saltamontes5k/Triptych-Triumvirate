-- Frostfell (2012): a_harrowed_Gigglegibber_Goblin - Braxi Roundup (task 612010)
local FF = require("frostfell")

function event_say(e)
	if not e.message:findi("hail") then
		return
	end
	local c = e.other
	if not c:IsTaskActive(FF.TASK.BRAXI) then
		e.self:Say("The Braxi are loose all over the Domain! Talk to Santug Claugg's Helper in the Plane of Knowledge if you want to help.")
		return
	end
	if c:GetTaskActivityDoneCount(FF.TASK.BRAXI, 1) < 1 then
		FF.upd(c, FF.TASK.BRAXI, 1, 1)
		e.self:Say("You found me! The Braxi bolted when the strongbox broke. Take this Braxi Encapsulator Device - target a skiddish braxi and click the device to collect it.")
		if c:CountItem(FF.ITEM.BRAXI_DEVICE) < 1 then
			c:SummonItem(FF.ITEM.BRAXI_DEVICE)
		end
	elseif c:GetTaskActivityDoneCount(FF.TASK.BRAXI, 2) < 1 then
		if c:CountItem(FF.ITEM.BRAXI_DEVICE) < 1 then
			c:SummonItem(FF.ITEM.BRAXI_DEVICE)
			e.self:Say("Here - take another Braxi Encapsulator Device. Target a skiddish braxi and click the device.")
		else
			e.self:Say("Target a skiddish braxi and click the Braxi Encapsulator Device to collect it.")
		end
	else
		e.self:Say("You have your Braxi. Tell Santug Claugg's Helper in the Plane of Knowledge that we can rest easy.")
	end
end
