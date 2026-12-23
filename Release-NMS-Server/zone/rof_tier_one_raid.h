#ifndef EQEMU_ZONE_ROF_TIER_ONE_RAID_H
#define EQEMU_ZONE_ROF_TIER_ONE_RAID_H

#include <array>
#include <cstdint>

namespace RofTierOneRaid {

struct Cache {
	uint32_t npc_type;
	uint32_t template_id;
	uint32_t zone_id;
	const char *name;
	int version = 31;
	uint32_t event_id = 0;
	const char *loot_event = "Victory";
	uint8_t tier = 2;
	bool shawl_cache = false;
	bool corrupted_tov = false;
	bool sod_void_g = false;

	constexpr const char *EventTable() const
	{
		if (tier == 8) {
			return "underfoot_amulet_raid_events";
		}
		if (tier == 7) {
			return "underfoot_emblem_raid_events";
		}
		if (tier == 6) {
			return "underfoot_brell_raid_events";
		}
		if (sod_void_g) {
			return "sod_void_g_raid_events";
		}
		if (corrupted_tov) {
			return "rof_corrupted_tov_raid_events";
		}
		return tier == 3 ? "rof_tier_three_raid_events" : "rof_tier_two_raid_events";
	}

	constexpr const char *VictoryTable() const
	{
		if (tier == 8) {
			return "underfoot_amulet_raid_victories";
		}
		if (tier == 7) {
			return "underfoot_emblem_raid_victories";
		}
		if (tier == 6) {
			return "underfoot_brell_raid_victories";
		}
		if (sod_void_g) {
			return "sod_void_g_raid_victories";
		}
		if (corrupted_tov) {
			return "rof_corrupted_tov_raid_victories";
		}
		return tier == 3 ? "rof_tier_three_raid_victories" : "rof_tier_two_raid_victories";
	}

	constexpr const char *CacheField() const
	{
		return shawl_cache ? "shawl_cache_opened" : "cache_opened";
	}
};

inline constexpr int ZoneVersion = 31;
inline constexpr const char *CacheLootEvent = "Victory";

// EQS: the legitimate cache-open path (HandleLDoNOpen) must be allowed to destroy
// the cache NPC; ordinary combat must not kill a RoF/Underfoot raid cache.
inline bool &CacheOpenAllowed()
{
	static thread_local bool allowed = false;
	return allowed;
}

struct ScopedCacheOpen {
	bool previous;
	explicit ScopedCacheOpen(bool allowed = true) : previous(CacheOpenAllowed()) { CacheOpenAllowed() = allowed; }
	~ScopedCacheOpen() { CacheOpenAllowed() = previous; }
	ScopedCacheOpen(const ScopedCacheOpen &) = delete;
	ScopedCacheOpen &operator=(const ScopedCacheOpen &) = delete;
};

inline constexpr std::array<Cache, 49> Caches{{
	{304121103, 921100, 752, "High Priest Syltetzalvek"},
	{304121123, 921101, 754, "The Madness of King Tormax"},
	{304121143, 921102, 756, "Danela's Stand"},
	{304121163, 921103, 755, "Zeixshi-Kar's Shard"},
	{304122103, 921120, 757, "A Feast for Zalikor", 31, 304122001, "A Feast for Zalikor Victory"},
	{304122115, 921121, 757, "Velishan's Revenge", 32, 304122002, "Velishan's Revenge Victory"},
	{304122127, 921122, 758, "Heart of the Oak", 31, 304122003, "Heart of the Oak Victory"},
	{304122139, 921123, 759, "Grelleth, Her Majesty the Queen", 31, 304122004, "Grelleth, Her Majesty the Queen Victory"},
	{304122151, 921124, 760, "A Matter of Life and Death", 31, 304122005, "A Matter of Life and Death Victory"},
	{304122163, 921125, 753, "Valley of King Xorbb", 31, 304122006, "Guardian of the Gate Victory"},
	{304122175, 921125, 753, "Valley of King Xorbb", 31, 304122007, "Yymp the Infernal Victory"},
	{304122187, 921125, 753, "Valley of King Xorbb", 31, 304122008, "The Return of King Xorbb Victory"},
	{304123103, 921140, 763, "Champions of the People", 31, 304123001, "Champions of the People Victory", 3},
	{304123123, 921141, 764, "Dispelling the Shadows", 31, 304123002, "Dispelling the Shadows Victory", 3},
	{304123125, 921141, 764, "Dispelling the Shadows", 31, 304123002, "Dispelling the Shadows Victory", 3, true},
	{304125103, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125001, "Aaryonar Victory", 0, false, true},
	{304125108, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125002, "Cekenar Victory", 0, false, true},
	{304125113, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125003, "Dagarn the Destroyer Victory", 0, false, true},
	{304125118, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125004, "Jorlleag Victory", 0, false, true},
	{304125123, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125005, "Lady Mirenilla Victory", 0, false, true},
	{304125128, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125006, "Lady Nevederia Victory", 0, false, true},
	{304125133, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125007, "Lord Feshlak Victory", 0, false, true},
	{304125138, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125008, "Lord Koi`Doken Victory", 0, false, true},
	{304125143, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125009, "Lord Kreizenn Victory", 0, false, true},
	{304125148, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125010, "Lord Vyemm Victory", 0, false, true},
	{304125153, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125011, "Sevalak Victory", 0, false, true},
	{304125158, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125012, "Zlexak Victory", 0, false, true},
	{304125163, 921180, 124, "Corrupted Temple of Veeshan", 31, 304125013, "Vulak`Aerr Victory", 0, false, true},
	{304126143, 921196, 470, "Korafax, Home of the Riders", 41, 304127020, "Pallorax Victory", 0, false, false, true},
	{304126148, 921196, 470, "Korafax, Home of the Riders", 41, 304127021, "Mindshear Avatar Victory", 0, false, false, true},
	{304126153, 921196, 470, "Korafax, Home of the Riders", 41, 304127022, "Venom Lord Ksathrax Victory", 0, false, false, true},
	{304126158, 921197, 471, "Citadel of the Worldslayer", 41, 304127023, "Mindblight Victory", 0, false, false, true},
	{304126163, 921197, 471, "Citadel of the Worldslayer", 41, 304127024, "Trophy Room Victory", 0, false, false, true},
	{304126168, 921197, 471, "Citadel of the Worldslayer", 41, 304127025, "Stasis Victory", 0, false, false, true},
	{304126173, 921197, 471, "Citadel of the Worldslayer", 41, 304127026, "Scrying Victory", 0, false, false, true},
	{304126178, 921197, 471, "Citadel of the Worldslayer", 41, 304127027, "Sacrifice Victory", 0, false, false, true},
	{304126183, 921197, 471, "Citadel of the Worldslayer", 41, 304127028, "Overlord Muram Victory", 0, false, false, true},
	{304126188, 921197, 471, "Citadel of the Worldslayer", 41, 304127029, "Edge of Destruction Victory", 0, false, false, true},
	{304131104, 921210, 480, "Fippy's Revenge", 31, 304131001, "Victory", 6},
	{304131118, 921211, 488, "The Unburrowing", 31, 304131002, "Victory", 6},
	{304131123, 921212, 483, "The Beast Below", 31, 304131003, "Victory", 6},
	{304132119, 921213, 486, "Masked Invaders", 31, 304132001, "Masked Invaders Victory", 7},
	{304132139, 921214, 482, "The Wrath of Brath", 31, 304132002, "The Wrath of Brath Victory", 7},
	{304132159, 921215, 485, "Cliknar Hive Guardians", 31, 304132003, "Cliknar Hive Guardians Victory", 7},
	{304132179, 921215, 485, "Cliknar Hive Guardians", 31, 304132004, "The Cliknar Queen Victory", 7},
	{304133119, 921216, 487, "A Cunning Plan", 31, 304133001, "A Cunning Plan Victory", 8},
	{304133139, 921217, 481, "The Fungal Corruption", 31, 304133002, "The Fungal Corruption Victory", 8},
	{304133159, 921218, 490, "Brell's Trials", 31, 304133003, "Trial of Deconstruction Victory", 8},
	{304133179, 921218, 490, "Brell's Trials", 31, 304133004, "Trial of Creation Victory", 8},
}};

inline const Cache *FindHigherTierEvent(uint32_t event_id, uint8_t tier)
{
	for (const auto &cache : Caches) {
		if (!cache.corrupted_tov && !cache.sod_void_g && cache.event_id && cache.event_id == event_id && cache.tier == tier) {
			return &cache;
		}
	}
	return nullptr;
}

inline const Cache *FindCache(uint32_t npc_type)
{
	for (const auto &cache : Caches) {
		if (cache.npc_type == npc_type) {
			return &cache;
		}
	}
	return nullptr;
}

} // namespace RofTierOneRaid

#endif
