-- #General_Vurig_the_Imposing (472055) -- merged: upstream Void F contact
-- (ns-develop oldbloodfield/v0/472055.lua) + EQS legacy General Vurig offer
-- from local oldbloodfield/472055.pl (plugin::SodTaskGiver 472055 =>
-- SOD_OFFERS 472055 => 303040 "Holding the Fort"). This v0 file shadows the
-- top-level .pl, and native 304126001 is currently disabled, so the legacy
-- 303040-303051 Kuua/Void F entry task must remain offerable here.
local missions = require("rof2_sod_void_f")

local NPC_ID = 472055
local LEGACY_TASK = 303040 -- Holding the Fort (legacy EQS korafax-kuua chain)

local function phrase(e)
    return (e.message or ""):lower():match("^%s*(.-)%s*[!?.]*%s*$") or ""
end

function event_say(e)
    local c = e.other
    local word = phrase(e)

    -- Legacy SodTaskGiver 'ready': assign the legacy Korafax/Void F first task
    -- for Vurig when the player neither holds nor finished it (mirrors
    -- plugin::SodTaskGiver's offer loop for 472055; no legacy prereqs).
    if word == "ready" then
        if not c:IsTaskCompleted(LEGACY_TASK) and not c:IsTaskActive(LEGACY_TASK) then
            c:AssignTask(LEGACY_TASK, NPC_ID)
            return
        end
        -- Do not fall through to native contact: General Vurig has no enter
        -- missions, so it would only say the misleading "Only members of a
        -- current assignment can enter." line after legacy ready was handled.
        if c:IsTaskCompleted(LEGACY_TASK) then
            c:Message(15, "Task " .. LEGACY_TASK .. ": completed.")
        else
            c:Message(15, "Task " .. LEGACY_TASK .. ": you carry this duty still. Finish it.")
        end
        return
    end

    -- All other words keep upstream Void F behavior: hail says the row text,
    -- "stand" opens the native 304126001 selector, etc.
    missions.contact(e, NPC_ID)

    -- Hail also lists the legacy 303040 availability (as SodTaskGiver's hail
    -- listing did) with a hint to say ready.
    if word:find("hail", 1, true) then
        if c:IsTaskCompleted(LEGACY_TASK) then
            c:Message(15, "Task " .. LEGACY_TASK .. ": completed.")
        elseif c:IsTaskActive(LEGACY_TASK) then
            c:Message(15, "Task " .. LEGACY_TASK .. ": you carry this duty still. Finish it.")
        else
            c:Message(15, "Task " .. LEGACY_TASK .. ": Holding the Fort is available. Say 'ready' to take it up.")
        end
    end
end
