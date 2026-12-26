# NMS_market.pl -- the EQTT marketplace, drawn with the script-window engine.
#
# The stock RoF2 Marketplace window is fed by a protocol we could not recover
# (the live server's module ships its catalog over an encrypted websocket), so
# this is our own window: same idea, our data, and purchases that actually work.
#
# Categories: All Items, Housing (not stocked yet), Legends of Norrath booster
# packs at 5 Triunes, and the Heroic Armory -- a rotation that restocks every
# 6 hours with one heroic armor piece per slot, shared by everyone on the shard
# (the seed is the rotation number, so the stock is identical for all players).

package plugin;

use strict;
use warnings;

my $MKT_TRIUNE     = 46779;    # Triune of Fate
my $MKT_PRICE      = 5;        # booster pack price
my $MKT_W          = 620;
my $MKT_H          = 400;
my $MKT_ROW_H      = 34;
my $MKT_ROWS       = 7;
my $MKT_WARDROBE_SECS = 6 * 3600;
my $MKT_ORNA_PRICE   = 4;   # Triunes per ornament piece (featured costs double)
my $MKT_RELIC_SECS   = 7 * 24 * 3600;   # relics rotate weekly
my $MKT_RELIC_OFFSET = 3 * 24 * 3600;   # epoch is Thursday; shift so the week rolls Monday 00:00 UTC

my @MKT_PACKS = (
	[ 9016011, "Oathbound" ],
	[ 9016021, "Forsworn" ],
	[ 9016031, "Inquisitor" ],
	[ 9016041, "Oathbreaker" ],
	[ 9016051, "Ethernauts" ],
	[ 9016061, "Against the Void" ],
	[ 9016071, "Storm Break" ],
	[ 9016081, "Travelers" ],
	[ 9016091, "Vengeful Gods" ],
	[ 9016101, "Doom of the Ancient Ones" ],
	[ 9016111, "Dragonbrood: The Anarchs" ],
	[ 9016121, "Legacies" ],
	[ 9016131, "Priestess of the Anarchs" ],
	[ 9016141, "Fall of the Estarim" ],
	[ 9016151, "Debt of the Ratonga" ],
);

# Wardrobe rotation pool: one list per armor slot, item id + name. Cosmetic
# ornaments (itemtype 54 glamours) that fit that slot's ornament augmentation.
my @MKT_WARDROBE = (
	[ 'Head', [
		[ 912563, 'Glamour - \'Thorn Mail Cap\'' ],
		[ 918809, 'Glamour - \'Silverfanged Coif\'' ],
		[ 913909, 'Glamour - \'Tigeraptor Skullcap\'' ],
		[ 917007, 'Glamour - \'Spore Coif\'' ],
		[ 916606, 'Glamour - \'Everliving Bramble Cap\'' ],
		[ 919075, 'Glamour - \'Dread Silk Cap\'' ],
		[ 700030, 'Glamour - \'Heroic Argent Leather Hood\'' ],
		[ 701150, 'Glamour - \'Heroic Gules Mail Coif\'' ],
		[ 913643, 'Glamour - \'Fine Heraldic Helm\'' ],
		[ 912606, 'Glamour - \'Coalition Trader Cap\'' ],
		[ 927923, 'Glamour - \'Palladium Terraguard Helm\'' ],
		[ 932344, 'Glamour - \'Tideworn Cowl of the Tender\'' ],
		[ 916728, 'Glamour - \'Forboding Helm\'' ],
		[ 1067983, 'Old Hero\'s Forge Plate Helm Ornament (Enchanted)' ],
		[ 921837, 'Glamour - \'Linked Helm of the Avaricious\'' ],
		[ 85436, 'Violet Wizard Hat Ornament' ],
		[ 916894, 'Glamour - \'Death Embracer\'s Helmet\'' ],
		[ 87601, 'Hero\'s Forge Cloth Helm Ornament' ],
		[ 87811, 'Ebon Hero\'s Forge Chain Helm Ornament' ],
		[ 917973, 'Glamour - \'Elegant Defiant Leather Cap\'' ],
		[ 929111, 'Glamour - \'Ambiguous Blessedbond Helm\'' ],
		[ 918186, 'Glamour - \'Bonded Chain Coif\'' ],
		[ 924178, 'Glamour - \'Druadic Flamehide Cowl\'' ],
		[ 145607, 'Vim and Vigor Chain Helm Ornament' ],
	] ],
	[ 'Chest', [
		[ 87890, 'Violet Hero\'s Forge Cloth Robe Ornament' ],
		[ 918170, 'Glamour - \'Forged Plate Breastplate\'' ],
		[ 911799, 'Glamour - \'Robe of Shimmering Dew\'' ],
		[ 914646, 'Glamour - \'Breastplate of the Rainkeeper\'' ],
		[ 919254, 'Glamour - \'Robe of the Ethereal\'' ],
		[ 928084, 'Glamour - \'Iridium Chestwraps of the Enlightened Anima\'' ],
		[ 929220, 'Glamour - \'Soulmage\'s Leathers\'' ],
		[ 913126, 'Glamour - \'Sentient Breastplate\'' ],
		[ 917848, 'Glamour - \'Ornate Defiant Leather Tunic\'' ],
		[ 87624, 'Hero\'s Forge Plate Chest Ornament' ],
		[ 918275, 'Glamour - \'Notched Chain Coat\'' ],
		[ 108972, 'Cultist Robes Ornament' ],
		[ 917252, 'Glamour - \'Mucktail Leather Cuirass\'' ],
		[ 929739, 'Glamour - \'Perspicuous Coat of the Swift\'' ],
		[ 918940, 'Glamour - \'Icefury Tunic\'' ],
		[ 924968, 'Glamour - \'Steel-Studded Leather Tunic\'' ],
		[ 910232, 'Glamour - \'Loam Encrusted Robe\'' ],
		[ 924221, 'Glamour - \'Intense Firesilk Robe\'' ],
		[ 910128, 'Glamour - \'Ruined Scaled Coat\'' ],
		[ 925157, 'Glamour - \'Discordant Earthborn Leather Tunic\'' ],
		[ 911737, 'Glamour - \'Vah Shir Skin Robe\'' ],
		[ 910641, 'Glamour - \'Field Breastplate\'' ],
		[ 87870, 'Violet Hero\'s Forge Chain Chest Ornament' ],
		[ 917115, 'Glamour - \'Crypt Robber\'s Chestplate\'' ],
	] ],
	[ 'Arms', [
		[ 916677, 'Glamour - \'Vengeful Blood-Alloy Armguards\'' ],
		[ 912177, 'Glamour - \'Elbow Spiked Arm Plates\'' ],
		[ 919217, 'Glamour - \'Intricately Tooled Leather Sleeves\'' ],
		[ 911696, 'Glamour - \'Scallywag\'s Arm Plates\'' ],
		[ 919752, 'Glamour - \'Dakkamor\'s Vambraces of the Divine\'' ],
		[ 913269, 'Glamour - \'Pale Blue Fine Plate Vambraces\'' ],
		[ 932541, 'Glamour - \'Darkwater Legionnaire Vambraces\'' ],
		[ 87798, 'Eternal Grove Cloth Arms Ornament' ],
		[ 920524, 'Glamour - \'Armguards of Stealth\'' ],
		[ 914087, 'Glamour - \'Barbed Ringmail Sleeves\'' ],
		[ 914044, 'Glamour - \'Cerulean Vambraces\'' ],
		[ 915239, 'Glamour - \'Livestone Chain Sleeves\'' ],
		[ 918537, 'Glamour - \'Venesh\'s Purevine Armwraps\'' ],
		[ 700032, 'Glamour - \'Heroic Argent Leather Sleeves\'' ],
		[ 928620, 'Glamour - \'Frightweave Vambraces of Havok\'' ],
		[ 921841, 'Glamour - \'Chainmail Arms of the Avaricious\'' ],
		[ 917108, 'Glamour - \'Glittering Sand Elven Sleeves\'' ],
		[ 911309, 'Glamour - \'Imbrued Platemail Vambraces\'' ],
		[ 919992, 'Glamour - \'Scalechain Arms\'' ],
		[ 924645, 'Glamour - \'Necrotic Kaleidosilk Sleeves\'' ],
		[ 929730, 'Glamour - \'Perspicuous Vambraces of the Muse\'' ],
		[ 916992, 'Glamour - \'Mucus-Drenched Sleeves\'' ],
		[ 918215, 'Glamour - \'Toned Plate Vambraces\'' ],
		[ 912708, 'Glamour - \'Sylvan Initiate Armguards\'' ],
	] ],
	[ 'Wrist', [
		[ 913825, 'Glamour - \'Neriad\'s Steelweave Bracer\'' ],
		[ 912024, 'Glamour - \'Wristband of the Rathe\'' ],
		[ 910030, 'Glamour - \'Mithril Studded Wristbands\'' ],
		[ 917935, 'Glamour - \'Elaborate Defiant Leather Bracer\'' ],
		[ 929246, 'Glamour - \'Lucid Stormheart Wristguard\'' ],
		[ 929698, 'Glamour - \'Perspicuous Wristguard of the Hunt\'' ],
		[ 918209, 'Glamour - \'Formed Leather Wristguard\'' ],
		[ 928071, 'Glamour - \'Iridium Natureborn Wristguard\'' ],
		[ 911713, 'Glamour - \'Sabertooth Forged Bracer\'' ],
		[ 918363, 'Glamour - \'Earth Melded Cloth Wristband\'' ],
		[ 701103, 'Glamour - \'Heroic Azure Cloth Cuff\'' ],
		[ 919076, 'Glamour - \'Diabolic Steel Bracer\'' ],
		[ 929740, 'Glamour - \'Perspicuous Wristguard of Foresight\'' ],
		[ 911822, 'Glamour - \'Initiate Watchmans Bracer\'' ],
		[ 921596, 'Glamour - \'Bracer of Undying Memories\'' ],
		[ 924726, 'Glamour - \'Ancient Velvet Wristband\'' ],
		[ 84850, 'Ancient Ssraeshzian Chain Wrist Ornament' ],
		[ 920490, 'Glamour - \'Dusty Ash-Covered Wraps\'' ],
		[ 919994, 'Glamour - \'Golden Bracer of Vanity\'' ],
		[ 917362, 'Glamour - \'Frost-Scarred Giant Hide Bracer\'' ],
		[ 145843, 'Festive Frostfell Plate Wrist Ornament' ],
		[ 927385, 'Glamour - \'Elegant Consigned Chain Bracer\'' ],
		[ 915368, 'Glamour - \'Wolf Caller\'s Bracer\'' ],
		[ 911795, 'Glamour - \'Engraved Royal Velium Bracer\'' ],
	] ],
	[ 'Hands', [
		[ 924796, 'Glamour - \'Prophetic Seer\'s Scaled Gauntlets\'' ],
		[ 929699, 'Glamour - \'Perspicuous Gauntlets of the Hunt\'' ],
		[ 929748, 'Glamour - \'Perspicuous Gloves of Finality\'' ],
		[ 918301, 'Glamour - \'Thorn Bonded Chain Gauntlets\'' ],
		[ 915762, 'Glamour - \'Rough Energeiac Leather Gloves\'' ],
		[ 84590, 'Old Viridian Hero\'s Forge Chain Hands Ornament' ],
		[ 915598, 'Glamour - \'Gloves of Harmony\'' ],
		[ 917320, 'Glamour - \'Evergleam Gauntlets\'' ],
		[ 929116, 'Glamour - \'Ambiguous Soulbound Gauntlets\'' ],
		[ 919614, 'Glamour - \'Faded Gloves of the Shadows\'' ],
		[ 933128, 'Glamour - \'Deathseeker\'s Natureward Gauntlets\'' ],
		[ 911268, 'Glamour - \'Elder Spiritist\'s Gauntlets\'' ],
		[ 84554, 'Old Ebon Hero\'s Forge Plate Hands Ornament' ],
		[ 916925, 'Glamour - \'Gauntlets of Viscous Ooze\'' ],
		[ 924636, 'Glamour - \'Dedicated Chromalinked Gauntlets\'' ],
		[ 916560, 'Glamour - \'Gloves of the Wildkin\'' ],
		[ 912215, 'Glamour - \'Blazing Gauntlets of Fennin Ro\'' ],
		[ 927379, 'Glamour - \'Elegant Consigned Plate Gauntlets\'' ],
		[ 918420, 'Glamour - \'Soul-Hewn Plate Gauntlets\'' ],
		[ 933149, 'Glamour - \'Deathseeker\'s Soulforge Gloves\'' ],
		[ 700054, 'Glamour - \'Heroic Argent Cloth Gloves\'' ],
		[ 919620, 'Glamour - \'Frozen Gloves of the Feral Lord\'' ],
		[ 915466, 'Glamour - \'Farwater Plate Gauntlets\'' ],
		[ 918462, 'Glamour - \'Shadow-Vexed Silk Gloves\'' ],
	] ],
	[ 'Legs', [
		[ 915233, 'Glamour - \'Farwater Scale Leggings\'' ],
		[ 84468, 'Old Valiant Plate Legs Ornament' ],
		[ 924214, 'Glamour - \'Necrotic Firesilk Pantaloons\'' ],
		[ 928928, 'Glamour - \'Abstruse Soulreaper Pants\'' ],
		[ 918318, 'Glamour - \'Vine Imprinted Leather Leggings\'' ],
		[ 914564, 'Glamour - \'Umbracite Plate Leggings\'' ],
		[ 84410, 'Old Bloodforged Plate Legs Ornament' ],
		[ 932468, 'Glamour - \'Highwater Leggings of the Unwavering\'' ],
		[ 145852, 'Festive Frostfell Chain Legs Ornament' ],
		[ 913136, 'Glamour - \'Proudfoot Platemail Legplates\'' ],
		[ 929759, 'Glamour - \'Perspicuous Pants of the Sorcerer\'' ],
		[ 913633, 'Glamour - \'Blessed Full Mithril Greaves\'' ],
		[ 84533, 'Old Eternal Grove Chain Legs Ornament' ],
		[ 919841, 'Glamour - \'Lelyen\'s Pantaloons of Entrancement\'' ],
		[ 918584, 'Glamour - \'Keikolin\'s Runestruck Pants\'' ],
		[ 932563, 'Glamour - \'Darkwater Natureward Leggings\'' ],
		[ 700045, 'Glamour - \'Heroic Argent Mail Chausses\'' ],
		[ 924678, 'Glamour - \'Intense Chromalinked Leggings\'' ],
		[ 924309, 'Glamour - \'Martial Frostlinked Leggings\'' ],
		[ 700845, 'Glamour - \'Ornate Crimson Leather Pants\'' ],
		[ 924772, 'Glamour - \'Rootbound Auspex\'s Husk Leggings\'' ],
		[ 927925, 'Glamour - \'Palladium Terraguard Greaves\'' ],
		[ 924887, 'Glamour - \'Prismatic Leggings of the Ninth Circle\'' ],
		[ 929766, 'Glamour - \'Perspicuous Pants of the Thaumaterge\'' ],
	] ],
	[ 'Feet', [
		[ 912537, 'Glamour - \'Trydan\'s Boots of Nobility\'' ],
		[ 915222, 'Glamour - \'Storm Rider Boots\'' ],
		[ 927354, 'Glamour - \'Elaborate Consigned Chain Boots\'' ],
		[ 920389, 'Glamour - \'Chaos-Imbued Leather Boots\'' ],
		[ 912528, 'Glamour - \'Heavy Spiked War Boots\'' ],
		[ 84505, 'Old Insidious Chain Feet Ornament' ],
		[ 700916, 'Glamour - \'Elegant Crimson Cloth Boots\'' ],
		[ 929693, 'Glamour - \'Perspicuous Boots of the Crusader\'' ],
		[ 918316, 'Glamour - \'Vine Imprinted Leather Boots\'' ],
		[ 701096, 'Glamour - \'Heroic Azure Leather Boots\'' ],
		[ 914784, 'Glamour - \'Boots of the Mosquito\'' ],
		[ 927488, 'Glamour - \'Stellite Boots of the Disciplined Animus\'' ],
		[ 920228, 'Glamour - \'Charmweaver\'s Slippers\'' ],
		[ 929357, 'Glamour - \'Enigmatic Boots of the Crusader\'' ],
		[ 918183, 'Glamour - \'Blessed Plate Boots\'' ],
		[ 924400, 'Glamour - \'Purified Tremorhide Boots\'' ],
		[ 87926, 'Auburn Hero\'s Forge Plate Feet Ornament' ],
		[ 1067982, 'Old Hero\'s Forge Chain Feet Ornament (Enchanted)' ],
		[ 913782, 'Glamour - \'Fulvous Woven Platinum Slippers\'' ],
		[ 919881, 'Glamour - \'Luxurious Satin Slippers\'' ],
		[ 84382, 'Old Noble Plate Feet Ornament' ],
		[ 916407, 'Glamour - \'Berserker Boots (Test)\'' ],
		[ 918512, 'Glamour - \'Mysaphar\'s Spiritmind Boots\'' ],
		[ 921838, 'Glamour - \'Boots of the Avaricious\'' ],
	] ],
);

# Weapon Rack rotation pool: ornament augments (augtype 20/21) grouped by the
# equipment slot they ornament.
my @MKT_WEAPONS = (
	[ 'One-Handed', [
		[ 702800, 'Glamour - \'Haru\'s Sand-Etched Sword\'' ],
		[ 705925, 'Glamour - \'Moonlight Stiletto\'' ],
		[ 1040721, 'Riftseeker Hammer Ornament (Enchanted)' ],
		[ 139844, 'Transforming Sol`Dal Hammer Ornament' ],
		[ 705975, 'Glamour - \'Crescent Staff of the Shissar\'' ],
		[ 1066587, 'Ancient Ice Broadsword (Enchanted)' ],
		[ 705128, 'Glamour - \'Quilaztli\'s Cutlass\'' ],
		[ 2856, 'Glamour - \'Frostrime Cestus\'' ],
		[ 2066774, 'Resplendent Axe Ornament (Legendary)' ],
		[ 81494, 'Mace of Rebellion Ornament' ],
		[ 902279, 'Glamour - \'Forged Firebrand Halberd\'' ],
		[ 81552, 'Fourazor Ornament' ],
		[ 990097, 'Glamour - \'Dreadstone Assassin\'s Knife\'' ],
		[ 705603, 'Glamour - \'Beast King\'s Claws\'' ],
		[ 100984, 'Batwing Blade Ornament' ],
		[ 990170, 'Glamour - \'Living Dagger\'' ],
		[ 706212, 'Glamour - \'Magnetic Blade\'' ],
		[ 704299, 'Glamour - \'Enamelled Minotaur Waraxe\'' ],
		[ 903776, 'Glamour - \'Stone Etched War Sword\'' ],
		[ 705821, 'Glamour - \'Wuran\'s Staff of Decay\'' ],
		[ 2043518, 'Sebilisian Spear Ornamentation (Legendary)' ],
		[ 701599, 'Glamour - \'Hilt of a Snapped Blade\'' ],
		[ 704896, 'Glamour - \'Deathrose Stiletto\'' ],
		[ 705043, 'Glamour - \'Dreadstone Warden\'s Scimitar\'' ],
	] ],
	[ 'Two-Handed', [
		[ 2040726, 'Riftseeker Glaive Ornament (Legendary)' ],
		[ 990042, 'Glamour - \'Cold Steel Axe\'' ],
		[ 700525, 'Glamour - \'Orcish Arsons Torch\'' ],
		[ 139858, 'Transforming Sol`Dal Axe Ornament' ],
		[ 700717, 'Glamour - \'Heart of Fungus\'' ],
		[ 139883, 'Glowing Sol`Dal Long Spear Ornament' ],
		[ 990112, 'Glamour - \'Possessed Dreadstone Warden\'s Scimitar\'' ],
		[ 2040759, 'Discordant Spikefist Ornament (Legendary)' ],
		[ 40754, 'Discordant Great Mace Ornament' ],
		[ 701797, 'Glamour - \'Sharpened Two-Handed Sword\'' ],
		[ 990084, 'Glamour - \'Brilliant Sorcerer\'s Anelace\'' ],
		[ 127922, 'SoulFire Ornamentation' ],
		[ 700482, 'Glamour - \'Vial of Curative Elixir\'' ],
		[ 127923, 'Fiery Defender Ornamentation' ],
		[ 701213, 'Glamour - \'Wand of Hopecutting\'' ],
		[ 127953, 'Staff of Eternal Eloquence Ornamentation' ],
		[ 990008, 'Glamour - \'Secare\'' ],
		[ 127918, 'Staff of the Serpent Ornamentation' ],
		[ 990067, 'Glamour - \'Firemage\'s Staff\'' ],
		[ 990177, 'Glamour - \'Vicarium\'s Wrath\'' ],
		[ 700104, 'Glamour - \'Writ of Innoruuk\'' ],
		[ 990117, 'Glamour - \'Possessed Dreadstone Beguiler\'s Wand\'' ],
		[ 700184, 'Glamour - \'Geerlok Sewing Contraption\'' ],
		[ 1044990, 'Combine Katar Ornament (Enchanted)' ],
	] ],
	[ 'Shield', [
		[ 990034, 'Glamour - \'Buckler of the Roaring Lion\'' ],
		[ 990013, 'Glamour - \'Thexian Kite Shield\'' ],
		[ 701566, 'Glamour - \'Elegant Defiant Round Shield\'' ],
		[ 702213, 'Glamour - \'Shell of the Cliffwalker\'' ],
		[ 88875, 'Erad\'s Bulwark Ornament' ],
		[ 2064566, 'Guard of the Fallen Dragon Ornament (Legendary)' ],
		[ 702233, 'Glamour - \'Spell-Stitched Puppet\'' ],
		[ 85107, 'Tribunal Council Shield Ornament' ],
		[ 703311, 'Glamour - \'Rod of the Frozen Heart\'' ],
		[ 700385, 'Glamour - \'Drachnid Thyxl\'' ],
		[ 705825, 'Glamour - \'Heartguard\'' ],
		[ 701261, 'Glamour - \'Fabled Shield of Coral\'' ],
		[ 902901, 'Glamour - \'Parrying Pick 628\'' ],
		[ 702006, 'Glamour - \'Bane of the Stonegazer\'' ],
		[ 902999, 'Glamour - \'Lisera Lute\'' ],
		[ 905631, 'Glamour - \'Steamforged Shield of Runes\'' ],
		[ 99284, 'Rebound Ornament' ],
		[ 100994, 'Standard of the Nightwatch Ornament' ],
		[ 108955, 'Harlan\'s Heater Ornament' ],
		[ 990089, 'Glamour - \'Dreadwidow Guard\'' ],
		[ 904901, 'Glamour - \'Art Keepers Glowing Staff\'' ],
		[ 81466, 'Frozen Crusader Ornament' ],
		[ 88806, 'Three of Hearts Ornament' ],
		[ 705154, 'Glamour - \'Traveller\'s Wardshield\'' ],
	] ],
	[ 'Ranged', [
		[ 702329, 'Glamour - \'Axe of the Brute\'' ],
		[ 702398, 'Glamour - \'Ceremonial Silver Baton\'' ],
		[ 704878, 'Glamour - \'Intricately Carved Serpent Figurine\'' ],
		[ 139840, 'Transforming Gilded Steel Longbow Ornament' ],
		[ 705421, 'Glamour - \'Sarith Waterknife\'' ],
		[ 704550, 'Glamour - \'Worn Blue doll\'' ],
		[ 700064, 'Glamour - \'Hate Crystal\'' ],
		[ 701994, 'Glamour - \'Crystal Totem of Passage\'' ],
		[ 129795, 'Transforming Warbow of the Caverns Ornament' ],
		[ 704033, 'Glamour - \'Longbow of Intermittent Flame\'' ],
		[ 705454, 'Glamour - \'Ensorcelled Treant Branch\'' ],
		[ 705138, 'Glamour - \'White Rose of Fearful Reverie\'' ],
		[ 704833, 'Glamour - \'Clay-Bladed Dagger\'' ],
		[ 706108, 'Glamour - \'Dactyl Fused Dagger\'' ],
		[ 705064, 'Glamour - \'Staff of the Five Tribes\'' ],
		[ 1067144, 'Lightning Bow Ornamentation (Enchanted)' ],
		[ 705978, 'Glamour - \'Verdant Serpentine Bow\'' ],
		[ 701680, 'Glamour - \'Axe of the Destroyer\'' ],
		[ 701777, 'Glamour - \'Polymorph Wand: Simple Gnoll\'' ],
		[ 705638, 'Glamour - \'Thrum, Bow of the Stars\'' ],
		[ 701455, 'Glamour - \'Flawed Adept\'s Rake\'' ],
		[ 704394, 'Glamour - \'Discordling Shoulderspike\'' ],
		[ 705105, 'Glamour - \'Totem of Dark Rites\'' ],
		[ 701242, 'Glamour - \'Elixir of Refreshment\'' ],
	] ],
);

# Ornament augments with click effects (epic-style ornamentations). id =>
# [ price in Triunes, click spell, equipment group, item name ].
# Epic Request reward ornaments (127913-127963, click/proc/plain) are not sold by any rotation.
# MKT_CLICKY is kept for click labels and to keep clicky ornaments out of other pools.
my %MKT_EPIC_ORN = map { $_ => 1 } 127913 .. 127963;

my %MKT_CLICKY = (
	85124 => [ 300, 'Wedding Gift', 'One-Handed', 'Broken Bottle Ornament' ],
	127916 => [ 500, 'Reviviscence', 'Two-Handed', 'Water Sprinkler of Nem Ankh Ornamentation' ],
	127917 => [ 500, 'Wrath of Nature', 'Two-Handed', 'Nature Walkers Scimitar Ornamentation' ],
	127918 => [ 500, 'Speed of the Shissar', 'Two-Handed', 'Staff of the Serpent Ornamentation' ],
	127919 => [ 300, 'Manifest Elements', 'Two-Handed', 'Orb of Mastery Ornamentation' ],
	127920 => [ 500, 'Celestial Tranquility', 'One-Handed', 'Celestial Fists Ornamentation' ],
	127921 => [ 500, 'Torment of Shadows', 'Two-Handed', 'Scythe of the Shadowed Soul Ornamentation' ],
	127922 => [ 500, 'Complete Heal', 'Two-Handed', 'SoulFire Ornamentation' ],
	127926 => [ 500, 'Curse of the Spirits', 'Two-Handed', 'Spear of Fate Ornamentation' ],
	127931 => [ 500, 'Barrier of Force', 'Two-Handed', 'Staff of the Four Ornamentation' ],
	127932 => [ 200, 'Kinsong', 'One-Handed', 'Prismatic Dragon Blade Ornamentation' ],
	127933 => [ 200, 'Savage Wildcaller\'s Blessing', 'One-Handed', 'Savage Lord\'s Totem Ornamentation' ],
	127934 => [ 200, 'Strike of Fury', 'Two-Handed', 'Raging Taelosian Alloy Axe Ornamentation' ],
	127935 => [ 200, 'Harmonic Balance', 'Shield', 'Harmony of the Soul Ornamentation' ],
	127936 => [ 200, 'Nature\'s Blight', 'Two-Handed', 'Staff of Living Brambles Ornamentation' ],
	127937 => [ 200, 'Protection of the Eye', 'Two-Handed', 'Oculus of Persuasion Ornamentation' ],
	127938 => [ 200, 'Elemental Conjunction', 'Two-Handed', 'Staff of Elemental Essence Ornamentation' ],
	127939 => [ 200, 'Grace of the Order', 'One-Handed', 'Fistwraps of Celestial Discipline Ornamentation' ],
	127940 => [ 200, 'Servant of Blood', 'Two-Handed', 'Soulwhisper Ornamentation' ],
	127941 => [ 100, 'Flames of Redemption', 'Two-Handed', 'Redemption Ornamentation' ],
	127942 => [ 200, 'Hawk Strike', 'One-Handed', 'Heartwood Blade Ornamentation' ],
	127943 => [ 200, 'Assassin\'s Taint', 'One-Handed', 'Fatestealer Ornamentation' ],
	127944 => [ 100, 'Reaper Strike', 'Two-Handed', 'Innoruuk\'s Voice Ornamentation' ],
	127945 => [ 200, 'Fateseer\'s Boon', 'Two-Handed', 'Crafted Talisman of Fates Ornamentation' ],
	127946 => [ 100, 'Krekk\'s Presence', 'One-Handed', 'Champion\'s Sword of Eternal Power Ornamentation' ],
	127947 => [ 200, 'Sorcerer\'s Spell Guard', 'Two-Handed', 'Staff of Prismatic Power Ornamentation' ],
	127948 => [ 250, 'Spirit of Vesagran', 'One-Handed', 'Blade of Vesagran Ornamentation' ],
	127949 => [ 250, 'Might of the Wild Spirits', 'One-Handed', 'Spiritcaller Totem of the Feral Ornamentation' ],
	127950 => [ 250, 'Strike of Savagery', 'Two-Handed', 'Vengeful Taelosian Blood Axe Ornamentation' ],
	127951 => [ 250, 'Divine Balance', 'Shield', 'Aegis of Superior Divinity Ornamentation' ],
	127952 => [ 250, 'Season\'s Fury', 'Two-Handed', 'Staff of Everliving Brambles Ornamentation' ],
	127953 => [ 250, 'Aegis of Abstraction', 'Two-Handed', 'Staff of Eternal Eloquence Ornamentation' ],
	127954 => [ 250, 'Primal Fusion', 'Two-Handed', 'Focus of Primal Elements Ornamentation' ],
	127955 => [ 250, 'Peace of the Disciple', 'One-Handed', 'Transcended Fistwraps of Immortality Ornamentation' ],
	127956 => [ 250, 'Guardian of Blood', 'Two-Handed', 'Deathwhisper Ornamentation' ],
	127957 => [ 250, 'Flames of the Valiant', 'Two-Handed', 'Nightbane, Sword of the Valiant Ornamentation' ],
	127958 => [ 250, 'Falcon Strike', 'One-Handed', 'Aurora, the Heartwood Blade Ornamentation' ],
	127959 => [ 250, 'Deceiver\'s Blight', 'One-Handed', 'Nightshade, Blade of Entropy Ornamentation' ],
	127960 => [ 250, 'Lich Sting', 'Two-Handed', 'Innoruuk\'s Dark Blessing Ornamentation' ],
	127961 => [ 250, 'Prophet\'s Gift of the Ruchu', 'Two-Handed', 'Blessed Spiritstaff of the Heyokah Ornamentation' ],
	127962 => [ 250, 'Kreljnok\'s Fury', 'One-Handed', 'Kreljnok\'s Sword of Eternal Power Ornamentation' ],
	127963 => [ 250, 'Sorcerer\'s Guard of Perception', 'Two-Handed', 'Staff of Phenomenal Power Ornamentation' ],
);

my %MKT;    # window_id => { client, npc, page, sel, cat, msg }

# ---------------------------------------------------------------------------
# canvas helpers (the server parses "type,x,y,a,b,argb,aux,aux2,aux3,text")
# ---------------------------------------------------------------------------
sub _mk_piece {
	my ($client, $win, $wgt, $spec) = @_;
	$client->NMSWindowCanvasPiece($win, $wgt, $spec);
}

sub _mk_text {
	my ($c, $w, $g, $x, $y, $s, $size, $col, $align) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 6, $x, $y, 0, 0,
		plugin::_argb(plugin::arcade_color($col, 0xFFFFFFFF)), $size // 12, $align // 0, 0, "$s"));
}

sub _mk_rect {
	my ($c, $w, $g, $x, $y, $rw, $rh, $fill, $round) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 2, $x, $y, $rw, $rh,
		plugin::_argb(plugin::arcade_color($fill, 0xFF1A2233)), $round // 0, 0, 0, ""));
}

sub _mk_panel {
	my ($c, $w, $g, $x, $y, $pw, $ph, $fill, $border) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 1, $x, $y, $pw, $ph,
		plugin::_argb(plugin::arcade_color($fill, 0xFF121A2A)), 0, $border // 1, 0, ""));
}

sub _mk_line {
	my ($c, $w, $g, $x1, $y1, $x2, $y2, $col, $width) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 4, $x1, $y1, $x2, $y2,
		plugin::_argb(plugin::arcade_color($col, 0xFF3A5A9A)), $width // 1, 0, 0, ""));
}

sub _mk_icon {
	my ($c, $w, $g, $x, $y, $size, $icon_id, $fallback) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 10, $x, $y, $size, $size, 0,
		$icon_id, 0, 0, $fallback // "GEAR"));
}

sub _mk_click {
	my ($c, $w, $g, $x, $y, $cw, $ch, $action) = @_;
	plugin::_mk_piece($c, $w, $g, join(",", 9, $x, $y, $cw, $ch, 0, $action, 0, 0, ""));
}

# ---------------------------------------------------------------------------
# catalog
# ---------------------------------------------------------------------------
sub _mk_pack_rows {
	my @rows;
	for my $p (@MKT_PACKS) {
		push @rows, {
			id => $p->[0], name => $p->[1] . " Booster Pack",
			price => $MKT_PRICE, sub => "Legends of Norrath",
		};
	}
	return @rows;
}

sub _wardrobe_cycle {
	return int(time() / $MKT_WARDROBE_SECS);
}

sub _wardrobe_restock_text {
	my $left = $MKT_WARDROBE_SECS - (time() % $MKT_WARDROBE_SECS);
	my $h = int($left / 3600);
	my $m = int(($left % 3600) / 60);
	return ($h > 0 ? $h . "h " : "") . $m . "m";
}

sub _relic_cycle {
	return int((time() + $MKT_RELIC_OFFSET) / $MKT_RELIC_SECS);
}

sub _relic_restock_text {
	my $left = $MKT_RELIC_SECS - ((time() + $MKT_RELIC_OFFSET) % $MKT_RELIC_SECS);
	my $d = int($left / 86400);
	my $h = int(($left % 86400) / 3600);
	my $m = int(($left % 3600) / 60);
	return $d > 0 ? $d . "d " . $h . "h" : ($h > 0 ? $h . "h " . $m . "m" : $m . "m");
}

# rotation = one ornament per armor slot, chosen by the cycle number (shared
# seed); one random piece per rotation is FEATURED and costs double
sub _mk_wardrobe_rows {
	my $cycle = plugin::_wardrobe_cycle();
	my @rows;
	my $i = 0;
	for my $slot (@MKT_WARDROBE) {
		my ($slot_name, $items) = @$slot;
		next unless $items && scalar @$items;
		my @eligible = grep { !$MKT_CLICKY{$_->[0]} && !$MKT_EPIC_ORN{$_->[0]} } @$items;
		next unless @eligible;
		my $idx = ($cycle * 31 + $i * 17) % scalar @eligible;
		my ($id, $name) = @{ $eligible[$idx] };
		push @rows, {
			id => $id, name => $name, price => $MKT_ORNA_PRICE, sub => $slot_name,
		};
		$i++;
	}
	plugin::_apply_ornament_pricing(\@rows, $cycle);
	return @rows;
}

sub _ornament_display_name {
	my ($name) = @_;
	$name =~ s/^Glamour - '//;
	$name =~ s/'\z//;
	return $name;
}

sub _mk_weapon_rows {
	my $cycle = plugin::_wardrobe_cycle();
	my @rows;
	my $i = 0;
	for my $group (@MKT_WEAPONS) {
		my ($group_name, $items) = @$group;
		next unless $items && scalar @$items;
		my @eligible = grep { !$MKT_CLICKY{$_->[0]} && !$MKT_EPIC_ORN{$_->[0]} } @$items;
		next unless @eligible;
		my $idx = ($cycle * 29 + $i * 13) % scalar @eligible;
		my ($id, $name) = @{ $eligible[$idx] };
		push @rows, {
			id => $id, name => $name, price => $MKT_ORNA_PRICE, sub => $group_name,
		};
		$i++;
	}
	plugin::_apply_ornament_pricing(\@rows, $cycle);
	return @rows;
}

sub _apply_ornament_pricing {
	my ($rows, $cycle) = @_;
	my @plain;
	for my $row (@$rows) {
		my $c = $MKT_CLICKY{$row->{id}};
		if ($c) {
			$row->{price} = $c->[0];
			$row->{click} = $c->[1];
		}
		else {
			push @plain, $row;
		}
	}
	if (@plain) {
		my $f = $cycle % scalar(@plain);
		$plain[$f]{featured} = 1;
		$plain[$f]{price} = ($plain[$f]{price} // $MKT_ORNA_PRICE) * 2;
	}
}

# Relics: three clicky ornamentations per rotation, priced by their click effect
# (no cooldown = 500, short = 300, tiered down to 100 for long recasts).
sub _mk_relic_rows {
	my $cycle = plugin::_relic_cycle();
	my @ids = grep { !$MKT_EPIC_ORN{$_} } sort { $a <=> $b } keys %MKT_CLICKY;
	my @rows;
	return @rows unless @ids;
	my %used;
	for my $k (0 .. 2) {
		my $id = $ids[($cycle * 7 + $k * 13) % scalar(@ids)];
		next if $used{$id}++;
		my $c = $MKT_CLICKY{$id};
		push @rows, {
			id => $id, name => $c->[3], price => $c->[0],
			sub => $c->[2], click => $c->[1], relic => 1,
		};
	}
	return @rows;
}

sub _market_visible {
	my ($st) = @_;
	my $cat = $st->{cat} // 0;
	return () if $cat == 1;                       # Housing: not stocked
	return plugin::_mk_pack_rows() if $cat == 2;  # Legends of Norrath
	return plugin::_mk_wardrobe_rows() if $cat == 3; # Wardrobe
	return plugin::_mk_weapon_rows() if $cat == 4;   # Weapon Rack
	return plugin::_mk_relic_rows() if $cat == 5;    # Relics
	return (plugin::_mk_pack_rows(), plugin::_mk_wardrobe_rows(), plugin::_mk_weapon_rows(), plugin::_mk_relic_rows());
}

# ---------------------------------------------------------------------------
# window
# ---------------------------------------------------------------------------
sub market_open {
	my ($npc, $client) = @_;
	return unless $client;

	unless ($client->NMSWindowIsSupported()) {
		$client->Message(15, "Your client cannot draw the marketplace window.");
		return;
	}

	my $win = $client->NMSWindowOpen("market", "Marketplace", $MKT_W, $MKT_H, 1);
	unless ($win) {
		$client->Message(15, "You cannot open any more windows.");
		return;
	}
	$client->NMSWindowSetStyle($win, "0xF0141828", "0xFF3A5A9A", 0, 1);

	my $wgt = $client->NMSWindowAddCanvas($win, $MKT_W, $MKT_H - 8);
	unless (defined $wgt && $wgt >= 0) {
		$client->NMSWindowClose($win);
		return;
	}

	$MKT{$win} = {
		client => $client,
		npc    => $npc,
		canvas => $wgt,
		page   => 0,
		sel    => 0,
		cat    => 0,
		msg    => "",
	};
	plugin::market_draw($win);
}

sub _market_funds {
	my ($st) = @_;
	my $c = $st->{client};
	return 0 unless $c;
	return $c->CountItem($MKT_TRIUNE);
}

sub market_draw {
	my ($win) = @_;
	my $st = $MKT{$win} or return;
	my $c = $st->{client} or return;
	return unless $c->NMSWindowIsOpen($win);

	my $g = $st->{canvas};
	$c->NMSWindowCanvasBegin($win, $g);

	# chrome
	_mk_panel($c, $win, $g, 0, 0, $MKT_W, $MKT_H, 0xFF121A2A, 2);
	_mk_text($c, $win, $g, int($MKT_W / 2), 6, "MARKETPLACE", 24, "gold", 1);
	_mk_line($c, $win, $g, 12, 38, $MKT_W - 12, 38, 0xFF3A5A9A, 2);
	_mk_text($c, $win, $g, 16, 46, "Funds: " . plugin::arcade_commas(plugin::_market_funds($st)) . " Triunes",
		12, "gold", 0);
	my $cat_now = $st->{cat} // 0;
	if ($cat_now == 3) {
		_mk_text($c, $win, $g, $MKT_W - 16, 46,
			"Wardrobe rotation " . plugin::_wardrobe_cycle() . " -- restocks in " . plugin::_wardrobe_restock_text(),
			10, "gray", 2);
	}
	elsif ($cat_now == 4) {
		_mk_text($c, $win, $g, $MKT_W - 16, 46,
			"Weapon rack rotation " . plugin::_wardrobe_cycle() . " -- restocks in " . plugin::_wardrobe_restock_text(),
			10, "gray", 2);
	}
	elsif ($cat_now == 5) {
		_mk_text($c, $win, $g, $MKT_W - 16, 46,
			"Relic rotation " . plugin::_relic_cycle() . " -- restocks in " . plugin::_relic_restock_text(),
			10, "gray", 2);
	}
	elsif ($cat_now == 0) {
		_mk_text($c, $win, $g, $MKT_W - 16, 46,
			"Rotations restock in " . plugin::_wardrobe_restock_text(), 10, "gray", 2);
	}

	# categories
	_mk_panel($c, $win, $g, 12, 72, 150, 280, 0xFF0E1626, 1);
	my @cats = ("All Items", "Housing", "Legends of Norrath", "Wardrobe", "Weapon Rack", "Relics");
	for my $i (0 .. $#cats) {
		my $y = 82 + $i * 30;
		my $sel = (($st->{cat} // 0) == $i);
		_mk_rect($c, $win, $g, 18, $y, 138, 24, $sel ? 0xFF2A4472 : 0xFF16223A, 3);
		_mk_text($c, $win, $g, 24, $y + 5, $cats[$i], 12, $sel ? "gold" : "white", 0);
		_mk_click($c, $win, $g, 18, $y, 138, 24, 400 + $i);
	}

	# item list
	_mk_panel($c, $win, $g, 172, 72, 300, 280, 0xFF0E1626, 1);
	my @rows = plugin::_market_visible($st);
	my $pages = int((scalar(@rows) + $MKT_ROWS - 1) / $MKT_ROWS);
	$pages = 1 if $pages < 1;
	my $page = $st->{page} // 0;
	$page = 0 if $page >= $pages;
	$st->{page} = $page;

	if (!scalar @rows) {
		_mk_text($c, $win, $g, 322, 200, "No items listed in this category.", 12, "gray", 1);
	}
	else {
		for my $i (0 .. $MKT_ROWS - 1) {
			my $idx = $page * $MKT_ROWS + $i;
			last if $idx > $#rows;
			my $row = $rows[$idx];
			my $y = 80 + $i * $MKT_ROW_H;
			my $sel = (($st->{sel} // 0) == $idx);
			my $bg = $row->{featured} ? 0xFF4A3A12 : ($sel ? 0xFF2A4472 : 0xFF121C2E);
			_mk_rect($c, $win, $g, 178, $y, 288, 30, $bg, 3);
			_mk_icon($c, $win, $g, 182, $y + 3, 24, $row->{id}, "GEAR");
			my $label = plugin::_ornament_display_name($row->{name});
			$label = "FEATURED: " . $label if $row->{featured};
			_mk_text($c, $win, $g, 214, $y + 8, $label, 11, $row->{featured} ? "gold" : "white", 0);
			_mk_text($c, $win, $g, 458, $y + 8, ($row->{price} // $MKT_PRICE) . " Triunes", 11, "gold", 2);
			_mk_click($c, $win, $g, 178, $y, 288, 30, 100 + $idx);
		}
	}
	# paging
	if ($pages > 1) {
		my $py = 322;
		_mk_rect($c, $win, $g, 178, $py, 60, 22, 0xFF16223A, 3);
		_mk_text($c, $win, $g, 208, $py + 4, "Prev", 11, "white", 1);
		_mk_click($c, $win, $g, 178, $py, 60, 22, 410);
		_mk_rect($c, $win, $g, 406, $py, 60, 22, 0xFF16223A, 3);
		_mk_text($c, $win, $g, 436, $py + 4, "Next", 11, "white", 1);
		_mk_click($c, $win, $g, 406, $py, 60, 22, 411);
		_mk_text($c, $win, $g, 322, $py + 4, "Page " . ($page + 1) . "/" . $pages, 11, "gray", 1);
	}

	# preview + buy
	_mk_panel($c, $win, $g, 480, 72, 128, 280, 0xFF0E1626, 1);
	if (@rows) {
		my $idx = $st->{sel} // 0;
		$idx = 0 if $idx > $#rows;
		my $row = $rows[$idx];
		_mk_icon($c, $win, $g, 512, 84, 64, $row->{id}, "GEAR");
		my $dname = plugin::_ornament_display_name($row->{name});
		_mk_text($c, $win, $g, 544, 152, substr($dname, 0, 16), 10, "white", 1);
		_mk_text($c, $win, $g, 544, 166, substr($dname, 16, 16), 10, "white", 1);
		_mk_text($c, $win, $g, 544, 190, "Fits: " . ($row->{sub} // "?"), 9, "gray", 1);
		if (defined $row->{click}) {
			_mk_text($c, $win, $g, 544, 204, "Clicks:", 9, "gray", 1);
			_mk_text($c, $win, $g, 544, 216, substr($row->{click}, 0, 16), 9, "yellow", 1);
		}
		_mk_text($c, $win, $g, 544, 232, "Price", 10, "gray", 1);
		_mk_text($c, $win, $g, 544, 246,
			($row->{price} // $MKT_PRICE) . " Triunes", 12, "gold", 1);
		_mk_rect($c, $win, $g, 488, 300, 112, 26, 0xFF2A5A2A, 4);
		_mk_text($c, $win, $g, 544, 306, "Buy", 13, "white", 1);
		_mk_click($c, $win, $g, 488, 298, 112, 30, 300);
	}
	# close
	_mk_rect($c, $win, $g, 520, 360, 88, 24, 0xFF4A2020, 4);
	_mk_text($c, $win, $g, 564, 365, "Close", 12, "white", 1);
	_mk_click($c, $win, $g, 520, 358, 88, 28, 301);
	_mk_text($c, $win, $g, 16, 368, $st->{msg} // "", 11, "gold", 0);

	$c->NMSWindowSend($win);
}

sub market_on_window {
	my ($client, $e) = @_;
	return unless $client && $e;
	my $win = $e->{window_id};
	my $st = $MKT{$win} or return;

	if ($e->{kind} == 4) {    # closed by the player
		delete $MKT{$win};
		return;
	}
	return unless $e->{kind} == 6;    # canvas click

	my $action = $e->{action} // 0;
	if ($action >= 100 && $action < 400) {
		my $idx = $action - 100;
		my @rows = plugin::_market_visible($st);
		if ($idx <= $#rows) {
			$st->{sel} = $idx;
			$st->{msg} = "";
		}
	}
	elsif ($action == 300) {
		plugin::_market_buy($st, $win);
	}
	elsif ($action == 301) {
		$client->NMSWindowClose($win);
		delete $MKT{$win};
		return;
	}
	elsif ($action >= 400 && $action <= 405) {
		$st->{cat} = $action - 400;
		$st->{page} = 0;
		$st->{sel} = 0;
	}
	elsif ($action == 410) {
		$st->{page} = ($st->{page} // 0) - 1;
		$st->{page} = 0 if $st->{page} < 0;
	}
	elsif ($action == 411) {
		$st->{page} = ($st->{page} // 0) + 1;
	}
	plugin::market_draw($win);
}

sub _market_buy {
	my ($st, $win) = @_;
	my $c = $st->{client} or return;
	my @rows = plugin::_market_visible($st);
	my $idx = $st->{sel} // 0;
	$idx = 0 if $idx > $#rows;
	my $row = $rows[$idx];
	my $price = $row->{price} // $MKT_PRICE;

	my $have = $c->CountItem($MKT_TRIUNE);
	if ($have < $price) {
		$st->{msg} = "You need " . $price . " Triunes of Fate to buy that (you have " . $have . ").";
		return;
	}

	quest::removeitem($MKT_TRIUNE, $price) if $price > 0;
	$c->SummonItem($row->{id}, 1);
	$st->{msg} = "Bought " . $row->{name} . " for " . $price . " Triunes.";
}

sub market_on_timer {
	# nothing periodic: the window is static until the player clicks
}

1;
