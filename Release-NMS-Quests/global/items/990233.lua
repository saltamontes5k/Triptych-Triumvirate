-- global/items/990233.lua -- Emperor's Finest Bracers (ornament, April Fools).
-- Appearance-only augment: the gag is world-visible, so the click just says so.

function event_item_click(e)
	if e.other == nil then return end
	e.other:Message(15, "Nothing at all, and it fits perfectly.")
end
