local data = require("rof2_sod_void_g_data")
local runtime = require("rof2_dodh_raid_runtime")
local read_one = require("rof2_dodh_scene_receipts").read_one
local M = {}

local function enabled()
    local value = tostring(eq.get_rule("SodProgression:EnableVoidGSlice")):lower()
    return value == "true" or value == "1"
end

local function phrase(e)
    return (e.message or ""):lower():match("^%s*(.-)%s*[!?.]*%s*$")
end

local function close(client, other, range)
    local dx,dy,dz = client:GetX()-other:GetX(),client:GetY()-other:GetY(),client:GetZ()-other:GetZ()
    return dx*dx+dy*dy+dz*dz <= range*range
end

local function public()
    return enabled() and eq.get_zone_id() == 470 and eq.get_zone_instance_id() == 0
        and eq.get_zone_instance_version() == 0
end

local function use_gate(client, spec)
    local dz = client:GetExpedition()
    if dz.valid then
        if dz:GetName() == spec.name and dz:GetZoneID() == spec.zone and dz:GetZoneVersion() == spec.version
            and dz:GetInstanceID() > 0 and client:CanAttendSodVoidGRaid(spec.template) then
            if spec == data.tower and not client:KeyRingCheck(data.tower_key) then
                -- The preceding native check verified the carried key.
                client:KeyRingAdd(data.tower_key)
            end
            client:MovePCDynamicZone(spec.zone, spec.version, false)
        else
            client:Message(13,"This passage is for members with the matching expedition and its entry requirements.")
        end
        return
    end

    local raid = client:GetRaid()
    if not raid.valid or not raid:IsLeader(client) or not client:CanRequestSodVoidGRaid(spec.template) then
        client:Message(13,"Your raid leader must earn the requirements for this expedition before requesting it.")
        return
    end
    local count = raid:RaidCount()
    if count < 6 or count > 54 then
        client:Message(13,"Assemble a raid of six to fifty-four members.")
        return
    end
    local replay = read_one([[
        SELECT COUNT(*) FROM raid_members r
        JOIN sod_void_g_raid_victories m ON m.character_id=r.charid AND m.template_id=?
        JOIN sod_void_g_raid_events e ON e.dz_uuid=m.dz_uuid AND e.template_id=m.template_id
            AND e.event_id=m.event_id AND e.instance_id=m.instance_id
        WHERE r.raidid=? AND e.won_at+432000>UNIX_TIMESTAMP()
    ]], {spec.template,raid:GetID()})
    if not replay or tonumber(replay[1]) ~= 0 then
        client:Message(13,"The expedition is unavailable while a raid replay lock is active.")
        return
    end
    client:CreateExpeditionFromTemplate(spec.template)
end

function M.herald(e)
    if not public() or not runtime.actor(e.self,{npc=470001,spawn=125710}) or
        not e.other or not e.other.valid or not close(e.other,e.self,45) then return end
    local words=phrase(e)
    if words == "fight" then
        use_gate(e.other,data.korafax)
    elseif words:match("^hail") then
        e.self:Say("If your raid is ready, tell me you will " .. eq.say_link("fight") .. ".")
    end
end

function M.tower_door(e)
    local door=e.door
    if not public() or not door or not door.valid or door:GetDoorID()~=18 or
        door:GetDoorName()~="OBJ_DOORTOWER" or door:GetOpenType()~=57 or
        math.abs(door:GetX()-1211.66)>0.1 or math.abs(door:GetY()+22.5715)>0.1 or
        math.abs(door:GetZ()-407.601)>0.1 or not close(e.self,door,32) then return 0 end
    use_gate(e.self,data.tower)
    return 1
end

local function stardouser_member(client, spec)
    return enabled() and client and client.valid and eq.get_zone_id()==spec.zone and
        eq.get_zone_instance_version()==spec.version and eq.get_zone_instance_id()>0 and
        client:IsTaskActive(spec.task) and
        client:GetSharedTaskInstanceID(spec.task,spec.zone,spec.version)==eq.get_zone_instance_id()
end

function M.stardouser(e, role)
    local spec,c=data.stardouser,e.other
    if not c or not c.valid or not close(c,e.self,45) or not enabled() or
        eq.get_zone_id()~=spec.zone or eq.get_zone_instance_version()~=spec.version or
        eq.get_zone_instance_id()<=0 then return end
    local npc = role == 0 and spec.guide or spec.keepers[role]
    if not runtime.actor(e.self, {npc=npc, spawn=npc+200}) then return end
    local words=phrase(e)
    local member=stardouser_member(c,spec)
    if role==0 and words=="leave" then
        if not member and c:GetSodTaskCompletionState(spec.task)~=1 then return end
        local stage=c:GetSodVoidZone()
        if stage>=459 and stage<=465 then c:MovePCInstance(stage,0,-79,-158,33,0) end
        return
    end
    if not member then return end
    if role>0 and words=="switch" and c:IsTaskActivityActive(spec.task,role-1) then
        c:UpdateTaskActivity(spec.task,role-1,1)
        e.self:Say("The feed closes. Its light has gone out.")
    elseif role==0 and words=="advance" and c:IsTaskActivityActive(spec.task,3) then
        for npc in eq.get_entity_list():GetNPCList().entries do
            if npc.valid and npc:GetNPCTypeID()==spec.boss and npc:GetHP()>0 then return end
        end
        runtime.spawn_owned(spec.boss,spec.boss_pad,tostring(eq.get_zone_instance_id()))
    elseif words:match("^hail") then
        if role==0 then
            e.self:Say("Close each energy feed with its keeper. Say advance when the feeds are dark, or leave to return.")
        else
            e.self:Say("When the preceding feed is dark, ask me to switch this one off.")
        end
    end
end

return M
