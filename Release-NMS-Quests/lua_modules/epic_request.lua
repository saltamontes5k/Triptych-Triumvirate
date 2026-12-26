-- epic_request.lua -- "An Epic Request" (epic ornamentation quest), adapted for EQS.
-- Ported from Ascendant-Server f95dd39 epic_request.lua. EQS differences:
--   * tasks are relocated to 506001-506016 (506000 + class id) because 505751-505763 are live local quests
--   * trials are chosen from the character's active multiclass bitmask, not GetClass()
--   * rewards/eligibility scan every epic item the character holds and use local base ornaments
--   * epic turn-ins are class-agnostic on EQS; this script still offers only active-class trials
-- Quest giver: Lady_Carolline_of_Thex (felwithea). 16 class tasks, 17 activities each (16 zones + report).
local MAP = require("epic_request_map")

local M = {}
M.TASK_BASE   = 506000
M.FINAL_ACT   = 16
M.CAROLLINE   = 2000950
M.WARD_TICKS  = 34      -- 34 ticks x 3 s ~ 100 s: a class "ward" fades by itself if the signature skill is not used
M.MAX_SECONDS = 900     -- a trial nobody finishes is cleaned up after 15 minutes

M.CLASSNAME = { "Warrior", "Cleric", "Paladin", "Ranger", "Shadow Knight", "Druid", "Monk", "Bard", "Rogue",
                "Shaman", "Necromancer", "Wizard", "Magician", "Enchanter", "Beastlord", "Berserker" }

-- guide order; activity id = index - 1
M.ZONES = {
  { short = "dreadlands",    cls = 8,  name = "The Dreadlands",                agent = "Lyrewarden_Selwyn" },
  { short = "lakeofillomen", cls = 16, name = "Lake of Ill Omen",              agent = "Gladiator_Hrokk" },
  { short = "cabeast",       cls = 14, name = "Cabilis East",                  agent = "Mindwarden_Ilvani" },
  { short = "emeraldjungle", cls = 10, name = "The Emerald Jungle",            agent = "Spiritwarden_Tazuk" },
  { short = "timorous",      cls = 2,  name = "Timorous Deep",                 agent = "Hospitaller_Maren" },
  { short = "nro",           cls = 5,  name = "Northern Desert of Ro",         agent = "Reaver_Skarn" },
  { short = "freportw",      cls = 12, name = "West Freeport",                 agent = "Magister_Orivel" },
  { short = "southkarana",   cls = 13, name = "The Southern Plains of Karana", agent = "Conjurer_Pell" },
  { short = "jaggedpine",    cls = 6,  name = "The Jaggedpine Forest",         agent = "Grovewarden_Faelin" },
  { short = "nedaria",       cls = 4,  name = "Nedaria's Landing",             agent = "Huntmaster_Tarr" },
  { short = "everfrost",     cls = 11, name = "Everfrost Peaks",               agent = "Gravewarden_Vex" },
  { short = "mischiefplane", cls = 9,  name = "The Plane of Mischief",         agent = "Drenick_Nyrae" },
  { short = "acrylia",       cls = 15, name = "Acrylia Caverns",               agent = "Packwarden_Ulgrim" },
  { short = "butcher",       cls = 1,  name = "Butcherblock Mountains",        agent = "Sergeant_Brann_Hale" },
  { short = "mistmoore",     cls = 3,  name = "The Castle of Mistmoore",       agent = "Sir_Edric_Valorn" },
  { short = "airplane",      cls = 7,  name = "The Plane of Sky",              agent = "Brother_Quillon" },
}
local ZIDX, CLSZONE = {}, {}
for i, z in ipairs(M.ZONES) do ZIDX[z.short] = i; CLSZONE[z.cls] = i end
M.ZIDX = ZIDX

local YELLOW = (MT and MT.Yellow) or 15
local S = {}   -- per zone trial state

-- ---------------------------------------------------------------- helpers
local function ent() return eq.get_entity_list() end
local function zshort() return eq.get_zone_short_name() end
local function npc_by_id(id)
  if not id then return nil end
  local n = ent():GetNPCByID(id)
  if n ~= nil and n.valid then return n end
  return nil
end
local function alive(id) local n = npc_by_id(id); return n ~= nil and n:GetHP() > 0 end
local function tell(owner, text) owner:Message(YELLOW, text) end
local function dist(a, b)
  local dx, dy = a:GetX() - b:GetX(), a:GetY() - b:GetY()
  return math.sqrt(dx * dx + dy * dy)
end
local function get_owner(st)
  local o = ent():GetClientByCharID(st.charid)
  if o ~= nil and o.valid then return o end
  return nil
end
local function spaced(s) return (s:gsub("_", " ")) end

local function cleanup(st)
  for _, id in ipairs(st.ids or {}) do
    local n = npc_by_id(id)
    if n then n:Depop() end
  end
  st.ids = {}
end

local function spawn(c, npcid, dx, dy, hostile)
  local st = c.st
  local n = eq.spawn2(npcid, 0, 0, st.ax + dx, st.ay + dy, st.az + 2, st.ah)
  if n == nil or not n.valid then return nil end
  st.ids[#st.ids + 1] = n:GetID()
  if hostile and c.owner then n:AddToHateList(c.owner, 1) end
  return n
end

local function ward_on(c, n, text)
  c.st.ward, c.st.ward_t = true, c.st.tick
  pcall(function() n:SetInvul(true) end)
  tell(c.owner, text)
end
local function ward_off(c, n, text)
  c.st.ward = false
  pcall(function() n:SetInvul(false) end)
  tell(c.owner, text)
end
local function ward_timeout(c) return c.st.tick - c.st.ward_t >= M.WARD_TICKS end

-- ---------------------------------------------------------------- ornaments
local function available_trial_classes(p)
  local out = {}
  for cls = 1, 16 do
    if p:HasClass(cls) then out[#out + 1] = cls end
  end
  return out
end

local function active_task_class(p)
  for cls = 1, 16 do
    if p:IsTaskActive(M.TASK_BASE + cls) then return cls end
  end
  return nil
end

local function held_gens(p)
  local h = {}
  for id, d in pairs(MAP.epics) do
    if p:HasItem(id) then h[d.gen] = true end
  end
  return h
end
local function flag_key(p, cat) return "epicreq-" .. cat .. "-" .. p:CharacterID() end
local function has_flag(p, cat) return eq.get_data(flag_key(p, cat)) == "1" end
local function claim_key(p, orn) return "epicreq-claimed-" .. p:CharacterID() .. "-" .. tostring(orn) end
local function has_claimed(p, orn) return eq.get_data(claim_key(p, orn)) == "1" end

-- category the next completion records: "hi" (2.0 + 1.5 ornaments) or "lo" (1.0 ornaments)
local function next_category(p)
  local h = held_gens(p)
  if (h["2.0"] or h["1.5"]) and not has_flag(p, "hi") then return "hi" end
  if h["1.0"] and not has_flag(p, "lo") then return "lo" end
  return nil
end

local function available_ornaments(p)
  local out, seen = {}, {}
  local hi, lo = has_flag(p, "hi"), has_flag(p, "lo")
  for id, d in pairs(MAP.epics) do
    local ok = ((d.gen == "2.0" or d.gen == "1.5") and hi) or (d.gen == "1.0" and lo)
    if ok and p:HasItem(id) and not seen[d.orn] and not has_claimed(p, d.orn) then
      seen[d.orn] = true
      out[#out + 1] = { item = d.orn, name = MAP.orn_names[d.orn] or ("item " .. d.orn) }
    end
  end
  table.sort(out, function(a, b) return a.item < b.item end)
  return out
end

local function trial_links(p)
  local links = {}
  for _, cls in ipairs(available_trial_classes(p)) do
    links[#links + 1] = "[" .. eq.say_link("begin as " .. M.CLASSNAME[cls]) .. "]"
  end
  return table.concat(links, ", ")
end

local function chosen_trial_class(p, m)
  local avail = available_trial_classes(p)
  local explicit = m:find("begin as ", 1, true)
  if explicit then
    for _, cls in ipairs(avail) do
      local name = M.CLASSNAME[cls]:lower()
      if m:find("begin as " .. name, explicit, true) then return cls end
    end
    return nil  -- explicitly named class is not one the character carries
  end
  -- Legacy bare "begin": use the primary class when it is one of the active classes.
  if m:find("begin", 1, true) then
    local primary = p:GetClass()
    for _, cls in ipairs(avail) do
      if cls == primary then return cls end
    end
    if #avail == 1 then return avail[1] end
  end
  return nil
end

function M.carolline_say(e)
  local p, m = e.other, e.message:lower()
  local self = e.self
  if m:find("hail") then
    self:Say("Well met, " .. p:GetCleanName() .. ". I am Lady Carolline of Thex. Many a hero has carried an epic into battle and wished its "
      .. "likeness could be [" .. eq.say_link("ornamentation") .. "] worth the legend. I can arrange that, for a small [" .. eq.say_link("request") .. "].")
  elseif m:find("request") or m:find("ornamentation") then
    self:Say("Sixteen places hold a piece of the story. Walk fifteen of them, each at its marked spot, and face the trial that waits in the sixteenth, "
      .. "the one meant for a calling you carry. Come back to me when it is done and I will record your deed. A 2.0 epic earns the 1.5 and 2.0 "
      .. "ornaments for as long as you carry the epic; a 1.0 epic earns the 1.0 ornaments. To earn both, make the journey twice. "
      .. "Choose your trial: " .. trial_links(p) .. ". Or ask for the [" .. eq.say_link("ornaments") .. "] you may take.")
  elseif m:find("begin") then
    local busy = active_task_class(p)
    if busy then
      self:Say("You are already on my errand as a " .. M.CLASSNAME[busy] .. ", " .. p:GetCleanName() .. ". Check your task window.")
      return
    end
    local chosen = chosen_trial_class(p, m)
    if not chosen then
      self:Say("Choose a trial for a class you carry: " .. trial_links(p) .. ".")
      return
    end
    local cat = next_category(p)
    if not cat then
      if has_flag(p, "hi") or has_flag(p, "lo") then
        self:Say("Your deeds are already recorded for every epic you carry. Bring me a different epic generation, or take your [" .. eq.say_link("ornaments") .. "].")
      else
        self:Say("I need to see your epic first, " .. p:GetCleanName() .. ". Carry it, then speak to me again.")
      end
      return
    end
    p:AssignTask(M.TASK_BASE + chosen, 0, false)
    local z = M.ZONES[CLSZONE[chosen]]
    self:Say("So be it. Your task is in your journal. Fifteen of the places are only a matter of arriving. The sixteenth, "
      .. z.name .. ", is a trial for a " .. M.CLASSNAME[chosen] .. ": find " .. spaced(z.agent) .. " there.")
  elseif m:find("ornaments") then
    local list = available_ornaments(p)
    if #list == 0 then
      self:Say("I cannot offer you any ornament yet. Is your deed recorded, and are you carrying the epic? Say [" .. eq.say_link("request") .. "] if you need to start.")
      return
    end
    self:Say("For the epics you carry, I can craft the following. Each ornament can be claimed once per character.")
    for _, o in ipairs(list) do
      self:Say("[" .. eq.say_link("ornament " .. o.item, false, o.name) .. "]")
    end
  else
    local id = m:match("ornament (%d+)")
    if id then
      id = tonumber(id)
      for _, o in ipairs(available_ornaments(p)) do
        if o.item == id then
          eq.set_data(claim_key(p, id), "1")
          p:SummonItem(id)
          self:Say("Take it, " .. p:GetCleanName() .. ". May it do your epic justice.")
          return
        end
      end
      if has_claimed(p, id) then
        self:Say("I have already made that ornament for you, " .. p:GetCleanName() .. ".")
      else
        self:Say("I cannot make that one for you.")
      end
    end
  end
end

-- hail while the report activity is active: records the deed
function M.carolline_report(e)
  local p = e.other
  local cls = active_task_class(p)
  if not cls then return false end
  local tid = M.TASK_BASE + cls
  if not p:IsTaskActive(tid) or not p:IsTaskActivityActive(tid, M.FINAL_ACT) then return false end
  local cat = next_category(p)
  if not cat then
    e.self:Say("You have done everything I asked, " .. p:GetCleanName() .. ", but I cannot see the epic I am to record this for. Carry it, and speak to me again.")
    return true
  end
  eq.set_data(flag_key(p, cat), "1")
  p:UpdateTaskActivity(tid, M.FINAL_ACT, 1)
  e.self:Say("It is done. " .. (cat == "hi" and "Your 2.0 and 1.5 ornaments" or "Your 1.0 ornaments")
    .. " are yours to take whenever you hold the epic. Ask me about your [" .. eq.say_link("ornaments") .. "].")
  return true
end

-- ---------------------------------------------------------------- class trials
local EV = {}

-- 8 Bard, The Dreadlands
EV[8] = {
  intro = "A dread dirgekeeper has taken the old chorus hostage with its droning. It cannot be harmed while the drone holds; lull it to sleep with your songs.",
  start = function(c)
    local b = spawn(c, 2000980, 40, 0, true); c.st.boss = b:GetID()
    spawn(c, 2000981, 36, -18, true); spawn(c, 2000981, 36, 18, true)
    ward_on(c, b, "A droning dirge wraps the dirgekeeper. (Mesmerize it with a song to break the drone.)")
  end,
  tick = function(c)
    local b = npc_by_id(c.st.boss); if not b then return "win" end
    if c.st.ward then
      if b:IsMezzed() then ward_off(c, b, "The dirgekeeper slumps, and the drone breaks.")
      elseif ward_timeout(c) then ward_off(c, b, "The drone stutters and fades by itself.") end
    end
  end,
}

-- 14 Enchanter, Cabilis East
EV[14] = {
  intro = "A thought-eater feeds through two dazed thralls. It cannot be harmed while its thralls are awake; mesmerize them.",
  start = function(c)
    local b = spawn(c, 2000984, 42, 0, true); c.st.boss = b:GetID()
    c.st.thralls = {}
    for _, off in ipairs({ -18, 18 }) do
      local t = spawn(c, 2000985, 34, off, true); if t then c.st.thralls[#c.st.thralls + 1] = t:GetID() end
    end
    ward_on(c, b, "The thought-eater drinks from its thralls and shrugs off every blow. (Mesmerize or defeat both thralls.)")
  end,
  tick = function(c)
    local b = npc_by_id(c.st.boss); if not b then return "win" end
    if c.st.ward then
      local awake = 0
      for _, id in ipairs(c.st.thralls) do
        local t = npc_by_id(id)
        if t and not t:IsMezzed() then awake = awake + 1 end
      end
      if awake == 0 then ward_off(c, b, "The thralls slump and the thought-eater is left exposed.")
      elseif ward_timeout(c) then ward_off(c, b, "The thought-eater tires of its thralls and the ward fades by itself.") end
    end
  end,
}

-- 10 Shaman, The Emerald Jungle
EV[10] = {
  intro = "A feral spirit stalker is wrapped in primal vigour. Weaken it with your spirit magic (slow, curse, disease) to strip its ward.",
  start = function(c)
    local b = spawn(c, 2000986, 40, 0, true); c.st.boss = b:GetID()
    ward_on(c, b, "The spirit stalker bristles with primal vigour. (Slow or curse it; two lingering effects will break the ward.)")
  end,
  tick = function(c)
    local b = npc_by_id(c.st.boss); if not b then return "win" end
    if c.st.ward then
      local n = 0
      pcall(function() n = b:BuffCount() end)
      if n >= 2 then ward_off(c, b, "The stalker staggers under your spirit magic. Its ward is gone.")
      elseif ward_timeout(c) then ward_off(c, b, "The stalker's vigour ebbs by itself.") end
    end
  end,
}

-- 2 Cleric, Timorous Deep
EV[2] = {
  intro = "Brother Eshal is wounded and beset by drowned wraiths. Keep him alive through four waves while his wounds weep.",
  start = function(c)
    local p = spawn(c, 2000988, 12, 0, false); c.st.pil = p:GetID()
    c.st.wave, c.st.mobs = 0, {}
  end,
  tick = function(c)
    local st = c.st
    local pil = npc_by_id(st.pil)
    if not pil then return "fail", "Brother Eshal has fallen. Speak to Hospitaller Maren to try again." end
    local hp = pil:GetHP()
    if hp > 2500 then pcall(function() pil:SetHP(hp - 150) end) end     -- weeping wounds: needs healing
    if st.wave < 4 and (st.tick % 13 == 1) then
      st.wave = st.wave + 1
      tell(c.owner, "Wave " .. st.wave .. " of 4: drowned wraiths rise toward Brother Eshal!")
      for _, off in ipairs({ -15, 15 }) do
        local n = spawn(c, 2000987, 40, off, true)
        if n then n:AddToHateList(pil, 2000); st.mobs[#st.mobs + 1] = n:GetID() end
      end
    elseif st.wave >= 4 then
      for _, id in ipairs(st.mobs) do if alive(id) then return end end
      return "win"
    end
  end,
}

-- 1 Warrior / 5 Shadow Knight: pull a boss off an escort (taunt)
local function taunt_event(intro, escort, boss, add, bossname)
  return {
    intro = intro,
    start = function(c)
      local es = spawn(c, escort, 18, 0, false); c.st.escort = es:GetID()
      local b = spawn(c, boss, 46, 0, false); c.st.boss = b:GetID()
      b:AddToHateList(es, 5000); b:AddToHateList(c.owner, 1)
      es:AddToHateList(b, 1)
      if add then
        local a = spawn(c, add, 40, 20, false)
        if a then a:AddToHateList(es, 3000); a:AddToHateList(c.owner, 1) end
      end
      ward_on(c, b, "The " .. bossname .. " is locked on its prey and ignores you. (Taunt it so it turns on you.)")
    end,
    tick = function(c)
      local b = npc_by_id(c.st.boss)
      if not b then return "win" end
      if not alive(c.st.escort) then return "fail", "Your charge has fallen. Speak to the agent to try again." end
      if c.st.ward then
        local t = b:GetTarget()
        if t ~= nil and t.valid and t:GetID() == c.owner:GetID() then ward_off(c, b, "The " .. bossname .. " turns on you. It can be hurt now.")
        elseif ward_timeout(c) then ward_off(c, b, "The " .. bossname .. " loses its focus.") end
      end
    end,
  }
end
EV[1] = taunt_event("Captain Dunhal is pinned by a hardened captor and its handler. The captor ignores everyone but him until it is taunted off.", 2001001, 2001000, 2001004, "captor")
EV[5] = taunt_event("A bound soul is being devoured by a starved wraith. The wraith will not look away until it is taunted.", 2000990, 2000989, nil, "wraith")

-- 12 Wizard: sentinel immune to melee
EV[12] = {
  intro = "A mist sentinel has risen. Blades pass through it; only spells hurt it.",
  start = function(c) local b = spawn(c, 2000991, 42, 0, true); c.st.boss = b:GetID() end,
  tick = function(c) if not npc_by_id(c.st.boss) then return "win" end end,
}
-- 13 Magician: sentinel immune to magic
EV[13] = {
  intro = "A runebound sentinel turns every spell aside. Only blows hurt it. Send in your pets.",
  start = function(c) local b = spawn(c, 2000992, 42, 0, true); c.st.boss = b:GetID() end,
  tick = function(c) if not npc_by_id(c.st.boss) then return "win" end end,
}

-- 6 Druid
EV[6] = {
  intro = "A blighted treant thrashes through the grove. Its bark shrugs off blows until it is rooted to the ground.",
  start = function(c)
    local b = spawn(c, 2000993, 40, 0, true); c.st.boss = b:GetID()
    ward_on(c, b, "The blighted treant's bark is impenetrable. (Root it in place.)")
  end,
  tick = function(c)
    local b = npc_by_id(c.st.boss); if not b then return "win" end
    if c.st.ward then
      if b:IsRooted() then ward_off(c, b, "Roots seize the treant and its bark cracks open.")
      elseif ward_timeout(c) then ward_off(c, b, "The treant's bark softens by itself.") end
    end
  end,
}

-- 3 Paladin
EV[3] = {
  intro = "Lord Varric Dreth, a vampire dreadlord, has bound a thrall to guard him. He cannot be harmed until his foul focus is broken by a stun.",
  start = function(c)
    local b = spawn(c, 2001002, 42, 0, true); c.st.boss = b:GetID()
    spawn(c, 2001003, 34, 16, true)
    ward_on(c, b, "A shroud of dread surrounds the vampire lord. (Stun him to break it.)")
  end,
  tick = function(c)
    local b = npc_by_id(c.st.boss); if not b then return "win" end
    if c.st.ward then
      if b:IsStunned() then ward_off(c, b, "The vampire lord reels. His shroud is torn.")
      elseif ward_timeout(c) then ward_off(c, b, "The shroud thins and fades by itself.") end
    end
  end,
}

-- 4 Ranger
EV[4] = {
  intro = "A canopy prowler lurks somewhere near the clearing, pinned to its perch. Track it down. It turns aside any blow struck from close range; shoot it.",
  start = function(c)
    local spots = { { 75, 0 }, { -75, 0 }, { 0, 75 } }
    local s = spots[math.random(1, 3)]
    local b = spawn(c, 2000994, s[1], s[2], true); c.st.boss = b:GetID()
    pcall(function() b:SetInvul(true) end)
    c.st.ward = true
    tell(c.owner, "Something stirs in the canopy. (Use your Tracking skill to find it.)")
  end,
  tick = function(c)
    local b = npc_by_id(c.st.boss); if not b then return "win" end
    if c.st.tick < 50 then
      local close = dist(c.owner, b) < 30
      if close and not c.st.ward then
        c.st.ward = true; pcall(function() b:SetInvul(true) end)
        tell(c.owner, "The prowler shrugs off your blows. Back away and use your bow.")
      elseif (not close) and c.st.ward then
        c.st.ward = false; pcall(function() b:SetInvul(false) end)
      end
    elseif c.st.ward then
      c.st.ward = false; pcall(function() b:SetInvul(false) end)
    end
  end,
}

-- 11 Necromancer
EV[11] = {
  intro = "A chill revenant is held together by two bone shards. While they last, it mends. Break them (or burn them down with your pet and DoTs).",
  start = function(c)
    local b = spawn(c, 2000995, 42, 0, true); c.st.boss = b:GetID(); c.st.shards = {}
    for _, off in ipairs({ -16, 16 }) do
      local s = spawn(c, 2000996, 34, off, true); if s then c.st.shards[#c.st.shards + 1] = s:GetID() end
    end
  end,
  tick = function(c)
    local b = npc_by_id(c.st.boss); if not b then return "win" end
    local n = 0
    for _, id in ipairs(c.st.shards) do if alive(id) then n = n + 1 end end
    if n > 0 then pcall(function() b:HealDamage(900 * n) end) end
  end,
}

-- 15 Beastlord
EV[15] = {
  intro = "An alpha wolf and its hounds guard the cavern. The alpha ignores its attackers until a pet challenges it. Send in your warder.",
  start = function(c)
    local b = spawn(c, 2000997, 42, 0, true); c.st.boss = b:GetID()
    spawn(c, 2000998, 34, -16, true); spawn(c, 2000998, 34, 16, true)
    ward_on(c, b, "The alpha bares its fangs and ignores you. (Send your warder against it.)")
  end,
  tick = function(c)
    local b = npc_by_id(c.st.boss); if not b then return "win" end
    if c.st.ward then
      local pet = c.owner:GetPet()
      local engaged = false
      if pet ~= nil and pet.valid then
        local t = pet:GetTarget()
        engaged = (t ~= nil and t.valid and t:GetID() == b:GetID())
      end
      if engaged then ward_off(c, b, "Your warder fastens onto the alpha. Its guard is broken.")
      elseif ward_timeout(c) then ward_off(c, b, "The alpha's guard slips by itself.") end
    end
  end,
}

-- 16 Berserker
EV[16] = {
  intro = "Three waves of bloodsworn brutes and then their champion. Finish them all inside six minutes.",
  start = function(c) c.st.wave, c.st.mobs = 0, {} end,
  tick = function(c)
    local st = c.st
    if st.tick > 120 then return "fail", "Time is up; the pit empties. Speak to the gladiator to try again." end
    local any = false
    for _, id in ipairs(st.mobs) do if alive(id) then any = true end end
    if not any then
      if st.wave >= 3 then return "win" end
      st.wave = st.wave + 1
      st.mobs = {}
      local layout = { [1] = { 2000982, 2000982, 2000982 }, [2] = { 2000982, 2000982, 2000982, 2000982 }, [3] = { 2000983, 2000982, 2000982 } }
      tell(c.owner, "Wave " .. st.wave .. " of 3!")
      for i, id in ipairs(layout[st.wave]) do
        local n = spawn(c, id, 38, (i - 2) * 14, true)
        if n then st.mobs[#st.mobs + 1] = n:GetID() end
      end
    end
  end,
}

-- 7 Monk
EV[7] = {
  intro = "A gale marauder is rampaging. Every half minute it gathers a cyclone slam. Feign death as it lands and it is left dizzy; stand and it will hurt.",
  start = function(c) local b = spawn(c, 2000999, 40, 0, true); c.st.boss = b:GetID(); c.st.slam = nil end,
  tick = function(c)
    local st = c.st
    local b = npc_by_id(st.boss); if not b then return "win" end
    if st.slam == nil then
      if st.tick > 0 and st.tick % 10 == 0 then
        st.slam, st.feigned = st.tick, false
        tell(c.owner, "The marauder gathers the winds for a cyclone slam!  (Feign death now.)")
      end
    else
      if c.owner:GetFeigned() then st.feigned = true end
      if st.tick - st.slam >= 2 then
        st.slam = nil
        if st.feigned then
          pcall(function() b:Stun(6000) end)
          tell(c.owner, "The slam hits empty air and the marauder reels, dizzy.")
        else
          local hp = c.owner:GetHP()
          pcall(function() c.owner:SetHP(math.floor(hp * 0.75)) end)
          tell(c.owner, "The cyclone slam batters you.")
        end
      end
    end
  end,
}

M.EV = EV

-- ---------------------------------------------------------------- agent NPC (every class except Rogue)
local function finish(st, text)
  eq.stop_timer("er_tick")
  cleanup(st)
  st.active = false
  local o = get_owner(st)
  if o and text then tell(o, text) end
end

function M.agent_say(e)
  local p, z = e.other, zshort()
  local zi = ZIDX[z]; if not zi then return end
  local zdef = M.ZONES[zi]
  local m = e.message:lower()
  local ac = active_task_class(p)
  local st = S[z]
  if not ac then
    e.self:Say("I serve Lady Carolline of Thex in Northern Felwithe. Speak with her about her request if you wish to be tested.")
    return
  end
  local tid = M.TASK_BASE + ac
  if ac ~= zdef.cls then
    local mine = M.ZONES[CLSZONE[ac]]
    e.self:Say("The trial I keep is meant for a " .. M.CLASSNAME[zdef.cls] .. ". Your chosen trial is in " .. mine.name .. ", with " .. spaced(mine.agent) .. ".")
    return
  end
  if not p:IsTaskActivityActive(tid, zi - 1) then
    e.self:Say("You have already passed this trial. Return to Lady Carolline when the rest is done.")
    return
  end
  local EVD = EV[zdef.cls]
  if m:find("hail") then
    e.self:Say("So you are the " .. M.CLASSNAME[zdef.cls] .. ". " .. EVD.intro .. " Say [" .. eq.say_link("ready") .. "] when you want it to begin.")
  elseif m:find("reset") then
    if st and st.active and st.charid == p:CharacterID() then finish(st, "The trial has been reset. Say ready to begin again.") end
  elseif m:find("ready") then
    if st and st.active then
      if st.charid == p:CharacterID() then
        e.self:Say("Your trial is already underway. Say [" .. eq.say_link("reset") .. "] to clear it and start over.")
        return
      elseif os.time() - st.t0 < M.MAX_SECONDS then
        e.self:Say("Someone else is being tested right now. Wait a moment.")
        return
      end
      finish(st)
    end
    st = { active = true, charid = p:CharacterID(), ids = {}, tick = 0, t0 = os.time(),
           ax = e.self:GetX(), ay = e.self:GetY(), az = e.self:GetZ(), ah = e.self:GetHeading(), cls = zdef.cls }
    S[z] = st
    e.self:Say("Then begin.")
    local c = { st = st, owner = p, agent = e.self }
    local ok, err = pcall(EVD.start, c)
    if not ok then
      eq.debug("epic_request start error in " .. z .. ": " .. tostring(err))
      finish(st, "Something went wrong with the trial. Try again.")
      return
    end
    eq.set_timer("er_tick", 3000)
  end
end

function M.agent_timer(e)
  if e.timer ~= "er_tick" then return end
  local z = zshort()
  local st = S[z]
  if not st or not st.active then eq.stop_timer("er_tick"); return end
  local owner = get_owner(st)
  if not owner then finish(st); return end
  if owner:GetHP() <= 0 then finish(st, "You have fallen. The trial is over."); return end
  if os.time() - st.t0 > M.MAX_SECONDS then finish(st, "The trial has run too long and ends. Speak to the agent to try again."); return end
  st.tick = st.tick + 1
  local c = { st = st, owner = owner, agent = e.self }
  local ok, r, txt = pcall(EV[st.cls].tick, c)
  if not ok then
    eq.debug("epic_request tick error in " .. z .. ": " .. tostring(r))
    return
  end
  if r == "win" then
    local tid = M.TASK_BASE + st.cls
    finish(st)
    owner:UpdateTaskActivity(tid, ZIDX[z] - 1, 1)
    e.self:Say("Well done, " .. owner:GetCleanName() .. ". The trial is yours. Lady Carolline will hear of it.")
  elseif r == "fail" then
    finish(st, txt or "The trial has failed.")
  end
end

-- ---------------------------------------------------------------- Rogue event, Plane of Mischief
-- phases: 0 idle, 1 dining room, 2 sense traps, 3 disarm, 4 pick lock, 5 candy found, 6 evidence done,
-- 7 theater hoard, 8 jester fight
local SK_DISARM, SK_PICK, SK_SENSE = 17, 35, 62
local NPC_ONASIE, NPC_JESTER, NPC_TOY, NPC_CANDY, NPC_TRAPPED, NPC_LOCKED, NPC_HOARD, NPC_GUEST =
      2000952, 2000953, 2000954, 2000955, 2000956, 2000957, 2000958, 2000959

local function rg() return S.mischiefplane end

local function rogue_reset(st)
  eq.stop_timer("er_tick")
  cleanup(st)
  st.active, st.phase = false, 0
end

function M.rogue_drenick_say(e)
  local p, m = e.other, e.message:lower()
  local tid = M.TASK_BASE + 9
  local ZI = ZIDX["mischiefplane"]
  local st = S.mischiefplane
  if not st then st = { active = false, phase = 0, ids = {} }; S.mischiefplane = st end
  local ac = active_task_class(p)
  if ac ~= 9 then
    if ac then
      local mine = M.ZONES[CLSZONE[ac]]
      e.self:Say("My little game is for rogues. Your chosen trial waits in " .. mine.name .. ", with " .. spaced(mine.agent) .. ".")
    else
      e.self:Say("Mind the toys, friend. Not everything here is as amusing as it looks.")
    end
    return
  end
  if not p:IsTaskActive(tid) then e.self:Say("Lady Carolline of Thex has a request for those who would earn it. I only play with rogues she sends."); return end
  if not p:IsTaskActivityActive(tid, ZI - 1) then e.self:Say("You have already played my game. Return to Lady Carolline."); return end
  if st.active and st.charid ~= p:CharacterID() then
    if os.time() - st.t0 < M.MAX_SECONDS * 2 then e.self:Say("I am busy with another guest. Wait your turn."); return end
    rogue_reset(st)
  end
  if st.active and m:find("reset") then rogue_reset(st); e.self:Say("Very well, from the top."); return end
  local ph = st.active and st.phase or 0
  if ph == 0 then
    if m:find("follow") then
      st.active, st.charid, st.phase, st.t0, st.ids, st.tick, st.sensed = true, p:CharacterID(), 1, os.time(), {}, 0, 0
      st.ax, st.ay, st.az, st.ah = e.self:GetX(), e.self:GetY(), e.self:GetZ(), e.self:GetHeading()
      e.self:Say("Quietly now. Mayor Onasie is hosting a supper and the guests are not what they seem.")
      local c = { st = st, owner = p }
      spawn(c, NPC_ONASIE, 45, 0, false)
      spawn(c, NPC_GUEST, 40, -12, false); spawn(c, NPC_GUEST, 40, 12, false); spawn(c, NPC_GUEST, 52, 0, false)
      tell(p, "A dining room of toy guests appears. Speak to Mayor Onasie, and tell him you are ready.")
    else
      e.self:Say("Psst. The Mayor's table has something that belongs to Lady Carolline's friends. Will you [" .. eq.say_link("follow") .. "] me?")
    end
  elseif ph >= 1 and ph <= 5 then
    e.self:Say("Go on, the Mayor is waiting at the table. (Say reset if you want to start over.)")
  elseif ph == 6 then
    st.phase = 7
    e.self:Say("Splendid! Now to the theater. Fizzlethorpe's hoard should be on the stage. Search it and see what it brings out. Bring a friend if you like.")
    spawn({ st = st, owner = p }, NPC_HOARD, 120, 0, false)
  elseif ph == 7 then
    e.self:Say("The hoard is on the stage ahead. Open it (hail it).")
  else
    e.self:Say("Mind yourself, the Jester is not amused!")
  end
end

local function rogue_chance(p, skill)
  local v = p:GetSkill(skill)
  return math.random(1, 100) <= math.min(90, 20 + math.floor(v / 3))
end

-- one attempt at a rogue skill near the toys
function M.rogue_try(p, skill)
  local st = rg()
  if not (st and st.active and st.charid == p:CharacterID()) then return end
  local ph = st.phase
  if ph < 2 or ph > 4 then return end
  local dx, dy = p:GetX() - (st.ax + 80), p:GetY() - st.ay
  if math.sqrt(dx * dx + dy * dy) > 45 then
    if skill == SK_SENSE or skill == SK_DISARM or skill == SK_PICK then tell(p, "You are too far from the broken toy to work on it.") end
    return
  end
  local c = { st = st, owner = p }
  if ph == 2 and skill == SK_SENSE then
    if rogue_chance(p, skill) then
      st.sensed = (st.sensed or 0) + 1
      if st.sensed >= 2 then
        st.phase = 3
        tell(p, "You sense it: a Trapped Toy Chest is hidden beside the broken toy!")
        spawn(c, NPC_TRAPPED, 82, -6, false)
      else tell(p, "You sense something odd about the toy. Keep looking.") end
    else tell(p, "You find nothing yet.") end
  elseif ph == 3 and skill == SK_DISARM then
    if rogue_chance(p, skill) then
      st.phase = 4
      tell(p, "You disarm the trap. A smaller Locked Toy Chest is revealed inside.")
      spawn(c, NPC_LOCKED, 82, 6, false)
    else tell(p, "The trap clicks threateningly. Try again.") end
  elseif ph == 4 and skill == SK_PICK then
    if rogue_chance(p, skill) then
      st.phase = 5
      tell(p, "The lock springs open. The broken toy slides aside and you take the Delicious Candy.")
      for _, id in ipairs(st.ids) do
        local n = npc_by_id(id)
        if n then
          local nm = n:GetCleanName()
          if nm:find("broken toy") or nm:find("Delicious") then n:Depop() end
        end
      end
      tell(p, "Return to Mayor Onasie and say you are done.")
    else tell(p, "The lock resists you. Try again.") end
  end
end

-- mischiefplane/player.lua hook: e.self = client
function M.rogue_skill(e)
  M.rogue_try(e.self, e.skill_id)
end

function M.rogue_onasie_say(e)
  local p, m = e.other, e.message:lower()
  local st = rg()
  if not (st and st.active and st.charid == p:CharacterID()) then
    e.self:Say("Do take a seat, if you can find one. We are rather full.")
    return
  end
  local ph = st.phase
  local c = { st = st, owner = p }
  if m:find("sense") and ph == 2 then M.rogue_try(p, SK_SENSE); return end
  if m:find("disarm") and ph == 3 then M.rogue_try(p, SK_DISARM); return end
  if m:find("pick") and ph == 4 then M.rogue_try(p, SK_PICK); return end
  if ph == 1 then
    if m:find("ready") then
      st.phase = 2
      e.self:Say("Ahem. Someone has hidden my Delicious Candy behind that broken toy. A rogue could find it, if the toy would let her near. Look for traps, disarm what you find, and mind the lock.")
      spawn(c, NPC_TOY, 80, 0, false)
      spawn(c, NPC_CANDY, 84, 0, false)
      tell(p, "Use Sense Traps near the broken toy, then Disarm Traps, then Pick Lock. (If your skill buttons do not register, say sense, disarm or pick to the Mayor.)")
    else
      e.self:Say("Welcome, welcome, to the Mayor's supper. Say [" .. eq.say_link("ready") .. "] when you are ready for my little problem.")
    end
  elseif ph >= 2 and ph <= 4 then
    e.self:Say("The candy, the candy! It is behind that broken toy.")
  elseif ph == 5 then
    if m:find("quite sure") then
      st.phase = 6
      e.self:Say("Then we are done here. Good evening!")
      cleanup(st)
      tell(p, "The dining room dissolves. Speak to Drenick Nyrae.")
    elseif m:find("done") then
      e.self:Say("Done? But you are missing two pieces of evidence! Are you [" .. eq.say_link("quite sure") .. "]?")
    else
      e.self:Say("Have you got my candy? Tell me when you are [" .. eq.say_link("done") .. "].")
    end
  end
end

-- hoard: hail it to open it. The hoard stays and drives the fight timer (its script gets the timer events).
function M.rogue_hoard_say(e)
  local p = e.other
  local st = rg()
  if not (st and st.active and st.charid == p:CharacterID() and st.phase == 7) then return end
  st.phase = 8
  e.self:Say("The hoard bursts open!")
  local j = eq.spawn2(NPC_JESTER, 0, 0, e.self:GetX() + 15, e.self:GetY(), e.self:GetZ() + 2, e.self:GetHeading())
  if j ~= nil and j.valid then
    st.ids[#st.ids + 1] = j:GetID(); st.jester = j:GetID(); st.stuns = {}
    j:AddToHateList(p, 1)
    st.tick = 0
    eq.set_timer("er_tick", 3000)
  else
    st.phase = 7
    e.self:Say("...but nothing comes out. (Try again, or say reset to Drenick.)")
  end
end

function M.rogue_timer(e)
  if e.timer ~= "er_tick" then return end
  local st = rg()
  if not st or not st.active or st.phase ~= 8 then eq.stop_timer("er_tick"); return end
  local owner = get_owner(st)
  if not owner or owner:GetHP() <= 0 or os.time() - st.t0 > M.MAX_SECONDS * 2 then
    if owner then tell(owner, "The show is over for now. Speak to Drenick Nyrae to start again.") end
    rogue_reset(st); return
  end
  st.tick = st.tick + 1
  local j = npc_by_id(st.jester)
  if not j then
    eq.stop_timer("er_tick")
    local tid = M.TASK_BASE + 9
    cleanup(st); st.active, st.phase = false, 0
    owner:UpdateTaskActivity(tid, ZIDX["mischiefplane"] - 1, 1)
    tell(owner, "The Jester falls with a squeak. Applause rings out and the stage lights fade. Your trial in the Plane of Mischief is complete.")
    pcall(function() owner:MovePC(126, st.ax, st.ay, st.az, st.ah) end)
    return
  end
  local r = j:GetHPRatio()
  for _, th in ipairs({ 75, 50, 25 }) do
    if r <= th and not st.stuns[th] then
      st.stuns[th] = true
      tell(owner, "Bristlebane's Jovial Jester cackles: \"Knock knock!\"  He doubles over laughing, wide open.")
      pcall(function() j:Stun(6000) end)
    end
  end
end

return M
