function event_click_door(e)
	local door = e.door:GetDoorID();
	local entity_list = eq.get_entity_list();

	-- e.self:Message(MT.Lime,"Door ID is: [" .. door .. "] Open Type: [" .. e.door:GetOpenType() .. "] Lock Pick: [" .. e.door:GetLockPick() .. "] Key Item: [" .. e.door:GetKeyItem() .. "]");

	if (door == 19) then
		eq.get_entity_list():GetDoorsByDoorID(20):ForceOpen(e.self);
	elseif (door == 20) then
		if e.self:GetZ() <= 50 then -- Below door
			eq.get_entity_list():GetDoorsByDoorID(20):ForceOpen(e.self);
		end
	end
end

function event_enter_zone(e)
	if e.self:HasClassID(Class.SHAMAN) then
		local qglobals = eq.get_qglobals(e.self);
		local shaman_epic15_nadox = tonumber(eq.get_data("shaman_epic15_nadox")) or 0;
		if qglobals["shaman_epic"] == "3" and shaman_epic15_nadox == 0 then
			if eq.get_entity_list():IsMobSpawnedByNpcTypeID(227074) then
				eq.signal(227074, 1); -- NPC: Spiritseeker Nadox
			else
				eq.unique_spawn(227319,0,0,-536,-393,24,0); -- NPC: Spiritseeker Nadox
				eq.signal(227319, 1); -- NPC: Spiritseeker Nadox
				eq.set_data("shaman_epic15_nadox", "1",tostring(eq.seconds("2h"))); -- 2H Cooldown on event
			end
		end
	end
end

function event_loot(e)
	if e.self:HasClassID(Class.SHAMAN) and e.item:GetID() == 57085 then -- Item: Ring of the Undead Spiritcharmer
		local qglobals = eq.get_qglobals(e.self);
		if qglobals["shaman_epic"] == "3" then
			local x,y,z,h = e.self:GetX(), e.self:GetY(), e.self:GetZ(), e.self:GetHeading();
			eq.spawn2(283157,0,0,x,y,z,h); -- NPC: a_chest
			return 0;
		else
			return 1;
		end
	end
end
