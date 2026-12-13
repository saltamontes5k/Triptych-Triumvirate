local raids = require("rof_tier_one_raid_data")
local route = require("rof2_por_progression")
local read_one = require("rof2_dodh_scene_receipts").read_one

local M = {}

local function completed_first_mission(client, task)
    return read_one([[
        SELECT 1 FROM completed_shared_tasks t
        JOIN completed_shared_task_members m ON m.shared_task_id=t.id
        WHERE m.character_id=? AND t.task_id=? AND t.completion_time IS NOT NULL
        LIMIT 1
    ]], {client:CharacterID(), task}) and true or false
end

function M.can_attend(client, spec)
    for _, key in ipairs(spec.prior or {}) do
        local row = read_one([[
            SELECT 1 FROM rof_tier_one_raid_victories
            WHERE character_id=? AND template_id=?
            LIMIT 1
        ]], {client:CharacterID(), raids[key].template})
        if not row then return false end
    end
    return true
end

function M.match(client, spec)
    local expedition = client:GetExpedition()
    if expedition.valid and expedition:GetName() == spec.name and expedition:GetZoneID() == spec.zone
        and expedition:GetZoneVersion() == spec.version and expedition:GetInstanceID() > 0 then
        return expedition
    end
end

function M.enter(client, spec)
    if not M.match(client, spec) then return false end
    if not M.can_attend(client, spec) then
        client:Message(13, "You need the Kael and Crystal Caverns raid victories to enter.")
        return true
    end
    client:MovePCDynamicZone(spec.zone, spec.version, false)
    return true
end

function M.request(client, spec)
    local raid = client:GetRaid()
    if not raid.valid or not raid:IsLeader(client) then
        client:Message(13, "Only your raid leader can request this expedition.")
    elseif not client:HasCompletedAchievement(spec.partisan) or not completed_first_mission(client, spec.first_mission)
        or not M.can_attend(client, spec) then
        client:Message(13, "You have not earned the prerequisites to lead this expedition.")
    elseif client:GetExpedition().valid then
        client:Message(13, "You are already assigned to an expedition.")
    else
        -- A saved win also covers the interval before native expedition lockouts finish saving.
        local cooldowns = read_one([[
            SELECT COUNT(*) FROM raid_members r
            JOIN rof_tier_one_raid_victories v ON v.character_id=r.charid AND v.template_id=?
            WHERE r.raidid=? AND v.won_at + ? > UNIX_TIMESTAMP()
        ]], {spec.template, raid:GetID(), raids.lockout_seconds})
        if not cooldowns or tonumber(cooldowns[1]) ~= 0 then
            client:Message(13, "The raid cannot request a fresh expedition while a member's victory lockout is active.")
            return
        end
        if spec.prior then
            local row = read_one([[
                SELECT COUNT(*) FROM raid_members r
                WHERE r.raidid=? AND r.charid>0 AND (
                    NOT EXISTS (SELECT 1 FROM rof_tier_one_raid_victories v WHERE v.character_id=r.charid AND v.template_id=?)
                    OR NOT EXISTS (SELECT 1 FROM rof_tier_one_raid_victories v WHERE v.character_id=r.charid AND v.template_id=?)
                )
            ]], {raid:GetID(), raids[spec.prior[1]].template, raids[spec.prior[2]].template})
            if not row or tonumber(row[1]) ~= 0 then
                client:Message(13, "Every expedition member needs the Kael and Crystal Caverns raid victories.")
                return
            end
        end
        client:CreateExpeditionFromTemplate(spec.template)
    end
end

function M.say(e, key)
    local spec = raids[key]
    if not e.other.valid or not route.public(e.self, spec.zone, spec.contact, spec.placement) then return false end
    local words = route.words(e)
    if words == spec.enter and M.enter(e.other, spec) then return true end
    if words == spec.request then
        M.request(e.other, spec)
        return true
    end
    if words == "claim raid winnings" then
        require("rof_tier_one_raid").reconcile(e.other, spec)
        return true
    end
    if words == "hail" or words:match("^hail,") then
        local dz = M.match(e.other, spec)
        if dz then
            e.other:Message(15, "Your raid may enter. Say " .. eq.say_link(spec.enter) .. " to join it.")
        else
            e.other:Message(15, "For the raid expedition, ask about " .. eq.say_link(spec.request) .. ".")
        end
    end
    return false
end

local function near_east_shard(client)
    local spec = raids.east
    if not route.current(spec.zone, 0, 0) then return false end
    local portal = spec.portal
    local dx, dy, dz = client:GetX() - portal.x, client:GetY() - portal.y, client:GetZ() - portal.z
    return dx * dx + dy * dy + dz * dz <= 30 * 30
end

function M.east_click(e)
    local spec = raids.east
    if not route.current(spec.zone, 0, 0) or not e.door or not e.door.valid
        or e.door:GetDoorID() ~= spec.portal.id then return false end
    if near_east_shard(e.self) then
        e.self:SetEntityVariable("tier_one_shard_confirmation", tostring(os.time() + 30))
        local prompt = M.match(e.self, spec) and "Enter the assigned expedition?"
            or "Request the expedition for your raid?"
        e.self:Popup(spec.name, prompt, spec.portal.popup, 0, 1, 30)
    end
    return true
end

function M.east_confirm(e)
    local spec, client = raids.east, e.self
    if e.popup_id ~= spec.portal.popup then return false end
    local expires = tonumber(client:GetEntityVariable("tier_one_shard_confirmation")) or 0
    client:DeleteEntityVariable("tier_one_shard_confirmation")
    if expires >= os.time() and near_east_shard(client) then
        if not M.enter(client, spec) then
            require("rof_tier_one_raid").reconcile(client, spec)
            M.request(client, spec)
        end
    end
    return true
end

return M
