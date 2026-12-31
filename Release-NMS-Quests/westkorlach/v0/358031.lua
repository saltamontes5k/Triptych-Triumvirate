local travel = require("rof2_dodh_spell_arc_travel")

-- EQS custom task 500300: keep the legacy Meldrek dialogue and activity
-- credit alongside the DoDH spell-arc travel routes.
local LEGACY_TASK = 500300
local LEGACY_ZONE = 359
local LEGACY_X, LEGACY_Y, LEGACY_Z = -1549, 577, 4

local function lower(text)
    return (text or ""):lower()
end

local function has_legacy(e)
    return e.other and e.other:IsTaskActive(LEGACY_TASK)
end

local function in_level_range(e)
    if not e.other then return false end
    local level = e.other:GetLevel()
    return level >= 65 and level <= 125
end

function event_say(e)
    travel.meldrek(e)
    local text = lower(e.message)
    if text:find("hail", 1, true) then
        if has_legacy(e) then
            e.self:Say("Keep your head down, friend. This field belongs to the drachnids. When you are ready to slip past them, speak of the [alternate entrance].")
            if e.other:IsTaskActivityActive(LEGACY_TASK, 0) then
                e.other:UpdateTaskActivity(LEGACY_TASK, 0, 1)
            end
        elseif in_level_range(e) then
            e.self:Say("Kelliad vouches for you. You want past the gates, do you? Ask about the [alternate entrance].")
        end
    elseif text:find("alternate entrance", 1, true) then
        if has_legacy(e) then
            e.self:Say("There is a hidden way below the falls. Say you wish to [venture into the lairs] and I will send you through.")
        elseif in_level_range(e) then
            eq.task_selector({ LEGACY_TASK })
        end
    elseif text:find("venture into the lairs", 1, true) then
        if has_legacy(e) then
            e.self:Say("Go now, and be quick about it. The drachnids will scent you soon enough.")
            -- Lua MovePC takes (zone, x, y, z, heading); old Perl defaulted heading 0.
            e.other:MovePC(LEGACY_ZONE, LEGACY_X, LEGACY_Y, LEGACY_Z, 0)
        end
    end
end
