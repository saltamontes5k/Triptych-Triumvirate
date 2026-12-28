#include "nms_craft_hoard.h"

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
#include <unordered_map>
#include <unordered_set>

extern ZoneDatabase database;

namespace {
	bool tables_checked = false;
	bool tables_ready   = false;

	// Last page each character viewed, so a deposit/withdraw refresh lands the window back
	// where the player was instead of jumping to page 1. Same per-client map pattern as the
	// vault's bank anchors; erased in NmsCraftHoardOnClientDestroy.
	std::unordered_map<uint32, int> last_page;

	// The recipe component set: one query, cached for the life of the zone process. A failed
	// query is not latched (the same rule as EnsureTables below), so a transient DB error at
	// first use does not disable deposits until restart.
	bool ts_loaded = false;
	bool ts_ready  = false;
	std::unordered_set<uint32> ts_items;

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
		auto results = database.QueryDatabase("SHOW TABLES LIKE 'character_nms_craft_hoard'");
		// A failed QUERY is not a failed SCHEMA (see NmsVault EnsureTables). Only cache a
		// definitive answer; retry on the next call.
		if (!results.Success()) {
			LogError("NmsCraftHoard: table check query failed; will retry on next use");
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
			"AND table_name = 'character_nms_craft_hoard' "
			"AND index_name = 'PRIMARY' "
			"AND column_name IN ('character_id', 'item_id')"
		);
		if (!primary_key.Success()) {
			LogError("NmsCraftHoard: schema check query failed; will retry on next use");
			return false;
		}
		tables_checked = true;
		tables_ready   = false;
		if (primary_key.RowCount() > 0) {
			auto row = primary_key.begin();
			tables_ready = Strings::ToInt(row[0]) == 2;
			if (!tables_ready) {
				LogError(
					"NmsCraftHoard: character_nms_craft_hoard has an unexpected primary key; "
					"the hoard stays disabled until the custom migration manifest is applied"
				);
			}
		}
		return tables_ready;
	}

	bool EnsureTradeskillItems()
	{
		if (ts_loaded) {
			return ts_ready;
		}
		auto results = database.QueryDatabase(
			"SELECT DISTINCT item_id FROM tradeskill_recipe_entries WHERE componentcount > 0"
		);
		if (!results.Success()) {
			LogError("NmsCraftHoard: recipe component query failed; will retry on next use");
			return false;
		}
		for (auto row = results.begin(); row != results.end(); ++row) {
			ts_items.insert(Strings::ToUnsignedInt(row[0]));
		}
		ts_loaded = true;
		ts_ready  = true;
		return ts_ready;
	}

	bool IsTradeskillComponent(uint32 item_id, const EQ::ItemData *item)
	{
		if (item && item->Tradeskills) {
			return true;
		}
		if (!EnsureTradeskillItems()) {
			return false;
		}
		return ts_items.count(item_id) != 0;
	}

	// Total distinct stacks for a character, or -1 when the query failed.
	int RowCount(uint32 character_id)
	{
		auto results = database.QueryDatabase(fmt::format(
			"SELECT COUNT(*) FROM character_nms_craft_hoard WHERE character_id = {}",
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
			"SELECT qty FROM character_nms_craft_hoard WHERE character_id = {} AND item_id = {}",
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
			"SELECT qty, charges FROM character_nms_craft_hoard "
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
			"INSERT INTO character_nms_craft_hoard (character_id, item_id, qty, charges) "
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
			"REPLACE INTO character_nms_craft_hoard (character_id, item_id, qty, charges) "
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
			"DELETE FROM character_nms_craft_hoard WHERE character_id = {} AND item_id = {}",
			character_id,
			item_id
		));
		return results.Success();
	}

	bool AdjustRow(uint32 character_id, uint32 item_id, int delta)
	{
		auto results = database.QueryDatabase(fmt::format(
			"UPDATE character_nms_craft_hoard SET qty = qty + ({}) "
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

bool NmsCraftHoardEnabled()
{
	return RuleB(Custom, CraftHoard);
}

bool NmsCraftHoardTablesReady()
{
	return EnsureTables();
}

bool NmsCraftHoardIsTradeskillItem(uint32 item_id, const EQ::ItemData *item)
{
	return IsTradeskillComponent(item_id, item);
}

bool NmsCraftHoardValidateDeposit(Client *c, const EQ::ItemInstance *inst, std::string *refuse)
{
	auto refuse_with = [&refuse](const std::string &msg) {
		if (refuse) {
			*refuse = msg;
		}
		return false;
	};

	if (!c || !NmsCraftHoardEnabled() || !EnsureTables()) {
		return refuse_with("The craft hoard is not available.");
	}
	if (!inst || !inst->GetItem()) {
		return refuse_with("Could not identify that item.");
	}
	const auto *item = inst->GetItem();
	if (NmsVaultIsArmoryItem(item->ID)) {
		return refuse_with("The Nautilus Vault key cannot be stored here.");
	}
	if (!item->IsClassCommon()) {
		return refuse_with("Only plain items can be stored in the craft hoard.");
	}
	for (int i = 0; i < 6; ++i) {
		if (inst->GetAugmentItemID(static_cast<uint8>(i)) != 0) {
			return refuse_with("Items with augs cannot be stored in the craft hoard.");
		}
	}
	if (inst->IsAttuned()) {
		return refuse_with("Attuned items cannot be stored in the craft hoard.");
	}
	if (!IsTradeskillComponent(item->ID, item)) {
		return refuse_with("That item is not used in any tradeskill recipe.");
	}

	// Capacity counts distinct stacks: a new item id needs a free row, an existing stack
	// only grows its qty.
	const int rows = RowCount(c->CharacterID());
	if (rows < 0) {
		return refuse_with("Could not read your craft hoard.");
	}
	const int existing = RowQty(c->CharacterID(), item->ID);
	if (existing == -2) {
		return refuse_with("Could not read your craft hoard.");
	}
	if (existing < 0 && rows >= RuleI(Custom, CraftHoardCapacity)) {
		return refuse_with(fmt::format("Your craft hoard is full ({} stacks).", rows));
	}
	return true;
}

bool NmsCraftHoardTryDepositInstance(Client *c, const EQ::ItemInstance *inst, std::string *refuse)
{
	if (!c || !NmsCraftHoardValidateDeposit(c, inst, refuse)) {
		return false;
	}
	const auto *item = inst->GetItem();
	int units = 0;
	int16 charges = 1;
	DepositUnits(inst, units, charges);
	if (!CommitDeposit(c->CharacterID(), item->ID, units, charges)) {
		if (refuse) {
			*refuse = "Could not save that item to the craft hoard.";
		}
		return false;
	}
	return true;
}

void NmsCraftHoardSendRefresh(Client *c, int open_page)
{
	if (!c || !NmsCraftHoardEnabled() || !EnsureTables()) {
		return;
	}
	const uint32 character_id = c->CharacterID();
	if (open_page < 1) {
		auto it = last_page.find(character_id);
		open_page = (it == last_page.end()) ? 1 : it->second;
	}

	const int rows = RowCount(character_id);
	if (rows < 0) {
		return;
	}
	int max_page = (rows + NMS_CRAFT_HOARD_PAGE_SIZE - 1) / NMS_CRAFT_HOARD_PAGE_SIZE;
	if (max_page < 1) {
		max_page = 1;
	}
	if (open_page > max_page) {
		open_page = max_page;
	}
	if (open_page < 1) {
		open_page = 1;
	}

	int capacity = RuleI(Custom, CraftHoardCapacity);
	if (capacity < 1) {
		capacity = 1;
	}

	auto results = database.QueryDatabase(fmt::format(
		"SELECT item_id, qty, charges FROM character_nms_craft_hoard "
		"WHERE character_id = {} ORDER BY item_id LIMIT {} OFFSET {}",
		character_id,
		NMS_CRAFT_HOARD_PAGE_SIZE,
		(open_page - 1) * NMS_CRAFT_HOARD_PAGE_SIZE
	));
	if (!results.Success()) {
		return;
	}

	// Distinct wire prefix on purpose: hoard rows must never ride VAULTDATA lines, because a
	// client on the previous dll build would treat the page/ordinal as vault slots and a
	// withdraw could pull the wrong vault item.
	SendLine(c, "CRAFTDATA|CLEAR");
	// Number rows across the whole hoard, not within the page, so page 3 reads 21-30 and
	// the slot column identifies a row's place in the hoard just as the old paged tab did.
	int ordinal = (open_page - 1) * NMS_CRAFT_HOARD_PAGE_SIZE;
	for (auto row = results.begin(); row != results.end(); ++row) {
		const uint32 item_id = Strings::ToUnsignedInt(row[0]);
		const int qty = Strings::ToInt(row[1]);
		const auto *item = database.GetItem(item_id);
		if (!item) {
			continue;
		}
		// Same 15-field shape as the vault's VAULTDATA|ADD (page|slot|item|charges|icon|name|
		// bags|aug1-6|nodrop|bagslots); the charges field carries the stack qty, the bag and
		// aug fields stay empty and bagslots is 0.
		SendLine(c, fmt::format(
			"CRAFTDATA|ADD|{}|{}|{}|{}|{}|{}||||||||{}|{}",
			open_page,
			++ordinal,
			item_id,
			qty,
			item->Icon,
			SanitizeField(item->Name),
			item->NoDrop == 0 ? 1 : 0,
			0
		));
	}
	last_page[character_id] = open_page;
	// OPEN carries page|rows|capacity: the client prints the capacity beside the tab name so
	// the 5000-stack ceiling is visible; rows is the hoard total (not the page size), and an
	// older client reads only the page field.
	SendLine(c, fmt::format("CRAFTDATA|OPEN|{}|{}|{}", open_page, rows, capacity));
}

void NmsCraftHoardHandlePage(Client *c, int page)
{
	if (!c) {
		return;
	}
	// The Craft tab click gives visible feedback instead of a dead button.
	if (!NmsCraftHoardEnabled() || !EnsureTables()) {
		c->Message(Chat::Red, "[NMS] The craft hoard is not available.");
		return;
	}
	// Page through the hoard; SendRefresh clamps the number to 1..max_page and records it as
	// the character's current page so deposit/withdraw refreshes stay on the same page.
	NmsCraftHoardSendRefresh(c, page);
}

void NmsCraftHoardHandleDeposit(Client *c)
{
	if (!c || !NmsCraftHoardEnabled() || !EnsureTables()) {
		return;
	}

	auto *cursor = c->GetInv().GetItem(EQ::invslot::slotCursor);
	if (!cursor) {
		c->Message(Chat::Red, "[NMS] Put an item on your cursor first.");
		return;
	}

	std::string refuse;
	if (!NmsCraftHoardValidateDeposit(c, cursor, &refuse)) {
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
		c->Message(Chat::Red, "[NMS] Could not save that item to the craft hoard.");
		return;
	}
	safe_delete(taken);

	const int merged = RowQty(c->CharacterID(), item->ID);
	const std::string tail = merged > 0 ? fmt::format("Stack: {}.", merged) : std::string();
	c->Message(Chat::White, "[NMS] Stored %d x %s. %s", units, item->Name, tail.c_str());
	NmsCraftHoardSendRefresh(c, -1);
}

void NmsCraftHoardHandleWithdraw(Client *c, uint32 item_id)
{
	if (!c) {
		return;
	}
	if (!NmsCraftHoardEnabled() || !EnsureTables()) {
		c->Message(Chat::Red, "[NMS] The craft hoard is not available.");
		return;
	}
	if (item_id == 0) {
		c->Message(Chat::White, "Usage: #craft_withdraw [item_id]");
		return;
	}
	const uint32 character_id = c->CharacterID();

	int qty = 0;
	int16 row_charges = 1;
	if (!LoadRow(character_id, item_id, qty, row_charges)) {
		c->Message(Chat::Red, "[NMS] That stack is not in your craft hoard.");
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
	NmsCraftHoardSendRefresh(c, -1);
}

void NmsCraftHoardOnClientDestroy(Client *c)
{
	if (c) {
		last_page.erase(c->CharacterID());
	}
}
