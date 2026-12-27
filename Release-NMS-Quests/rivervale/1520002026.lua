-- rivervale/1520002026.lua
-- Brains! Mayor Gubbin (npc 1520002026), rivervale v60 only. ID-keyed so the
-- world-zone Mayor_Gubbin.lua dialogue does not attach to the infected Mayor.
function event_say(e)
	if e.message:findi("nice hat") then
		e.self:Say("The Mayor clutches his bare head. 'I never wore one! That was the militia's department!'")
	elseif e.message:findi("hail") then
		e.self:Say("The Mayor straightens his coat. 'I demand to know who authorized this! The project was fully funded, the fedoras were fully calibrated -- oh. Oh dear.'")
	end
end
