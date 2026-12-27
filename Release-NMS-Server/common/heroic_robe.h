/**
 * EQS — Heroic robe fallback shared by the zone and world servers.
 *
 * The eight playable races whose Luclin-era model has no classic robe mesh
 * (Barbarian 2, Wood Elf 4, Half Elf 7, Dwarf 8, Troll 9, Ogre 10, Halfling 11,
 * Vah Shir 130) receive one of the six Hero's Forge robe models instead of a
 * classic robe. The zone resolves this per material slot in
 * Mob::GetHerosForgeModel(); the world uses the same helpers while building
 * the character-select packet so the fallback is also visible on character
 * select. Only the eight robe-capable playable races and non-playable races
 * are excluded.
 */
#ifndef HEROIC_ROBE_H
#define HEROIC_ROBE_H

#include "races.h"
#include "rulesys.h"

namespace HeroicRobe {

/** Races whose Luclin-era model has no classic robe mesh. */
inline bool IsRobeRace(uint16 race)
{
	switch (race) {
		case Race::Barbarian:
		case Race::WoodElf:
		case Race::HalfElf:
		case Race::Dwarf:
		case Race::Troll:
		case Race::Ogre:
		case Race::Halfling:
		case Race::VahShir:
			return true;
		default:
			return false;
	}
}

/** Classic robe texture/material range (10-16): NPC texture or chest item material. */
inline bool IsRobeMaterial(uint32 material)
{
	return material >= 10 && material <= 16;
}

struct PaletteEntry {
	uint32 model;
	uint8  red;
	uint8  green;
	uint8  blue;
};

// Reference colours for the six Hero's Forge robe models in the RoF2 client.
// 11607 is the gold/cream "Argent" set in game (sampled in Phase 0); the
// other five follow their names and are tuned from screenshots.
inline constexpr PaletteEntry kPalette[] = {
	{ 11607, 205, 185, 140 }, // Heroic Argent
	{ 11707,  28,  28,  28 }, // Heroic Sable
	{ 11807, 120,  16, 120 }, // Heroic Purpure
	{ 11907,  32,  76, 176 }, // Heroic Azure
	{ 12007,  24, 120,  48 }, // Heroic Vert
	{ 12107, 176,  32,  32 }, // Heroic Gules
};

// Untinted classic robes (RGB 0) have no tint to match. The classic robe
// patterns carry their own look, so map each material 10-16 directly to the
// closest Hero's Forge colour (sampled from the RoF2 classic robe textures):
// 10 Advisor = crimson, 11 FBR = black, 12 Ishva/Cryosilk = amber/gold,
// 13 Oracle = steel blue, 14 Kedge = teal-green, 15 Shining Metallic = purple,
// 16 plain = light grey/white. This is also what gives untinted robe-textured
// NPCs their colour (e.g. texture 11 FBR -> Sable, 13 Oracle -> Azure).
inline constexpr uint32 kMaterialModel[7] = {
	12107, // 10 Advisor -> Gules
	11707, // 11 FBR -> Sable
	11607, // 12 Ishva/Cryosilk -> Argent
	11907, // 13 Oracle -> Azure
	12007, // 14 Kedge -> Vert
	11807, // 15 Shining Metallic Robes -> Purpure
	11607, // 16 plain -> Argent
};

/**
 * Resolve the Hero's Forge robe model for a chest slot or NPC robe texture.
 *
 * color    - item/NPC tint as 0x00RRGGBB; RGB 0 means untinted.
 * material - classic robe material (chest item material or NPC texture 10-16);
 *            when untinted, selects the classic pattern's closest Heroic model.
 *
 * Rules: Custom:HeroicRobeColorMatch=false always returns
 * Custom:HeroicRobeModel. Otherwise an untinted robe uses the classic material
 * table above, and a tinted one picks the nearest of the six palette entries
 * by luminance-weighted RGB distance.
 */
inline uint32 PickModel(uint32 color, uint32 material)
{
	if (!RuleB(Custom, HeroicRobeColorMatch)) {
		return static_cast<uint32>(RuleI(Custom, HeroicRobeModel));
	}

	uint8 red   = static_cast<uint8>((color >> 16) & 0xFF);
	uint8 green = static_cast<uint8>((color >> 8) & 0xFF);
	uint8 blue  = static_cast<uint8>(color & 0xFF);

	// Untinted robes carry no colour information; use the classic robe
	// pattern's Heroic colour where we have one, otherwise the configured default.
	if (!red && !green && !blue) {
		if (IsRobeMaterial(material)) {
			return kMaterialModel[material - 10];
		}
		return static_cast<uint32>(RuleI(Custom, HeroicRobeModel));
	}

	uint32 best_model    = static_cast<uint32>(RuleI(Custom, HeroicRobeModel));
	uint32 best_distance = 0xFFFFFFFFu;

	for (const auto& entry : kPalette) {
		const int dr = static_cast<int>(red) - static_cast<int>(entry.red);
		const int dg = static_cast<int>(green) - static_cast<int>(entry.green);
		const int db = static_cast<int>(blue) - static_cast<int>(entry.blue);

		// Weighted to approximate luminance sensitivity.
		const uint32 distance = static_cast<uint32>((dr * dr * 30) + (dg * dg * 59) + (db * db * 11));

		if (distance < best_distance) {
			best_distance = distance;
			best_model    = entry.model;
		}
	}

	return best_model;
}

} // namespace HeroicRobe

#endif // HEROIC_ROBE_H
