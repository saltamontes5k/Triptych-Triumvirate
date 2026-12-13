-- Authored placements measured on retained floors and navigation mesh.
local data = {
    ["contacts"] = {
        [472055] = {
            ["zone"] = 472,
            ["spawn"] = 127097,
            ["requests"] = {
                ["stand"] = {304126001},
            },
            ["text"] = "Ask me where you can stand with the fort.",
        },
        [472059] = {
            ["zone"] = 472,
            ["spawn"] = 127111,
            ["enter"] = {1},
            ["text"] = "Say ready if you have Vurig's assignment.",
        },
        [474036] = {
            ["zone"] = 474,
            ["spawn"] = 127182,
            ["requests"] = {
                ["willing"] = {304126002},
            },
            ["enter"] = {2},
            ["text"] = "If you are willing to study the breach, I can assign your group. Say provide for the device or ready to enter.",
        },
        [470000] = {
            ["zone"] = 470,
            ["spawn"] = 125709,
            ["requests"] = {
                ["heroic journey"] = {304126003, 304126004, 304126005, 304126006},
            },
            ["text"] = "Ask about a heroic journey if you can help me.",
        },
        [304126100] = {
            ["zone"] = 470,
            ["requests"] = {
                ["trust"] = {304126007, 304126008},
                ["more of us"] = {304126009, 304126010, 304126011},
            },
            ["enter"] = {3, 4, 5},
            ["text"] = "Ask about trust or more of us. Say ready to enter your group's assignment.",
        },
    },
    ["find_telivar"] = 304126006,
    ["merit"] = {
        [472009] = true,
        [472010] = true,
        [472011] = true,
        [472013] = true,
        [472014] = true,
        [472017] = true,
    },
    ["telivar_watch"] = {
        [125765] = true,
        [125766] = true,
        [125779] = true,
        [125780] = true,
    },
    ["missions"] = {
        {
            ["task"] = 304126001,
            ["zone"] = 472,
            ["version"] = 35,
            ["out"] = {472, 1964.0, 1451.0, 4.95477, 0},
            ["guide"] = 304126101,
            ["brief"] = "Say advance when the company is ready. Repel the two pushes and speak with the released dragorn.",
            ["short"] = "oldbloodfield",
            ["entry"] = {1842.0, 1597.0, 4.95477, 0},
            ["waves"] = {
                {
                    ["npc"] = 304126102,
                    ["activity"] = 0,
                    ["pads"] = {
                        {1836.3431, 1602.6569, 4.95477, 0},
                        {1836.3431, 1591.3431, 4.95477, 0},
                        {1830.0, 1597.0, 4.95477, 0},
                        {1842.0, 1585.0, 4.95477, 0},
                        {1850.4853, 1588.5147, 4.95477, 0},
                        {1858.0, 1597.0, 4.95477, 0},
                    },
                },
                {
                    ["npc"] = 304126103,
                    ["activity"] = 1,
                    ["pads"] = {
                        {1836.3431, 1602.6569, 4.95477, 0},
                        {1836.3431, 1591.3431, 4.95477, 0},
                        {1830.0, 1597.0, 4.95477, 0},
                        {1842.0, 1585.0, 4.95477, 0},
                        {1850.4853, 1588.5147, 4.95477, 0},
                        {1858.0, 1597.0, 4.95477, 0},
                    },
                },
            },
        },
        {
            ["task"] = 304126002,
            ["zone"] = 473,
            ["version"] = 35,
            ["out"] = {474, 363.0, 1577.0, 160.88893, 0},
            ["guide"] = 304126105,
            ["brief"] = "Say provide for an Epositrig. Say advance to face the portal guard. Three assigned players must use their devices on each weakened guard.",
            ["short"] = "precipiceofwar",
            ["entry"] = {985.0, -1110.0, 281.00217, 0},
            ["waves"] = {
                {
                    ["npc"] = 304126110,
                    ["activity"] = 1,
                    ["pads"] = {
                        {985.0, -1102.0, 281.00217, 0},
                        {977.609, -1106.9385, 281.00217, 0},
                        {979.3431, -1115.6569, 281.00217, 0},
                    },
                },
                {
                    ["npc"] = 304126111,
                    ["activity"] = 2,
                    ["pads"] = {
                        {985.0, -1102.0, 281.00217, 0},
                        {977.609, -1106.9385, 281.00217, 0},
                        {979.3431, -1115.6569, 281.00217, 0},
                        {993.4853, -1101.5147, 281.00217, 0},
                    },
                },
            },
        },
        {
            ["task"] = 304126009,
            ["zone"] = 470,
            ["version"] = 35,
            ["out"] = {470, 28.0, -20.0, -19.45765, 0},
            ["guide"] = 304126118,
            ["brief"] = "Say advance to clear each patrol in turn.",
            ["short"] = "discord",
            ["entry"] = {787.5, -100.875, 15.08075, 0},
            ["waves"] = {
                {
                    ["npc"] = 304126112,
                    ["activity"] = 0,
                    ["pads"] = {
                        {787.5, -92.875, 15.08075, 0},
                        {780.109, -97.8135, 15.08075, 0},
                        {781.8431, -106.5319, 15.08075, 0},
                        {787.5, -112.875, 15.08075, 0},
                    },
                },
                {
                    ["npc"] = 304126113,
                    ["activity"] = 1,
                    ["pads"] = {
                        {787.5, -92.875, 15.08075, 0},
                        {780.109, -97.8135, 15.08075, 0},
                        {781.8431, -106.5319, 15.08075, 0},
                        {787.5, -112.875, 15.08075, 0},
                        {795.9853, -109.3603, 15.08075, 0},
                        {803.5, -100.875, 15.08075, 0},
                    },
                },
                {
                    ["npc"] = 304126114,
                    ["activity"] = 2,
                    ["pads"] = {
                        {787.5, -92.875, 15.08075, 0},
                    },
                },
            },
        },
        {
            ["task"] = 304126010,
            ["zone"] = 470,
            ["version"] = 36,
            ["out"] = {470, 28.0, -20.0, -19.45765, 0},
            ["guide"] = 304126115,
            ["brief"] = "Say advance to clear the guards. Then say escort and stay with me until we reach shelter.",
            ["short"] = "discord",
            ["entry"] = {789.125, -86.875, 15.08075, 0},
            ["escort"] = {789.125, -98.875, 15.08075, 0},
            ["waves"] = {
                {
                    ["npc"] = 304126116,
                    ["activity"] = 0,
                    ["pads"] = {
                        {789.125, -78.875, 15.08075, 0},
                        {781.734, -83.8135, 15.08075, 0},
                        {783.4681, -92.5319, 15.08075, 0},
                        {797.6103, -78.3897, 15.08075, 0},
                    },
                },
                {
                    ["npc"] = 304126117,
                    ["activity"] = 2,
                    ["pads"] = {
                        {789.125, -78.875, 15.08075, 0},
                    },
                },
            },
        },
        {
            ["task"] = 304126011,
            ["zone"] = 470,
            ["version"] = 37,
            ["out"] = {470, 28.0, -20.0, -19.45765, 0},
            ["guide"] = 304126118,
            ["brief"] = "Say advance at each opening to challenge the council guard.",
            ["short"] = "discord",
            ["entry"] = {787.5, -100.875, 15.08075, 0},
            ["waves"] = {
                {
                    ["npc"] = 304126119,
                    ["activity"] = 0,
                    ["pads"] = {
                        {787.5, -92.875, 15.08075, 0},
                    },
                },
                {
                    ["npc"] = 304126120,
                    ["activity"] = 1,
                    ["pads"] = {
                        {787.5, -92.875, 15.08075, 0},
                    },
                },
                {
                    ["npc"] = 304126121,
                    ["activity"] = 2,
                    ["pads"] = {
                        {787.5, -92.875, 15.08075, 0},
                    },
                },
                {
                    ["npc"] = 304126122,
                    ["activity"] = 3,
                    ["pads"] = {
                        {787.5, -92.875, 15.08075, 0},
                    },
                },
            },
        },
    },
}

-- The separate Stardouser request only affects progression beyond Void F.
local stardouser = require("rof2_sod_void_g_data").stardouser
table.insert(data.missions, stardouser)
local telivar = data.contacts[304126100]
table.insert(telivar.enter, #data.missions)
telivar.requests["stardouser"] = {stardouser.task}
telivar.text = telivar.text .. " Ask about Stardouser after your meeting."
table.insert(data.contacts[304126100].enter, #data.missions)
return data
