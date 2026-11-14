-- global/items/990230.lua -- Emperor's Finest Crown (ornament, April Fools).
-- Appearance-only augment: the gag is world-visible, so the click just says so.

function event_item_click(e)
	if e.other == nil then return end
	e.other:Message(15, "You feel scandalously underdressed.")
end
