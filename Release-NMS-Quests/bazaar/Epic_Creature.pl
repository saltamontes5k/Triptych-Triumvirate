# Epic_Creature.pl - The Bazaar
# Epic crib-sheet NPC: for every class, the 1.0 -> 1.5 -> 2.0 chain with the
# actionable steps (start NPC, drops, hand-ins, key fights, final turn-in),
# plus the shared An Epic Request (technical 3.0) and epic-updates pages.
# READ-ONLY: this NPC never grants, sets, or checks a flag, never hands out an
# item and never spawns anything.
#
# Data source: the Allakhazam quest pages for each tier (1.0, 1.5 pre-quest,
# 1.5, 2.0), condensed to one line per step. Where this server's own quest
# scripts differ, the in-game quest text wins - the Creature is a map, not a
# hand-in.
#
# Layout: a single heredoc table, one "@@ <class>|<tier>|<item>" header per
# page, then numbered steps. The parser below turns it into %GUIDE.
#
# Helper plugins: NMS_general.pl (NPCTell / BlueText / YellowText).

my %CLASS = (
    'bard'        => [ 'Bard',         8 ],
    'beastlord'   => [ 'Beastlord',   15 ],
    'berserker'   => [ 'Berserker',   16 ],
    'cleric'      => [ 'Cleric',       2 ],
    'druid'       => [ 'Druid',        6 ],
    'enchanter'   => [ 'Enchanter',   14 ],
    'magician'    => [ 'Magician',    13 ],
    'monk'        => [ 'Monk',         7 ],
    'necromancer' => [ 'Necromancer', 11 ],
    'paladin'     => [ 'Paladin',      3 ],
    'ranger'      => [ 'Ranger',       4 ],
    'rogue'       => [ 'Rogue',        9 ],
    'shadowknight'=> [ 'Shadowknight', 5 ],
    'shaman'      => [ 'Shaman',      10 ],
    'warrior'     => [ 'Warrior',      1 ],
    'wizard'      => [ 'Wizard',      12 ],
);

my %GUIDE;

my $EPIC_DATA = <<'END_EPIC_DATA';
@@ warrior|1.0|Jagged Blade of War
[East Freeport] Hail Kargek Redblade at -1300,-380, say 'Favor' and receive a Wax Sealed Note.
[Feerrott] Give the Wax Sealed Note to Oknoggin Stonesmacker at 800,1140 for a Tiny Lute.
[East Freeport] Give the Tiny Lute to Kargek Redblade to receive Redblade's Legacy.
[East Karana] Give Redblade's Legacy to Tenal Redblade for a Totem of the Freezing War.
[Permafrost] Kill an Ice Goblin Wizard and loot a Heart of Frost.
[East Karana] Give Tenal the Totem of the Freezing War and Heart of Frost for the Totem of Fiery War.
[Nagafen's Lair] (RAID) Kill Nagafen for a Red Dragon Scale, or Talendor in Skyfire Mountains.
[Emerald Jungle] (RAID) Kill Severilous for a Green Dragon Scale, or Hoshkar in Veeshan's Peak.
[East Karana] Give Tenal the Totem of Fiery War plus both Dragon Scales for the Mark of the Sword.
[Plane of Hate] (RAID) Kill the Hand of the Maestro and loot the Hand of the Maestro.
[East Karana] Give Tenal the Mark of the Sword and the Hand of the Maestro for his Note to Kargek.
[Plane of Sky] (RAID) Kill the Spiroc Lord on Island 5 and loot a Spiroc Wingblade.
[East Freeport] Give Kargek the Note and the Spiroc Wingblade to receive the Red Scabbard.
[Permafrost] Kill Ice Giants and loot a Block of Permafrost.
[Ocean of Tears] Give Denken Strongpick the Block, a Keg of Vox Tail Ale and 2 Rebreathers for the Ancient Sword Blade.
[Chardok] (RAID) Kill Queen Velazul Di`zok and loot the Ancient Blade.
[Timorous Deep] Pick up the Severely Damaged Dragon Head Hilt at the chessboard, base of the King piece.
[Dreadlands] Kill the Mountain Giant Patriarch and loot a Giant Sized Monocle.
[Frontier Mountains] Give the Giant Sized Monocle to Mentrax Mountainbone for Rejesiam Ore.
[Plane of Fear] (RAID) Kill Fright, Dread or Terror for a Ball of Everliving Golem.
[East Freeport] Give Wenden the damaged hilt, Rejesiam Ore and Ball of Everliving Golem for the Finely Crafted Hilt.
[Lake Rathe] Pick up the Unjeweled Dragon Head Hilt on the lake floor at 2513,920.
[East Freeport] Give Wenden the Unjeweled Hilt, a diamond, jacinth and black sapphire for the Jeweled Hilt.
[East Freeport] (combine) Combine both hilts, the Ancient Sword Blade and Ancient Blade in the Red Scabbard for the Jagged Blade of War.
@@ warrior|1.5|Champion's Sword of Eternal Power
[Gate] Own the Jagged Blade of War, or complete the Warrior 1.5 pre-quest (Korbuk's Blade of Mastery).
[Dranik's Scar] Hail Korbuk Brimblade at -1045,-1365 and gather the Decomposing Pages I-III and Cover.
[Abysmal Sea] Give the pages and cover to Rewina Jalmoy at -310,250 for the Recounted History of War.
[Dranik's Scar] Give the history to Korbuk for the Energy Receptor, follow it to the Blackfall Ore, then give it for Smelting Plans.
[Nedaria's Landing] Give a blacksmith 7 Water Flasks, then Korezna Orecleaver the ore and plans for a Blackfall Blade.
[Dranik's Scar] Give the Blackfall Blade to Korbuk for the hidden Vxed flag.
[Vxed] Kill the three Blackfall Borerlings, then the Blackfall Borer, and loot a Vial of Blackfall Blood.
[Dranik's Scar] Give the vial to Korbuk for a Sealed Vial of Blackfall Blood.
[Everfrost] Give the sealed vial to Kimber Whitefoot in the morning; return at 7 PM for the Potion of Blackfall Spirit.
[Dranik's Scar] Give the Potion of Blackfall Spirit to Korbuk.
[The Bloodfields] (RAID) Kill 4 Girplan Slashers to spawn the Girplan Devourer; loot the Decrepit Hilt.
[Dranik's Scar] Give the Decrepit Hilt to Korbuk.
[Firiona Vie] (combine) Give Corfia Nultethen (Elder Elvish) a Platinum Bar and a Nocturnal Mask of Acuity, then the hilt.
[Veksar] Kill Decaying Lord Galuk Drek and loot the Skeletal Tome of Galuk Drek.
[Firiona Vie] Give the tome to Corfia for a Glistening Hilt.
[Dranik's Scar] Give the Glistening Hilt to Korbuk.
[Wall of Slaughter] (RAID) Kill the Dragorn Champion for the Stone of Eternal Power: Northeast Eye.
[Nobles' Causeway] Ground spawn the Southwest Eye at 1140,665; also Muramite Proving Grounds -3765,-730 and Bloodfields 1530,1040.
[Dranik's Scar] Give Korbuk the four eyes.
[Butcherblock] (combine) Forge a Gemming Tool; give it and Spell: Fire to Gridbar, then the Glistening Hilt for a Carved Keg Stamp.
[Shadow Haven] Give the Carved Keg Stamp to Koren Galund at -310,1440 for a Tube of Setting Solution.
[Butcherblock] Give the Tube of Setting Solution to Gridbar Galund for the Hilt of Eternal Power.
[Dranik's Scar] Give the Hilt of Eternal Power to Korbuk.
[Ruined City of Dranik] (RAID) Give Krekk Brimblade the blade, potion and hilt; kill him and loot the Champion's Sword of Eternal Power.
@@ warrior|2.0|Kreljnok's Sword of Eternal Power
[Dranik's Scar] Hail Korbuk Brimblade at -1045,-1365 with the Champion's Sword of Eternal Power.
[Muramite Proving Grounds] Kill the Possessed Brute and loot Kreljnok's Muddled Rage.
[Dranik's Scar] Give Kreljnok's Muddled Rage to Korbuk.
[Iceclad Ocean] Give Fazzle Thumpkin the Frozen Pestle ground spawn at 1070,5225; he stands at 3945,-20005.
[Iceclad Ocean] Receive Fazzle's Map of East Wastes and hold it at night in the eastern wastes.
[Eastern Wastes] At about 8 PM the map leads to -6300,3600; hail Larnik and say 'Korbuk sent me'.
[Eastern Wastes] Kill Larnik the Recluse and loot Larnik's Locked Purification Kit.
[Dranik's Scar] Give the kit to Korbuk for Larnik's Unlocked Purification Kit.
[Dranik's Scar] (combine) Combine Kreljnok's Muddled Rage in the kit for Kreljnok's Focused Rage.
[Dranik's Scar] Give Kreljnok's Focused Rage to Korbuk.
[Citadel of Anguish] (RAID) Loot a Globe of Discordant Energy from Vangl, Jelvan's Keepsake, Hanvar's Orb or Mata Muram.
[Dranik's Scar] Give the globe to Korbuk.
[Dranik's Scar] Hand Korbuk the Focused Rage and the Champion's Sword for a Raging Sword of Eternal Power.
[Nobles' Causeway] (RAID) Zone in with a raid; Korbuk spawns at 1130,1160 and attacks.
[Nobles' Causeway] (RAID) Kill Korbuk, then kill the Essence of Kreljnok that spawns.
[Nobles' Causeway] Loot Brimblade's Scabbard and Kreljnok's Essence from the Essence of Kreljnok.
[Nobles' Causeway] (combine) Combine Kreljnok's Essence and the Raging Sword in Brimblade's Scabbard for Kreljnok's Sword of Eternal Power.
@@ cleric|1.0|Water Sprinkler of Nem Ankh
[Lake Rathetear] Kill Lord Bergurgle at 2800,150, or other aqua goblins, and loot Lord Bergurgle's Crown.
[Lake Rathetear] Give the crown to Shmendrik Lavawalker at 3600,0 for Oil of Fennin Ro.
[Lake Rathetear] Kill Shmendrik; the Spirit of Flame spawns and will kill Natasha if not killed quickly.
[Lake Rathetear] Loot the Damaged Goblin Crown from the Spirit of Flame.
[Lake Rathetear] Give the Damaged Goblin Crown to Natasha Whitewater for an Ornate Sea Shell.
[Timorous Deep] Give the Ornate Sea Shell to Omat Vastsea at -11565,-2235 for the Coral Statue of Tarew Marr.
[Temple of Solusek Ro] Give the statue to a seeker at 326,38 (9 AM-9 PM); he becomes a Plasmatic Priest and attacks.
[Temple of Solusek Ro] Kill the Plasmatic Priest and loot the Blood Soaked Plasmatic Priest Robe.
[Solusek's Eye] Kill Lord Gimblox at -796,-366 and loot Lord Gimblox's Signet Ring.
[Timorous Deep] Give the robe to Omat Vastsea for an Orb of Frozen Water.
[Timorous Deep] Give the Signet Ring to Natasha Whitewater for an Ornate Sea Shell II.
[Burning Woods] Give Ornate Sea Shell II to Naxot Deepwater at 3400,-2150 for a Message to Natasha.
[Burning Woods] Kill Ixiblat Fer at -2000,1500 and loot the Sceptre of Ixiblat Fer.
[Chardok] (RAID) Kill Overking Bathezid and loot the Singed Scroll.
[Timorous Deep] Give the sceptre and scroll to Omat Vastsea for the Orb of Clear Water.
[Timorous Deep] Give the Message to Natasha to Natasha Whitewater for a Shimmering Pearl.
[Nagafen's Lair] Give the Shimmering Pearl to Zordak Ragefire at -1380,-350 for a Swirling Pearl and Box of Bindings.
[Skyfire Mountains] Loot four Pearlescent Fragments from trash, then combine them in Zordak's Box of Bindings.
[Skyfire Mountains] Give the Assembled Pearlescent Shard to Warder Cecilia at 3000,-3200 for a Pearlescent Seal.
[Skyfire Mountains] (RAID) Kill Zordakalicus Ragefire and loot the Impure Heart of Zordak Ragefire.
[Skyfire Mountains] (combine) Combine the Pearlescent Seal and Swirling Pearl inside the Impure Heart for the Heart of Zordak Ragefire.
[Timorous Deep] Give the Heart of Zordak Ragefire to Omat Vastsea for the Orb of Vapor.
[Timorous Deep] Give Jhassad Oceanson the Orbs of Frozen Water, Clear Water and Vapor for the Orb of the Triumvirate.
[Timorous Deep] Give the Orb of the Triumvirate to the Avatar of Water for the Water Sprinkler of Nem Ankh.
@@ cleric|1.5|Harmony of the Soul
[Gate] Own the Water Sprinkler of Nem Ankh, or complete the Cleric 1.5 pre-quest (three Plasmatic high priests).
[Nedaria's Landing] Hail Tavon Vastsea at 1025,1525 and say 'call you to duty'.
[Barindu] Hail Jomaj Kaiijin at 130,-665; a Kyv Runner kills him and attacks, so kill it.
[Barindu] Kill nearby Muramites until an Encrypted Note drops.
[Abysmal Sea] Give the Encrypted Note to Shav the Cryptologist at -165,-295.
[Ferubi] Kill Muramites for the Ripped, Shredded, Tattered and Torn Quarters of a Map.
[Abysmal Sea] Give the four quarters to Shav for an Assembled Map.
[Nedaria's Landing] Give the Assembled Map to Cartographer Tweister at 1010,2725.
[Lesser Faydark] (RAID) Kill Taskmaster Mirot at -60,3430, his Wayfarers and the reanimated camp; loot a Magically Sealed Letter.
[Nedaria's Landing] Give the Magically Sealed Letter to Tavon Vastsea for a Dark Disciples Notice of Service.
[Wakening Lands] Give the note to Scout Leader Plavo at -3085,780.
[Ssraeshza Temple] Loot a Shissar Cerebral Cortex from a Shissar Arcanist or an elite temple guard.
[Western Wastes] Kill Scout Pirri and loot a Dragon Cerebrum.
[Akheva Ruins] Kill Atulinae`Vius and loot an Akhevan Brain Stem.
[Wakening Lands] (RAID) Give Plavo the three brains; Dark Disciple Master spawns with Plavo's Remains and minions.
[Wakening Lands] (RAID) Kill them all, then DPS the gilded chest for the Aegis of Chaotic Worship.
[Nedaria's Landing] Give the aegis to Tavon Vastsea, who returns it.
[Plane of Knowledge] Give the aegis to Borik Darkanvil at -390,500.
[Ruined City of Dranik] Hail Natvil at 990,-305.
[Wall of Slaughter] Loot Bazu Plasma from a Bazu, Murkglider Plasma from a Murkglider, Pyrilen Plasma from a Dragorn Assassin.
[Wall of Slaughter] (combine) Combine the three plasmas in a brew barrel, trivial 100, for a Soul Temper.
[Any forge] (combine) Combine the Soul Temper, a Water Flask and the Aegis of Chaotic Worship for the Harmony of the Soul.
@@ cleric|2.0|Aegis of Superior Divinity
[Ruined City of Dranik] Hail Natvil at 990,-305 with the Harmony of the Soul; he asks for a soulstone and a Globe.
[Nedaria's Landing] Hail Tavon Vastsea at 1025,1525 for news of Cryssa in Discord.
[The Bloodfields] Hail Cryssa at -640,-1080 in her alcove.
[The Bloodfields] Kill random nocs for the Top, Center and Bottom Sections of an Engraved Signet.
[The Bloodfields] Give the three sections to Cryssa for an Enchanted Signet of the Disciples.
[Wall of Slaughter] With the signet, kill trash in the north until a Dark Disciple spawns; loot a Dark Red Robe.
[The Bloodfields] Give the Dark Red Robe to Cryssa, who returns it.
[Timorous Deep] Give the robe to Omat Vastsea at -11565,-2225, who returns it as a Robe of Plasmatic Priesthood.
[Skyfire Mountains] Give the robe to Warder Cecilia at 3000,-3200.
[Muramite Proving Grounds] Complete any group trial and loot a Journal of the Prime Disciple.
[Muramite Proving Grounds] Loot a Torn Journal Page from random mobs.
[Muramite Proving Grounds] (RAID) Kill the Girplan Scavenger for a Ripped Journal Page.
[Muramite Proving Grounds] (combine) Combine the Torn and Ripped pages in the journal for an Ethereal Disciple's Journal.
[Timorous Deep] (RAID) Give the journal to Omat Vastsea; Gefaari Drokaz and Zordak Ragefire attack.
[Timorous Deep] (RAID) Kill Zordak Ragefire through his forms and minions; loot the Soulshard of Zordak.
[Citadel of Anguish] (RAID) Kill Warden Hanvar to spawn an Orb of Discordant Energy; loot the Globe of Discordant Energy.
[Ruined City of Dranik] Give Natvil the globe, the soulshard and the Epic 1.5 (remove augs) for the Aegis of Superior Divinity.
@@ paladin|1.0|Fiery Defender
Note: the last hand-in consumes the Fiery Avenger - finish that separate quest (Plane of Sky, Plane of Hate, Plane of Fear) before step 13.
[Plane of Fear] Hail Irak Altil and ask about the sword, shield, breastplate and how they can be cleansed.
[Plane of Hate] (GROUP) Kill the Thought Destroyer and loot the Tainted Darksteel Breastplate.
[The Hole] (GROUP) Kill the Keeper of the Tombs and loot the Tainted Darksteel Sword.
[Nektulos Forest] (GROUP) Say 'I am a paladin' to Kirak Vil, kill him and loot the Tainted Darksteel Shield.
[North Kaladim] Tell Jark 'I will get your dinner'; Nella Stonebraids spawns in the temple area.
[North Kaladim] Tell Nella 'Do you have Jark's Dinner?' and give the cold plate to Jark for a Pure Crystal.
[Erudin] Give Reklon Gnallen the Tainted Darksteel Breastplate and Pure Crystal for the Gleaming Crested Breastplate.
[East Freeport] Tell a peasant woman at 140,-545 'take this water to him' for a Bucket of Water.
[East Freeport] Give the Bucket of Water to Joshua at -35,-470 for a Bucket of Pure Water.
[Erudin] Give Reklon the Tainted Darksteel Sword and Bucket of Pure Water for the Gleaming Crested Sword.
[Felwithe] Give Elia the Pure the Tainted Darksteel Shield for the Gleaming Crested Shield.
[Erudin] Give Reklon the Gleaming Crested Shield, Breastplate and Sword for the Mark of Atonement.
[Plane of Fear] Give Irak Altil the Mark of Atonement and the Fiery Avenger (from its own quest) for the Fiery Defender.
@@ paladin|1.5|Redemption
[Gate] Own the Fiery Defender, or complete the Paladin 1.5 pre-quest (rebuild Couragebringer).
[Halls of Honor] Hail Irak Altil at 5,-1365, near the zoneline to the Temple of Marr.
[East Freeport] Hail Brunar Rankin at -100,-1015 for An Iksar's Note listing four fishing spots.
[Ocean of Tears] Fish at 265,-9195 on Sister Island (skill 100+); catch a Dark Fish's Scale.
[Ocean of Tears] Kill the Corrupted Koalindl that spawns and loot a Corrupted Koalindl's Heart.
[The Overthere] Fish at 3800,-2000 and loot another Corrupted Koalindl's Heart.
[Gulf of Gunthak] Fish at -181,-598,-47 and loot another Corrupted Koalindl's Heart.
[Nedaria's Landing] Fish out from the Wayfarers Camp at 1270,1750 for the fourth heart.
[North Qeynos] Give Enic Ruklin the four hearts for a Seal of Enic.
[Skyfire Mountains] Show Dry Sapara the Seal of Enic, kill Rithnok the Tormented, then hand back the soulstone.
[Dranik's Scar] Shard at 1000,100; also The Bloodfields 450,730, Nobles' Causeway -900,-350 and Ruined City of Dranik -500,360.
[Skyfire Mountains] (combine) Combine the four Soulstone Shards in Rithnok's Soulstone container.
[Dawnshroud Peaks] Hail Mikhal Young at 1340,-1285 for Drema's Locket, then give it to Drema Young in Mons Letalis.
[Dawnshroud Peaks] Take Denns Rootenpaw's Bone Collector's Bag; fill it with remains from Umbral Plains, Ssra and The Grey.
[Mons Letalis] Give Denns the filled bag for Enchanted Bone Powder, then give the powder to Drema Young.
[Mons Letalis] Kill the undead Drema and loot Drema's Soulstone container.
[The Tenebrous Mountains] Kill the Coterie Corruptor for a shard; then Plane of Nightmare's Shade of Mujaki for the other.
[Mons Letalis] (combine) Combine the two shards in Drema's Soulstone.
[Abysmal Sea] Hail Lovine Lemise at -185,195 for a potion bag; gather four drops in Natimbi, Riwwi, Qinimi and Barindu.
[Abysmal Sea] (combine) Combine the four drops in the bag; give it to Lovine, then Mist of the Breathless to Reiya.
[Ferubi] Kill the Shade of Reiya the Pained for a shard; Barindu's Vuranish Xxuro (RAID) drops the other.
[Halls of Honor] Hold the three soulstones and hail Irak Altil for the flag; Redis Linrok only opens the Catacombs expedition, he takes no turn-in.
[Wall of Slaughter] (RAID) Kill Durunal the Cursebearer and loot A Dark and Twisted Sword.
[Halls of Honor] (combine) Hold Redis' Soulstone (69983) as the fourth, give Irak the sword, then combine all four in it for Redemption.
@@ paladin|2.0|Nightbane, Sword of the Valiant
[Halls of Honor] Hail Irak Altil at 5,-1365 to learn about his master.
[Northern Felwithe] Hail Galrun Starforge at 45,-210 for Galrun's bag, a 4-slot container.
[Greater Faydark] Hail Guard Highmoon at -2005,-2350 about a Teir`Dal and vampire meeting.
[Lesser Faydark] Take the Teir`Dal Blood Pact from a tent table at -900,1110.
[Butcherblock Mountains] Hail Guard Mandin at 175,-345, then kill Signus Boran at the chessboard hut at night for her Fangs.
[Greater Faydark] Hail Guard Fayfear at 991,194 about activity in Crushbone.
[Crushbone] Kill the Orc Messenger in the first-floor throne room and loot Orcish Battle Plans.
[Steamfont Mountains] Give Bigilam Wantilans at -1695,480 a Mana Battery - Class Six for A Slain Vampire's Heart.
[Northern Felwithe] (combine) Hand Galrun the bag with the pact, fangs, plans and heart; return with a 1-54 group/expedition (min set to 1 here; solo only bypasses as GM).
[Mistmoore Catacombs] (RAID) Kill the fake Valdoon, then three Guardians, then Valdoon; loot Valdoon Kel`Novar's Heart.
[Northern Felwithe] Give the heart to Galrun for a Token of Cleansing.
[Natimbi] Hail Kemik Arulon at -910,-1615 for An Unfilled Set of Prayer Beads.
[North Qeynos] Buy the Qeynos bead from Ziska Ironforge (500 pp); loot the Freeport bead in West Freeport.
[North Felwithe] Buy the Felwithe bead from General Jyleel; North Kaladim's Datur Nightseer takes a Double Brewed Stout.
[Rathe Mountains] Give Shin Master Grubbus an empty Quiver of Marr; Erudin's Reklon Gnallen gives another bead.
[Ak'Anon] Hail Lewis Reldnok for a bead; Rivervale's Kaya Cloudfoot note to Deputy Cheel gives the last one.
[Natimbi] (combine) Combine all eight beads in the set and give them to Kemik Arulon.
[Dranik's Hollows] (GROUP) Kill Muridae the Plagued, give the beads to Anetal, return to Kemik for a Token of Compassion.
[Southern Desert of Ro] Hail Instructor Maerceci, then win the solo ring event at Keelee Rayin at 4775,-665.
[Southern Desert of Ro] (RAID) Kill Remal the Black at the orc camp and loot Keelee's Brooch for a Token of Chivalry.
[Muramite Proving Grounds] Kill Diad the Devourer, return Pashia's Sword, escort her to the Wall of Slaughter zoneline.
[Nedaria's Landing] Take Pashia's note to Duram Firechaser for a Token of Heroism.
[Plane of Sky] Give Inte Akera the four tokens and a Globe of Discordant Energy for two more tokens and the scabbard.
[Plane of Sky] (combine) Combine the six tokens with Redemption in the Scabbard of the Righteous for Nightbane.
@@ shadowknight|1.0|Innoruuk's Curse
[Overthere] Give Kurron Ni the Darkforge Breastplate, Greaves, Helm and 900 platinum all at once.
[Overthere] Kill Kurron Ni and loot the Letter to Duriek.
[Paineel] Give the Letter to Duriek Bloodpool.
[Neriak Foreign Quarter] Give Smaka 1000 platinum for a Cough Elixir.
[Paineel] Give the Cough Elixir to Duriek Bloodpool.
[The Hole] Kill a ratman guard in the jail area and loot a Dusty Tome.
[Paineel] Give the Dusty Tome to Duriek Bloodpool.
[Upper Guk] Kill the Froglok Shin Lord and loot the Ghoulbane.
[Plane of Fear] (RAID) Kill Cazic-Thule for The Soul Leech, Dark Sword of Blood, or Fright, Dread and Terror.
[Plane of Sky] (RAID) Kill monsters for the Blade of Abrogation.
[Rathe Mountains] Kill Rharzar and loot a Drake Spine.
[Plane of Hate] Kill ashenbone drakes and loot a Decrepit Hide.
[Qeynos Aqueducts] Give Teydar the Drake Spine, Decrepit Hide and an Enchanted Platinum Bar for a Decrepit Sheath.
[Paineel] Give Duriek the Ghoulbane, Soul Leech, Blade of Abrogation and Decrepit Sheath for the Corrupted Ghoulbane.
[Toxxulia Forest] Tell Knarthenne Skurl 'what heart of an innocent' for a Soulcase.
[Toxxulia Forest] Tell Marl Kastane 'what prophecy' for a Seal of Kastane.
[Paineel] Give the Seal of Kastane to Gerot Kastane for a Note to Marl, then give it to Marl Kastane.
[The Hole] Loot a Cell Key from a mimic chest in the city area and give it to Caradon in the jail.
[The Hole] Kill Kyrenna and Caradon; loot Blood of Kyrenna and Heart of Kyrenna.
[Toxxulia Forest] (combine) Combine the Heart in the Soulcase for the Heart of the Innocent; give the Blood to Marl for a Dark Shroud.
[The Hole] Give the Dark Shroud to the Ghost of Glohnor; kill the Mummy of Glohnor for the head and wrappings.
[Paineel] Give the Head of Glohnor to Gerot Kastane for the Head of the Valiant.
[Toxxulia Forest] Give the Glohnor wrappings to Marl Kastane for the Will of Innoruuk.
[City of Mist] (RAID) Give Lhranc the Corrupted Ghoulbane, Heart, Head and Will; kill him; give his token to Marl.
@@ shadowknight|1.5|Innoruuk's Voice
[Gate] Own Innoruuk's Curse, or complete the Shadowknight 1.5 pre-quest (Innoruuk's Voice, non-functional).
[Plane of Knowledge] Hail Sienn Kastane at -885,230; give her the non-functional Innoruuk's Voice if you have it.
[Ruined City of Dranik] Kill murkgliders or the Murkglider Breeder at -770,890 for a Gelatinous Murkglider Egg.
[Plane of Knowledge] Give the egg to Grand Librarian Maelin for The Silent Gods.
[Plane of Knowledge] Give The Silent Gods to Sienn Kastane.
[Plane of Nightmare] Kill a gloom nightmare for a Gloom Nightmare Hide.
[Plane of Growth] Kill a rolling plains steed for a Lock of Blessed Unicorn Hair.
[Plane of Fear] Kill Amygdalan knights and warriors for an Eye of the Dark God.
[Plane of Knowledge] (combine) Combine the three in a sewing kit or loom for a Sheath of Darktidings; give it to Sienn.
[Plane of Valor] Kill Fraga and loot Fraga's Parchment; give it to Sienn.
[Plane of Nightmare] Kill The Wailing Sister for a Wailing Rune and Wailing Sister Blood; give both to Sienn.
[Plane of Knowledge] Give Sienn's Sheathed Innoruuk's Voice to Gilina Yilzior at -665,1025.
[Timorous Deep] Hail Silithis Sisnta at 4865,-1620, kill her and loot Silithis's Head.
[Ocean of Tears] Hail Gubblegrot Smashfist at -1880,-1340, kill him and loot Gubblegrot's Head.
[Swamp of No Hope] Hail Skurza Slicekutt near 290,-570, kill him and loot Skurza's Head.
[Iceclad Ocean] Hail Giligatabbus Igglebix at 1100,-2700, kill him and loot his head.
[Plane of Knowledge] Give Gilina the four heads.
[Kithicor Forest] Walk to Tarnamil at 575,1665; six paladins spawn; kill them for 3 Paladin Blood Samples.
[Plane of Knowledge] Give Gilina the three blood samples and the Sheathed Innoruuk's Voice.
[Western Wastes] (RAID) Kill Sir Elmonious Falmont at -3200,-2300 and loot his Holy Symbol.
[Plane of Knowledge] Give Gilina the Holy Symbol for Innoruuk's Voice.
@@ shadowknight|2.0|Innoruuk's Dark Blessing
[Plane of Knowledge] Hail Gilina Yilzior at -665,1025 with Innoruuk's Voice.
[Plane of Knowledge] Kill Kilidna, who lies at 255,-160 on the north wall.
[Plane of Knowledge] Give Kilidna's Head to Gilina.
[Howling Stones] Loot Lhranc's Corroded Bracer from the golems.
[City of Mist] Kill Lord Ghiosk and black reavers for Lhranc's Pendant.
[Kithicor Forest] Kill undead such as a revenging knight, rotting knight or zombie advisor for Lhranc's Ring.
[Plane of Knowledge] Give the bracer, pendant and ring to Gilina for Lhranc's Earthly Anchor.
[Citadel of Anguish] (RAID) Loot a Globe of Discordant Energy from Hanvar's Orb, Mata Muram, Vangl or Jelvan's Keepsake.
[Ruined City of Dranik] Give Filligno the Slayer the anchor and globe; he stands at 2425,995.
[Ruined City of Dranik] (RAID) Kill the Minions of Lhranc until the real Lhranc spawns.
[Ruined City of Dranik] (RAID) Kill Lhranc and loot the Essence of the Shadowknight.
[Ruined City of Dranik] Give Filligno the Essence and Innoruuk's Voice for Innoruuk's Dark Blessing.
@@ ranger|1.0|Swiftwind and Earthcaller
[Burning Wood] Hail Telin Darkforest for a Worn Note; Faelin Bloodbriar (Greater Faydark) trades her Ring.
[Kithicor Forest] Giz X`Tin takes Faelin's Ring for a Dark Metal Coin; Telin (Burning Wood) returns it.
[East Karana] Althele (-3600,-1600) takes the coin for a Braided Grass Amulet; hand it to Sionae, Nuien and Teloa.
[East Karana] Kill the Dark Elf Corruptor and give its Fleshbound Tome to Althele for an Earth Stained Note.
[Misty Thicket] Give the Earth Stained Note to Ella Foodcrafter for a Shiny Tin Bowl.
[Everfrost] Forage Chilled Tundra Root; Heartfruit/Greater Faydark, Molded Mushroom/Innothule, Mudroot/Misty Thicket.
[Misty Thicket] Combine the four forages in the Shiny Tin Bowl for a Hardened Mixture (combine).
[Timorous Deep] Alrik Farsight gives a Crushed Pot; Farios Elianos (Felwithe) trades a Grocery List.
[North Felwithe] Merchant Nora trades a Bag of Provisions; Farios gives a Receipt; Alrik takes it for the Pattern.
[Firiona Vie] Forage a Rose of Firiona; Merdan Fleetfoot (Surefall Glade) trades a Wood Painting.
[Frontier Mountains] Give the Wood Painting to a human skeleton; Niera Farbreeze (Surefall) takes the Locket for Powder.
[City of Mist] Kill black reavers for a Jade Reaver; Kinlo Strongarm (North Kaladim) trades Clay.
[Any zone] Combine the Ancient Pattern, Platinum Speckled Powder and Clay into a Runecrested Bowl (combine).
[Misty Thicket] Give Ella the Hardened Mixture and Runecrested Bowl for a Softly Glowing Stone.
[Karnor's Castle] Kill Venril Sathir (RAID) for a Pulsing Green Stone; Foloal (Firiona Vie) makes a Warmly Glowing Stone.
[Burning Wood] Give the Warmly Glowing Stone to Telin Darkforest for an Ancient Longsword.
[The Hole] Give Ella's Shiny Tin Bowl to Jaeil the Wretched; kill Jaeil the Insane for a Soulbound Hammer.
[Erudin Palace] Mairee Silentone trades the Soulbound Hammer for a Dwarven Smiths Hammer.
[Plane of Sky] Kill essence tamers for a Swirling Sphere of Color; Mairee trades a Hammer of the Ancients.
[North Kaladim] Give Kinlo the Hammer of the Ancients to spawn Usbak the Old, who gives Mithril Ore.
[North Kaladim] Give Usbak the Ancient Longsword for a Refined Ancient Sword.
[North Kaladim] Give Kinlo the Small bit of Mithril Ore for a Refined Mithril Blade.
[Burning Wood] Give the Refined Ancient Sword to Telin to spawn Faelin, who trades Swiftwind.
[Plane of Hate] Loot a Shattered Emerald of Corruption; Xanuusus (North Karana) trades Earthcaller for it and the Mithril Blade.
@@ ranger|1.5|Heartwood Blade
[Any zone] Gate: own Earthcaller OR complete the 1.5 pre-quest chain for Essence of Earth and Wind (Swiftwind is not checked).
[East Karana] Hail Althele (-3600,-1600); forage a Sickly Maiden's Hair (Rathe Mountains) and give it to her.
[Surefall Glade] Give the Tuft to Corun Finisc for a Borrowed Medicine Bag and six Magical Sample Vials.
[Dranik's Scar] Forage a Fallen Tree Branch; combine it with a Whittling Knife (Abysmal Sea) into a Long Net Pole (combine).
[Dragon Necropolis] Loot 4 Phase Spider Silks; combine with foraged Pine Sap for Phase Netting (combine).
[Any zone] Combine the Long Net Pole and Phase Netting in a fletching kit for a Large Butterfly Net (combine).
[Omens of War zones] Combine foraged Golanda Nuts with Smithy Hammers into 8 Fibrous Ropes, then an Eight-loop Lasso (combine).
[Siren's Grotto] Net a twitching swordfish (-156,+75) and combine the capture with a Magical Sample Vial (combine).
[Cazic Thule] Net a sickly mosquito (+990,-55) and combine the capture with a Magical Sample Vial (combine).
[Temple of Droga] Lasso a bloated drogan spider (+450,+410) and combine the capture with a Vial (combine).
[Chardok, Halls of Betrayal] Lasso a leprous chokidai (+165,+40) and combine the capture with a Vial (combine).
[Surefall Glade] Combine the four blood samples and give the Closed Medicine Bag to Corun.
[Western Wastes] Kill a neuralgic huntress between the canyons for Neuralgic Wyvern Blood.
[Veksar] Kill an asteatotic highborn (-335,-270) for Asteatotic Veksar Blood.
[Surefall Glade] Combine the two new samples with the four in the bag; give Corun the Full Medicine Bag for his Notes.
[West Freeport] Give Corun's Notes to Shana Liskia (-180,-910) and get them back annotated.
[The Deep] Kill an ancient thought horror (-750,+400) for Thick Spinal Fluid; Shana trades it for a Mind Crystal.
[East Karana] Show the Mind Crystal to Althele and Tholris for Red and Violet Crystals.
[West Freeport] Shana trades the crystals for a Letter to Corun; Corun (Surefall) takes it and the Crystal for a Seed.
[The Bloodfields] (RAID) At +300,+750 with the seed, defeat Marshal Histent and free Grinbik for Grinbik's Blessing.
[Natimbi] (RAID) At -550,+1600 fight Spiritbinder Trenzar; spare Senvial of the Mist for Senvial's Blessing.
[Jaggedpine Forest] Combine Seed and Blessings in Fertile Earth at +1380,-960; Corun takes the Spring Seed for Silver.
[Ruined City of Dranik] (RAID) At +2292,-944 kill Sverins Fireskin and spare Uisima for Wind-blessed Heartwood.
[Any zone] Combine the Wind-blessed Heartwood and Block of Purest Silver in a fletching kit (combine).
@@ ranger|2.0|Aurora, the Heartwood Blade
[Nedaria's Landing] Hail a Wayfarers Brotherhood Officer (+500,+1450).
[Noble's Causeway] Fight Siflu (+240,+655) down to 15% HP and say "adventurers" for a Heated Loadstone.
[Wall of Slaughter] With the Loadstone spawn a mangled muramite captain (-1115,+40); loot the Travelers Journal and Spirit Manacles.
[Nedaria's Landing] Give the Travelers Journal to the Wayfarers Brotherhood Officer.
[Torgiran Mines] Kill a crazed miner, delirious miner or broken Skull Bruiser for a Crooked Cage.
[Plane of Fire] Kill mephits for a Living Fragment of Fire.
[Plane of Water] Kill mephits for a Living Fragment of Water.
[Any zone] Combine Earthcaller/Swiftwind (or Air/Earth Fragments), Fire and Water Fragments, Loadstone, Manacles in the Crooked Cage (combine).
[Riftseeker's Sanctum] Trigger Craftmaster Tieranu for a Ring of Warmth.
[Wall of Slaughter] Trigger Herrian Warfrost in the MPG tunnels for a Hoarfrost Wand.
[Any zone] Combine the Hoarfrost Wand and Ring of Warmth in the Spirit Cage (combine).
[Asylum of Anguish] (RAID) Loot a Globe of Discordant Energy from Warden Hanvar or other Anguish events.
[Asylum of Anguish] Combine the Globe in the Elemental Ice Spirit Cage to spawn Oshimai Spirit of the High Air.
[Asylum of Anguish] Give Oshimai the Globe, Heartwood Blade and Elemental Ice Spirit Cage for Aurora.
@@ druid|1.0|Nature Walker's Scimitar
[Burning Wood] Hail Telin Darkforest (high amiable) for a Worn Note; Faelin (Greater Faydark) trades her Ring.
[Kithicor Forest] Giz X`Tin takes the Ring for a Dark Metal Coin; Telin (Burning Wood) returns it.
[East Karana] Althele (-3600,-1600) takes the coin for a Braided Grass Amulet; hand it to Sionae, Nuien and Teloa.
[East Karana] Kill the Dark Elf Corruptor (keep Althele alive), then give Althele its Fleshbound Tome for a Note.
[Misty Thicket] Give the Earth Stained Note to Ella Foodcrafter for a Shiny Tin Bowl.
[Everfrost] Forage Chilled Tundra Root; Heartfruit/Greater Faydark, Molded Mushroom/Innothule, Mudroot/Misty Thicket.
[Misty Thicket] Combine the four forages in the Shiny Tin Bowl for a Hardened Mixture (combine).
[Timorous Deep] Alrik Farsight gives a Crushed Pot; Farios Elianos (Felwithe) trades a Grocery List.
[North Felwithe] Merchant Nora trades a Bag of Provisions; Farios gives a Receipt; Alrik takes it for the Pattern.
[Firiona Vie] Forage a Rose of Firiona; Merdan (Surefall) trades a Painting; Niera takes the Locket from Frontier.
[City of Mist] Kill black reavers for a Jade Reaver; Kinlo Strongarm (North Kaladim) trades Clay.
[Any zone] Combine the Ancient Pattern, Platinum Speckled Powder and Clay into a Runecrested Bowl (combine).
[Misty Thicket] Give Ella the Hardened Mixture and Runecrested Bowl for a Softly Glowing Stone.
[Karnor's Castle] Kill Venril Sathir (RAID) for a Pulsing Green Stone; Foloal (Firiona Vie) makes a Warmly Glowing Stone.
[Misty Thicket] Give Ella the Warmly Glowing Stone for an Elaborate Scimitar.
[Lake Rathetear] Kill the Corrupted Shaman for Clean Lakewater; the Mammoth (Everfrost) and Hill Giant (Rathe) drop the rest.
[North Karana] Give the three items to the withered treant; Yeka Ias (South Karana) trades the Antonica spirit.
[Kedge Keep] Kill the Corrupted Seahorse (Patriarch Room); the Corrupted Cyclops (Ocean of Tears) drops Seavine.
[Lesser Faydark] Kill the Corrupted Brownie for a Branch; give all three to the Pained Unicorn.
[Ak'Anon] Silox Azrix takes the Gleaming Unicorn Horn for the Cleansed Spirit of Faydwer.
[Emerald Jungle] Kill the Corrupted Gorilla for Bark; the Corrupted Barracuda (Lake of Ill Omen) drops Pure Water.
[Swamp of No Hope] Ulump Pujluk drops a Froglok Essence; Dolgin (Timorous Deep) takes it to spawn Faydedar (RAID) for a Pod.
[Overthere] Give the Pod, Bark, Water and Essence to Nekexin Virulence for the Cleansed Spirit of Kunark.
[North Karana] Give Xanuusus the Elaborate Scimitar and the three Cleansed Spirits for the Nature Walker's Scimitar.
@@ druid|1.5|Staff of Living Brambles
[Any zone] Gate: own the Nature Walker's Scimitar OR complete the 1.5 pre-quest chain for the Seed of Wrath.
[East Karana] Hail Althele (-3600,-1600); forage a Sickly Maiden's Hair (Rathe Mountains); Niera (Surefall) takes the Tuft.
[Lake of Ill Omen] Kill A Bloodgill Forager under the dome for a Handful of Diseased Maiden's Hair.
[Frontier Mountains] Brew a Green Body Paint and tailor it into a Poor Goblin Disguise (combine).
[Frontier Mountains] At 7PM gametime click the disguise at Droga; kill the real Goblin Hider for a Bag of Diseased Maiden's Hair.
[Cobalt Scar] Hail Blumblum Swigwater; kill An Ulthork Raider (Eastern Wastes) for a Carved Prexus Totem.
[Cobalt Scar] Give Blumblum the Totem; combine the Fish with a Gutting Knife for Soggy Maiden's Hair (combine).
[Feerrott] Hail Bouncer Flerb for Alligator Scales; Niera (Surefall Glade) cleans them.
[Cazic Thule] Kill A Greenblood Piranha for Meat; Malkidiv (Abysmal Sea) refines a broken stone worker into Refined Clay.
[Any zone] Combine the Refined Clay, Cleaned Scales, Meat and Water Flask in a kiln for an Alligator Charm (combine).
[Feerrott] Charm an alligator with the charm and lead it under the pillar bridge (-440,-93); kill A Swamp Terror.
[Surefall Glade] Combine the four hairs in the bag; give Niera the Sealed Collection Bag and Wrapped Mangled Head.
[Plane of Knowledge] Get Fresh Awakenings books from Arelat; Beddia trades Healing Plants and Niera Healing Notes.
[East Freeport] Find Soulbinder Grunson, then Caskin Marsheart in the bard guild.
[North Ro] Ask a madman about Geadin for a Soul Stone; learn Animating Heads in Toxxulia Forest.
[Feerrott] Combine the Soul Stone and Animating Heads in the Mangled Head, then the Disease Rune, for a Runed Skull (combine).
[Surefall Glade] Give Niera the Runed Skull and Notes; the Great Bear (Plane of Justice) gives seeds; Niera returns a Seed and Mind Crystal.
[South Qeynos] Kill a furtive figure in the Lion's Mane Inn for Hasty Notes; at midnight kill three at the Southern Karana ring.
[West Freeport] Shana takes the fragments for a bag; kill Glenfire and Azibelle (Harbingers' Spire); Shana takes the bag for a Bowl.
[Natimbi] Clear the Reborn event for Energized Noc Blood; combine it, Emerald Moss and the Mind Crystal (combine).
[Abysmal Sea] Silanda takes the Clear Mind Crystal; combine Sketch, Clay and Water Flask, then Energized Clay (combine).
[Ruined City of Dranik] (RAID) Kill a cracked earthshaker (P120,N1300) for a Chunk of Energized Clay.
[Kithicor Forest] (RAID) Kill the Blackened Treant, its Branches and the Blackened Dryad for Blackened Earth.
[Any zone] Combine Blackened Earth, Living Brambles Seed and Clear Mind Crystal in the Reinforced Aerated Pot (combine).
@@ druid|2.0|Staff of Everliving Brambles
[Abysmal Sea] Hail Reyfin Malakwa (+225,+285,+98) for a Ragged Cloth Bag.
[Barindu] Forage 2 Rune Fragments (also in Ferubi).
[Qinimi] Find a broken ritesdancer (-355,-1065) for a third Rune Fragment.
[Abysmal Sea] Combine the three fragments in the bag and give the Wrapped Cloth Bag to Reyfin (combine).
[Nedaria's Landing] Give the Rune of Yuisaha to Historian Finrazel (+1080,+1505) for a Thick Leather Bag.
[Noble's Causeway] Kill Bazu Scavenger for a Frost Shard.
[Dranik's Scar] (RAID) Kill Tranlinor the Maimed near -850,+1075 for a Wind Shard.
[Wall of Slaughter] (RAID) Kill the nervous guardians and Lightning Lord (+265,+460) for a Rain Shard.
[Qinimi] (RAID) At the shrine (-735,-890) kill the Spiritlords and Commander Gorlakt for a Spirit Shard.
[Any zone] Combine the four shards in the Thick Leather Bag for a Synched Leather Bag (combine).
[Nedaria's Landing] Show the Synched Leather Bag to Historian Finrazel.
[Abysmal Sea] Give the bag to Reyfin, then to Silanda Leafdew (-315,+200) for an Insulated Container Sketch.
[Abysmal Sea] Have Hiloan O`Yviania refine a Chunk of Broken Ancient Stone Worker into Refined Clay.
[Any zone] Combine the Refined Clay and Sketch in a kiln for an Insulated Container (combine).
[Velketor's Laboratory] Kill Velketor's or Failed Experiments for a Pulsing Frozen Heart.
[Any zone] Combine the bag and heart in the Insulated Container for a Frozen Rain Spirit (combine).
[Burning Woods] Kill a crippled wurm (+3000,0) for an Everburning Jagged Tree Limb.
[Asylum of Anguish] (RAID) Loot a Globe of Discordant Energy from Warden Hanvar, Jelvan, Vangl or Mata Muram.
[Asylum of Anguish] Combine the Limb, Globe and Frozen Rain Spirit in the Insulated Container (combine).
[Asylum of Anguish] Yuisaha gives an Essence of Rainfall.
[Any zone] Combine the Essence of Rainfall with the Staff of Living Brambles in the Insulated Container (combine).
@@ monk|1.0|Celestial Fists
[Skyfire Mountains] Kill a named mob for the book Immortals.
[Erudin] Give Immortals to Tomekeeper Danl for Danl's Reference (do not turn in while feigned).
[Any zone] Complete the Monk Purple Headband and Red Sash of Order quests (or kill the Freeport monks).
[Nagafen's Lair] Kill Targin the Rock in the King room for the Code of Zan Fi.
[Lower Guk] Kill Raster of Guk for The Idol.
[South Karana] Give the Purple Headband and Code of Zan Fi to Brother Qwinn for a Needle of the Void.
[Rathe Mountains] Give the Red Sash of Order and The Idol to Brother Zephyl for a Rare Robe Pattern.
[Any zone] Combine a Shadow Wolf Pelt, Silk Swatch and Spell: Gather Shadows in a sewing kit for Shadow Silk (combine).
[Any zone] Combine Shadow Silk, Needle of the Void, Rare Robe Pattern and Song: Jonthan's Whistling Warsong (combine).
[Chardok] Kill an iksar betrayer for A Metal Pipe (Fi).
[Karnor's Castle] Kill a drolvarg pawbuster for A Metal Pipe (Zan).
[Dreadlands] Give both pipes and the Robe of the Lost Circle to Brother Balatin for the Robe of the Whistling Fists.
[Timorous Deep] Give Danl's Reference and the Robe to Lheao in the hidden cove for the Celestial Fists book.
[Lavastorm Mountains] Say "I challenge Eejag" to a fire sprite to spawn Eejag; kill him for a Charred Scale.
[Plane of Sky] Hand the Scale to a presence on Dojorn's Island to spawn Gwan; kill it for Breath of Gwan.
[Mines of Nurga] Give Breath of Gwan to a sleeping ogre to spawn Trunt; kill him for Trunt's Head.
[Overthere] Give Trunt's Head to the Astral Projection for an Eye of Kaiaren.
[Lake of Ill Omen] Give the Eye to an Astral Projection at 765,860 to spawn Vorash; kill Xenevorash for Demon Fangs.
[Trakanon's Teeth] Give the Celestial Fists book to mad Kaiaren, then to sane Kaiaren (p305,p2470).
[Trakanon's Teeth] Give the Book of Celestial Fists and Demon Fangs to sane Kaiaren for Celestial Fists.
@@ monk|1.5|Fistwraps of Celestial Discipline
[Any zone] Gate: own Celestial Fists OR complete the 1.5 pre-quest chain (Medal of Identity turn-in).
[Lake Rathetear] Hail a fallen student (+1350,+2075) and ask about his cursed dreams.
[Harbingers' Spire] Kill trash mobs for Muramite Sand and give it to the fallen student.
[Erudin] Hail Tomekeeper Danl, then Researcher Relreom in Shadow Haven (+370,+1200).
[Gulf of Gunthak] Loot a Section of Parchment from the beached ship (-730,-340); another is in The Hole (+65,+90).
[Howling Stones] Loot a Section of Parchment at +100,-20; another in Akheva Ruins (+710,-1425, south of Shei).
[Shadow Haven] Give all four parchments to Relreom for Danl's Missing Book.
[Erudin] Give the book to Danl; ask him about Vortix.
[Lake Rathetear] Say "Are you Vortix?" to the fallen student; ask where Kaiaren's diary is.
[Sirens Grotto] Kill Wygrish (-140,-215) for the right half of Kaiaren's Diary.
[Dulak's Harbor] Kill Quigli on the Windscorn for the left half of Kaiaren's Diary.
[Plane of Tranquility] Give both halves to Vortix (+1845,-735).
[The Scarlet Desert] Kill the Disciple of Sun (722,-949) for a Symbol of Sun.
[The Bazaar] Give Vortix's letter to Eryke Stremstin (-402,+146) and 1000pp for Celestial Thread.
[Western Wastes] At +3300,+2800 the Disciple of Moon spawns by proximity (saylink "prove yourself"); kill it.
[Plane of Justice] (RAID) Kill the epic Seventh Hammer for a Symbol of Order (requires the Mark of Justice).
[Any zone] Polish each symbol with Divine Crystalline Glaze in a kiln (combine).
[Any zone] Combine the polished symbols, Celestial Thread and a Belt Pattern into an Initiate's Sash (combine).
[Plane of Tranquility] Give the sash to Vortix.
[The Bloodfields] (RAID) Kill Kragsmash (-500,-1200) for Kaiaren's Mind.
[Harbingers' Spire] (RAID) Kill Windrush (+590,-2045) for Kaiaren's Body.
[Plane of Tranquility] Give Kaiaren's Mind and Body to Vortix.
[The Bloodfields] (RAID) Kill The Keeper (540,-170) for a Scribed Note.
[Plane of Tranquility] Give the note to Vortix for the Fistwraps of Celestial Discipline.
@@ monk|2.0|Transcended Fistwraps of Immortality
[Ocean of Tears] Hail Kaiaren on the aviak island (+1290,+3995).
[The Deep] Kill An Ancient Shrieker for Sunless Nectar.
[Any zone] Combine the Nectar with Spices and a Pie Tin for a Sugar and Spice Nectar Pie (combine).
[Veksar] Kill an ancient nobleman (+95,-290) for an Aged Piece of Meat.
[Any zone] Combine the Meat with Grilling Sauce, Bread and Cheese for an Aged Meat and Cheese Sandwich (combine).
[Ocean of Tears] Give both treats to Kaiaren.
[The Tenebrous Mountains] Kill the Disciple of Focus (-230,+900) for a Symbol of Focus.
[Plane of Valor] Kill the Disciple of Tranquility (+70,-1565) for a Symbol of Tranquility.
[Any zone] Polish both symbols with Divine Crystalline Glaze (combine).
[Ocean of Tears] Give Kaiaren the two polished symbols and your Initiate's Sash.
[Ocean of Tears] Kill Kaiaren for his blessing and instructions to seek a Globe of Discordant Energy.
[Asylum of Anguish] (RAID) Loot a Globe of Discordant Energy from Vangl, Jelvan, Hanvar's orb or Mata Muram.
[Plane of Tranquility] Give Vortix the Globe and your Fistwraps of Celestial Discipline.
[Plane of Knowledge] Give Sebast Muckle (+25,+75) the globe and fistwraps for the Transcended Fistwraps of Immortality.
@@ rogue|1.0|Ragebringer
[Qeynos Aqueducts] Hail Malka Rale (+380,-210) for Stanos' Pouch.
[West Karana] Give Stanos' Pouch to Vilnius the Small (+181,-6718) at night.
[Nagafen's Lair] Kill a kobold king for Fleshripper and a kobold champion for Painbringer.
[Lower Guk] Kill the froglok king for a Mithril Two-Handed Sword.
[Everfrost] Kill Karg Icebear for a Gigantic Zweihander.
[West Karana] Give Vilnius all four swords for a Jagged Diamond Dagger.
[Kedge Keep] Kill Phinigel Autropos for a Robe of the Kedge.
[South Karana] Kill The Ishva Mal for a Robe of the Ishva.
[Lower Guk] Kill the Ghoul Arch Magus for Shining Metallic Robes.
[Ocean of Tears] Kill the Oracle of K`Arnon for a Robe of the Oracle.
[West Karana] Give Vilnius the four robes for a Cazic Quill.
[North Kaladim] Pickpocket Founy Jestands for the Stained Parchment Top.
[Neriak Third Gate] Pickpocket Tani_N`Mar for the Stained Parchment Bottom.
[Highpass Hold] Say "Here to see Stanos" to Anson and give Stanos both parchments for a Combined Parchment.
[Lake Rathetear] Give Eldreth the Combined Parchment, 2 Bottles of Milk and 100p for a Scribbled Parchment.
[Plane of Hate] Loot the Book of Souls (+178,-320).
[Steamfont Mountains] Give Yendar the Scribbled Parchment, then give the respawned Yendar the Tattered Parchment and Book of Souls.
[Steamfont Mountains] Kill Renux for the Translated Parchment.
[Highpass Hold] Give Stanos the Translated Parchment for a Sealed Box.
[Kithicor Forest] (RAID) Give the Sealed Box to a dark elf in the central building; kill General V'Ghera for General's Pouch.
[Highpass Hold] Give Stanos the Cazic Quill, Jagged Diamond Dagger and General's Pouch for Ragebringer.
@@ rogue|1.5|Fatestealer
[Any zone] Gate: own Ragebringer; the Smuggler's Camp pre-quest does not open this chain on this server.
[Highpass Hold] Hail Stanos Herkanor (+10,+325); say "I need to see Stanos" to Anson McBale if he is down.
[Firiona Vie] Say "The sun is setting on the horizon" to Vorla Diensk (-440,-3310) for an Occluded Sun Pendant.
[Shar Vahl] A King's Feast for Rakutah (Blade Form); [Rivervale] Jumjum Twist for Lendel (Perfect Balance) (combine).
[North Kaladim] Relics for Diggins (Metallurgy); [Halas] Deceiver's Garb for Elyn (Grip) (combine).
[Paludal Caverns] Poisons for Arly (Endless Poison); [Neriak] Pazin Punox refuses his secret (combine).
[Overthere] Speak the pendant phrase to Inem R`Ker (+2865,+2145) for the bards' cease-and-desist notices.
[Abysmal Sea] Kill Galdorin Visigothe, Seana and Stefan Marsinger (Greater Faydark), then Lythe (East Freeport).
[Nedaria's Landing] Hail Lirprin (+1400,-170) and Smith Dandi; her forge is not hot enough.
[Any zone] (RAID) Hand the Firewatcher four Doomfire bits (+704,-542), then kill Culthor (+820,-440) for Smoldering Embers.
[Nedaria's Landing] Give Smith Dandi the Smoldering Embers of Solusek.
[Rivervale] Hail Shakey Scarecrow (-140,-410) and Reebo Leafsway about a new head.
[Tower of Frozen Shadow] Kill the Dark Huntress for a Water-Stained Ancient Tome; Sornita Eltern (Erudin) translates it.
[Estate of Unrest] Loot a Frightful Carved Pumpkin; parts also in Fungus Grove, Grieg's End and Dragon Necropolis.
[Hate's Fury] Get Tattooed Zombie Skin; Flame (Swamp of No Hope), Acid (ToFS), Formula (Miragul's Menagerie).
[Plane of Justice] Ask Zadyr Moralin in Elder Teir`Dal, then get Tears of the Forgotten from a Forgotten Spirit.
[Chardok, Halls of Betrayal] Combine all parts in the Cage of Transmutation (-365,+185) for a Jack-O-Lantern (combine).
[Rivervale] Give the Jack-O-Lantern to Shakey Scarecrow.
[Kithicor Forest] Get a Hemisphere of Blue Metal from Kithicor (-555,+1960); more bits in Torden and Plane of Mischief.
[Steamfont Mountains] Say "help" to Findleznax Grimblewimbus, then "yes" to the decomposing body to spawn Renux Herkanor; kill her for a Festering Heart of Rage.
[Any zone] Combine the blue metal pieces and heart in a forge for a Pulsating Blue Metal Sphere (combine).
[South Ro] Give the Sphere to A Wayward Kiraikuei; in Innoruuk's Realm (RAID) kill Lanys for Pages and Soulstone.
[Steamfont Mountains] Give Yendar the Stack of Pages to learn dark-energy imbuing.
[Nedaria's Landing] Give Lirprin the Soulstone of Lanys for Fatestealer.
@@ rogue|2.0|Nightshade, Blade of Entropy
[Nedaria's Landing] Hail Lirprin with your Fatestealer to open the deserter task.
[Gulf of Gunthak] Find Lairyn Debeian in the second hut behind the lighthouse.
[Gulf of Gunthak] Protect Lairyn through five waves of shadowed men; kill Krill the Backbleeder for his Head.
[Gulf of Gunthak] Give Krill's Head to Lairyn; give the Bloodied Torn Parchment to Lirprin (Nedaria's Landing).
[Iceclad Ocean] (RAID) Hail Lookout Larithim in the pirate camp for an Air-Tight Strongbox.
[Iceclad Ocean] (RAID) Kill the Polar Kraken (+2850,+760) for a Lump of Raw Alloy.
[Iceclad Ocean] Combine the alloy in the strongbox and give the Strongbox Full of Alloy to Larithim for Velixite.
[Everfrost] (RAID) Enter Miragul's Menagerie with 10-36 people and clear to Durgin Skell.
[Miragul's Menagerie] (RAID) Complete Durgin's four tasks and kill Laskuth the Colossus.
[Miragul's Menagerie] Say "Lirprin sent me" to Durgin Skell to confirm his innocence.
[The Bloodfields] Kill a reclusive girplan three times, then Myrhee, to spawn Keetra the Lost.
[The Bloodfields] Tell Keetra the Lost that Lirprin sent you to confirm her innocence.
[Ruined City of Dranik] With only four people, tell Daignal the Revered that an assassin plans to kill him.
[Ruined City of Dranik] Kill Wren Simsy and her shadowed assassins; loot Wren's Fatestealer.
[Asylum of Anguish] (RAID) Loot a Globe of Discordant Energy from Anguish events.
[Nedaria's Landing] Show Smith Dandi the Velixite, Wren's Fatestealer and the Globe; she sends you to Lirprin.
[Nedaria's Landing] Give Lirprin your Fatestealer, the Globe, Wren's Fatestealer and the Velixite for Nightshade.
@@ bard|1.0|Singing Short Sword
[Dreadlands] Hail Baldric Slezaf in the pyramid at +775,+9665; he wants pages 24 top/bottom, page 25 and a Forpar lute.
[West Karana] Hail Konia Swiftfoot in the guard tower for a Torch of Misty.
[Misty Thicket] Relay the torch to Fajio Knejo, Andad Filla (South Ro) and Misty Tekcihta (Lake Rathetear) for Proof of Speed.
[West Karana] Give Proof of Speed to Konia Swiftfoot for Maestro's Symphony Page 24 Top.
[South Karana] Ask Baenar Swiftsong "what doll" for a Solusek Mining Company invoice.
[Solusek's Eye] Give the invoice to Marfen Binkdirple for a Mechanical Doll.
[Unrest] Give the doll to Serra in the underwater cave for a Note for Baenar.
[South Karana] Give the note to Baenar Swiftsong for his note to Maligar.
[West Karana] Give Maligar the note at +1200,-10900; kill Maligar's Enraged Doppleganger and loot his head.
[South Karana] Give the head to Baenar Swiftsong for Mahlin's Mystical Bongos.
[West Karana] Give the bongos to Konia Swiftfoot for Page 24 Bottom.
[Rathe Mountains] Kill Blackwing for Onyx Drake Gut; Nezekezena (Burning Woods) and Eldrig the Old (Skyfire) for the rest.
[South Karana] Give the three guts to Kelkim Menkia for Maestro's Symphony Page 25.
[Ocean of Tears] Kill Quag Maelstrom for the Alluring Horn.
[Butcherblock] Give the horn to Vedico Windwhisper at the docks for a Note to Forpar.
[Steamfont] Give the note to Forpar Fizfla in the windmill; say "what components" for his note to himself.
[Kedge Keep] Kill Phinigel Autropos for the Kedge Backbone.
[Plane of Fear] Kill an Amygdalan warrior for the Amygdalan Tendril; Karnor's Castle: Drolvarg Warlord for the Petrified Werewolf Skull.
[Steamfont] Give Forpar his note plus backbone, tendril and skull for the Mystical Lute Head.
[Skyfire] Kill Talendor for Red Dragon Scales; Gorenaire (Dreadlands) or Lady Vox for White Dragon Scales.
[Steamfont] Give Forpar metal bits plus red and white scales for the Mystical Lute Body.
[Old Sebilis] (RAID) Give the body to the Undead Bard to spawn Trakanon; kill him for Undead Dragongut Strings.
[Steamfont] (combine) Give Forpar the lute head, body and strings for the Mystical Lute.
[Dreadlands] Give Baldric both page 24 halves, page 25 and the Mystical Lute for the Singing Short Sword.
@@ bard|1.5|Prismatic Dragon Blade
Gate: own Singing Short Sword OR complete the 1.5 pre-quest chain.
[Wakening Land] Hail Lantaric`Dar at +415,+3950 and say "I know Baldric Slezaf".
[Dragon Necropolis] Kill mercenary excavators near the entrance until Excavator Quellin spawns.
[Dragon Necropolis] Kill Tarn Macklin mid-zone, by the building with the fallen door, for a Cracked Dragon Bone.
[Wakening Land] Give the bone to Lantaric`Dar; he returns it and asks for three more relics.
[Dragon Necropolis] Collect the Dragon Wing, Claw and Tail bones from ground spawns or dragon constructs.
[Dragon Necropolis] Clear Hsagra's Shade's room of Chetari and give the shade all four bones.
[Dragon Necropolis] Kill Vesthon Marijakin; at 20% kill Vesthon's Draconic Abomination for a Blackened Dragon Bone.
[Wakening Land] Give the Blackened Dragon Bone to Lantaric`Dar.
[Dragon Necropolis] (RAID) Return with a raid; kill the lich casters to activate Vesthon, then kill him.
[Dragon Necropolis] (RAID) Kill the Dracoliche of Hsagra and loot the Dark Orb.
[Wakening Land] Give the Dark Orb to Lantaric`Dar; he hands it back for you to keep for the 2.0.
[Temple of Solusek Ro] Hail Walthin Fireweaver, say "dragons" then "note" for a Faded Scrap of Parchment.
[Skyfire Mountains] Forage the Earth, Fire, Ice and Wind Dragon Crystals.
[North Karana] Kill a dire griffon for a Plains Dragon Crystal; dire kodiak (Jaggedpine), dire leech (Swamp of No Hope), dire panda (Stonebrunt).
[Nobles' Causeway] Kill dragorns for Dragorn Blood x8; buy 8 Velium Bars in Thurgadin to enchant; imbue 8 Raw Diamonds.
[Skyfire Mountains] (combine) Combine each crystal with Dragorn Blood, an Enchanted Velium Bar and an imbued diamond for 8 Dragon Prisms.
[Temple of Solusek Ro] Hail Walthin Fireweaver with all eight prisms for the Kithicor spawn flag.
[Kithicor Forest] Hail a cloaked figure; kill malignant shadows until a shadow thief spawns; loot the Crest of Rizlona and Note from Metala.
[Kithicor Forest] (combine) Combine the eight prisms in the Crest of Rizlona to make the Draconic Prism.
[South Karana] Give the Note from Metala to Vhalen Nostrolo for Vhalen's Necklace.
[Plane of Torment] Give the necklace to a bruised woman to spawn Metala Von Korach.
[Plane of Torment] (RAID) Kill Metala Von Korach for the Rusted Bile Etched Blade.
[Plane of Torment] (combine) Combine the Draconic Prism in the Rusted Bile Etched Blade for the Prismatic Dragon Blade.
@@ bard|2.0|Blade of Vesagran
[Nobles' Causeway] Hail Alkron Wyrmsong at +1870,+650,+320; requires the 1.5 Prismatic Dragon Blade and Dark Orb.
[Nobles' Causeway] Say "Who is Oshiruk" and follow his text; he asks for his old armor and a discordant globe.
[Nobles' Causeway] Kill trash mobs for the Black Chaos Gauntlets.
[Wall of Slaughter] Kill trash mobs near the wall for the Black Chaos Boots.
[Riftseekers' Sanctum] Kill trash mobs for the Black Chaos Breastplate.
[Muramite Proving Grounds] (RAID) Complete the six raid trials to flag access to the Citadel of Anguish.
[Citadel of Anguish] (RAID) Kill Warden Hanvar to spawn an Orb of Discordant Energy.
[Citadel of Anguish] (RAID) Alternatively kill Arch Magus Vangl or Overlord Mata Muram, or finish Jelvan's ring event.
[Citadel of Anguish] Loot the Globe of Discordant Energy.
[Nobles' Causeway] Give Alkron the three armor pieces and the globe; his rite spawns Oshiruk.
[Nobles' Causeway] Kill Oshiruk and loot the Dragorn Essence.
[Nobles' Causeway] Give Alkron the Dragorn Essence, Dark Orb and Prismatic Dragon Blade for the Blade of Vesagran.
@@ enchanter|1.0|Staff of the Serpent
[Erudin] Hail Stofo Olan on the second floor of the Vasty Deep Inn.
[Qeynos Catacombs] Get an Empty Ink Vial from Reania Jukle in the Bloodsabers guild hall.
[Lower Guk] Charm the ghoul scribe and give it the vial for Ink of the Dark.
[Lower Guk] Loot Shining Metallic Robes from the ghoul arch magus.
[Ak'Anon] Give the robes to Rilgor Plegnog for a Mechanical Pen.
[West Karana] Give a quill and a piece of parchment to Chrislin Baker; kill Thrackin Griften for White Paper.
[Erudin] Give Ink of the Dark, Mechanical Pen and White Paper to Stofo Olan for a Copy of Notes.
[Burning Woods] Give the Copy of Notes to Jeb Lumsed (a sarnak imitator) for Jeb's Seal.
[Firiona Vie] Give Jeb's Seal to Nadia Starfeast for an Enchanters Sack (say "i need a sack" if short).
[Chardok] Kill Prince Selrach Di`Zok for a Head of a Prince.
[Felwithe] Give the head to Joren Nobleheart for the Chalice of Kings.
[Cabilis] Kill Vessel Drozlin down the east-tower sewers for the Xolion Rod.
[Oggok] Pick up Large Muddy Sandals by Brokk Boxtripper; run the Bozlum Blossom errand for Snow Blossoms.
[Neriak] Kill Verina Tomb in the Third Gate cleric guild for Innoruuk's Word.
[The Overthere] (combine) Sack the Chalice, Xolion Rod, Snow Blossoms and Word; give to Modani Qu`Loni for the 1st Piece.
[South Ro] Kill Cazel for a Spoon; also grab The One Key (Overthere), Lost Scroll (Dalnir), Book of Charm (Plane of Sky).
[Ak'Anon] (combine) Sack Spoon, One Key, Lost Scroll and Book; give to Clockwork VIIX for the 2nd Piece.
[Kaesora] Charm the spectral librarian and give it the Dull Diamond for an Enchanted Diamond.
[Skyfire] Charm Felia Goldenwing (Sapphire); Wraith of Jaxion (City of Mist, Ruby); Impaler Tzilug (Overthere, Emerald).
[Firiona Vie] (combine) Sack the four enchanted gems; give to Nadia Starfeast for the 3rd Piece of Staff.
[Plane of Fear] Kill the Wraith of a Shissir for the Head of the Serpent; The Hole: Ghost of Kindle for Essence of a Ghost.
[Plane of Hate] Kill a forsaken revenant for Essence of a Vampire; Field of Bone: The Tangrin for Sands of the Mystics.
[The Hole] (combine) Sack the serpent head, ghost, vampire and sands; give to Polzin Mrid for the 4th Piece.
[Burning Woods] (combine) Sack the four staff pieces and give the Bundle of Staves to Jeb for the Staff of the Serpent.
@@ enchanter|1.5|Oculus of Persuasion
Gate: own Staff of the Serpent OR complete the 1.5 pre-quest chain.
[Burning Woods] Hail Jeb Lumsed at -1200,-4000, then say "prepared" for a Tattered Illegible Tome (10 slots).
[Charasis] Take a Cryptic Page at -135,+245,-165; Old Sebilis: page in the Ilis jail at -260,+355,-176.
[Cazic Thule] Take a Cryptic Page at +430,-390; Crystal Caverns: page in the queen's room at -590,-940,-536.
[Skyshrine] Take a Cryptic Page in the SW tower at +150,+385,+3; Velketor's Labyrinth: page at +260,-425,+21.
[Crypt of Nadox] Take a page near the broodmother at +785,+1745,-82; Najena: page near Rathyl at -160,-120,-19.
[Fungus Grove] Take a page at +1135,+1275; Ocean of Tears: page at +945,+7860,-232 between three sirens.
[Burning Woods] (combine) Combine the ten pages in the tome and give Jeb the Complete Illegible Tome.
[Plane of Knowledge] With ench_epic 2, say "Jeb Lumsed sent me" to Grand Librarian Maelin, give his Note to Lobaen, then take the Sealed Documents to Jeb.
[Burning Woods] Give Jeb the Sealed Documents; say "I would like a chest" for the Ornate Staff Chest.
[Natimbi] Kill an enticing potameid at -845,+1560 for the Sullied Gold Filigree.
[Halls of Honor] Give Anthone Chapin in Rydda Dar's basement BOTH the Sullied Gold Filigree and Assembling the Staff for the Purified Gold Filigree.
[Mistmoore] Take the Taste of Enticement from the table in the Dark Huntress' room.
[Tower of Frozen Shadow] Charm Advisor Svartmane on the 7th floor and give him the fruit for the 1st Piece of the Staff.
[Plane of Justice] Kill the yrendan scarab at about -1300,-850 for the 2nd Piece of the Staff.
[Vxed] Kill any named in the trial for the 3rd Piece of the Staff.
[Bloodfields] Kill War Caller Kaavi for the 4th Piece of the Staff.
[Sirens Grotto] Kill Faleniel of Darkwater for the Ornate Staff Topper.
[Abysmal Sea] (combine) Brew Abysmal Moonwater, Vial of Purified Mana, Essence of Sunlight and Glow Lichen into a Glowing Concoction.
[Abysmal Sea] (combine) Brew the Glowing Concoction with Glimmering Oil (Plane of Innovation clockwork), Dragon Egg Oil and Prismatic Dye.
[Plane of Mischief] (RAID) Kill the All-Seeing Eye in the hedge maze and loot the All-Seeing Eye.
[Burning Woods] (combine) Combine the filigree, four staff pieces, topper, oil and eye in the Ornate Staff Chest.
[Burning Woods] Give Jeb the Latched Ornate Chest for the Oculus of Persuasion.
@@ enchanter|2.0|Staff of Eternal Eloquence
[Burning Woods] Hail Jeb Lumsed at -1200,-4000; say "Purifying" then "What dwindling races"; requires the 1.5 Oculus.
[Wakening Land] Hail Alaurin, the wandering unicorn, and say "I seek a crystal" then "What deal".
[Riwwi] Kill a twisted stoneservant for The Heart of a Twisted Stoneservant.
[Wakening Land] Give the heart to Alaurin; kill the luminescent geonid he spawns and loot a Luminescent Crystal.
[Wakening Land] Give the Luminescent Crystal to Alaurin for a Purifying Crystal Fragment.
[Western Wastes] Hail Vohnkare at +775,-2470 and say "I seek a crystal".
[Tenebrous Mountains] Kill A Coterie Insatiate for Volatile Vampyre Blood; give it to Vohnkare for a second Fragment.
[Lesser Faydark] Hail a brownie noble and say "What token of faith" then "What items".
[Lesser Faydark] Give the noble Gnomish Candy (Ak'Anon), Koada'Dal Silk (Felwithe), Feir'Dal Champagne (Kelethin), Dwarven Steel (Kaladim).
[Kael] Kill Miriku the Chaotic behind Derakor for the Harnessing Stone; give it to the brownie noble for a third Fragment.
[Greater Faydark] Hail the wandering Feyana Lightwing; say "I seek a crystal" then "What small favor".
[Jaggedpine Forest] Hail Chef Brargus at -1100,+3510; give him Mountain Pooka Meat from Vxed.
[Jaggedpine Forest] Kill the triggered Firwyn for a Dryad Necklace; give it to Feyana for the fourth Fragment.
[Jaggedpine Forest] (combine) Combine the four fragments in a Jeweler's Kit into a Purifying Crystal.
[Jaggedpine Forest] (combine) Combine the Oculus of Persuasion with the Purifying Crystal (no-fail) for the hidden flag.
[Nedaria's Landing] Hail Priestess Rahku, the tattooed woman by the waterfall.
[Wall of Slaughter] (RAID) Kill Cipheron near the wall for a Tattered Incantation.
[Noble's Causeway] (RAID) Kill Withering Murkglider at -1370,+1016,+255 for Noxious Secretion.
[Nedaria's Landing] Give Rahku the secretion and incantation for a Channeling Crystal.
[Citadel of Anguish] (RAID) Kill Warden Hanvar, Vangl, Mata Muram or Jelvan's event for a Globe of Discordant Energy.
[Citadel of Anguish] (combine) Combine the globe with the Oculus of Persuasion in the Channeling Crystal for Staff of Eternal Eloquence.
@@ magician|1.0|Orb of Mastery
[Lake Rathetear] Hail Rykas at about +950,-650 for a Token of Mastery.
[Commonlands] Give the token to Jahsohn Ak`sot, who wanders near +60,+3640.
[Kithicor Forest] Kill a dread wolf at night for Magi`kot pg. 1; Unrest: tentacle terrors for pg. 2; Lower Guk: bloodthirsty ghouls for pg. 3.
[Commonlands] Give the three torn pages to Jahsohn Ak`sot for the Words of Magi`kot.
[Lesser Faydark] Kill a fairy guard for the Power of Earth; Solusek's Eye: blazing elementals for the Power of Fire.
[Kaesora] Kill mobs for the Power of Water; Mistmoore: a gypsy dancer in the ballroom for the Power of Wind.
[Butcherblock] Give Walnan the four Powers for the Power of the Elements.
[Najena] Kill magicians, goblin magicians and Rathyl for the four Torn Pages of Mastery.
[Najena] Give the four pages to Akksstaff for the Words of Mastery.
[Lake Rathetear] Give Rykas the Words of Magi`kot, Power of the Elements and Words of Mastery for the Power of the Orb.
[City of Mist] Kill Neh'Ashiir for the Torch of the Elements.
[Burning Woods] Kill Nezekezena, Phurzikon or Gylton for Burning Embers.
[Kedge Keep] Kill Undertow for the Blazing Wand.
[Skyfire Mountains] Give Jennus Lyklobar the torch, embers, wand and Power of the Orb for the Element of Fire.
[Plane of Hate] Kill Magi P`Tasa for the Staff of Elemental Mastery: Earth.
[Burning Woods] Kill Slixin Klex for the Dirt of Underfoot.
[Temple of Solusek Ro] Do Vira's turn-ins for the Shovel of Ponz and the Broom of Trilon.
[Firiona Vie] Give Tiblner Mil`nik the earth staff, Dirt of Underfoot, shovel and broom for the Element of Earth.
[Kedge Keep] Kill Phinigel Autropos for the Staff of Elemental Mastery: Water.
[The Overthere] Kill Captain Rottgrime for Tears of Erollisi; East Karana: Tarbul Earthstrider for Rain of Karana.
[Dagnor's Cauldron] Give Jinalis Andir the water staff, tears and rain for the Element of Water.
[Plane of Sky] Loot the Crown of Elemental Mastery on island 7; The Hole: Elemental Binder; South Karana: Quillmane's Pegasus Feather Cloak.
[Plane of Sky] Give Kihun Solstin the crown, binder and cloak for the Element of Wind.
[Plane of Sky] Give the Master of Elements the four Elements to receive the Orb of Mastery.
@@ magician|1.5|Staff of Elemental Essence
Gate: own Orb of Mastery OR complete Bantil's 1.5 pre-quest.
[Plane of Knowledge] Ask Bantil Io`Tuv about footsteps, his research, the Great Library and pieces for a Tattered Note.
[Akheva] /open Danvi's Corpse in the northeast corner for the Journal of Magus Tvish.
[Plane of Knowledge] Give the journal to Bantil Io`Tuv.
[Western Wastes] Say "Violet Roses" to the Lost Tomekeeper on the gnome boat for the Tome of Primal Fires.
[Plane of Knowledge] Give the tome to Bantil Io`Tuv.
[Charasis] Take the Book of Bindings and Incantations from the southeast table in the east wing (+70,-615).
[The Deep] Kill Grigor Rojha at the Ssraeshza zone line for the Codex of Ice and Ether.
[Plane of Knowledge] Give Bantil Io`Tuv the Book of Bindings, then the Codex of Ice and Ether (two separate hand-ins).
[Commonlands] Target Jahsohn Ak`sot and say "Bantil sent me"; do the same to Walnan in Butcherblock.
[Najena] Say "Bantil sent me" to Akksstaff to spawn Akksstaff's Minion; kill it and the Host of Akksstaff adds.
[Najena] Hail Akksstaff again and say "Tell me of his demise" for the Sentience of Elements.
[Plane of Knowledge] Give the Sentience of Elements to Bantil Io`Tuv.
[Plane of Tranquility] Ask Sarhya, Taq`aal, Miak and Jurmak about the elemental essences.
[Mons Letalis] Kill the Elemental Essence of Earth for its essence.
[Nobles' Causeway] Follow the windswept trail trigger at one of the four spots to the Elemental Essence of Air; kill it.
[Cobalt Scar] Give High Priest Margle four Ice Burrower Meats from Western Wastes to spawn Tiknonmanin; kill it for the Water essence.
[Plane of Tactics] Hail Gnaap Guinders for a Note from Gnaap; loot a Diaku Forged Maul; give both to Bor_Wharhammer for a Reinforced Flask.
[Plane of Tranquility] (combine) Brew the flask with Hydrolyzed Ether (Plane of Storms), Metallic Liquid (Plane of Valor), Heavy Water (Ferubi).
[Plane of Tactics] Give Gnaap the Corrosive Solution to spawn the Elemental Essence of Fire (no "ready" trigger); kill it.
[Plane of Knowledge] Give Bantil the four Elemental Essences for the Staff of Elemental Essence.
@@ magician|2.0|Focus of Primal Elements
[Dranik's Scar] Hail Iilivina at -570,-260 and hand her the Staff of Elemental Essence.
[Riftseekers' Sanctum] Kill Pyrilen and Gelidran mobs for two of each essence.
[Dranik's Scar] Return the essences to Iilivina for a Pouch of Powdered Riftseeker Essence and her note.
[Plane of Knowledge] Give the pouch and note to Bantil Io`Tuv for a Small Pouch of Riftseeker Essence.
[Twilight Sea] Give the pouch to Vornol Transon; he names Chaos, Order, Spirit and Body as the primal elements.
[Dranik's Scar] Hail Iilivina again for where to find the primal essences.
[Ferubi] Kill the Body Elemental in the southern feeding room for the Element of Body.
[Dreadlands] (RAID) Kill the Chaos Elemental at the southeast spires for the Element of Chaos.
[Crypt of Decay] Kill the Spirit Elemental in the northwest room of Carprin's area for the Element of Spirit.
[Halls of Honor] (RAID) Kill the Order Elemental at -2000,-1000 for the Element of Order.
[Dranik's Scar] Give Iilivina the four elements.
[Citadel of Anguish] (RAID) Loot a Globe of Discordant Energy from Hanvar, Vangl, Mata Muram or Jelvan.
[Plane of Knowledge] Give Bantil the globe and your Staff of Elemental Essence for the Focus of Primal Elements.
@@ wizard|1.0|Staff of the Four
[Temple of Solusek Ro] Hail Solomen between the two undead knights for a Note to Camin.
[Erudin] Give the note to Camin in the Vasty Deep Inn and hand him 1000pp.
[Halas] Buy Ro's Breath from Dargon by the shaman guild, about 1000pp.
[Erudin] Give Ro's Breath to Camin and take back the discharged potion.
[Halas] Give the discharged potion to Dargon; Arantir spawns and hands you Arantir's Ring when hailed.
[Felwithe] Give Arantir's Ring to Challice in the paladin guild for the changed ring.
[Halas] Give the changed ring to Arantir or Dargon and ask the new Arantir "what about the gnome" for the Note from Arantir.
[Butcherblock] Give the note to Kandin Firepot south of the docks and ask "what oil" for a Golem Sprocket.
[Plane of Fear] (RAID) Give the sprocket to a broken golem by the clocktower and kill the enraged golem for Green Oil.
[Butcherblock] Give the Green Oil to Kandin Firepot for the Staff of Gabstik and Note to Arantir.
[Kedge Keep] Kill Phinigel Autropos for the Blue Crystal Staff.
[Karnor's Castle] Kill Venril Sathir for the Gnarled Staff.
[Halas] Give the Note to Arantir to Dargon to respawn Arantir, then hail him.
[Halas] Give Arantir the blue staff, gnarled staff and Staff of Gabstik for a Magically Sealed Bag.
[Temple of Solusek Ro] Give the sealed bag to Solomen for the Staff of the Four.
@@ wizard|1.5|Staff of Prismatic Power
Gate: own Staff of the Four OR complete Talwyn's 1.5 pre-quest.
[Lavastorm] Hail Talwyn Flamecaller at +2182,-1042,+332 and agree to serve Solusek Ro.
[Wall of Slaughter] Kill the Girplan Guardian for the Fluxing Staff.
[Scarlet Desert] Kill the Elite Sun Revenant for the Fluxing Gem.
[Plane of Nightmare] Kill the Hobgoblin Horrorfiend in the back caves for the Fluxing Rune.
[Ruined City of Dranik] Take the Fluxing Chunk of Ore at +1360,-337 in the rat caves.
[Lavastorm] Give Talwyn the gem, staff, ore and rune for a Staff of Fluxing Power.
[Cavern of Exile] Clear the lava ring event to spawn the Pure Flame Elemental; loot the Wisp of Pure Flame.
[Siren's Grotto] Kill the Mistress of the Darkwater for the Shard of Pure Ice.
[Plane of Tranquility] Get a Silken Tapestry from Kalym Rasalan at -304,-1162.
[Plane of Tranquility] (combine) Tailoring 125: combine the tapestry with a Silk Cord and a Backpack Pattern for a Silken Tapestry Satchel.
[Dulak] Take a Prismatic Crystal ground spawn at -75,-877.
[Timorous Deep] Take a Prismatic Crystal at +5613,-4228; Twilight Sea: crystal at +4269,+1223.
[Veksar] Take a Prismatic Crystal ground spawn at +300,+350 or -245,537,-30.
[Plane of Innovation] Kill trash mobs until a Cohesion Gem drops.
[Lavastorm] (combine) Combine the Cohesion Gem, four crystals, fluxing staff, ice and flame in the satchel for Staff of Prismatic Power.
@@ wizard|2.0|Staff of Phenomenal Power
[Lavastorm] Hail Talwyn Flamecaller with the Staff of Prismatic Power (1.5).
[Dranik's Scar] Hail Grathnok Gilforgan at -460,164.
[Muramite Proving Grounds] (RAID) Kill Lightningcaller Vhalek for the Intricate Horn of Galien; give it to Grathnok.
[Citadel of Anguish] (RAID) Get the Anguish key from Taromani's quest before you can zone in.
[Citadel of Anguish] (RAID) Kill Warden Hanvar to spawn an Orb of Discordant Energy.
[Citadel of Anguish] (RAID) Or kill Arch Magus Vangl, Overlord Mata Muram, or finish Jelvan's ring event.
[Citadel of Anguish] Loot the Globe of Discordant Energy and take it to Talwyn Flamecaller.
[Lavastorm] Give Talwyn Flamecaller the Globe of Discordant Energy; he splits it into two Broken Orbs of Discordant Energy and explains the two spire tasks (say "What final tasks?").
[Dreadlands] (combine) Levitate up the northwest giant spire and combine a broken orb in a Spacial Distortion.
[Mons Letalis] (combine) Combine the other broken orb in the Spacial Distortion atop the northwest spire.
[Lavastorm] (combine) Remove augments, then give Talwyn both infused orbs and the Staff of Prismatic Power for Staff of Phenomenal Power.
@@ necromancer|1.0|Scythe of the Shadowed Soul
[Nektulos Forest] Hail Venenzi Oberzendi, who names Kazen Fecae as her master.
[Lake Rathetear] Hail Kazen Fecae and say "I wish to study the dark arts" to begin.
[Rathe Mountains] Kill Sir Edwin Motte at Drinn's Inn and loot the Head of Sir Edwin Motte.
[Lake Rathetear] Give the Head of Sir Edwin Motte to Kazen Fecae for the Symbol of the Apprentice.
[Nektulos Forest] Give the Symbol of the Apprentice to Venenzi Oberzendi for the Twisted Symbol.
[Najena] Kill Najena and loot the Flowing Black Robe, or buy one in the Bazaar.
[Nektulos Forest] Give the Flowing Black Robe to Venenzi Oberzendi for Rolling Stone Moss.
[Lake Rathetear] Give the Twisted Symbol and Rolling Stone Moss to Emkel Kabae for the Symbol of the Serpent.
[Swamp of No Hope] Give the Symbol of the Serpent to Ssessthrass for the Scaled Symbol of the Serpent.
[Chardok] Kill the Grand Herbalist Mak`ha near the bank and loot the Manisi Herb.
[Swamp of No Hope] Give the Manisi Herb and Scaled Symbol to Ssessthrass for a Refined Manisi Herb.
[Lake Rathetear] Give the Refined Manisi Herb to Emkel Kabae for the Symbol of Testing.
[Lake Rathetear] Give the Symbol of Testing to Kazen Fecae to spawn a bone golem (RAID).
[Lake Rathetear] Kill the bone golem, then a failed apprentice, then a tortured soul; loot Symbol of Insanity.
[Plane of Sky] Complete the Necromancer Test of Power for the Cloak of Spiroc Feathers.
[Plane of Hate] Kill Innoruuk or the named minions for the Eye of Innoruuk.
[Plane of Fear] Kill Dread, Fright or Terror for the Slime Blood of Cazic Thule (RAID).
[Timorous Deep] Give the Symbol of Insanity to Drendico Metalbones for the Journal of Drendico.
[Timorous Deep] Give Drendico the journal, Slime Blood, Eye and Cloak for a Prepared Reagents Box.
[Lake Rathetear] Give the Prepared Reagents Box to Kazen Fecae for the Tome of Instruction.
[Plane of Sky] Give 10 gold to a thunder spirit princess on the first isle so Gkzzallk is home.
[Plane of Sky] Give the Tome of Instruction to Gkzzallk on the third isle for Gkzzallk in a Box.
[Lake Rathetear] Give Gkzzallk in a Box to Kazen Fecae for the Scythe of the Shadowed Soul.
@@ necromancer|1.5|Soulwhisper
Gate: own Scythe of the Shadowed Soul OR complete the 1.5 pre-quest chain (Geboron, Plane of Knowledge).
[Lake Rathetear] Hail Kazen Fecae for the Note to Biddliss.
[Steamfont Mountains] Give the Note to Biddliss to Biddliss Sperandu for a Gleaming Ore Satchel.
[Torgiran Mines] Loot four Gleaming Zraxthil Ores from the miners.
[Steamfont Mountains] Combine the four ores in the satchel (combine); give the Sealed Ore Satchel to Biddliss.
[Lake Rathetear] Give Biddliss's Research Tools to Kazen Fecae for a Drawing of Rune.
[Plane of Knowledge] Give the Drawing of Rune to Ruandia, then her Instructions to Tebarin for a box.
[The Hole] Loot two Balls of Elemental Clay (also reported in Vegarlson).
[Plane of Knowledge] Combine both clays in the box (combine); give the Sealed Intricately Carved Box to Tebarin.
[The Hole] Kill an Old Gargoyle and loot the Ancient Tome of Lost Lore.
[Plane of Knowledge] Combine the tome and Strange Smelling Oil in the box (combine); give the Protected Tome.
[Plane of Knowledge] Give the Brightly Glowing Tome back to Tebarin for the Rune Covered Insert.
[Plane of Nightmare] Loot Gnarled Wood from a gnarled treant.
[Plane of Innovation] Loot an Elaborate Hinge from A Scrap Collector.
[Plane of Knowledge] Combine insert, wood and hinge in a forge (combine, smithing 100) for the Glowing Box.
[Plane of Knowledge] Give the Glowing Box of Protection to Tebarin for a Paladin Headhunting Satchel.
[South Karana] Kill Sir Telian Mottsworth for his head; Sir Gregon, Gerwin and Arlindo are in other Karanas.
[Plane of Knowledge] Combine the four heads in the satchel (combine); give the Full Satchel to Tebarin for an orb.
[Natimbi] Hail Whiahdi at +385, -935 while holding the Orb of Deathspeaking, then say "I want the staff".
[Barindu] Hail Taiandao at +350, -130 and ask what muramite killed Whiahdi to spawn Viarglug.
[Barindu] Kill Viarglug at -310, -35 and loot Whiahdi's Earthly Possessions.
[Natimbi] Give Whiahdi her possessions, then say "What power?" to be sent after Tarlang.
[Nobles' Causeway] Hail Tarlang to spawn his red-con form, then kill him for Tarlang's Head (RAID).
[Natimbi] Give Tarlang's Head to Whiahdi for Soulwhisper.
@@ necromancer|2.0|Deathwhisper
[Natimbi] With Soulwhisper (1.5), hail Whiahdi near the undead camp at +375, -925.
[Natimbi] Say "I wish to locate the paladin" to learn the phrase and the three staff pieces.
[Ruined City of Dranik] Find the Discord Fluctuation at +2380, +125 in the northeast room.
[Ruined City of Dranik] Say "Sanait Sanaiij Tsulum" to it to spawn three creatures.
[Ruined City of Dranik] Kill Arlagai the Defiler first (few hit points, gates) for Staff Piece Number Two.
[Ruined City of Dranik] Kill Gornogg the Awful second (many hit points, hits 2000) for Staff Piece Number Three.
[Ruined City of Dranik] Rargari the Destroyer is optional: no loot and no flag for 2.0.
[Ruined City of Dranik] The three do not see invisibility; a chest can spawn after the loot.
[Asylum of Anguish] Kill Warden Hanvar; the orb that may spawn holds a Globe of Discordant Energy (RAID).
[Natimbi] Give Whiahdi your Soulwhisper, both staff pieces and the Globe of Discordant Energy.
[Natimbi] Receive Deathwhisper, 10 AA and the Grand Occultist title.
@@ shaman|1.0|Spear of Fate
[Ocean of Tears] Kill Captain Surestout on cyclops island to spawn a lesser spirit.
[Ocean of Tears] Say "I wish to know more" to the lesser spirit for a Tiny Gem.
[West Freeport] Give the Tiny Gem to Bondl Felligan, say "You can buy booze" and follow him.
[West Freeport] In the Jade Tiger's Den basement name your deity, then ask "Who or what is the Heyokah".
[Erud's Crossing] Give the Opaque Gem to Ooglyn and follow her underwater to -1600, +4200.
[Erud's Crossing] Hail the spirits that spawn there; say "I will give them the arrow" to Abe for A Broken Arrow.
[Erud's Crossing] Keep waiting, hail the greater spirit and say "What next path" for A Small Gem.
[Rathe Mountains] Kill Tabien the Goodly at +6300, +1500 for Marr's Promise and Glaron the Wicked for Woe and Envy.
[West Karana] Give A Small Gem, then Marr's Promise, Woe and Envy, to a wandering spirit.
[West Karana] Ask the wandering spirit "Shield of Falsehood", then "the last path", for A Sparkling Gem.
[Mistmoore Castle] Kill Black Dire in the trench behind the castle and loot the Black Dire Pelt.
[Emerald Jungle] Give the Sparkling Gem to the Spirit Sentinel at +1250, +300, then give the Black Dire Pelt for Black Fur Boots.
[Emerald Jungle] Say "I will learn how it all began" to the Spirit Sentinel for the Ancient Journal.
[City of Mist] Loot the five trash drops (diary pages, scroll, letter, announcement) plus the Students Log.
[City of Mist] Combine all six in the Ancient Journal (combine); give the Completed Report to the Spirit Sentinel.
[City of Mist] Kill Lord Ghiosk after a black reaver dies past the moat; loot his Historic Article and two books.
[Emerald Jungle] Give the Historic Article, Crusades of the High Scale and Head Housekeepers log to the pond Sentinel.
[City of Mist] Grab the Icon of High Scale at 132, -369, -13 and give it to High Scale Kirn in The Hole.
[The Hole] Kill High Scale Kirn for an Engraved Ring, then give it to Neh`Ashiir in City of Mist.
[City of Mist] Kill Neh`Ashiir when he respawns and loot Neh`Ashiirs Diary (and the Key of Torsis if it drops).
[Emerald Jungle] Give Neh`Ashiirs Diary to the Spirit Sentinel for the faction hit.
[Plane of Fear] Kill any golem to spawn an ikar broodling, kill it and loot a Childs Tear.
[City of Mist] Give the Childs Tear to Lord Rak'Ashiir and kill him for the Iksar Scale.
[Emerald Jungle] Give the Iksar Scale to the Spirit Sentinel for the Spear of Fate.
@@ shaman|1.5|Crafted Talisman of Fates
Gate: own Spear of Fate OR complete the 1.5 pre-quest chain (Black Fur Boots to the Lake of Ill Omen Spirit Sentinel).
[West Freeport] Hail the Elder Spirit of Enlightenment in the Jade Tiger's Den, say "shaman", then "It is so".
[Lake Rathetear] Hail Kimm McShannel at -935, +2260; kill the Ancient Megalodon for Lustrous Seaweed.
[Lake Rathetear] Give the Lustrous Seaweed to Kimm McShannel for the Twine-wrapped Lustrous Seaweed.
[Fungus Grove] Hail Lupot Nukla at +642, +512 and take two Bleak Fungus from Shuddering Fungus.
[Twilight Sea] Give three Twinkling Shrubs to Tikl Huk at -1530, -1795 for Tied Twinkling Shrubs.
[Cobalt Scar] Hail Yoppa Greenthumb in the sunken ship, kill the sharks and loot Brittle Burned Bark.
[Shadeweaver's Thicket] Give Wunshi Kashra 1000 platinum for a Thatched Medicine Bag.
[The Warrens] Hail Wilslik Gissu at +605, +225 before any combine, then make both combines in the bag.
[The Warrens] Combine two Bleak Fungus with the seaweed (combine, alchemy 100) for Shadowed Pulp.
[The Warrens] Combine the bark with the Tied Twinkling Shrubs (combine, alchemy 100) for Brittle Twigs.
[The Warrens] Give the Shadowed Pulp and Brittle Twigs to Wilslik Gissu for a Distilled Potion of Endurance.
[West Freeport] Give the Distilled Potion of Endurance to the Elder Spirit of Enlightenment.
[Plane of Justice] Complete the Trial of Torture and kill Punisher Veshtaq for the Blessed Talisman of Patience.
[Plane of Sky] Give the Potion of Sustenance to the Eternal Spirit on Pegasus Island for the Talisman of Wisdom.
[West Freeport] Give both talismans to the Elder Spirit, then return to Wunshi in Shadeweaver's Thicket.
[Crypt of Nadox] Kill Spiritseeker Nadox at -395, -535 for the Ring of the Undead Spiritcharmer.
[Umbral Plains] Kill the Netherbian Swarmfiend at -1113, -1169 for the Amulet of the Spiritist.
[Shadeweaver's Thicket] Give both trinkets to Wunshi, then report back to the Elder Spirit.
[Lake Rathetear] Give Kimm McShannel the Gemmed Bangle of Enlightenment.
[Dranik's Scar] Collect three Perfect Marked Ukun Skin from Fang, Ukun Gutfeaster and Ukun Slavehunter.
[Crypt of Decay] Kill Corrupted Knight and Elite Corrupted Knight for Corruption Powder.
[The Grey] Kill a sun revenant in the northwest corner for four Revenant Teeth.
[Howling Stones] Kill a pulsating bile for two Corrosive Goo.
[Lake Rathetear] Combine all four in the Heyokah Medicine Bag (combine); give the agent to Kimm for a purse.
@@ shaman|2.0|Blessed Spiritstaff of the Heyokah
[West Freeport] With the Crafted Talisman of Fates (1.5), hail the Elder Spirit and say "Prepared to carry on".
[Fungus Grove] Hail Lupot Nukla about the necklace taken by force.
[Kod'Taz] Hail Undari Perunea; kill Ikaav Spiritstealer for the Necklace of Perseverance.
[Fungus Grove] Give the Necklace of Perseverance to Lupot Nukla.
[Plane of Storms] At +2055, -1300 spawn the Darkened Chanting Woodspirit and loot Piece of Moaning Timber.
[Fungus Grove] Give the timber to Lupot Nukla for an Impervious Medicine Bag.
[West Freeport] Give the Impervious Medicine Bag to the Elder Spirit for a Pouch of Spirit Dust.
[Nobles' Causeway] Hail Kupiop Iku at +1808, -469 and say "I am ready" to spawn the Murkglider School Leader.
[Nobles' Causeway] Kill the Murkglider School Leader and loot a Slight Trace of a Spirit.
[Ruined City of Dranik] Kill the Bloated Girplan and loot the Reviving Potion of Might.
[Muramite Proving Grounds] Hail the Stilled Lightning Warrior to spawn its Spiritseeker; loot Glowing Trace of Might.
[Dragon Necropolis] Kill phase spiders for two Spirit-Touched Phased Spider Thoraxes.
[Dragon Necropolis] Combine both thoraxes, the potion and both traces in the Pouch (combine) for a charm.
[West Freeport] Give the Glowing Spirit Charm of Might to the Elder Spirit of Enlightenment.
[Wall of Slaughter] Kill the mob behind Hudar Tritton at -890, +150, then hail him about the caller.
[Wall of Slaughter] Kill the Discordling Spiritcaller on the northwest wall and loot Spiritcaller Beads.
[West Freeport] Give the Spiritcaller Beads to the Elder Spirit of Enlightenment.
[Citadel of Anguish] Loot a Globe of Discordant Energy from Hanvar, Jelvan, Vangl or Mata Muram (RAID).
[West Freeport] Give the Globe to the Elder Spirit and say "I am prepared for the ceremony".
[West Freeport] Follow the spirit out; say "I am a faithful heyokah" and give it your Crafted Talisman of Fates.
[West Freeport] Receive the Blessed Spiritstaff of the Heyokah and 10 AA.
@@ beastlord|1.0|Claw of the Savage Spirit
[Shar Vahl] Hail Historian Sharar for a Collection of Spirit Lore, then take it to Elder Animist Dumul.
[Shar Vahl] Give the Collection of Spirit Lore to Elder Animist Dumul and ask about the Khati Sha's trouble.
[Grimling Forest] Complete a scout quest such as Derrin's Raid for a Copper Medal of War.
[Shar Vahl] Give the Copper Medal of War to Dumul for the Official Seal and a Carved Wooden Chest.
[Emerald Jungle] Show the Seal to Scout Vyrak; kill The Spirit of Rage for the Totem of the Gorilla.
[Permafrost] Show the Seal to Scout Janomin; kill The Icebound Spirit for the Totem of the Ice Bear.
[Feerrott] Show the Seal to Scout Ahlikal; kill The Spirit of Decay for the Totem of the Spider.
[Lesser Faydark] Show the Seal to Scout Rahjiq; kill The Spirit of Malevolence for the Totem of the Wolf.
[Swamp of No Hope] Show the Seal to Scout Eyru; kill The Spirit of Sorrow for the Totem of the Alligator.
[Stonebrunt Mountains] Show the Seal to Scout Malom; kill The Spirit of Torment for the Totem of the Watcher.
[Shar Vahl] Combine the six wrapped totems in the chest (combine); give the sealed box to Dumul.
[Timorous Deep] Give the Seal of Elder Dumul to Scout Sihmoj on the statue island.
[Timorous Deep] Kill the six Draz Nurakks Images and combine their six Shards of Broken Glass (combine).
[Timorous Deep] Give the Sack of Broken Glass to Scout Sihmoj, then take it back to Elder Animist Dumul.
[Shar Vahl] Give the sack to Dumul for a Note for Historian Qua, then give the note to Arms Historian Qua.
[Shar Vahl] Take Qua's Receipt to Weapons Master Rahoul for Rahoul's Collection Box.
[The Deep] Loot a Chunk of Dense Fungal Padding from an ancient shrieker.
[The Grey] Trigger the stone traps for a Perfect Acrylia Ore from a stonegrabber or stone beast.
[Maiden's Eye] Kill Xi Xaui and Xi Vius for two Gems of the Void.
[Shar Vahl] Combine the four items in the box (combine); give the Sealed Collection Box to Rahoul for two claws.
[Shar Vahl] Give both Jagged Claw of Rending to Elder Animist Dumul for the Khati Sha Seal of War.
[Fungus Grove] Give the seal to Scout Halmia to spawn Draz Nurakk, kill him and loot his head.
[Fungus Grove] Combine the head, both claws and the seal in the box (combine) for a sealed chest.
[Shar Vahl] Give the Sealed Gilded Wooden Chest to Elder Animist Dumul for the Claw of the Savage Spirit.
@@ beastlord|1.5|Savage Lord's Totem
Gate: own BOTH Claws of the Savage Spirit (primary and secondary) OR complete the 1.5 pre-quest chain (Decorated Statuette of the Feral).
[Shar Vahl] Hail Elder Animist Muada on the palace roof; he wants a Helm of the Feral.
[Plane of Disease] Ground spawn Roaring Grass at +65, +1777; the Petrified Fangshrub is in Riwwi at -349, -29.
[Siren's Grotto] Kill an Ailing Walrus for a Wildspirit Tear.
[Gulf of Gunthak] Give Savage Lord Hunter at -2644, +918 three Blue Diamonds for a Taut Leather Swatch.
[Shar Vahl] Give Muada the four items; tailor the helm (combine), equip it and say "I am done" for a letter.
[Ocean of Tears] Marrey McGrannel at +665, +1995 and Irionu Bastun in The Overthere sign the letter.
[Jaggedpine Forest] Rashara Wrualla at +324, -1592 and Ikpug Giblod in Cazic Thule sign the letter.
[Western Wastes] Sneak or invis to Diddugu at +4246, -93 (KOS) for the last signature.
[Shar Vahl] Give the signed letter to Muada; he sends you for two corrupted essences.
[The Maiden's Eye] Kill the Frantic Ravenous Beast for a Darkened Spirit Essence.
[Plane of Nightmare] Kill Ravenous Nightstalkers for a Disturbed Beast Essence.
[Shar Vahl] Give both essences to Muada for the flag, then say "greater calling" for a Note to Irionu.
[The Overthere] Give the Note to Irionu Bastun; she sends you after a feral drogmor.
[Gulf of Gunthak] Kill the Delirious Drogmor for the Swirling Feral Essence and take it back to Irionu.
[Ocean of Tears] Give Marrey McGrannel three ales for the Feral Lord's Brooch.
[Rathe Mountains] Answer Ankhefenmut's three riddles at +3410, -3340.
[Rathe Mountains] Kill the Rambling Sphinx Spiritservant; give the Tarnished Ankh Piece to Zazamoukh.
[Rathe Mountains] Hail Ankhefenmut, kill the Raving Sphinx, give the Sullied Ankh Piece, take the Gift to Muada.
[Jaggedpine Forest] Hail Rashara Wrualla for the Request of the Elders.
[Dranik's Scar] Give Yerika at -590, +50 the request; kill Girplan Spiritleech for Rashara's Warder Essence.
[Jaggedpine Forest] Give Rashara the essence and Elders Response; Muada then hands you a cloak.
[Ruined City of Dranik] Give Erana the cloak, kill the Discordling Dark Animist, then hand her its totem (RAID).
[Shar Vahl] Give Muada the Wrapped Discordant Totem for the Savage Lord's Totem.
@@ beastlord|2.0|Spiritcaller Totem of the Feral
[Shar Vahl] With Savage Lord's Totem (1.5), hail Muada and say "I wish to continue to walk among the elders".
[Shar Vahl] Say "I am prepared" to Muada for a Peculiar Unshapen Piece of Wood.
[Eryslai, Kingdom of Wind] Kill the Spiritfrenzied Phoenix on Phoenix Isle for Fierce Spirit Clay.
[Jaggedpine Forest] Hail Rashara Wrualla at +400, -1600; kill the Dismal Darkpaw Mystic for Scalding Blood.
[Grimling Forest] Hail Scout Husman at -860, -1165 to end the threat in the forest.
[Grimling Forest] Kill a Grimling Colonel and the Grimling General for two Eerie Medallions.
[Shar Vahl] Say "Make the totem" to Muada for Combined Essence and the Elders Totem Mold.
[Grimling Forest] Combine two medallions, Scalding Blood and Fierce Spirit Clay in a New Tannan Kiln (combine).
[Grimling Forest] Combine the Gilded Resonating Clay, wood and Combined Essence in a spit or oven (combine).
[Grimling Forest] Combine the Malleable Glowing Totem with the mold in a forge (combine) for a Spiritbound Totem.
[Shar Vahl] Say "I have finished with this important duty" to Muada.
[Nobles' Causeway] Hail Jillaa Oogblat at +800, +950 with the totem to spawn Bazu Terror (RAID).
[Nobles' Causeway] Kill Bazu Terror for Feral Dust, then the tiny Discordling Dark Animist for its wand.
[Nobles' Causeway] Give the Discordant Animist Wand to Jillaa Oogblat.
[Shar Vahl] Give the Feral Dust to Muada; a messenger brings word of the lost scout.
[Nobles' Causeway] Give Jillaa Oogblat the Blended Elixir of Fortitude.
[The Bloodfields] Hail the Tormented Scout at -339, +119 to spawn the Discordling Dark Animist (RAID).
[The Bloodfields] Kill the animist and its ferans, loot the Gemmed Dark Animist Wand for the scout.
[Shar Vahl] Take the Wrapped Gemmed Wand to Elder Animist Muada.
[Citadel of Anguish] Loot a Globe of Discordant Energy from Hanvar, Jelvan, Vangl or Mata Muram (RAID).
[Shar Vahl] Give Muada the Globe and your Spiritbound Totem for a Sealed Letter from Muada.
[Hollowshade Moor] Give Alladnu Araihse at -620, +1415 the letter and your Savage Lord's Totem.
[Hollowshade Moor] Follow Alladnu and hear the five eternal animists, then say "I am ready".
[Hollowshade Moor] Receive the Spiritcaller Totem of the Feral and 10 AA.
@@ berserker|1.0|Kerasian Axe of Ire
[Lake of Ill Omen] Hail Keras McArik at -110, -3400, +235 and say "I wish to take this great stride".
[Lake of Ill Omen] Give the Throwing Axe of the Spirit to Lingering Axefall at +65, +2490, +210.
[Lake of Ill Omen] Kill the Impervious Bloodbeast with the three bore axes and loot the Bloodbeast Tooth.
[Lake of Ill Omen] Give the tooth and Medal of Blood to Keras for bandages and the Medal of Mirages.
[Field of Bone] Give the Sealed Note for Mardic to Mardic Crimsonsteel at +2115, +3625, -145.
[Field of Bone] Kill the Berserker's Image alone and loot the Axe of Lost Souls.
[Field of Bone] Hail Mardic for the Image Essence.
[Lake of Ill Omen] Give the Image Essence and Medal of Mirages to Keras for the Medal of Strategy.
[Dagnor's Cauldron] Give the Note for Treanik to Treanik Ireblade at -1585, +210, +180.
[Dagnor's Cauldron] Kill Praklion of the Cauldron at -525, -1400 and loot Treaniks Tarnished Axe.
[Dagnor's Cauldron] Give the axe to Treanik for a Bone Trinket and hand it to Keras.
[Plane of Fear] Kill A Scareling until an Enraged Imp spawns, then kill it to spawn the Ireblind Imp.
[Plane of Fear] Kill the Ireblind Imp and loot the Burning Essence of Rage.
[Lake of Ill Omen] Give the essence and Medal of Fervid Rage to Keras for the Medal of Hunting.
[Emerald Jungle] Kill the Disease-Ridden Gorilla at -1525, -90 and loot a Decaying Liver.
[Stonebrunt Mountains] Kill the Gnashing Kobold at +1885, +2340 and loot a Gnashing Kobold Paw.
[Toxxulia Forest] Kill the Reeking Skunk and loot a Scent Gland.
[Lake of Ill Omen] Combine the liver, paw, gland and a Philter of Major Translocation in the bag (combine).
[Lake of Ill Omen] Give the Bag of Image Essence Dust and Medal of Hunting to Keras for Medal of Mastery.
[Warsliks Woods] Give the Lurking Hopeful at +175, +630 the Medal of Mastery, then 1000 platinum, to spawn the Raving Goblinmaster.
[Warsliks Woods] Say "I am a berserker and I am ready" and clear three goblin waves within a minute each.
[Warsliks Woods] Kill the ferocious goblins, then say "ready" to the Raving Goblinmaster and kill him for his tome.
[Lake of Ill Omen] Give Maniac's Garbled Tome and Medal of Mastery to Keras for the Kerasian Axe of Ire.
@@ berserker|1.5|Raging Taelosian Alloy Axe
Gate: own Kerasian Axe of Ire (1.0); the 1.5 pre-quest chain is not fully implemented on this server.
[Lake of Ill Omen] Hail Keras McArik, then hail your hometown berserker guildmaster for a Raging Soul Shard.
[Lake of Ill Omen] Return to Keras and ask what materials he needs for a new axe.
[Kod'Taz] Loot four Shimmering Aligned Ore; hynid and cragbeast blood drop in Taelosian zones (four each).
[Kod'Taz] Ground spawn four Taelosian Fern Samples in Kod'Taz and Yxtta on an hour respawn.
[Abysmal Sea] Give Taelosian Mountain Tea Leaves to Galidnus Corkpopper for tea, then brew four extracts.
[Plane of Valor] Collect four Sacred Water.
[Lake of Ill Omen] Give Keras four each ore, hynid blood, cragbeast blood, fern and tea extract for tempered ore.
[Plane of Knowledge] Give the four Taelosian Tempered Ore to Baeldarr Hawkeye at -420, +510.
[Dranik's Scar] Ground spawn four Darkwood Sapling Branches at +1005, -20 and the other two spots.
[Plane of Knowledge] Give the four branches to Baeldarr Hawkeye for four Trial Taelosian Alloy Blood Axes.
[Old Sebilis] Kill the four juggernauts near -1555, -166 to spawn An Ancient Sebilite Protector (RAID).
[Old Sebilis] Wield each trial axe until it breaks, then kill the two Sebilite Guardians before the Protector.
[Lake of Ill Omen] Give the four tested axes to Keras for the Taelosian Alloy Blood Axe.
[Abysmal Sea] Give the axe and Raging Soul Shard to Teekan Opousbabolaoi at -200, -195 for the epic.
@@ berserker|2.0|Vengeful Taelosian Blood Axe
[Lake of Ill Omen] With the Raging Taelosian Alloy Axe (1.5), hail Keras McArik and ask what troubles him.
[The Hole] Find Julei Direaxe at +496, -224, -217 in the castle; hail her and escort her to the entrance.
[The Hole] Hail Julei at the entryway for Julei's Twilight Pendant.
[Lake of Ill Omen] Give the pendant to Keras and ask him to enhance your axe.
[Steamfont Mountains] Hail Greeble Blacktoe at -1100, -1400 about powering the axe.
[Muramite Proving Grounds] Loot a Lightning Core from any lightning warrior.
[The Bloodfields] Hail Tarvash Scriller at -514, +1136, -680; pay 50 gold and then 50 platinum for advice.
[Nobles' Causeway] Kill the Bazu Smasher at +1788, +1754, +330 for a Faceted Moonstone (RAID).
[Grieg's End] Kill the Ancient Necromantic Shade at -627, +1785, -69 for a Shadowed Bronze Lump.
[Ruined City of Dranik] Hail Grithyank Avlonnon at +832, +1101, +145 about enhancing the axe.
[Asylum of Anguish] Loot a Globe of Discordant Energy (RAID).
[Lake of Ill Omen] Give Keras the Lightning Core, Faceted Moonstone, Shadowed Bronze Lump and your axe.
[Lake of Ill Omen] Receive the Unhoned Vengeful Taelosian Blood Axe.
[Ruined City of Dranik] Give Grithyank the unhoned axe and the Globe of Discordant Energy.
[Ruined City of Dranik] Receive the Vengeful Taelosian Blood Axe, 10 AA and the Rageheart title.
END_EPIC_DATA

{
    my ($key, $tier);
    for my $line (split /\r?\n/, $EPIC_DATA) {
        if ($line =~ /^@@\s+(\w+)\|([0-9.]+)\|(.*)$/) {
            ($key, $tier) = ($1, $2);
            $GUIDE{$key}{hdr}{$tier} = $3;
            $GUIDE{$key}{steps}{$tier} = [];
        }
        elsif (defined $key && $line =~ /\S/) {
            push @{ $GUIDE{$key}{steps}{$tier} }, $line;
        }
    }
}

sub class_keys {
    return sort { $CLASS{$a}[0] cmp $CLASS{$b}[0] } keys %CLASS;
}

sub tier_links {
    my ($tier) = @_;
    my @links;
    foreach my $key (class_keys()) {
        push @links, quest::saylink("$key $tier", 1, $CLASS{$key}[0]);
    }
    return join('  ', @links);
}

sub show_menu {
    plugin::NPCTell(
        'I am the Epic Creature, keeper of the long roads. Every epic ever written is shelved ' .
        'in my head - the 1.0, the 1.5, the 2.0, and the technical 3.0. Name a tier: [epic 1.0], [epic 1.5], [epic 2.0], [epic 3.0]. ' .
        'Or ask [how epics work], [epic updates], or [my epic] and I will open your own class page.'
    );
}

sub show_tier_classes {
    my ($tier) = @_;
    my $label = $tier eq '1.0' ? 'Epic 1.0 - the Kunark relics'
              : $tier eq '1.5' ? 'Epic 1.5 - the Omens reforging'
              :                  'Epic 2.0 - the final shape';
    plugin::NPCTell("$label. Name your class: " . tier_links($tier));
}

sub show_how {
    quest::popup('How the epics work',
        '<c "#FFD700">The epic ladder</c><br>' .
        'Every class has a <c "#FFA500">1.0</c> (Ruins of Kunark, level 46+), a <c "#FFA500">1.5</c> ' .
        '(Omens of War, level 65) and a <c "#FFA500">2.0</c> (Omens of War, level 70).<br><br>' .
        '<c "#87CEEB">EQS multiclass rule:</c> every class can complete and turn in every epic; the old ' .
        'class checks are gone. Your active classes only matter for choosing an <c "#FFD700">epic 3.0</c> trial.<br><br>' .
        '<c "#87CEEB">The chain:</c> 1.0 &gt; 1.5 &gt; 2.0. The 1.5 needs your 1.0 in hand OR the ' .
        'class 1.5 pre-quest done - a shorter bypass chain. The 2.0 needs the 1.5, and the 1.5 is ' .
        'consumed when the 2.0 is finished.<br><br>' .
        '<c "#87CEEB">Rewards:</c> a class title at each tier, 5 AAs for the 1.5 and 10 AAs for the ' .
        '2.0. A separate 2.5 quest later augments the finished 2.0.<br><br>' .
        '<c "#87CEEB">Beyond 2.0:</c> <c "#FFD700">epic 3.0</c> is An Epic Request, the ornament quest ' .
        'from Lady Carolline in Northern Felwithe. It is not another weapon - ask me about epic 3.0 ' .
        'for the full page, or [epic updates] for recent changes.<br><br>' .
        '<c "#FF0000">Read the steps in order.</c> Each line is a hand-in or a kill; your class page ' .
        'names the zone, the NPC and the item. The old chronicles do not know every local change - ' .
        'if an NPC refuses a hand-in, read what that NPC says and trust it over me.');
}

sub show_request {
    quest::popup('An Epic Request - the technical Epic 3.0',
        '<c "#FFD700">An Epic Request - the technical Epic 3.0</c><br>' .
        'It is the ornament quest, not another weapon. Start with <c "#FFA500">Lady Carolline of Thex</c> in ' .
        'Northern Felwithe (next to Tynkale; x -324, y -8, z 11.75).<br><br>' .
        '<c "#87CEEB">The run:</c> take her task and visit its 15 marked spots, then complete the class trial ' .
        'in the 16th zone and report back to Carolline. She offers only trials for classes in your active ' .
        'multiclass set. The trial class does not have to match the epic you carry.<br><br>' .
        '<c "#87CEEB">Rewards:</c> while you hold a 1.5 or 2.0 epic, one completed run records the high ' .
        'category and lets you claim the 1.5 and 2.0 ornaments for every epic you hold. Holding a 1.0 epic ' .
        'unlocks the 1.0 ornaments; the low category is recorded on another run. Each ornament is no-drop ' .
        'and can be claimed once per character.<br><br>' .
        '<c "#87CEEB">Also:</c> every class can complete and turn in every epic. The 49 Epic Request ' .
        'ornaments were removed from the market. Ask me for epic updates.');
}

sub show_updates {
    quest::popup('Epic updates',
        '<c "#FFD700">Epic updates</c><br>' .
        '<c "#87CEEB">An Epic Request is live:</c> the technical Epic 3.0. Start with Lady Carolline in ' .
        'Northern Felwithe. Ask me about epic 3.0 for the full page.<br><br>' .
        '<c "#87CEEB">Class locks removed:</c> any class can complete, loot, and turn in any 1.0, 1.5, ' .
        'or 2.0 epic step. The only class rule left is choosing an active-class trial for An Epic Request.<br><br>' .
        '<c "#87CEEB">Ornaments:</c> all 49 reward ornaments are all-class and no-drop, and each can be claimed ' .
        'once per character. They are no longer in the marketplace relic rotation. Kerasian Axe of Ire ' .
        'Ornamentation now clicks Strike of Savagery; Ragebringer Ornamentation now clicks Deceiver\'s Blight.');
}

sub show_hub {
    my ($key) = @_;
    my $name = $CLASS{$key}[0];
    my $g = $GUIDE{$key};
    my @bits;
    foreach my $tier ('1.0', '1.5', '2.0') {
        my $item = $g->{hdr}{$tier} || 'unknown';
        push @bits, quest::saylink("$key $tier", 1, "$tier - $item");
    }
    plugin::NPCTell("$name. Choose a page: " . join('  ', @bits) . '.');
}

sub show_page {
    my ($key, $tier) = @_;
    my $g = $GUIDE{$key};
    unless ($g && $g->{steps}{$tier}) {
        plugin::NPCTell('That page is blank. Ask me again after the next moon.');
        return;
    }
    my $name = $CLASS{$key}[0];
    my $item = $g->{hdr}{$tier};

    my @steps = @{ $g->{steps}{$tier} };
    my $gate  = '';
    if ($tier ne '1.0') {
        if (@steps && $steps[0] =~ /^\[Gate\]\s*(.+)$/) {
            $gate = $1;
            shift @steps;
        }
        elsif (@steps && $steps[0] =~ /^(?:\[Any zone\]\s*)?Gate:\s*(.+)$/) {
            $gate = $1;
            shift @steps;
        }
        elsif ($tier eq '1.5') {
            $gate = 'Own the ' . ($g->{hdr}{'1.0'} || 'Epic 1.0') . " or complete the $name 1.5 pre-quest.";
        }
        else {
            $gate = 'Own the ' . ($g->{hdr}{'1.5'} || 'Epic 1.5') . ' (Epic 1.5).';
        }
    }

    my $head = '<c "#FFD700">' . $name . ' - Epic ' . $tier . ': ' . $item . '</c><br>' .
               ($gate ? '<c "#FF8C00">Gate: ' . $gate . '</c><br>' : '') . '<br>';

    my @chunks;
    my $cur = '';
    my $n   = 0;
    foreach my $line (@steps) {
        $n++;
        my $bit = $n . '. ' . $line . '<br>';
        if (length($cur) + length($bit) > 3400) {
            push @chunks, $cur;
            $cur = '';
        }
        $cur .= $bit;
    }
    push @chunks, $cur if length $cur;

    my $total = scalar @chunks;
    for my $i (0 .. $#chunks) {
        my $title = $total > 1 ? "$name - Epic $tier (" . ($i + 1) . "/$total)" : "$name - Epic $tier";
        my $body  = ($i == 0 ? $head : '<c "#FFD700">' . $name . ' - Epic ' . $tier . ' (continued)</c><br><br>')
                  . $chunks[$i]
                  . '<br><c "#808080">Hand-ins are exact. If a turn-in is refused, reread the NPC.</c>';
        quest::popup($title, $body);
    }
}

sub EVENT_SAY {
    my $t = lc($text // '');
    $t =~ s/^\s+//;
    $t =~ s/\s+$//;
    $t =~ s/[.!?]+$//;

    if ($t =~ /^(hail|hi|hello|greetings)\b/) {
        show_menu();
        return;
    }
    if ($t =~ /^(?:epic\s+)?3\.0$/ || $t =~ /^(?:the\s+)?epic\s+request$/ || $t eq 'request') {
        show_request();
        return;
    }
    if ($t =~ /^(?:epic\s+)?(?:updates?|news|changes)$/) {
        show_updates();
        return;
    }
    if ($t =~ /^(1\.0|1\.5|2\.0)$/ || $t =~ /^epic\s+(1\.0|1\.5|2\.0)$/) {
        show_tier_classes($1);
        return;
    }
    if ($t =~ /^(how|about)\s+epics?/ || $t =~ /^epics?\s+work/) {
        show_how();
        return;
    }
    if ($t eq 'my epic' || $t eq 'my epics') {
        my $class_id = $client->GetClass();
        foreach my $key (keys %CLASS) {
            if ($CLASS{$key}[1] == $class_id) {
                show_hub($key);
                return;
            }
        }
        show_menu();
        return;
    }
    if ($t =~ /^([a-z]+)\s+(1\.0|1\.5|2\.0)$/ && $CLASS{$1}) {
        show_page($1, $2);
        return;
    }
    if ($t =~ /^([a-z]+)$/ && $CLASS{$1}) {
        show_hub($1);
        return;
    }
    show_menu();
}

sub EVENT_ITEM {
    plugin::return_items(\%itemcount);
}
