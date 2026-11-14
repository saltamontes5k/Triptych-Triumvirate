-- global/items/990235.lua -- Emperor's Finest Leggings (ornament, April Fools).
-- Appearance-only augment: the gag is world-visible, so the click just says so.

function event_item_click(e)
	if e.other == nil then return end
	e.other:Message(15, "The world has stopped noticing your trousers.")
end
