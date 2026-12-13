local admission = require("rof_tier_one_raid_admission")
local raids = require("rof_tier_one_raid_data")
local runtime = require("rof2_dodh_raid_runtime")
local read_one = require("rof2_dodh_scene_receipts").read_one

local M = {}
local victory_lockout = "Victory"
local state

local function write(sql, params)
    local db, stmt
    local ok, affected = pcall(function()
        db = Database(Database.Default)
        stmt = db:prepare(sql)
        stmt:execute(params)
        return tonumber(stmt:rows_affected())
    end)
    if stmt then stmt:close() end
    if db then db:close() end
    return ok and affected or nil
end

local function placed(dz, spec, client)
    local owned = runtime.scope(client, spec)
    return owned and owned:GetUUID() == dz:GetUUID() and admission.can_attend(client, spec)
end

local function victory(dz, spec)
    local row = read_one([[
        SELECT MIN(won_at),MAX(cache_opened) FROM rof_tier_one_raid_victories
        WHERE dz_uuid=? AND template_id=? AND instance_id=?
        HAVING COUNT(*)>0
    ]], {dz:GetUUID(), spec.template, dz:GetInstanceID()})
    if row then return tonumber(row[1]), tonumber(row[2]) ~= 0 end
    return nil, row == nil
end

local function eligible(client, spec, dz)
    local query = [[SELECT 1 FROM rof_tier_one_raid_victories WHERE character_id=? AND template_id=?]]
    local params = {client:CharacterID(), spec.template}
    if dz then
        query = query .. " AND dz_uuid=? AND instance_id=?"
        params[3], params[4] = dz:GetUUID(), dz:GetInstanceID()
    end
    return read_one(query .. " LIMIT 1", params)
end

function M.reconcile(client, spec)
    if not eligible(client, spec) then return end
    client:ClaimRofTierOneRaidVictory(spec.template)
    if not client:HasCompletedAchievement(spec.conqueror) then
        client:SetAchievementProgress(spec.conqueror, 1, spec.conqueror, 1)
    end
end

local function return_public(client, spec)
    local pos = spec.return_point
    client:MovePCInstance(spec.zone, 0, pos[1], pos[2], pos[3], pos[4])
end

local function restore_lockout(dz, won_at)
    local remaining = won_at + raids.lockout_seconds - os.time()
    if remaining <= 0 then return false end
    if not dz:HasLockout(victory_lockout) then dz:AddLockout(victory_lockout, remaining) end
    if not dz:HasReplayLockout() then dz:AddReplayLockout(remaining) end
    return true
end

local function guide_actor(npc, spec)
    return runtime.in_scope(spec) and runtime.actor(npc, {npc=spec.guide, spawn=spec.guide+200})
end

local function despawn_pull(run)
    for id, npc_type in pairs(run.living) do
        local npc = runtime.owned(run.mark, id, npc_type)
        if npc then npc:Depop(false) end
    end
end

local function start_wave(run, target)
    run.wave = run.wave + 1
    local spec, wave = run.spec, run.wave
    local is_boss = wave > #spec.waves
    local count = is_boss and 1 or spec.waves[wave]
    local npc_type = is_boss and spec.boss or spec.guard
    run.guide:Say(spec.orders[wave] or "The commander is here. Hold your ground.")
    for n = 1, count do
        local offset = spec.pads[n]
        local npc = runtime.spawn_owned(npc_type, offset, run.mark)
        if not npc then return false end
        run.living[npc:GetID()] = npc_type
        if target then npc:AddToHateList(target, 1) end
    end
    return true
end

local function spawn_cache(run, won_at, opened)
    if not restore_lockout(run.dz, won_at) or opened then return end
    local spec = run.spec
    for npc in eq.get_entity_list():GetNPCList().entries do
        if npc.valid and npc:GetNPCTypeID() == spec.cache then return end
    end
    runtime.spawn_owned(spec.cache, spec.cache_pad, run.dz:GetUUID())
end

function M.arrival(e, key)
    local spec, client = raids[key], e.self
    local dz = runtime.scope(client, spec)
    if not dz or not admission.can_attend(client, spec) then
        return_public(client, spec)
        return
    end
    M.reconcile(client, spec)
    local won_at, opened = victory(dz, spec)
    if won_at then spawn_cache({dz=dz,spec=spec}, won_at, opened) end
end

local function capture(run)
    local members = {}
    for client in eq.get_entity_list():GetClientList().entries do
        if placed(run.dz, run.spec, client) then members[#members+1] = client:CharacterID() end
    end
    if #members == 0 or #members > 54 then return end
    table.sort(members)
    return members
end

local function persist_victory(run)
    local dz, spec, members = run.dz, run.spec, run.members
    local marks, args = {}, {dz:GetUUID(), spec.template, dz:GetInstanceID(), dz:GetID(), dz:GetUUID(),
        dz:GetInstanceID(), spec.zone, spec.version, spec.name}
    for _, id in ipairs(members) do
        marks[#marks+1], args[#args+1] = "?", id
    end
    local placeholders = table.concat(marks, ",")
    args[#args+1] = dz:GetID()
    for _, id in ipairs(members) do args[#args+1] = id end
    args[#args+1], args[#args+2], args[#args+3] = #members, dz:GetUUID(), spec.template
    write([[
        INSERT INTO rof_tier_one_raid_victories (dz_uuid,template_id,instance_id,character_id,won_at)
        SELECT ?,?,?,m.character_id,UNIX_TIMESTAMP()
        FROM dynamic_zones z
        JOIN dynamic_zone_members m ON m.dynamic_zone_id=z.id
        JOIN instance_list i ON i.id=z.instance_id
        WHERE z.id=? AND z.uuid=? AND z.instance_id=? AND i.zone=? AND i.version=? AND z.name=?
          AND (i.never_expires=1 OR i.expire_at>UNIX_TIMESTAMP())
          AND m.character_id IN (]] .. placeholders .. [[)
          AND (SELECT COUNT(*) FROM dynamic_zone_members WHERE dynamic_zone_id=? AND character_id IN (]]
            .. placeholders .. [[))=?
          AND NOT EXISTS (SELECT 1 FROM rof_tier_one_raid_victories WHERE dz_uuid=? AND template_id=?)
    ]], args)

    local verify_args = {dz:GetUUID(),spec.template,dz:GetInstanceID()}
    for _, id in ipairs(members) do verify_args[#verify_args+1] = id end
    local saved = read_one([[
        SELECT COUNT(*),MIN(won_at) FROM rof_tier_one_raid_victories
        WHERE dz_uuid=? AND template_id=? AND instance_id=? AND character_id IN (]] .. placeholders .. ")",
        verify_args)
    if not saved or tonumber(saved[1]) ~= #members then return end
    local won_at = tonumber(saved[2])
    if not won_at then return end
    state = nil
    eq.stop_timer("tier_one_pull", run.guide)
    restore_lockout(dz, won_at)
    for client in eq.get_entity_list():GetClientList().entries do
        if placed(dz, spec, client) and eligible(client, spec, dz) then M.reconcile(client, spec) end
    end
    spawn_cache(run, won_at, false)
end

function M.say(e, key)
    local spec, guide, client = raids[key], e.self, e.other
    if not guide_actor(guide, spec) then return end
    local dz = runtime.scope(client, spec)
    if not dz or not admission.can_attend(client, spec) then return end
    local words = (e.message or ""):lower()
    if words == "leave" then return_public(client, spec); return end
    local won_at, opened = victory(dz, spec)
    if won_at then
        M.reconcile(client, spec)
        spawn_cache({dz=dz,spec=spec}, won_at, opened)
        guide:Say("The raid has prevailed. Say " .. eq.say_link("leave") .. " to return.")
    elseif not opened and words == "begin the assault" and not state and dz:GetLeaderName() == client:GetName() then
        local run = {dz=dz,spec=spec,guide=guide,wave=0,living={},mark=dz:GetUUID() .. ":" .. os.time(), idle_since=0}
        state = run
        dz:SetLocked(true)
        if start_wave(run, client) then
            eq.set_timer("tier_one_pull", 5000, guide)
        else
            despawn_pull(run)
            dz:SetLocked(false)
            state = nil
        end
    elseif not state then
        guide:Say("Your expedition leader can " .. eq.say_link("begin the assault") .. ". Say "
            .. eq.say_link("leave") .. " to return.")
    end
end

function M.timer(e)
    local run = state
    if e.timer ~= "tier_one_pull" or not run or not guide_actor(e.self, run.spec) or not runtime.in_instance(run.dz) then return end
    if run.members then persist_victory(run); return end
    for id, npc_type in pairs(run.living) do
        local npc = runtime.owned(run.mark, id, npc_type)
        if npc and npc:IsEngaged() then run.idle_since = 0; return end
    end
    local now = os.time()
    if run.idle_since == 0 then run.idle_since = now end
    if now - run.idle_since >= 30 then
        despawn_pull(run)
        run.dz:SetLocked(false)
        eq.stop_timer("tier_one_pull", run.guide)
        state = nil
    end
end

function M.death(e, key)
    local run = state
    if not run or run.spec ~= raids[key] or run.members or not runtime.in_instance(run.dz) then return end
    local id, npc_type = e.killed_entity_id, e.self:GetNPCTypeID()
    if run.living[id] ~= npc_type or e.self:GetEntityVariable("dodh_raid:occurrence") ~= run.mark then return end
    local killer = runtime.owner(e.other)
    if not placed(run.dz, run.spec, killer) then return end
    run.living[id] = nil
    if next(run.living) then return end
    if npc_type == run.spec.boss then
        run.members = capture(run)
        if run.members then persist_victory(run) end
    elseif not start_wave(run, killer) then
        despawn_pull(run)
        run.dz:SetLocked(false)
        eq.stop_timer("tier_one_pull", run.guide)
        state = nil
    end
end

return M
