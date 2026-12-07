// nms_guild_trophies.cpp -- RoF2 guild trophies. See nms_guild_trophies.h for the wire
// layouts and the v1/v2 split.

#include "nms_guild_trophies.h"

#include "client.h"
#include "entity.h"
#include "zonedb.h"

#include "../common/strings.h"

#include "fmt/format.h"

#include <cstring>
#include <string>
#include <vector>

namespace {

uint32_t ReadU32(const uint8_t *p)
{
	return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

void AppendU32(std::vector<uint8_t> &out, uint32_t v)
{
	for (unsigned shift = 0; shift < 32; shift += 8) {
		out.push_back(uint8_t(v >> shift));
	}
}

void QueueBytes(Client *c, EmuOpcode opcode, const std::vector<uint8_t> &bytes)
{
	EQApplicationPacket packet(opcode, bytes.size());
	if (!bytes.empty()) {
		std::memcpy(packet.pBuffer, bytes.data(), bytes.size());
	}
	c->QueuePacket(&packet);
}

struct GuildTrophyState {
	bool     exists      = false;
	bool     enabled     = false;
	uint32_t favor       = 0;
	uint32_t remaining_ms = 0;
	uint32_t ids[NmsGuildTrophies::kWireSlots]   = { NmsGuildTrophies::kEmptyBenefit, NmsGuildTrophies::kEmptyBenefit, NmsGuildTrophies::kEmptyBenefit, NmsGuildTrophies::kEmptyBenefit };
	uint32_t tiers[NmsGuildTrophies::kWireSlots] = { 0, 0, 0, 0 };
};

void LoadState(uint32_t guild_id, GuildTrophyState &state)
{
	state = GuildTrophyState{};

	auto guild = database.QueryDatabase(fmt::format(
		"SELECT favor FROM guilds WHERE id = {} LIMIT 1", guild_id
	));
	if (guild.Success() && guild.RowCount() && guild.begin()[0]) {
		state.favor  = Strings::ToUnsignedInt(guild.begin()[0]);
		state.exists = true;
	}

	auto row = database.QueryDatabase(fmt::format(
		"SELECT enabled, duration_ms, "
		"  COALESCE(GREATEST(TIMESTAMPDIFF(MICROSECOND, activated_at, NOW()) / 1000, 0), 0) "
		"FROM nms_guild_trophy_state WHERE guild_id = {} LIMIT 1",
		guild_id
	));

	if (row.Success() && row.RowCount()) {
		auto r          = row.begin();
		state.enabled   = Strings::ToUnsignedInt(r[0] ? r[0] : "0") != 0;
		const uint32_t duration = Strings::ToUnsignedInt(r[1] ? r[1] : "0");
		const uint32_t elapsed  = Strings::ToUnsignedInt(r[2] ? r[2] : "0");
		state.remaining_ms = duration > elapsed ? duration - elapsed : 0;
		if (!state.enabled) {
			state.remaining_ms = 0;
		}
	}

	auto sel = database.QueryDatabase(fmt::format(
		"SELECT slot, benefit_id, tier FROM nms_guild_trophy_selection WHERE guild_id = {} ORDER BY slot",
		guild_id
	));

	if (sel.Success()) {
		for (auto r = sel.begin(); r != sel.end(); ++r) {
			const uint32_t slot = Strings::ToUnsignedInt(r[0] ? r[0] : "0");
			if (slot >= NmsGuildTrophies::kWireSlots) {
				continue;
			}
			const uint32_t benefit = Strings::ToUnsignedInt(r[1] ? r[1] : "0");
			state.ids[slot]   = benefit ? benefit : NmsGuildTrophies::kEmptyBenefit;
			state.tiers[slot] = Strings::ToUnsignedInt(r[2] ? r[2] : "0");
		}
	}
}

bool IsGuildOfficer(Client *c, uint32_t guild_id)
{
	if (!c || !guild_id) {
		return false;
	}
	if (c->Admin() >= AccountStatus::GMAdmin) {
		return true;
	}
	auto row = database.QueryDatabase(fmt::format(
		"SELECT leader FROM guilds WHERE id = {} LIMIT 1", guild_id
	));
	if (!row.Success() || !row.RowCount() || !row.begin()[0]) {
		return false;
	}
	return Strings::ToUnsignedInt(row.begin()[0]) == c->CharacterID();
}

void SendAvailable(Client *c, uint32_t guild_id)
{
	std::vector<uint8_t> out;
	AppendU32(out, guild_id);

	auto benefits = database.QueryDatabase(
		"SELECT DISTINCT benefit_id FROM nms_guild_trophy_catalogue WHERE enabled = 1 ORDER BY benefit_id"
	);

	std::vector<uint32_t> ids;
	if (benefits.Success()) {
		for (auto r = benefits.begin(); r != benefits.end(); ++r) {
			ids.push_back(Strings::ToUnsignedInt(r[0] ? r[0] : "0"));
		}
	}

	AppendU32(out, static_cast<uint32_t>(ids.size()));
	for (const uint32_t id : ids) {
		AppendU32(out, id);
	}

	QueueBytes(c, OP_GuildTrophyAvailable, out);
}

void SendActive(Client *c, uint32_t guild_id, const GuildTrophyState &state)
{
	std::vector<uint8_t> out;
	AppendU32(out, 0);                       // opaque leading dword (unknown domain)
	AppendU32(out, state.favor);             // shared guild favour pool
	AppendU32(out, state.remaining_ms);      // millisecond countdown
	out.push_back(state.enabled ? 1 : 0);    // enabled byte
	for (int i = 0; i < 7; ++i) {
		out.push_back(0);                    // unobserved bytes 13..19
	}
	for (uint32_t i = 0; i < NmsGuildTrophies::kWireSlots; ++i) {
		AppendU32(out, state.ids[i]);
	}
	for (uint32_t i = 0; i < NmsGuildTrophies::kWireSlots; ++i) {
		AppendU32(out, state.tiers[i]);
	}

	QueueBytes(c, OP_GuildTrophyActive, out);
}

void Sync(Client *c)
{
	if (!c || !c->GuildID()) {
		return;
	}
	GuildTrophyState state;
	LoadState(c->GuildID(), state);
	SendAvailable(c, c->GuildID());
	SendActive(c, c->GuildID(), state);
}

} // namespace

namespace NmsGuildTrophies {

void ClientProcess(Client *c)
{
	if (!c || !c->Connected() || !c->GuildID()) {
		return;
	}
	if (c->m_guild_trophy_sent) {
		return;
	}
	Sync(c);
	c->m_guild_trophy_sent = true;
}

void Refresh(Client *c)
{
	Sync(c);
}

void RefreshGuild(uint32_t guild_id)
{
	if (!guild_id) {
		return;
	}
	GuildTrophyState state;
	LoadState(guild_id, state);

	for (auto &client : entity_list.GetClientList()) {
		Client *c = client.second;
		if (!c || !c->Connected() || c->GuildID() != guild_id) {
			continue;
		}
		SendAvailable(c, guild_id);
		SendActive(c, guild_id, state);
		c->m_guild_trophy_sent = true;
	}
}

bool HandleCommandAllowed(Client *c)
{
	return IsGuildOfficer(c, c ? c->GuildID() : 0);
}

void HandleCommand(Client *c, const Seperator *sep)
{
	if (!c) {
		return;
	}

	const uint32_t guild_id = c->GuildID();

	if (!guild_id) {
		c->Message(Chat::White, "[guildtrophy] you are not in a guild.");
		return;
	}

	const std::string op = sep->arg[2] ? sep->arg[2] : "";

	if (op.empty() || op == "show") {
		GuildTrophyState state;
		LoadState(guild_id, state);
		c->Message(Chat::White, fmt::format(
			"[guildtrophy] guild [{}]: favour [{}], enabled [{}], remaining [{}] ms.",
			guild_id, state.favor, state.enabled, state.remaining_ms
		).c_str());
		for (uint32_t i = 0; i < kWireSlots; ++i) {
			const uint32_t id = state.ids[i];
			c->Message(Chat::White, fmt::format(
				"  slot [{}]: benefit [{}] tier [{}]",
				i, id == kEmptyBenefit ? 0 : id, state.tiers[i]
			).c_str());
		}
		Refresh(c);
		return;
	}

	if (op == "optin") {
		if (!sep->IsNumber(3)) {
			c->Message(Chat::White, "[guildtrophy] optin <0|1>");
			return;
		}
		const uint32_t enabled = Strings::ToUnsignedInt(sep->arg[3]) ? 1 : 0;
		database.QueryDatabase(fmt::format(
			"INSERT INTO nms_guild_trophy_optin (character_id, enabled) VALUES ({}, {}) "
			"ON DUPLICATE KEY UPDATE enabled = VALUES(enabled), updated_at = CURRENT_TIMESTAMP",
			c->CharacterID(), enabled
		));
		c->Message(Chat::White, fmt::format("[guildtrophy] opt-in [{}].", enabled).c_str());
		return;
	}

	if (!IsGuildOfficer(c, guild_id)) {
		c->Message(Chat::White, "[guildtrophy] only the guild leader or a GM can change trophies.");
		return;
	}

	if (op == "on" || op == "off") {
		const bool enabled = op == "on";
		database.QueryDatabase(fmt::format(
			"INSERT INTO nms_guild_trophy_state (guild_id, enabled, activated_at, duration_ms) "
			"VALUES ({}, {}, NOW(), 0) "
			"ON DUPLICATE KEY UPDATE enabled = VALUES(enabled), activated_at = IF(VALUES(enabled), NOW(), NULL)",
			guild_id, enabled ? 1 : 0
		));
		RefreshGuild(guild_id);
		c->Message(Chat::White, fmt::format("[guildtrophy] enabled [{}].", enabled).c_str());
		return;
	}

	if (op == "favor" && sep->IsNumber(3)) {
		const uint32_t favor = Strings::ToUnsignedInt(sep->arg[3]);
		database.QueryDatabase(fmt::format("UPDATE guilds SET favor = {} WHERE id = {}", favor, guild_id));
		RefreshGuild(guild_id);
		c->Message(Chat::White, fmt::format("[guildtrophy] favour pool set to [{}].", favor).c_str());
		return;
	}

	if (op == "select" && sep->IsNumber(3) && sep->IsNumber(4)) {
		const uint32_t slot    = Strings::ToUnsignedInt(sep->arg[3]);
		const uint32_t benefit = Strings::ToUnsignedInt(sep->arg[4]);
		const uint32_t tier    = sep->IsNumber(5) ? Strings::ToUnsignedInt(sep->arg[5]) : 1;

		if (slot >= kWireSlots) {
			c->Message(Chat::White, "[guildtrophy] slot is 0-3.");
			return;
		}

		auto known = database.QueryDatabase(fmt::format(
			"SELECT 1 FROM nms_guild_trophy_catalogue WHERE benefit_id = {} AND tier = {} AND enabled = 1 LIMIT 1",
			benefit, tier
		));
		if (!known.Success() || !known.RowCount()) {
			c->Message(Chat::White, "[guildtrophy] no such benefit/tier in the catalogue.");
			return;
		}

		database.QueryDatabase(fmt::format(
			"INSERT INTO nms_guild_trophy_selection (guild_id, slot, benefit_id, tier) "
			"VALUES ({}, {}, {}, {}) "
			"ON DUPLICATE KEY UPDATE benefit_id = VALUES(benefit_id), tier = VALUES(tier)",
			guild_id, slot, benefit, tier
		));
		RefreshGuild(guild_id);
		c->Message(Chat::White, fmt::format(
			"[guildtrophy] slot [{}] = benefit [{}] tier [{}].", slot, benefit, tier
		).c_str());
		return;
	}

	if (op == "clear") {
		database.QueryDatabase(fmt::format("DELETE FROM nms_guild_trophy_selection WHERE guild_id = {}", guild_id));
		database.QueryDatabase(fmt::format("DELETE FROM nms_guild_trophy_state WHERE guild_id = {}", guild_id));
		RefreshGuild(guild_id);
		c->Message(Chat::White, "[guildtrophy] selections and state cleared.");
		return;
	}

	c->Message(Chat::White, "#housing guildtrophy show");
	c->Message(Chat::White, "#housing guildtrophy on | off");
	c->Message(Chat::White, "#housing guildtrophy select <slot 0-3> <benefit_id> [tier]");
	c->Message(Chat::White, "#housing guildtrophy favor <n>");
	c->Message(Chat::White, "#housing guildtrophy optin <0|1>");
	c->Message(Chat::White, "#housing guildtrophy clear");
}

} // namespace NmsGuildTrophies

// ---------------------------------------------------------------------------------------------
// Client handlers. Declared in client_packet.h and registered in client_packet.cpp; the guild
// is the only identity they trust (the client's guild id is server state, not packet data).
// ---------------------------------------------------------------------------------------------

void Client::Handle_OP_GuildTrophyToggle(const EQApplicationPacket *app)
{
	if (!GuildID() || app->size < 12) {
		return;
	}
	const bool enabled = (ReadU32(static_cast<const uint8_t *>(app->pBuffer)) & 1) != 0;
	if (!NmsGuildTrophies::HandleCommandAllowed(this)) {
		return;
	}
	database.QueryDatabase(fmt::format(
		"INSERT INTO nms_guild_trophy_state (guild_id, enabled, activated_at, duration_ms) "
		"VALUES ({}, {}, NOW(), 0) "
		"ON DUPLICATE KEY UPDATE enabled = VALUES(enabled), activated_at = IF(VALUES(enabled), NOW(), NULL)",
		GuildID(), enabled ? 1 : 0
	));
	NmsGuildTrophies::RefreshGuild(GuildID());
}

void Client::Handle_OP_GuildTrophySave(const EQApplicationPacket *app)
{
	if (!GuildID() || app->size < 52) {
		return;
	}
	const auto *buf = static_cast<const uint8_t *>(app->pBuffer);
	if (!NmsGuildTrophies::HandleCommandAllowed(this)) {
		return;
	}
	for (uint32_t slot = 0; slot < NmsGuildTrophies::kWireSlots; ++slot) {
		const uint32_t benefit = ReadU32(buf + 20 + slot * 4);
		const uint32_t tier    = ReadU32(buf + 36 + slot * 4);
		auto known = database.QueryDatabase(fmt::format(
			"SELECT 1 FROM nms_guild_trophy_catalogue WHERE benefit_id = {} AND tier = {} AND enabled = 1 LIMIT 1",
			benefit, tier
		));
		const bool valid = known.Success() && known.RowCount();
		if (!valid) {
			database.QueryDatabase(fmt::format(
				"DELETE FROM nms_guild_trophy_selection WHERE guild_id = {} AND slot = {}",
				GuildID(), slot
			));
			continue;
		}
		database.QueryDatabase(fmt::format(
			"INSERT INTO nms_guild_trophy_selection (guild_id, slot, benefit_id, tier) "
			"VALUES ({}, {}, {}, {}) ON DUPLICATE KEY UPDATE benefit_id = VALUES(benefit_id), tier = VALUES(tier)",
			GuildID(), slot, benefit, tier
		));
	}
	NmsGuildTrophies::RefreshGuild(GuildID());
}

void Client::Handle_OP_GuildTrophyOptIn(const EQApplicationPacket *app)
{
	if (!GuildID() || app->size < 8) {
		return;
	}
	const uint32_t enabled = (ReadU32(static_cast<const uint8_t *>(app->pBuffer) + 4) != 0) ? 1 : 0;
	database.QueryDatabase(fmt::format(
		"INSERT INTO nms_guild_trophy_optin (character_id, enabled) VALUES ({}, {}) "
		"ON DUPLICATE KEY UPDATE enabled = VALUES(enabled), updated_at = CURRENT_TIMESTAMP",
		CharacterID(), enabled
	));
	NmsGuildTrophies::Refresh(this);
}

void Client::Handle_OP_GuildTrophyModify(const EQApplicationPacket *app)
{
	if (!GuildID() || !NmsGuildTrophies::HandleCommandAllowed(this)) {
		return;
	}
	// The client consumes a one-byte acknowledgement; the recovered original frame length is
	// unknown, and this is the overlays' consumer-covered choice.
	const uint8_t ack = 1;
	EQApplicationPacket out(OP_GuildTrophyModify, 1);
	out.pBuffer[0] = ack;
	QueuePacket(&out);
}
