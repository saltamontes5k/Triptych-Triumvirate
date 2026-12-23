local data=require("rof2_underfoot_emblem_data")
local admission=require("rof2_underfoot_emblem_admission")
local rt=require("rof2_dodh_raid_runtime")
local read=require("rof2_dodh_scene_receipts").read_one
local M={}
local pull
local serial=0
local heartbeat="underfoot_emblem_heartbeat"
local summon_ability=1

-- Feet-height landings on the same walkable deck as each of Brath's five positions.
local brath_landings={
    {-287.989,-443.589,-294.70126},
    {-317.867,-538.399,-294.70126},
    {-51.395,-577.683,-294.70126},
    {277.055,-432.199,-262.49274},
    {176.507,-455.686,-293.1788},
}

local function receipt(dz,ev)
    return read([[
        SELECT won_at,cache_opened FROM underfoot_emblem_raid_events
        WHERE dz_uuid=? AND template_id=? AND event_id=? AND instance_id=?
    ]],{dz:GetUUID(),data.routes[ev.route].template,ev.id,dz:GetInstanceID()})
end

local function eligible(c,route)
    local dz=rt.scope(c,route)
    return dz and admission.attends(c:CharacterID(),route) and dz or nil
end

local function in_roster(c)
    local dz=eligible(c,pull.route)
    return dz and dz:GetUUID()==pull.dz:GetUUID() and not c:GetGM()
end

local function leave(c,route)
    local p=route.return_point
    c:MovePCInstance(route.zone,0,p[1],p[2],p[3],p[4])
end

local function named(kind,mark)
    for npc in eq.get_entity_list():GetNPCList().entries do
        if npc.valid and npc:GetNPCTypeID()==kind and npc:GetEntityVariable("dodh_raid:occurrence")==mark then
            return npc
        end
    end
end

local function guardian_gate(dz)
    local won=receipt(dz,data.events.guardians)
    if won then return true end
    if won==nil or not dz:HasLockout("Cliknar Hive Guardians Victory") then return false end
    return read([[
        SELECT 1 FROM dynamic_zone_lockouts l
        JOIN underfoot_emblem_raid_victories v ON v.dz_uuid=l.from_expedition_uuid
        JOIN dynamic_zones d ON d.id=l.dynamic_zone_id AND d.leader_id=v.character_id
        WHERE d.id=? AND d.uuid=? AND v.event_id=304132003 AND v.template_id=921215
        AND l.event_name='Cliknar Hive Guardians Victory' AND l.expire_time>NOW() LIMIT 1
    ]],{dz:GetID(),dz:GetUUID()}) and true or false
end

local function recover(dz,ev,won)
    local seconds=tonumber(won[1])+admission.lockout-os.time()
    if seconds<=0 then return end
    local lock=ev.name.." Victory"
    if not dz:HasLockout(lock) then dz:AddLockout(lock,seconds) end
    if ev.key~="guardians" and not dz:HasReplayLockout() then dz:AddReplayLockout(seconds) end
    if tonumber(won[2])~=0 or named(ev.actors.cache,dz:GetUUID()) then return end
    local cache=rt.spawn_owned(ev.actors.cache,ev.pads[3],dz:GetUUID())
    if cache then
        for _=1,ev.emblems do cache:AddItem(88392,1,false) end
    end
end

local function queen_parley(dz)
    local ev=data.events.queen
    if not guardian_gate(dz) or receipt(dz,ev)~=false or named(ev.actors.parley,dz:GetUUID()) then return end
    rt.spawn_owned(ev.actors.parley,ev.pads[1],dz:GetUUID())
end

function M.arrival(e,key)
    local route,c=data.routes[key],e.self
    local dz=eligible(c,route)
    if not dz then leave(c,route); return end
    for _,event in ipairs(route.events) do
        local ev=data.events[event]
        local won=receipt(dz,ev)
        if won then recover(dz,ev,won) end
    end
    if key=="hive" and not pull then queen_parley(dz) end
end

local function owned(id)
    local record=pull.actors[id]
    return record and rt.owned(pull.mark,id,record.kind)
end
local function count(role)
    local n=0
    for _,row in pairs(pull.actors) do if row.role==role then n=n+1 end end
    return n
end
local function remove(id)
    local mob=owned(id)
    pull.actors[id]=nil
    if mob then mob:Depop(false) end
end
local function clear(role)
    for id,row in pairs(pull.actors) do if not role or row.role==role then remove(id) end end
end
local function stop()
    clear()
    eq.stop_timer(heartbeat,pull.guide)
    pull.dz:SetLocked(false)
    pull=nil
end

local function focus()
    return rt.member_target(pull.dz,pull.route,pull.guide)
end

local function nearby(c,p,r)
    return (c:GetX()-p[1])^2+(c:GetY()-p[2])^2+(c:GetZ()-p[3])^2<=r*r
end

local function close_member(npc, radius)
    local point={npc:GetX(),npc:GetY(),npc:GetZ()}
    for c in eq.get_entity_list():GetClientList().entries do
        if in_roster(c) and c:GetHP()>0 and nearby(c,point,radius) and npc:CheckLoS(c) then return c end
    end
end

local function engagement()
    for id,row in pairs(pull.actors) do
        local npc=owned(id)
        if npc and not row.passive and not rt.owner(npc) then
            local home=row.role=="boss" and pull.brath_home or pull.ev.pads[row.pad]
            if not nearby(npc,home,145) then
                npc:WipeHateList()
                npc:GMMove(home[1],home[2],home[3],home[4],true)
            elseif not npc:IsEngaged() then
                local c=close_member(npc,95)
                if c then npc:AddToHateList(c,1) end
            end
        end
    end
end

local function create(label,pad,role,passive,lifetime)
    local id=pull.ev.actors[label]
    local npc=rt.spawn_owned(id,pull.ev.pads[pad],pull.mark)
    if not npc then pull.failed=true; return end
    -- Native hate-summon subtracts model height from these floor-based placements.
    -- Clear just that inherited ability on actors owned by this encounter controller.
    if npc:GetSpecialAbility(summon_ability)==1 then npc:SetSpecialAbility(summon_ability,0) end
    local deadline=lifetime and os.time()+lifetime
    pull.actors[npc:GetID()]={kind=id,role=role,label=label,pad=pad,deadline=deadline,passive=passive}
    local hitter=not passive and close_member(npc,95)
    if hitter then npc:AddToHateList(hitter,1) end
    return npc
end
local function pack(names,pad,role)
    for i,name in ipairs(names) do
        if not create(name,pad+i-1,role) then return end
    end
end


local function save()
    if not pull.winners then
        pull.winners={}
        for c in eq.get_entity_list():GetClientList().entries do
            if in_roster(c) and c:GetHP()>0 then pull.winners[#pull.winners+1]=c:CharacterID() end
        end
        table.sort(pull.winners)
        if #pull.winners==0 then stop(); return end
    end
    local db,statement
    pcall(function()
        db=Database(Database.Default)
        statement=db:prepare("CALL record_underfoot_emblem_raid_event(?,?,?,?,?,?,?)")
        statement:execute({pull.dz:GetID(),pull.dz:GetUUID(),pull.route.template,pull.ev.id,pull.dz:GetInstanceID(),
            #pull.winners,table.concat(pull.winners,",")})
    end)
    if statement then statement:close() end
    if db then db:close() end
    local won=receipt(pull.dz,pull.ev)
    if won then
        local dz,ev=pull.dz,pull.ev
        stop()
        recover(dz,ev,won)
        if ev.key=="guardians" then queen_parley(dz) end
    end
end

local masked_pack={"warrior","shaman","brutale","sapper","excavator","warrior","young","warrior"}
local brath_waves={
    {"captain","avenger","basher","healer","warrior","warrior"},
    {"captain","digger","digger","digger","digger","warden"},
    {"general","avenger","basher","healer","warrior","warrior"},
}
local guardians={"klix","xixyx","klax"}
local pabulums={pab1="raider",pab2="defender",pab3="young_queen",egg="mutant"}
local spell_by_role={ice=16551,arcane=17924,fire=17925,sapper=21706,excavator=21705,destroyer=21714,ooze=21716,brath=16548,captain=17993}

local function brath_move(index)
    local npc=owned(pull.boss)
    if not npc then pull.failed=true; return end
    local p=pull.ev.pads[index]
    npc:GMMove(p[1],p[2],p[3],p[4],true)
    pull.brath_home=p
    pull.brath_landing=brath_landings[index]
    pull.guide:Say("Brath shifts deeper into the quarry.")
end
local function brath_wave(index)
    pull.phase=index
    brath_move(index)
    for n,label in ipairs(brath_waves[index]) do
        local npc=create(label,n+6,"autarch")
        if not npc then return end
        if label=="captain" or label=="general" or label=="warden" then npc:AddItem(44000,1,false) end
    end
end

local function guardian_bosses()
    pull.phase=2
    pull.first_death=nil
    pack(guardians,5,"guard")
end

local function queen_form(phase)
    pull.phase=phase
    pull.queen_due=nil
    local boss=create("queen",4,"boss")
    if not boss then return end
    pull.boss=boss:GetID()
    boss:SetHP(math.floor(boss:GetMaxHP()*({1,0.76,0.36})[phase]))
    pull.queen_phase[phase]=true
    pull.next_pressure=os.time()+30
    pull.next_young=os.time()+110
end

local function start(c,guide,dz,route,ev)
    if pull or dz:GetLeaderName()~=c:GetName() or receipt(dz,ev)~=false then return false end
    serial=serial+1
    local now=os.time()
    pull={guide=guide,dz=dz,route=route,ev=ev,mark=dz:GetUUID()..":"..ev.id..":"..serial,
          actors={},phase=1,kills=0,agr=0,queen_phase={},jelly={},next_pressure=now+25,
          next_spell=now+20,jelly_remaining=6}
    dz:SetLocked(true)
    eq.set_timer(heartbeat,5000,guide)
    if ev.key=="masked" then
        pack(masked_pack,5,"burynai")
    elseif ev.key=="brath" then
        local boss=create("brath",1,"boss")
        if not boss then return end
        pull.boss=boss:GetID()
        rt.protect(boss,true)
        create("trench",6,"trench")
        pull.trench_active=true
        pull.next_banish=now+90
        brath_wave(1)
    elseif ev.key=="guardians" then
        pack({"drone","drone","drone","drone","drone","drone"},5,"drone")
    else
        pack({"young","young","young","young","young","young","young"},5,"young")
        create("pool",15,"pool",true)
        pull.queen_due=now+180
        pull.phase=0
    end
    return true
end

function M.guide(e,key)
    local route,c,guide=data.routes[key],e.other,e.self
    if not rt.actor(guide,{npc=route.guide,spawn=route.guide_spawn}) then return end
    local dz=eligible(c,route)
    if not dz then return end
    local phrase=(e.message or ""):lower()
    if phrase=="leave" then leave(c,route); return end
    if key=="cunning" then guide:Say("Your Emblem has been accepted. Say "..eq.say_link("leave").." to return."); return end
    if pull then
        if pull.ev.key=="brath" and pull.phase==3 and count("autarch")==0 then
            guide:Say("Hand me four Large Chunks of Agranite, one at a time, to break Brath's regeneration.")
        end
        return
    end
    M.arrival({self=c},key)
    if key=="hive" and guardian_gate(dz) then
        guide:Say("Seek the Queen in the lower hive when ready.")
        return
    end
    if phrase=="begin the raid" then
        start(c,guide,dz,route,data.events[route.events[1]])
    else
        guide:Say("The expedition leader may "..eq.say_link("begin the raid")..". Say "..eq.say_link("leave").." to return.")
    end
end

function M.parley(e)
    local route,ev=data.routes.hive,data.events.queen
    local c,actor=e.other,e.self
    local dz=eligible(c,route)
    if not dz or pull or actor:GetNPCTypeID()~=ev.actors.parley
        or actor:GetEntityVariable("dodh_raid:occurrence")~=dz:GetUUID() or not guardian_gate(dz) then return end
    if (e.message or ""):lower()=="face the power" then
        local guide=rt.placed({npc=route.guide,spawn=route.guide_spawn},dz)
        if guide and start(c,guide,dz,route,ev) then actor:Depop(false) end
    else
        actor:Say("Will you "..eq.say_link("face the power").." of the hive?")
    end
end

function M.trade(e)
    local c=e.other
    local exact=pull and pull.ev.key=="brath" and e.self:GetID()==pull.guide:GetID()
        and in_roster(c) and pull.phase==3 and count("autarch")==0 and pull.agr<4
    if exact and e.self:CheckHandin(c,{},{[44000]=1},{}) then
        pull.agr=pull.agr+1
        if pull.agr==4 then
            local boss=owned(pull.boss)
            if boss then
                pull.phase=4
                pull.guide:Say("The Agranite has broken Brath's regeneration.")
                rt.protect(boss,false)
            end
        end
    end
    e.self:ReturnHandinItems(c)
end

function M.spawn(e)
    if e.self:GetNPCTypeID()==304132121 then eq.set_next_hp_event(70)
    elseif e.self:GetNPCTypeID()==304132161 then
        local phase=pull and pull.phase
        if phase and phase<3 then eq.set_next_hp_event(phase==1 and 76 or 36) end
    end
end

function M.hp(e)
    local mob=e.self
    if not pull or mob:GetID()~=pull.boss or not owned(pull.boss) then return end
    if pull.ev.key=="brath" and pull.phase>=4 then
        brath_move(pull.phase)
        if pull.phase==4 then pull.phase=5; eq.set_next_hp_event(40)
        elseif pull.phase==5 then pull.phase=6; pull.next_pressure=os.time()+60 end
    elseif pull.ev.key=="queen" and pull.phase<3 then
        remove(pull.boss)
        pull.boss=nil
        pull.queen_due=os.time()+120
        pull.guide:Say("The Queen has withdrawn. Destroy the remaining young before she returns.")
        pack({"young","young","young"},6,"young")
    end
end

function M.death(e)
    local id=e.killed_entity_id
    local row=pull and pull.actors[id]
    if not row or e.self:GetNPCTypeID()~=row.kind or e.self:GetEntityVariable("dodh_raid:occurrence")~=pull.mark
        or not in_roster(rt.owner(e.other)) then return end
    pull.actors[id]=nil
    local key=pull.ev.key
    if key=="masked" then
        if row.role=="burynai" then
            pull.kills=pull.kills+1
            if pull.phase==1 and pull.kills==8 then
                create("whitecap",13,"ally",true)
                create("gloom",14,"sporali",true)
            end
            if pull.phase==1 and pull.kills>=16 and count("sporali")==0 then
                clear("burynai")
                pull.phase=2
                create("greken",4,"greken")
            elseif pull.phase==3 and pull.kills>=10 then
                clear("burynai")
                pull.phase=4
                create("destroyer",4,"final")
            else
                create(row.label,row.pad,"burynai")
            end
        elseif row.role=="sporali" and count("sporali")==0 and pull.kills>=16 then
            clear("burynai"); pull.phase=2; create("greken",4,"greken")
        elseif row.role=="greken" then
            clear("ooze"); pull.phase=3; pull.kills=0
            pack(masked_pack,5,"burynai")
        elseif row.role=="final" then save() end
    elseif key=="brath" then
        if row.role=="boss" then
            if pull.phase==6 and pull.agr==4 then save() else pull.failed=true end
        elseif row.role=="trench" then
            pull.trench_active=false
        elseif row.role=="autarch" then
            if count("autarch")==0 then
                if pull.phase<3 then brath_wave(pull.phase+1)
                else pull.guide:Say("Take four Large Chunks of Agranite from the Autarch corpses to Targamin.") end
            end
        end
    elseif key=="guardians" then
        if row.role=="drone" and count("drone")==0 then guardian_bosses()
        elseif row.role=="guard" then
            local now=os.time()
            pull.first_death=pull.first_death or now
            if now-pull.first_death>60 then
                clear("guard"); guardian_bosses()
            elseif count("guard")==0 then save() end
        end
    elseif row.role=="boss" then
        if pull.phase==3 then save() else pull.failed=true end
    elseif row.role=="morph" and row.label~="egg" then
        local c=rt.owner(e.other)
        local feedback={pab1=17756,pab2=17754,pab3=17753}
        if c then e.self:SpellFinished(feedback[row.label],c) end
    end
end

local function heal_guardians(ratio)
    for id,row in pairs(pull.actors) do
        if row.role=="guard" then
            local mob=owned(id)
            if mob then mob:SetHP(math.min(mob:GetMaxHP(),mob:GetHP()+math.floor(mob:GetMaxHP()*ratio))) end
        end
    end
end

local function spell_pulse(now)
    if now<pull.next_spell then return end
    pull.next_spell=now+25
    for id,row in pairs(pull.actors) do
        local npc=owned(id)
        local spell=spell_by_role[row.label]
        local target=npc and spell and close_member(npc,110)
        if target then npc:SpellFinished(spell,target) end
    end
end

local function masked_tick(now)
    if now<pull.next_pressure then return end
    pull.next_pressure=now+35
    for id,row in pairs(pull.actors) do
        local whitecap=row.role=="ally" and owned(id)
        if whitecap then
            local point={whitecap:GetX(),whitecap:GetY(),whitecap:GetZ()}
            for c in eq.get_entity_list():GetClientList().entries do
                if in_roster(c) and nearby(c,point,85) then
                    c:SetHP(math.min(c:GetMaxHP(),c:GetHP()+math.floor(c:GetMaxHP()*0.10)))
                end
            end
        end
    end
    if pull.phase==2 then
        for pad=10,13 do create("ooze",pad,"ooze",false,40) end
    elseif pull.phase==1 or pull.phase==3 then
        if count("pet")==0 then create("pet",16,"pet",false,45) end
    end
end

local function brath_summon(now,boss)
    if not boss or pull.agr~=4 or pull.phase<4 or not pull.brath_landing
        or not boss:IsEngaged() or boss:IsCharmed() or boss:GetHPRatio()>97
        or not nearby(boss,pull.brath_home,5) or now<(pull.next_summon or 0) then return end
    local target=boss:GetHateTop()
    if not target or not target.valid or not target:IsClient() or boss:CombatRange(target) then return end
    local c=target:CastToClient()
    if c:GetHP()<=0 or math.abs(c:GetZ()-pull.brath_home[3])>20
        or not nearby(c,pull.brath_home,120) or not in_roster(c) then return end

    pull.next_summon=now+6
    local p=pull.brath_landing
    boss:Say("You will not evade me, "..c:GetName().."!")
    c:GMMove(p[1],p[2],p[3],c:GetHeading(),false)
end

local function brath_tick(now)
    local boss=owned(pull.boss)
    brath_summon(now,boss)
    if now>= (pull.next_banish or now+1) then
        local victim=boss and close_member(boss,90)
        if victim and pull.trench_active then
            local trench=pull.ev.pads[19]
            pull.guide:Say("Brath hurls "..victim:GetName().." into the trench.")
            victim:GMMove(trench[1],trench[2],trench[3],trench[4],false)
        end
        pull.next_banish=now+90
    end
    if pull.phase<6 or now<pull.next_pressure then return end
    pull.next_pressure=now+math.max(20,50-count("shard")*5)
    if count("shard")<9 then pack({"fire","ice","arcane"},12,"shard") end
end

local function guardian_tick(now)
    if pull.phase~=2 then return end
    if pull.first_death and now-pull.first_death>60 then
        clear("guard")
        guardian_bosses()
    end
    if now>=(pull.next_rock or 0) then
        pull.next_rock=now+10
        for id,row in pairs(pull.actors) do
            if row.role=="noxious" then
                local hazard=owned(id)
                local point=pull.ev.pads[row.pad]
                if hazard then
                    for c in eq.get_entity_list():GetClientList().entries do
                        if in_roster(c) and nearby(c,point,13) then c:Damage(hazard,8000,65535,28,false) end
                    end
                end
            end
        end
    end
    if now<pull.next_pressure then return end
    pull.next_pressure=now+45
    create("fertile",9,"fertile",true,25)
    for pad=10,14 do create("noxious",pad,"noxious",true,20) end
    pull.guide:Say("The fertile Sporali is gathering strength. Keep clear of the noxious growths.")
    if count("grub")<10 then
        local grub=create("grub",8,"grub",true,32)
        local point=pull.ev.pads[5]
        if grub then grub:NavigateTo(point[1],point[2],point[3]) end
    end
end

local function queen_tick(now)
    if pull.queen_due and now>=pull.queen_due then
        if pull.phase>0 then
            local target=focus()
            for id,row in pairs(pull.actors) do
                if row.role=="young" then
                    local young=owned(id)
                    if young and target then young:SpellFinished(17423,target) end
                    remove(id)
                end
            end
        end
        queen_form(pull.phase+1)
        return
    end
    if not pull.boss then return end
    if now>=(pull.next_queen_ae or 0) then
        pull.next_queen_ae=now+35
        local boss=owned(pull.boss)
        local t=boss and close_member(boss,135)
        if t then boss:SpellFinished(pull.phase==1 and 17761 or 17759,t) end
    end
    if now>=pull.next_young then
        pull.next_young=now+110
        pack({"young","young","young"},6,"young")
    end
    if now>=pull.next_pressure then
        pull.next_pressure=now+30
        local options={"pab1","pab2","pab3"}
        pull.pabulum=(pull.pabulum or 0)%#options+1
        create(options[pull.pabulum],10,"morph",true,24)
        create("egg",11,"morph",true,32)
        if count("aphid")<4 then create("aphid",16,"aphid",false,100) end
        local boss=owned(pull.boss)
        local t=boss and close_member(boss,140)
        local has_aphid=false
        for id,row in pairs(pull.actors) do
            if row.role=="aphid" then
                local aphid=owned(id)
                if aphid and in_roster(rt.owner(aphid)) then has_aphid=true end
            end
        end
        if not has_aphid and t and now>=(pull.next_control or 0) then
            local control={17758,17763,17765,17764}
            pull.control=(pull.control or 0)%#control+1
            boss:SpellFinished(control[pull.control],t)
            pull.next_control=now+60
        end
    end
    if pull.jelly_remaining>0 then
        local point=pull.ev.pads[15]
        for c in eq.get_entity_list():GetClientList().entries do
            if in_roster(c) and nearby(c,point,13) and not pull.jelly[c:CharacterID()] and c:CountItem(88383)==0 then
                c:SummonItem(88383,1)
                if c:CountItem(88383)==1 then
                    pull.jelly[c:CharacterID()]=true
                    pull.jelly_remaining=pull.jelly_remaining-1
                    if pull.jelly_remaining==0 then clear("pool"); break end
                end
            end
        end
    end
end

local function expire_actors(now)
    local morphs={}
    for id,row in pairs(pull.actors) do
        if row.deadline and now>=row.deadline then
            if owned(id) then
                if row.role=="fertile" then heal_guardians(0.20)
                elseif row.role=="grub" then heal_guardians(0.03)
                elseif row.role=="morph" then
                    if row.label=="egg" then
                        morphs[#morphs+1]=row
                    else
                        for young,record in pairs(pull.actors) do
                            if record.role=="young" and owned(young) then
                                remove(young)
                                morphs[#morphs+1]=row
                                break
                            end
                        end
                    end
                end
            end
            remove(id)
        end
    end
    for _,row in ipairs(morphs) do create(pabulums[row.label],row.pad,"royal") end
end

function M.timer(e)
    if not pull or e.timer~=heartbeat or e.self:GetID()~=pull.guide:GetID() or not rt.in_instance(pull.dz) then return end
    if pull.failed then stop(); return end
    if pull.winners then save(); return end
    local now=os.time()
    if not focus() then
        pull.empty=pull.empty or now
        if now-pull.empty>=60 then stop() end
        return
    end
    pull.empty=nil
    engagement()
    expire_actors(now)
    spell_pulse(now)
    local key=pull.ev.key
    if key=="masked" then masked_tick(now)
    elseif key=="brath" then brath_tick(now)
    elseif key=="guardians" then guardian_tick(now)
    else queen_tick(now) end
end
return M
