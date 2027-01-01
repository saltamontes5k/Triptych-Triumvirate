-- Burrower spawn-cycle encounter (ported from EQMacEmu/quests; re-id'd for
-- this database, v651). #a_summoned_hatchling (154097) drives a seven-stage
-- Larva -> Pupa -> Worm -> Crawler -> Burrower -> Restless -> Evolved
-- progression recorded in the "Burrower" qglobal.
--
-- The qglobal is the only phase authority: this file keeps no phase counter,
-- so a "#reload quests" (which resets module state but not qglobals) cannot
-- desync the cycle. EQMacEmu's stage ids 154011-154017 are live
-- grimling/skeleton NPCs in this database and stay untouched; the stages map
-- onto this database's own summoned chain (154143 larva, 154086 pupa,
-- 154113 worm, 154089 crawler, 154100 burrower), one added NPC (154559
-- restless, migration v651), and the evolved burrower (154142), which v651
-- retires from its 36h static spawn into the final Escaped-stage boss:
-- it pops at the hatchling's own site (-796,-161,-9), flees five seconds
-- after losing aggro and repops 22-26h later (signal 1), until a brood
-- death restarts the whole cycle.
--
-- Differences from the EQMacEmu original, deliberate: the restart depop
-- list covers every brood NPC (the original stranded a live Burrower), the
-- dead World:AdjustRespawnTimes branch is gone (that rule no longer
-- exists), and the phase is re-read from the qglobal on every Cycle tick
-- instead of incrementing module-local state.

local larva		= 154143;
local pupa		= 154086;
local worm		= 154113;
local crawler	= 154089;
local burrower	= 154100;
local restless	= 154559;
local evolved	= 154142;
local hatchling	= 154097;

local brood		= {larva, pupa, worm, crawler, burrower, restless};
local stages	= {larva, pupa, worm, crawler, burrower, restless, evolved};

local stage_ms		= 43200000;		-- 12h per stage
local final_ms		= 345600000;	-- 96h before the final stage
local escaped_min	= 79200000;		-- Evolved repop window, 22h
local escaped_max	= 93600000;		-- ...to 26h
local escaped_x		= -796;
local escaped_y		= -161;
local escaped_z		= -9;
local escaped_h		= 111;

function BurrowerPhase()
	local qglobals = eq.get_qglobals();
	return tonumber(qglobals["Burrower"]) or 0;
end

function SpawnStageAtHatchling(npc, e)
	eq.unique_spawn(npc, 0, 0, e.self:GetX(), e.self:GetY(), e.self:GetZ(), e.self:GetHeading());
end

function SpawnEvolved()
	eq.unique_spawn(evolved, 0, 0, escaped_x, escaped_y, escaped_z, escaped_h);
end

function RecordPhase(phase)
	eq.delete_global("Burrower");
	eq.set_global("Burrower", tostring(phase), 7, "F");
end

function HatchlingSpawn(e)
	eq.set_timer("Cycle", stage_ms);
	eq.set_timer("Burrow", 1000);
end

function HatchlingTimer(e)
	if(e.timer == "Cycle") then
		local next_phase = BurrowerPhase() + 1;
		if(next_phase > 7) then
			eq.stop_timer("Cycle");
			return;
		end
		if(next_phase == 7) then
			SpawnEvolved();
		else
			SpawnStageAtHatchling(stages[next_phase], e);
		end
		RecordPhase(next_phase);
		if(next_phase == 6) then
			eq.set_timer("Cycle", final_ms);
		elseif(next_phase == 7) then
			eq.stop_timer("Cycle");
		end
	elseif(e.timer == "Burrow") then
		-- rebuild the cumulative brood after a zone boot from the qglobal
		local phase = BurrowerPhase();
		for i = 1, phase do
			if(i == 7) then
				SpawnEvolved();
			else
				SpawnStageAtHatchling(stages[i], e);
			end
		end
		if(phase == 6) then
			eq.set_timer("Cycle", final_ms);
		elseif(phase == 7) then
			eq.stop_timer("Cycle");
		end
		eq.stop_timer("Burrow");
	elseif(e.timer == "EscapedSpawn") then
		eq.stop_timer("EscapedSpawn");
		SpawnEvolved();
	end
end

function HatchlingSignal(e)
	if(e.signal == 1) then
		eq.set_timer("EscapedSpawn", math.random(escaped_min, escaped_max));
	elseif(e.signal == 2) then
		eq.stop_timer("Cycle");
		eq.stop_timer("EscapedSpawn");
	end
end

function BurrowerDeath(e)
	if(eq.get_entity_list():IsMobSpawnedByNpcTypeID(restless) == false) then
		RestartCycle(e)
	end
end

function RestlessDeath(e)
	RestartCycle(e)
end

function EvolvedCombat(e)
	if(e.joined) then
		eq.set_timer("depop", 5000);
		if(not eq.is_paused_timer("depop")) then
			eq.pause_timer("depop");
		end
	else
		eq.resume_timer("depop");
	end
end

function EvolvedTimer(e)
	if(e.timer == "depop") then
		eq.signal(hatchling, 1);
		eq.depop();
	end
end

function EvolvedDeath(e)
	eq.signal(hatchling, 1);
end

function RestartCycle(e)
	eq.signal(hatchling, 2);
	for _, npc in ipairs(brood) do
		eq.depop(npc);
	end
	eq.depop(evolved);
	eq.depop_with_timer(hatchling);
	eq.delete_global("Burrower");
end

function event_encounter_load(e)
	eq.register_npc_event("burrower", Event.spawn, hatchling, HatchlingSpawn);
	eq.register_npc_event("burrower", Event.timer, hatchling, HatchlingTimer);
	eq.register_npc_event("burrower", Event.signal, hatchling, HatchlingSignal);
	eq.register_npc_event("burrower", Event.death, burrower, BurrowerDeath);
	eq.register_npc_event("burrower", Event.death, restless, RestlessDeath);
	eq.register_npc_event("burrower", Event.combat, evolved, EvolvedCombat);
	eq.register_npc_event("burrower", Event.death, evolved, EvolvedDeath);
	eq.register_npc_event("burrower", Event.timer, evolved, EvolvedTimer);
end
