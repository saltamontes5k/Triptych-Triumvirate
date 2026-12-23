#pragma once

#include <cstdint>

namespace UnderfootBrellRaid {

inline constexpr uint32_t Coin = 88391;
inline constexpr uint32_t Undying = 304131105;
inline constexpr char UndyingRune[] = "underfoot_undying_rune";
inline constexpr int CoinEffect = 7651;
inline constexpr int Version = 31;
inline constexpr uint32_t Foundation = 486;
inline constexpr char Marker[] = "underfoot_brell_victory";
inline constexpr char Masked[] = "Masked Invaders";
inline constexpr uint32_t Emblem = 88392;
inline constexpr uint32_t MaskedGreken = 304132108;
inline constexpr int EmblemEffect = 7652;
inline constexpr uint32_t Underquarry = 482;
inline constexpr uint32_t Arthicrex = 485;
inline constexpr uint32_t LichenCreep = 487;
inline constexpr char EmblemMarker[] = "underfoot_emblem_victory";
inline constexpr char Brath[] = "The Wrath of Brath";
inline constexpr char Hive[] = "Cliknar Hive Guardians";
inline constexpr char Cunning[] = "A Cunning Plan";

inline constexpr uint32_t Amulet = 88393;
inline constexpr int AmuletEffect = 7653;
inline constexpr uint32_t FungalForest = 481;
inline constexpr uint32_t Temple = 490;
inline constexpr int AudienceVersion = 32;
inline constexpr uint32_t Convorteum = 491;
inline constexpr int ConvorteumRaidVersion = 31;
inline constexpr char AmuletMarker[] = "underfoot_amulet_victory";
inline constexpr char Corruption[] = "The Fungal Corruption";
inline constexpr char Trials[] = "Brell's Trials";
inline constexpr char Audience[] = "An Audience with Brell Serilis";
inline constexpr char ConvorteumRaid[] = "Convorteum Raid Vestibule";

inline constexpr bool IsKey(uint32_t item)
{
	return item == Coin || item == Emblem || item == Amulet;
}

inline constexpr bool IsKeyEffect(int effect)
{
	return effect == CoinEffect || effect == EmblemEffect || effect == AmuletEffect;
}

inline constexpr const char *KeyedRaid(uint32_t zone, int version)
{
	if (zone == Temple && version == AudienceVersion) {
		return Audience;
	}
	if (zone == Convorteum && version == ConvorteumRaidVersion) {
		return ConvorteumRaid;
	}
	if (version != Version) {
		return nullptr;
	}
	switch (zone) {
	case Underquarry: return Brath;
	case Arthicrex: return Hive;
	case Foundation: return Masked;
	case LichenCreep: return Cunning;
	case FungalForest: return Corruption;
	case Temple: return Trials;
	default: return nullptr;
	}
}

} // namespace UnderfootBrellRaid
