-- Qinimi execution-trial ("Stop the Execution") entry state and shared
-- party movement helpers.
--
-- Shared by the courtroom pedestal trigger (qinimi/encounters/execution.lua) and
-- Councilman Sislono Nislan (qinimi/#Councilman_Sislono_Nislan.lua) so that
-- saying "I wish to enter" with the Stone of Entry works at the pedestal or
-- to Sislono, the in-use flag/group/client are shared, and the startevent
-- timer always runs on the canonical Trigger_Qinimi_1 NPC.
--
-- Keep party movement here: each EQEmu Lua quest file runs in its own
-- environment table, so a global helper function defined in an encounter
-- script is not visible to an NPC script in the same zone.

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

function M.has_item(client, item_id)
	if client == nil or item_id == nil then
		return false
	end
	local cursor = client:GetItemIDAt(Slot.Cursor) or 0
	return (cursor % 1000000 == item_id % 1000000) or client:HasItem(item_id)
end

function M.has_stone(client)
	return M.has_item(client, STONE_OF_ENTRY)
end

function M.get_trigger()
	local trigger = eq.get_entity_list():GetMobByNpcTypeID(TRIGGER_NPC_ID)
	if trigger ~= nil and trigger.valid then
		return trigger
	end
	return nil
end

local function move_client_to(client, src_x, src_y, src_z, distance, tgt_x, tgt_y, tgt_z, tgt_h)
	if client == nil or not client.valid then
		return false
	end
	if client:CalculateDistance(src_x, src_y, src_z) > distance then
		return false
	end
	local instance_id = eq.get_zone_instance_id()
	client:MovePCInstance(QINIMI_ZONE_ID, instance_id, tgt_x, tgt_y, tgt_z, tgt_h)
	return true
end

function M.move_group(group, src_x, src_y, src_z, distance, tgt_x, tgt_y, tgt_z, tgt_h)
	if group == nil or not group.valid then
		return 0
	end
	local moved = 0
	for i = 0, group:GroupCount() - 1 do
		local member = group:GetMember(i)
		if member ~= nil and member.valid and member:IsClient() then
			local client = member:CastToClient()
			if client.valid and move_client_to(client, src_x, src_y, src_z, distance, tgt_x, tgt_y, tgt_z, tgt_h) then
				moved = moved + 1
			end
		end
	end
	return moved
end

-- Move every nearby member of the speaker's raid (or group), or the speaker
-- alone.  Used by Sislono's "ready" and "depart" dialogue so a raid does
-- not leave most of its members behind.
function M.move_party(client, src_x, src_y, src_z, distance, tgt_x, tgt_y, tgt_z, tgt_h)
	if client == nil then
		return 0
	end
	local moved = 0
	local raid = client:GetRaid()
	if raid ~= nil and raid.valid then
		for i = 0, raid:RaidCount() - 1 do
			local member = raid:GetMember(i)
			if member ~= nil and member.valid and member:IsClient() then
				local raid_client = member:CastToClient()
				if raid_client.valid and move_client_to(raid_client, src_x, src_y, src_z, distance, tgt_x, tgt_y, tgt_z, tgt_h) then
					moved = moved + 1
				end
			end
		end
		if moved > 0 then
			return moved
		end
	end
	local group = client:GetGroup()
	if group ~= nil and group.valid then
		moved = M.move_group(group, src_x, src_y, src_z, distance, tgt_x, tgt_y, tgt_z, tgt_h)
		if moved > 0 then
			return moved
		end
	end
	-- The speaker always goes through, even if they were standing slightly
	-- outside the group/raid gathering radius when they said the line.
	local instance_id = eq.get_zone_instance_id()
	client:MovePCInstance(QINIMI_ZONE_ID, instance_id, tgt_x, tgt_y, tgt_z, tgt_h)
	return 1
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
		M.move_group(group, src_x, src_y, src_z, 75, TRIAL_X, TRIAL_Y, TRIAL_Z, TRIAL_H)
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
