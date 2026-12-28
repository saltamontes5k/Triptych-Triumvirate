-- Qinimi execution-trial ("Stop the Execution") entry state.
--
-- Shared by the courtroom pedestal trigger (qinimi/encounters/execution.lua) and
-- Councilman Sislono Nislan (qinimi/#Councilman_Sislono_Nislan.lua) so that
-- saying "I wish to enter" with the Stone of Entry works at the pedestal or
-- to Sislono, the in-use flag/group/client are shared, and the startevent
-- timer always runs on the canonical Trigger_Qinimi_1 NPC.

local M = {}

M.event_flag     = 0
M.trial_group_id = 0
M.client_id      = 0
M.last_started   = 0
M.last_requester = 0
M.win_scheduled = false

local STONE_OF_ENTRY = 67415
local QINIMI_ZONE_ID = 281
local TRIGGER_NPC_ID = 281138
local TRIAL_X, TRIAL_Y, TRIAL_Z, TRIAL_H = -480, -1789, 78, 256

function M.has_stone(client)
	if client == nil then
		return false
	end
	local cursor = client:GetItemIDAt(Slot.Cursor) or 0
	return (cursor % 1000000 == STONE_OF_ENTRY) or client:HasItem(STONE_OF_ENTRY)
end

function M.get_trigger()
	local trigger = eq.get_entity_list():GetMobByNpcTypeID(TRIGGER_NPC_ID)
	if trigger ~= nil and trigger.valid then
		return trigger
	end
	return nil
end

local function move_group(group, src_x, src_y, src_z, distance)
	local instance_id = eq.get_zone_instance_id()
	for i = 0, group:GroupCount() - 1 do
		local member = group:GetMember(i)
		if member ~= nil and member.valid and member:IsClient() then
			local client = member:CastToClient()
			if client.valid and client:CalculateDistance(src_x, src_y, src_z) <= distance then
				client:MovePCInstance(QINIMI_ZONE_ID, instance_id, TRIAL_X, TRIAL_Y, TRIAL_Z, TRIAL_H)
			end
		end
	end
end

function M.try_enter(client, src_x, src_y, src_z, trigger_mob)
	if client == nil then
		return false
	end

	if not M.has_stone(client) then
		client:Message(MT.Yellow, "Nothing happens. You must be missing the key required.")
		return false
	end

	if M.event_flag ~= 0 then
		-- Two Trigger_Qinimi_1 copies can sit at the pedestal; the second copy
		-- sees the flag the first just set. Stay quiet for the same speaker
		-- instead of falsely reporting the device as busy.
		if M.last_requester == client:CharacterID() and os.time() - M.last_started <= 2 then
			return false
		end
		client:Message(MT.Yellow, "The device appears to be in use. Maybe you should try again once it has been reset.")
		return false
	end

	if trigger_mob == nil or not trigger_mob.valid then
		client:Message(MT.Yellow, "The geomantic device does not respond.")
		return false
	end

	local group = client:GetGroup()
	if group ~= nil and group.valid then
		move_group(group, src_x, src_y, src_z, 75)
		M.trial_group_id = group:GetID()
	else
		local instance_id = eq.get_zone_instance_id()
		M.client_id = client:CharacterID()
		client:MovePCInstance(QINIMI_ZONE_ID, instance_id, TRIAL_X, TRIAL_Y, TRIAL_Z, TRIAL_H)
	end

	M.event_flag = 1
	M.win_scheduled = false
	M.last_started = os.time()
	M.last_requester = client:CharacterID()
	eq.set_timer("startevent", 500, trigger_mob)
	return true
end

function M.reset()
	M.event_flag = 0
	M.win_scheduled = false
	M.trial_group_id = 0
	M.client_id = 0
end

return M