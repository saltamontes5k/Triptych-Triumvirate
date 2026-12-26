-- a_mastruq_chaosslayer 297159  part of ZMTZ event

function event_combat(e)
	if e.joined then
		eq.set_timer("OOBcheck", 3000)
	else
		eq.stop_timer("OOBcheck")
	end
end

function event_timer(e)
	if e.timer:find("^enc_") or e.timer:find("^pet_aura_apply_") or e.timer:find("^af_heckle") then return; end -- [Ascendant] global scaling/aura timers are not this script's
	if e.timer == "OOBcheck" then
		eq.stop_timer("OOBcheck");
		if (e.self:GetX() < 1215 or e.self:GetY() > 106 or e.self:GetY() < -106) then
			e.self:CastSpell(3791,e.self:GetID()); -- Spell: Ocean's Cleansing
			e.self:GotoBind();
			e.self:WipeHateList();
		else
			eq.set_timer("OOBcheck", 3 * 1000);
		end
	end
end

function event_death_complete(e)
  eq.signal(297150, 100)
end
