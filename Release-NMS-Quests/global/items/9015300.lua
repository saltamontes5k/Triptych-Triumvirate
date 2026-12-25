--[[
	Sunrise Hills House Key (item 9015300)

	Clicking the key carries the owner to the interior of their currently placed
	home in the upstream housing model. eq.housing_home() resolves the owned
	estate -> plot native estate -> house interior instance, and returns the
	instance id and the plot address. The old NMS eq.house_get_instance_for_char
	lookup (`house` table) is retired and must not be used here.

	New house interiors are permanent instances (never_expires=1), so unlike the
	old NMS key no lease/timer refresh is needed. MoveZoneInstance also registers
	the character in instance_list_player if they are not already a member.
]]

function event_item_click(e)
	-- in item scripts e.self is the ItemInstance; the clicking player is e.owner
	local c = e.owner
	if not c or not c:IsClient() then return end

	local home = eq.housing_home(c:CharacterID())
	local instance_id = home and home.instance_id or 0
	if instance_id == 0 then
		c:Message(15, "The key is cold and unresponsive. You do not have a house standing in " ..
			"Sunrise Hills yet. Claim a plot from the Realtor, then place your house on it.")
		return
	end

	local address = home.address or ""
	local greeting = "Your key hums softly as it carries you home"
	if address ~= "" then
		greeting = greeting .. " to " .. address
	end
	c:Message(15, greeting .. "...")
	c:MoveZoneInstance(instance_id) -- no coords -> lands on the zone's safe point
end
