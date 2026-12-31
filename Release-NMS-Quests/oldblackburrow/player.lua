-- Old Blackburrow: merged EQS Oceangreen gate + upstream native SoD enter hook.
--
-- EQS custom (preserved from oldblackburrow/player.pl, themeOceangreen):
--   "you can't zone into Blackburrow without a task active". A non-GM arriving
--   without an active Blackburrow task is bounced back to the Oceangreen Hills
--   side of the zone line. The legacy 303xxx allow-list is kept verbatim; the
--   native SoD chain is also allowed for the tasks whose task_activities zones
--   include oldblackburrow (zone 468) across 920175-920190:
--     920180 Beat the Blackburrow Boss
--     920181 Summary Execution
--     920183 Freedom!
--     920190 Invading the Invaders
--   Legacy 303xxx tasks retained:
--     303005 Beat the Blackburrow Boss
--     303080 Freedom!
--     303081 Disrupting the Ritual
--     303106 Summary Execution
--     303107 What Evil Lurks in the Hearts of Gnolls?
--     303108 Send the Message
--     303109 Invading the Invaders
--     303116 Run to Daylight
--   (Guard Ellery 468057 is physically inside oldblackburrow, so a player
--   holding his task 303116 must be allowed back in -- legacy kept.)
--
-- Upstream native enter hook (ns-develop oldblackburrow/player.lua):
--   bind the actual arrival to the active canonical mission (920180 activity 0
--   touch objective; ATP zone transitions do not emit it automatically) and
--   let rof2_sod_scene enter/repair its state.
--
-- event_enter_zone returns 0 (never a non-zero handled value) on every path,
-- including the bounce, so the custom bounce is not overwritten.
local BLACKBURROW_NATIVE_TASKS = { 920180, 920181, 920183, 920190 }
local BLACKBURROW_LEGACY_TASKS = {
    303005, 303080, 303081, 303106, 303107, 303108, 303109, 303116
}

function event_enter_zone(e)
    local c = e.self
    local z = eq.get_zone()

    -- EQS custom Blackburrow gating (themeOceangreen).
    if not c:GetGM() then
        local permitted = false
        for _, task_id in ipairs(BLACKBURROW_NATIVE_TASKS) do
            if c:IsTaskActive(task_id) then permitted = true; break end
        end
        if not permitted then
            for _, task_id in ipairs(BLACKBURROW_LEGACY_TASKS) do
                if c:IsTaskActive(task_id) then permitted = true; break end
            end
        end
        if not permitted then
            c:Message(13, "Blackburrow is sealed. Only those carrying an active task may pass into the gnoll stronghold.")
            c:MovePC(466, -996, 3414, 8, 0) -- back to the Oceangreen Hills zone line
            return 0
        end
    end

    -- Upstream native enter hook: touch objective 920180/0 for the bound mission.
    if z:GetZoneID() == 468 and z:GetInstanceVersion() == 2 and z:GetInstanceID() > 0 and
        c:IsTaskActive(920180) and c:IsTaskActivityActive(920180, 0) and
        c:GetSharedTaskInstanceID(920180, 468, 2) == z:GetInstanceID() then
        c:UpdateTaskActivity(920180, 0, 1)
    end
    require('rof2_sod_scene').enter(c)
    return 0
end
