-- legacy_sod_offers.lua -- EQS custom legacy SoD offers preserved alongside the
-- native Oceangreen/FoS/Rathe Lua dispatchers.
--
-- Why: the native upstream scripts for five FoS/Rathe givers replaced the old
-- .pl wrappers (plugin::SodTaskGiver / plugin::SodMissionGiver). The native
-- dispatch owns those NPCs now, but EQS custom content still has enabled legacy
-- tasks that those wrappers offered: the FoS/Rathe raids 303062/303063 and the
-- missions 304114/304119-304123 (plus the legacy group chains). This helper
-- reproduces the legacy "ready"/"request"/"request hard" behaviour in Lua so
-- both task families stay reachable at the affected NPCs.
--
-- Native tasks and admission are untouched; this only assigns legacy tasks /
-- creates the legacy expeditions the old Perl plugin created.
local M = {}

-- Legacy task offers per NPC (task id, prerequisite task ids), copied from the
-- former NMS_sod_utils.pl SOD_OFFERS entries.
local OFFERS = {
  [452147] = { -- Jaled`Dar
    { 303020, {} }, { 303021, { 303020 } }, { 303022, { 303021 } },
    { 303023, { 303022 } }, { 303024, { 303023 } },
    { 303062, {} }, { 304119, {} }, { 304121, {} }, { 304122, {} },
  },
  [452079] = { -- Trakanon
    { 304120, {} }, { 304123, {} },
  },
  [476110] = { -- Ylatra the Vassal
    { 303034, { 303033 } }, { 303035, { 303034 } }, { 303036, { 303035 } },
    { 303063, {} }, { 304114, {} },
  },
  [476115] = { -- Nedsin Tabbels
    { 303031, { 303030 } }, { 303032, { 303031 } }, { 303033, { 303032 } },
  },
  [476122] = { -- Sterik Gristmaker
    { 303030, {} },
  },
}

-- Old SOD_RAIDS entries used by the affected givers.
local RAIDS = {
  [303062] = { name = "A Council Divided", zone = "oldkaesoraa", version = 51,
    zonein = { 33.67, -20.86, 3.37 },
    compass = { "oldfieldofbone", 852, -1841, -0.25 } },
  [303063] = { name = "Eriak's Downfall", zone = "rathechamber", version = 51,
    zonein = { -19, -10, -22 },
    compass = { "korascian", -142, 1013, -44.25 } },
}

-- Old SOD_MISSIONS entries used by the affected givers.
local MISSIONS = {
  [304114] = { name = "Murdunk's Last March", zone = "korascian", version = 61,
    zonein = { 25, -1, 6 } },
  [304119] = { name = "Audience with the Warmaster", zone = "oldkurn", version = 61,
    zonein = { -225, -23, 235 } },
  [304120] = { name = "The Brood of an Emperor", zone = "oldkaesorab", version = 61,
    zonein = { 18, -34, 6 } },
  [304121] = { name = "The Price of Knowledge", zone = "oldkaesoraa", version = 61,
    zonein = { 283, -2031, -154 } },
  [304122] = { name = "Defeat the Dragonbane Phalanx", zone = "oldkurn", version = 62,
    zonein = { -243, -139, 47 } },
  [304123] = { name = "An Impenetrable Shield", zone = "oldkaesorab", version = 62,
    zonein = { 18, -34, 6 } },
}

local function word(e)
  return ((e.message or ""):lower():gsub("^%s+", ""):gsub("%s+$", ""))
end

local function has_expedition(c)
  local dz = c:GetExpedition()
  return dz.valid and dz or nil
end

local function raid_enter(c)
  local dz = has_expedition(c)
  if not dz then return false end
  local name = dz:GetName()
  for _, raid in pairs(RAIDS) do
    if name == raid.name or name == raid.name .. " (Hard)" then
      local p = raid.zonein
      c:MovePCInstance(dz:GetZoneID(), dz:GetInstanceID(), p[1], p[2], p[3], 0)
      return true
    end
  end
  return false
end

local function mission_enter(c, npc_id)
  local dz = has_expedition(c)
  if not dz then return false end
  local name = dz:GetName()
  local offers = OFFERS[npc_id] or {}
  for _, offer in ipairs(offers) do
    local m = MISSIONS[offer[1]]
    if m and m.name == name then
      local p = m.zonein
      c:MovePCInstance(dz:GetZoneID(), dz:GetInstanceID(), p[1], p[2], p[3], 0)
      return true
    end
  end
  return false
end

local function raid_request(c, npc_id, task_id, hard)
  local raid = RAIDS[task_id]
  if not raid then return false end
  local name = raid.name .. (hard and " (Hard)" or "")
  local current = has_expedition(c)
  if current then
    if current:GetName() == name then
      c:Message(15, "Your expedition stands ready. Say 'ready' to enter.")
    else
      c:Message(13, "You already hold a claim on another expedition.")
    end
    return true
  end
  local dz = c:CreateExpedition(raid.zone, raid.version, 8 * 60 * 60, name, 1, 54)
  if dz.valid then
    local cp = raid.compass
    dz:SetCompass(cp[1], cp[2], cp[3], cp[4])
    dz:SetSafeReturn(cp[1], cp[2], cp[3], cp[4], 0)
    dz:AddReplayLockout(72 * 60 * 60)
    c:AssignTask(task_id, npc_id)
    c:Message(15, name .. " is prepared. Say 'ready' to enter.")
  else
    c:Message(13, "You are not yet able to claim that expedition.")
  end
  return true
end

local function mission_request(c, task_id)
  local m = MISSIONS[task_id]
  if not m then return false end
  local current = has_expedition(c)
  if current then
    if current:GetName() == m.name then
      c:Message(15, "Your expedition stands ready. Say 'ready' to enter.")
    else
      c:Message(13, "You already hold a claim on another expedition.")
    end
    return true
  end
  local dz = c:CreateExpedition(m.zone, m.version, 6 * 60 * 60, m.name, 1, 6)
  if dz.valid then
    dz:AddReplayLockout(6 * 60 * 60)
    c:AssignTask(task_id, 0)
    c:Message(15, m.name .. " is prepared. Say 'ready' to enter.")
  else
    c:Message(13, "You are not yet able to claim that expedition.")
  end
  return true
end

local function prereq_met(c, pres)
  for _, pre in ipairs(pres) do
    if not c:IsTaskCompleted(pre) then return false end
  end
  return true
end

local function legacy_ready(e, npc_id)
  local c = e.other
  if raid_enter(c) or mission_enter(c, npc_id) then return end
  for _, offer in ipairs(OFFERS[npc_id] or {}) do
    local tid, pres = offer[1], offer[2]
    if not (RAIDS[tid] or MISSIONS[tid]) and not c:IsTaskCompleted(tid)
      and not c:IsTaskActive(tid) and prereq_met(c, pres) then
      c:AssignTask(tid, npc_id)
      return
    end
  end
  c:Message(13, "There is no work for you yet.")
end

local function legacy_request(e, npc_id)
  local c = e.other
  local hard = word(e):find("request hard", 1, true) ~= nil
  for _, offer in ipairs(OFFERS[npc_id] or {}) do
    local tid, pres = offer[1], offer[2]
    if (RAIDS[tid] or MISSIONS[tid]) and not c:IsTaskCompleted(tid) and not c:IsTaskActive(tid)
      and prereq_met(c, pres) then
      if MISSIONS[tid] then mission_request(c, tid) else raid_request(c, npc_id, tid, hard) end
      return
    end
  end
  c:Message(13, "There is no raid for you to claim here yet.")
end

local function legacy_hail_note(e, npc_id)
  local has_legacy = false
  for _, offer in ipairs(OFFERS[npc_id] or {}) do
    if RAIDS[offer[1]] or MISSIONS[offer[1]] then has_legacy = true; break end
  end
  if has_legacy then
    e.other:Message(15, "Older duties still stand: say 'request' to claim a legacy expedition, or 'ready' for legacy work.")
  end
end

-- Called from event_say after the native dispatcher. Handles only the legacy
-- keywords (ready / request / request hard / hail note); native words are left
-- alone.
function M.say(e, npc_id)
  if not e or not e.other or not e.other.valid then return end
  if not OFFERS[npc_id] then return end
  local w = word(e)
  if w:find("request", 1, true) then
    legacy_request(e, npc_id)
  elseif w:find("ready", 1, true) then
    legacy_ready(e, npc_id)
  elseif w:find("hail", 1, true) then
    legacy_hail_note(e, npc_id)
  end
end

return M
