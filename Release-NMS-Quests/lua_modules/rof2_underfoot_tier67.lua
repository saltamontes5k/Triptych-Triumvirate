local data = require("rof2_underfoot_tier67_data")
local read_one = require("rof2_dodh_scene_receipts").read_one
local M = {}
local scene = {}
local timer = "underfoot_archive"


local function words(e)
    return (e.message or ""):lower():match("^%s*(.-)%s*[!?%.]*%s*$")
end

local function public(zone)
    return eq.get_zone_id() == zone and eq.get_zone_instance_id() == 0
        and eq.get_zone_instance_version() == 0
end

local function close(a, b, range)
    local x, y, z = a:GetX()-b:GetX(), a:GetY()-b:GetY(), a:GetZ()-b:GetZ()
    return x*x+y*y+z*z<=range*range
end

local function placed(npc, source)
    for _, spawn in ipairs(source.spawns) do
        if npc:GetSpawnPointID()==spawn then return true end
    end
    return false
end

local function prior_done(c, task)
    return c:IsTaskCompleted(task)
end

local function all_prior(c, prerequisites)
    for _, task in ipairs(prerequisites) do
        if not prior_done(c, task) then return false end
    end
    return true
end

function M.contact(e)
    local c, npc = e.other, e.self
    local id = npc:GetNPCTypeID()
    local source = data.contacts[id]
    if not source or not public(source.zone) or not c or not c.valid or
        not placed(npc, source) or not close(c,npc,45) then return end
    local phrase = words(e)
    if phrase == "hail" then
        -- Shared and personal task natives retain their own active objective.
        -- One hail can advance at most one current talk for each assigned task.
        for _, task in ipairs(data.prerequisites) do
            if c:IsTaskActive(task.id) then
                for index, objective in ipairs(task.goals) do
                    if objective.kind==4 and id==objective.npcs[1] and c:IsTaskActivityActive(task.id,index-1) then
                        c:UpdateTaskActivity(task.id,index-1,1)
                        break
                    end
                end
            end
        end
        local options = {}
        for _, task in ipairs(data.prerequisites) do
            if id == task.npc and all_prior(c,task.requires) and not prior_done(c,task.id) then
                options[#options+1] = eq.say_link(task.verb)
            end
        end
        if #options>0 then npc:Say("Speak to me about " .. table.concat(options, " or ") .. ".") end
    else
        for _, task in ipairs(data.prerequisites) do
            if task.verb == phrase and id == task.npc and all_prior(c,task.requires) then
                eq.task_selector({task.id})
                return
            end
        end
    end
end

function M.request(e, slot)
    local spec, c, npc = data.missions[slot], e.other, e.self
    if not public(spec.zone) or not c or not c.valid or not close(c,npc,45) or
        npc:GetNPCTypeID()~=spec.npc or npc:GetSpawnPointID()~=spec.spawn then return end
    local phrase=words(e)
    if phrase==spec.entry then
        if c:GetSharedTaskInstanceID(spec.task,spec.zone,1)>0 then
            c:MovePCDynamicZone(spec.zone,1,false)
        else
            c:Message(13,"You need to be assigned to this expedition.")
        end
    elseif phrase==spec.request then
        if all_prior(c,spec.requires) then
            eq.task_selector({spec.task})
        else
            c:Message(13,"Finish the preceding local assignments before requesting this expedition.")
        end
    elseif phrase=="hail" then
        npc:Say("Say " .. eq.say_link(spec.request) .. " to request the assignment or "
            .. eq.say_link(spec.entry) .. " to enter once assigned.")
    end
end

local function scoped(spec, guide)
    return eq.get_zone_id()==spec.zone and eq.get_zone_instance_version()==1 and
        eq.get_zone_instance_id()>0 and guide:GetNPCTypeID()==spec.guide and
        guide:GetSpawnPointID()==spec.guide_spawn
end

local function archive(task, identity, character)
    if not identity or not identity:match("^[1-9]%d*$") then return end
    -- The zone-local assignment persists briefly after completion. Resolve the
    -- exact archived occurrence, never a previous completion of this task.
    return read_one([[
        SELECT 1 FROM completed_shared_tasks s
        JOIN completed_shared_task_members m ON m.shared_task_id=s.id
        WHERE s.id=? AND s.task_id=? AND m.character_id=? AND s.completion_time>0 LIMIT 1
    ]],{identity,task,character})
end

local function spawn(npc, pad)
    return eq.spawn2(npc,0,0,pad[1],pad[2],pad[3],pad[4])
end

function M.guide(e, slot)
    local spec, c, npc = data.missions[slot], e.other, e.self
    if not scoped(spec,npc) or not c or not c.valid or not close(c,npc,45) then return end
    local phrase=words(e)
    local instance=eq.get_zone_instance_id()
    local identity=c:GetSharedTaskIdentity()
    local active = c:GetSharedTaskInstanceID(spec.task,spec.zone,1)==instance
    if phrase=="leave" or phrase=="return" then
        if active or archive(spec.task,identity,c:CharacterID()) then
            local pad=spec.pads[1]
            c:MovePCInstance(spec.zone,0,pad[1],pad[2],pad[3],pad[4])
        end
        return
    end
    if not active then return end
    if phrase=="hail" then
        local last=#spec.waves+1
        if c:IsTaskActivityActive(spec.task,0) then
            c:UpdateTaskActivity(spec.task,0,1)
            npc:Say("The way ahead is contested. Say " .. eq.say_link("advance") .. " when ready.")
        elseif c:IsTaskActivityActive(spec.task,last) then
            scene.pending={identity=identity,character=c:CharacterID(),checks=0}
            c:UpdateTaskActivity(spec.task,last,1)
            eq.set_timer(timer,750,npc)
        else
            npc:Say("Say " .. eq.say_link("advance") .. " for the next encounter or " .. eq.say_link("leave") .. " to return.")
        end
    elseif phrase=="advance" then
        for i, wave in ipairs(spec.waves) do
            if c:IsTaskActivityActive(spec.task,i) then
                for actor in eq.get_entity_list():GetNPCList().entries do
                    if actor.valid and actor:GetNPCTypeID()==wave.npc and actor:GetHP()>0 then return end
                end
                npc:Say("Prepare to face " .. wave.name:gsub("_"," ") .. ".")
                for n=1,wave.count do
                    local actor=spawn(wave.npc,spec.pads[n+2])
                    if actor and actor.valid and actor:IsNPC() then actor:CastToNPC():AddToHateList(c,1) end
                end
                return
            end
        end
    end
end

function M.timer(e,slot)
    local spec, npc, pending = data.missions[slot], e.self, scene.pending
    if e.timer~=timer or not scoped(spec,npc) then return end
    if pending and archive(spec.task,pending.identity,pending.character) then
        if not scene.cache_created then
            local cache=spawn(spec.cache, spec.pads[8])
            scene.cache_created=cache and cache.valid
        end
        npc:Say("Your assignment is complete. Open the recovered cache or say " .. eq.say_link("leave") .. ".")
        scene.pending=nil
    elseif pending and pending.checks<20 then
        pending.checks=pending.checks+1
        return
    end
    eq.stop_timer(timer,npc)
end

local tier8_guidance = {
    {"The Silent Schism", "Dvalger Quickwrench"},
    {"The Fungal Bloom", "Adeena"},
    {"Bonfire of the Adherents", "Gweddon Tinkertasker"},
    {"Fire in the Hole", "Gotonur"},
}

local function gatekeeper(e)
    local c,npc=e.other,e.self
    if not public(480) or not c or not c.valid or
        npc:GetNPCTypeID()~=480002 or npc:GetSpawnPointID()~=131031 or not close(c,npc,45) then return end
    local phrase = words(e)
    if phrase=="hail" then
        npc:Say("Say " .. eq.say_link("enter") .. " to check your group progression, or "
            .. eq.say_link("volska") .. " for Volska's Husk, or " .. eq.say_link("convorteum") .. " for the Convorteum.")
        return
    end
    if phrase=="convorteum" then
        if c:CanEnterUnderfootPublicZone(491) then
            npc:Say("Use the southern disc in Volska's Husk to enter the Convorteum.")
        else
            npc:Say("Earn passage to Volska's Husk, then join a winning Hatchlings mission. Speak with Gihbra Artinguard to learn how to request it.")
        end
        return
    end
    if phrase=="volska" then
        local prior, current = c:GetUnderfootTier67Mask(), c:GetUnderfootTier8Mask()
        if prior < 0 or current < 0 then
            npc:Say("I cannot verify your mission record right now.")
        elseif prior ~= 63 then
            npc:Say("First earn passage into the four Tier 8 zones. Say " .. eq.say_link("enter") .. " for help.")
        elseif current == 15 then
            npc:Say("Use the disc in Arthicrex to travel to Volska's Husk.")
        else
            for i, mission in ipairs(tier8_guidance) do
                if math.floor(current / 2^(i-1)) % 2 == 0 then
                    npc:Say("Your next missing victory is " .. mission[1] .. ". Speak with " .. mission[2] .. ".")
                    break
                end
            end
        end
        return
    end
    if phrase~="enter" then return end
    local mask=c:GetUnderfootTier67Mask()
    if mask<0 then
        npc:Say("I cannot verify your mission record right now.")
    elseif mask~=63 then
        for i, mission in ipairs(data.guidance) do
            if math.floor(mask / 2^(i-1)) % 2 == 0 then
                npc:Say("Your next missing victory is " .. mission.title .. ". Speak with " .. mission.giver .. ".")
                return
            end
        end
    else
        npc:Say("The ways are open. Use the doors here for Kernagir and Brell's Temple, or the pads in Pellucid and Arthicrex.")
    end
end

function M.gatekeeper(e)
    M.contact(e)
    gatekeeper(e)
end

function M.door(e)
    local door,c=e.door,e.self
    if not door or not door.valid or not c or not c.valid or not close(c,door,40) then return 0 end
    for _,route in ipairs(data.portals) do
        if public(route.origin) and door:GetDoorID()==route.door and door:GetDoorName()==route.label
            and door:GetOpenType()==route.kind and math.abs(door:GetX()-route.x)<0.1
            and math.abs(door:GetY()-route.y)<0.1 and math.abs(door:GetZ()-route.z)<0.1 then
            if route.require_volska_access and not c:CanEnterUnderfootPublicZone(route.destination) then
                c:Message(13,"Earn all four Tier 8 group victories before entering Volska's Husk.")
                return 1
            end
            if route.gated and c:GetUnderfootTier67Mask()~=63 then
                c:Message(13,"You need all six group victories. Ask the Gatekeeper to enter.")
                return 1
            end
            local pad=route.pad
            c:MovePCInstance(route.destination,0,pad[1],pad[2],pad[3],pad[4])
            return 1
        end
    end
    return 0
end

return M
