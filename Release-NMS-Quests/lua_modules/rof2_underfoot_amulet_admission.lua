local data = require("rof2_underfoot_amulet_data")
local read = require("rof2_dodh_scene_receipts").read_one
local scope = require("rof2_por_progression")
local party = require("rof2_underfoot_party")
local M = {lockout = 3 * 86400}

local function count(query, ...)
    local row = read(query, {...})
    return row and tonumber(row[1])
end

local coin_wins = [[SELECT COUNT(DISTINCT event_id) FROM underfoot_brell_raid_victories
                    WHERE character_id=? AND event_id IN (304131001,304131002,304131003)]]
local emblem_wins = [[SELECT COUNT(DISTINCT event_id) FROM underfoot_emblem_raid_victories
                      WHERE character_id=? AND event_id IN (304132001,304132002,304132003,304132004)]]
local amulet_wins = [[SELECT COUNT(DISTINCT event_id) FROM underfoot_amulet_raid_victories
                      WHERE character_id=? AND event_id IN (304133001,304133002,304133003,304133004)]]

function M.attends(id, route)
    if route.key ~= "audience" then
        return not not read("SELECT 1 FROM underfoot_brell_emblem_flags WHERE character_id=?", {id})
    end
    return read("SELECT 1 FROM underfoot_brell_amulet_flags WHERE character_id=?", {id})
        and count([[SELECT COUNT(DISTINCT event_id) FROM underfoot_amulet_raid_victories
                    WHERE character_id=? AND template_id=921218 AND event_id IN (304133003,304133004)]], id) == 2
end

function M.leads(id, route)
    -- EQS low-pop/Tier8-deferred: requires the full live Tier 6/7 group chain
    -- (all six missions) where upstream requires Tier 8 attendance.
    return M.attends(id, route)
        and count([[SELECT COUNT(DISTINCT a.task_id) FROM underfoot_tier67_attendance a
            JOIN completed_shared_tasks t ON t.id=a.shared_task_id AND t.task_id=a.task_id
            JOIN completed_shared_task_members m ON m.shared_task_id=t.id AND m.character_id=a.character_id
            WHERE a.character_id=? AND a.task_id IN (920136,920140,920148,920153,920157,920165)
              AND t.completion_time>0]], id) == 6
        and count(coin_wins, id) == 3 and count(emblem_wins, id) == 4
        and (route.key ~= "audience" or count(amulet_wins, id) == 4)
end

function M.active_event(dz, event)
    local active = count([[SELECT COUNT(*) FROM dynamic_zone_members m
        JOIN underfoot_amulet_raid_victories v ON v.character_id=m.character_id
        JOIN underfoot_amulet_raid_events e USING(dz_uuid,template_id,event_id,instance_id)
        WHERE m.dynamic_zone_id=? AND v.event_id=? AND e.won_at+?>UNIX_TIMESTAMP()]],
        dz:GetID(), event, M.lockout)
    return active ~= 0
end

local function request(client, route)
    local ctx = party.context(client)
    if not ctx.leader or client:GetExpedition().valid
        or not M.leads(client:CharacterID(), route) then
        client:Message(13, "The raid or group leader needs the required completed missions, wins and key.")
        return
    end
    if ctx.count<1 or ctx.count>54 then client:Message(13,"Form a group or raid of 1 to 54 members."); return end
    if route.key == "fungal" or route.key == "cunning" then
        local active = count([[SELECT COUNT(*) FROM underfoot_amulet_raid_victories v
            JOIN underfoot_amulet_raid_events e USING(dz_uuid,template_id,event_id,instance_id)
            WHERE FIND_IN_SET(v.character_id, ?) AND v.template_id=? AND e.won_at+?>UNIX_TIMESTAMP()]],
            party.csv(ctx.members),route.template,M.lockout)
        if active ~= 0 then client:Message(13,"An active victory lockout prevents this expedition."); return end
    end
    client:CreateExpeditionFromTemplate(route.template)
end

local function assigned(dz, route)
    return dz.valid and dz:GetName() == route.name and dz:GetZoneID() == route.zone
        and dz:GetZoneVersion() == route.version and dz:GetInstanceID() > 0
end

function M.say(e, key)
    local route,c = data.routes[key],e.other
    if not c or not c.valid or not scope.public(e.self,route.zone,route.contact,route.contact_spawn) then return false end
    local words = scope.words(e)
    if words == route.enter or (key ~= "audience" and key ~= "trials" and words == "enter raid") then
        if not assigned(c:GetExpedition(),route) then
            c:Message(13,"You are not assigned to this expedition.")
        elseif not M.attends(c:CharacterID(),route) then
            c:Message(13,key=="audience" and "Use an Amulet of Brell and complete both Trials." or "Loot and use an Emblem of Brell first.")
        else
            c:MovePCDynamicZone(route.zone,route.version,false)
        end
        return true
    end
    if words == route.request then
        if key=="fungal" and assigned(c:GetExpedition(),route) then
            c:Message(15,"You may enter when "..eq.say_link(route.enter)..".")
        else
            request(c,route)
        end
        return true
    end
    return false
end

return M
