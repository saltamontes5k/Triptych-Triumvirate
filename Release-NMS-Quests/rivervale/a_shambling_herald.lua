-- rivervale/a_shambling_herald.lua
-- Brains! rally marker (rivervale v60). Hail it once the current district's
-- guards are down; it signals the controller (1520002020), which advances the
-- outbreak. It is visible, stationary and non-aggro; a_shambling_herald is a
-- custom NPC type used only by this mission.
local CONTROLLER = 1520002020

function event_say(e)
	if e.message:findi("^hail") then
		e.self:Say("The herald tilts its head toward the next scream.")
		eq.signal(CONTROLLER, 1)
	end
end
