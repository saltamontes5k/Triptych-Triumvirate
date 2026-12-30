-- Ported from Russianranger/Triptych-Triumvirate fork fix F153
-- (Release-NMS-Quests/global/an_arcane_ward.lua, rr/main tip d3b4e7162).
-- F153. The ward of Ward of Destruction, ranks 6 and 7 (pets WARDWizardPet6 and 7),
-- and of Ward of Greater Destruction III to V (WARDWizardPet8 to 10). Same aura as
-- WARDWizardPet1 to 5: it burns more the higher the ward's level. NPC 730258 in the
-- Pillars of Alra has the same name and is no pet, so it is not in the list.
local AURA = {
	[1520001741] = 4841, -- WARDWizardPet10: Aura of Fire
	[1520001742] = 4841, -- WARDWizardPet6: Aura of Fire
	[1520001743] = 4841, -- WARDWizardPet7: Aura of Fire
	[1520001744] = 4841, -- WARDWizardPet8: Aura of Fire
	[1520001745] = 4841, -- WARDWizardPet9: Aura of Fire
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
