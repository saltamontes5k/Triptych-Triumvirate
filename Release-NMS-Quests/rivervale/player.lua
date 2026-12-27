-- rivervale/player.lua
-- NMS test monster mission: the Fool's Gold Cake Defense (rivervale v202).
-- Also hosts the player-facing half of Old Man McKenzie's Brains! (rivervale
-- v60): death strips the zombie shroud silently so the controller's 15s
-- Revive can pick the member back up, and the zombie abilities have say
-- fallbacks (lesion / brains, plague) alongside the shroud AA kit.
-- Expedition members who zone in get shrouded into immobile birthday cakes by
-- the zone controller (shrouds.id 500). Every cake must declare "I am
-- delicious" before the defense starts; the controller only receives the start
-- signal once every shrouded cake in the instance has declared. Any member
-- death fails the defense instantly and unshrouds the victim for their bind
-- release. Version 0 Rivervale (the world zone) is untouched.

local CAKE_VERSION  = 202
local RIVERVALE_ID  = 19 -- zoneidnumber (canonical), not zone.id
local CONTROLLER_ID = 1520001801
local SIGNAL_START  = 1
local SIGNAL_FAIL   = 2
local READY_PHRASE  = "i am delicious"

local declared = {} -- char_id -> true (this zone session)

-- ---------------------------------------------------------------------------
-- Brains! (rivervale v60): player-side shroud/death bookkeeping and say
-- fallbacks. The controller (#Brains_Controller, npc 1520002020) owns the
-- phases, kills, revives and rewards.
-- ---------------------------------------------------------------------------
local BRAINS_VERSION       = 60
local BRAINS_RACE          = 70
local BRAINS_RIVERVALE_ID  = 19
local BRAINS_GUARD_IDS     = {
	1520002021, 1520002022, 1520002023, 1520002024,
	1520002025, 1520002026, 1520002027,
}
-- say fallback => spell / cooldown; the shroud AA kit mirrors these.
local BRAINS_ABILITIES = {
	lesion = { spell = 7492, cd = 12, needs_target = true,  label = "Lesion" },
	brains = { spell = 7492, cd = 12, needs_target = true,  label = "Lesion" },
	plague = { spell = 8334, cd = 30, needs_target = false, label = "Creeping Plague" },
}
local brains_cd = {}

local function in_brains()
	return eq.get_zone_instance_version() == BRAINS_VERSION
end

local function on_brains_expedition(client)
	local dz = client:GetExpedition()
	return dz.valid and dz:GetZoneID() == BRAINS_RIVERVALE_ID and dz:GetZoneVersion() == BRAINS_VERSION
end

local function nearest_brains_guard(client)
	local best, bestd = nil, nil
	local npcs = eq.get_entity_list():GetNPCList()
	for npc in npcs.entries do
		if npc.valid and npc:GetHP() > 0 then
			local tid = npc:GetNPCTypeID()
			for _, id in ipairs(BRAINS_GUARD_IDS) do
				if tid == id then
					local dx = npc:GetX() - client:GetX()
					local dy = npc:GetY() - client:GetY()
					local dzz = npc:GetZ() - client:GetZ()
					local d2 = dx * dx + dy * dy + dzz * dzz
					if not bestd or d2 < bestd then
						best, bestd = npc, d2
					end
					break
				end
			end
		end
	end
	return best
end

local function brains_ability_say(client, message)
	if client:GetRace() ~= BRAINS_RACE then
		return
	end
	local say = message:lower():gsub("[^a-z]+", "")
	local def = BRAINS_ABILITIES[say]
	if not def then
		return
	end
	local key = tostring(client:CharacterID()) .. "|" .. def.label -- aliases share one cooldown
	local now = os.time()
	local left = ((brains_cd[key] or 0) + def.cd) - now
	if left > 0 then
		client:Message(15, def.label .. " is not ready yet (" .. left .. " seconds).")
		return
	end
	local target_id
	if def.needs_target then
		local target = nearest_brains_guard(client)
		if not target then
			client:Message(15, "No militia within reach.")
			return
		end
		target_id = target:GetID()
	else
		target_id = client:GetID()
	end
	brains_cd[key] = now
	client:CastSpell(def.spell, target_id)
end

local function in_cake_defense()
	return eq.get_zone_instance_version() == CAKE_VERSION
end

local function on_cake_expedition(client)
	local dz = client:GetExpedition()
	return dz.valid and dz:GetZoneID() == RIVERVALE_ID and dz:GetZoneVersion() == CAKE_VERSION
end

-- Cakes currently in the instance = race 629 and on this expedition.
local function cake_counts()
	local total, ready = 0, 0
	local clients = eq.get_entity_list():GetClientList()
	for client in clients.entries do
		if client.valid and client:GetRace() == 629 and on_cake_expedition(client) then
			total = total + 1
			if declared[client:CharacterID()] then
				ready = ready + 1
			end
		end
	end
	return ready, total
end

function event_say(e)
	if in_brains() then
		brains_ability_say(e.self, e.message)
		return
	end
	if not in_cake_defense() then
		return
	end
	if not e.message:findi(READY_PHRASE) then
		return
	end
	if not on_cake_expedition(e.self) then
		return
	end
	if e.self:GetRace() ~= 629 then
		e.self:Message(15, "You must be a cake before you can declare your deliciousness -- give the baker a moment to coat you.")
		return
	end

	local cid = e.self:CharacterID()
	if declared[cid] then
		e.self:Message(15, "You have already declared your deliciousness. Let the other cakes speak up.")
		return
	end

	declared[cid] = true
	local ready, total = cake_counts()
	eq.zone_emote(15, string.format("%s declares their deliciousness. %d of %d cakes are ready.", e.self:GetCleanName(), ready, total))

	-- Only the last cake to declare starts the feast.
	if total > 0 and ready >= total then
		declared = {}
		eq.signal(CONTROLLER_ID, SIGNAL_START)
	end
end

function event_death(e)
	if in_brains() then
		if on_brains_expedition(e.self) then
			-- Silent unshroud so the controller's Revive returns a clean zombie.
			e.self:RemoveShroudSilent()
		end
		return
	end
	if not in_cake_defense() then
		return
	end
	-- Only expedition members fail the defense; a GM or stray visitor dying
	-- inside the instance must not wipe the run.
	if not on_cake_expedition(e.self) then
		return
	end
	-- Silent unshroud so the bind release wakes the real character; no
	-- packets here (client is on the death UI). global_player.pl is the
	-- safety net for any other exit path.
	e.self:RemoveShroudSilent()
	eq.signal(CONTROLLER_ID, SIGNAL_FAIL)
end