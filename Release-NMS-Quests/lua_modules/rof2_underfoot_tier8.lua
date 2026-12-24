local data = require("rof2_underfoot_tier8_data")
local receipts = require("rof2_dodh_scene_receipts")
local delivery = require("achievement_native_delivery_handin")
local M = {}

local function phrase(e)
    return (e.message or ""):lower():match("^%s*(.-)%s*[!?%.]*%s*$")
end

local function nearby(c, n)
    local x,y,z = c:GetX()-n:GetX(), c:GetY()-n:GetY(), c:GetZ()-n:GetZ()
    return x*x + y*y + z*z <= 45*45
end

local function contact(c, n, location)
    return location and c and c.valid and n and n.valid and
        n:GetNPCTypeID()==location.npc and n:GetSpawnPointID()==location.spawn and
        eq.get_zone_id()==location.zone and eq.get_zone_instance_version()==0 and
        eq.get_zone_instance_id()==0 and nearby(c,n)
end

local function earned(c, required)
    for _, task in ipairs(required) do
        if not c:IsTaskCompleted(task) then return false end
    end
    return true
end

local function next_hail(c, task, npc)
    if not c:IsTaskActive(task.task) then return end
    for i, stage in ipairs(task.steps) do
        if stage.kind==4 and stage.npcs[1]==npc and c:IsTaskActivityActive(task.task,i-1) then
            local grant=task.grants and task.grants[i-1]
            if grant then
                local missing=grant.count-c:CountItem(grant.item)
                if missing>0 then c:SummonItem(grant.item,missing) end
                if c:CountItem(grant.item)<grant.count then
                    c:Message(13,"Make space for the task item and speak to this contact again.")
                    return
                end
            end
            c:UpdateTaskActivity(task.task,i-1,1)
            return true
        end
    end
end

function M.public_say(e)
    local c,n=e.other,e.self
    local npc=n:GetNPCTypeID()
    if not contact(c,n,data.contacts[npc]) then return end
    local word=phrase(e)
    if word=="hail" then
        for _, quest in ipairs(data.prerequisites) do next_hail(c,quest,npc) end
    end
    local choices={}
    for _, quest in ipairs(data.prerequisites) do
        if quest.giver==npc and not c:IsTaskCompleted(quest.task) and earned(c,quest.required) then
            if word==quest.verb then
                eq.task_selector({quest.task})
                return
            end
            choices[#choices+1]=eq.say_link(quest.verb)
        end
    end
    for _, mission in ipairs(data.missions) do
        if mission.giver==npc then
            if word==mission.entry then
                local instance=c:GetSharedTaskInstanceID(mission.task, mission.zone, 1)
                if instance>0 then c:MovePCDynamicZone(mission.zone,1,false)
                else c:Message(13,"You need an active assignment to enter.") end
                return
            elseif word==mission.verb then
                if earned(c,mission.required) then eq.task_selector({mission.task})
                else c:Message(13,"Finish the preceding local assignments before requesting this expedition.") end
                return
            elseif word=="hail" then
                choices[#choices+1]=eq.say_link(mission.verb)
                choices[#choices+1]=eq.say_link(mission.entry)
            end
        end
    end
    if word=="hail" and #choices>0 then n:Say("Ask about "..table.concat(choices," or ")..".") end
end

function M.trade(e)
    return delivery.trade(e)
end

local function assigned(c, mission)
    local instance=eq.get_zone_instance_id()
    return c and c.valid and eq.get_zone_id()==mission.zone and
        eq.get_zone_instance_version()==1 and instance>0 and
        c:GetSharedTaskInstanceID(mission.task,mission.zone,1)==instance
end

local function archived_member(c, mission)
    if not c or not c.valid then return false end
    local occurrence=c:GetSharedTaskIdentity()
    if not occurrence or not occurrence:match("^[1-9]%d*$") then return false end
    return receipts.read_one([[
        SELECT 1 FROM completed_shared_tasks s
        JOIN completed_shared_task_members m ON m.shared_task_id=s.id
        JOIN shared_task_dynamic_zones j ON j.shared_task_id=s.id
        JOIN dynamic_zones d ON d.id=j.dynamic_zone_id
        WHERE s.id=? AND s.task_id=? AND m.character_id=? AND d.instance_id=? AND s.completion_time>0
    ]],{occurrence,mission.task,c:CharacterID(),eq.get_zone_instance_id()})
end

local function owned_npc(npc_type)
    for n in eq.get_entity_list():GetNPCList().entries do
        if n.valid and n:GetNPCTypeID()==npc_type and n:GetHP()>0 then return true end
    end
    return false
end

local function spawn(npc,pad)
    return eq.spawn2(npc,0,0,pad[1],pad[2],pad[3],pad[4])
end

function M.guide_say(e, slot)
    local mission,c,n=data.missions[slot],e.other,e.self
    if eq.get_zone_id()~=mission.zone or eq.get_zone_instance_version()~=1 or
        eq.get_zone_instance_id()==0 or n:GetNPCTypeID()~=mission.guide or
        n:GetSpawnPointID()~=mission.guide_spawn or not c or not c.valid or not nearby(c,n) then return end
    local word=phrase(e)
    local active=assigned(c,mission)
    if word=="leave" then
        if active or archived_member(c,mission) then
            local pad=mission.pads[1]
            c:MovePCInstance(mission.zone,0,pad[1],pad[2],pad[3],pad[4])
        end
        return
    end
    if not active then return end
    if word=="hail" then
        next_hail(c,mission,mission.guide)
        n:Say("When your group is ready, say "..eq.say_link("advance")..". Say "..eq.say_link("leave").." to return.")
    elseif word=="advance" then
        if c:IsTaskActivityActive(mission.task,mission.cache_activity) then
            local key="underfoot_t8_cache_"..c:GetSharedTaskIdentity()
            local zone=eq.get_zone()
            if zone:GetVariable(key)~="" then return end
            local cache=spawn(mission.cache,mission.pads[9])
            if cache and cache.valid then
                zone:SetVariable(key,"1")
                cache:SetEntityVariable("underfoot_t8_run",c:GetSharedTaskIdentity())
                n:Say("The recovered cache is ready to open.")
            end
            return
        end
        for _, wave in ipairs(mission.waves) do
            if c:IsTaskActivityActive(mission.task,wave.activity) then
                if owned_npc(wave.npc) then return end
                local done=eq.get_task_activity_done_count(mission.task,wave.activity)
                local count=math.min(6,wave.count-math.max(0,done))
                for i=1,count do
                    local actor=spawn(wave.npc,mission.pads[i+2])
                    if actor and actor.valid then actor:AddToHateList(c,1) end
                end
                return
            end
        end
    end
end

function M.protect_contact(e)
    e.self:SetInvul(true)
end

local function mission_contact(n, mission)
    if not n or not n.valid then return end
    for _, actor in ipairs(mission.contacts) do
        if n:GetNPCTypeID()==actor.npc and n:GetSpawnPointID()==actor.spawn then
            return actor
        end
    end
end

function M.field_say(e, slot)
    local mission,c,n=data.missions[slot],e.other,e.self
    if assigned(c,mission) and mission_contact(n,mission) and nearby(c,n) and phrase(e)=="hail" then
        next_hail(c,mission,n:GetNPCTypeID())
    end
end

local wand_spell_attempts={}
local function rescue_stage(c,n,mission)
    if not assigned(c,mission) or not mission_contact(n,mission) then return nil end
    for i, stage in ipairs(mission.steps) do
        if stage.rescue and stage.npcs[1]==n:GetNPCTypeID() and
            c:IsTaskActivityActive(mission.task,i-1) then
            return i-1
        end
    end
end

function M.wand_click(e)
    local c,item=e.owner,e.self
    if eq.get_zone_id()~=487 or eq.get_zone_instance_version()~=1 then return 0 end
    if not c or not c.valid or not item or not item.valid or item:GetID()~=111901 or
        c:GetItemIDAt(e.slot_id)~=111901 then return 1 end
    wand_spell_attempts[c:GetID()]=nil
    local mission=data.missions[3]
    local current=c:GetTarget()
    local target=current.valid and current:IsNPC() and current:CastToNPC()
    local activity=rescue_stage(c,target,mission)
    if not activity or not nearby(c,target) then
        c:Message(13,"Target the captive you are currently assigned to rescue and move within reach.")
        return 1
    end
    wand_spell_attempts[c:GetID()]={
        target=target:GetID(), character=c:CharacterID(), occurrence=c:GetSharedTaskIdentity(),
        instance=eq.get_zone_instance_id(), activity=activity, deadline=os.time()+8,
    }
    return 0 -- Let the normal item cast succeed or interrupt.
end

function M.wand_effect(e)
    if eq.get_zone_id()~=487 or eq.get_zone_instance_version()~=1 then return 0 end
    local attempt=wand_spell_attempts[e.caster_id]
    wand_spell_attempts[e.caster_id]=nil
    if not attempt or os.time()>attempt.deadline or eq.get_zone_instance_id()~=attempt.instance then return 0 end
    local current=e.target
    local target=current and current.valid and current:IsNPC() and current:CastToNPC()
    local c=eq.get_entity_list():GetClientByID(e.caster_id)
    local mission=data.missions[3]
    local activity=rescue_stage(c,target,mission)
    if not activity or activity~=attempt.activity or c:CharacterID()~=attempt.character or
        c:GetSharedTaskIdentity()~=attempt.occurrence or target:GetID()~=attempt.target or not nearby(c,target) then
        return 0
    end
    local actor=mission_contact(target,mission)
    local pad=mission.pads[actor.pad+4]
    target:GMMove(pad[1],pad[2],pad[3],pad[4],true)
    c:UpdateTaskActivity(mission.task,activity,1)
    return 1
end

local function opener(e, mission)
    local n,c=e.self,e.other
    if not n or not n.valid or n:GetNPCTypeID()~=mission.cache or n:GetClass()~=62 or
        not c or not c.valid or not c:IsClient() or e.killer_id~=c:GetID() or
        e.damage~=0 or e.skill_id~=28 or (e.spell and e.spell.valid) then return nil end
    c=c:CastToClient()
    if not assigned(c,mission) or n:GetEntityVariable("underfoot_t8_run")~=c:GetSharedTaskIdentity() or
        not c:IsTaskActivityActive(mission.task,mission.cache_activity) then return nil end
    return c
end

function M.cache_death(e,slot)
    local c=opener(e,data.missions[slot])
    if not c or e.self:GetID()==0 then return 1 end
    e.self:SetEntityVariable("underfoot_t8_open",
        tostring(e.self:GetID())..":"..tostring(c:CharacterID()))
    return 0
end

function M.cache_death_complete(e,slot)
    local mission=data.missions[slot]
    local c=opener(e,mission)
    local corpse=e.corpse
    -- The native corpse takes the original entity ID before the NPC ID becomes 0.
    if not c or not corpse or not corpse.valid or e.killed_entity_id==0 or
        corpse:GetID()~=e.killed_entity_id or corpse:GetNPCTypeID()~=mission.cache or
        e.self:GetEntityVariable("underfoot_t8_open")~=
            tostring(e.killed_entity_id)..":"..tostring(c:CharacterID()) then return end
    e.self:SetEntityVariable("underfoot_t8_open","")
    e.self:SetEntityVariable("underfoot_t8_run","")
    c:UpdateTaskActivity(mission.task,mission.cache_activity,1)
end

local fire={zone=490,task=920170}
function M.fire_world(e)
    local c,n=e.other,e.self
    if not contact(c,n,data.fire) then return end
    local word=phrase(e)
    if word=="ready" then
        if c:GetSharedTaskInstanceID(920170,490,1)>0 then c:MovePCDynamicZone(490,1,false)
        else c:Message(13,"You need an active assignment to enter.") end
    elseif word=="hail" and c:GetSharedTaskInstanceID(920170,490,1)>0 then
        n:Say("Say "..eq.say_link("ready").." to enter the temple works.")
    end
    -- The existing native Gotonur queue owns initial prove, construct hails,
    -- personal successors, and the correlated Fire in the Hole admission.
end

function M.fire_instance(e)
    local c,n=e.other,e.self
    if eq.get_zone_id()~=490 or eq.get_zone_instance_version()~=1 or eq.get_zone_instance_id()==0 or
        n:GetNPCTypeID()~=490912 or n:GetSpawnPointID()~=304062015 or
        not c or not c.valid or not nearby(c,n) then return end
    if phrase(e)=="leave" and (assigned(c,fire) or archived_member(c,fire)) then
        c:MovePCInstance(490,0,-12,666,21.125,248)
    end
    -- Native Fire custody still owns the mold trade and terminal cache.
end
return M
