local raids = require("rof_tier_two_raid_data")
local route = require("rof2_por_progression")
local read_one = require("rof2_dodh_scene_receipts").read_one

local M = {}

-- These fragments are static. Every template or event selector is bound.
local function qualification(spec, event_id)
    if spec.tier == 3 and spec.chelsith_gate == event_id then
        return "rof_tier_three_raid_victories", "event_id"
    end
    if spec.tier_two_prior or spec.tier == 3 then
        return "rof_tier_two_raid_victories", "event_id"
    end
    return "rof_tier_one_raid_victories", "template_id"
end

function M.can_attend(client, spec)
    if spec.sod_void_g then return client:CanAttendSodVoidGRaid(spec.template) end
    for _, required in ipairs(spec.prior) do
        local tab, key = qualification(spec, required)
        if not read_one("SELECT 1 FROM " .. tab .. " WHERE character_id=? AND " .. key .. "=? LIMIT 1",
            {client:CharacterID(), required}) then return false end
    end
    return true
end

local function leader_gate(client, spec)
    if not spec.partisan then return true end
    if not client:HasCompletedAchievement(spec.partisan) then return false end
    return read_one([[
        SELECT 1 FROM completed_shared_tasks t
        JOIN completed_shared_task_members m ON m.shared_task_id=t.id
        WHERE m.character_id=? AND t.task_id=? AND t.completion_time IS NOT NULL
        LIMIT 1
    ]], {client:CharacterID(), spec.first_mission}) and true or false
end

local function assignment(client, spec)
    local dz = client:GetExpedition()
    if dz.valid and dz:GetName() == spec.name and dz:GetZoneID() == spec.zone
        and dz:GetZoneVersion() == spec.version and dz:GetInstanceID() > 0 then return dz end
end

local function complete_roster(raid, spec)
    local args, missing = {}, {}
    for _, required in ipairs(spec.prior) do
        local tab, key = qualification(spec, required)
        args[#args + 1] = required
        missing[#missing + 1] = "NOT EXISTS (SELECT 1 FROM " .. tab
            .. " v WHERE v.character_id=r.charid AND v." .. key .. "=?)"
    end
    args[#args + 1] = raid:GetID()
    local row = read_one("SELECT COUNT(*),SUM(" .. (#missing>0 and table.concat(missing, " OR ") or "0")
        .. ") FROM raid_members r WHERE r.raidid=? AND r.charid>0", args)
    return row and tonumber(row[1]) and tonumber(row[1]) >= 6 and tonumber(row[1]) <= 54
        and tonumber(row[2]) == 0
end

function M.request(client, spec)
    local raid = client:GetRaid()
    if not raid.valid or not raid:IsLeader(client) then
        client:Message(13, "Only your raid leader may request this expedition.")
    elseif not leader_gate(client, spec) or not M.can_attend(client, spec) then
        client:Message(13, "You have not earned the prerequisites to lead this expedition.")
    elseif client:GetExpedition().valid then
        client:Message(13, "You already belong to an expedition.")
    elseif not complete_roster(raid, spec) then
        client:Message(13, "Bring 6 to 54 raid members. Each member needs the required raid victories.")
    else
        local storage = raids.storage(spec)
        local locks = read_one(([[
            SELECT COUNT(*) FROM raid_members r
            JOIN %s_victories m ON m.character_id=r.charid AND m.template_id=?
            JOIN %s_events v ON v.dz_uuid=m.dz_uuid AND v.template_id=m.template_id
                AND v.event_id=m.event_id AND v.instance_id=m.instance_id
            WHERE r.raidid=? AND v.won_at + ? > UNIX_TIMESTAMP()
        ]]):format(storage, storage), {spec.template, raid:GetID(), raids.lockout_seconds})
        if locks and tonumber(locks[1]) == 0 then
            client:CreateExpeditionFromTemplate(spec.template)
        else
            client:Message(13, "The raid cannot request a new expedition while a victory lockout is active.")
        end
    end
end

function M.say(e, key)
    local spec, client = raids[key], e.other
    if not client.valid or not route.public(e.self, spec.contact_zone, spec.contact, spec.placement) then
        return false
    end
    local words = route.words(e)
    local dz = assignment(client, spec)
    -- Group and raid assignments can use the same spoken entry at this contact.
    local group_has_entry = dz and spec.group_entry and client:IsTaskActive(spec.group_entry)
    if dz and (words == "enter raid" or (words == spec.enter and not group_has_entry)) then
        if M.can_attend(client, spec) then
            client:MovePCDynamicZone(spec.zone, spec.version, false)
        else
            client:Message(13, "You need the required raid victories to enter.")
        end
        return true
    end
    if words == spec.request then
        M.request(client, spec)
        return true
    end
    local claim = spec.tier == 3 and "claim tier three raid winnings" or "claim tier two raid winnings"
    if words == claim then
        require("rof_tier_two_raid").reconcile(client, spec)
        return true
    end
    if words == "hail" or words:match("^hail,") then
        local choice = spec.request
        if dz then choice = group_has_entry and "enter raid" or spec.enter end
        client:Message(15, "For " .. spec.name .. ", ask about " .. eq.say_link(choice) .. ".")
    end
    return false
end

return M
