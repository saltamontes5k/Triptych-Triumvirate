-- rof2_underfoot_tier89.lua -- Tier 8/9 group-progression gap acknowledgement.
--
-- The five Tier 8/9 guide missions (The Silent Schism, The Fungal Bloom,
-- Bonfire of the Adherents, Fire In The Hole, Kill the Hatchlings) and their
-- access chains are NOT restored in this database: no tasks, activities,
-- dynamic-zone templates or encounters exist for them. See
-- docs/underfoot-tier89-gap.md.
--
-- The guide giver NPCs already exist in npc_types/spawn2 (static v0) and were
-- silent after v559 opened the Tier 8 zones. This module gives just those nine
-- guide-verified names a short acknowledgement so a hail there does not dead-end
-- in silence. It offers no task, grants nothing, changes no state and speaks for
-- no other NPC. Replace or delete these scripts when the real Tier 8/9 port lands.

local M = {}

local lines = {
    [484102] = "The Silent Schism is not restored.",            -- Dvalger Quickwrench, shiningcity
    [484053] = "The work of Kernagir is not restored.",          -- Schelly Starflight, shiningcity
    [481071] = "The Fungal Bloom is not restored.",              -- Adeenas, fungalforest
    [481120] = "The work of the Fungal Forest is not restored.", -- Orgus Shrivstem, fungalforest
    [481093] = "The work of the Fungal Forest is not restored.", -- Deagus the Fungrotect, fungalforest
    [487046] = "Bonfire of the Adherents is not restored.",      -- Gweddon Tinkertasker, lichencreep
    [487053] = "The work of Lichen Creep is not restored.",      -- Inventor Biddlebokk, lichencreep
    [490061] = "Fire in the Hole is not restored.",              -- Gotonur, brellstemple
    [489007] = "Kill the Hatchlings is not restored.",           -- Gihbra Artinguard, stonesnake
}

function M.say(e)
    local npc = e.self
    if not npc then
        return
    end
    local line = lines[npc:GetNPCTypeID()]
    if line then
        npc:Say(line)
    end
end

return M
