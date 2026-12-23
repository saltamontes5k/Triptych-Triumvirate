local data = require("rof2_underfoot_amulet_data")
local admission = require("rof2_underfoot_amulet_admission")
local rt = require("rof2_dodh_raid_runtime")
local read = require("rof2_dodh_scene_receipts").read_one
local M = {}
local active
local generation = 0
local timer = "underfoot_amulet_heartbeat"
local fungal_thresholds = {90,75,60,45,30,15}
local trial_thresholds = {75,50,30}
local elements = {"fire","earth","water","air"}
local craftsmen = {"ore","gem","clay","hide","vine","wood"}
local materials = {
    ore={{47850,5}}, gem={{47853,5}}, clay={{47857,4},{47851,3}},
    hide={{47852,4},{47851,4}}, vine={{47856,5}}, wood={{47854,4},{47855,1}},
}
local intellect_items = {52755,52756,52757,52758,52759,52760,52761,52762,52763,52764,52765,52766}
local recipes={}
local designs={}
for _,recipe in ipairs(data.recipes) do
    recipes[recipe.id]=recipe.output
    designs[recipe.output]=true
end
local portal_keys = {mutze=52767,nene=52768}
local portals = {
    [11]={name="OBJ_LICH_TELEPORT_B",branch="mutze",from={1395.99,-1269.94,22.244},to={937.908,-1405.56,-742.87,0}},
    [17]={name="OBJ_LICH_TELEPORT_E",branch="nene",from={1213.59,-1142.16,30.348},to={1127.71,-1333.94,-742.87,0}},
    [6]={name="OBJ_LICH_TELEPORT_B",from={927.908,-1405.56,-740.864},to={1405.99,-1269.94,22.40,0}},
    [9]={name="OBJ_LICH_TELEPORT_E",from={1117.71,-1333.94,-740.727},to={1223.59,-1142.16,30.40,0}},
}
local cliknar_waves = {
    {"striker","striker","striker","venom","venom","venom"},
    {"shielder","shielder","drone","drone"},
    {"shell","shell","shell","bladeguard","bladeguard","bladeguard"},
}
local phase_spells = {venom=17428,striker=17429,drone=17432,copter=17832,stone=17819,spark=17820,vapor=17820}
local element_adds = {{"ember"},{"stone","dust"},{"surge","surge","surge","surge","surge"},{"spark","vapor"}}

local function local_member(c, route)
    if not c or not c.valid or c:GetGM() or c:GetHP()<=0 then return nil end
    local dz = rt.scope(c,route)
    if dz and admission.attends(c:CharacterID(),route) then return dz end
end

local function member(c)
    local dz = active and local_member(c,active.route)
    return dz and dz:GetUUID()==active.dz:GetUUID()
end

local function near(c,p,r)
    return (c:GetX()-p[1])^2+(c:GetY()-p[2])^2+(c:GetZ()-p[3])^2<=r*r
end

local function point(m)
    return {m:GetX(),m:GetY(),m:GetZ()}
end

local function event_receipt(dz,event)
    return read([[SELECT won_at,cache_opened FROM underfoot_amulet_raid_events
        WHERE dz_uuid=? AND template_id=? AND event_id=? AND instance_id=?]],
        {dz:GetUUID(),data.routes[event.route].template,event.id,dz:GetInstanceID()})
end

local function cache_point(event)
    return (event.points.reward or event.points.yeorick or event.points.staging)[2]
end

local function recover(dz,event,won)
    local remaining = tonumber(won[1])+admission.lockout-os.time()
    if remaining<=0 then return end
    local lock = event.name.." Victory"
    if not dz:HasLockout(lock) then dz:AddLockout(lock,remaining) end
    if event.route~="trials" and not dz:HasReplayLockout() then dz:AddReplayLockout(remaining) end
    dz:SetLootEventByNPCTypeID(event.actors.cache,lock)
    if tonumber(won[2])~=0 then return end
    for npc in eq.get_entity_list():GetNPCList().entries do
        if npc.valid and npc:GetNPCTypeID()==event.actors.cache
            and npc:GetEntityVariable("dodh_raid:occurrence")==dz:GetUUID() then return end
    end
    local cache = rt.spawn_owned(event.actors.cache,cache_point(event),dz:GetUUID())
    if cache then for i=1,event.amulets do cache:AddItem(88393,1,false) end end
end

local function owned(row)
    return row and rt.owned(active.mark,row.id,row.kind)
end

local function clear(row)
    local npc = owned(row)
    if npc then npc:Depop(false) end
    if row then active.actors[row.id]=nil end
end

local function reset()
    if not active then return end
    for _,row in pairs(active.actors) do clear(row) end
    eq.stop_timer(timer,active.guide)
    if active.dz and active.dz.valid then active.dz:SetLocked(false) end
    active = nil
end

local function save()
    if not active.winners then
        local winners={}
        for c in eq.get_entity_list():GetClientList().entries do
            if member(c) then winners[#winners+1]=c:CharacterID() end
        end
        if #winners==0 then reset();return end
        table.sort(winners)
        active.winners=winners
        active.save_until=os.time()+30
    end
    local con, stmt
    pcall(function()
        con=Database(Database.Default)
        stmt=con:prepare("CALL record_underfoot_amulet_raid_event(?,?,?,?,?,?,?)")
        stmt:execute({active.dz:GetID(),active.dz:GetUUID(),active.route.template,active.event.id,
            active.dz:GetInstanceID(),#active.winners,table.concat(active.winners,",")})
    end)
    if stmt then stmt:close() end
    if con then con:close() end
    local won=event_receipt(active.dz,active.event)
    if won then
        local dz,event=active.dz,active.event
        reset()
        recover(dz,event,won)
    end
end

local function create(label,role,p,passive)
    local kind=active.event.actors[label]
    local npc=rt.spawn_owned(kind,p,active.mark)
    if not npc then active.broken=true; return end
    local row={id=npc:GetID(),kind=kind,role=role,label=label,point=p,passive=passive}
    active.actors[row.id]=row
    return npc,row
end

local function any_role(role)
    for _,row in pairs(active.actors) do if row.role==role then return true end end
    return false
end

local function spawn_wave(names,role,pads)
    for i,label in ipairs(names) do create(label,role,pads[i]) end
end

local function countdown_complete()
    local event=active.event.key
    if (event=="deconstruction" and active.wave==3 and not any_role("cliknar") and active.matched==6)
       or (event=="creation" and active.crafted==6 and active.element==5 and active.labor==12) then
        save()
    end
end

local function clockwork()
    local kinds={"copter","skitterer","guardian"}
    local npc=create(kinds[math.random(#kinds)],"clockwork",active.event.points.east[8])
    if npc then npc:AddItem(intellect_items[active.sequence[active.drops]],1,false) end
end

local function laborer()
    local label=craftsmen[(active.labor%6)+1]
    local npc=create(label,"labor",active.event.points.west[8])
    if npc then for _,item in ipairs(materials[label]) do npc:AddItem(item[1],item[2],false) end end
end

local function element()
    local npc,row=create(elements[active.element],"element",active.event.points.east[8])
    if row then
        row.stop_at=trial_thresholds[active.element]
        active.element_actor=row
        active.phase_until=os.time()+180
        active.element_add_due=os.time()+45
    end
    return npc
end

local function patch(index)
    local label=(index-1)%6+1
    local _,row=create("patch"..label,"patch",active.event.points.staging[index+2],true)
    if row then row.color=label end
end

local function release_beetle()
    if not active.ward or active.antidotes<2 or any_role("hatchling") then return end
    local boss=owned(active.boss)
    if not boss then active.broken=true;return end
    active.ward=false
    active.stage=active.stage+1
    rt.protect(boss,false)
    active.guide:Say("The cleansing tonic has stripped the beetle's defenses.")
end

local function boss_penalties(now)
    local boss=owned(active.boss)
    if not boss or now<active.pressure then return end
    active.pressure=now+23
    if active.event.key=="fungal" and boss:IsEngaged() then
        boss:SpellFinished(13096,boss)
    elseif active.event.key=="cunning" then
        local pads=active.event.points.yeorick
        if not any_role("lackey") then
            for i=2,3 do create("minion","lackey",pads[i]) end
        end
    end
end

local function spawn_cunning_keyholder()
    local branch=active.issued_keys%2==0 and "nene" or "mutze"
    local label=branch=="nene" and "monarch_key" or "architect_key"
    local npc,row=create(label,"keyholder",active.event.points[branch][2])
    if not row then return end
    row.branch=branch
    npc:AddItem(portal_keys[branch],1,false)
    active.issued_keys=active.issued_keys+1
    active.next_keyholder=active.issued_keys<24 and active.next_keyholder+25 or nil
end

local function start(c,guide,route,event,dz)
    if active or dz:GetLeaderName()~=c:GetName() or event_receipt(dz,event)~=false
        or admission.active_event(dz,event.id) then return end
    generation=generation+1
    local now=os.time()
    active={guide=guide,route=route,event=event,dz=dz,mark=dz:GetUUID()..":"..event.id..":"..generation,
        actors={},pressure=now+23,started=now,next_announcement=now+60}
    dz:SetLocked(true)
    eq.set_timer(timer,3000,guide)
    if event.key=="cunning" then
        active.deadline=now+900
        active.miners=0
        active.keyed={}
        active.champions={}
        active.issued_keys=0
        active.next_keyholder=now
        active.next_miner=now+55
        for i=1,4 do create(i<=2 and "miner" or "minion",i<=2 and "miner" or "lackey",event.points.staging[i+2]) end
        spawn_cunning_keyholder()
        guide:Say("Defeat the alternating keyholders. Each player needs a matching key to enter a marked portal. Keep the miners from finishing.")
    elseif event.key=="fungal" then
        active.harvested=0
        for i=1,15 do patch(i) end
        create("wizard","camp",event.points.camp[1],true)
        create("scout","camp",event.points.camp[2],true)
        if c:CountItem(51755)==0 then c:SummonItem(51755,1) end
        guide:Say("Equip the tool and use it on a marked patch, or target the patch and say harvest. Bring water and spores here for antidote. To use a potion, target the warded beetle and click it or say apply antidote.")
    elseif event.key=="deconstruction" then
        active.deadline=now+900
        active.wave,active.drops,active.matched=1,1,0
        active.sequence={}
        for i=1,12 do active.sequence[i]=i end
        for i=12,2,-1 do
            local j=math.random(i)
            active.sequence[i],active.sequence[j]=active.sequence[j],active.sequence[i]
        end
        active.materials_earned={}
        spawn_wave(cliknar_waves[1],"cliknar",event.points.west)
        for i=1,6 do
            local pick=active.sequence[i]
            local _,row=create("creation"..pick,"recipient",event.points.east[i],true)
            if row then row.item=intellect_items[pick] end
        end
        clockwork()
        guide:Say("Clear three waves to the west and match six clockwork offerings to their creations in the east.")
    else
        active.deadline=now+900
        active.labor,active.element,active.crafted=0,1,0
        active.turnins={}
        active.combines={}
        create("judge","judge",event.points.west[1],true)
        laborer()
        element()
        guide:Say("Gather materials and submit six finished creations in the west. Resolve the four elements in order in the east.")
    end
end

function M.arrival(e,key)
    local route=data.routes[key]
    local c=e.self
    local dz=local_member(c,route)
    if not dz then
        local p=route.return_point
        c:MovePCInstance(route.zone,0,p[1],p[2],p[3],p[4])
        return
    end
    for _,event_key in ipairs(route.events) do
        local event=data.events[event_key]
        local won=event_receipt(dz,event)
        if won then recover(dz,event,won) end
    end
end

function M.say(e,key)
    local route=data.routes[key]
    local c,npc=e.other,e.self
    local dz=local_member(c,route)
    if not dz then return end
    local phrase=(e.message or ""):lower()
    local kind=npc:GetNPCTypeID()
    if kind==route.guide or (key=="trials" and kind==data.events.creation.actors.guide) then
        if phrase=="leave" then
            local p=route.return_point
            c:MovePCInstance(route.zone,0,p[1],p[2],p[3],p[4])
            return
        end
        if key=="audience" then npc:Say("You have reached the audience vestibule. Say leave to return.");return end
        if key=="fungal" and active and member(c) then
            if phrase=="tool" and c:CountItem(51755)==0 then
                c:SummonItem(51755,1)
                c:Message(15,"Equip the tool in range, primary or secondary before using it on a patch.")
                return
            end
            if phrase=="awaken" and active.harvested==15 and not active.stage then
                local boss,row=create("beetle","terminal",active.event.points.staging[1])
                if boss then active.boss=row;active.stage=1;active.engage_by=os.time()+60 end
                return
            end
        end
        if phrase=="begin" or phrase=="stop" then
            local event_key=key=="trials" and (kind==route.guide and "deconstruction" or "creation") or key
            start(c,npc,route,data.events[event_key],dz)
            return
        end
        npc:Say("Say begin to start your challenge, or leave to return.")
        return
    end
    local row=active and active.actors[npc:GetID()]
    if not row or not owned(row) or not member(c) then return end
    if row.role=="recipient" then
        npc:Say("I accept "..eq.item_link(row.item)..".")
    elseif row.role=="judge" then
        for _,recipe in ipairs(data.recipes) do
            local parts={}
            for _,component in ipairs(recipe.components) do
                parts[#parts+1]=component[2].." x "..eq.item_link(component[1])
            end
            npc:Say(recipe.name..": "..table.concat(parts,", "))
        end
    elseif row.role=="camp" then
        npc:Say("The infection spreads within the southern ring. Forage there, harvest the patches, and bring spores and water to the elder.")
    end
end

function M.trade(e)
    local c,npc=e.other,e.self
    if active and member(c) and not active.winners then
        local row=active.actors[npc:GetID()]
        if active.event.key=="fungal" and npc:GetID()==active.guide:GetID()
            and npc:CheckHandin(c,{},{[51756]=1,[51757]=1},{}) then
            c:SummonItem(51758,1)
        elseif row and owned(row) then
            if row.role=="recipient" and active.materials_earned[row.item]
                and npc:CheckHandin(c,{},{[row.item]=1},{}) then
                active.matched=active.matched+1
                npc:ReturnHandinItems(c)
                clear(row)
                countdown_complete()
                return
            elseif row.role=="judge" and active.labor==12 then
                local crafted=active.combines[c:CharacterID()] or {}
                for item in pairs(designs) do
                    if crafted[item] and not active.turnins[item] and npc:CheckHandin(c,{},{[item]=1},{}) then
                        active.turnins[item]=true
                        active.crafted=active.crafted+1
                        break
                    end
                end
            end
        end
    end
    npc:ReturnHandinItems(c)
    if active and active.event.key=="creation" then countdown_complete() end
end

function M.door(e)
    local c,door=e.self,e.door
    local dz=local_member(c,data.routes.cunning)
    if not dz or not door or not door.valid then return 0 end
    local portal=portals[door:GetDoorID()]
    if not portal or door:GetDoorName()~=portal.name or not near(c,portal.from,15) then return 0 end
    if portal.branch and (not member(c) or not active.keyed[portal.branch] or c:CountItem(portal_keys[portal.branch])==0) then
        c:Message(13,"A key from this chamber's current keyholder is required.")
        return 1
    end
    local p=portal.to
    c:GMMove(p[1],p[2],p[3],c:GetHeading(),false)
    return 1
end

function M.combine_validate(e)
    if not recipes[e.recipe_id] then return 0 end
    if not member(e.self) or active.event.key~="creation" or active.labor~=12 or active.winners then
        e.self:Message(13,"Collect the materials in the active Trial of Creation first.")
        return 1
    end
    return 0
end

function M.combine_success(e)
    local output=recipes[e.recipe_id]
    if not output or M.combine_validate(e)~=0 then return end
    local char=e.self:CharacterID()
    active.combines[char]=active.combines[char] or {}
    active.combines[char][output]=true
end

function M.forage(e)
    local c=e.self
    if member(c) and active.event.key=="fungal" and near(c,active.event.points.staging[1],95)
        and not active.winners then
        local item=math.random(2)==1 and 51756 or 51757
        c:SummonItem(item,1)
    end
end

local function use_fungal_item(c,item_id,slot)
    if not active or active.event.key~="fungal" or active.winners or not member(c) then
        c:Message(13,"You must be in your raid's active Fungal Corruption encounter.")
        return
    end
    if c:GetLevel()<70 then
        c:Message(13,"You must be level 70 to use this raid item.")
        return
    end
    if item_id==51755 and slot~=11 and slot~=13 and slot~=14 then
        c:Message(13,"Equip the harvesting tool in your range, primary or secondary slot.")
        return
    end
    local inst=slot and c:GetInventory():GetItem(slot)
    if not inst or not inst.valid or inst:GetID()~=item_id or inst:GetCharges()==0 then
        c:Message(13,"You do not have a usable raid item in that slot.")
        return
    end
    local target=c:GetTarget()
    local row=target and target.valid and active.actors[target:GetID()]
    if not row or not owned(row) or not near(c,point(target),30) then
        c:Message(13,"Target the correct encounter creature or patch and move within 30 feet.")
        return
    end
    if item_id==51755 and row.role=="patch" then
        local add=create("sporali"..row.color,"sporali",row.point)
        if add then
            add:AddItem(51756,1,false)
            add:AddItem(51757,1,false)
            clear(row)
            c:Message(15,"The patch is harvested. Defeat the awakened Sporali.")
        end
    elseif item_id==51758 and row==active.boss and active.ward and active.antidotes<2 then
        local before=c:CountItem(51758)
        c:DeleteItemInInventory(slot,1,true)
        if c:CountItem(51758)==before-1 then
            active.antidotes=active.antidotes+1
            c:Message(15,"You apply one dose of antidote to the beetle.")
            release_beetle()
        end
    else
        c:Message(13,"That target cannot use the selected raid item right now.")
    end
end

function M.click(e)
    if e.item_id==51755 or e.item_id==51758 then use_fungal_item(e.self,e.item_id,e.slot_id) end
end

function M.fungal_use(e)
    local c=e.self
    local phrase=(e.message or ""):lower()
    if phrase=="harvest" then
        for _,slot in ipairs({11,13,14}) do
            if c:GetItemIDAt(slot)==51755 then
                use_fungal_item(c,51755,slot)
                return
            end
        end
        c:Message(13,"Equip the harvesting tool in your range, primary or secondary slot.")
    elseif phrase=="apply antidote" then
        -- Search personal carried inventory, including bags.
        local slot=c:GetInventory():HasItem(51758,1,2)
        use_fungal_item(c,51758,slot>=0 and slot or nil)
    end
end

function M.damage(e)
    local row=active and active.actors[e.self:GetID()]
    if not row or not owned(row) or not member(rt.owner(e.other)) or row.passive or active.winners then return -1 end
    if row==active.retiring then return -1 end
    local threshold=row.stop_at
    if row==active.boss and active.event.key=="fungal" then
        if active.ward then return -1 end
        threshold=fungal_thresholds[active.stage]
        active.engaged=true
    end
    local max_hp=e.self:GetMaxHP()
    if threshold then
        local floor=math.floor(max_hp*threshold/100)
        local gap=e.self:GetHP()-floor
        if e.damage>=gap then
            if row==active.boss then
                active.ward=true
                active.antidotes=0
                rt.protect(e.self,true)
                local names={"sleepy","sleepy","stumbling","stumbling","dizzy","dizzy","dizzy"}
                for i,label in ipairs(names) do
                    local npc=create(label,"hatchling",active.event.points.staging[i+2])
                    if npc and i<3 then npc:AddItem(51756,1,false);npc:AddItem(51757,1,false) end
                end
                active.guide:Say("Destroy the hatchlings and apply two antidotes to the beetle.")
            elseif os.time()>=active.phase_until and not any_role("element_add") then
                active.retiring=row
            end
            return gap>0 and gap or -1
        end
    end
    return 0
end

function M.death(e)
    local row=active and active.actors[e.killed_entity_id or e.self:GetID()]
    if not row or row.kind~=e.self:GetNPCTypeID()
        or e.self:GetEntityVariable("dodh_raid:occurrence")~=active.mark
        or not member(rt.owner(e.other)) then return end
    active.actors[row.id]=nil
    local key, role = active.event.key,row.role
    if key=="cunning" then
        if role=="keyholder" and not active.keyed[row.branch] then
            active.keyed[row.branch]=true
            create(row.branch,"champion",active.event.points[row.branch.."_chamber"][2])
        elseif role=="champion" then
            active.champions[row.label]=true
            if active.champions.mutze and active.champions.nene then
                local _,boss=create("yeorick","terminal",active.event.points.yeorick[1])
                active.boss=boss
            end
        elseif role=="terminal" and row==active.boss and active.champions.mutze and active.champions.nene then save() end
    elseif key=="fungal" then
        if role=="sporali" then
            active.harvested=active.harvested+1
            if active.harvested==15 then active.guide:Say("The source is exposed. Say awaken when ready.") end
        elseif role=="hatchling" then release_beetle()
        elseif role=="terminal" and row==active.boss and active.stage==7 and not active.ward then save() end
    elseif key=="deconstruction" then
        if role=="clockwork" then
            active.materials_earned[intellect_items[active.sequence[active.drops]]]=true
            active.drops=active.drops+1
            if active.drops<=12 and active.matched<6 then clockwork() end
        elseif role=="cliknar" and not any_role("cliknar") and active.wave<3 then
            active.wave_wait=active.started+(active.wave==1 and 300 or 420)
        end
        countdown_complete()
    elseif key=="creation" then
        if role=="labor" then
            active.labor=active.labor+1
            if active.labor<12 then laborer() end
        elseif role=="element" and row==active.element_actor and active.element==4 then
            active.element=5
        end
        countdown_complete()
    end
end

function M.timer(e)
    if not active or e.timer~=timer or e.self:GetID()~=active.guide:GetID() or not rt.in_instance(active.dz) then return end
    local now=os.time()
    if active.broken or (active.deadline and now>=active.deadline) or (active.save_until and now>=active.save_until)
        or (active.engage_by and now>=active.engage_by and not active.engaged) then reset();return end
    if active.winners then save();return end
    local found=false
    for c in eq.get_entity_list():GetClientList().entries do if member(c) then found=true;break end end
    if not found then
        active.empty_since=active.empty_since or now
        if now-active.empty_since>=60 then reset() end
        return
    end
    active.empty_since=nil
    if active.next_keyholder and now>=active.next_keyholder then spawn_cunning_keyholder() end
    if active.wave_wait and now>=active.wave_wait then
        active.wave_wait=nil
        active.wave=active.wave+1
        spawn_wave(cliknar_waves[active.wave],"cliknar",active.event.points.west)
    end
    if active.event.key=="creation" and active.element<5 then
        local prime=owned(active.element_actor)
        local threshold=trial_thresholds[active.element]
        if prime and threshold and now>=active.phase_until and not any_role("element_add")
            and prime:GetHP()<=math.floor(prime:GetMaxHP()*threshold/100) then
            active.retiring=active.element_actor
        elseif now>=active.element_add_due and not any_role("element_add") then
            for i,label in ipairs(element_adds[active.element]) do
                create(label,"element_add",active.event.points.east[i+8])
            end
            active.element_add_due=now+60
        end
    end
    if active.retiring then
        clear(active.retiring)
        active.retiring=nil
        active.element=active.element+1
        element()
    end
    if active.next_miner and now>=active.next_miner and not active.boss then
        if any_role("miner") then active.miners=active.miners+1 end
        if active.miners>=15 then reset();return end
        create("miner","miner",active.event.points.staging[4])
        active.next_miner=now+55
    end
    if active.deadline and now>=active.next_announcement then
        active.guide:Say(string.format("%d minutes remain.",math.ceil((active.deadline-now)/60)))
        active.next_announcement=now+60
    end
    local spawn_goo=false
    for _,row in pairs(active.actors) do
        local npc=owned(row)
        if npc and not row.passive and not npc:IsEngaged() then
            for c in eq.get_entity_list():GetClientList().entries do
                if member(c) and near(c,point(npc),35) and npc:CheckLoS(c) then npc:AddToHateList(c,1);break end
            end
        elseif npc and not row.passive and not near(npc,row.point,120) then
            npc:WipeHateList()
            npc:GMMove(row.point[1],row.point[2],row.point[3],row.point[4],true)
        end
        if npc and row.role=="goo" then
            if now>=row.lifetime then clear(row)
            elseif not row.applied then
                for c in eq.get_entity_list():GetClientList().entries do
                    if member(c) and near(c,row.point,12) then
                        npc:SpellFinished(17922,c)
                        row.applied=true
                        break
                    end
                end
            end
        elseif npc and npc:IsEngaged() and not row.passive and now>=(row.next_ability or active.started+15) then
            local target=npc:GetHateTop()
            local c=rt.owner(target)
            if member(c) and near(c,point(npc),60) and npc:CheckLoS(c) then
                if row.label=="guardian" and not any_role("goo") then
                    spawn_goo=true
                elseif row.role=="sporali" then
                    npc:SpellFinished(13368,c)
                elseif row.label=="shielder" then
                    for _,ally in pairs(active.actors) do
                        local hurt=ally.role=="cliknar" and ally.id~=row.id and owned(ally)
                        if hurt and hurt:GetHPRatio()<90 and near(hurt,point(npc),60) then
                            npc:SpellFinished(6974,hurt)
                            break
                        end
                    end
                elseif phase_spells[row.label] then
                    npc:SpellFinished(phase_spells[row.label],c)
                end
                row.next_ability=now+30
            end
        end
    end
    if spawn_goo then
        local _,goo=create("goo","goo",active.event.points.east[10],true)
        if goo then goo.lifetime=now+22 end
    end
    boss_penalties(now)
end

return M
