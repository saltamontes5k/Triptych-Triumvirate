-- Lord Brekt (478770) -- SoD Korafax raid 4 / Seeds of Destruction capstone.
-- Rasper: raidDiscord.html (Edge of Destruction, Citadel of the Worldslayer).
--
-- Scaffold encounter (the full Citadel run has seven events; this server ships
-- the capstone as a fourth Korafax raid so the era can be finished):
--   * Edge of Destruction -- random client 12k every 30s.
--   * chaotic whirling winds -- 8k AE within 200 every 45s.
--   * 75/50/25% -- two Discord soldiers join the fight.
-- On death: Treasure_of_Lord_Brekt chest + controller lockout, and the
-- progression memory (A Little Bird, NPC 26000) that writes the Underfoot
-- gate objective "lord brekt" under stage UF.

local raid = require("sod_raids")
local memory = require("nms_memory")

local engaged = false
local hard = false
local adds = {}
local waves = { 75, 50, 25 }
local wave_idx = 1

local function clear_adds()
	local el = eq.get_entity_list()
	for _, id in ipairs(adds) do
		local mob = el:GetNPCByID(id)
		if mob and mob.valid then mob:Depop() end
	end
	adds = {}
end

local function reset(e)
	engaged = false
	wave_idx = 1
	clear_adds()
	for _, t in ipairs({ "edge", "storm", "resetcheck" }) do
		eq.stop_timer(t)
	end
	e.self:Heal()
	eq.zone_emote(15, "Lord Brekt withdraws into the discordant haze, still laughing.")
end

function event_combat(e)
	if e.joined then
		if not engaged then
			engaged = true
			hard = raid.is_hard()
			if hard then
				raid.scale_hard(e.self, 1.6)
				eq.zone_emote(15, "The timeshear hardens -- Brekt comes in its harder thread!")
			end
			eq.set_timer("edge", hard and 22000 or 30000)
			eq.set_timer("storm", hard and 35000 or 45000)
			eq.zone_emote(15, "Lord Brekt, Rider of Discord, raises the Edge of Destruction!")
		end
		eq.stop_timer("resetcheck")
	else
		eq.set_timer("resetcheck", 60000)
	end
end

function event_timer(e)
	if e.timer == "resetcheck" then
		if not e.self:IsEngaged() then reset(e) end
		return
	end
	if not engaged then return end

	if e.timer == "edge" then
		local victim = raid.random_client(e.self:GetX(), e.self:GetY(), 300)
		if victim then
			eq.zone_emote(15, "The Edge of Destruction cuts through " .. victim:GetCleanName() .. "!")
			raid.hit(e.self, victim, hard and 16000 or 12000)
		end
	elseif e.timer == "storm" then
		eq.zone_emote(13, "Chaotic, whirling winds tear at the raid!")
		for _, client in ipairs(raid.alive_clients(e.self:GetX(), e.self:GetY(), 200)) do
			raid.hit(e.self, client, hard and 11000 or 8000)
		end
	end

	if wave_idx <= #waves and e.self:GetHPRatio() <= waves[wave_idx] then
		wave_idx = wave_idx + 1
		for i = 1, hard and 3 or 2 do
			local mob = raid.spawn_add(i == 1 and raid.ADD.ratuk or raid.ADD.ikaav, e.self, 70)
			if mob then
				adds[#adds + 1] = mob:GetID()
				local targets = raid.alive_clients(e.self:GetX(), e.self:GetY(), 300)
				if #targets > 0 then
					mob:AddToHateList(targets[math.random(#targets)], 1000, 10000)
				end
			end
		end
		eq.zone_emote(15, "Discord soldiers step out of the rift to shield their lord!")
	end
end

function event_death_complete(e)
	clear_adds()
	for _, t in ipairs({ "edge", "storm" }) do eq.stop_timer(t) end
	eq.zone_emote(15, "Lord Brekt, Rider of Discord, falls -- the last thread of the Korafax campaign snaps.")
	raid.spawn_chest(e, raid.chest_for("BREKT", raid.is_hard()))
	eq.signal(raid.CTRL.BREKT, 1)
	memory.spawn(e, "UF", "lord brekt")
end
