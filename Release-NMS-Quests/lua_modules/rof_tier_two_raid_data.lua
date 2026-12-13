local layout = require("rof_tier_two_raid_layout")

local tier_one = {921100, 921101, 921102, 921103}
local xorbb_prerequisites = {304122001, 304122003, 304122004, 304122005}

local raids = {
    lockout_seconds=5*24*60*60,
    zalikor = {
        template=921120, name="A Feast for Zalikor", zone=757, version=31,
        contact_zone=757, contact=757047, placement=152281, request="raid", enter="ready",
        partisan=2075725, first_mission=3040491, prior=tier_one,
        events={{id=304122001, achievement=2075740, component=2075740,
            boss=304122100, guard=304122101, guide=304122102, cache=304122103,
            waves={2,3}, orders={
                "Hold the nursery approaches while the wardens clear the passage.",
                "The outer guards are falling back. Hold both approaches.",
            }}},
    },
    velishan = {
        template=921121, name="Velishan's Revenge", zone=757, version=32,
        contact_zone=757, contact=757071, placement=152384, request="avenge", enter="willing",
        prior=tier_one,
        events={{id=304122002, achievement=2075740, component=2075741,
            boss=304122112, guard=304122113, guide=304122114, cache=304122115,
            waves={3,2}, orders={
                "Break the patrol at the edge of the clearing.",
                "The reserves are drawing close. Hold the clearing.",
            }}},
    },
    oak = {
        template=921122, name="Heart of the Oak", zone=758, version=31,
        contact_zone=728, contact=728985, placement=304102441, request="willing", enter="go",
        partisan=2075820, first_mission=3040524, prior=tier_one,
        events={{id=304122003, achievement=2075840, component=2075840,
            boss=304122124, guard=304122125, guide=304122126, cache=304122127,
            waves={2,4}, orders={
                "The first rootwardens have taken the path. Open a lane.",
                "Roots are closing around the camp. Clear the second company.",
            }}},
    },
    queen = {
        template=921123, name="Grelleth, Her Majesty the Queen", zone=759, version=31,
        contact_zone=759, contact=759007, placement=154153, request="raid", enter="ready", group_entry=3040533,
        partisan=2075920, first_mission=3040532, prior=tier_one,
        events={{id=304122004, achievement=2075940, component=2075940,
            boss=304122136, guard=304122137, guide=304122138, cache=304122139,
            waves={3,3}, orders={
                "The palace guard is advancing. Keep it away from the entrance.",
                "The Queen's reserve company is entering the court.",
            }}},
    },
    chapterhouse = {
        template=921124, name="A Matter of Life and Death", zone=760, version=31,
        contact_zone=760, contact=760003, placement=152452, request="raid", enter="go", group_entry=3040541,
        partisan=2076020, first_mission=3040540, prior=tier_one,
        events={{id=304122005, achievement=2076040, component=2076040,
            boss=304122148, guard=304122149, guide=304122150, cache=304122151,
            waves={2,3}, orders={
                "The first sentries have answered the alarm. Keep the passage open.",
                "The burial guard is moving to cut off the retreat.",
            }}},
    },
    xorbb = {
        template=921125, name="Valley of King Xorbb", zone=753, version=31,
        contact_zone=753, contact=753036, placement=155845, request="large", enter="valley",
        partisan=2075325, first_mission=3040493, prior=xorbb_prerequisites, tier_two_prior=true,
        events={
            {id=304122006, achievement=2075340, component=2075340,
                boss=304122160, guard=304122161, guide=304122162, cache=304122163,
                waves={2,3}, orders={
                    "Clear the outer watch before approaching the gate.",
                    "The gate crew is taking position. Drive them back.",
                }},
            {id=304122007, achievement=2075340, component=2075341,
                boss=304122172, guard=304122173, guide=304122174, cache=304122175,
                waves={3,3}, orders={
                    "The furnace crew is securing the passage.",
                    "Clear the second crew before the forecourt overheats.",
                }},
            {id=304122008, achievement=2075340, component=2075342,
                boss=304122184, guard=304122185, guide=304122186, cache=304122187,
                waves={3,4}, orders={
                    "The inner watch has reached the court.",
                    "The king's last reserves are coming through the passage.",
                }},
        },
    },
}

local names = {
    [304122001]="A Feast for Zalikor", [304122002]="Velishan's Revenge",
    [304122003]="Heart of the Oak", [304122004]="Grelleth, Her Majesty the Queen",
    [304122005]="A Matter of Life and Death", [304122006]="Guardian of the Gate",
    [304122007]="Yymp the Infernal", [304122008]="The Return of King Xorbb",
}

for _, key in ipairs({"zalikor", "velishan", "oak", "queen", "chapterhouse", "xorbb"}) do
    local spec = raids[key]
    local scene = layout[key]
    spec.entry_point = scene.entry
    spec.return_point = scene.exit
    for index, event in ipairs(spec.events) do
        event.guide_pad, event.cache_pad, event.pads = unpack(scene[index])
        event.name = names[event.id]
        event.lockout = event.name .. " Victory"
        event.previous = index > 1 and raids[key].events[index - 1].id or nil
    end
end

for key, spec in pairs(require("rof_tier_three_raid_data")) do
    raids[key] = spec
end

raids.corrupted_tov = require("rof_corrupted_tov_data")
local sod_void_g = require("rof2_sod_void_g_data")
raids.sod_korafax = sod_void_g.korafax
raids.sod_tower = sod_void_g.tower

function raids.storage(spec)
    if spec.sod_void_g then return "sod_void_g_raid" end
    if spec.corrupted_tov then return "rof_corrupted_tov_raid" end
    return spec.tier == 3 and "rof_tier_three_raid" or "rof_tier_two_raid"
end

return raids
