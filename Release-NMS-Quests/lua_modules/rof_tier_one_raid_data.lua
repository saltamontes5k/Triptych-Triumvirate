local raids = {
    lockout_seconds = 5 * 86400, -- Authored candidate; historical duration unverified.
    shard = {
        name = "High Priest Syltetzalvek", zone = 752, version = 31, template = 921100,
        contact = 752109, placement = 155255, request = "army", enter = "ready",
        partisan = 2075225, first_mission = 3040553, conqueror = 2075240,
        boss = 304121100, guard = 304121101, guide = 304121102, cache = 304121103,
        return_point = {65.125, 170.375, 0.5, 68},
        pads = {{2183, -208, -298.09197, 0}, {2190, -223, -298.09221, 0}, {2191, -186, -298.09199, 0}},
        cache_pad = {2169, -219, -298.09222, 0},
        waves = {2, 3},
        orders = {
            "Hold the approaches while the scouts search the passage.",
            "The High Priest has sent his reserves. Hold this ground.",
        },
    },
    kael = {
        name = "The Madness of King Tormax", zone = 754, version = 31, template = 921101,
        contact = 754177, placement = 154776, request = "large", enter = "go",
        partisan = 2075425, first_mission = 3040564, conqueror = 2075440,
        boss = 304121120, guard = 304121121, guide = 304121122, cache = 304121123,
        return_point = {1667.75, -919.75, -179.438, 55},
        pads = {{1681, -920, -179.4375, 0}, {1684, -939, -179.4375, 0}, {1689, -902, -179.4375, 0}},
        cache_pad = {1659, -939, -179.71143, 0},
        waves = {3, 2, 2},
        orders = {
            "Break the royal guard before the next company reaches the hall.",
            "Reinforcements have reached the dais. Keep them from forming a line.",
            "The King's last company advances.",
        },
    },
    crystal = {
        name = "Danela's Stand", zone = 756, version = 31, template = 921102,
        contact = 756070, placement = 153061, request = "raid", enter = "go",
        partisan = 2075625, first_mission = 3040569, conqueror = 2075640,
        boss = 304121140, guard = 304121141, guide = 304121142, cache = 304121143,
        return_point = {229, -255, -401.344, 256},
        pads = {{513, 459, -375.34375, 0}, {521, 470, -375.34375, 0}, {506, 441, -375.34375, 0}, {493, 453, -375.34375, 0}},
        cache_pad = {528, 448, -375.34375, 0},
        waves = {2, 4},
        orders = {
            "Break the raiders at the junction so the wounded can leave.",
            "The main company is coming down the tunnel. Keep the retreat open.",
        },
    },
    east = {
        name = "Zeixshi-Kar's Shard", zone = 755, version = 31, template = 921103,
        partisan = 2075520, first_mission = 3040559, conqueror = 2075540,
        boss = 304121160, guard = 304121161, guide = 304121162, cache = 304121163,
        return_point = {-265, -7700, 186.25357, 0},
        portal = {id=248, popup=304121430, x=-275, y=-7700, z=187.34131},
        pads = {{81, -7225, 158.15625, 0}, {75, -7208, 158.15625, 0}, {74, -7247, 158.15625, 0}, {61, -7227, 158.15625, 0}},
        cache_pad = {114, -7238, 158.15625, 0},
        prior = {"kael", "crystal"},
        waves = {3, 4},
        orders = {
            "The outer watch is drawing near. Drive it back from the ridge.",
            "The dragon's reserves have taken the field. Clear the ground for the raid.",
        },
    },
}

return raids
