local data=require("rof2_underfoot_emblem_data")
local read=require("rof2_dodh_scene_receipts").read_one
local scope=require("rof2_por_progression")
local party=require("rof2_underfoot_party")
local M={lockout=3*86400}

function M.attends(who,route)
    local table_name=route.key=="cunning" and "underfoot_brell_emblem_flags" or "underfoot_brell_coin_flags"
    return read("SELECT 1 FROM "..table_name.." WHERE character_id=?",{who}) and true or false
end

function M.leads(who,route)
    -- EQS low-pop/Tier8-deferred: all routes use the live Tier 6/7 attendance table.
    local table_name="underfoot_tier67_attendance"
    if not read([[
        SELECT 1 FROM ]]..table_name..[[ a
        JOIN completed_shared_tasks t ON t.id=a.shared_task_id AND t.task_id=a.task_id
        JOIN completed_shared_task_members m ON m.shared_task_id=t.id AND m.character_id=a.character_id
        WHERE a.character_id=? AND a.task_id=? AND t.completion_time>0 LIMIT 1
    ]],{who,route.group}) then return false end
    local coin=read([[
        SELECT COUNT(DISTINCT event_id) FROM underfoot_brell_raid_victories
        WHERE character_id=? AND event_id IN (304131001,304131002,304131003)
    ]],{who})
    if not coin or tonumber(coin[1])~=3 then return false end
    if route.key~="cunning" then return true end
    local emblem=read([[
        SELECT COUNT(DISTINCT event_id) FROM underfoot_emblem_raid_victories
        WHERE character_id=? AND event_id IN (304132001,304132002,304132003,304132004)
    ]],{who})
    return emblem and tonumber(emblem[1])==4 and M.attends(who,route)
end

local function assigned(dz,route)
    return dz.valid and dz:GetName()==route.name and dz:GetZoneID()==route.zone
        and dz:GetZoneVersion()==route.version and dz:GetInstanceID()>0
end

local function request(client,route)
    local ctx=party.context(client)
    if not ctx.leader or client:GetExpedition().valid
        or not M.leads(client:CharacterID(),route) then
        client:Message(13,"Only an unassigned raid or group leader with the required victories can request this expedition.")
        return
    end
    if ctx.count<1 or ctx.count>54 then client:Message(13,"Form a group or raid of 1 to 54 members."); return end
    local active=read([[
        SELECT COUNT(*) FROM underfoot_emblem_raid_victories v
        JOIN underfoot_emblem_raid_events e ON e.dz_uuid=v.dz_uuid AND e.template_id=v.template_id AND e.event_id=v.event_id AND e.instance_id=v.instance_id
        WHERE FIND_IN_SET(v.character_id, ?) AND v.template_id=? AND v.event_id<>304132003 AND e.won_at+?>UNIX_TIMESTAMP()
    ]],{party.csv(ctx.members),route.template,M.lockout})
    if not active or tonumber(active[1])~=0 then
        client:Message(13,"An active raid victory lockout prevents a repeat request.")
        return
    end
    client:CreateExpeditionFromTemplate(route.template)
end

function M.say(e,key)
    local route,client=data.routes[key],e.other
    if not client or not client.valid or not scope.public(e.self,route.zone,route.contact,route.contact_spawn) then return false end
    local phrase=scope.words(e)
    local eligible=assigned(client:GetExpedition(),route)
    if phrase==route.request or (key=="masked" and phrase=="we will face them") then
        request(client,route)
        return true
    end
    if phrase=="enter raid" or (eligible and phrase==route.enter and not client:IsTaskActive(route.group)) then
        if not eligible then
            client:Message(13,"You are not assigned to this expedition.")
        elseif not M.attends(client:CharacterID(),route) then
            client:Message(13,key=="cunning" and "Loot and use an Emblem of Brell first." or "Loot and use a Coin of Brell first.")
        else
            client:MovePCDynamicZone(route.zone,route.version,false)
        end
        return true
    end
    if phrase=="hail" or phrase:match("^hail,") then
        client:Message(15,route.name..": "..eq.say_link(eligible and "enter raid" or route.request))
    end
    return false
end
return M
