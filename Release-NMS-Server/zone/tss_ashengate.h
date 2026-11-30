#pragma once

// EQS-native support for the fork's detailed Ashengate expansion.
//
// The fork's Ashengate native layer is written against its inventory custody/lease
// subsystem (original_trade_*, kithicor_poison_trade, inventory projections), which
// EQS does not have. This header implements only the four checks/commits the staged
// Ashengate Lua actually calls, using stock faction / inventory / task primitives:
//   HasAshengateFaction, HasAshengateVergalidMark,
//   ReconcileAshengateGive, CommitAshengateSabotage.
// The mark-loot and incubator-capture flows are handled in Lua (global spell 9163);
// the full custody escrow is intentionally not ported.

#include <array>
#include <charconv>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <fmt/format.h>

#include "client.h"
#include "zonedb.h"
#include "../common/faction.h"
#include "../common/item_instance.h"
#include "../common/ruletypes.h"
#include "../common/shared_task_admission.h"

namespace TssAshengate {

inline constexpr uint32_t ZoneID = 406;
inline constexpr uint32_t Mark = 87292;
inline constexpr uint32_t Incubator = 87185;
inline constexpr uint32_t Captured = 87187;
inline constexpr uint32_t Gland = 52610;
inline constexpr uint32_t Diamond = 87188;
inline constexpr uint32_t Explosives = 87199;
inline constexpr uint32_t Children = 920370; // west cycle task: hatch/capture drakes
inline constexpr uint32_t Pressure = 920372; // west cycle task: Gland + Diamond
inline constexpr uint32_t Sabotage = 920367; // east cycle task: sabotage site

struct Wing
{
	uint32_t version;
	int32_t faction;
	const char* name;
	uint32_t side_task;
	uint32_t contact;
	uint32_t placement;
};

inline constexpr std::array Wings{
	Wing{20, 1135, "Ashengate East", 920362, 405092, 113693},
	Wing{21, 1134, "Ashengate West", 920363, 405153, 113940}
};

inline const Wing* FindWing(uint32_t version)
{
	for (const auto& wing : Wings) {
		if (wing.version == version) {
			return &wing;
		}
	}
	return nullptr;
}

inline bool FindInventory(Client& client, uint32_t item_id, int want, std::vector<int16>& slots)
{
	slots.clear();
	auto& inv = client.GetInv();
	for (int16 slot = EQ::invslot::POSSESSIONS_BEGIN; slot <= EQ::invslot::POSSESSIONS_END; ++slot) {
		auto* inst = inv.GetItem(slot);
		if (inst && inst->GetID() == item_id) {
			slots.push_back(slot);
			if (static_cast<int>(slots.size()) >= want) {
				return true;
			}
		}
	}
	for (int16 slot = EQ::invslot::BANK_BEGIN; slot <= EQ::invslot::BANK_END; ++slot) {
		auto* inst = inv.GetItem(slot);
		if (inst && inst->GetID() == item_id) {
			slots.push_back(slot);
			if (static_cast<int>(slots.size()) >= want) {
				return true;
			}
		}
	}
	return static_cast<int>(slots.size()) >= want;
}

inline bool HasFaction(Client& client, uint32_t version, bool kindly)
{
	const Wing* wing = nullptr;
	for (const auto& w : Wings) {
		if (w.version == version) {
			wing = &w;
		}
	}
	if (!wing || client.IsSpiritShrouded()) {
		return false;
	}

	auto rows = database.QueryDatabase(fmt::format(
		"SELECT current_value FROM faction_values WHERE char_id={} AND faction_id={} AND temp=0",
		client.CharacterID(), wing->faction));
	if (!rows.Success() || rows.RowCount() > 1) {
		return false;
	}

	int32_t standing = 0;
	if (rows.RowCount()) {
		const char* value = rows.begin()[0];
		if (!value || !*value) {
			return false;
		}
		int32_t parsed = 0;
		const auto* end = value + std::strlen(value);
		const auto result = std::from_chars(value, end, parsed);
		if (result.ec != std::errc{} || result.ptr != end) {
			return false;
		}
		standing = parsed;
	}

	FactionMods mods{};
	if (!content_db.GetFactionData(&mods, client.GetBaseClass(), client.GetBaseRace(), client.GetDeity(), wing->faction)) {
		return false;
	}

	const int32_t value = standing + mods.base + mods.class_mod + mods.race_mod + mods.deity_mod;
	return value >= (kindly ? RuleI(Faction, KindlyFactionMinimum) : RuleI(Faction, AllyFactionMinimum));
}

inline std::optional<int32_t> SignedNumber(const char* value)
{
	if (!value) {
		return std::nullopt;
	}
	const std::string_view text(value);
	int32_t result{};
	const auto parsed = std::from_chars(text.data(), text.data() + text.size(), result);
	return parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size()
		? std::optional(result)
		: std::nullopt;
}

inline bool FactionMeets(const Wing& wing, int32_t standing, uint32_t class_id, uint32_t race,
	uint32_t deity, bool kindly)
{
	FactionMods fixed{};
	if (!content_db.GetFactionData(&fixed, class_id, race, deity, wing.faction)) {
		return false;
	}
	const auto value = standing + fixed.base + fixed.class_mod + fixed.race_mod + fixed.deity_mod;
	return value >= (kindly ? RuleI(Faction, KindlyFactionMinimum) : RuleI(Faction, AllyFactionMinimum));
}

inline bool HasMark(Client& client)
{
	if (client.IsSpiritShrouded()) {
		return false;
	}
	auto rows = database.QueryDatabase(fmt::format(
		"SELECT 1 FROM tss_ashengate_marks WHERE character_id={} AND consumed_at>0",
		client.CharacterID()));
	return rows.Success() && rows.RowCount() == 1;
}

// Wing admission, ported from the fork's CanRequest/CanEnter so the Lua-side
// request gates are backed by native checks at expedition-create and zone-in.
inline constexpr char VergalidWon[] =
	"EXISTS(SELECT 1 FROM completed_shared_tasks t "
	"JOIN completed_shared_task_members m ON m.shared_task_id=t.id "
	"JOIN completed_shared_task_activity_state a ON a.shared_task_id=t.id "
	"WHERE t.task_id=920361 AND t.completion_time IS NOT NULL AND m.character_id=c.id "
	"AND a.activity_id=4 AND a.done_count=1 AND a.completed_time IS NOT NULL)";
inline constexpr char MarkConsumed[] =
	"EXISTS(SELECT 1 FROM tss_ashengate_marks mark WHERE mark.character_id=c.id AND mark.consumed_at>0)";

inline bool CanRequest(Client& client, const Wing& wing)
{
	if (!zone || zone->GetZoneID() != 405 || zone->GetInstanceVersion() != 0 ||
		zone->GetInstanceID() || client.IsSpiritShrouded()) {
		return false;
	}
	auto* target = client.GetTarget();
	if (!target || !target->IsNPC()) {
		return false;
	}
	auto* contact = target->CastToNPC();
	if (contact->GetNPCTypeID() != wing.contact || contact->GetSpawnPointID() != wing.placement) {
		return false;
	}
	for (uint32_t task = 3040702; task <= 3040705; ++task) {
		if (!client.IsTaskCompleted(task)) {
			return false;
		}
	}
	if (!client.IsTaskCompleted(wing.side_task) || !HasFaction(client, wing.version, false)) {
		return false;
	}
	auto rows = database.QueryDatabase(fmt::format(
		"SELECT c.id FROM character_data c WHERE c.id={} AND ({} OR {}) "
		"AND EXISTS(SELECT 1 FROM completed_shared_tasks t JOIN completed_shared_task_members m "
		"ON m.shared_task_id=t.id WHERE t.task_id=920360 AND t.completion_time IS NOT NULL "
		"AND m.character_id=c.id)", client.CharacterID(), VergalidWon, MarkConsumed));
	return rows.Success() && rows.RowCount() == 1;
}

inline bool CanEnter(Client& client, const Wing& wing, uint32_t instance)
{
	if (!instance || client.IsSpiritShrouded()) {
		return false;
	}
	auto rows = database.QueryDatabase(fmt::format(
		"SELECT d.uuid,m.character_id,c.level,c.class,c.race,c.deity,COALESCE(f.current_value,0),"
		"({} OR {}),ip.charid FROM instance_list i "
		"JOIN dynamic_zones d ON d.instance_id=i.id "
		"JOIN dynamic_zone_members m ON m.dynamic_zone_id=d.id "
		"LEFT JOIN instance_list_player ip ON ip.id=i.id AND ip.charid=m.character_id "
		"LEFT JOIN character_data c ON c.id=m.character_id "
		"LEFT JOIN faction_values f ON f.char_id=c.id AND f.faction_id={} AND f.temp=0 "
		"WHERE i.id={} AND i.zone=406 AND i.version={} AND i.expire_at>UNIX_TIMESTAMP() "
		"AND d.type={} AND BINARY d.name='{}' ORDER BY m.character_id",
		VergalidWon, MarkConsumed, wing.faction, instance, wing.version,
		static_cast<uint32_t>(DynamicZoneType::Expedition), wing.name));
	if (!rows.Success() || !rows.RowCount() || rows.RowCount() > 54) {
		return false;
	}

	using SharedTaskAdmission::Number;
	uint32_t qualified = 0;
	uint64_t previous = 0;
	bool present = false;
	bool independent = false;
	for (auto row = rows.begin(); row != rows.end(); ++row) {
		const auto id = Number(row[1]);
		const auto level = Number(row[2]);
		const auto class_id = Number(row[3]);
		const auto race = Number(row[4]);
		const auto deity = Number(row[5]);
		const auto standing = SignedNumber(row[6]);
		const auto equivalent = Number(row[7]);
		if (!row[0] || std::string_view(row[0]).size() != 36 || !id || *id <= previous ||
			Number(row[8]) != id || !level || !*level || !class_id || !race || !deity ||
			!standing || !equivalent || *equivalent > 1) {
			return false;
		}
		previous = *id;
		const auto can_attend = *level >= 74 || (*equivalent && FactionMeets(wing, *standing,
			static_cast<uint32_t>(*class_id), static_cast<uint32_t>(*race), static_cast<uint32_t>(*deity), false));
		if (can_attend) {
			++qualified;
		}
		if (*id == client.CharacterID()) {
			present = true;
			independent = can_attend;
		}
	}
	return present && (independent || 100 * qualified >= 85 * rows.RowCount());
}

// Consume an earned Mark of Vergalid: validate the looted item's stamp, record the
// per-character mark ledger row, then debit the item. Replaces the fork's custody
// writer (mark_loot/mark_use) with a single validated task-side receipt.
inline bool ConsumeMark(Client& client, int16 slot)
{
	auto* inst = client.GetInv().GetItem(slot);
	if (!inst || inst->GetID() != Mark) {
		return false;
	}
	const auto owner = inst->GetCustomData("tss_mark_owner");
	const auto event_text = inst->GetCustomData("tss_mark_event");
	const auto uuid = inst->GetCustomData("tss_mark_dz");
	const auto instance_text = inst->GetCustomData("tss_mark_inst");
	if (owner != std::to_string(client.CharacterID()) || uuid.size() != 36) {
		return false;
	}
	int32_t event_id = 0;
	int32_t instance = 0;
	{
		const auto a = std::from_chars(event_text.c_str(), event_text.c_str() + event_text.size(), event_id);
		const auto b = std::from_chars(instance_text.c_str(), instance_text.c_str() + instance_text.size(), instance);
		if (a.ec != std::errc{} || a.ptr != event_text.c_str() + event_text.size() ||
			b.ec != std::errc{} || b.ptr != instance_text.c_str() + instance_text.size()) {
			return false;
		}
	}
	if (event_id < 1 || event_id > 6 || instance <= 0) {
		return false;
	}

	auto existing = database.QueryDatabase(fmt::format(
		"SELECT 1 FROM tss_ashengate_marks WHERE character_id={}", client.CharacterID()));
	if (!existing.Success()) {
		return false;
	}
	if (!existing.RowCount()) {
		char token[65];
		std::snprintf(token, sizeof(token), "%016llx%08x%08x%08x",
			static_cast<unsigned long long>(std::time(nullptr)), client.CharacterID(),
			static_cast<unsigned>(event_id), static_cast<unsigned>(instance));
		database.QueryDatabase(fmt::format(
			"INSERT INTO tss_ashengate_marks(character_id,source_token,dz_uuid,instance_id,event_id,consumed_at) "
			"VALUES ({},'{}','{}',{},{},UNIX_TIMESTAMP())",
			client.CharacterID(), token, uuid, instance, event_id));
		client.Message(Chat::White, "You have received the Mark of Vergalid's Ashengate recognition.");
	}
	client.DeleteItemInInventory(slot, 1, true, true);
	return true;
}
// EQS-native replacement for the Lua qualified_request() chain, which relied on the
// Lua prepared-statement helper that fails in this build. Mirrors the fork checks:
// level, Zheren chain, the wing side task, faction, Vergalid's End completion (or a
// consumed Mark) and Kellak completion.
inline bool Qualified(Client& client, uint32_t version)
{
	const Wing* wing = FindWing(version);
	if (!wing || client.GetLevel() < 75 || client.IsSpiritShrouded()) return false;
	for (uint32_t task = 3040702; task <= 3040705; ++task) {
		if (!client.IsTaskCompleted(task)) return false;
	}
	if (!client.IsTaskCompleted(wing->side_task) || !HasFaction(client, wing->version, false)) return false;
	auto kellak = database.QueryDatabase(fmt::format(
		"SELECT 1 FROM completed_shared_tasks t "
		"JOIN completed_shared_task_members m ON m.shared_task_id=t.id "
		"JOIN completed_shared_task_activity_state a ON a.shared_task_id=t.id "
		"WHERE m.character_id={} AND t.task_id=920360 AND a.activity_id=1 AND a.done_count=1 "
		"AND t.completion_time IS NOT NULL LIMIT 1", client.CharacterID()));
	if (!kellak.Success() || kellak.RowCount() != 1) return false;
	auto end = database.QueryDatabase(fmt::format(
		"SELECT 1 FROM completed_shared_tasks t "
		"JOIN completed_shared_task_members m ON m.shared_task_id=t.id "
		"JOIN completed_shared_task_activity_state a ON a.shared_task_id=t.id "
		"WHERE m.character_id={} AND t.task_id=920361 AND a.activity_id=4 AND a.done_count=1 "
		"AND t.completion_time IS NOT NULL LIMIT 1", client.CharacterID()));
	const bool won = end.Success() && end.RowCount() == 1;
	if (!won && !HasMark(client)) return false;
	return true;
}

// The fork settles hand-ins through its trade-custody journal. The EQS-native
// equivalent pays the two west-cycle delivery tasks directly from carried items
// when the player hails the contact (called from rof2_tss_ashengate_contacts.lua).
inline bool ReconcileGive(Client& client)
{
	std::vector<int16> slots;

	if (client.IsTaskActive(Children) && client.IsTaskActivityActive(Children, 2) &&
		FindInventory(client, Captured, 4, slots)) {
		for (auto slot : slots) {
			client.DeleteItemInInventory(slot, 1, true, true);
		}
		client.UpdateTaskActivity(Children, 2, 4);
	}

	if (client.IsTaskActive(Pressure)) {
		std::vector<int16> gland;
		std::vector<int16> diamond;
		if (FindInventory(client, Gland, 1, gland) && client.IsTaskActivityActive(Pressure, 2)) {
			client.DeleteItemInInventory(gland.front(), 1, true, true);
			client.UpdateTaskActivity(Pressure, 2, 1);
		}
		if (FindInventory(client, Diamond, 1, diamond) && client.IsTaskActivityActive(Pressure, 3)) {
			client.DeleteItemInInventory(diamond.front(), 1, true, true);
			client.UpdateTaskActivity(Pressure, 3, 1);
		}
	}

	return true;
}

// Called while the player stands at the sabotage crystal with activity 4 active.
// Consumes the assembled satchel and records the public action, replacing the
// fork's custody writer with a plain task-state + receipt write.
inline bool CommitSabotage(Client& client)
{
	if (!client.IsTaskActive(Sabotage) || !client.IsTaskActivityActive(Sabotage, 4)) {
		return false;
	}

	std::vector<int16> slots;
	if (!FindInventory(client, Explosives, 1, slots)) {
		return false;
	}

	auto rows = database.QueryDatabase(fmt::format(
		"SELECT acceptedtime FROM character_tasks WHERE charid={} AND taskid={} "
		"AND acceptedtime>0 AND was_rewarded=0",
		client.CharacterID(), Sabotage));
	if (!rows.Success() || rows.RowCount() != 1) {
		return false;
	}
	const char* accepted_text = rows.begin()[0];
	if (!accepted_text || !*accepted_text) {
		return false;
	}
	uint64_t accepted = 0;
	{
		const auto result = std::from_chars(accepted_text, accepted_text + std::strlen(accepted_text), accepted);
		if (result.ec != std::errc{}) {
			return false;
		}
	}

	auto* item = client.GetInv().GetItem(slots.front());
	const int32_t serial = item ? item->GetSerialNumber() : 0;
	client.DeleteItemInInventory(slots.front(), 1, true, true);

	char token[65];
	std::snprintf(token, sizeof(token), "%016llx%08x%08x%08x",
		static_cast<unsigned long long>(std::time(nullptr)),
		client.CharacterID(), static_cast<unsigned>(serial), static_cast<unsigned>(accepted));
	database.QueryDatabase(fmt::format(
		"INSERT INTO tss_ashengate_public_actions"
		"(source_token,activity_id,character_id,task_id,accepted_time,placement_id,item_guid,recorded_at) "
		"VALUES ('{}',4,{},{},{},0,{},UNIX_TIMESTAMP())",
		token, client.CharacterID(), Sabotage, accepted, serial));

	client.UpdateTaskActivity(Sabotage, 4, 1);
	client.SpellFinished(2490, nullptr, EQ::spells::CastingSlot::Item, 0);
	return true;
}

} // namespace TssAshengate
