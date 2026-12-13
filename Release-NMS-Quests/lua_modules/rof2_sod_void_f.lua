local M = {}
local data = require("rof2_sod_void_f_data")
local escort

local function enabled()
    local rule = tostring(eq.get_rule("SodProgression:EnableVoidFSlice")):lower()
    return rule == "true" or rule == "1"
end

local function phrase(e)
    return (e.message or ""):lower():match("^%s*(.-)%s*[!?.]*%s*$")
end

local function public(zone)
    return enabled() and eq.get_zone_id() == zone and eq.get_zone_instance_id() == 0
        and eq.get_zone_instance_version() == 0
end

local function near(client, x, y, z, range)
    local dx,dy,dz = client:GetX()-x,client:GetY()-y,client:GetZ()-z
    return dx*dx+dy*dy+dz*dz <= range*range
end

local function close(client, npc, range)
    return near(client,npc:GetX(),npc:GetY(),npc:GetZ(),range)
end

local function assigned(client, row)
    return client:IsTaskActive(row.task) and client:GetSharedTaskInstanceID(row.task,row.zone,row.version) > 0
end

local function enter(client, row)
    if assigned(client,row) then
        client:MovePCDynamicZone(row.zone,row.version)
        return true
    end
    return false
end

function M.contact(e, id)
    local row = data.contacts[id]
    local c = e.other
    if not row or not public(row.zone) or not c or not c.valid or not close(c,e.self,45)
        or (row.spawn and e.self:GetSpawnPointID() ~= row.spawn)
        or (not row.spawn and e.self:GetEntityVariable("voidf:telivar") ~= "public") then return end
    local word = phrase(e)
    if word == "ready" then
        for _, m in ipairs(row.enter or {}) do
            if enter(c,data.missions[m]) then return end
        end
        e.self:Say("Only members of a current assignment can enter.")
    elseif word == "provide" and id == 474036 then
        if assigned(c,data.missions[2]) and c:CountItem(37767) == 0 then c:SummonItem(37767,20) end
    elseif row.requests and row.requests[word] then
        local rule = tostring(eq.get_rule("SodProgression:EnableVoidGSlice")):lower()
        if word ~= "stardouser" or ((rule == "true" or rule == "1") and c:GetSodTaskCompletionState(304126011) == 1) then
            eq.task_selector(row.requests[word])
        end
    elseif word:match("^hail") and row.text then
        e.self:Say(row.text)
    end
end

function M.passenger(e, id)
    local c = e.other
    local zone = eq.get_zone_id()
    if zone < 459 or zone > 463 or not public(zone) or id ~= zone*1000
        or not c or not c.valid or not close(c,e.self,45) or phrase(e) ~= "assigned passage" then return end
    for _, row in ipairs(data.missions) do
        if enter(c,row) then return end
    end
    e.self:Say("You need an active assignment before I can open a passage.")
end

function M.telivar(e)
    local c = e.self
    if not public(470) or phrase(e) ~= "telivar" or not near(c,1040,-541,17.375,25)
        or (not c:IsTaskActive(data.find_telivar) and c:GetSodTaskCompletionState(data.find_telivar) ~= 1) then return end
    for npc in eq.get_entity_list():GetNPCList().entries do
        if npc.valid and npc:GetHP()>0 then
            if npc:GetNPCTypeID()==304126100 and npc:GetEntityVariable("voidf:telivar")=="public" then return end
            if data.telivar_watch[npc:GetSpawnPointID()] then
                c:Message(13,"Clear the nearby watch before calling for Telivar.")
                return
            end
        end
    end
    local npc=eq.spawn2(304126100,0,0,1040,-541,17.375,0)
    if npc and npc.valid then npc:SetEntityVariable("voidf:telivar","public") end
end

function M.merit(e)
    local m=e.other
    if not public(472) or not data.merit[e.self:GetNPCTypeID()] or not m or not m.valid or not m:IsClient() then return end
    local c=m:CastToClient()
    -- This quest-scoped merit supplies the absent stock faction hits. Preserve
    -- racial modifiers, the normal cap and all other faction associations.
    c:SetFactionLevel2(c:CharacterID(),1209,c:GetClass(),c:GetBaseRace(),c:GetDeity(),25,0)
end

local function mission_location(row)
    return enabled() and eq.get_zone_id()==row.zone and eq.get_zone_instance_version()==row.version
        and eq.get_zone_instance_id()>0
end

local function active_member(row,c)
    return c:IsTaskActive(row.task)
        and c:GetSharedTaskInstanceID(row.task,row.zone,row.version)==eq.get_zone_instance_id()
end

local function in_mission(row,c)
    return mission_location(row) and active_member(row,c)
end

local function assemble(row,c)
    for _,wave in ipairs(row.waves) do
        if c:IsTaskActivityActive(row.task,wave.activity) then
            for npc in eq.get_entity_list():GetNPCList().entries do
                if npc.valid and npc:GetNPCTypeID()==wave.npc and npc:GetHP()>0 then return end
            end
            for _,pad in ipairs(wave.pads) do
                eq.spawn2(wave.npc,0,0,pad[1],pad[2],pad[3],pad[4])
            end
            return
        end
    end
end

function M.guide(e, index)
    local row,c=data.missions[index],e.other
    if not c or not c.valid or not mission_location(row) or not close(c,e.self,45) then return end
    local word=phrase(e)
    local member=active_member(row,c)
    if word=="leave" then
        -- Native assignment lookup ends at completion. Saved credit for this
        -- exact task permits exit only, even after the journal slot is removed.
        if not member and c:GetSodTaskCompletionState(row.task)~=1 then return end
        local stage=c:GetSodVoidZone()
        if stage<459 or stage>465 then
            c:Message(13,"Your Void passage is unavailable. Try again when your progression can be verified.")
            return
        end
        -- All six supported public Void stages share this verified arrival pad.
        c:MovePCInstance(stage,0,-79,-158,33,0)
        return
    end
    if not member then return end
    if word=="advance" then
        assemble(row,c)
    elseif index==2 and word=="provide" and c:CountItem(37767)==0 then
        c:SummonItem(37767,20)
    elseif index==4 and word=="escort" and c:IsTaskActivityActive(row.task,1) and not escort then
        local p=row.escort
        escort={id=e.self:GetID(),character=c:CharacterID(),ticks=0}
        e.self:SetRunning(false)
        e.self:MoveTo(p[1],p[2],p[3],p[4],false)
        eq.set_timer("voidf_escort",1000)
    elseif word:match("^hail") then
        e.self:Say(row.brief)
    end
end

function M.escort_timer(e)
    if e.timer~="voidf_escort" or not escort or escort.id~=e.self:GetID() then return end
    local row=data.missions[4]
    local p=row.escort
    local c=eq.get_entity_list():GetClientByCharID(escort.character)
    escort.ticks=escort.ticks+1
    if c.valid and in_mission(row,c) and c:IsTaskActivityActive(row.task,1)
        and close(c,e.self,75) and near(e.self,p[1],p[2],p[3],6) then
        c:UpdateTaskActivity(row.task,1,1)
        eq.stop_timer("voidf_escort")
        escort=nil
    elseif escort.ticks>=90 then
        eq.stop_timer("voidf_escort")
        escort=nil
    end
end

function M.capture(e)
    local row,c=data.missions[2],e.self
    if e.item_id~=37767 or not in_mission(row,c) or not c:IsTaskActivityActive(row.task,1) then return end
    local target=c:GetTarget()
    if not target.valid or not target:IsNPC() or not close(c,target,65) or target:GetHPRatio()>30
        or target:GetHP()<=0 then return end
    local npc=target:CastToNPC()
    if npc:GetNPCTypeID()~=304126110 or npc:GetEntityVariable("voidf:captured")=="yes" then return end
    local who="voidf:capture:"..c:CharacterID()
    if npc:GetEntityVariable(who)=="yes" then return end
    npc:SetEntityVariable(who,"yes")
    local count=(tonumber(npc:GetEntityVariable("voidf:count")) or 0)+1
    npc:SetEntityVariable("voidf:count",tostring(count))
    if count~=3 then return end
    npc:SetEntityVariable("voidf:captured","yes")
    c:UpdateTaskActivity(row.task,1,1)
    npc:Depop(true)
end

return M
