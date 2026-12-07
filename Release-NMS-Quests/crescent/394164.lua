-- Master Vanguard Regan (394164) - Wanderlust Guild chain.
-- The previous ID-keyed script offered task ids (3039401+) that do not exist
-- in this server's task table, so it shadowed the working Perl chain and left
-- the loadstone augmentation unobtainable. Offer the live 600050/6002xx chain.
local chain = {
    600050, -- On Guard (#1)
    600207, -- The Crossroads (#2)
    600208, -- Far Afield (#3)
    600209, -- Into the Reeds (#4)
    600212, -- All Abuzz (#5)
    600224, -- Northbound Trails (#6)
    600225, -- Pie-Eyed Pipers (#7)
    600226, -- West of the Mesa (#8)
    600227, -- Spring in Your Step (#9)
    600228, -- Into the Mines (#10)
    600200, -- Into the Spine (#11)
    600201, -- Meet Your Map Maker (#12)
    600205, -- The Journey Beyond (#16)
    600229, -- Into the Reliquary (#18)
}

local function done(id)
    local v = eq.is_task_completed(id)
    return v == 1 or v == true
end

function event_say(e)
    local msg = e.message:lower()
    if msg:find("hail", 1, true) then
        e.self:Say("Welcome to the Wanderlust Guild, " .. e.other:GetCleanName() .. ". Ask to [explore] when you are ready for another journey.")
    end
    if msg:find("explore", 1, true)
        or msg:find("do this", 1, true)
        or msg:find("seek out the crossroads", 1, true)
        or msg:find("into the reeds", 1, true)
        or msg:find("northbound trails", 1, true)
        or msg:find("west of the mesa", 1, true)
        or msg:find("spring in your step", 1, true)
        or msg:find("into the mines", 1, true)
        or msg:find("into the Spine", 1, true)
        or msg:find("meet your map maker", 1, true)
        or msg:find("abroad again", 1, true)
    then
        for _, id in ipairs(chain) do
            local active = eq.is_task_active(id)
            if not done(id) and active ~= 1 and active ~= true then
                eq.task_selector({ id })
                return
            end
        end
        e.self:Say("Finish your current exploration before asking for another journey.")
    end
    -- Mesa cross-zone dialogue must survive this repair.
    require('achievement_quest_mesa').cross_say(e)
end
