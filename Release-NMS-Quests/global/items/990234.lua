-- global/items/990234.lua -- Emperor's Finest Gloves (ornament, April Fools).
-- Appearance-only augment: the gag is world-visible, so the click just says so.

function event_item_click(e)
	if e.other == nil then return end
	e.other:Message(15, "Your hands look suspiciously bare for someone wearing gloves.")
end
