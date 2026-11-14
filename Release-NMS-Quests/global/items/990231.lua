-- global/items/990231.lua -- Emperor's Finest Breastplate (ornament, April Fools).
-- Appearance-only augment: the gag is world-visible, so the click just says so.

function event_item_click(e)
	if e.other == nil then return end
	e.other:Message(15, "Your chest feels a breeze it has never once deserved.")
end
