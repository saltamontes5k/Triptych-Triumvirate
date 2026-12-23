local route = require("rof2_underfoot_amulet_data").routes.audience
local admission = require("rof2_underfoot_amulet_admission")
local rt = require("rof2_dodh_raid_runtime")
local receipts = require("rof2_dodh_scene_receipts")
local scope = require("rof2_por_progression")

local M = {}
local active
local sequence = 0
local heartbeat = "audience_relay_watch"
local usher = {npc=304133180,spawn=304133306}
local guardian = {npc=304134100,point={0,744,23.5,0}}
local sides = {
    {name="west",construct=304134101,construct_point={-14,753,23.5,0},relay=304134103,relay_point={-18,744,23.5,0}},
    {name="east",construct=304134102,construct_point={14,753,23.5,0},relay=304134104,relay_point={18,744,23.5,0}},
}
local thresholds = {70,40}
local channel_seconds = {3,5,7}

local function near(c,p,distance)
    return (c:GetX()-p[1])^2+(c:GetY()-p[2])^2+(c:GetZ()-p[3])^2<=distance^2
end

local function within_arena(c)
    return c and c.valid and near(c,guardian.point,24)
end

local function physical(c,dz)
    if not c or not c.valid or c:GetGM() or c:GetHP()<=0 or not within_arena(c) then return false end
    local current = rt.scope(c,route)
    return current and current:GetUUID()==dz:GetUUID()
end

local function member(c,dz)
    return physical(c,dz) and admission.attends(c:CharacterID(),route)
end

local function fighter(c)
    return physical(c,active.dz) and active.participants[c:CharacterID()]
end

local function victory(dz)
    return receipts.read_one("SELECT won_at FROM underfoot_audience_events WHERE dz_uuid=? AND instance_id=?",
        {dz:GetUUID(),dz:GetInstanceID()})
end

local function owned(actor)
    return actor and rt.owned(active.mark,actor.entity,actor.type)
end

local function clear(actor)
    local npc = owned(actor)
    if npc then npc:Depop(false) end
end

local function say(text)
    active.guide:Say(text)
end

local function reset()
    eq.stop_timer(heartbeat,active.guide)
    clear(active.guardian)
    for _,side in ipairs(active.relays or {}) do
        clear(side.construct)
        clear(side.relay)
    end
    active = nil
end

local function spawn(type_id,point,hp)
    local npc = rt.spawn_owned(type_id,point,active.mark)
    if not npc then active.broken=true; return nil end
    if hp then
        npc:ModifyNPCStat("max_hp",tostring(hp))
        npc:SetHP(npc:GetMaxHP())
    end
    return {entity=npc:GetID(),type=type_id,point=point}
end

local function round_start(round)
    active.round=round
    active.shielded=true
    active.relays={}
    for i,definition in ipairs(sides) do
        local side = {}
        side.construct=spawn(definition.construct,definition.construct_point,7000+active.size*3000+round*1200)
        side.relay=spawn(definition.relay,definition.relay_point)
        active.relays[i]=side
    end
    say(string.format("Round %d. Break both relays to expose the guardian. Defeat their constructs or say ground relay at a relay.",round))
end

local function break_relay(i)
    local side=active.relays[i]
    if side.broken then return end
    side.broken=true
    clear(side.construct)
    clear(side.relay)
    say("The "..sides[i].name.." relay goes dark.")
    if active.relays[1].broken and active.relays[2].broken then
        active.shielded=false
        say("Both relays are dark. The guardian is exposed.")
    end
end

local function save()
    local dz=active.dz
    local con,stmt
    pcall(function()
        con=Database(Database.Default)
        stmt=con:prepare("CALL record_underfoot_audience_victory(?,?,?,?,?)")
        stmt:execute({dz:GetID(),dz:GetUUID(),dz:GetInstanceID(),#active.winners,table.concat(active.winners,",")})
    end)
    if stmt then stmt:close() end
    if con then con:close() end
    if victory(dz) then
        say("The guardian is defeated. Your victory has been recorded. The Font Guardian can open the Convorteum passage.")
        reset()
    end
end

local function start(guide,c,dz)
    if active or dz:GetLeaderName()~=c:GetName() then
        c:Message(13,"Only the expedition leader can begin when the hall is clear.")
        return
    end
    if victory(dz)~=false then c:Message(13,"This expedition cannot start another audience."); return end
    local participants={}
    local size=0
    for participant in eq.get_entity_list():GetClientList().entries do
        if member(participant,dz) then
            participants[participant:CharacterID()]=true
            size=size+1
        end
    end
    -- EQS low-pop: one eligible expedition member is enough to start the Audience.
    if size<1 then
        c:Message(13,"Gather at least one eligible expedition member in the hall before starting.")
        return
    end
    local marker=dz:GetUUID()..":audience:"
    for npc in eq.get_entity_list():GetNPCList().entries do
        local mark = npc:GetEntityVariable("dodh_raid:occurrence")
        if mark and mark:sub(1,#marker)==marker then npc:Depop(false) end
    end
    sequence=sequence+1
    active={dz=dz,guide=guide,deadline=os.time()+1200,size=size,participants=participants,
        mark=marker..os.time()..":"..sequence}
    active.guardian=spawn(guardian.npc,guardian.point,85000+size*25000)
    round_start(1)
    eq.set_timer(heartbeat,1000,guide)
end

function M.usher(e)
    local c,npc=e.other,e.self
    if not rt.actor(npc,usher) then return end
    local dz=rt.scope(c,route)
    if not dz or c:GetGM() or not admission.attends(c:CharacterID(),route) then return end
    local phrase=scope.words(e)
    if phrase=="leave" then
        local p=route.return_point
        c:MovePCInstance(route.zone,0,p[1],p[2],p[3],p[4])
    elseif phrase=="begin the challenge" then
        start(npc,c,dz)
    elseif victory(dz) then
        npc:Say("The Font Guardian can open your next passage. Say leave to return.")
    else
        npc:Say("Gather in the hall ahead. Say begin the challenge when ready, or leave to return.")
    end
end

function M.relay(e)
    if not active or active.broken or active.winners or not active.shielded or scope.words(e)~="ground relay" then return end
    local c=e.other
    if not fighter(c) then return end
    for i,side in ipairs(active.relays) do
        local npc=owned(side.relay)
        if npc and npc:GetID()==e.self:GetID() and not side.broken
            and near(c,sides[i].relay_point,10) and npc:CheckLoS(c) then
            if side.channel then return end
            side.channel={character=c:CharacterID(),entity=c:GetID(),due=os.time()+channel_seconds[active.round]}
            c:Message(15,"Keep within reach of the relay until it goes dark.")
            return
        end
    end
end

function M.damage(e)
    if not active or active.broken or active.winners then return -1 end
    local c=rt.owner(e.other)
    if not fighter(c) then return -1 end
    local boss=owned(active.guardian)
    if boss and boss:GetID()==e.self:GetID() then
        if active.shielded then return -1 end
        local threshold=thresholds[active.round]
        if threshold then
            local gap=boss:GetHP()-math.floor(boss:GetMaxHP()*threshold/100)
            if e.damage>=gap then
                round_start(active.round+1)
                return gap>0 and gap or -1
            end
        end
        return 0
    end
    for _,side in ipairs(active.relays) do
        local construct=owned(side.construct)
        if construct and construct:GetID()==e.self:GetID() then return 0 end
    end
    return -1
end

function M.death(e)
    if not active or active.winners or not fighter(rt.owner(e.other))
        or e.self:GetEntityVariable("dodh_raid:occurrence")~=active.mark then return end
    -- The dying NPC may already have handed its entity ID to its corpse.
    local id=e.killed_entity_id
    if not id or id==0 then return end
    for i,side in ipairs(active.relays) do
        if side.construct and side.construct.entity==id and side.construct.type==e.self:GetNPCTypeID() then
            side.construct=nil
            break_relay(i)
            return
        end
    end
    if active.round~=3 or active.shielded or not active.guardian or active.guardian.entity~=id
        or e.self:GetNPCTypeID()~=guardian.npc then return end
    local winners={}
    for c in eq.get_entity_list():GetClientList().entries do
        if active.participants[c:CharacterID()] and member(c,active.dz) then winners[#winners+1]=c:CharacterID() end
    end
    if #winners==0 then reset(); return end
    table.sort(winners)
    active.guardian=nil
    active.winners=winners
    active.save_until=os.time()+30
    save()
end

local function engage(actor)
    local npc=owned(actor)
    if not npc then return end
    local target=npc:GetHateTop()
    if target and target.valid and not within_arena(rt.owner(target)) then
        npc:WipeHateList()
        local p=actor.point
        npc:GMMove(p[1],p[2],p[3],p[4],true)
    end
    if npc:IsEngaged() then return end
    for c in eq.get_entity_list():GetClientList().entries do
        if fighter(c) and near(c,actor.point,14) and npc:CheckLoS(c) then
            npc:AddToHateList(c,1)
            return
        end
    end
end

function M.timer(e)
    if not active or e.timer~=heartbeat or e.self:GetID()~=active.guide:GetID()
        or not rt.in_instance(active.dz) then return end
    local now=os.time()
    if active.winners then
        if now>=active.save_until then
            say("The victory could not be confirmed. Ask the usher about the record before starting again.")
            reset()
        else save() end
        return
    end
    if active.broken or now>=active.deadline then reset();return end
    local present=false
    for c in eq.get_entity_list():GetClientList().entries do
        if fighter(c) then present=true;break end
    end
    if not present then
        active.empty_since=active.empty_since or now
        if now-active.empty_since>=45 then reset() end
        return
    end
    active.empty_since=nil
    engage(active.guardian)
    for i,side in ipairs(active.relays) do
        if not side.broken then
            engage(side.construct)
            local channel=side.channel
            if channel then
                local npc=owned(side.relay)
                local c=eq.get_entity_list():GetClientByCharID(channel.character)
                if not npc or not fighter(c) or c:GetID()~=channel.entity or not near(c,sides[i].relay_point,10)
                    or not npc:CheckLoS(c) then
                    side.channel=nil
                elseif now>=channel.due then
                    break_relay(i)
                end
            end
        end
    end
end

return M
