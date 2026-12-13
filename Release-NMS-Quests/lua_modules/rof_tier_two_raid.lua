local raids = require("rof_tier_two_raid_data")
local admission = require("rof_tier_two_raid_admission")
local runtime = require("rof2_dodh_raid_runtime")
local read_one = require("rof2_dodh_scene_receipts").read_one

local M = {}
local run
local serial = 0
local timer_name = "tier_two_assault"

local function receipt(dz, spec, event_id)
    local cache_fields = spec.tier == 3 and "cache_opened,shawl_cache_opened" or "cache_opened"
    return read_one(([[SELECT won_at,%s FROM %s_events
        WHERE dz_uuid=? AND template_id=? AND event_id=? AND instance_id=?]])
        :format(cache_fields, raids.storage(spec)), {dz:GetUUID(), spec.template, event_id, dz:GetInstanceID()})
end

local function matches(dz, spec, client)
    local actual = runtime.scope(client, spec)
    return actual and actual:GetUUID() == dz:GetUUID() and admission.can_attend(client, spec)
end

function M.reconcile(client, spec)
    if spec.sod_void_g then return end
    for _, event in ipairs(spec.events) do
        if read_one(([[SELECT 1 FROM %s_victories WHERE character_id=? AND template_id=? AND event_id=? LIMIT 1]])
            :format(raids.storage(spec)), {client:CharacterID(), spec.template, event.id}) then
            if spec.corrupted_tov then
                if event.currency then client:ClaimCorruptedTovRaidVictory(event.id) end
            elseif spec.tier == 3 then
                client:ClaimRofTierThreeRaidVictory(event.id)
            else
                client:ClaimRofTierTwoRaidVictory(event.id)
            end
            if event.achievement then
                client:SetAchievementProgress(event.achievement, 1, event.component, 1, false)
            end
            if spec.tier ~= 3 and not spec.corrupted_tov then
                local aggregate = spec.tier_two_prior and 2000040 or 2000030
                local component_type = spec == raids.velishan and 2 or 1
                client:SetAchievementProgress(aggregate, component_type, event.component, 1, false)
            end
        end
    end
end

local function spawn_unopened_cache(dz, npc_type, pad, opened)
    if tonumber(opened) ~= 0 then return end
    for npc in eq.get_entity_list():GetNPCList().entries do
        if npc.valid and npc:GetNPCTypeID() == npc_type then return end
    end
    runtime.spawn_owned(npc_type, pad, dz:GetUUID())
end

local function restore_cache(dz, event, won)
    local seconds = tonumber(won[1]) + raids.lockout_seconds - os.time()
    if seconds <= 0 then return end
    if not dz:HasLockout(event.lockout) then dz:AddLockout(event.lockout, seconds) end
    if not dz:HasReplayLockout() then dz:AddReplayLockout(seconds) end
    spawn_unopened_cache(dz, event.cache, event.cache_pad, won[2])
    if event.shawl_cache then
        spawn_unopened_cache(dz, event.shawl_cache, event.shawl_pad, won[3])
    end
end

local function leave(client, spec)
    if spec.sod_void_g then
        local stage = client:GetSodVoidZone()
        if stage >= 459 and stage <= 465 then
            client:MovePCInstance(stage, 0, -79, -158, 33, 0)
        end
        return
    end
    local point = spec.return_point
    client:MovePCInstance(spec.contact_zone, 0, point[1], point[2], point[3], point[4])
end

function M.arrival(e, key)
    local spec, client = raids[key], e.self
    local dz = runtime.scope(client, spec)
    if not dz or not admission.can_attend(client, spec) then
        leave(client, spec)
        return
    end
    M.reconcile(client, spec)
    for _, event in ipairs(spec.events) do
        local won = receipt(dz, spec, event.id)
        if won then restore_cache(dz, event, won) end
    end
end

local function clear(pull)
    for id, npc_type in pairs(pull.living) do
        local npc = runtime.owned(pull.mark, id, npc_type)
        if npc then npc:Depop(false) end
    end
    eq.stop_timer(timer_name, pull.guide)
    run = nil
end

local function start_wave(pull, target)
    pull.wave = pull.wave + 1
    local event = pull.event
    local count = event.waves[pull.wave]
    local guard = pull.wave == 2 and event.guard_second or event.guard
    local npc_type = count and guard or event.boss
    pull.guide:Say(event.orders[pull.wave] or "The commander approaches.")
    for i = 1, count or 1 do
        local npc = runtime.spawn_owned(npc_type, event.pads[i], pull.mark)
        if not npc then return false end
        pull.living[npc:GetID()] = npc_type
        npc:AddToHateList(target, 1)
    end
    return true
end

local function save(pull)
    local dz, spec, event = pull.dz, pull.spec, pull.event
    local db, statement
    pcall(function()
        db = Database(Database.Default)
        statement = db:prepare("CALL record_" .. raids.storage(spec) .. "_event(?,?,?,?,?,?,?)")
        statement:execute({dz:GetID(), dz:GetUUID(), spec.template, event.id, dz:GetInstanceID(),
            #pull.members, table.concat(pull.members, ",")})
    end)
    if statement then statement:close() end
    if db then db:close() end

    local won = receipt(dz, spec, event.id)
    if not won then return end
    clear(pull)
    for client in eq.get_entity_list():GetClientList().entries do
        if matches(dz, spec, client) then M.reconcile(client, spec) end
    end
    restore_cache(dz, event, won)
    if spec.sod_void_g then dz:SetLocked(false) end
end

function M.say(e, key, index)
    local spec, guide, client = raids[key], e.self, e.other
    local event = spec.events[index]
    if not runtime.actor(guide, {npc=event.guide, spawn=event.guide+200}) then return end
    local dz = runtime.scope(client, spec)
    if not dz or not admission.can_attend(client, spec) then return end
    local words = (e.message or ""):lower()
    if words == "leave" then leave(client, spec); return end
    local won = receipt(dz, spec, event.id)
    if won then
        M.reconcile(client, spec)
        restore_cache(dz, event, won)
        if spec.sod_void_g and words == "continue" and spec.events[index+1] then
            local pad = spec.events[index+1].arrival
            client:MovePCInstance(spec.zone, dz:GetInstanceID(), pad[1],pad[2],pad[3],pad[4])
            return
        end
        if spec.sod_void_g and spec.events[index+1] then
            guide:Say("This position is secure. Say " .. eq.say_link("continue") .. " to reach the next position or "
                .. eq.say_link("leave") .. " to return to the Void.")
        elseif spec.corrupted_tov then
            guide:Say("This position is secure. Visit another expedition guide or say "
                .. eq.say_link("leave") .. " to return.")
        elseif spec.events[index + 1] then
            guide:Say("This position is secure. Speak with the next expedition guide when you are ready.")
        else
            guide:Say("The expedition is complete. Say " .. eq.say_link("leave") .. " to return.")
        end
        return
    end
    if won == nil then return end
    if event.previous and not receipt(dz, spec, event.previous) then
        guide:Say("Secure the preceding position before advancing.")
        return
    end
    if not run and words == "begin the assault" and dz:GetLeaderName() == client:GetName() then
        serial = serial + 1
        local pull = {dz=dz, spec=spec, event=event, guide=guide, living={}, wave=0,
            mark=dz:GetUUID() .. ":" .. event.id .. ":" .. serial, idle_since=0}
        run = pull
        if start_wave(pull, client) then
            dz:SetLocked(true)
            eq.set_timer(timer_name, 5000, guide)
        else
            clear(pull)
        end
    elseif not run then
        guide:Say("For " .. event.name .. ", your expedition leader can " .. eq.say_link("begin the assault") .. ". Say "
            .. eq.say_link("leave") .. " to return.")
    end
end

function M.timer(e)
    local pull = run
    if e.timer ~= timer_name or not pull or e.self:GetID() ~= pull.guide:GetID()
        or not runtime.in_instance(pull.dz) then return end
    if pull.members then save(pull); return end
    for id, npc_type in pairs(pull.living) do
        local npc = runtime.owned(pull.mark, id, npc_type)
        if npc and npc:IsEngaged() then pull.idle_since = 0; return end
    end
    local now = os.time()
    if pull.idle_since == 0 then pull.idle_since = now end
    if now - pull.idle_since >= 30 then
        clear(pull)
        if pull.spec.sod_void_g or not pull.event.previous then pull.dz:SetLocked(false) end
    end
end

function M.death(e, key, index)
    local pull = run
    local event = raids[key].events[index]
    if not pull or pull.event ~= event or pull.members or not runtime.in_instance(pull.dz) then return end
    local id, npc_type = e.killed_entity_id, e.self:GetNPCTypeID()
    if pull.living[id] ~= npc_type or e.self:GetEntityVariable("dodh_raid:occurrence") ~= pull.mark then return end
    local killer = runtime.owner(e.other)
    if not matches(pull.dz, pull.spec, killer) then return end
    pull.living[id] = nil
    if next(pull.living) then return end
    if npc_type == event.boss then
        local members = {}
        for client in eq.get_entity_list():GetClientList().entries do
            if matches(pull.dz, pull.spec, client) then members[#members + 1] = client:CharacterID() end
        end
        if #members < 1 or #members > 54 then clear(pull); return end
        table.sort(members)
        pull.members = members
        save(pull)
    elseif not start_wave(pull, killer) then
        clear(pull)
        if pull.spec.sod_void_g or not event.previous then pull.dz:SetLocked(false) end
    end
end

return M
