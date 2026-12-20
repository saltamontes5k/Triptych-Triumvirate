--[[
potime_state.lua - persistent per-instance state helpers for the Plane of Time.

zone_status.lua saves the phase progression in 7-day eq data buckets keyed by
the numeric zone instance id (<inst>-pz:<name>), plus <inst>-total_time and the
<inst>-wing-N-reset_at cooldown stamps. Zone state saving
(Zone:StateSavingOnShutdown) stores the same zone variables under the same
instance id.

Instance ids are recycled (Instances:RecycleInstanceIds) and the instance-keyed
data buckets are global rows (instance_id 0) that the expired-instance purge
does not delete. A brand-new expedition can then inherit an earlier run's
Phase 6 state: zone_status restores it, spawns none of the gods, and the dial
handler sends clickers to the hourglass skip landing even with no hourglass.

potimea/player.lua calls begin() when it creates the expedition. That wipes the
recycled id's buckets and leaves a sentinel so zone_status discards any zone
variables loaded from the previous occupant's saved zone state.
]]

local M = {}

-- Exact list zone_status.lua's SaveState/RestoreState persists.
M.tracked_variables = {
	'Phase', 'Phase 1 Started', 'Counter', 'p2wing',
	'Neimon of Air', 'Terlok of Earth', 'Anar of Water', 'Kazrok of Fire',
	'Rythor of the Undead',
	'Windshapen Warlord of Air', 'Earthen Overseer', 'War Shapen Emissary',
	'Gutripping War Beast', 'Ralthos Enrok',
	'A Ferocious Warboar', 'Deathbringer Blackheart', 'Xeroan Xi`Geruonask',
	'Kraksmaal Fir`Dethsin', 'A Deadly Warboar', 'Deathbringer Skullsmash',
	'Herlsoakian', 'Sinrunal Gorgedreal', 'A Needletusk Warboar',
	'Deathbringer Rianit', 'Dersool Fal`Giersnaol', 'Xerskel Gerodnsal',
	'Undead Squad Leader', 'Dark Knight of Terris', 'Champion of Torment',
	'Dreamwarp', 'Avatar of the Elements', 'Supernatural Guardian',
	'Terris-Thule', 'Saryrn', 'Tallon Zek', 'Vallon Zek',
	'Bertoxxulous', 'Cazic-Thule', 'Innoruuk', 'Rallos Zek',
	'Quarm',
}

local FRESH_SUFFIX = "-pz:fresh"

-- Drop every per-instance Time bucket read or written for instance_id,
-- including the phase-one wing wipe cooldown stamps.
function M.clear(instance_id)
	local inst = tostring(instance_id)
	for _, name in ipairs(M.tracked_variables) do
		eq.delete_data(inst .. "-pz:" .. name)
	end
	eq.delete_data(inst .. "-total_time")
	for n = 1, 5 do
		eq.delete_data(inst .. "-wing-" .. n .. "-reset_at")
	end
end

-- Start a brand-new expedition on instance_id: wipe any state left by an
-- earlier occupant of this recycled id and leave a one-shot sentinel so the
-- first potimeb boot can discard zone variables loaded from that occupant's
-- saved zone state.
function M.begin(instance_id)
	local inst = tostring(instance_id)
	M.clear(inst)
	eq.set_data(inst .. FRESH_SUFFIX, "1", "7d")
end

-- True exactly once for each begin(). zone_status's event_spawn asks for
-- this before RestoreState; the caller then clears the stale zone vars.
function M.consume_fresh(instance_id)
	local inst = tostring(instance_id)
	local fresh = eq.get_data(inst .. FRESH_SUFFIX)
	if fresh and fresh ~= "" then
		eq.delete_data(inst .. FRESH_SUFFIX)
		return true
	end
	return false
end

return M
