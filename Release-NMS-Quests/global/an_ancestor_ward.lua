-- Ported from Russianranger/Triptych-Triumvirate fork fix F153
-- (Release-NMS-Quests/global/an_ancestor_ward.lua, rr/main tip d3b4e7162).
-- F153. The ward of Blessing of the Ancients (pets WARDShamanPet9 to 11).
-- Same aura as WARDShamanPet1 to 8: it heals more the higher the ward's level.
local AURA = {
	[1520001738] = 4795, -- WARDShamanPet10: Aura of Restoration
	[1520001739] = 4795, -- WARDShamanPet11: Aura of Restoration
	[1520001740] = 4795, -- WARDShamanPet9: Aura of Restoration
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
