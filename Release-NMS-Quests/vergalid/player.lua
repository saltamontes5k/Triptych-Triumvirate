-- Vergalid Mines zone player script (rof2b 2026-11-05).
-- Composes: (1) the v0 lever puzzle ported from upstream (levers 41/42 drive
-- the leaves 38/39/40 with ForceOpen/ForceClose and a 6-second actuation
-- guard) so the lua script may own the zone's player events, and (2) the
-- reconstruction's task wiring plus the Vergalid inner-access cast/click hooks.
local vergalid = require('achievement_quest_vergalid')
local inner = require('vergalid_inner_access')

local levers = {[41] = 17399, [42] = 17400}
local leaves = {[38] = 17396, [39] = 17397, [40] = 17398}
local next_actuation = 0

local function lever_puzzle(e)
    local zone = eq.get_zone()
    local door, actor = e.door, e.self
    if zone:GetZoneID() ~= 404 or zone:GetInstanceVersion() ~= 0 or zone:GetInstanceID() ~= 0
        or not door.valid or not actor.valid then return 0 end
    local packet, id = door:GetDoorID(), door:GetDoorDBID()
    if leaves[packet] == id then return 1 end
    if levers[packet] ~= id then return 0 end

    local now = os.time()
    if door:IsDoorOpen() or now < next_actuation then return 1 end
    local entities = eq.get_entity_list()
    local assembly = {}
    for _, part in ipairs({38, 39, 40}) do
        local leaf = entities:GetDoorsByDoorID(part)
        if not leaf.valid or leaf:GetDoorDBID() ~= leaves[part] or not leaf:GetDisableTimer() then
            return 1
        end
        assembly[#assembly + 1] = leaf
    end

    local raising = not assembly[1]:IsDoorOpen()
    for _, leaf in ipairs(assembly) do
        if raising and not leaf:IsDoorOpen() then
            leaf:ForceOpen(actor)
        elseif not raising and leaf:IsDoorOpen() then
            leaf:ForceClose(actor)
        end
    end
    next_actuation = now + 6
    -- The ordinary lever packet still performs the handle animation.
    return 0
end

function event_click_door(e)
	local result = inner.click(e)
	if result and result ~= 0 then return result end
	return lever_puzzle(e)
end

function event_enter_zone(e)
	vergalid.resume(e)
end

function event_task_accepted(e)
	vergalid.resume(e)
end

function event_task_update(e)
	vergalid.resume(e)
end

function event_task_stage_complete(e)
	vergalid.resume(e)
end

function event_task_complete(e)
	vergalid.resume(e)
end

function event_task_fail(e)
	vergalid.resume(e)
end

function event_timer(e)
	if vergalid.timer(e) then return end
end

function event_cast(e)
	inner.cast(e)
end
