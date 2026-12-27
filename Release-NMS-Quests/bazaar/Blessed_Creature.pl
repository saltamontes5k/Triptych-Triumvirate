# Blessed_Creature.pl - The Bazaar (zone 151)
# Aviak guide to the Blessings of the Gods: Rank I (Devotion / the idol) and
# Rank II (the Favor / the god's quest), all 16 deities plus the Agnostic path.
#
# READ-ONLY: this NPC never assigns tasks, summons items, or changes blessing
# buckets. It tells the player what to do next; the Keepers of Devotion, the
# avatars and the task system remain the single authority.
#
# Placement: npc 12000213, spawngroup 5004507, Bazaar v0 (29,-653,25,h256),
# moved from (20,-642,25) by the v609 migration to stand with the new
# Spoiled_Creature. Original placement was the v601 migration.
# Data checked against live peq: tasks, task_activities, spawn2/grid, items,
# tradeskill_recipe, bestiary, 2026-12-23. Pages show /loc in client order
# (Y, X, Z); the source DB anchors are server X,Y,Z and are only in comments.
# Helper plugins: NMS_general.pl (NPCTell), deity_blessings.pl (rank/state).

my @BC_ORDER = qw(
    bertoxxulous brell cazic erollisi bristlebane innoruuk karana mithaniel
    prexus quellious rallos rodcet solusek tribunal tunare veeshan
);

# Rank I metadata. unfired_triv / fire_triv and fire_safe (=1 means the firing
# recipe has nofail=1) come from the live tradeskill_recipe rows (Pottery 69).
# Gem names are the exact item names; gem_base is the base gem for reference.
my %BC_R1 = (
    bertoxxulous => {
        name => "Bertoxxulous",
        deity_id => 201,
        task => 700001,
        idol => "Golden Idol of Bertoxxulous",
        unfired => "Unfired Idol of Bertoxxulous",
        gem => "Imbued Black Sapphire",
        gem_base => "Black Sapphire",
        unfired_triv => 335,
        fire_triv => 15,
        fire_safe => 1,
    },
    brell => {
        name => "Brell Serilis",
        deity_id => 202,
        task => 700002,
        idol => "Golden Idol of Brell Serilis",
        unfired => "Unfired Idol of Brell Serilis",
        gem => "Imbued Ruby",
        gem_base => "Ruby",
        unfired_triv => 335,
        fire_triv => 15,
        fire_safe => 1,
    },
    cazic => {
        name => "Cazic-Thule",
        deity_id => 203,
        task => 700003,
        idol => "Golden Idol of Cazic-Thule",
        unfired => "Unfired Idol of Cazic-Thule",
        gem => "Imbued Amber",
        gem_base => "Amber",
        unfired_triv => 335,
        fire_triv => 15,
        fire_safe => 1,
    },
    erollisi => {
        name => "Erollisi Marr",
        deity_id => 204,
        task => 700004,
        idol => "Golden Idol of Erollisi Marr",
        unfired => "Unfired Idol of Erollisi Marr",
        gem => "Imbued Rose Quartz",
        gem_base => "Star Rose Quartz",
        unfired_triv => 335,
        fire_triv => 15,
        fire_safe => 1,
    },
    bristlebane => {
        name => "Bristlebane",
        deity_id => 205,
        task => 700005,
        idol => "Golden Idol of Bristlebane",
        unfired => "Unfired Idol of Bristlebane",
        gem => "Imbued Peridot",
        gem_base => "Peridot",
        unfired_triv => 335,
        fire_triv => 34,
        fire_safe => 0,
    },
    innoruuk => {
        name => "Innoruuk",
        deity_id => 206,
        task => 700006,
        idol => "Golden Idol of Innoruuk",
        unfired => "Unfired Idol of Innoruuk",
        gem => "Imbued Sapphire",
        gem_base => "Sapphire",
        unfired_triv => 335,
        fire_triv => 34,
        fire_safe => 0,
    },
    karana => {
        name => "Karana",
        deity_id => 207,
        task => 700007,
        idol => "Golden Idol of Karana",
        unfired => "Unfired Idol of Karana",
        gem => "Imbued Plains Pebble",
        gem_base => "Plains Pebble",
        unfired_triv => 335,
        fire_triv => 15,
        fire_safe => 1,
    },
    mithaniel => {
        name => "Mithaniel Marr",
        deity_id => 208,
        task => 700008,
        idol => "Golden Idol of Mithaniel Marr",
        unfired => "Unfired Idol of Mithaniel Marr",
        gem => "Imbued Diamond",
        gem_base => "Diamond",
        unfired_triv => 335,
        fire_triv => 15,
        fire_safe => 1,
    },
    prexus => {
        name => "Prexus",
        deity_id => 209,
        task => 700009,
        idol => "Golden Idol of Prexus",
        unfired => "Unfired Idol of Prexus",
        gem => "Imbued Black Pearl",
        gem_base => "Black Pearl",
        unfired_triv => 335,
        fire_triv => 15,
        fire_safe => 1,
    },
    quellious => {
        name => "Quellious",
        deity_id => 210,
        task => 700010,
        idol => "Golden Idol of Quellious",
        unfired => "Unfired Idol of Quellious",
        gem => "Imbued Topaz",
        gem_base => "Topaz",
        unfired_triv => 252,
        fire_triv => 15,
        fire_safe => 1,
    },
    rallos => {
        name => "Rallos Zek",
        deity_id => 211,
        task => 700011,
        idol => "Golden Idol of Rallos Zek",
        unfired => "Unfired Idol of Rallos Zek",
        gem => "Imbued Jade",
        gem_base => "Jade",
        unfired_triv => 335,
        fire_triv => 38,
        fire_safe => 0,
    },
    rodcet => {
        name => "Rodcet Nife",
        deity_id => 212,
        task => 700012,
        idol => "Golden Idol of Rodcet Nife",
        unfired => "Unfired Idol of Rodcet Nife",
        gem => "Imbued Opal",
        gem_base => "Opal",
        unfired_triv => 335,
        fire_triv => 15,
        fire_safe => 1,
    },
    solusek => {
        name => "Solusek Ro",
        deity_id => 213,
        task => 700013,
        idol => "Golden Idol of Solusek Ro",
        unfired => "Unfired Idol of Solusek Ro",
        gem => "Imbued Fire Opal",
        gem_base => "Fire Opal",
        unfired_triv => 335,
        fire_triv => 15,
        fire_safe => 1,
    },
    tribunal => {
        name => "the Tribunal",
        deity_id => 214,
        task => 700014,
        idol => "Golden Idol of the Tribunal",
        unfired => "Unfired Idol of the Tribunal",
        gem => "Imbued Ivory",
        gem_base => "Ivory",
        unfired_triv => 335,
        fire_triv => 40,
        fire_safe => 0,
    },
    tunare => {
        name => "Tunare",
        deity_id => 215,
        task => 700015,
        idol => "Golden Idol of Tunare",
        unfired => "Unfired Idol of Tunare",
        gem => "Imbued Emerald",
        gem_base => "Emerald",
        unfired_triv => 242,
        fire_triv => 41,
        fire_safe => 0,
    },
    veeshan => {
        name => "Veeshan",
        deity_id => 216,
        task => 700016,
        idol => "Golden Idol of Veeshan",
        unfired => "Unfired Idol of Veeshan",
        gem => "Imbued Jacinth",
        gem_base => "Jacinth",
        unfired_triv => 335,
        fire_triv => 15,
        fire_safe => 0,
    },
);

my $BC_AGNOSTIC_R1 = {
    key => "agnostic",
    name => "Agnostic",
    task => 700017,
    idol => "Fired Idol",
    unfired => "Unfired Idol",
    gem => "Jacinth",
    gem_base => "Jacinth",
    unfired_triv => 38,
    fire_triv => 40,
    fire_safe => 0,
};
# Rank II pages, in the same order as @BC_ORDER. Each task comes from
# live tasks/task_activities (checked 2026-12-23); every activity appears in
# exactly one step's acts list as [activityid, goalcount]. Text uses /loc
# order (Y,X,Z); wandering targets say so. Extras hold the handout/order
# notes and Veeshan's twelve-question answer key.
my %BC_R2 = (
    bertoxxulous => {
        task => 700100,
        title => "Favor of Bertoxxulous",
        giver => "Avatar of Bertoxxulous",
        zone => "East Karana",
        steps => [
            { acts => [ [0, 1] ], text => "East Karana - HAIL the Avatar of Bertoxxulous at the gnoll camp, /loc -3026, -296, 97 (roams nearby), to take the task. Then East Freeport - HAIL Scheredin, Priest of Bertoxxulous, /loc -343, -1067, -58 (roams nearby). He hands you the five plague jars (one-time handout), and this hail credits this step." },
            { acts => [ [1, 1] ], text => "North Ro - HAIL a sandskimmer bat. /loc 1898, 668, 6 (roams nearby). Or target it and click the Virulent Olisteir Mold; hailing also credits, so the jar click is optional." },
            { acts => [ [2, 1] ], text => "North Ro - HAIL a mother rat. /loc 2812, 484, -17 (roams nearby). Or target it and click the Virulent Olisteir Mold; hailing also credits, so the jar click is optional." },
            { acts => [ [3, 1] ], text => "North Ro - HAIL a wiry coyote. /loc -1398, 1020, -24 (roams nearby). Or target it and click the Virulent Olisteir Mold; hailing also credits, so the jar click is optional." },
            { acts => [ [4, 1] ], text => "North Ro - HAIL a raging fire beetle. /loc 3941, 630, -19 (roams nearby). Or target it and click the Virulent Olisteir Mold; hailing also credits, so the jar click is optional." },
            { acts => [ [5, 1] ], text => "North Ro - HAIL a clever stonesnake. /loc -1406, 883, -12 (roams nearby). Or target it and click the Virulent Olisteir Mold; hailing also credits, so the jar click is optional." },
            { acts => [ [6, 1] ], text => "East Freeport - HAIL Scheredin, Priest of Bertoxxulous again. /loc -343, -1067, -58 (roams nearby). Report your North Ro work to him to advance; no item is handed in." },
            { acts => [ [7, 1] ], text => "Rathe Mountains - HAIL a frisky black bear. /loc 3744.4, 1862.6, 13.8 (roams nearby). Or target it and click the Bone-Eating Goo; hailing also credits, so the jar click is optional." },
            { acts => [ [8, 1] ], text => "Rathe Mountains - HAIL a content brown bear. /loc 4795, 1488, 16 (roams nearby). Or target it and click the Bone-Eating Goo; hailing also credits, so the jar click is optional." },
            { acts => [ [9, 1] ], text => "Rathe Mountains - HAIL a clumsy black bear. /loc 4787.4, 1489.3, 7 (roams nearby). Or target it and click the Bone-Eating Goo; hailing also credits, so the jar click is optional." },
            { acts => [ [10, 1] ], text => "East Freeport - HAIL Scheredin again. /loc -343, -1067, -58 (roams nearby). Report your Rathe Mountains work to him to advance; no item is handed in." },
            { acts => [ [11, 1] ], text => "Eastern Wastes - HAIL a keen driftwolf. /loc -468, -182, 26 (roams nearby). Or target it and click Augrins Cholerae; hailing also credits, so the jar click is optional." },
            { acts => [ [12, 1] ], text => "Eastern Wastes - HAIL a floppy snow hare. /loc -380, -100, 26 (roams nearby). Or target it and click Augrins Cholerae; hailing also credits, so the jar click is optional." },
            { acts => [ [13, 1] ], text => "East Freeport - HAIL Scheredin again. /loc -343, -1067, -58 (roams nearby). Report your Eastern Wastes work to him to advance; no item is handed in." },
            { acts => [ [14, 1] ], text => "Toxxulia Forest - HAIL a sinewy tiger. /loc -727, 2199, -27.1 (roams nearby). Or target it and click Fraechs Hidebloom; hailing also credits, so the jar click is optional." },
            { acts => [ [15, 1] ], text => "Toxxulia Forest - HAIL an endearing skunk. /loc 145.9, 2133, 23.4 (roams nearby). Or target it and click Fraechs Hidebloom; hailing also credits, so the jar click is optional." },
            { acts => [ [16, 1] ], text => "East Freeport - HAIL Scheredin again. /loc -343, -1067, -58 (roams nearby). Report your Toxxulia work to him to advance; no item is handed in." },
            { acts => [ [17, 1] ], text => "Lesser Faydark - HAIL Damaex the Unicorn. /loc 1082, -141, 12 (roams nearby). Or target Damaex and click Redrecths Scallops Plague; hailing also credits, so the jar click is optional." },
            { acts => [ [18, 1] ], text => "East Karana - HAIL the Avatar of Bertoxxulous at the gnoll camp. /loc -3026, -296, 97 (roams nearby). This final report completes the task." },
        ],
        extra => [
            "The five plague jars are a one-time handout and are not consumed. Each infect step can be credited by hailing alone, so the matching jar click is optional; the final report to the Avatar is required.",
        ],
    },
    brell => {
        task => 700109,
        title => "Favor of Brell Serilis",
        giver => "Roderik, High Priest of Brell",
        zone => "Butcherblock Mountains",
        steps => [
            { acts => [ [0, 1] ], text => "Butcherblock Mountains - HAIL Roderik, High Priest of Brell. /loc 2834, -2626, 6 (roams nearby). Take the task; this hail also credits this step and he gives you Brells Party Plans (one-time handout)." },
            { acts => [ [1, 1] ], text => "Butcherblock Mountains - CRAFT a Silver Fork: combine 1 Silver Bar in a jeweler's kit (trivial 17). The recipe is in Brells Party Plans." },
            { acts => [ [2, 1] ], text => "Butcherblock Mountains - CRAFT a Silk Napkin: combine 1 Silk Thread and 4 Spiderling Silk in a sewing kit or on a loom (trivial 17)." },
            { acts => [ [3, 1] ], text => "Butcherblock Mountains - CRAFT a Plain Dining Plate: shape 1 Pie Tin Sketch and 1 Small Block of Clay on a pottery wheel into an Unfired Plain Dining Plate, then fire it with 1 Firing Sheet in a kiln (trivial 17)." },
            { acts => [ [4, 1] ], text => "Butcherblock Mountains - CRAFT a Kiola Nut Brew in a brew barrel: combine 1 Water Flask, 1 Malt, 1 Barley, 1 Yeast, 1 Bottle and 1 Kiola Nut (trivial 17)." },
            { acts => [ [5, 1] ], text => "Butcherblock Mountains - CRAFT a Celebratory Seafood Medley: combine one 1 lb. Saltwater Crab, 1 Cream, 1 Fresh Fish and 1 Crescent Perch in an oven or on a spit (trivial 17). If you lack Crescent Perch, the alternate recipe uses 2 Fresh Fish." },
            { acts => [ [6, 1] ], text => "Butcherblock Mountains - CRAFT a Metal Camp Chair in a forge: combine 3 Arrow Shaft Molds, 1 Buckler Mold, 1 Block of Ore and 1 Large Brick of Ore (trivial 17)." },
            { acts => [ [7, 1] ], text => "Butcherblock Mountains - TRADE Roderik the Silver Fork. /loc 2834, -2626, 6 (roams nearby). With all six dishes crafted, serve them in the listed order; this is the first hand-in." },
            { acts => [ [8, 1] ], text => "Butcherblock Mountains - TRADE Roderik the Silk Napkin. /loc 2834, -2626, 6 (roams nearby). This is the second of six ordered hand-ins." },
            { acts => [ [9, 1] ], text => "Butcherblock Mountains - TRADE Roderik the Plain Dining Plate. /loc 2834, -2626, 6 (roams nearby). This is the third of six ordered hand-ins." },
            { acts => [ [10, 1] ], text => "Butcherblock Mountains - TRADE Roderik the Kiola Nut Brew. /loc 2834, -2626, 6 (roams nearby). This is the fourth of six ordered hand-ins." },
            { acts => [ [11, 1] ], text => "Butcherblock Mountains - TRADE Roderik the Celebratory Seafood Medley. /loc 2834, -2626, 6 (roams nearby). This is the fifth of six ordered hand-ins." },
            { acts => [ [12, 1] ], text => "Butcherblock Mountains - TRADE Roderik the Metal Camp Chair. /loc 2834, -2626, 6 (roams nearby). This sixth and final hand-in completes the favor; no further return is needed." },
        ],
        extra => [
            "Brells Party Plans is a one-time handout with all six recipes; ignore the extra party-basket chain in the book, which is not part of this favor. All six recipes are trivial 17 and can fail. The steps are strict: craft all six in order first, then serve them to Roderik in order - a later dish made early will not credit.",
        ],
    },
    cazic => {
        task => 700118,
        title => "Favor of Cazic-Thule",
        giver => "Avatar of Cazic-Thule",
        zone => "Feerrott",
        steps => [
            { acts => [ [0, 1] ], text => "Feerrott - HAIL the Avatar of Cazic-Thule, /loc 47, -1140, -9 (roams nearby), to take the task. Then Field of Bone - HAIL Pirex Saulen, /loc -2326, 2878, 10 (roams nearby). He gives you the three wands (one-time handout), and this hail credits this step." },
            { acts => [ [1, 1] ], text => "Greater Faydark - HAIL Galayna Idirin. /loc 450, 660, 117 (roams nearby). Or target her and click the Wand of Dire Doubtfall; hailing also credits, so the wand click is optional." },
            { acts => [ [2, 1] ], text => "Greater Faydark - HAIL Arthin Guinden. /loc 400, 700, 117 (roams nearby). Or target Arthin and click the Wand of Dire Doubtfall; hailing also credits, so the wand click is optional." },
            { acts => [ [3, 1] ], text => "Erudin - HAIL Ierene Seldon. /loc -290, -90, 31.4 (roams nearby). Or target her and click the Wand of Hopecutting; hailing also credits, so the wand click is optional." },
            { acts => [ [4, 1] ], text => "East Commonlands - HAIL Agar Treebs. /loc -1640, -310, 3.4 (roams nearby). Or target Agar Treebs and click the Wand of Fearful Unminding; hailing also credits, so the wand click is optional." },
            { acts => [ [5, 1] ], text => "North Qeynos - HAIL a Qeynos Noble. /loc -94, -120, 4 (roams nearby). Or target the noble and click any of the three wands; hailing also credits, so the wand click is optional." },
            { acts => [ [6, 1] ], text => "North Qeynos - HAIL Captain Callesh. /loc -140, -120, 4 (roams nearby). Or target him and click any of the three wands; hailing also credits, so the wand click is optional." },
            { acts => [ [7, 1] ], text => "North Qeynos - HAIL Sephlin of Qeynos. /loc -180, -170, 4 (roams nearby). Or target Sephlin and click any of the three wands; hailing also credits, so the wand click is optional." },
            { acts => [ [8, 1] ], text => "Field of Bone - HAIL Pirex Saulen again. /loc -2326, 2878, 10 (roams nearby). Report your work to him to advance; there is no item hand-in here." },
            { acts => [ [9, 1] ], text => "Feerrott - HAIL the Avatar of Cazic-Thule. /loc 47, -1140, -9 (roams nearby). This final report completes the task." },
        ],
        extra => [
            "The three wands are a one-time handout from Pirex and are not consumed. Hailing each target also credits its step, so wand clicks are optional; if you click, each of the four targets outside North Qeynos needs its named wand, while any of the three works for the three in North Qeynos.",
        ],
    },
    erollisi => {
        task => 700127,
        title => "Favor of Erollisi Marr",
        giver => "an Aspect of Erollisi Marr",
        zone => "South Ro",
        steps => [
            { acts => [ [0, 1] ], text => "South Ro - HAIL an Aspect of Erollisi Marr. /loc 1295, 310, 79 (roams nearby on the coast). Take the task; this hail also credits this step and she gives you Book of Love Vol 1, Book of Love Vol 2 and Book of Love Vol 3 (one-time handout)." },
            { acts => [ [1, 1] ], text => "Steamfont Mountains - TRADE Book of Love Vol 1 to Oograh Breaknose. /loc -1161, -719, -108 (roams nearby). This is the first of three book deliveries." },
            { acts => [ [2, 1] ], text => "Field of Bone - TRADE Book of Love Vol 2 to a forlorn spirit. /loc -2167, -582, -15 (roams nearby). This is the second of three book deliveries." },
            { acts => [ [3, 1] ], text => "Greater Faydark - TRADE Book of Love Vol 3 to Jheri Dorsay beneath Kelethin. /loc 306, 486, 77 (roams nearby). This is the third of three book deliveries." },
            { acts => [ [4, 1] ], text => "South Ro - HAIL the Aspect of Erollisi Marr again. /loc 1295, 310, 79 (roams nearby). The return hail completes the task; there is no item hand-in." },
        ],
        extra => [
            "The three Books of Love are a one-time handout and each is consumed only by its matching recipient; keep them until their steps.",
        ],
    },
    bristlebane => {
        task => 700136,
        title => "Favor of Bristlebane",
        giver => "Fizzlethorpe Bristlebanes Image",
        zone => "Plane of Knowledge",
        steps => [
            { acts => [ [0, 1] ], text => "Plane of Knowledge - HAIL Fizzlethorpe Bristlebanes Image (Bristlebane's Image). /loc 174, -199, -109 (roams nearby). Take the party challenge; this hail also credits this step." },
            { acts => [ [1, 1] ], text => "Steamfont Mountains - HAIL Bristlebanes Party Machine. /loc -1151, -753, -108 (roams nearby)." },
            { acts => [ [2, 1] ], text => "Butcherblock Mountains - HAIL Bristlebanes Party Machine. /loc 2520, -720, 0 (roams nearby)." },
            { acts => [ [3, 1] ], text => "Qeynos Hills - HAIL Bristlebanes Party Machine. /loc 139, 113, -5 (roams nearby)." },
            { acts => [ [4, 1] ], text => "South Ro - HAIL Bristlebanes Party Machine. /loc -1432, 1090, -24 (roams nearby)." },
            { acts => [ [5, 1] ], text => "Everfrost - HAIL Bristlebanes Party Machine. /loc 1960, 567, -60 (roams nearby)." },
            { acts => [ [6, 1] ], text => "Feerrott - HAIL Bristlebanes Party Machine. /loc -1018, -2517, -23 (roams nearby)." },
            { acts => [ [7, 1] ], text => "Greater Faydark - HAIL Bristlebanes Party Machine beneath Kelethin. /loc 421, 688, 117 (roams nearby)." },
            { acts => [ [8, 1] ], text => "Nektulos Forest - HAIL Bristlebanes Party Machine. /loc -581, -637, -34 (roams nearby). The eighth machine completes the task; no return to the Image is needed." },
        ],
        extra => [
            "The eight Party Machines are wandering clockwork constructs and must be hailed in this exact order; a machine hailed before its step is active will not credit. The eighth machine completes the task, so there is no return step to the Image.",
        ],
    },
    innoruuk => {
        task => 700145,
        title => "Favor of Innoruuk",
        giver => "an evil little imp",
        zone => "Innothule Swamp",
        steps => [
            { acts => [ [0, 1] ], text => "Innothule Swamp - HAIL an evil little imp. /loc -290, -568, -20 (roams nearby). Take the task; this hail also credits this step and the imp gives you the Innoruuks Needle of Hatred (one-time handout)." },
            { acts => [ [1, 1] ], text => "North Karana - HAIL Lauren near the bridge. /loc -2690, -315, 14.5 (roams nearby). Or target Lauren and click the Innoruuks Needle of Hatred; hailing also credits, so the Needle click is optional." },
            { acts => [ [2, 1] ], text => "North Karana - HAIL Tyler near the bridge. /loc -2695, -339, 14.5 (roams nearby). Or target Tyler and click the Innoruuks Needle of Hatred; hailing also credits, so the Needle click is optional." },
            { acts => [ [3, 1] ], text => "Ocean of Tears - HAIL Rondor Sandskipper. /loc -2050, 7660, 1.6 (roams nearby on the north beach of the southwest island). Or target Rondor and click the Innoruuks Needle of Hatred; hailing also credits, so the click is optional." },
            { acts => [ [4, 1] ], text => "Lake Rathetear - HAIL Innoruuks Flame at the aviak camp. /loc 2485, 994, 110.9 (fixed). Or target the Flame and click the Innoruuks Needle of Hatred; hailing also credits, so the click is optional." },
            { acts => [ [5, 1] ], text => "Lake Rathetear - KILL an enraged aviak guard. /loc 2520, 1030, 110.9 (fixed near Innoruuks Flame; it is hostile). Do not kill it before the Flame step is done, or it will not count." },
            { acts => [ [6, 1] ], text => "Innothule Swamp - HAIL the evil little imp again. /loc -290, -568, -20 (roams nearby). Bringing the news completes the task; there is no item hand-in." },
        ],
        extra => [
            "The Innoruuks Needle of Hatred is a one-time handout and is not consumed. Hailing each target also credits its step, so the Needle clicks are optional.",
        ],
    },
    karana => {
        task => 700154,
        title => "Favor of Karana",
        giver => "Avatar of Karana",
        zone => "South Karana",
        steps => [
            { acts => [ [0, 1] ], text => "South Karana - HAIL the Avatar of Karana. /loc -3693, -1811, 125 (roams nearby). Take the task; this hail also credits this step." },
            { acts => [ [1, 1] ], text => "North Karana - HAIL Tober Grandim. /loc -2686, -325, 14.5 (roams nearby). He gives you the True Karanite Rod of Rainfall (one-time handout) and this hail credits this step." },
            { acts => [ [2, 1] ], text => "Everfrost - WALK IN anywhere in the box /loc Y 1910..2010, X 517..617, Z -100..-20 (center /loc 1960, 567, -60). No click is required. Alternatively, click the True Karanite Rod of Rainfall from anywhere in Everfrost on a dry sky." },
            { acts => [ [3, 1] ], text => "Abysmal Sea - WALK IN anywhere in the box /loc Y -11..89, X -193..-93, Z 90..170 (center /loc 39, -143, 130). No click is required. Alternatively, click the True Karanite Rod of Rainfall from anywhere in the Abysmal Sea on a dry sky." },
            { acts => [ [4, 1] ], text => "Gulf of Gunthak - WALK IN anywhere in the box /loc Y -813..-713, X 2325..2425, Z 31..111 (center /loc -763, 2375, 71). No click is required. Alternatively, click the True Karanite Rod of Rainfall from anywhere in the Gulf of Gunthak on a dry sky." },
            { acts => [ [5, 1] ], text => "Butcherblock Mountains - WALK IN anywhere in the box /loc Y 829..929, X 3066..3166, Z -52..28 (center /loc 879, 3116, -12). No click is required. Alternatively, click the True Karanite Rod of Rainfall from anywhere in Butcherblock Mountains on a dry sky." },
            { acts => [ [6, 1] ], text => "Scarlet Desert - WALK IN anywhere in the box /loc Y 818..918, X 1029..1129, Z -137..-57 (center /loc 868, 1079, -97). No click is required. Alternatively, click the True Karanite Rod of Rainfall from anywhere in the Scarlet Desert on a dry sky." },
            { acts => [ [7, 1] ], text => "Plane of Knowledge - WALK IN anywhere in the box /loc Y 166..266, X -238..-138, Z -150..-70 (center /loc 216, -188, -110). No click is required. Alternatively, click the True Karanite Rod of Rainfall from anywhere in the Plane of Knowledge on a dry sky." },
            { acts => [ [8, 1] ], text => "North Karana - HAIL Tober Grandim again. /loc -2686, -325, 14.5 (roams nearby). There is no rod hand-in: he tells you the Rod is yours and to report to the Avatar, and this hail credits this step." },
            { acts => [ [9, 1] ], text => "South Karana - HAIL the Avatar of Karana. /loc -3693, -1811, 125 (roams nearby). This final report completes the task." },
        ],
        extra => [
            "The True Karanite Rod of Rainfall can be clicked from anywhere in each target zone on a dry sky to credit the active rain step; clicking it while it is already raining stops the rain and earns no credit, so wait for a dry sky or just walk into the box. Walking into the box always works. There is no rod hand-in: hail Tober again, keep the Rod, and report to the Avatar.",
        ],
    },
    mithaniel => {
        task => 700163,
        title => "Favor of Mithaniel Marr",
        giver => "Avatar of Mithaniel Marr",
        zone => "Plane of Tranquility",
        steps => [
            { acts => [ [0, 1] ], text => "Plane of Tranquility - HAIL the Avatar of Mithaniel Marr. /loc -1262, -68, -873 (roams nearby). Take the task; this hail also credits this step and he gives you the Eye of Valor (one-time handout)." },
            { acts => [ [1, 1] ], text => "Everfrost - KILL a spectre of evil. /loc 3109, -3897, -105 (roams nearby). Only the Everfrost spectre counts for this step." },
            { acts => [ [2, 1] ], text => "South Karana - KILL a spectre of evil. /loc 1482, 1127, 42 (roams nearby). Only the South Karana spectre counts for this step." },
            { acts => [ [3, 1] ], text => "Highpass Hold - KILL a spectre of evil. /loc 350, -164, 4 (roams nearby). Only the Highpass Hold spectre counts for this step." },
            { acts => [ [4, 1] ], text => "Butcherblock Mountains - KILL a spectre of evil. /loc 694, -2489, 3 (roams nearby). Only the Butcherblock spectre counts for this step." },
            { acts => [ [5, 1] ], text => "Lesser Faydark - KILL a spectre of evil. /loc -228, -1779, 12 (roams nearby). Only the Lesser Faydark spectre counts for this step." },
            { acts => [ [6, 1] ], text => "Firiona Vie - KILL a spectre of evil at the docks. /loc -4333, 1397, -103 (roams nearby). Only the Firiona Vie spectre counts for this step." },
            { acts => [ [7, 1] ], text => "Iceclad Ocean - KILL a spectre of evil. /loc 4661, 1246, 72 (roams nearby). Only the Iceclad Ocean spectre counts for this step." },
            { acts => [ [8, 1] ], text => "Abysmal Sea - KILL a spectre of evil. /loc 39, -143, 130 (roams nearby). Only the Abysmal Sea spectre counts for this step." },
            { acts => [ [9, 1] ], text => "Shadeweaver's Thicket - KILL a spectre of evil. /loc -2685, -2448, -213 (roams nearby). Only the Shadeweaver's Thicket spectre counts for this step." },
            { acts => [ [10, 1] ], text => "Hollowshade Moor - KILL a spectre of evil. /loc 1960, 1031, 162 (roams nearby). Only the Hollowshade Moor spectre counts for this step." },
            { acts => [ [11, 1] ], text => "Plane of Tranquility - HAIL the Avatar of Mithaniel Marr again. /loc -1262, -68, -873 (roams nearby). No item hand-in is needed - keep the Eye of Valor; this hail completes the task." },
        ],
        extra => [
            "The Eye of Valor is a one-time handout and an optional stun clicky; no step requires clicking it. Each kill counts only the spectre of evil in the named zone, and the ten kills must be done in this order. The final step is a hail of the Avatar, not a hand-in; you keep the Eye.",
        ],
    },
    prexus => {
        task => 700172,
        title => "Favor of Prexus",
        giver => "Primate of Prexus",
        zone => "Erud's Crossing",
        steps => [
            { acts => [ [0, 1] ], text => "Erud's Crossing - HAIL the Primate of Prexus at /loc -1842, 712, -13 (roams nearby). Take the task; this hail credits the first step." },
            { acts => [ [1, 1], [2, 1], [3, 1], [4, 1], [5, 1], [6, 1], [7, 1], [8, 1] ], text => "Erud's Crossing, Ocean of Tears, Timorous Deep, Iceclad Ocean, Field of Bone, Natimbi, Twilight Sea and Gulf of Gunthak - FISH UP one Blessed fish in each zone's fishable water with a pole in your primary hand and bait; only the named Blessed catch counts. The catches are Blessed Barren Flounder (Erud's Crossing), Blessed Gunthak Mackerel (Ocean of Tears), Blessed Timorous Tuna (Timorous Deep), Blessed Iceclad Cutlassfish (Iceclad Ocean), Blessed Kunark Mullet (Field of Bone), Blessed 15 lb. Saltwater Tuna (Natimbi), Blessed Kedge Grunion (Twilight Sea) and Blessed Ovate Jellyfish (Gulf of Gunthak). All eight share this task step and may be caught in any order." },
            { acts => [ [9, 1], [10, 1], [11, 1], [12, 1], [13, 1], [14, 1], [15, 1], [16, 1] ], text => "Erud's Crossing - TRADE each Blessed fish you caught to the Primate of Prexus at /loc -1842, 712, -13 (roams nearby). A fish becomes deliverable as soon as it is caught, so hand them in one at a time or all together after fishing; the eighth delivery completes the task, with no separate return hail." },
        ],
    },
    quellious => {
        task => 700181,
        title => "Favor of Quellious",
        giver => "Avatar of Quellious the Tranquil",
        zone => "Plane of Tranquility",
        steps => [
            { acts => [ [0, 1] ], text => "Plane of Tranquility - HAIL the Avatar of Quellious the Tranquil at /loc -735, 255, -911 (roams nearby). Take the task; this hail credits the first step and hands you the Quellious Wand of Tranquility and 12 Strawberry-Jumjum Pies once (10 pies are needed)." },
            { acts => [ [1, 1] ], text => "Misty Thicket - HAIL Nettle Higglesbury at /loc 355, -703, 74 (roams nearby). Hailing credits the step; the favor is strictly ordered, and clicking the Quellious Wand of Tranquility on her is optional." },
            { acts => [ [2, 10] ], text => "Misty Thicket - TRADE one Strawberry-Jumjum Pie to each of ten angry farmers around /loc 345, -705, 74 (they share this spot and roam nearby; 120s respawn). Hand in ten pies total; each pie goes to a different farmer." },
            { acts => [ [3, 1] ], text => "West Freeport - HAIL Atler Flamejabber at /loc -558, 332, -26 (roams nearby). Hailing credits the step; clicking the Quellious Wand of Tranquility on him also credits and is optional." },
            { acts => [ [4, 1] ], text => "Shadow Haven - HAIL a drunken Fordel miscreant at /loc -530, 1660, -61 (roams nearby). Hailing credits the step; clicking the Quellious Wand of Tranquility on him also credits and is optional." },
            { acts => [ [5, 1] ], text => "Shadow Haven - HAIL a drunken Midst miscreant at /loc -550, 1690, -61 (roams nearby). Hailing credits the step; clicking the Quellious Wand of Tranquility on him also credits and is optional." },
            { acts => [ [6, 1] ], text => "Plane of Tranquility - HAIL the Avatar of Quellious the Tranquil again at /loc -735, 255, -911 (roams nearby). This closing hail completes the task; no item turn-in is needed." },
        ],
    },
    rallos => {
        task => 700190,
        title => "Favor of Rallos Zek",
        giver => "Avatar of Rallos Zek",
        zone => "Plane of Tranquility",
        steps => [
            { acts => [ [0, 1] ], text => "Plane of Tranquility - HAIL the Avatar of Rallos Zek at /loc 497, -1762, -912.25 (roams nearby). Take the task; this hail credits the first step." },
            { acts => [ [1, 1] ], text => "Lavastorm Mountains - HAIL Togg Purk at /loc 75, 473, 6 (roams nearby). Agree to be tested; this hail credits the step and summons a Doppleganger at /loc 69, 483, 6." },
            { acts => [ [2, 1] ], text => "Lavastorm Mountains - KILL a Doppleganger at /loc 69, 483, 6. Togg summons it for this step and it does not roam." },
            { acts => [ [3, 1] ], text => "Lavastorm Mountains - HAIL Togg Purk again at /loc 75, 473, 6 (roams nearby). Report the first kill; this hail credits the step and summons a Fierce Doppleganger at /loc 83, 485, 6." },
            { acts => [ [4, 1] ], text => "Lavastorm Mountains - KILL a Fierce Doppleganger at /loc 83, 485, 6. Togg summons it for this step and it does not roam." },
            { acts => [ [5, 1] ], text => "Lavastorm Mountains - HAIL Togg Purk again at /loc 75, 473, 6 (roams nearby). Report the second kill; this hail credits the step and summons a Raging Doppleganger at /loc 71, 463, 6." },
            { acts => [ [6, 1] ], text => "Lavastorm Mountains - KILL a Raging Doppleganger at /loc 71, 463, 6. Togg summons it for this step and it does not roam." },
            { acts => [ [7, 1] ], text => "Plane of Tranquility - HAIL the Avatar of Rallos Zek at /loc 497, -1762, -912.25 (roams nearby). Return after the third kill; there is no third report to Togg, and this hail completes the task." },
        ],
        extra => [
            "Togg's three doppelgangers are summoned on demand for your current step, not static world spawns; if one of that type is already alive, he will not summon a second. If the doppelganger you need is missing, hail Togg again.",
        ],
    },
    rodcet => {
        task => 700199,
        title => "Favor of Rodcet Nife",
        giver => "Helera Garet",
        zone => "North Qeynos",
        steps => [
            { acts => [ [0, 1] ], text => "North Qeynos - HAIL Helera Garet at /loc 681, 313, 3 (roams nearby). Take the task; she hands out the Minor Trinket of Rodcet Nife once, and the ten healings must be done in the exact order listed below." },
            { acts => [ [1, 1] ], text => "Qeynos Hills - HAIL an Injured Rat at /loc 162.8, 113.1, -4.5 (roams nearby). Hailing credits the step; targeting it and clicking the Minor Trinket of Rodcet Nife also credits and is optional." },
            { acts => [ [2, 1] ], text => "Butcherblock Mountains - HAIL an Injured Skunk at /loc 2550, -700, 3 (roams nearby). Hailing credits the step; the Minor Trinket of Rodcet Nife click is optional." },
            { acts => [ [3, 1] ], text => "Lesser Faydark - HAIL an Injured Drixie at /loc 1077.8, -114.1, 15.8 (roams nearby). Hailing credits the step; the Minor Trinket of Rodcet Nife click is optional." },
            { acts => [ [4, 1] ], text => "Nektulos Forest - HAIL an Injured Drake at /loc -1201, -259, -5 (roams nearby). Hailing credits the step; the Minor Trinket of Rodcet Nife click is optional." },
            { acts => [ [5, 1] ], text => "East Commonlands - HAIL an Injured Kodiak at /loc 120, -780, -49 (roams nearby). Hailing credits the step; the Minor Trinket of Rodcet Nife click is optional, and this Kodiak is in East Commonlands, not West Commonlands." },
            { acts => [ [6, 1] ], text => "North Ro - HAIL an Injured Coyote at /loc 3537.9, 299, -24.5 (roams nearby). Hailing credits the step; the Minor Trinket of Rodcet Nife click is optional." },
            { acts => [ [7, 1] ], text => "Marus Seru - HAIL an Injured Rockhopper at /loc 540, -1668, -4.3 (roams nearby). Hailing credits the step; the Minor Trinket of Rodcet Nife click is optional." },
            { acts => [ [8, 1] ], text => "Nedaria's Landing - HAIL an Injured Snake at /loc -137.8, -1737, 257.0 (roams nearby). Hailing credits the step; the Minor Trinket of Rodcet Nife click is optional." },
            { acts => [ [9, 1] ], text => "Innothule Swamp - HAIL an Injured Alligator at /loc -2614, -501, -20 (roams nearby). Hailing credits the step; the Minor Trinket of Rodcet Nife click is optional." },
            { acts => [ [10, 1] ], text => "Field of Bone - HAIL an Injured Scorpion at /loc -1684, 1617, -50 (roams nearby). Hailing credits the step; the Minor Trinket of Rodcet Nife click is optional." },
            { acts => [ [11, 1] ], text => "North Qeynos - HAIL Helera Garet again at /loc 681, 313, 3 (roams nearby). Return after all ten healings; this hail completes the task." },
        ],
    },
    solusek => {
        task => 700208,
        title => "Favor of Solusek Ro",
        giver => "Avatar of Solusek Ro",
        zone => "North Ro",
        steps => [
            { acts => [ [0, 1] ], text => "North Ro - HAIL the Avatar of Solusek Ro at /loc 263, 1389, 55 (roams nearby). Take the task; this hail credits the first step and gives you Flames of Solusek Ro once. The ten beacons below are proximity areas and must be visited in the listed order: walking into each credits it, and clicking the Flames is optional, not required." },
            { acts => [ [1, 1] ], text => "Oasis of Marr - WALK IN near the Spectre Tower. Center /loc -385, 434, 105; bounds Y -435..-335, X 384..484, Z 30..180. No click required." },
            { acts => [ [2, 1] ], text => "Jaggedpine Forest - WALK IN to the beacon area. Center /loc 1012, 1732, -15; bounds Y 962..1062, X 1682..1782, Z -30..0. No click required." },
            { acts => [ [3, 1] ], text => "Everfrost Peaks - WALK IN by the sand giant statue. Center /loc 630, -5412, 115; bounds Y 580..680, X -5462..-5362, Z -50..280. No click required." },
            { acts => [ [4, 1] ], text => "East Commonlands - WALK IN to the beacon area. Center /loc 283, 2680, -37; bounds Y 233..333, X 2630..2730, Z -77..3. No click required; the live beacon is in East Commonlands, not West Commonlands." },
            { acts => [ [5, 1] ], text => "Nektulos Forest - WALK IN along the road. Center /loc -97, 136, -7.5; bounds Y -147..-47, X 86..186, Z -30..15. No click required." },
            { acts => [ [6, 1] ], text => "Toxxulia Forest - WALK IN by the druid ring. Center /loc 963, -1144, 47.5; bounds Y 913..1013, X -1194..-1094, Z 15..80. No click required." },
            { acts => [ [7, 1] ], text => "Greater Faydark - WALK IN beneath Kelethin. Center /loc 77, -294, 0; bounds Y 27..127, X -344..-244, Z -15..15. No click required." },
            { acts => [ [8, 1] ], text => "Dagnor's Cauldron - WALK IN by the Unrest passage. Center /loc -1709, -689, 135; bounds Y -1759..-1659, X -739..-639, Z 55..215. No click required." },
            { acts => [ [9, 1] ], text => "Burning Woods - WALK IN at the great meteor. Center /loc -782, -1022, -615; bounds Y -832..-732, X -1072..-972, Z -640..-590. No click required." },
            { acts => [ [10, 1] ], text => "Iceclad Ocean - WALK IN outside the Tower of Frozen Shadow. Center /loc 1527, 2967, 120; bounds Y 1477..1577, X 2917..3017, Z 100..140. No click required." },
            { acts => [ [11, 1] ], text => "North Ro - HAIL the Avatar of Solusek Ro again at /loc 263, 1389, 55 (roams nearby). The return hail completes the task; no item hand-in is needed." },
        ],
    },
    tribunal => {
        task => 700217,
        title => "Favor of the Tribunal",
        giver => "Herald of Justice Due",
        zone => "Plane of Tranquility",
        steps => [
            { acts => [ [0, 1] ], text => "Plane of Tranquility - HAIL the Herald of Justice Due at /loc 633, -1496, -875 (roams nearby). Take the task; this hail credits the first step. Kill the ten named wrongdoers in the exact order listed; they are non-aggro, so you must attack each one yourself." },
            { acts => [ [1, 1] ], text => "West Freeport - KILL Branack Welk at /loc 104, -654, -40 (roams nearby)." },
            { acts => [ [2, 1] ], text => "South Qeynos - KILL Tomee Stenk at /loc -300, -38, 6 (roams nearby)." },
            { acts => [ [3, 1] ], text => "Erudin - KILL Silva Tonk at /loc 190, 60, 19.75 (roams nearby)." },
            { acts => [ [4, 1] ], text => "Neriak - 3rd Gate - KILL Encan V`Dal at /loc 904, -1290, -52.75 (roams nearby)." },
            { acts => [ [5, 1] ], text => "Southern Felwithe - KILL Eoando Kelu at /loc 402, -897, -5 (roams nearby)." },
            { acts => [ [6, 1] ], text => "North Kaladim - KILL Gloribo Hammerbreaker at /loc 425, -170, 14.5 (roams nearby)." },
            { acts => [ [7, 1] ], text => "Oggok - KILL Snogge at /loc 505, 95, 5.63 (roams nearby)." },
            { acts => [ [8, 1] ], text => "Grobb - KILL Bronkks at /loc 542, -379, -2 (roams nearby)." },
            { acts => [ [9, 1] ], text => "Rivervale - KILL Scooky Moog at /loc 222, -196, 2.13 (roams nearby)." },
            { acts => [ [10, 1] ], text => "Qeynos Hills - KILL Doran Keez at /loc 120, 130, -5 (roams nearby). This tenth kill completes the task; there is no return step to the Herald." },
        ],
    },
    tunare => {
        task => 700226,
        title => "Favor of Tunare",
        giver => "Avatar of Tunare",
        zone => "Greater Faydark",
        steps => [
            { acts => [ [0, 1] ], text => "Greater Faydark - HAIL the Avatar of Tunare at /loc -1626, -2253, 0 (roams nearby). Take the task; this hail credits the first step and gives you the Bag of Mysterious Seeds once. The ten sites below are proximity areas: walking into each is all that is needed, clicking the bag at a live site also works (optional) and wakes a tiny treant, and the order is strictly as listed - Shadeweaver's Thicket comes before Stonebrunt, while Stonebrunt and The Overthere share one step." },
            { acts => [ [1, 1] ], text => "Eastern Wastes - WALK IN behind the Sleeper's Tomb. Center /loc -7619, -60, 162.5; bounds Y -7679..-7559, X -120..0, Z 145..180. No click required." },
            { acts => [ [3, 1] ], text => "Shadeweaver's Thicket - WALK IN at the brigand camp. Center /loc -1060, -1100, -210; bounds Y -1120..-1000, X -1160..-1040, Z -235..-185. No click required." },
            { acts => [ [2, 1], [4, 1] ], text => "Stonebrunt Mountains and The Overthere - WALK IN to both planting areas (either order). No click required. Stonebrunt: center /loc -3243, 1259, 115; bounds Y -3303..-3183, X 1199..1319, Z 60..170, among the Kolbok; The Overthere: center /loc -3314, 3615, 262.5; bounds Y -3374..-3254, X 3555..3675, Z 215..310, safe corner." },
            { acts => [ [5, 1] ], text => "Steamfont Mountains - WALK IN to the druid valley. Center /loc -1076, 1491, -162.5; bounds Y -1136..-1016, X 1431..1551, Z -200..-125. No click required." },
            { acts => [ [6, 1] ], text => "Lavastorm Mountains - WALK IN near Najena. Center /loc -1000, -973, 15; bounds Y -1020..-980, X -993..-953, Z 5..25. No click required." },
            { acts => [ [7, 1] ], text => "Lake of Ill Omen - WALK IN by the explorer tower. Center /loc 1900, -130, 135; bounds Y 1840..1960, X -190..-70, Z 105..165. No click required." },
            { acts => [ [8, 1] ], text => "Nektulos Forest - WALK IN by the wizard spires. Center /loc 455, -760, -7.5; bounds Y 395..515, X -820..-700, Z -15..0. No click required." },
            { acts => [ [9, 1] ], text => "Kithicor Forest - WALK IN by the lake. Center /loc -5, -390, -22.5; bounds Y -65..55, X -450..-330, Z -45..0. No click required." },
            { acts => [ [10, 1] ], text => "Rathe Mountains - WALK IN by the druid rings. Center /loc 5410, 760, 7.5; bounds Y 5350..5470, X 700..820, Z -10..25. No click required." },
            { acts => [ [11, 1] ], text => "Greater Faydark - HAIL the Avatar of Tunare again at /loc -1626, -2253, 0 (roams nearby). The return hail completes the task; no item turn-in is needed." },
        ],
    },
    veeshan => {
        task => 700235,
        title => "Favor of Veeshan",
        giver => "a crystalline avatar",
        zone => "Plane of Knowledge",
        steps => [
            { acts => [ [0, 1] ], text => "Plane of Knowledge - HAIL the crystalline avatar at /loc -185, 200, -108 (roams nearby). Take the task; this hail credits the first step and starts a five-question quiz drawn at random from twelve, whispering the first question." },
            { acts => [ [1, 1] ], text => "Plane of Knowledge - SAY the answer to question 1 aloud with the crystalline avatar targeted. /loc -185, 200, -108 (roams nearby). Use /say, not hail; wrong answers may be retried with no timer, and all 12 possible questions are in the answer key." },
            { acts => [ [2, 1] ], text => "Plane of Knowledge - SAY the answer to question 2 aloud with the crystalline avatar targeted. /loc -185, 200, -108 (roams nearby). Wrong answers may be retried; there is no timer." },
            { acts => [ [3, 1] ], text => "Plane of Knowledge - SAY the answer to question 3 aloud with the crystalline avatar targeted. /loc -185, 200, -108 (roams nearby). Wrong answers may be retried; there is no timer." },
            { acts => [ [4, 1] ], text => "Plane of Knowledge - SAY the answer to question 4 aloud with the crystalline avatar targeted. /loc -185, 200, -108 (roams nearby). Wrong answers may be retried; there is no timer." },
            { acts => [ [5, 1] ], text => "Plane of Knowledge - SAY the answer to question 5 aloud with the crystalline avatar targeted. /loc -185, 200, -108 (roams nearby). The fifth correct answer completes the task immediately; there is no return step." },
        ],
        extra => [
            "1. Tassel's Tavern pours ale in which seaside city? - /say freeport",
            "2. McQuaids Dark Stout flows in which frozen city? - /say halas",
            "3. Deathsteel Ore is drawn from the earth of which continent? - /say kunark",
            "4. The heretic Erudites raised which city of night? - /say paineel",
            "5. The Fool's Gold tavern pours ale in which small town? - /say rivervale",
            "6. In which treetop city is the Sparkling Glass shop found? - /say kelethin",
            "7. How many portal stones ring the Plane of Knowledge? - /say 24 (also /say twenty four, /say twenty-four)",
            "8. Who rules the cat-city of Shar Vahl as king? - /say raja kerrath (also /say raja)",
            "9. What is the name of the great ship moored in the Abysmal Sea? - /say queen of thorns (also /say the queen of thorns)",
            "10. What number marks the miners guild of Kaladim? - /say 628 (also /say six hundred twenty eight, /say six hundred and twenty eight)",
            "11. Saryrn's raven is called what name? - /say sorrowsong",
            "12. Which dragon guards the lava pits of Veeshan's Peak? - /say hoshkar",
        ],
    },
);


my $BC_COMMON = q{Sculpting Tools, Celestial Essence, Vial of Distilled Mana, Water Flask, Gold Bar, Idol Sketch and Large Block of Magic Clay};

my %BC_BY_DEITY;
for my $k (@BC_ORDER) {
    $BC_BY_DEITY{ int($BC_R1{$k}{deity_id}) } = $k;
}

sub bc_esc {
    my $s = shift;
    $s = '' unless defined $s;
    $s =~ s/&/&amp;/g;
    $s =~ s/</&lt;/g;
    $s =~ s/>/&gt;/g;
    $s =~ s/\r\n?/\n/g;
    $s =~ s/\n/<br>/g;
    return $s;
}

sub bc_sl {
    my ($cmd, $label) = @_;
    $label = $cmd unless defined($label) && length($label);
    return '[' . quest::saylink($cmd, 1, $label) . ']';
}

sub bc_key_from_text {
    my $s = lc(shift // '');
    $s =~ s/^\s+|\s+$//g;
    $s =~ s/[^a-z0-9]+/ /g;
    $s =~ s/^\s+|\s+$//g;
    return 'agnostic' if $s eq 'agnostic';
    my $k = $s;
    $k =~ s/^the //;
    return $k if exists $BC_R1{$k};
    for my $key (@BC_ORDER) {
        my $n = lc $BC_R1{$key}{name};
        $n =~ s/[^a-z0-9]+/ /g;
        $n =~ s/^\s+|\s+$//g;
        $n =~ s/^the //;
        return $key if $n eq $s || $n eq $k;
    }
    return undef;
}

sub bc_popup {
    my ($title, $head, $blocks, $tail) = @_;
    my @chunks;
    my $cur = '';
    for my $block (@$blocks) {
        if (length($cur) && length($cur) + length($block) + 4 > 3400) {
            push @chunks, $cur;
            $cur = '';
        }
        $cur .= $block . '<br>';
    }
    push @chunks, $cur if length $cur;
    @chunks = ('') unless @chunks;
    my $total = scalar @chunks;
    for my $i (0 .. $#chunks) {
        my $part = $total > 1 ? ' (' . ($i + 1) . '/' . $total . ')' : '';
        my $body = $i == 0 ? $head : '<c "#FFD700">' . bc_esc($title) . ' (continued)</c><br><br>';
        $body .= $chunks[$i];
        $body .= '<br>' . $tail if $i == $#chunks && defined $tail;
        $body =~ s/<br>$//;
        quest::popup($title . $part, $body);
    }
}

sub bc_favor_done {
    my ($client, $key) = @_;
    return plugin::BlessingFavorDone($client, $BC_R1{$key}{deity_id}) ? 1 : 0;
}

sub bc_group_progress {
    my ($client, $task, $acts) = @_;
    my ($all, $got, $need) = (1, 0, 0);
    for my $act (@$acts) {
        my ($aid, $goal) = @$act;
        my $done = int($client->GetTaskActivityDoneCount($task, $aid) || 0);
        $done = 0 if $done < 0;
        $done = $goal if $done > $goal;
        $got += $done;
        $need += $goal;
        $all = 0 if $done < $goal;
    }
    return ($all, $got, $need);
}

sub bc_steps_progress {
    my ($client, $task, $steps) = @_;
    my @state;
    my $done_count = 0;
    my $first_open = -1;
    for my $i (0 .. $#$steps) {
        my ($all, $got, $need) = bc_group_progress($client, $task, $steps->[$i]{acts});
        push @state, { all => $all, got => $got, need => $need };
        if ($all) { $done_count++; }
        elsif ($first_open < 0) { $first_open = $i; }
    }
    return (\@state, $done_count, $first_open);
}

sub bc_main_menu {
    plugin::NPCTell(
        "I am the Blessed Creature, keeper of the gods' first devotions. "
        . "Rank I is an idol forged by your own hand; Rank II is your god's favor. "
        . "Ask for " . bc_sl('rank 1', 'Rank I - the idol')
        . " or " . bc_sl('rank 2', 'Rank II - the favor')
        . ", let me read " . bc_sl('my path', 'my path')
        . ", or hear " . bc_sl('how it works', 'how it works') . "."
    );
}

sub bc_rank_menu {
    my $n = shift;
    my @links = map { bc_sl("rank $n $_", $BC_R1{$_}{name}) } @BC_ORDER;
    push @links, bc_sl("rank $n agnostic", 'Agnostic');
    my $lead = $n == 1
        ? 'Rank I - the idol. Choose a god: '
        : 'Rank II - the favor. Choose a god (followers get only their own god\'s favor; Agnostics may take all sixteen): ';
    plugin::NPCTell($lead . join('  ', @links) . '.');
}

sub bc_god_hub {
    my ($client, $key) = @_;
    my $g = $BC_R1{$key};
    my $r2 = $BC_R2{$key};
    unless ($g && $r2) { bc_main_menu(); return; }
    plugin::NPCTell(
        $g->{name} . ': '
        . bc_sl("rank 1 $key", 'Rank I - Devotion')
        . '  ' . bc_sl("rank 2 $key", 'Rank II - ' . $r2->{title})
        . '. The favor giver is ' . $r2->{giver} . ' in ' . $r2->{zone} . '.'
    );
}

sub bc_crafting_note {
    return q{<c "#AAAAAA">Crafting stations: Bazaar bank row - pottery wheel /loc -838.68, -95.56, 0; kiln /loc -839.06, -118.34, 0. East Bazaar row - wheel /loc -692.15, 149.93, 0; kiln /loc -674.23, 150.30, 0. Plane of Knowledge - wheel /loc 352, 1002, -96; kiln /loc 374, 989, -96.</c><br>}
         . q{<c "#AAAAAA">Ingredients: Sculpting Tools, Idol Sketch, High Quality Firing Sheet, Water Flask and Gold Bar are tradeskill-vendor goods (Plane of Knowledge; Water Flask is also sold in the Bazaar). Divine Crystalline Glaze, Large Block of Magic Clay, Celestial Essence and Vial of Distilled Mana are player-crafted. Imbue spell scrolls are sold in the Bazaar and Plane of Knowledge; most base gems are sold too, but Black Sapphire, Jacinth and Plains Pebble are not. If a recipe will not appear, raise Pottery: recipes can be hidden while their trivial is more than 50 above your skill.</c>};
}

sub bc_how {
    my $html = q{<c "#FFD700">The two quested ranks</c><br><br>}
        . q{<c "#FFD700">Rank I - Devotion.</c> The first blessing is an idol you forge yourself. A follower hails the Keeper of Devotion in The Bazaar; an Agnostic must first bind a cause with the Tranquil Keeper in Plane of Tranquility. Sculpt the idol at a pottery wheel, fire it in a kiln, then hand it to your Keeper. Rank I grants 1 blessing point and a 1% blessing proc chance.<br><br>}
        . q{<c "#FFD700">Rank II - the Favor.</c> A follower must earn the favor of their own god, offered by that god's avatar once they hold Rank I. An Agnostic must earn all sixteen favors, in any order. Each favor grants that god's Fireworks Focus; completing your Rank II also grants a Potion of Adventure II.<br><br>}
        . q{<c "#FFD700">Ranks III-X</c> are not quested. Any Keeper of Devotion sells the next rank for } . plugin::BlessingBuyCostText() . q{.<br><br>}
        . q{<c "#FFD700">Rules:</c> You cannot take a god's Rank II favor before Rank I, and a follower cannot take another god's favor. Changing deity - or an Agnostic changing cause - severs all ranks and favor credit and resets the favor handouts; you must earn them again. I only read the roads: the Keepers and avatars assign the tasks and take the hand-ins.<br><br>}
        . q{<c "#AAAAAA">How to read me: all /loc numbers are in your client's /loc order (Y, X, Z). "Roams nearby" marks an anchor, not a fixed spot. [done] and [next] appear only while you have the task in your journal.</c>};
    quest::popup('How the Blessings work', $html);
}

sub bc_r1_page {
    my ($client, $key) = @_;
    my $is_ag = ($key eq 'agnostic') ? 1 : 0;
    my $r = $is_ag ? $BC_AGNOSTIC_R1 : $BC_R1{$key};
    return unless $r;
    my $name = $r->{name};
    my $title = $is_ag ? 'Rank I - Devotion to the Cause (Agnostic)' : 'Rank I - Devotion to ' . $name;
    my $deity = $client->GetDeity();
    my $agnostic = plugin::BlessingIsAgnostic($deity) ? 1 : 0;
    my $rank = plugin::BlessingRank($client);

    my $head = '<c "#FFD700">' . bc_esc($title) . '</c><br>'
        . '<c "#AAAAAA">Task ' . $r->{task} . ' - '
        . ($is_ag ? 'Tranquil Keeper, Plane of Tranquility' : 'Keeper of Devotion, The Bazaar')
        . '</c><br>';

    if (!$is_ag && $agnostic) {
        $head .= q{<c "#FFAA00">You are Agnostic: the Bazaar Keeper will not accept your idol. Follow the Tranquil Keeper path instead.</c><br>};
    }
    elsif ($is_ag && !$agnostic) {
        $head .= q{<c "#FFAA00">You follow } . bc_esc(plugin::BlessingDeityName($deity))
            . q{. The Tranquil Keeper only serves Agnostics; use your own god's page.</c><br>};
    }
    elsif (!$is_ag && int($deity) != int($r->{deity_id}) && int($deity) != 0) {
        $head .= q{<c "#FFAA00">You follow } . bc_esc(plugin::BlessingDeityName($deity))
            . q{; this page is for } . bc_esc($name) . q{.</c><br>};
    }

    if ($rank >= 1) {
        $head .= q{<c "#87CEEB">You already hold Rank } . $rank . q{.</c><br>};
    }
    elsif ($client->IsTaskActive($r->{task})) {
        my $task_name = $is_ag ? 'Devotion to the Cause' : 'Devotion to ' . $name;
        $head .= q{<c "#87CEEB">Your task, } . bc_esc($task_name) . q{, is active in your journal.</c><br>};
    }
    $head .= '<br>';

    my @blocks;
    if ($is_ag) {
        $head .= q{<c "#87CEEB">You must bind a cause before you can take the task. Rank II will require all sixteen favors.</c><br><br>};
        push @blocks, q{1. <c "#FFD700">Plane of Tranquility - HAIL the Tranquil Keeper.</c> /loc 590, -1480, -876 (roams around this anchor by the PoK portal stones). Hail, say "cause", then choose one: Legacy, Wealth, Myself, Love, Fun and Games, Revenge, Adventure, Valor, Glory, Peace, Battle, The People, Power, Justice, Nature, or Knowledge and Reason. This binds your path and gives you Devotion to the Cause.};
        push @blocks, q{2. <c "#FFD700">Pottery wheel - make an Unfired Idol.</c> Pottery 38; can fail (Sculpting Tools return only on success). Use: } . $BC_COMMON . q{ and a plain Jacinth.};
        push @blocks, q{3. <c "#FFD700">Kiln - fire the Unfired Idol.</c> Pottery 40; can fail. Use: Unfired Idol + Divine Crystalline Glaze + High Quality Firing Sheet -> Fired Idol.};
        push @blocks, q{4. <c "#FFD700">Plane of Tranquility - HAND IN the Fired Idol to the Tranquil Keeper.</c> This completes Devotion to the Cause and awakens Rank I. Changing cause later severs your devotion; you must earn it anew.};
    }
    else {
        my $fire_rule = $r->{fire_safe} ? 'always succeeds' : 'can fail';
        push @blocks, q{1. <c "#FFD700">The Bazaar - HAIL the Keeper of Devotion.</c> /loc 96, -91, -16 (roams around this anchor). Hail to receive "Devotion to } . bc_esc($name) . q{".};
        push @blocks, q{2. <c "#FFD700">Pottery wheel - make an } . bc_esc($r->{unfired}) . q{.</c> Pottery } . $r->{unfired_triv} . q{; can fail (Sculpting Tools return only on success). Use: } . $BC_COMMON . q{ and } . bc_esc($r->{gem}) . q{.};
        push @blocks, q{3. <c "#FFD700">Kiln - fire the } . bc_esc($r->{unfired}) . q{.</c> Pottery } . $r->{fire_triv} . q{; } . $fire_rule . q{. Use: } . bc_esc($r->{unfired}) . q{ + Divine Crystalline Glaze + High Quality Firing Sheet -> } . bc_esc($r->{idol}) . q{.};
        push @blocks, q{4. <c "#FFD700">The Bazaar - HAND IN the } . bc_esc($r->{idol}) . q{ to the Keeper of Devotion.</c> The hand-in completes Devotion to } . bc_esc($name) . q{ and awakens Rank I. Base, Enchanted and Legendary idols all count.};
    }

    push @blocks, bc_crafting_note();
    my $reward = $is_ag
        ? 'Rank I of the blessing of your cause, 1 blessing point and a 1% blessing proc chance. Rank II will require all sixteen favors.'
        : 'Rank I of the blessing of ' . $name . ', 1 blessing point and a 1% blessing proc chance.';
    my $tail = q{<c "#FFD700">Reward:</c> } . bc_esc($reward)
        . q{<br><c "#AAAAAA">All /loc numbers are in client /loc order (Y, X, Z). "Roams" is an anchor, not a fixed spot. Say "devotion" to a Keeper of Devotion for your live status.</c>};
    bc_popup($title, $head, \@blocks, $tail);
}

sub bc_r2_page {
    my ($client, $key) = @_;
    my $g = $BC_R1{$key};
    my $r2 = $BC_R2{$key};
    unless ($g && $r2) { plugin::NPCTell('I have no page for that path.'); return; }

    my $name = $g->{name};
    my $title = 'Rank II - ' . $r2->{title};
    my $deity = $client->GetDeity();
    my $agnostic = plugin::BlessingIsAgnostic($deity) ? 1 : 0;
    my $own = $BC_BY_DEITY{int($deity)};
    my $own_name = $own ? $BC_R1{$own}{name} : plugin::BlessingDeityName($deity);
    my $same_god = (!$agnostic && $own && $own eq $key) ? 1 : 0;
    my $rank = plugin::BlessingRank($client);
    my $task = $r2->{task};
    my $active = $client->IsTaskActive($task) ? 1 : 0;
    my $this_done = 0;
    if ($same_god) { $this_done = $rank >= 2 ? 1 : 0; }
    elsif ($agnostic) { $this_done = bc_favor_done($client, $key); }

    my $head = '<c "#FFD700">' . bc_esc($title) . '</c><br>'
        . '<c "#AAAAAA">Task ' . $task . ' - ' . bc_esc($r2->{giver}) . ' in ' . bc_esc($r2->{zone}) . ' - requires Rank I</c><br>';

    if (!$agnostic && $own && !$same_god) {
        $head .= q{<c "#FFAA00">You follow } . bc_esc($own_name)
            . q{; only your own god's Avatar will offer you this Favor. This page is reference only.</c><br>};
    }
    if ($rank < 1) {
        if ($agnostic) {
            $head .= q{<c "#FFAA00">You have not yet earned Agnostic Rank I. Bind a cause with the Tranquil Keeper, forge the Fired Idol, and deliver it first.</c><br>};
        } else {
            $head .= q{<c "#FFAA00">You need Rank I of } . bc_esc($name) . q{ first - forge its Golden Idol and deliver it to the Keeper of Devotion in The Bazaar.</c><br>};
        }
    }
    elsif ($this_done) {
        $head .= q{<c "#87CEEB">You have already earned this favor.</c><br>};
    }
    elsif ($agnostic) {
        $head .= q{<c "#87CEEB">Agnostic favors: } . plugin::BlessingFavorCount($client) . q{ of 16. You may take this one in any order; all sixteen are required.</c><br>};
    }

    my $state;
    my $first_open = -1;
    if ($active) {
        my ($s, $done_count, $fo) = bc_steps_progress($client, $task, $r2->{steps});
        $state = $s;
        $first_open = $fo;
        my $total = scalar @{ $r2->{steps} };
        if ($first_open >= 0) {
            $head .= q{<c "#87CEEB">Your task is active: } . $done_count . q{ of } . $total . q{ steps done; step } . ($first_open + 1) . q{ is next.</c><br>};
        } else {
            $head .= q{<c "#87CEEB">Your task is active; all listed steps are marked done.</c><br>};
        }
    }
    $head .= '<br>';

    my @blocks;
    for my $i (0 .. $#{ $r2->{steps} }) {
        my $mark = '';
        if ($active) {
            my $st = $state->[$i];
            if ($st->{all}) {
                $mark = '<c "#00CC00">[done]</c> ';
            }
            elsif ($i == $first_open) {
                $mark = '<c "#FFD700">[next]</c> ';
                $mark .= '(' . $st->{got} . '/' . $st->{need} . ') ' if $st->{need} > 1;
            }
        }
        push @blocks, '<c "#FFFFFF">' . ($i + 1) . '.</c> ' . $mark . bc_esc($r2->{steps}[$i]{text});
    }
    for my $extra (@{ $r2->{extra} || [] }) {
        push @blocks, bc_esc($extra);
    }

    my $focus = 'Fireworks Focus of ' . $name;
    my $reward = $agnostic
        ? $focus . '. Each favor pays its Focus at once; the 16th favor also awakens Rank II and gives a Potion of Adventure II.'
        : $focus . ' and a Potion of Adventure II, plus 1 blessing point and Rank II.';
    my $tail = q{<c "#FFD700">Reward:</c> } . bc_esc($reward)
        . q{<br><c "#AAAAAA">All /loc numbers are in client /loc order (Y, X, Z). "Roams" is an anchor, not a fixed spot.</c>};
    bc_popup($title, $head, \@blocks, $tail);
}

sub bc_favor_links {
    my ($client) = @_;
    my @links;
    for my $key (@BC_ORDER) {
        my $done = bc_favor_done($client, $key);
        push @links, bc_sl("rank 2 $key", $BC_R1{$key}{name} . ($done ? ' (done)' : ''));
    }
    return @links;
}

sub bc_agnostic_r2_menu {
    my ($client) = @_;
    my $count = plugin::BlessingFavorCount($client);
    my $rank = plugin::BlessingRank($client);
    my $lead = 'Agnostic Rank II - you must earn all sixteen favors, in any order. You have '
        . $count . ' of 16. Each favor gives its god\'s Fireworks Focus; the 16th also awakens Rank II and gives a Potion of Adventure II.';
    if ($rank < 1) {
        $lead .= ' You need Agnostic Rank I first: bind a cause with the Tranquil Keeper and deliver the Fired Idol.';
    }
    plugin::NPCTell($lead . '  ' . join('  ', bc_favor_links($client)));
}

sub bc_my_path {
    my ($client) = @_;
    my $deity = $client->GetDeity();
    my $rank = plugin::BlessingRank($client);

    if (plugin::BlessingIsAgnostic($deity)) {
        my $cause = plugin::BlessingCause($client);
        my $label = $cause ? plugin::BlessingCauseLabel($cause) : '';
        if (!$cause) {
            plugin::NPCTell(
                'You walk alone. The Tranquil Keeper, by the Plane of Knowledge portal stones in Plane of Tranquility (/loc 590, -1480, -876; roams nearby), must first bind your cause: hail and say "cause". '
                . bc_sl('rank 1 agnostic', 'Open the Agnostic Rank I guide') . '.'
            );
            return;
        }
        if ($rank < 1) {
            my $active = $client->IsTaskActive($BC_AGNOSTIC_R1->{task}) ? ' Your task, Devotion to the Cause, is active in your journal.' : '';
            plugin::NPCTell(
                'You are bound to ' . $label . '.' . $active . ' '
                . bc_sl('rank 1 agnostic', 'Open the Agnostic Rank I guide') . '.'
            );
            return;
        }
        if ($rank < 2) {
            plugin::NPCTell(
                'Your devotion is bound to ' . $label . '. Favors of the gods: ' . plugin::BlessingFavorCount($client) . ' of 16. All sixteen are required, in any order. '
                . join('  ', bc_favor_links($client))
            );
            return;
        }
        plugin::NPCTell(
            'All sixteen favors are yours. You carry Rank II of your devotion. Ranks III through X are bought from any Keeper of Devotion: ' . plugin::BlessingBuyCostText() . ' each.'
        );
        return;
    }

    my $key = $BC_BY_DEITY{int($deity)};
    unless ($key) {
        plugin::NPCTell('I cannot read your deity. Tell me [Rank I] or [Rank II] and choose a god.');
        return;
    }
    my $name = $BC_R1{$key}{name};
    my $r2 = $BC_R2{$key};

    if ($rank < 1) {
        my $active = $client->IsTaskActive($BC_R1{$key}{task});
        my $status = $active
            ? 'Your task, Devotion to ' . $name . ', is active in your journal. '
            : 'Hail the Keeper of Devotion in The Bazaar to receive Devotion to ' . $name . ', then forge its Golden Idol. ';
        plugin::NPCTell(
            'You follow ' . $name . '. ' . $status
            . bc_sl("rank 1 $key", 'Open your Rank I guide') . '.'
        );
        return;
    }
    if ($rank == 1) {
        my $active = $r2 && $client->IsTaskActive($r2->{task});
        my $status = '';
        if ($active) {
            my ($state, $done_count, $first_open) = bc_steps_progress($client, $r2->{task}, $r2->{steps});
            my $total = scalar @{ $r2->{steps} };
            if ($first_open >= 0) {
                $status = ' Your task, ' . $r2->{title} . ', is active: step ' . ($first_open + 1) . ' of ' . $total . ' is next.';
            } else {
                $status = ' Your task, ' . $r2->{title} . ', is active; all listed steps are marked done.';
            }
        }
        elsif ($r2) {
            $status = ' Your next step is ' . $r2->{title} . ', from ' . $r2->{giver} . ' in ' . $r2->{zone} . '.';
        }
        plugin::NPCTell(
            'You follow ' . $name . ' and hold Rank I.' . $status . ' '
            . bc_sl("rank 2 $key", 'Open the Rank II guide') . '.'
        );
        return;
    }
    plugin::NPCTell(
        'You follow ' . $name . ' and hold Rank ' . $rank . '. The two quested ranks are done. Ranks III through X are bought from any Keeper of Devotion: ' . plugin::BlessingBuyCostText() . ' each. '
        . bc_sl("rank 1 $key", 'Review Rank I') . '  ' . bc_sl("rank 2 $key", 'Review Rank II') . '.'
    );
}

sub EVENT_SAY {
    my $t = lc($text // '');
    $t =~ s/^\s+|\s+$//g;
    $t =~ s/[.!?]+$//;
    $t =~ s/\s+/ /g;

    if ($t =~ /^(?:hail|hi|hello|greetings)\b/) { bc_main_menu(); return; }
    if ($t eq 'my path' || $t eq 'path' || $t eq 'status') { bc_my_path($client); return; }
    if ($t eq 'how it works' || $t eq 'how does it work' || $t eq 'rules' || $t eq 'help') { bc_how(); return; }

    if ($t =~ /^rank\s+(1|2|i|ii)\b(.*)$/) {
        my ($rn, $rest) = ($1, $2);
        $rn = 1 if $rn eq 'i';
        $rn = 2 if $rn eq 'ii';
        $rest =~ s/^\s+|\s+$//g;
        if (length $rest) {
            my $key = bc_key_from_text($rest);
            if (defined $key && $key eq 'agnostic') {
                if ($rn == 2) { bc_agnostic_r2_menu($client); } else { bc_r1_page($client, 'agnostic'); }
                return;
            }
            if (defined $key && exists $BC_R1{$key}) {
                if ($rn == 1) { bc_r1_page($client, $key); } else { bc_r2_page($client, $key); }
                return;
            }
            plugin::NPCTell('I do not know that god. Choose a name from my list.');
            bc_rank_menu($rn);
            return;
        }
        bc_rank_menu($rn);
        return;
    }

    my $bare = bc_key_from_text($t);
    if (defined $bare && $bare eq 'agnostic') {
        bc_r1_page($client, 'agnostic');
        return;
    }
    if (defined $bare && exists $BC_R1{$bare}) { bc_god_hub($client, $bare); return; }

    bc_main_menu();
}

sub EVENT_ITEM {
    plugin::return_items(\%itemcount);
}


return 1;
