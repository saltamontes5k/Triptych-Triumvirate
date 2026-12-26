-- Shadowrest: The Witch's Wishes (task 620011) grave encounter.
local WITCH = 620011
local MUSHROOM = 3001002

function event_enter_zone(e)
	local c = e.self
	if c:IsTaskActive(WITCH) and c:GetTaskActivityDoneCount(WITCH, 4) >= 1 and c:GetTaskActivityDoneCount(WITCH, 5) < 1 then
		c:UpdateTaskActivity(WITCH, 5, 1)
		c:Message(15, "A cold breath rises from the third headstone to the southeast. Pour the brew upon the grave.")
	end
end

function event_click_object(e)
	local obj = e.object
	if not obj or obj:GetItemID() ~= MUSHROOM then
		return
	end
	local c = e.self
	if not c:IsTaskActive(WITCH) then
		return
	end
	if c:GetTaskActivityDoneCount(WITCH, 5) < 1 then
		c:UpdateTaskActivity(WITCH, 5, 1)
	end
	c:UpdateTaskActivity(WITCH, 6, 1)
	c:Message(15, "You gather the dreadful mushroom growing from the grave.")
end
