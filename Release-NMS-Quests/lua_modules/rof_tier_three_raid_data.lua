return {
    chelsith = {
        tier=3, template=921140, name="Champions of the People", zone=763, version=31,
        contact_zone=763, contact=304105174, placement=304105374, request="raid", enter="enter",
        group_entry=3040547, partisan=2076363, first_mission=3040546,
        prior={304122006,304122007,304122008},
        entry_point={-4,424,267.237,0}, return_point={5,986,142.91,0},
        events={{
            id=304123001, name="Champions of the People", lockout="Champions of the People Victory",
            achievement=2076365, component=2100029,
            boss=304123100, guard=304123101, guard_second=304123104,
            guide=304123102, cache=304123103, waves={3,4},
            orders={
                "Intercept the court's banner guard before it reaches the assembly.",
                "A reserve company is moving in from the aisle. Hold the boundary.",
            },
            guide_pad={10,424,267.239868,0}, cache_pad={-1,411,267.236328,0},
            pads={{31,424,267.24292,0},{34,405,267.271637,0},{39,442,267.242096,0},{53,424,267.248871,0}},
        }},
    },
    shadow = {
        tier=3, template=921141, name="Dispelling the Shadows", zone=764, version=31,
        contact_zone=764, contact=304105177, placement=304105377, request="large", enter="go",
        partisan=2076443, first_mission=3040551, chelsith_gate=304123001,
        prior={304122006,304122007,304122008,304123001},
        entry_point={741,1990,159.215,0}, return_point={134,1180,30.49738,0},
        events={{
            id=304123002, name="Dispelling the Shadows", lockout="Dispelling the Shadows Victory",
            achievement=2076445, component=2100079,
            boss=304123120, guard=304123121, guard_second=304123124,
            guide=304123122, cache=304123123, shawl_cache=304123125, waves={2,4},
            orders={
                "Drive the lantern thieves out of the overlook before they can close it.",
                "The inner watch has reached the gallery. Clear a path to the commander.",
            },
            guide_pad={727,1988,159.215363,0}, cache_pad={742,1978,159.215363,0},
            shawl_pad={741,1990,159.215,0},
            pads={{715,1981,159.215378,0},{715,1968,159.215363,0},{706,1961,160.263657,0},{725,1973,159.215363,0}},
        }},
    },
}
