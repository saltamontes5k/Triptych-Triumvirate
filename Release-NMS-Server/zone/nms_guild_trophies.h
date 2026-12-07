// nms_guild_trophies.h -- RoF2 guild trophies (guild-scoped, four selection slots).
//
// The RoF2 guild trophy window mirrors the personal trophy window but belongs to the guild:
// members with permission pick up to four benefit/tier pairs, toggle them active, and every
// member opts in to the effect. Wire layouts are the recovered ones from
// nightstalker6669/EQEmu rof2-integration (protocol/recovered-layouts.json):
//
//   0x7db5 OP_GuildTrophyAvailable S2C  u32 guild, u32 count, u32 benefit_ids[]
//   0x7dd2 OP_GuildTrophyActive    S2C  52 bytes: u32 0; u32 favour; u32 remaining_ms;
//                                       u8 enabled; 7 opaque; u32 ids[4]@20; u32 tiers[4]@36
//   0x039d OP_GuildTrophyToggle    C2S  12 bytes: u32 enabled@0
//   0x7c1d OP_GuildTrophySave      C2S  68 bytes: u32 ids[4]@20, u32 tiers[4]@36
//   0x02bc OP_GuildTrophyOptIn     C2S  80 bytes: u32 guild@0, u32 enabled@4, name[64]@8
//   0x7a41 OP_GuildTrophyModify    C2S  80 bytes; S2C one-byte ack
//
// v1 (this batch) is wire + persistence + display: selections and the enabled flag survive
// relog, the window shows the guild's favour pool and countdown, and mutations are limited to
// the guild leader (or a GM). Applying the benefit stat items to members is v2 -- only 31 of
// the 75 catalogue stat items exist in this database, and the catalogue itself is a candidate
// reconstruction, so effects wait for completed content.

#pragma once

#include <cstdint>

class Client;
class Seperator;

namespace NmsGuildTrophies {

inline constexpr uint32_t kWireSlots    = 4;
inline constexpr uint32_t kEmptyBenefit = 0xFFFFFFFFu;

// Per-client tick, riding HousingClientProcess: sends the guild trophy view once per zone.
void ClientProcess(Client *c);

// Reload and resend the available + active snapshots.
void Refresh(Client *c);

// Broadcast the active snapshot to every member of the guild who is in this zone.
void RefreshGuild(uint32_t guild_id);

// Leader-or-GM gate shared by the client handlers and the command.
bool HandleCommandAllowed(Client *c);

// #housing guildtrophy ...
void HandleCommand(Client *c, const Seperator *sep);

} // namespace NmsGuildTrophies
