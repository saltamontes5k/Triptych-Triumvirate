-- Ported from Russianranger/Triptych-Triumvirate fork fix F153
-- (Release-NMS-Quests/global/a_nature_ward.lua, rr/main tip d3b4e7162).
-- F153. The ward of Nature's Boon, ranks 12 and up (pets WARDDruidPet14 to 20).
-- Same aura as WARDDruidPet1 to 8: it heals more the higher the ward's level.
local AURA = {
	[1520001731] = 4795, -- WARDDruidPet14: Aura of Restoration
	[1520001732] = 4795, -- WARDDruidPet15: Aura of Restoration
	[1520001733] = 4795, -- WARDDruidPet16: Aura of Restoration
	[1520001734] = 4795, -- WARDDruidPet17: Aura of Restoration
	[1520001735] = 4795, -- WARDDruidPet18: Aura of Restoration
	[1520001736] = 4795, -- WARDDruidPet19: Aura of Restoration
	[1520001737] = 4795, -- WARDDruidPet20: Aura of Restoration
};

function event_spawn(e)
	if AURA[e.self:GetNPCTypeID()] then
		eq.set_timer("first_cast", 1000);
		eq.set_timer("cast_spell", 10 * 1000);
	end
end

function event_timer(e)
	if e.timer == "first_cast" then
		eq.stop_timer("first_cast");
	elseif e.timer ~= "cast_spell" then
		return;
	end
	e.self:CastSpell(AURA[e.self:GetNPCTypeID()], e.self:GetID());
end
