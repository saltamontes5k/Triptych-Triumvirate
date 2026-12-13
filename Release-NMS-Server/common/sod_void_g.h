#pragma once

#include <array>
#include <cstdint>

namespace SodProgression {

inline constexpr uint32_t StardouserTask = 304126030;
inline constexpr uint32_t StardouserTemplate = 921195;
inline constexpr int StardouserVersion = 38;
inline constexpr uint32_t KorafaxRaidTemplate = 921196;
inline constexpr uint32_t TowerRaidTemplate = 921197;
inline constexpr int DiscordRaidVersion = 41;
inline constexpr uint32_t TowerKey = 88343;
inline constexpr uint32_t BrektEvent = 304127029;
inline constexpr uint32_t DiscordZone = 470;
inline constexpr uint32_t TowerZone = 471;
inline constexpr uint32_t VoidGZone = 465;
inline constexpr auto KorafaxRaidName = "Korafax, Home of the Riders";
inline constexpr auto TowerRaidName = "Citadel of the Worldslayer";
inline constexpr std::array<uint32_t, 3> KorafaxRaidEvents{{304127020,304127021,304127022}};

constexpr bool IsVoidGRaidTemplate(uint32_t id)
{
	return id == KorafaxRaidTemplate || id == TowerRaidTemplate;
}
constexpr bool IsVoidGRaidZone(uint32_t zone, int version)
{
	return version == DiscordRaidVersion && (zone == DiscordZone || zone == TowerZone);
}

} // namespace SodProgression
