local data = require("rof2_underfoot_hatchlings_data")
local delivery = require("achievement_native_delivery_handin")
local receipts = require("rof2_dodh_scene_receipts")
local M = {}
local mission = 920166
local clockwork = 304130110
local clockwork_lifetime = 20 * 60

local function phrase(e)
    return (e.message or ""):lower():match("^%s*(.-)%s*[?!%.]*%s*$")
end

local function near(a, b, radius)
    local x,y,z = a:GetX()-b:GetX(), a:GetY()-b:GetY(), a:GetZ()-b:GetZ()
    return x*x+y*y+z*z <= radius*radius
end

local function public(zone)
    return eq.get_zone_id() == zone and eq.get_zone_instance_version() == 0
        and eq.get_zone_instance_id() == 0
end

local function assigned(c)
    local instance = eq.get_zone_instance_id()
    return c and c.valid and eq.get_zone_id() == 489 and eq.get_zone_instance_version() == 1 and
        instance > 0 and c:GetSharedTaskInstanceID(mission,489,1) == instance
end

local function spawn(type_id, pad)
    return eq.spawn2(type_id, 0, 0, pad[1], pad[2], pad[3], pad[4])
end

local function clockwork_active(n,c)
    local expires = tonumber(n:GetEntityVariable("t9_expires"))
    return c and c:GetHP() > 0 and n:GetHP() > 0 and expires and os.time() < expires
        and n:GetEntityVariable("t9_owner_entity") == tostring(c:GetID())
end

local function public_encounter(c, type_id, pad, slot)
    local key = tostring(slot or 1)
    local owner = tostring(c:CharacterID())
    for n in eq.get_entity_list():GetNPCList().entries do
        if n.valid and n:GetNPCTypeID() == type_id and n:GetEntityVariable("t9_owner") == owner and n:GetEntityVariable("t9_slot") == key then
            if type_id ~= clockwork or clockwork_active(n,c) then return n end
            n:Depop(false)
        end
    end
    local actor = spawn(type_id,pad)
    if actor and actor.valid then
        actor:SetEntityVariable("t9_owner",owner)
        actor:SetEntityVariable("t9_slot",key)
        if type_id == clockwork then
            actor:SetEntityVariable("t9_owner_entity",tostring(c:GetID()))
            actor:SetEntityVariable("t9_expires",tostring(os.time() + clockwork_lifetime))
        end
        return actor
    end
end

local function prerequisite_hail(c,n,npc)
    for _,task in ipairs(data.tasks) do
        for i,step in ipairs(task.steps) do
            if step.kind == 4 and step.npcs[1] == npc and c:IsTaskActivityActive(task.id,i-1) then
                c:UpdateTaskActivity(task.id,i-1,1)
                return
            end
        end
    end
end

local function taste_globule(c,n)
    local inventory = c:GetInventory()
    local slot = inventory:HasItem(50282,1,InventoryWhere.Personal + InventoryWhere.Cursor)
    local globule = slot >= 0 and inventory:GetItem(slot)
    if not globule or not globule.valid or globule:GetID() ~= 50282
        or globule:GetItemType() ~= 17 or not globule:IsStackable() or globule:GetCharges() < 1 then
        n:Say("Bring an Omnus globule with you to taste.")
        return
    end
    local charges, serial = globule:GetCharges(), globule:GetSerialNumber()
    c:DeleteItemInInventory(slot,1,true)
    local remaining = inventory:GetItem(slot)
    if charges > 1 then
        if not remaining or not remaining.valid or remaining:GetID() ~= 50282
            or remaining:GetSerialNumber() ~= serial or remaining:GetCharges() ~= charges - 1 then return end
    elseif remaining and remaining.valid and remaining:GetSerialNumber() == serial then
        return
    end
    c:UpdateTaskActivity(304130004,2,1)
    n:Say("Now give me four of the remaining globules.")
end

function M.public_say(e)
    local c,n = e.other,e.self
    if not c or not c.valid or not n or not n.valid or not near(c,n,45) then return end
    local npc = n:GetNPCTypeID()
    local contact = data.contacts[npc]
    if not contact or not public(contact[1]) or n:GetSpawnPointID() ~= contact[3] then return end
    local word = phrase(e)
    if word == "hail" then prerequisite_hail(c,n,npc) end
    if npc == 489029 and c:IsTaskActivityActive(304130004,2) then
        if word == "taste a globule" then
            taste_globule(c,n)
        elseif word == "hail" then
            n:Say("First " .. eq.say_link("taste a globule") .. " with me. Then give me the other four.")
        end
        return
    end
    if npc == 489042 and word == "hail" and c:IsTaskActivityActive(304130004,6) then
        n:Say("Use the barrel in the far south cave. Mix two drops of Sporali Blood, two Husk Minerals, Hot Spring Water, Bitter Lava Root and four portions of Sessiloid Dung. Place one piece per slot. The batch serves five workers.")
    end
    if npc == 489007 and word == "hail" and c:IsTaskActivityActive(304130004,11) then
        n:Say("Combine five Autarchian Gnoll Skins in a loom or sewing kit, one skin per slot. Use the resulting disguise near Leathereyes, then challenge him.")
    end
    if npc == 484073 and word == "hail" and c:IsTaskActivityActive(304130005,3) then
        n:Say("Collect the four parts in the city. Look near the lower workshops for the ore and cogs, and check the upper workshops for the wires and faulty regulators.")
    end
    if npc == 489041 and c:IsTaskActivityActive(304130004,12) and (word == "hail" or word == "challenge") then
        if not c:FindBuff(21962) then
            n:Say("Wear the disguise before you " .. eq.say_link("challenge") .. " me.")
            return
        end
        local duel = public_encounter(c,304130108,data.duel)
        if duel then duel:AddToHateList(c,1) end
        return
    end
    if npc == 489039 and (word == "hail" or word == "helpers") and c:IsTaskActivityActive(304130005,9) then
        for slot,pad in ipairs(data.helpers) do
            local helper = public_encounter(c,clockwork,pad,slot)
            if helper then helper:SetFollowID(c:GetID()) end
        end
    end
    if npc == 489039 and (word == "hail" or word == "arbiter") and c:IsTaskActivityActive(304130005,11) then
        public_encounter(c,304130107,data.arbiter)
    end
    if npc ~= 489007 then return end
    if word == "warden" and c:IsTaskActivityActive(304130003,1) then
        public_encounter(c,304130112,data.warden)
        return
    end
    if word == "ready" then
        if c:GetSharedTaskInstanceID(mission,489,1) > 0 then
            c:MovePCDynamicZone(489,1,false)
        else
            c:Message(13,"You need an active Hatchlings assignment to enter.")
        end
        return
    end
    for _,task in ipairs(data.tasks) do
        if not c:IsTaskCompleted(task.id) then
            if word == task.word then
                eq.task_selector({task.id})
            elseif word == "hail" and not c:IsTaskActive(task.id) then
                n:Say("Say " .. eq.say_link(task.word) .. " when you are ready for the next task.")
            end
            return
        end
    end
    if word == "stop" then
        if c:CanEnterUnderfootPublicZone(489) then eq.task_selector({mission}) end
    elseif word == "hail" then
        n:Say("We can " .. eq.say_link("stop") .. " the hatchlings. Once assigned, say " .. eq.say_link("ready") .. ".")
    end
end

function M.volska_enter(e)
    local c = e.self
    if public(489) and c and c.valid and c:IsTaskActivityActive(304130003,1) then
        public_encounter(c,304130112,data.warden)
    end
end

function M.clockwork_owner_exit(e)
    local c = e.self
    if not public(489) or not c or not c.valid then return end
    local owner = tostring(c:CharacterID())
    for n in eq.get_entity_list():GetNPCList().entries do
        if n.valid and n:GetNPCTypeID() == clockwork and n:GetEntityVariable("t9_owner") == owner then
            n:Depop(false)
        end
    end
end

function M.trade(e)
    return delivery.trade(e)
end

local function encounter_owner(n, radius)
    local char = tonumber(n:GetEntityVariable("t9_owner"))
    if not char or not public(489) then return end
    local c = eq.get_entity_list():GetClientByCharID(char)
    if c and c.valid and (not radius or near(c,n,radius)) then return c end
end

function M.arbiter_say(e)
    local c = encounter_owner(e.self,45)
    if not c or not e.other or e.other:CharacterID() ~= c:CharacterID() or phrase(e) ~= "hail" then return end
    if c:IsTaskActivityActive(304130005,11) then c:UpdateTaskActivity(304130005,11,1) end
    if c:IsTaskActivityActive(304130005,12) then
        for slot,pad in ipairs(data.arbiter_adds) do
            local guard = public_encounter(c,304130111,pad,slot)
            if guard then guard:AddToHateList(c,1) end
        end
        e.self:AddToHateList(c,1)
    end
end

function M.public_kill(e,task,activity)
    local c = encounter_owner(e.self,120)
    if not c or not c:IsTaskActivityActive(task,activity) then return end
    local killer = e.other
    if not killer or not killer.valid then return end
    if killer:IsPet() then killer = killer:GetOwner() end
    if killer and killer.valid and killer:IsClient()
        and killer:CastToClient():CharacterID() == c:CharacterID() then
        c:UpdateTaskActivity(task,activity,1)
    end
end

function M.public_actor_spawn()
    eq.set_timer("public_actor",3000)
end

function M.public_actor_timer(e,task,activity)
    if e.timer ~= "public_actor" then return end
    local c = encounter_owner(e.self)
    if not c or (not c:IsTaskActivityActive(task,activity) and
        not (e.self:GetNPCTypeID() == 304130107 and c:IsTaskActivityActive(task,11))) then
        eq.depop()
        return
    end
    if e.self:GetNPCTypeID() ~= clockwork then return end
    if not clockwork_active(e.self,c) then
        eq.depop()
        return
    end
    local target = c:GetTarget()
    if target and target.valid and target:IsNPC() and (target:GetNPCTypeID() == 489028 or target:GetNPCTypeID() == 489045)
        and near(e.self,target,28) then
        e.self:AddToHateList(target,1)
    end
end

function M.directional_assist(e,type_id)
    if not e.joined or eq.get_zone_id() ~= 489 or eq.get_zone_instance_version() ~= 1
        or eq.get_zone_instance_id() == 0 then return end
    local target = e.other
    if not target or not target.valid then return end
    for n in eq.get_entity_list():GetNPCList().entries do
        if n.valid and n:GetNPCTypeID() == type_id and not n:IsEngaged() and near(n,e.self,28) then
            n:AddToHateList(target,1)
        end
    end
end

function M.bellikos_death(e)
    local killer = e.other
    if not killer or not killer.valid or not killer:IsNPC() or killer:GetNPCTypeID() ~= clockwork then return end
    local c = encounter_owner(killer,120)
    if clockwork_active(killer,c) and c:IsTaskActivityActive(304130005,9) then
        c:UpdateTaskActivity(304130005,9,1)
    end
end

function M.duel_damage(e)
    local n,attacker = e.self,e.other
    local c = encounter_owner(n,120)
    if not c or not c:IsTaskActivityActive(304130004,12) or not c:FindBuff(21962)
        or not attacker or not attacker.valid then return -1 end
    if attacker:IsPet() then attacker = attacker:GetOwner() end
    if not attacker or not attacker.valid or not attacker:IsClient()
        or attacker:CastToClient():CharacterID() ~= c:CharacterID() then return -1 end
    local threshold = math.ceil(n:GetMaxHP() * 0.2)
    if e.damage <= 0 or n:GetHP() - e.damage > threshold then return 0 end
    local slot = c:GetInventory():HasItem(50290,1,InventoryWhere.Personal + InventoryWhere.Cursor)
    if slot < 0 or c:GetItemIDAt(slot) ~= 50290 then return -1 end
    c:DeleteItemInInventory(slot,1,true)
    if c:GetItemIDAt(slot) == 50290 then return -1 end
    n:SetHP(threshold)
    n:SetInvul(true)
    n:WipeHateList()
    c:BuffFadeBySpellID(21962)
    n:Say("Enough! The pack has seen Leathereyes yield.")
    c:UpdateTaskActivity(304130004,12,1)
    return -1
end

local function spawn_stage(c, activity, npc, pads)
    if not c:IsTaskActivityActive(mission,activity) then return end
    local run = c:GetSharedTaskIdentity()
    if not run or not run:match("^[1-9]%d*$") then return end
    local zone = eq.get_zone()
    for i,pad in ipairs(pads) do
        local key = "t9_hatchlings_" .. run .. "_" .. activity .. "_" .. i
        if zone:GetVariable(key) ~= "spawned" then
            local actor = spawn(npc,pad)
            if actor and actor.valid then
                actor:SetEntityVariable("t9_run",run)
                zone:SetVariable(key,"spawned")
            end
        end
    end
end

function M.guide_spawn(e)
    if eq.get_zone_id() == 489 and eq.get_zone_instance_version() == 1 and eq.get_zone_instance_id() > 0
        and e.self:GetSpawnPointID() == 304130300 then eq.set_timer("hatchlings",1500) end
end

function M.guide_timer(e)
    if e.timer ~= "hatchlings" then return end
    for c in eq.get_entity_list():GetClientList().entries do
        if assigned(c) then
            spawn_stage(c,2,304130104,data.hatchlings)
            spawn_stage(c,4,304130105,data.younglings)
            spawn_stage(c,5,304130106,data.deceivers)
            spawn_stage(c,7,304130101,{data.chest})
            return
        end
    end
end

local function archived_member(c)
    local occurrence = c:GetSharedTaskIdentity()
    if not occurrence or not occurrence:match("^[1-9]%d*$") then return false end
    return receipts.read_one([[
        SELECT 1 FROM underfoot_hatchlings_attendance a
        JOIN completed_shared_tasks s ON s.id=a.shared_task_id AND s.task_id=a.task_id
        JOIN completed_shared_task_members m ON m.shared_task_id=s.id AND m.character_id=a.character_id
        WHERE a.shared_task_id=? AND a.task_id=920166 AND a.character_id=?
        AND a.instance_id=? AND s.completion_time>0
    ]], {occurrence,c:CharacterID(),eq.get_zone_instance_id()})
end

function M.guide_say(e)
    local c,n = e.other,e.self
    if eq.get_zone_id() ~= 489 or eq.get_zone_instance_version() ~= 1 or eq.get_zone_instance_id() == 0
        or n:GetSpawnPointID() ~= 304130300 or not c or not c.valid or not near(c,n,45) then return end
    local word = phrase(e)
    if word == "home" and (assigned(c) or archived_member(c)) then
        local p = data.entry
        c:MovePCInstance(489,0,p[1],p[2],p[3],p[4])
        return
    end
    if word ~= "hail" or not assigned(c) then return end
    if c:IsTaskActivityActive(mission,3) then
        c:UpdateTaskActivity(mission,3,1)
        n:Say("The Autarchians took more younglings south toward the lava.")
    elseif c:IsTaskActivityActive(mission,6) then
        c:UpdateTaskActivity(mission,6,1)
        n:Say("The nest is clear. Open the ornate chest before you return " .. eq.say_link("home") .. ".")
    end
end

local function native_opener(e)
    local n,c = e.self,e.other
    if not n or not n.valid or n:GetNPCTypeID() ~= 304130101 or n:GetClass() ~= 62 or
        not c or not c.valid or not c:IsClient() or e.killer_id ~= c:GetID() or
        e.damage ~= 0 or e.skill_id ~= 28 or (e.spell and e.spell.valid) then return end
    c = c:CastToClient()
    if assigned(c) and n:GetEntityVariable("t9_run") == c:GetSharedTaskIdentity()
        and c:IsTaskActivityActive(mission,7) then return c end
end

function M.chest_death(e)
    local c = native_opener(e)
    if not c or e.self:GetID() == 0 then return 1 end
    e.self:SetEntityVariable("t9_open",tostring(e.self:GetID())..":"..c:CharacterID())
    return 0
end

function M.chest_death_complete(e)
    local c,corpse = native_opener(e),e.corpse
    if not c or not corpse or not corpse.valid or e.killed_entity_id == 0 or
        corpse:GetID() ~= e.killed_entity_id or corpse:GetNPCTypeID() ~= 304130101 or
        e.self:GetEntityVariable("t9_open") ~= tostring(e.killed_entity_id)..":"..c:CharacterID() then return end
    e.self:SetEntityVariable("t9_open","")
    e.self:SetEntityVariable("t9_run","")
    c:UpdateTaskActivity(mission,7,1)
end

function M.portal(e, from)
    local door,c = e.door,e.self
    local route = data.portals[from]
    if not public(from) or not door or not door.valid or not c or not c.valid or not near(c,door,35)
        or door:GetDoorDBID() ~= route.db or door:GetDoorID() ~= route.door
        or door:GetDoorName() ~= "OBJ_UNDERFOOT_PORTALDISC" or door:GetOpenType() ~= 57
        or door:GetDestinationZoneName() ~= "NONE" then return 0 end
    if not c:CanEnterUnderfootPublicZone(route.to) then
        c:Message(13,from == 489 and "Earn a Hatchlings victory before entering the Convorteum."
            or "You do not yet have access to Volska's Husk.")
        return 1
    end
    local p = route.pad
    c:MovePCInstance(route.to,0,p[1],p[2],p[3],p[4])
    return 1
end

return M
