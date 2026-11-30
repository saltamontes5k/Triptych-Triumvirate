#include "nms_tome_hoard.h"

#include "../common/global_define.h"
#include "../common/eqemu_logsys.h"
#include "../common/eq_constants.h"
#include "../common/emu_constants.h"
#include "../common/features.h"
#include "../common/rulesys.h"
#include "../common/strings.h"
#include "../common/item_instance.h"
#include "../common/item_data.h"
#include "client.h"
#include "nms_vault.h"
#include "zonedb.h"

#include <fmt/format.h>
#include <algorithm>
#include <unordered_set>
#include <vector>

extern ZoneDatabase database;

namespace {
	bool tables_checked = false;
	bool tables_ready   = false;

	// The droppable-tome id set: one walk of the in-memory item table, cached for the life of the
	// zone process. Ids only, never ItemData* - a shared-memory item reload re-points the item hash
	// and a held pointer would dangle.
	bool tomes_loaded = false;
	bool tomes_ready  = false;
	std::string tomes_rule;   // the Custom:TomeHoardTiers value the set was built from
	std::unordered_set<uint32> tome_ids;

	std::string SanitizeField(const std::string &in)
	{
		std::string out;
		out.reserve(in.size());
		for (char ch : in) {
			if (ch == '|' || ch == '~' || ch == ':') {
				out.push_back(' ');
			}
			else {
				out.push_back(ch);
			}
		}
		return out;
	}

	void SendLine(Client *c, const std::string &line)
	{
		c->Message(Chat::White, "%s", line.c_str());
	}

	bool EnsureTables()
	{
		if (tables_checked) {
			return tables_ready;
		}
		auto results = database.QueryDatabase("SHOW TABLES LIKE 'character_nms_tome_hoard'");
		// A failed QUERY is not a failed SCHEMA (see NmsVault EnsureTables). Only cache a
		// definitive answer; retry on the next call.
		if (!results.Success()) {
			LogError("NmsTomeHoard: table check query failed; will retry on next use");
			return false;
		}
		if (results.RowCount() == 0) {
			tables_checked = true;
			tables_ready   = false;
			return tables_ready;
		}
		auto primary_key = database.QueryDatabase(
			"SELECT COUNT(*) FROM information_schema.statistics "
			"WHERE table_schema = DATABASE() "
			"AND table_name = 'character_nms_tome_hoard' "
			"AND index_name = 'PRIMARY' "
			"AND column_name IN ('character_id', 'item_id')"
		);
		if (!primary_key.Success()) {
			LogError("NmsTomeHoard: schema check query failed; will retry on next use");
			return false;
		}
		tables_checked = true;
		tables_ready   = false;
		if (primary_key.RowCount() > 0) {
			auto row = primary_key.begin();
			tables_ready = Strings::ToInt(row[0]) == 2;
			if (!tables_ready) {
				LogError(
					"NmsTomeHoard: character_nms_tome_hoard has an unexpected primary key; "
					"the tome hoard stays disabled until the custom migration manifest is applied"
				);
			}
		}
		return tables_ready;
	}

	// The accepted tiers, lowercased, from Custom:TomeHoardTiers ("Greater,Exalted,Ascendant").
	std::vector<std::string> AcceptedTiers()
	{
		std::vector<std::string> tiers;
		for (auto tier : Strings::Split(RuleS(Custom, TomeHoardTiers), ',')) {
			Strings::Trim(tier);
			if (!tier.empty()) {
				tiers.push_back(Strings::ToLower(tier));
			}
		}
		return tiers;
	}

	// The droppable tome family is named "Illegible Tome of <tier> <class> Advancement"; the tier
	// token is the only part the rule controls, so the prefix is the whole predicate. Deliberately
	// NOT a bare "Tome"+"Ascendant" test: that would also match the Ascendant Adventurer's Tome
	// held items, which are not class tomes.
	bool EnsureTomeIds()
	{
		// The set is cached per zone process, but the tier rule is player/content tunable: if
		// Custom:TomeHoardTiers changed since the set was built, rebuild it. That keeps
		// "narrow the tab to Ascendant" a rule write instead of a restart.
		const std::string rule_now = RuleS(Custom, TomeHoardTiers);
		if (tomes_loaded && tomes_rule == rule_now) {
			return tomes_ready;
		}
		tome_ids.clear();
		tomes_rule = rule_now;

		const auto tiers = AcceptedTiers();
		if (tiers.empty()) {
			LogError("NmsTomeHoard: Custom:TomeHoardTiers is empty; the tome hoard accepts nothing");
			tomes_loaded = true;
			tomes_ready  = false;
			return tomes_ready;
		}

		std::vector<std::string> needles;
		needles.reserve(tiers.size());
		for (const auto &tier : tiers) {
			needles.push_back("illegible tome of " + tier + " ");
		}

		uint32 item_id = 0;
		const EQ::ItemData *item = nullptr;
		int matched = 0;
		while ((item = database.IterateItems(&item_id)) != nullptr) {
			if (!item->Name[0]) {
				continue;
			}
			const std::string name = Strings::ToLower(item->Name);
			for (const auto &needle : needles) {
				if (name.rfind(needle, 0) == 0) {
					tome_ids.insert(item->ID);
					++matched;
					break;
				}
			}
		}

		tomes_loaded = true;
		tomes_ready  = true;
		LogInfo(
			"NmsTomeHoard: {} droppable tome id(s) eligible for tiers [{}]",
			matched,
			RuleS(Custom, TomeHoardTiers)
		);
		if (matched == 0) {
			LogError(
				"NmsTomeHoard: no item matched the droppable tome family for tiers [{}]; "
				"every deposit will be refused until the item data or the rule changes",
				RuleS(Custom, TomeHoardTiers)
			);
		}
		return tomes_ready;
	}

	// True when the name is a tome of SOME tier but not an accepted one - for the refusal text.
	bool IsTomeOfOtherTier(const EQ::ItemData *item)
	{
		if (!item || !item->Name[0]) {
			return false;
		}
		return Strings::ToLower(item->Name).rfind("illegible tome of ", 0) == 0;
	}

	// Total distinct stacks for a character, or -1 when the query failed.
	int RowCount(uint32 character_id)
	{
		auto results = database.QueryDatabase(fmt::format(
			"SELECT COUNT(*) FROM character_nms_tome_hoard WHERE character_id = {}",
			character_id
		));
		if (!results.Success() || results.RowCount() == 0) {
			return -1;
		}
		auto row = results.begin();
		return Strings::ToInt(row[0]);
	}

	// A row's qty, or -1 when the item id is not hoarded, -2 when the query failed.
	int RowQty(uint32 character_id, uint32 item_id)
	{
		auto results = database.QueryDatabase(fmt::format(
			"SELECT qty FROM character_nms_tome_hoard WHERE character_id = {} AND item_id = {}",
			character_id,
			item_id
		));
		if (!results.Success()) {
			return -2;
		}
		if (results.RowCount() == 0) {
			return -1;
		}
		auto row = results.begin();
		return Strings::ToInt(row[0]);
	}

	// qty + charges of one stack in a single read; false when absent or the query failed.
	bool LoadRow(uint32 character_id, uint32 item_id, int &qty, int16 &charges)
	{
		auto results = database.QueryDatabase(fmt::format(
			"SELECT qty, charges FROM character_nms_tome_hoard "
			"WHERE character_id = {} AND item_id = {}",
			character_id,
			item_id
		));
		if (!results.Success() || results.RowCount() == 0) {
			return false;
		}
		auto row = results.begin();
		qty     = Strings::ToInt(row[0]);
		charges = static_cast<int16>(Strings::ToInt(row[1]));
		return true;
	}

	bool CommitDeposit(uint32 character_id, uint32 item_id, int units, int16 charges)
	{
		// On a merge the stored charges stay as they were (first deposit wins): a lower-charge
		// deposit of the same non-stackable item must not shrink the stack's charge record.
		auto results = database.QueryDatabase(fmt::format(
			"INSERT INTO character_nms_tome_hoard (character_id, item_id, qty, charges) "
			"VALUES ({}, {}, {}, {}) ON DUPLICATE KEY UPDATE qty = qty + {}",
			character_id,
			item_id,
			units,
			charges,
			units
		));
		return results.Success();
	}

	bool SaveRow(uint32 character_id, uint32 item_id, int qty, int16 charges)
	{
		auto results = database.QueryDatabase(fmt::format(
			"REPLACE INTO character_nms_tome_hoard (character_id, item_id, qty, charges) "
			"VALUES ({}, {}, {}, {})",
			character_id,
			item_id,
			qty,
			charges
		));
		return results.Success();
	}

	bool DeleteRow(uint32 character_id, uint32 item_id)
	{
		auto results = database.QueryDatabase(fmt::format(
			"DELETE FROM character_nms_tome_hoard WHERE character_id = {} AND item_id = {}",
			character_id,
			item_id
		));
		return results.Success();
	}

	bool AdjustRow(uint32 character_id, uint32 item_id, int delta)
	{
		auto results = database.QueryDatabase(fmt::format(
			"UPDATE character_nms_tome_hoard SET qty = qty + ({}) "
			"WHERE character_id = {} AND item_id = {}",
			delta,
			character_id,
			item_id
		));
		return results.Success();
	}

	// Units a deposit adds, and the per-instance charge record a new row starts with.
	// Stackable items count charges as units (that is what a stack's charges mean); a
	// non-stackable item is one physical unit whose charge count is preserved.
	void DepositUnits(const EQ::ItemInstance *inst, int &units, int16 &charges)
	{
		const auto *item = inst->GetItem();
		const bool stackable = item && item->Stackable != 0;
		if (stackable) {
			units   = std::max(1, static_cast<int>(inst->GetCharges()));
			charges = 1;
		}
		else {
			units   = 1;
			charges = static_cast<int16>(std::max(1, static_cast<int>(inst->GetCharges())));
		}
	}
}

bool NmsTomeHoardEnabled()
{
	return RuleB(Custom, TomeHoard);
}

bool NmsTomeHoardTablesReady()
{
	return EnsureTables();
}

bool NmsTomeHoardIsEligibleTome(uint32 item_id, const EQ::ItemData *item)
{
	(void)item;
	if (!EnsureTomeIds()) {
		return false;
	}
	return tome_ids.count(item_id) != 0;
}

bool NmsTomeHoardValidateDeposit(Client *c, const EQ::ItemInstance *inst, std::string *refuse)
{
	auto refuse_with = [&refuse](const std::string &msg) {
		if (refuse) {
			*refuse = msg;
		}
		return false;
	};

	if (!c || !NmsTomeHoardEnabled() || !EnsureTables()) {
		return refuse_with("The tome hoard is not available.");
	}
	if (!inst || !inst->GetItem()) {
		return refuse_with("Could not identify that item.");
	}
	const auto *item = inst->GetItem();
	if (NmsVaultIsArmoryItem(item->ID)) {
		return refuse_with("The Nautilus Vault key cannot be stored here.");
	}
	if (!item->IsClassCommon()) {
		return refuse_with("Only plain items can be stored in the tome hoard.");
	}
	for (int i = 0; i < 6; ++i) {
		if (inst->GetAugmentItemID(static_cast<uint8>(i)) != 0) {
			return refuse_with("Items with augs cannot be stored in the tome hoard.");
		}
	}
	if (inst->IsAttuned()) {
		return refuse_with("Attuned items cannot be stored in the tome hoard.");
	}
	if (!NmsTomeHoardIsEligibleTome(item->ID, item)) {
		return refuse_with(IsTomeOfOtherTier(item)
			? "Your tome hoard does not accept that tome's tier."
			: "That item is not a droppable tome.");
	}

	// Capacity counts distinct stacks: a new item id needs a free row, an existing stack
	// only grows its qty.
	const int rows = RowCount(c->CharacterID());
	if (rows < 0) {
		return refuse_with("Could not read your tome hoard.");
	}
	const int existing = RowQty(c->CharacterID(), item->ID);
	if (existing == -2) {
		return refuse_with("Could not read your tome hoard.");
	}
	if (existing < 0 && rows >= RuleI(Custom, TomeHoardCapacity)) {
		return refuse_with(fmt::format("Your tome hoard is full ({} stacks).", rows));
	}
	return true;
}

bool NmsTomeHoardTryDepositInstance(Client *c, const EQ::ItemInstance *inst, std::string *refuse)
{
	if (!c || !NmsTomeHoardValidateDeposit(c, inst, refuse)) {
		return false;
	}
	const auto *item = inst->GetItem();
	int units = 0;
	int16 charges = 1;
	DepositUnits(inst, units, charges);
	if (!CommitDeposit(c->CharacterID(), item->ID, units, charges)) {
		if (refuse) {
			*refuse = "Could not save that item to the tome hoard.";
		}
		return false;
	}
	return true;
}

void NmsTomeHoardSendRefresh(Client *c, int open_page)
{
	(void)open_page;
	if (!c || !NmsTomeHoardEnabled() || !EnsureTables()) {
		return;
	}
	const uint32 character_id = c->CharacterID();

	// The Tome tab is ONE scrolling list, not the vault's ten-slot pages: a vault page is a
	// bag's ten slots, but the hoard has no slots - every row is a distinct stack, and the
	// list's own scrollbar walks them. So the whole hoard is sent (bounded by
	// Custom:TomeHoardCapacity rows, the capacity deposit validation enforces) and the
	// wire's page field stays 1 for a client that still reads it.
	int capacity = RuleI(Custom, TomeHoardCapacity);
	if (capacity < 1) {
		capacity = 1;
	}

	auto results = database.QueryDatabase(fmt::format(
		"SELECT item_id, qty, charges FROM character_nms_tome_hoard "
		"WHERE character_id = {} ORDER BY item_id LIMIT {}",
		character_id,
		capacity
	));
	if (!results.Success()) {
		return;
	}

	// Distinct wire prefix on purpose: hoard rows must never ride VAULTDATA or CRAFTDATA lines,
	// because a client on an older dll build would treat the page/ordinal as vault slots or
	// craft rows and a withdraw could pull the wrong item.
	SendLine(c, "TOMESDATA|CLEAR");
	int ordinal = 0;
	for (auto row = results.begin(); row != results.end(); ++row) {
		const uint32 item_id = Strings::ToUnsignedInt(row[0]);
		const int qty = Strings::ToInt(row[1]);
		const auto *item = database.GetItem(item_id);
		if (!item) {
			continue;
		}
		// Same 15-field shape as the vault's VAULTDATA|ADD and the craft hoard's CRAFTDATA|ADD
		// (page|slot|item|charges|icon|name|bags|aug1-6|nodrop|bagslots); the charges field
		// carries the stack qty, the bag and aug fields stay empty and bagslots is 0.
		SendLine(c, fmt::format(
			"TOMESDATA|ADD|{}|{}|{}|{}|{}|{}||||||||{}|{}",
			1,
			++ordinal,
			item_id,
			qty,
			item->Icon,
			SanitizeField(item->Name),
			item->NoDrop == 0 ? 1 : 0,
			0
		));
	}
	// OPEN carries page|rows|capacity: the client prints the capacity beside the tab name so
	// the ceiling is visible, and an older client reads only the page field.
	SendLine(c, fmt::format("TOMESDATA|OPEN|1|{}|{}", ordinal, capacity));
}

void NmsTomeHoardHandlePage(Client *c, int page)
{
	if (!c) {
		return;
	}
	// The Tome tab click gives visible feedback instead of a dead button.
	if (!NmsTomeHoardEnabled() || !EnsureTables()) {
		c->Message(Chat::Red, "[NMS] The tome hoard is not available.");
		return;
	}
	// The tab is one scrolling list, so #tome_page only opens/refreshes it; the number is
	// accepted for old macros but no longer selects a page.
	NmsTomeHoardSendRefresh(c, page);
}

void NmsTomeHoardHandleDeposit(Client *c)
{
	if (!c || !NmsTomeHoardEnabled() || !EnsureTables()) {
		return;
	}

	auto *cursor = c->GetInv().GetItem(EQ::invslot::slotCursor);
	if (!cursor) {
		c->Message(Chat::Red, "[NMS] Put an item on your cursor first.");
		return;
	}

	std::string refuse;
	if (!NmsTomeHoardValidateDeposit(c, cursor, &refuse)) {
		if (!refuse.empty()) {
			c->Message(Chat::Red, "[NMS] %s", refuse.c_str());
		}
		return;
	}

	const auto *item = cursor->GetItem();
	int units = 0;
	int16 charges = 1;
	DepositUnits(cursor, units, charges);

	auto *taken = NmsVaultTakeCursorIfPersisted(c);
	if (!taken) {
		c->Message(Chat::Red, "[NMS] Could not remove that item from your cursor.");
		return;
	}
	if (!CommitDeposit(c->CharacterID(), item->ID, units, charges)) {
		NmsVaultRestoreTakenCursor(c, taken);
		c->Message(Chat::Red, "[NMS] Could not save that item to the tome hoard.");
		return;
	}
	safe_delete(taken);

	const int merged = RowQty(c->CharacterID(), item->ID);
	const std::string tail = merged > 0 ? fmt::format("Stack: {}.", merged) : std::string();
	c->Message(Chat::White, "[NMS] Stored %d x %s. %s", units, item->Name, tail.c_str());
	NmsTomeHoardSendRefresh(c, -1);
}

void NmsTomeHoardHandleWithdraw(Client *c, uint32 item_id)
{
	if (!c) {
		return;
	}
	if (!NmsTomeHoardEnabled() || !EnsureTables()) {
		c->Message(Chat::Red, "[NMS] The tome hoard is not available.");
		return;
	}
	if (item_id == 0) {
		c->Message(Chat::White, "Usage: #tome_withdraw [item_id]");
		return;
	}
	const uint32 character_id = c->CharacterID();

	int qty = 0;
	int16 row_charges = 1;
	if (!LoadRow(character_id, item_id, qty, row_charges)) {
		c->Message(Chat::Red, "[NMS] That stack is not in your tome hoard.");
		return;
	}
	const auto *item = database.GetItem(item_id);
	if (!item) {
		c->Message(Chat::Red, "[NMS] Could not identify that item.");
		return;
	}

	// Only a STACKABLE item may deliver a partial stack: there, qty is a unit count and the
	// stack size caps one delivery. On a non-stackable item one withdraw is one physical
	// item, rebuilt with the stack's charge record.
	const bool stackable = item->Stackable != 0;
	const int units = stackable
		? std::max(1, std::min<int>(static_cast<int>(item->StackSize), qty))
		: 1;

	auto *inst = database.CreateItem(item_id, stackable ? static_cast<int16>(units) : row_charges);
	if (!inst) {
		c->Message(Chat::Red, "[NMS] Could not recreate that item.");
		return;
	}

	// Row updated before delivery, exactly like the vault withdraw; restored on failure.
	if (qty <= units) {
		if (!DeleteRow(character_id, item_id)) {
			c->Message(Chat::Red, "[NMS] Could not update that stack.");
			safe_delete(inst);
			return;
		}
	}
	else if (!AdjustRow(character_id, item_id, -units)) {
		c->Message(Chat::Red, "[NMS] Could not update that stack.");
		safe_delete(inst);
		return;
	}

	const int16 before = inst->GetCharges();
	if (!NmsVaultDeliverToPlayer(c, inst)) {
		const int16 left = inst->GetCharges();
		// Partial deliveries (AutoPutLootInInventory merged part of a stack into the bags)
		// put back only what never left the hoard.
		const int delivered = stackable ? std::max(0, static_cast<int>(before - left)) : 0;
		const int restock = units - delivered;
		if (restock > 0) {
			if (qty <= units) {
				SaveRow(character_id, item_id, restock, row_charges);
			}
			else {
				AdjustRow(character_id, item_id, restock);
			}
		}
		c->Message(Chat::Red, "[NMS] Your inventory is full.");
		safe_delete(inst);
		return;
	}

	const int remaining = qty - units;
	const std::string tail = remaining > 0
		? fmt::format("Stack: {}.", remaining)
		: std::string("Stack emptied.");
	c->Message(Chat::White, "[NMS] Withdrew %d x %s. %s", units, item->Name, tail.c_str());
	safe_delete(inst);
	NmsTomeHoardSendRefresh(c, -1);
}
