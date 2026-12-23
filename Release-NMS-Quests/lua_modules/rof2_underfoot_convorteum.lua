local gate = require("rof2_underfoot_audience_gate")
local runtime = require("rof2_dodh_raid_runtime")
local receipts = require("rof2_dodh_scene_receipts")
local scope = require("rof2_por_progression")

local M = {}
local route = gate.raid
local marshal = {npc=304135130,spawn=304135300}
local center = {27,24,-45.25,0}
local points = {{11,19,-44.9,0},{27,4,-44.55,0},{41,24,-45.35,0}}
local posts = {304135120,304135121,304135122}
local timer = "convorteum_survey"
local encounters = {
    {304135100,"Sentinel of the Outer Span","guard"},
    {304135101,"The Fault Surveyor","sweep"},
    {304135102,"The Spark Archivist","interrupt"},
    {304135103,"Curator of Counterweights","sequence"},
    {304135104,"The Ledger That Walks","split"},
    {304135105,"Magistrate of the Echoes","paired"},
    {304135106,"The Unwritten Engine","finale"},
}
local order={2,1,3}
local sides={"west","center","east"}
local state
local generation=0

local function near(m,p,r)
    return (m:GetX()-p[1])^2+(m:GetY()-p[2])^2+(m:GetZ()-p[3])^2<=r*r
end

local function physical(c,dz)
    if not c or not c.valid or c:GetGM() or c:GetHP()<=0 or not near(c,center,29) then return false end
    local here=runtime.scope(c,route)
    return here and here:GetUUID()==dz:GetUUID()
end

local function fighter(c)
    return physical(c,state.dz) and state.cohort[c:CharacterID()]
end

local function announce(message)
    state.guide:Say(message)
end

local function next_stage(dz)
    local row=receipts.read_one([[SELECT COUNT(*),COALESCE(MAX(stage),0),COALESCE(SUM(instance_id<>?),0)
       FROM underfoot_convorteum_events WHERE dz_uuid=?]],{dz:GetInstanceID(),dz:GetUUID()})
    if row and tonumber(row[1])==tonumber(row[2]) and tonumber(row[3])==0 then
        return tonumber(row[2])+1
    end
end

local function owned(actor)
    return actor and runtime.owned(state.mark,actor.id,actor.type)
end

local function spawn(type,point,hp)
    local npc=runtime.spawn_owned(type,point,state.mark)
    if not npc then state.failed=true;return nil end
    if hp then
        npc:ModifyNPCStat("max_hp",tostring(hp))
        npc:SetHP(npc:GetMaxHP())
    end
    return {id=npc:GetID(),type=type,point=point}
end

local function despawn(actor)
    local n=owned(actor)
    if n then n:Depop(false) end
end

local function clear_objective()
    for _,a in pairs(state.objectives or {}) do despawn(a) end
    state.objectives={}
    state.channels={}
    state.hold_since=nil
    state.echo_until=nil
    state.weld_until=nil
    state.sequence=1
end

local function reset(message)
    if message then announce(message) end
    clear_objective()
    despawn(state.boss)
    eq.stop_timer(timer,state.guide)
    state=nil
end

local function objective(mode)
    clear_objective()
    state.mode=mode
    state.shielded=mode~=nil
    local hp=3500+state.size*2100+state.stage*400
    if mode=="guard" then
        state.objectives[1]=spawn(304135110,points[1],hp)
        state.objectives[3]=spawn(304135110,points[3],hp)
        announce("Both sentries must fall before the sentinel can be hit.")
    elseif mode=="interrupt" then
        state.objectives[2]=spawn(304135111,points[2],hp)
        state.weld_until=os.time()+26
        announce("Defeat the attendant within twenty-six seconds or it will repair the armor.")
    elseif mode=="sequence" then
        for i=1,3 do state.objectives[i]=spawn(posts[i],points[i]) end
        announce("Set the control posts in this order: center, west, east. Target each post and say set post.")
    elseif mode=="split" then
        for _,i in ipairs({1,3}) do state.objectives[i]=spawn(posts[i],points[i]) end
        announce("Two people must hold opposite posts together. Target a post, say hold post and stay nearby.")
    elseif mode=="paired" then
        state.objectives[1]=spawn(304135112,points[1],hp)
        state.objectives[3]=spawn(304135113,points[3],hp)
        announce("Defeat the two echoes within twenty-two seconds of each other.")
    end
end

local function expose()
    objective(nil)
    announce("The defenses fall. Strike now.")
end

local function save_victory()
    local d=state.dz
    local con,stmt
    pcall(function()
        con=Database(Database.Default)
        stmt=con:prepare("CALL record_underfoot_convorteum_stage(?,?,?,?,?,?)")
        stmt:execute({d:GetID(),d:GetUUID(),d:GetInstanceID(),state.stage,#state.winners,
            table.concat(state.winners,",")})
    end)
    if stmt then stmt:close() end
    if con then con:close() end
    if next_stage(d)==state.stage+1 then
        reset(state.stage==#encounters and "The engine is silent. Your expedition has finished the survey."
            or "Victory is recorded. Rest and say begin survey when ready for the next challenge.")
    end
end

local function begin(guide,c,dz,stage)
    if not stage or stage>#encounters then return end
    if not physical(c,dz) then
        c:Message(13,"Step into the survey circle before issuing the challenge.")
        return
    end
    local count=0
    local cohort={}
    for member in eq.get_entity_list():GetClientList().entries do
        if physical(member,dz) and gate.earned(member) then
            cohort[member:CharacterID()]=true
            count=count+1
        end
    end
    if count<3 then c:Message(13,"Gather at least three eligible members in the survey circle.");return end
    local prefix=dz:GetUUID()..":convorteum:"
    for npc in eq.get_entity_list():GetNPCList().entries do
        local mark=npc:GetEntityVariable("dodh_raid:occurrence")
        if mark and mark:sub(1,#prefix)==prefix then npc:Depop(false) end
    end
    generation=generation+1
    local now=os.time()
    state={dz=dz,guide=guide,stage=stage,cohort=cohort,size=count,deadline=now+600,
        mark=prefix..now..":"..generation,breakpoint=1}
    local rank=encounters[stage]
    state.boss=spawn(rank[1],center,42000+13000*count+4000*stage)
    state.sweeps=rank[3]=="sweep" or rank[3]=="finale"
    state.next_sweep=now+12
    announce(rank[2].." enters the survey circle.")
    if rank[3]~="sweep" and rank[3]~="interrupt" and rank[3]~="finale" then
        objective(rank[3])
    else
        objective(nil)
    end
    eq.set_timer(timer,1000,guide)
end

function M.say(e)
    local c,npc=e.other,e.self
    if not runtime.actor(npc,marshal) then return end
    local d=runtime.scope(c,route)
    if not d or not gate.earned(c) then return end
    local phrase=scope.words(e)
    if phrase=="reset survey" and state and not state.winners and d:GetLeaderName()==c:GetName() then
        reset("The unfinished encounter has been reset. Earned survey victories are preserved.")
        return
    end
    if state then npc:Say("The current survey challenge is still in progress.");return end
    local stage=next_stage(d)
    if not stage then npc:Say("The survey records are unavailable. Try again shortly.");return end
    if stage>#encounters then npc:Say("This expedition has finished the survey. The escort can take you back.");return end
    if phrase=="begin survey" and d:GetLeaderName()==c:GetName() then
        begin(npc,c,d,stage)
    else
        npc:Say("Next challenge: "..encounters[stage][2]..". Gather in the circle to the north. The expedition leader can say begin survey.")
    end
end

function M.post(e)
    if not state or state.failed or state.winners or not fighter(e.other) then return end
    local cmd=scope.words(e)
    if (state.mode~="sequence" or cmd~="set post") and (state.mode~="split" or cmd~="hold post") then return end
    local c=e.other
    for i,a in pairs(state.objectives) do
        local n=owned(a)
        if n and n:GetID()==e.self:GetID() and near(c,points[i],9) and n:CheckLoS(c) then
            if state.mode=="sequence" then
                if order[state.sequence]~=i then
                    state.sequence=1
                    announce("The sequence slips. Start at the center post.")
                else
                    state.sequence=state.sequence+1
                    if state.sequence>#order then expose()
                    else announce("Next, set the "..sides[order[state.sequence]].." post.") end
                end
            else
                state.channels[i]={char=c:CharacterID(),entity=c:GetID()}
                c:Message(15,"Hold this position until both posts connect.")
            end
            return
        end
    end
end

function M.damage(e)
    if not state or state.failed or state.winners or not fighter(runtime.owner(e.other)) then return -1 end
    local boss=owned(state.boss)
    if boss and boss:GetID()==e.self:GetID() then
        if state.shielded then return -1 end
        local mode=encounters[state.stage][3]
        if (mode=="interrupt" or mode=="finale") and state.breakpoint<=2 then
            local hp=math.floor(boss:GetMaxHP()*(state.breakpoint==1 and 65 or 35)/100)
            local gap=boss:GetHP()-hp
            if e.damage>=gap then
                local step=state.breakpoint
                state.breakpoint=step+1
                objective(mode=="interrupt" and "interrupt" or (step==1 and "guard" or "split"))
                return gap>0 and gap or -1
            end
        end
        return 0
    end
    for i,a in pairs(state.objectives) do
        if a.type~=posts[i] and a.id==e.self:GetID() and owned(a) then return 0 end
    end
    return -1
end

function M.death(e)
    if not state or state.failed or state.winners or not fighter(runtime.owner(e.other))
        or e.self:GetEntityVariable("dodh_raid:occurrence")~=state.mark then return end
    local id=e.killed_entity_id
    if not id or id==0 then return end
    for i,a in pairs(state.objectives) do
        if a.id==id and a.type==e.self:GetNPCTypeID() and a.type~=posts[i] then
            state.objectives[i]=nil
            if not next(state.objectives) then
                if state.mode=="paired" and state.echo_until and os.time()>=state.echo_until then
                    objective("paired")
                else expose() end
            elseif state.mode=="paired" then
                state.echo_until=os.time()+22
                announce("One echo remains. Finish it before the fallen one returns.")
            end
            return
        end
    end
    if not state.boss or state.boss.id~=id or state.boss.type~=e.self:GetNPCTypeID()
        or state.shielded then return end
    local winners={}
    for c in eq.get_entity_list():GetClientList().entries do
        if fighter(c) and gate.earned(c) then winners[#winners+1]=c:CharacterID() end
    end
    if #winners==0 then reset("No eligible member remained to record the victory.");return end
    table.sort(winners)
    state.boss=nil
    state.winners=winners
    state.save_until=os.time()+30
    save_victory()
end

local function held(i)
    local slot=state.channels[i]
    if not slot then return nil end
    local c=eq.get_entity_list():GetClientByCharID(slot.char)
    local n=owned(state.objectives[i])
    if n and fighter(c) and c:GetID()==slot.entity and near(c,points[i],9) and n:CheckLoS(c) then return slot.char end
    state.channels[i]=nil
end

local function engage(a)
    local npc=owned(a)
    if not npc then return end
    local target=npc:GetHateTop()
    if target and target.valid and not fighter(runtime.owner(target)) then
        npc:WipeHateList()
        local p=a.point
        npc:GMMove(p[1],p[2],p[3],p[4],true)
    end
    if npc:IsEngaged() then return end
    for c in eq.get_entity_list():GetClientList().entries do
        if fighter(c) and near(c,a.point,24) and npc:CheckLoS(c) then
            npc:AddToHateList(c,1)
            return
        end
    end
end

local function sweep(now)
    if not state.sweeps then return end
    if state.warning and now>=state.warning then
        local boss=owned(state.boss)
        if boss then
            for c in eq.get_entity_list():GetClientList().entries do
                if fighter(c) and (c:GetX()-center[1])*state.sweep_side>=0 then
                    c:Damage(boss,math.floor(c:GetMaxHP()*0.04),65535,28,false)
                end
            end
        end
        state.warning=nil
        state.next_sweep=now+14
    elseif not state.warning and now>=state.next_sweep then
        state.sweep_side=-(state.sweep_side or 1)
        state.warning=now+5
        announce((state.sweep_side<0 and "West" or "East").." floor is about to erupt. Move to the other side.")
    end
end

function M.timer(e)
    if not state or e.timer~=timer or e.self:GetID()~=state.guide:GetID()
        or not runtime.in_instance(state.dz) then return end
    local now=os.time()
    if state.winners then
        if now>=state.save_until then reset("The win could not be confirmed. Recheck the survey record.")
        else save_victory() end
        return
    end
    if state.failed or now>=state.deadline then reset("The unfinished challenge has reset.");return end
    local present=false
    for c in eq.get_entity_list():GetClientList().entries do
        if fighter(c) then present=true;break end
    end
    if not present then
        state.empty_since=state.empty_since or now
        if now-state.empty_since>=35 then reset("The empty challenge has reset.");end
        return
    end
    state.empty_since=nil
    if state.mode=="split" then
        local west,east=held(1),held(3)
        if west and east and west~=east then
            state.hold_since=state.hold_since or now
            if now-state.hold_since>=4 then expose() end
        else state.hold_since=nil end
    elseif state.echo_until and now>=state.echo_until then
        objective("paired")
    elseif state.weld_until and now>=state.weld_until then
        local n=owned(state.boss)
        if n then n:SetHP(math.min(n:GetMaxHP(),n:GetHP()+math.floor(n:GetMaxHP()*0.10))) end
        objective("interrupt")
    end
    engage(state.boss)
    for i,a in pairs(state.objectives) do
        if a.type~=posts[i] then engage(a) end
    end
    sweep(now)
end

return M
