--spawn trap at -1534,129,9.87
function event_spawn(e)
	eq.set_proximity(e.self:GetX() - 50, e.self:GetX() + 50, e.self:GetY() - 50, e.self:GetY() + 50);
	--eq.world_emote(13,"test");
end

function event_enter(e)
	--e.other:Message(MT.Yellow,"The gr");
	if(true) then
		local qglobals = eq.get_qglobals(e.self, e.other);
		if (qglobals["druid_epic"] == "7" and qglobals["druid_epic_dranik"] == nil and not eq.get_entity_list():IsMobSpawnedByNpcTypeID(336214)) then
			e.other:Message(MT.Yellow,"The ground shakes violently and a deep thudding sound rolls across the land");
			eq.set_global("druid_epic_dranik","1",0,"H2");
			eq.set_timer("druid_epic_depop",30*60*1000);
			eq.spawn2(336214, 0, 0, -1591,536,-40,202); -- NPC: #a_cracked_earthshaker
		end
	end
end

function event_timer(e)
	if e.timer:find("^enc_") or e.timer:find("^pet_aura_apply_") or e.timer:find("^af_heckle") then return; end -- [Ascendant] global scaling/aura timers are not this script's
	if (e.timer=="druid_epic_depop") then
		eq.stop_timer("druid_epic_depop");
		eq.depop_all(336214); 
	end
end
