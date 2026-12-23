-- global/items/976215.lua -- Bag of Mysterious Seeds (Favor of Tunare, task 700226).
--
-- The bag had no script: right-clicking it did nothing. At any of the ten
-- planting sites below, a click now credits that site's explore activity
-- (while it is still active) and wakes a tiny treant. The bag is not
-- consumed -- the same bag has to plant all ten sites.
--
-- The boxes are the live task_activities 700226 boxes (activitytype 5) after
-- v583. They are server X,Y,Z; the client's /loc prints Y,X,Z. Use the area
-- check against those server coordinates, never the client /loc order.

local TASK_ID = 700226
local TINY_TREANT = 344317

-- The ten planting areas, mirroring task_activities 700226 (activitytype 5),
-- by activity id. v583 corrected the live boxes; this table must match them.
-- { activity, zone, min_x, min_y, min_z, max_x, max_y, max_z }
local PLANT_SITES = {
    {  1, 116,  -120, -7679, 145,     0, -7559, 180 }, -- Eastern Wastes, behind Sleeper's Tomb
    {  2, 100,  1199, -3303,  60,  1319, -3183, 170 }, -- Stonebrunt Mountains, among the Kolbok
    {  3, 165, -1160, -1120,-235, -1040, -1000,-185 }, -- Shadeweaver's Thicket, brigand camp
    {  4,  93,  3555, -3374, 215,  3675, -3254, 310 }, -- The Overthere, safe corner
    {  5,  56,  1431, -1136,-200,  1551, -1016,-125 }, -- Steamfont Mountains, druid valley
    {  6,  27,  -993, -1020,   5,  -953,  -980,  25 }, -- Lavastorm Mountains, near Najena
    {  7,  85,  -190,  1840, 105,   -70,  1960, 165 }, -- Lake of Ill Omen, explorer tower
    {  8,  25,  -820,   395, -15,  -700,   515,   0 }, -- Nektulos Forest, wizard spires
    {  9,  20,  -450,   -65, -45,  -330,    55,   0 }, -- Kithicor Forest, by the lake
    { 10,  50,   700,  5350, -10,   820,  5470,  25 }, -- Rathe Mountains, druid rings
}

local function site_at(zone_id, x, y, z)
    for _, s in ipairs(PLANT_SITES) do
        if zone_id == s[2]
            and x >= s[3] and x <= s[6]
            and y >= s[4] and y <= s[7]
            and z >= s[5] and z <= s[8] then
            return s[1]
        end
    end
    return nil
end

function event_item_click(e)
    -- Item scripts put the clicking Client in e.owner; e.self is the ItemInstance.
    local client = e.owner
    if not client then return end

    if not client:IsTaskActive(TASK_ID) then
        client:Message(15, "The seeds are silent in your hand. The Avatar of Tunare in Greater Faydark may have a use for them.")
        return
    end

    local activity = site_at(eq.get_zone_id(), client:GetX(), client:GetY(), client:GetZ())
    if not activity then
        client:Message(15, "The seeds stir, but this is not the soil the Avatar described. Read the task's planting clues.")
        return
    end

    if client:IsTaskActivityActive(TASK_ID, activity) then
        client:UpdateTaskActivity(TASK_ID, activity, 1)
    end

    client:Message(4, "As you drop a mysterious seed onto the ground, you watch in bewilderment as the seed instantly transforms into a tiny treant! You've always wondered where those treants came from.")
    eq.spawn2(TINY_TREANT, 0, 0, client:GetX(), client:GetY(), client:GetZ(), client:GetHeading())
end
