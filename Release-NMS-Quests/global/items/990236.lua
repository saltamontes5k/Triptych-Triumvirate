-- global/items/990236.lua -- Emperor's Finest Boots (ornament, April Fools).
-- Appearance-only augment: the gag is world-visible, so the click just says so.

function event_item_click(e)
	if e.other == nil then return end
	e.other:Message(15, "The boots are still there. That is the joke.")
end
