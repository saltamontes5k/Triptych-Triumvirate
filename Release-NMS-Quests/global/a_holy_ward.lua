-- Ported from Russianranger/Triptych-Triumvirate fork fix F153
-- (Release-NMS-Quests/global/a_holy_ward.lua, rr/main tip d3b4e7162).
-- F153. The ward of Ward of Purity, ranks 7 to 12 (pets WARDClericPet15 to 20).
-- The lower ranks have a script each, WARDClericPet9 to 11. Same rhythm here.
-- No aura in the spell data removes more than 9 counters.
local AURA = {
	[1520001725] = 12708, -- rank 7: Aura of Spirit Cleansing, 7 disease and poison counters
	[1520001726] = 12709, -- rank 8: 8 counters
	[1520001727] = 12710, -- rank 9: 9 counters
	[1520001728] = 12710, -- rank 10
	[1520001729] = 12710, -- rank 11
	[1520001730] = 12710, -- rank 12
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
