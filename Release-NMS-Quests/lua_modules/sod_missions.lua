-- sod_missions.lua -- SoD mission scene configs (v466).
-- Re-authored from nightstalker6669's native-scene missions:
--   Murdunk (their migrations/rathe, task 920222, zone 476 korascian):
--     exact interception shape -- pool 44, 45s waves, 35 kills, max 9
--     escaped, escape point (-950, 3111, -15), troops at (25, -1, z).
--   Rain of Ruin / Safe Passage (their sod/kithicor volume, tasks
--     920191/920192): army battle + refugee defense in oldkithicor.
--   The Undead Surge (their sod/oceangreen volume): village defense.
-- start_players is 1 across the board -- multiclass solos wild here.
-- Scene driving lives in sod_scene.lua; task ids live in the 3041xx band.

local D = {}

D.troop_bases = {
    475015, 475026, 475027, 475028, 475030, 475031, 475032, 475033,
}

D.missions = {
    murdunk = {
        task        = 304114,
        zone        = "korascian",
        version     = 61,
        controller  = 478870,
        name        = "Murdunk's Last March",
        mode        = "intercept",
        troops      = {
            478850, 478851, 478852, 478853, 478854, 478855, 478856, 478857,
            478858, 478859, 478860, 478861, 478862, 478863, 478864, 478865,
        },
        origins     = { 25.0, -1.0, 5.625 },   -- per-troop z jitter added by driver
        escape      = { -950, 3111, -15 },
        escape_radius     = 8,
        escape_tolerance  = 12,
        pool              = 44,
        interval_seconds  = 45,
        required_kills    = 35,
        max_escaped       = 9,
        start_players     = 1,
        wave_size         = 2,
        fail_guard        = nil,
        win_line    = "The march on Murdunk's encampment is broken -- not one column slipped through!",
        fail_line   = "Too many Rallosians reached Murdunk's encampment. The march resumes!",
        start_line  = "Rallosian reinforcements are on the march -- intercept them before they reach Murdunk's encampment!",
    },

    rain_of_ruin = {
        task        = 304115,
        zone        = "oldkithicor",
        version     = 61,
        controller  = 478871,
        name        = "Rain of Ruin",
        mode        = "battle",
        troops      = {
            478866, 478867, 478868, 478869,   -- Obliteration assault clones
        },
        origins     = { -1500.0, 2200.0, 20.0 },
        escape      = nil,
        pool              = 40,
        interval_seconds  = 40,
        required_kills    = 30,
        max_escaped       = 999,
        start_players     = 1,
        wave_size         = 3,
        fail_guard        = { npcs = { 478874, 478875, 478876 }, label = "the Army of Light camp" },
        fail_line   = "The Army of Light camp has burned. The woods belong to the Obliteration.",
        win_line    = "The Obliteration assault breaks against the Light's line -- the woods hold!",
        start_line  = "The Obliteration comes in force -- hold the Army of Light camp!",
    },

    safe_passage = {
        task        = 304116,
        zone        = "oldkithicor",
        version     = 61,
        controller  = 478872,
        name        = "Safe Passage",
        mode        = "defend",
        troops      = {
            478866, 478867, 478868, 478869,
        },
        origins     = { -1500.0, 2200.0, 20.0 },
        escape      = nil,
        pool              = 24,
        interval_seconds  = 35,
        required_kills    = 18,
        max_escaped       = 999,
        start_players     = 1,
        wave_size         = 2,
        fail_guard        = { npcs = { 478874, 478875, 478876 }, label = "the refugee column" },
        fail_line   = "The refugee column is lost. Safe passage dies with it.",
        win_line    = "The refugees breathe again -- the road to the rift is open.",
        start_line  = "Refugees are moving for the rift -- shield the column from the Obliteration hunters!",
    },

    undead_surge = {
        task        = 304118,
        zone        = "oceangreenvillage",
        version     = 61,
        controller  = 478873,
        name        = "The Undead Surge",
        mode        = "battle",
        troops      = {
            467047, 467048, 467051, 467054, 467057,   -- plague dead of the village
        },
        origins     = { 10.0, -20.0, 3.0 },
        escape      = nil,
        pool              = 36,
        interval_seconds  = 40,
        required_kills    = 28,
        max_escaped       = 999,
        start_players     = 1,
        wave_size         = 3,
        fail_guard        = { npcs = { 478877, 478878 }, label = "the village watchfire" },
        fail_line   = "The watchfire falls -- the village is overrun by the plague dead.",
        win_line    = "The surge recedes -- the watchfire still burns!",
        start_line  = "The plague dead rise in the village streets -- hold the watchfire!",
    },
}

-- Shared actor rows for the mission npcs (see migration v466):
--   478870 murdunk controller   478871 rain_of_ruin controller
--   478872 safe_passage ctrl    478873 undead_surge controller
--   478850-865 Rallosian reinforcement troops (clones of the 475xxx
--              Rallosian line, renamed)
--   478866-869 Obliteration assault clones (oldkithicor strike mobs)
--   478874-876 a Kithicor refugee (Light-camp civilians)
--   478877-878 oceangreen village watchmen (guard npcs)

D.controller_for = function(zone, version)
    for key, cfg in pairs(D.missions) do
        if cfg.zone == zone and cfg.version == version then
            return key, cfg
        end
    end
    return nil
end

return D
