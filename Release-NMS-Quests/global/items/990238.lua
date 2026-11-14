-- global/items/990238.lua -- Emperor's Finest Parry-Nothing (ornament, April Fools).
-- Appearance-only augment: the gag is world-visible, so the click just says so.

function event_item_click(e)
	if e.other == nil then return end
	e.other:Message(15, "You parry with the confidence of a man holding nothing.")
end
