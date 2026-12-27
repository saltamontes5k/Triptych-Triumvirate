-- rivervale/a_militia_deputy.lua
-- Brains! militia deputy (rivervale v60 only; the custom a_militia_deputy NPC
-- type is not spawned in the world zone). A callback to the world deputies'
-- "nice hat" line.
function event_say(e)
	if e.message:findi("nice hat") then
		e.self:Say("It is worn with pride. And it is definitely not broadcasting anything. Stop looking at the brim.")
	end
end
