-- rivervale/1520002027.lua
-- Brains! Sheriff Roglio (npc 1520002027), rivervale v60 only. The militia's
-- finished super-soldier; ID-keyed so the world-zone Sheriff_Roglio.lua
-- dialogue does not attach.
function event_say(e)
	if e.message:findi("nice hat") then
		e.self:Say("The Sheriff touches the brim of his fedora. 'It is worn with pride. It is also the only thing keeping my skull from becoming a suggestion.'")
	elseif e.message:findi("hail") then
		e.self:Say("The Sheriff adjusts his fedora. 'Containment,' he says, 'is a state of mind.' He draws his weapon.")
	end
end
