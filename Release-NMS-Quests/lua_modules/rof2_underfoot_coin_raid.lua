local raids = require("rof2_underfoot_coin_data")
local admission = require("rof2_underfoot_coin_admission")
local runtime = require("rof2_dodh_raid_runtime")
local read = require("rof2_dodh_scene_receipts").read_one
local M = {}
local timer_name = "brell_raid_heartbeat"
local undying_rune = "underfoot_undying_rune"
local breed_spells = {16484,16480}
local pull
local parley_seen = {}
local serial = 0

local function victory(dz, spec)
    return read([[
        SELECT won_at, cache_opened FROM underfoot_brell_raid_events
        WHERE dz_uuid=? AND template_id=? AND event_id=? AND instance_id=?
    ]], {dz:GetUUID(), spec.template, spec.event, dz:GetInstanceID()})
end

local function recover(dz, spec, won)
    local remaining = tonumber(won[1]) + admission.lockout - os.time()
    if remaining <= 0 then return end
    if not dz:HasLockout("Victory") then dz:AddLockout("Victory", remaining) end
    if not dz:HasReplayLockout() then dz:AddReplayLockout(remaining) end
    if tonumber(won[2]) ~= 0 then return end
    local existing_cache, kronk = false, false
    for npc in eq.get_entity_list():GetNPCList().entries do
        if npc.valid and npc:GetNPCTypeID()==spec.cache then existing_cache=true end
        if npc.valid and spec.actors.a31 and npc:GetNPCTypeID()==spec.actors.a31 then kronk=true end
    end
    if spec.actors.a31 and not kronk then
        runtime.spawn_owned(spec.actors.a31, spec.pads[20], dz:GetUUID())
    end
    if existing_cache then return end
    local cache = runtime.spawn_owned(spec.cache, spec.pads[3], dz:GetUUID())
    if cache then
        for _ = 1, 9 do cache:AddItem(88391,1,false) end
    end
end

local function leave(client, spec)
    local p = spec.return_point
    client:MovePCInstance(spec.zone, 0, p[1],p[2],p[3],p[4])
end

function M.arrival(e, key)
    local spec, client = raids[key], e.self
    local dz = runtime.scope(client, spec)
    if not dz or not admission.attends(client:CharacterID(), spec) then
        leave(client, spec)
        return
    end
    if spec.event == 0 then return end
    local won = victory(dz, spec)
    if won then recover(dz, spec, won)
    elseif won==false and key=="unburrowing" and not pull then
        for actor in eq.get_entity_list():GetNPCList().entries do
            if actor.valid and actor:GetNPCTypeID()==spec.actors.a41 then return end
        end
        runtime.spawn_owned(spec.actors.a41,spec.pads[27],dz:GetUUID())
    end
end

local function exact_actor(npc, id)
    return pull and npc.valid and pull.actors[id or npc:GetID()] == npc:GetNPCTypeID()
        and npc:GetEntityVariable("dodh_raid:occurrence")==pull.mark and runtime.in_instance(pull.dz)
end

local function cleanup()
    if pull.marker and pull.marker.valid then pull.marker:Depop(false) end
    if pull.martyr and pull.martyr.valid then pull.martyr:Depop(false) end
    if pull.shade_runner and pull.shade_runner.valid then pull.shade_runner:Depop(false) end
    for _, whelp in ipairs(pull.submerged or {}) do
        if whelp.valid then whelp:Depop(false) end
    end
    for id in pairs(pull.messengers or {}) do
        local messenger=runtime.owned(pull.mark,id,pull.spec.actors.a32)
        if messenger then messenger:Depop(false) end
    end
    for id, kind in pairs(pull.actors) do
        local npc = runtime.owned(pull.mark, id, kind)
        if npc then npc:Depop(false) end
    end
    eq.stop_timer(timer_name, pull.guide)
    pull.dz:SetLocked(false)
    pull = nil
end

local function target()
    return runtime.member_target(pull.dz, pull.spec, pull.guide)
end

local function create(kind, index, no_aggro)
    local npc = runtime.spawn_owned(kind, pull.spec.pads[index], pull.mark)
    if not npc then cleanup(); return end
    pull.actors[npc:GetID()] = kind
    local client = target()
    if client and not no_aggro then npc:AddToHateList(client, 1) end
    return npc
end

local function spawn_many(kinds, pad)
    for index, kind in ipairs(kinds) do
        if not create(kind, pad+index-1) then return false end
    end
    return true
end

local function physical_members()
    local output = {}
    for client in eq.get_entity_list():GetClientList().entries do
        local dz = runtime.scope(client, pull.spec)
        if dz and dz:GetUUID()==pull.dz:GetUUID() and client:GetHP()>0 and not client:GetGM() then
            output[#output+1] = client:CharacterID()
        end
    end
    table.sort(output)
    return output
end

local function finalize()
    if not pull.winners then pull.winners = physical_members() end
    if #pull.winners == 0 then cleanup(); return end
    local db, stmt
    pcall(function()
        db = Database(Database.Default)
        stmt = db:prepare("CALL record_underfoot_brell_raid_event(?,?,?,?,?,?,?)")
        stmt:execute({pull.dz:GetID(),pull.dz:GetUUID(),pull.spec.template,pull.spec.event,
            pull.dz:GetInstanceID(),#pull.winners,table.concat(pull.winners,",")})
    end)
    if stmt then stmt:close() end
    if db then db:close() end
    local won = victory(pull.dz, pull.spec)
    if won then
        local dz, spec = pull.dz, pull.spec
        cleanup()
        recover(dz, spec, won)
    end
end

local function fippy_phase(next_phase)
    local spec = pull.spec
    local kinds = {spec.actors.a1, spec.actors.a5, spec.actors.a6, spec.actors.a7, spec.actors.a8}
    local health = {100,80,60,40,20}
    pull.phase = next_phase
    pull.next_adds = next_phase>=4 and os.time()+35 or nil
    pull.next_runner = next_phase==5 and os.time()+20 or nil
    pull.shade_deadline = nil
    local boss = create(kinds[next_phase], 4, next_phase==2)
    if not boss then return end
    pull.boss = boss:GetID()
    if next_phase==2 then
        boss:SetEntityVariable(undying_rune,"1")
        boss:SpellFinished(21728,boss)
        local hitter=target()
        if hitter then boss:AddToHateList(hitter,1) end
        pull.guide:Say("The Undying's rune must be broken. Use the essence from a shade, then strike him until its rebuke triggers.")
    end
    pull.next_spell=os.time()+20
    local survivors=0
    for id,kind in pairs(pull.actors) do
        if id~=pull.boss and kind==spec.actors.a2 then survivors=survivors+1 end
    end
    boss:SetHP(math.floor(boss:GetMaxHP()*math.min(100,health[next_phase]+survivors*2)/100))
    if survivors>0 then pull.guide:Say("The surviving shades restore some of Fippy's strength.") end
    pull.guide:Say("Fippy returns in a new form. Keep the shades away from him.")
end

local function beast_guards(boss, offset)
    local point = pull.spec.pads[offset]
    boss:GMMove(point[1],point[2],point[3],point[4],true)
    runtime.protect(boss, true)
    local kind = pull.spec.actors.a2
    return spawn_many({kind,kind,kind,kind}, offset+1)
end

function M.hp(e)
    local boss = e.self
    if not exact_actor(boss) or pull.boss ~= boss:GetID() or boss:GetEntityVariable(undying_rune)=="1" then return end
    if pull.key=="fippy" and pull.phase < 5 then
        local a = pull.spec.actors
        pull.actors[pull.boss] = nil
        pull.boss = nil
        boss:Depop(false)
        pull.shade_deadline=os.time()+120
        pull.guide:Say("Fippy fades. Defeat the shades before he returns.")
        local size=pull.phase==1 and 15 or 8
        for i=1,size do
            local shade=create(i%5==0 and a.a9 or a.a2,4+i)
            if not shade then return end
            if pull.phase==1 then shade:AddItem(17566,1,false) end
        end
    elseif pull.key=="beast" then
        if pull.phase==1 then
            pull.phase=2
            pull.second_bank_at=os.time()+120
            eq.set_next_hp_event(43)
            pull.guide:Say("Grunkuck retreats and her young shield her.")
            beast_guards(boss, 5)
        elseif pull.phase==3 then
            pull.phase=4
            local mate = create(pull.spec.actors.a4, 15)
            if not mate then return end
            mate:SetHP(math.floor(mate:GetMaxHP()*0.60))
            boss:SetHP(math.floor(boss:GetMaxHP()*0.80))
            pull.guide:Say("Kelmuck is sharing his strength with Grunkuck.")
            for _,whelp in ipairs(pull.submerged) do
                if whelp.valid then whelp:Depop(false) end
            end
            pull.submerged={}
            for index=16,19 do
                if not create(pull.spec.actors.a5,index) then return end
            end
            local undergrown=pull.spec.actors.a6
            for index=20,23 do
                local whelp_actor=create(undergrown,index)
                if not whelp_actor then return end
                pull.hunger[whelp_actor:GetID()]=os.time()+15
            end
        end
    end
end

function M.spawn(e)
    local kind = e.self:GetNPCTypeID()
    local fippy, beast = raids.fippy.actors, raids.beast.actors
    local threshold = ({
        [fippy.a1]=80, [fippy.a5]=60, [fippy.a6]=40, [fippy.a7]=20, [beast.a1]=70,
    })[kind]
    if threshold then eq.set_next_hp_event(threshold) end
end

local function count_actors(kind)
    local count = 0
    for _, present in pairs(pull.actors) do
        if not kind or kind==present then count=count+1 end
    end
    return count
end

function M.death(e)
    if pull and pull.messengers and pull.messengers[e.killed_entity_id] then
        pull.messengers[e.killed_entity_id]=nil
        return
    end
    if not exact_actor(e.self, e.killed_entity_id) then return end
    local id = e.killed_entity_id
    local killer = runtime.owner(e.other)
    local dz = runtime.scope(killer,pull.spec)
    if not dz or dz:GetUUID()~=pull.dz:GetUUID() or killer:GetGM() then return end
    pull.actors[id] = nil
    pull.hunger[id]=nil
    local a = pull.spec.actors
    if pull.key=="fippy" then
        if id==pull.boss then
            if pull.phase<5 then cleanup(); return end
            finalize()
        elseif not pull.boss and count_actors()==0 then
            fippy_phase(pull.phase+1)
        end
    elseif pull.key=="unburrowing" then
        if pull.wave==8 and count_actors()==0 then
            pull.awaiting_charge = true
            pull.guide:Say("The last Cliknar has fallen. Ask Wargis for the " .. eq.say_link("barrel") .. ".")
        end
    elseif pull.key=="beast" then
        if id==pull.boss and pull.phase<4 then cleanup(); return end
        if (pull.phase==2 or pull.phase==3) and count_actors(a.a2)==0 then
            local boss = runtime.owned(pull.mark, pull.boss, a.a1)
            if not boss then cleanup(); return end
            if pull.second_bank then
                pull.phase=3
                runtime.protect(boss, false)
            end
        elseif pull.phase==4 and count_actors(a.a1)==0 and count_actors(a.a4)==0 then
            finalize()
        end
    end
end

local wave_offsets = {0,135,275,475,695,815,1095,1295}
local function unburrow_wave()
    pull.wave = pull.wave + 1
    local wave, a = pull.wave, pull.spec.actors
    if wave <= 6 then
        pull.guide:Say("Cliknar wave " .. wave .. " is emerging.")
        local kinds={
            {a.a2,a.a2,a.a40,a.a33,a.a3,a.a33},
            {a.a34,a.a2,a.a2,a.a40,a.a33,a.a3,a.a3},
            {a.a34,a.a34,a.a2,a.a40,a.a33,a.a33,a.a3},
            {a.a35,a.a35,a.a36,a.a37,a.a37,a.a36},
            {a.a38,a.a38,a.a38,a.a39,a.a39,a.a38,a.a39},
            {a.a38,a.a38,a.a38,a.a38,a.a38,a.a38},
        }
        return spawn_many(kinds[wave],wave%2==0 and 11 or 5)
    elseif wave==7 then
        pull.guide:Say("Three Magrix and their mutabeetles are entering the chamber.")
        return spawn_many({a.a4,a.a5,a.a6,a.a7,a.a7,a.a7}, 11)
    end
    pull.guide:Say("Protauris Sithirhin has entered the fight.")
    return create(a.a1, 4)
end

function M.timer(e)
    if e.timer~=timer_name or not pull or e.self:GetID()~=pull.guide:GetID()
        or not runtime.in_instance(pull.dz) then return end
    if pull.winners or (pull.blast_at and os.time()>=pull.blast_at) then
        finalize()
        return
    end
    local now = os.time()
    if not target() then
        pull.empty_since = pull.empty_since or now
        if now-pull.empty_since>45 then cleanup() end
        return
    end
    pull.empty_since=nil
    if pull.key=="fippy" then
        local a=pull.spec.actors
        if pull.next_runner and now>=pull.next_runner then
            local boss=runtime.owned(pull.mark,pull.boss,a.a8)
            if not boss then cleanup(); return end
            local runner=pull.shade_runner
            if runner and runner.valid then
                local dx,dy=runner:GetX()-boss:GetX(),runner:GetY()-boss:GetY()
                if dx*dx+dy*dy<196 then
                    boss:SetHP(math.min(boss:GetMaxHP(),boss:GetHP()+math.floor(boss:GetMaxHP()*0.06)))
                    pull.guide:Say("A shade reaches Fippy and restores some of his health.")
                end
                runner:Depop(false)
                pull.shade_runner=nil
                pull.next_runner=now+12
            else
                pull.shade_runner=runtime.spawn_owned(a.a2,pull.spec.pads[19],pull.mark)
                if pull.shade_runner then pull.shade_runner:NavigateTo(boss:GetX(),boss:GetY(),boss:GetZ()) end
                pull.next_runner=now+16
            end
        end
        if pull.boss and now>=pull.next_spell then
            pull.next_spell=now+24
            local focus=target()
            local caster=runtime.owned(pull.mark,pull.boss)
            local spells={20171,20190,20192,20198,20199}
            if caster and focus then
                local selected=spells[pull.phase]
                if pull.phase==4 then
                    pull.charm_next=not pull.charm_next
                    if pull.charm_next then selected=21769 end
                end
                caster:SpellFinished(selected,focus)
            end
        end
        if not pull.boss and pull.shade_deadline and now>=pull.shade_deadline then
            fippy_phase(pull.phase+1)
            return
        end
        if pull.boss and pull.next_adds and now>=pull.next_adds then
            pull.next_adds=now+45
            local a=pull.spec.actors
            if count_actors(a.a3)+count_actors(a.a60)<8 then
                if not spawn_many({a.a3,a.a60,a.a60,a.a3},20) then return end
                if not pull.martyr or not pull.martyr.valid then
                    pull.martyr=runtime.spawn_owned(a.a61,pull.spec.pads[24],pull.mark)
                    pull.guide:Say("A sabertooth martyr watches the battle.")
                end
            end
            return
        end
    end
    if pull.key=="unburrowing" and pull.wave<8 and now-pull.started>=wave_offsets[pull.wave+1] then
        unburrow_wave()
        return
    end
    if pull.key=="unburrowing" and not pull.awaiting_charge then
        if pull.messenger_count<5 and now-pull.started>=90+pull.messenger_count*165 then
            local origin,destination=pull.spec.pads[22],pull.spec.pads[17]
            local messenger=runtime.spawn_owned(pull.spec.actors.a32,origin,pull.mark)
            if messenger then
                pull.messenger_count=pull.messenger_count+1
                pull.messengers[messenger:GetID()]=now+45
                messenger:AddItem(88384,1,false)
                messenger:NavigateTo(destination[1],destination[2],destination[3])
            end
        end
        for id,deadline in pairs(pull.messengers) do
            local runner=runtime.owned(pull.mark,id,pull.spec.actors.a32)
            if not runner or now>=deadline then
                if runner then runner:Depop(false) end
                pull.messengers[id]=nil
            end
        end
    end
    if pull.key=="beast" and pull.phase==2 and not pull.second_bank and now>=pull.second_bank_at then
        local boss=runtime.owned(pull.mark,pull.boss,pull.spec.actors.a1)
        if not boss then cleanup(); return end
        pull.second_bank=true
        pull.guide:Say("Grunkuck moves to the northwest bank. Clear her second brood.")
        beast_guards(boss,10)
        return
    end
    if pull.key=="beast" and pull.phase==4 then
        for id,deadline in pairs(pull.hunger) do
            local whelp=runtime.owned(pull.mark,id,pull.spec.actors.a6)
            if not whelp then
                pull.hunger[id]=nil
            elseif now>=deadline then
                local focus=whelp:GetHateTop()
                local reaches = focus and focus.valid and (whelp:GetX()-focus:GetX())^2+(whelp:GetY()-focus:GetY())^2+(whelp:GetZ()-focus:GetZ())^2<=144
                if reaches then
                    pull.hunger[id]=now+15
                else
                    local health=whelp:GetHP()-math.floor(whelp:GetMaxHP()*0.25)
                    if health>0 then whelp:SetHP(health)
                    else whelp:Depop(false); pull.hunger[id]=nil; pull.actors[id]=nil end
                end
            end
        end
    end
    if pull.key=="beast" and pull.phase==1 then
        local focus=runtime.owner(target())
        if focus then
            for _,whelp in ipairs(pull.submerged) do
                if whelp.valid and (whelp:GetX()-focus:GetX())^2+(whelp:GetY()-focus:GetY())^2<225
                    and math.abs(whelp:GetZ()-focus:GetZ())<30 then whelp:AddToHateList(focus,1) end
            end
        end
    end
    if pull.key=="beast" and pull.phase==1 and now>=pull.toss_at then
        local hitter=runtime.owner(target())
        if hitter and runtime.scope(hitter,pull.spec) then
            local water=pull.spec.pads[16+math.random(0,3)]
            pull.guide:Say(hitter:GetName() .. " was thrown into the lake. Swim out of reach of Grunkuck's young.")
            hitter:GMMove(water[1],water[2],water[3]+12,water[4],false)
        end
        pull.toss_at=now+55
    end
    if pull.key=="beast" and pull.boss and now>=pull.pulse then
        local boss = runtime.owned(pull.mark,pull.boss,pull.spec.actors.a1)
        if boss and pull.warned then
            local victim = eq.get_entity_list():GetClientByID(pull.warned)
            if victim.valid and runtime.scope(victim,pull.spec) then boss:SpellFinished(breed_spells[pull.warning_index],victim) end
            pull.warned=nil
            pull.pulse=now+32
        elseif boss then
            local members = {}
            for client in eq.get_entity_list():GetClientList().entries do
                local dz=runtime.scope(client,pull.spec)
                if dz and dz:GetUUID()==pull.dz:GetUUID() and client:GetHP()>0 and not client:GetGM() then
                    members[#members+1]=client
                end
            end
            local victim = #members>0 and members[math.random(#members)]
            if victim then
                pull.warned=victim:GetID()
                pull.warning_index=(pull.warning_index or 0)%2+1
                pull.guide:Say(victim:GetName() .. ", step away from your raid. Grunkuck is drawing power.")
                pull.pulse=now+15
            end
        end
    end
end

local function start(dz,guide,spec,key)
    serial=serial+1
    pull={key=key,spec=spec,dz=dz,guide=guide,actors={},phase=1,wave=0,started=os.time(),
          pulse=os.time()+20,toss_at=os.time()+50,submerged={},mark=dz:GetUUID()..":"..serial,
          hunger={},messengers={},messenger_count=0}
    dz:SetLocked(true)
    eq.set_timer(timer_name,5000,guide)
    if key=="fippy" then
        fippy_phase(1)
    elseif key=="unburrowing" then
        unburrow_wave()
    else
        local boss=create(spec.actors.a1,4)
        if not boss then return end
        pull.boss=boss:GetID()
        for index=16,19 do
            local whelp=runtime.spawn_owned(spec.actors.a7,spec.pads[index],pull.mark)
            if whelp then
                whelp:SetSpecialAbility(35,1)
                pull.submerged[#pull.submerged+1]=whelp
            end
        end
    end
end

function M.guide(e, key)
    local spec, guide, client = raids[key], e.self, e.other
    if not runtime.actor(guide,{npc=spec.guide,spawn=spec.guide_spawn}) then return end
    local dz = runtime.scope(client,spec)
    if not dz or not admission.attends(client:CharacterID(),spec) then return end
    local phrase = (e.message or ""):lower()
    if phrase=="leave" then leave(client,spec); return end
    if spec.event==0 then
        guide:Say("Your Coin of Brell has been accepted. The expedition entrance is secure. Say " .. eq.say_link("leave") .. " to return.")
        return
    end
    local won = victory(dz,spec)
    if won then recover(dz,spec,won); guide:Say("Speak " .. eq.say_link("leave") .. " to return."); return end
    if won==nil then return end
    if pull and pull.awaiting_charge and phrase=="barrel" then
        guide:Say("Speak with Wargis near the mound for the barrel.")
        return
    end
    if pull then return end
    if phrase~="begin the raid" or dz:GetLeaderName()~=client:GetName() then
        guide:Say("Your expedition leader may " .. eq.say_link("begin the raid") .. ". Say " .. eq.say_link("leave") .. " to return.")
        return
    end
    if key=="unburrowing" then
        M.arrival({self=client},key)
        guide:Say("Challenge Protauris near the far side of the mound.")
        return
    end
    start(dz,guide,spec,key)
end

function M.parley(e)
    local key,spec = "unburrowing",raids.unburrowing
    local client,actor=e.other,e.self
    local dz=runtime.scope(client,spec)
    if not dz or actor:GetNPCTypeID()~=spec.actors.a41 or
        actor:GetEntityVariable("dodh_raid:occurrence")~=dz:GetUUID() or pull then return end
    local phrase=(e.message or ""):lower()
    local character=client:CharacterID()
    local marker=dz:GetUUID()..":"..character
    if (phrase=="hope" or phrase=="we do hope") and parley_seen[marker]
        and dz:GetLeaderName()==client:GetName() and victory(dz,spec)==false then
        local guide=runtime.placed({npc=spec.guide,spawn=spec.guide_spawn},dz)
        if not guide then return end
        actor:Depop(false)
        parley_seen={}
        start(dz,guide,spec,key)
    else
        parley_seen[marker]=true
        actor:Say("The queen claims these caverns. Do you still " .. eq.say_link("hope") .. " to stop her?")
    end
end

function M.wargis(e)
    local spec=raids.unburrowing
    local guide,client=e.self,e.other
    if not runtime.actor(guide,{npc=spec.actors.a30,spawn=304131304}) then return end
    local dz=runtime.scope(client,spec)
    if not dz then return end
    local phrase=(e.message or ""):lower()
    if phrase=="leave" then leave(client,spec); return end
    if pull and pull.awaiting_charge and not pull.blast_at and pull.dz:GetUUID()==dz:GetUUID()
        and phrase=="barrel" then
        if pull.charge_holder and pull.charge_holder~=client:CharacterID() then
            guide:Say("One of your party already has the barrel.")
            return
        end
        if client:CountItem(43599)==0 then client:SummonItem(43599,1) end
        if client:CountItem(43599)==1 then
            pull.charge_holder=client:CharacterID()
            local point=spec.pads[17]
            guide:Say(("Set the barrel at the tunnel marker near /loc %.1f, %.1f, then stand clear."):format(point[2],point[1]))
        end
        return
    end
    guide:Say("After the defenders fall, ask for the " .. eq.say_link("barrel") .. ".")
end

function M.barrel(e)
    if e.item_id~=43599 then return 0 end
    local client = e.self
    if not pull or pull.key~="unburrowing" or not pull.awaiting_charge or pull.blast_at
        or pull.charge_holder~=client:CharacterID() or client:GetGM()
        or pull.marker or client:GetItemIDAt(e.slot_id)~=43599 then return 1 end
    local dz = runtime.scope(client,pull.spec)
    if not dz or dz:GetUUID()~=pull.dz:GetUUID() then return 1 end
    local point = pull.spec.pads[17]
    local dx,dy,dz_pos = client:GetX()-point[1],client:GetY()-point[2],client:GetZ()-point[3]
    if dx*dx+dy*dy+dz_pos*dz_pos>225 then
        client:Message(13,"Move closer to the tunnel marker before using the barrel.")
        return 1
    end
    local marker=runtime.spawn_owned(pull.spec.actors.a9,point,pull.mark)
    if not marker or marker:GetNPCTypeID()~=pull.spec.actors.a9 or
        marker:GetEntityVariable("dodh_raid:occurrence")~=pull.mark then return 1 end
    pull.marker=marker
    client:DeleteItemInInventory(e.slot_id,1,true)
    if client:GetItemIDAt(e.slot_id)==43599 then marker:Depop(false); pull.marker=nil; return 1 end
    pull.guide:Say("The barrel is armed. Stand clear of the tunnel.")
    pull.blast_at=os.time()+5
    return 1
end

function M.rebuke(e)
    local receiver=e.target
    if not pull or pull.key~="fippy" or pull.phase~=2 or e.spell_id~=21700
        or not receiver.valid or not receiver:IsNPC() or receiver:GetID()~=pull.boss
        or not exact_actor(receiver) or receiver:GetEntityVariable(undying_rune)~="1" then return 0 end
    local user=eq.get_entity_list():GetClientByID(e.caster_id)
    local dz=runtime.scope(user,pull.spec)
    if not dz or dz:GetUUID()~=pull.dz:GetUUID() or not user:FindBuff(21701) then return 0 end
    receiver:BuffFadeBySpellID(21728)
    receiver:SetEntityVariable(undying_rune,"0")
    pull.guide:Say("Sabertooth's Rebuke has broken the Undying's rune.")
    return 1
end

return M
