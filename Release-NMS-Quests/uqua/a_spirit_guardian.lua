local rage_fury = 0;
local counter = 0;
local instance_id = eq.get_zone_instance_id();
local FAIL_TIME = 90 * 60 * 1000;
local ORB_DELAY = 5 * 1000; -- local speedup; use the same delay when a resumed zone restarts the orb

function event_spawn(e)
	e.self:SetSpecialAbility(SpecialAbility.immune_melee, 1)
	e.self:SetSpecialAbility(SpecialAbility.immune_magic, 1)
	e.self:SetSpecialAbility(SpecialAbility.immune_aggro, 1)
	e.self:SetSpecialAbility(SpecialAbility.immune_aggro_on, 1)
	e.self:SetSpecialAbility(SpecialAbility.no_harm_from_client, 1)
	-- Timers are not saved with the zone; restore the one that was running.
	rage_fury = tonumber(e.self:GetEntityVariable("rage_fury")) or 0;
	counter = tonumber(e.self:GetEntityVariable("counter")) or 0;
	if counter >= 2 then
		eq.set_timer("orb", ORB_DELAY);
	elseif rage_fury == 1 then
		eq.set_timer("fail", FAIL_TIME);
	end
end

function event_say(e)
	if rage_fury == 0 then
		if e.message:findi("hail") then
			e.self:Say("The paths of fury and rage will unlock the way to the chambers of destruction. Behind each behemoth lies the hallways of fury and rage. I am one of few spirits whose souls have been cleansed of the corruption of Trushar. Now you must cleanse the taint of destruction from your spirit. In order to do this, you must tempt yourself with power. Do you wish to know [" .. eq.say_link('more') .. "], or are you [" .. eq.say_link('ready') .. "]?")
    elseif e.message:findi("more") then
      e.self:Say("Only those who are worthy can walk the path of destruction. Defeating the harbingers of rage and fury is the only way to remove the taint that fills these halls. I would advise battling them simultaneously, as one will offer their power to the other shortly after being defeated. If you are successful, each altar will grant you its power and unlock the Chamber of Rites behind me. There you must give the power from each altar to its spectral keeper. If you are fast enough, you will remove the taint and gain access to the main ritual halls. That is where you will find Barxt and his followers. That is where your might will truly be tested. Tell me when you are [" .. eq.say_link("ready") .. "].");
		elseif e.message:findi("ready") then
			if not eq.get_entity_list():IsMobSpawnedByNpcTypeID(292054) and not eq.get_entity_list():IsMobSpawnedByNpcTypeID(292053) and not eq.get_entity_list():IsMobSpawnedByNpcTypeID(292042) then
				--traps 1 2 and 3 have to be down to proceed
				e.self:Say("May your gods protect you. Let the trials begin.");
				rage_fury = 1;
				e.self:SetEntityVariable("rage_fury", "1");
				eq.depop_with_timer(292019);
				eq.depop_with_timer(292020);
				eq.spawn2(292056,0,0,-822,-1249,8,376); -- NPC: a_rage_behemoth
				eq.spawn2(292055,0,0,-917,-1251,8,122); -- NPC: a_fury_behemoth
				eq.set_timer("fail", FAIL_TIME); -- 90 Minutes to failure
			else
				e.self:Say("The forces of the Trusik in the main entrance passages are still strong.  I am not sure how you bypassed them, but you will surely have no chance unless you rout them before proceeding any further.");
			end
		end
	end
end

function event_timer(e)
	if e.timer:find("^enc_") or e.timer:find("^pet_aura_apply_") or e.timer:find("^af_heckle") then return; end -- [Ascendant] global scaling/aura timers are not this script's
	local instance_id = eq.get_zone_instance_id();
	local qglobals = eq.get_qglobals(e.self);

	if e.timer == "fail" then
		eq.stop_timer("fail_timer");
		eq.set_global(instance_id.."_destper","1",3,"H6");
		eq.zone_emote(MT.Yellow,"Your time has elapsed, you must suffer the punishment of failure, there is nothing I can do to help now.");
	elseif e.timer == "orb" then
		eq.stop_timer("orb");
		eq.set_global(instance_id.."_spectre_door","1",3,"H6");

		-- Room Trash
		-- Charmable
		eq.spawn2(292063,0,0,-836,-692,25,510);
		eq.spawn2(292063,0,0,-906,-636,25,26);

		-- Non-Charmable
		eq.spawn2(eq.ChooseRandom(292062,292064,292085),0,0,-869,-691,25,508);
		eq.spawn2(eq.ChooseRandom(292062,292064,292085),0,0,-836,-637,26,254);
		eq.spawn2(eq.ChooseRandom(292062,292064,292085),0,0,-906,-692,25,26);
		eq.spawn2(eq.ChooseRandom(292062,292064,292085),0,0,-883,-636,26,266);
		eq.spawn2(eq.ChooseRandom(292062,292064,292085),0,0,-850,-637,26,254);

		-- Pre-Vrex Mini
		eq.spawn2(292065,5,0,-871,-209,59,250);	-- NPC: #Devastating_Construct
		
		-- Vrex Event
		eq.spawn2(292066,0,0,-871,-209,59,250);	-- NPC: #Preshna_the_Lost

		eq.get_entity_list():FindDoor(4):SetLockPick(0);

		eq.depop_with_timer(); -- a plain depop returns on the next zone boot
	end
end

function event_signal(e)
	local instance_id = eq.get_zone_instance_id();
	local qglobals = eq.get_qglobals(e.self);
	counter = counter + 1;
	e.self:SetEntityVariable("counter", tostring(counter));
	if counter == 2 then
		eq.stop_timer("fail_timer");
		if qglobals[instance_id.. '_destper'] == nil then
			eq.set_global(instance_id.."_destoff","1",3,"H6");
			eq.zone_emote(MT.Yellow,"The Altar of Fury and Altar of Rage hum in harmony. A bright flash of light illuminates the room momentarily, causing the tendrils of murky shadow to dissipate. The Aura of Destruction has faded away.");
		end
		eq.zone_emote(MT.Yellow,"A strange voice shouts, You fools! While you may have stopped the rituals of fury and rage, you are still too late to prevent me from transferring the power of Trushar into our stone guardian. If you wish death, then continue into my chambers!");
		eq.set_timer("orb", ORB_DELAY) -- 5s to spawn
	end
end
