local amulet = require("rof2_underfoot_amulet_admission")
local party = require("rof2_underfoot_party")
local audience = require("rof2_underfoot_amulet_data").routes.audience
local scope = require("rof2_por_progression")
local runtime = require("rof2_dodh_raid_runtime")
local read = require("rof2_dodh_scene_receipts").read_one

local M = {
    raid = {name="Convorteum Raid Vestibule", zone=491, version=31, template=921220},
    escort = {npc=304134105, spawn=304134300},
}

function M.earned(client)
    return client and client.valid and not client:GetGM()
        and not not read("SELECT 1 FROM underfoot_audience_victories WHERE character_id=? LIMIT 1",
            {client:CharacterID()})
end

function M.font(e)
    local c = e.other
    if not c or not c.valid or not scope.public(e.self,audience.zone,audience.contact,audience.contact_spawn) then
        return false
    end
    local phrase = scope.words(e)
    if phrase ~= "open the passage" and phrase ~= "take the passage" then return false end
    if not M.earned(c) then
        c:Message(13,"You must earn your own Audience victory to use this passage.")
        return true
    end
    local expedition = c:GetExpedition()
    if phrase == "take the passage" then
        if expedition.valid and expedition:GetName() == M.raid.name and expedition:GetZoneID() == M.raid.zone
            and expedition:GetZoneVersion() == M.raid.version and expedition:GetInstanceID() > 0 then
            c:MovePCDynamicZone(M.raid.zone,M.raid.version,false)
        else
            c:Message(13,"You are not assigned to the Convorteum raid expedition.")
        end
        return true
    end
    local ctx = party.context(c)
    if not ctx.leader or expedition.valid or not amulet.leads(c:CharacterID(),audience) then
        c:Message(13,"The eligible raid or group leader may request the passage while free of another expedition.")
        return true
    end
    if ctx.count < 1 or ctx.count > 54 then
        c:Message(13,"Form a group or raid of 1 to 54 members.")
        return true
    end
    c:CreateExpeditionFromTemplate(M.raid.template)
    return true
end

local function return_to_font(c)
    local p = audience.return_point
    c:MovePCInstance(audience.zone,0,p[1],p[2],p[3],p[4])
end

function M.arrival(e)
    local c = e.self
    if not c:GetGM() and (not runtime.scope(c,M.raid) or not M.earned(c)) then return_to_font(c) end
end

function M.escort_say(e)
    if not runtime.actor(e.self,M.escort) or not runtime.in_scope(M.raid)
        or not runtime.scope(e.other,M.raid) or not M.earned(e.other) then return end
    if scope.words(e) == "return" then
        return_to_font(e.other)
    else
        e.self:Say("Say return to go back to the Font Guardian.")
    end
end

return M
