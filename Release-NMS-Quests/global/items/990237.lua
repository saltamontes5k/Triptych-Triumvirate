-- global/items/990237.lua -- Emperor's Finest Blade (ornament, April Fools).
-- Appearance-only augment: the gag is world-visible, so the click just says so.

function event_item_click(e)
	if e.other == nil then return end
	e.other:Message(15, "The blade is real. The blade is not visible. Both are true.")
end
