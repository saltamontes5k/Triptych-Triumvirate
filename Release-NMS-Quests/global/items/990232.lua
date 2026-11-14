-- global/items/990232.lua -- Emperor's Finest Sleeves (ornament, April Fools).
-- Appearance-only augment: the gag is world-visible, so the click just says so.

function event_item_click(e)
	if e.other == nil then return end
	e.other:Message(15, "Your arms are suddenly, gloriously unemployed.")
end
