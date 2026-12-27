-- rivervale/#Brains_Controller.lua
-- NMS monster mission: Old Man McKenzie's Brains! (rivervale v60).
-- The zombie-super-soldier outbreak: six districts of Rivervale's militia
-- (20 brainwashed citizens, 20 fedora deputies, 20 militia chemists, 17
-- Fool's Gold patrons, the Fedora Champion, Mayor Gubbin) and then Sheriff
-- Roglio as the militia's finished super-soldier. Every expedition member
-- wears the Rivervale invading zombie (spirit template 140640, race 70) and
-- dead zombies are revived every REZ_POLLS -- the horde only fails if the
-- instance empties. Win: 18h replay lockout, one McKenzie's Special Brew
-- (41408) each and one AA point, then home to PoK.
--   * shroud work and persisted-shroud handling mirror the other McKenzie
--     mission controllers (two-poll deferral for the client's OP_Shroud hop),
--   * each district spawns its guards around the district point plus a
--     visible, non-aggro a_shambling_herald; once the district's guards are
--     down, hailing the herald advances (its script signals here),
--   * the task (800009) tracks the same kills with activitytype 2 (Kill);
--     this controller's own census is the win authority,
--   * say-driven fallback abilities live in rivervale/player.lua.
-- Version 0 Rivervale (the world zone) and v202 (Cake Defense) are untouched.

local BRAINS_VERSION  = 60
local RIVERVALE_ID    = 19 -- zoneidnumber (canonical), not zone.id
local BRAINS_TEMPLATE = 140640 -- Rivervale Invading Zombie 40
local BRAINS_RACE     = 70
local CONTROLLER_ID   = 1520002020
local BREW_ITEM       = 41408 -- McKenzie's Special Brew (alternate_currency 18)
local POK_ID          = 202
local POK_HOME        = { x = 263, y = 69, z = -125.375, h = 0 } -- McKenzie's spot
local REZ_SPELL       = 391 -- Revive (no XP loss)
local HERALD_ID       = 1520002028

local GUARD_IDS = {
	1520002021, -- a_brainwashed_citizen
	1520002022, -- a_militia_deputy
	1520002023, -- a_militia_chemist
	1520002024, -- a_fools_gold_patron
	1520002025, -- a_fedora_champion
	1520002026, -- Mayor_Gubbin
	1520002027, -- Sheriff_Roglio
}

-- Surveyed Rivervale points (X,Y,Z,H; the server's X,Y,Z order).
local POINTS = {
	zonein       = { x = -296.12, y = -364.9, z = 4, h = 390 }, -- Kithicor gate
	streets      = { x = -243, y = -18, z = 2.13, h = 155 },   -- behind the Fool's Gold
	watch        = { x = -200, y = 18.88, z = 3.38, h = 298 }, -- deputy post by the lane
	guild        = { x = -396, y = -224, z = -13.75, h = 90 }, -- guildhall lab floor
	tavern       = { x = -134, y = -61, z = 3, h = 0 },        -- outside the Fool's Gold
	tavern_named = { x = -165, y = -67, z = 14.13, h = 375 },  -- inside the Fool's Gold
	hall         = { x = -162, y = 95, z = 46.13, h = 55 },    -- Mayor's spot, town hall
	sheriff      = { x = -153, y = 92, z = 46.13, h = 258 },   -- Sheriff's spot, town hall
}

local DISTRICTS = {
	{
		key = "streets", npc = 1520002021, count = 20, scale = 0.8,
		intro = "The streets are full of warm, unsuspecting townsfolk. Infect twenty of them, then hail the shambling herald to move on.",
		done  = "The citizens stop screaming and start shambling. A bell rings beyond the houses.",
		line  = "The streets are yours. The militia watch is gathering.",
	},
	{
		key = "watch", npc = 1520002022, count = 20, scale = 0.8,
		intro = "Twenty fedora-wearing deputies form a line across the lane. They have been briefed on containment. Infect the whole watch, then hail the herald.",
		done  = "The watch falls back, still clutching its hats. Someone calls for the guild's chemists.",
		line  = "The watch has fallen back. Follow the sound of chanting.",
	},
	{
		key = "guild", npc = 1520002023, count = 20, scale = 0.7,
		intro = "The guildhall smells of chemicals and bad ideas. Twenty militia chemists stand guard over the lab. Infect them all, then hail the herald.",
		done  = "The chanting stops. Something heavy scrapes across the floor of the Fool's Gold.",
		line  = "The guildhall's defenders are down. There is still noise from the tavern.",
	},
	{
		key = "tavern", npc = 1520002024, count = 17, scale = 1.0,
		intro = "Seventeen off-duty militia are sheltering in the Fool's Gold, working through a cask of the prototype. Infect them, then hail the herald.",
		done  = "The last patron falls. The tavern goes quiet, except for one voice ordering another round.",
		line  = "One voice still answers from deeper inside the Fool's Gold.",
	},
	{
		key = "tavern_named", npc = 1520002025, count = 1, scale = 0,
		intro = "The Fedora Champion of the Fool's Gold steps out, hat askew and prototype coursing through his veins. Put him down, then hail the herald.",
		done  = "The champion folds like a cheap umbrella.",
		line  = "The tavern falls silent. The town's leaders have barricaded themselves in the town hall.",
	},
	{
		key = "hall", npc = 1520002026, count = 1, scale = 0,
		intro = "Mayor Gubbin is barricaded in the town hall with the militia's paperwork. Infect him, then hail the herald.",
		done  = "The Mayor falls. Upstairs, a chair scrapes back.",
		line  = "Only the Sheriff stands between the horde and the heart of Rivervale.",
	},
}

local BOSS = {
	npc = 1520002027,
	at = POINTS.sheriff,
	shout = "Behind me! We hold the hall, or we lose the town! The Sheriff adjusts his fedora. 'Containment,' he says, 'is a state of mind.' Then he draws his weapon.",
	death = "The Sheriff drops his weapon, then his fedora. The hat lands last. Somewhere under the town hall, a very expensive machine sighs and shuts itself off.",
}

-- 20 guard offsets; each district scales them to fit its floor space.
local RING = {
	{  10,   0 }, {   0,  10 }, { -10,   0 }, {   0, -10 },
	{   8,   8 }, {  -8,   8 }, {   8,  -8 }, {  -8,  -8 },
	{  16,   0 }, {   0,  16 }, { -16,   0 }, {   0, -16 },
	{  13,   9 }, { -13,   9 }, {  13,  -9 }, { -13,  -9 },
	{   9,  13 }, {  -9,  13 }, {   9, -13 }, {  -9, -13 },
}

local POLL_MS        = 1000
local START_POLLS    = 5   -- breathing room after the first zombie wears the form
local REZ_POLLS      = 15  -- a dead zombie is picked back up every 15s
local REWARD_MS      = 3000 -- let the unshroud reload settle before granting items
local SEND_HOME_MS   = eq.seconds("20s") * 1000
local KICK_MS        = 5000

-- state: "setup" (zombies dressing) -> "phase" (district wave) -> "boss" ->
-- "won" / "failed"
local state = "setup"
local phase_index = 0
local phase_age = 0
local phase_cleared = false
local start_countdown = -1
local rez_countdown = REZ_POLLS
local empty_polls = 0
-- Applying the shroud zones the client to itself (the decoy-zone reload) for
-- a few seconds; do not fail the mission while the horde is in flight.
local shroud_grace_until = 0
local seen_unshrouded = {} -- char_id -> true (present last shroud poll)
local reward_attempts = 0
local rewards_done = false

-- expedition members currently in this zone
local function members_in_zone()
	local members = {}
	local clients = eq.get_entity_list():GetClientList()
	for client in clients.entries do
		if client.valid then
			local dz = client:GetExpedition()
			if dz.valid
				and dz:GetZoneID() == RIVERVALE_ID
				and dz:GetZoneVersion() == BRAINS_VERSION then
				table.insert(members, client)
			end
		end
	end
	return members
end

-- Monster missions dismiss pets: a real pet would solo the militia, and the
-- shroud form is not supposed to have one. RemovePet() only detaches the
-- owner, so depop the pet mob itself.
local function dismiss_pets(client)
	local pet = client:GetPet()
	if pet and pet.valid then
		pet:Depop()
	end
end

local function count_alive(npc_id)
	local count = 0
	local npcs = eq.get_entity_list():GetNPCList()
	for npc in npcs.entries do
		if npc.valid and npc:GetNPCTypeID() == npc_id then
			count = count + 1
		end
	end
	return count
end

local function cleanup_npcs()
	for _, id in ipairs(GUARD_IDS) do
		eq.depop(id)
	end
	eq.depop(HERALD_ID)
end

local function spawn_guards(npc_id, at, count, scale)
	if count <= 1 then
		eq.spawn2(npc_id, 0, 0, at.x, at.y, at.z, at.h or 0)
		return
	end
	for i = 1, count do
		local off = RING[((i - 1) % #RING) + 1]
		eq.spawn2(npc_id, 0, 0, at.x + off[1] * scale, at.y + off[2] * scale, at.z, at.h or 0)
	end
end

local function spawn_herald(at)
	eq.depop(HERALD_ID)
	eq.spawn2(HERALD_ID, 0, 0, at.x + 4, at.y, at.z, at.h or 0)
end

local function start_district(index)
	local d = DISTRICTS[index]
	phase_index = index
	phase_age = 0
	phase_cleared = false
	local at = POINTS[d.key]
	spawn_guards(d.npc, at, d.count, d.scale or 0)
	spawn_herald(at)
	eq.zone_emote(15, d.intro)
end

local function spawn_boss()
	cleanup_npcs()
	state = "boss"
	phase_age = 0
	phase_cleared = false
	eq.spawn2(BOSS.npc, 0, 0, BOSS.at.x, BOSS.at.y, BOSS.at.z, BOSS.at.h or 0)
	eq.zone_emote(15, BOSS.shout)
end

local function victory()
	state = "won"
	local exp = eq.get_expedition()
	if exp.valid then
		exp:AddReplayLockout(eq.seconds("18h"))
	end
	eq.zone_emote(15, "The last defender falls. The militia's 'contained incident' is officially a cover-up.")
	eq.zone_emote(15, "The hunger fades. You wake in the Plane of Knowledge with a bottle in your hand and a suspicious new opinion about hats.")
	-- Unshroud first: RestoreNativeShroud restores the real inventory from the
	-- parked rows and immediately reloads the client, so an item summoned in the
	-- same tick would land in the form's old inventory and be discarded. The
	-- Brew and AA point are granted by brains_reward after the reload settles.
	for _, client in ipairs(members_in_zone()) do
		client:RemoveSpiritShroud()
		client:Message(15, "Old Man McKenzie's voice rolls up from somewhere behind your ribs: 'HA! The militia is calling it a contained incident. I'm calling it a Tuesday. One Brew and a point of enlightenment -- you've earned it. Try not to get better.'")
	end
	eq.set_timer("brains_reward", REWARD_MS)
	eq.set_timer("brains_send_home", SEND_HOME_MS)
end

local function fail_brains(reason)
	if state == "failed" or state == "won" then
		return
	end
	state = "failed"
	cleanup_npcs()
	eq.zone_emote(MT.Red, "The bells of Rivervale ring out over an empty hall. " .. reason .. " Old Man McKenzie's Brains! has FAILED.")
	for _, client in ipairs(members_in_zone()) do
		client:SendMarqueeMessage(MT.Red, 255, 1000, 1500, 4000, "THE OUTBREAK IS CONTAINED")
		client:Message(MT.Red, "The bells drown out the hunger. The militia calls it containment. Your borrowed body crumbles -- but the hunger will be back.")
		client:SendSound()
		client:RemoveSpiritShroud()
	end
	eq.set_timer("brains_fail_kick", KICK_MS)
end

local function shroud_work(members)
	local present = {}
	for _, client in ipairs(members) do present[client:CharacterID()] = true end
	for cid in pairs(seen_unshrouded) do
		if not present[cid] then seen_unshrouded[cid] = nil end
	end

	for _, client in ipairs(members) do
		dismiss_pets(client)
		local id = client:CharacterID()
		if client:GetRace() == BRAINS_RACE then
			seen_unshrouded[id] = nil
		elseif seen_unshrouded[id] then
			client:ApplySpiritShroud(BRAINS_TEMPLATE)
			shroud_grace_until = os.time() + 15
			dismiss_pets(client)
			-- Live-like: the shroud strips the real character's buffs so
			-- nothing rides along into the hallucination.
			client:BuffFadeAll()
			seen_unshrouded[id] = nil
		else
			seen_unshrouded[id] = true
		end
	end
end

function event_spawn(e)
	state = "setup"
	phase_index = 0
	phase_age = 0
	phase_cleared = false
	start_countdown = -1
	rez_countdown = REZ_POLLS
	empty_polls = 0
	shroud_grace_until = 0
	seen_unshrouded = {}
	reward_attempts = 0
	rewards_done = false
	eq.set_timer("brains_poll", POLL_MS)
end

function event_signal(e)
	if e.signal ~= 1 then
		return
	end
	if state == "phase" then
		local d = DISTRICTS[phase_index]
		local alive = count_alive(d.npc)
		-- Kill-then-hail can arrive between two polls; settle the clear here too.
		if not phase_cleared and phase_age >= 2 and alive == 0 then
			phase_cleared = true
			eq.zone_emote(15, d.done)
			eq.zone_emote(15, d.line)
		end
		if phase_cleared then
			if phase_index >= #DISTRICTS then
				spawn_boss()
			else
				start_district(phase_index + 1)
			end
		else
			eq.zone_emote(MT.Yellow, string.format("The herald sniffs the air. 'Not yet... %d still breathing.'", alive))
		end
	end
end

function event_timer(e)
	if e.timer == "brains_poll" then
		if state == "failed" or state == "won" then
			return
		end
		local members = members_in_zone()

		if state == "setup" then
			shroud_work(members)
			local ready = false
			for _, client in ipairs(members) do
				if client:GetRace() == BRAINS_RACE and client:GetHP() > 0 then
					ready = true
					break
				end
			end
			if ready then
				if start_countdown < 0 then
					start_countdown = START_POLLS
					eq.zone_emote(15, "Cold hunger wakes beneath your ribs. Rivervale's lamps glow ahead, the militia is calling this a contained incident, and eighty fedoras stand between you and a decent night's sleep.")
				elseif start_countdown > 0 then
					start_countdown = start_countdown - 1
					if start_countdown == 0 then
						state = "phase"
						start_district(1)
					end
				end
			else
				start_countdown = -1
			end
			return
		end

		-- an abandoned instance is a contained incident
		if #members == 0 then
			empty_polls = empty_polls + 1
			if empty_polls >= 2 and os.time() >= shroud_grace_until then
				fail_brains("The horde has left Rivervale.")
				return
			end
		else
			empty_polls = 0
		end

		shroud_work(members)

		-- zombie super-soldiers: the hunger picks a dead member back up.
		rez_countdown = rez_countdown - 1
		if rez_countdown <= 0 then
			rez_countdown = REZ_POLLS
			for _, client in ipairs(members) do
				if client:GetHP() <= 0 then
					e.self:CastSpell(REZ_SPELL, client:GetID())
					client:Message(15, "The hunger knits you back together. Up -- the militia is not done being wrong yet.")
				end
			end
		end

		phase_age = phase_age + 1
		if state == "phase" then
			local d = DISTRICTS[phase_index]
			if not phase_cleared and phase_age >= 2 and count_alive(d.npc) == 0 then
				phase_cleared = true
				eq.zone_emote(15, d.done)
				eq.zone_emote(15, d.line)
			end
		elseif state == "boss" then
			if not phase_cleared and phase_age >= 2 and count_alive(BOSS.npc) == 0 then
				phase_cleared = true
				eq.zone_emote(15, BOSS.death)
				victory()
			end
		end
	elseif e.timer == "brains_reward" then
		-- eq.set_timer timers repeat; stop this one and guard with rewards_done
		-- so the Brew and AA point are granted exactly once.
		eq.stop_timer("brains_reward")
		if state ~= "won" or rewards_done then
			return
		end
		local members = members_in_zone()
		if #members == 0 and reward_attempts < 3 then
			reward_attempts = reward_attempts + 1
			eq.set_timer("brains_reward", 1000)
			return
		end
		rewards_done = true
		for _, client in ipairs(members) do
			client:SummonItem(BREW_ITEM, 1)
			client:AddAAPoints(1)
		end
	elseif e.timer == "brains_send_home" then
		cleanup_npcs()
		for _, client in ipairs(members_in_zone()) do
			client:MovePC(POK_ID, POK_HOME.x, POK_HOME.y, POK_HOME.z, POK_HOME.h)
		end
		eq.depop()
	elseif e.timer == "brains_fail_kick" then
		-- Hard boot: removing every member tears the expedition down and the
		-- dynamic zone teleports the clients out to the safe return.
		local exp = eq.get_expedition()
		if exp.valid then
			exp:SetLocked(true, 2)
			exp:RemoveAllMembers()
		end
		eq.depop()
	end
end