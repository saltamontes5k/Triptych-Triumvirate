#include "../common/global_define.h"
#include "nms_vault.h"

#include "../common/eqemu_logsys.h"
#include "../common/features.h"
#include "../common/rulesys.h"
#include "../common/strings.h"
#include "../common/eq_packet_structs.h"
#include "../common/emu_constants.h"
#include "../common/eq_constants.h"
#include "../common/classes.h"
#include "../common/item_instance.h"
#include "../common/item_data.h"
#include "../common/spdat.h"
#include "client.h"
#include "entity.h"
#include "groups.h"
#include "npc.h"
#include "nms_window.h"
#include "zonedb.h"
#include "zone.h"
#include "string_ids.h"

#include <fmt/format.h>
#include <algorithm>
#include <ctime>
#include <unordered_map>
#include <vector>

extern ZoneDatabase database;
extern ZoneDatabase content_db;

namespace {
	bool tables_checked = false;
	bool tables_ready = false;

	struct LockerModItem {
		uint32 item_id = 0;
		uint32 aug[6] = {0, 0, 0, 0, 0, 0};
	};

	// One parked clicky row. The charge count travels with the entry so the buff-tic
	// and BattleClicky paths can gate and spend charges without re-reading the whole
	// vault, while slot/bag_slot let a spend debit exactly the row that fired (two
	// copies of the same item in different slots must not share a charge count).
	struct VaultClickyEntry {
		uint32 item_id = 0;
		int slot = 0;
		int bag_slot = 0;
		int16 charges = 0;
	};

	struct LockerCache {
		uint32 primary = 0;
		uint32 primary_aug[6] = {0, 0, 0, 0, 0, 0};
		uint32 secondary = 0;
		uint32 secondary_aug[6] = {0, 0, 0, 0, 0, 0};
		int16  secondary_charges = 1;
		bool   secondary_is_shield = false;
		uint32 ranged = 0;
		uint32 ranged_aug[6] = {0, 0, 0, 0, 0, 0};
		LockerModItem mods[4];
		std::vector<VaultClickyEntry> clicky_items;
		time_t next_clicky_check = 0;
		// BattleClicky page items, in slot order. Kept apart from clicky_items so the
		// peaceful sweep never buffs a hostile clicky.
		std::vector<VaultClickyEntry> battle_items;
	};

	std::unordered_map<uint32, LockerCache> locker_cache;

	// BattleClicky latch, deliberately NOT part of LockerCache: NmsVaultRefreshCache
	// rebuilds that struct from scratch on every vault mutation, which would reset the
	// one-shot-per-target latch whenever the player deposited or withdrew anything.
	struct BattleClickyState {
		uint32 latch = 0;    // target the volley already fired at
		uint32 pending = 0;  // target queued by this zone-loop iteration
	};

	std::unordered_map<uint32, BattleClickyState> battle_clicky_state;

	// Where the player stood when they opened the vault bank. The vault bank exists so a
	// player does not need a banker NPC nearby (feature F6) - it was never meant to let them
	// bank from anywhere for the rest of the zone session, which is what an unbounded flag
	// did: one #vault_bank suppressed the distance check, and its POSSIBLE_HACK player
	// event, on every banker handler until they changed zones. Anchoring the session to the
	// spot it was opened keeps the feature (no NPC required) while restoring the property
	// stock relies on - you bank where you opened the window, and walking away ends it.
	struct BankAnchor {
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
	};

	std::unordered_map<uint32, BankAnchor> bank_anchor;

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

	bool EnsureTables()
	{
		if (tables_checked) {
			return tables_ready;
		}
		auto results = database.QueryDatabase("SHOW TABLES LIKE 'character_nms_vault'");
		// A failed QUERY is not a failed SCHEMA. Latching tables_checked before knowing the
		// answer meant one transient DB error at first vault use disabled the vault for the
		// entire life of the zone process, and made a schema fix applied to a running server
		// invisible until restart. Only cache a definitive answer; retry on the next call.
		if (!results.Success()) {
			LogError("NmsVault: table check query failed; will retry on next use");
			return false;
		}
		if (results.RowCount() == 0) {
			tables_checked = true;
			tables_ready   = false;
			return tables_ready;
		}
		auto primary_key = database.QueryDatabase(
			"SELECT "
			"SUM(CASE WHEN column_name IN ('character_id', 'slot', 'bag_slot') THEN 1 ELSE 0 END) AS named_cols, "
			"COUNT(*) AS total_cols "
			"FROM information_schema.statistics "
			"WHERE table_schema = DATABASE() "
			"AND table_name = 'character_nms_vault' "
			"AND index_name = 'PRIMARY'"
		);
		auto unique_indexes = database.QueryDatabase(
			"SELECT COUNT(DISTINCT index_name) FROM information_schema.statistics "
			"WHERE table_schema = DATABASE() "
			"AND table_name = 'character_nms_vault' "
			"AND non_unique = 0"
		);
		// Custom manifest v41 added the per-instance state columns. Without them every
		// SELECT and REPLACE in this file references a column that does not exist, so an
		// un-migrated server must fail closed here rather than erroring on every operation.
		auto instance_columns = database.QueryDatabase(
			"SELECT COUNT(*) FROM information_schema.columns "
			"WHERE table_schema = DATABASE() "
			"AND table_name = 'character_nms_vault' "
			"AND column_name IN ('instnodrop', 'custom_data', 'ornament_icon', "
			"'ornament_idfile', 'ornament_hero_model', 'guid')"
		);

		if (!primary_key.Success() || !unique_indexes.Success() || !instance_columns.Success()) {
			LogError("NmsVault: schema check query failed; will retry on next use");
			return false;
		}

		tables_checked = true;
		tables_ready   = false;
		if (primary_key.RowCount() > 0 && unique_indexes.RowCount() > 0
			&& instance_columns.RowCount() > 0) {
			auto row = primary_key.begin();
			auto unique_row = unique_indexes.begin();
			auto columns_row = instance_columns.begin();
			tables_ready = Strings::ToInt(row[0]) == 3
				&& Strings::ToInt(row[1]) == 3
				&& Strings::ToInt(unique_row[0]) == 1
				&& Strings::ToInt(columns_row[0]) == 6;
			if (!tables_ready && Strings::ToInt(columns_row[0]) != 6) {
				LogError(
					"NmsVault: character_nms_vault is missing the v41 instance-state columns; "
					"the vault stays disabled until the custom migration manifest is applied"
				);
			}
		}
		return tables_ready;
	}

	EQ::ItemInstance *MakeInstance(const NmsVaultItem &row)
	{
		auto *inst = database.CreateItem(
			row.item_id,
			row.charges,
			row.aug[0],
			row.aug[1],
			row.aug[2],
			row.aug[3],
			row.aug[4],
			row.aug[5],
			row.attuned,
			row.custom_data,
			row.ornament_icon,
			row.ornament_idfile,
			row.ornament_hero_model
		);
		if (!inst) {
			return nullptr;
		}
		// Restore the instance's identity the same way the inventory load does
		// (shareddb.cpp:816-817): re-register the serial so Bazaar and anything else keyed
		// on it still recognises the item. AddGUIDToMap inserts into a set, so re-adding a
		// serial that is still registered is a no-op.
		if (row.guid != 0) {
			inst->SetSerialNumber(static_cast<int32>(row.guid));
			EQ::ItemInstance::AddGUIDToMap(row.guid);
		}
		return inst;
	}

	NmsVaultItem FromInstance(int slot, int bag_slot, const EQ::ItemInstance *inst)
	{
		NmsVaultItem row;
		row.slot = slot;
		row.bag_slot = bag_slot;
		if (!inst || !inst->GetItem()) {
			return row;
		}
		row.item_id = inst->GetItem()->ID;
		row.charges = inst->GetCharges();
		for (int i = 0; i < 6; ++i) {
			row.aug[i] = inst->GetAugmentItemID(static_cast<uint8>(i));
		}
		row.attuned             = inst->IsAttuned();
		row.custom_data         = inst->GetCustomDataString();
		row.ornament_icon       = inst->GetOrnamentationIcon();
		row.ornament_idfile     = inst->GetOrnamentationIDFile();
		row.ornament_hero_model = inst->GetOrnamentHeroModel();
		row.guid                = static_cast<uint64>(inst->GetSerialNumber());
		return row;
	}

	std::string BagContentsField(const std::vector<NmsVaultItem> &all, int slot)
	{
		std::string out;
		for (const auto &row : all) {
			if (row.slot != slot || row.bag_slot <= 0) {
				continue;
			}
			const auto *item = database.GetItem(row.item_id);
			if (!item) {
				continue;
			}
			if (!out.empty()) {
				out.append("~");
			}
			// "item:qty:icon:bag slot:name", the bag slot 0-based (the dinput8's FUN_1019bed0, per hailstone-nms
			// nms_vault.h); the old "item:name:charges:icon" left every vaulted bag looking empty. The dll's
			// parser is dual-format (4 vs 5 fields), so clients on the previous build keep rendering until they update.
			out.append(fmt::format(
				"{}:{}:{}:{}:{}",
				row.item_id,
				row.charges,
				item->Icon,
				row.bag_slot - 1,
				SanitizeField(item->Name)
			));
		}
		return out;
	}

	void SendLine(Client *c, const std::string &line)
	{
		c->Message(Chat::White, "%s", line.c_str());
	}

	// Click / Click2 / EquipClick are the peaceful tabs' set. ItemEffectExpendable
	// (clicktype 3) is a real item click whose charges are consumed on use; the peaceful
	// tabs still refuse it because their autoload fires everything parked there on
	// zone-in. The BattleClicky page admits expendable clickies explicitly
	// (allow_expendable = true) because it only fires a hostile click at a live engage
	// target - and it bills the charge on each fire just like a manual click.
	bool IsVaultClicky(const EQ::ItemData *item, bool allow_expendable = false)
	{
		if (!item || !IsValidSpell(item->Click.Effect)) {
			return false;
		}
		if (item->Click.Type == EQ::item::ItemEffectExpendable) {
			return allow_expendable;
		}
		return item->Click.Type == EQ::item::ItemEffectClick
			|| item->Click.Type == EQ::item::ItemEffectClick2
			|| item->Click.Type == EQ::item::ItemEffectEquipClick;
	}

	// Stock item-click charge rules, mirrored from spells.cpp GetItemSlotToConsumeCharge
	// and inventory_profile.cpp DeleteItem: MaxCharges == -1 is unlimited, every other
	// value is finite; a finite item with no charges left cannot be used; and a depleted
	// item is destroyed at zero only when it is stackable, maxcharges 0, or expendable
	// (clicktype 3 / potion). Other finite clickies park at 0 charges, as stock does.
	bool VaultItemUsesCharges(const EQ::ItemData *item)
	{
		return item && item->MaxCharges > -1;
	}

	bool VaultClickyHasCharge(const EQ::ItemData *item, int16 charges)
	{
		if (!item) {
			return false;
		}
		// Unlimited items never run out. MakeInstance normalizes a stored 0 on a
		// MaxCharges == -1 item to 1 via CreateBaseItem, so a raw 0 still means usable.
		if (!VaultItemUsesCharges(item)) {
			return true;
		}
		return charges > 0;
	}

	bool VaultClickyDestroyedAtZero(const EQ::ItemData *item)
	{
		if (!item) {
			return false;
		}
		return item->Stackable
			|| item->MaxCharges == 0
			|| item->Click.Type == EQ::item::ItemEffectExpendable
			|| item->ItemType == EQ::item::ItemTypePotion;
	}

	// NMS: class lock for the vault clicky pages. The vault applies clicky effects itself
	// (SpellOnTarget / ApplySpellBuff / SpellFinished), bypassing the inventory click gate
	// in spells.cpp, so it needs its own check. The existing AllowAllClassesClickItems
	// rule is the switch: when it is false, an item whose Classes mask is not 65535 (all
	// classes) needs at least one of the character's owned classes (the multiclass
	// bitmask), not just the base class. Every vault clickable type is gated.
	bool IsVaultClickyClassBlocked(Client *c, const EQ::ItemData *item, bool allow_expendable = false)
	{
		if (!c || !item || RuleB(Custom, AllowAllClassesClickItems) || !IsVaultClicky(item, allow_expendable)) {
			return false;
		}
		if (item->Classes == Class::ALL_CLASSES_BITMASK) {
			return false;
		}
		return (item->Classes & static_cast<uint16>(c->GetClassesBits())) == 0;
	}

	// NMS: the class lock can turn on at any time (AllowAllClassesClickItems rule), and
	// RemoveExtraClass can drop a class at any time. A parked clicky that was keeping a
	// permanent buff up then becomes ineligible, so fade only the permanent copies the
	// vault owns: ticsremaining == PERMANENT_BUFF_DURATION, and only when no still-eligible
	// parked clicky grants the same spell. A normally cast copy (any other duration) and a
	// copy another supported clicky still provides are left alone.
	void FadeStaleVaultClickyBuffs(Client *c, const LockerCache &cache)
	{
		if (!c) {
			return;
		}
		std::vector<uint16> supported;
		std::vector<uint16> blocked;
		for (const auto &entry : cache.clicky_items) {
			const auto *item = database.GetItem(entry.item_id);
			if (!IsVaultClicky(item)) {
				continue;
			}
			const auto spell_id = static_cast<uint16>(item->Click.Effect);
			if (IsVaultClickyClassBlocked(c, item)) {
				blocked.push_back(spell_id);
			}
			else if (!VaultClickyHasCharge(item, entry.charges)) {
				// A spent finite clicky must not hold up a vault-frozen buff. A spell that
				// is naturally permanent (formula 50/51) is not a vault extension, so leave
				// that copy alone.
				if (IsBuffSpell(spell_id) && c->CalcBuffDuration(c, c, spell_id) > 0) {
					blocked.push_back(spell_id);
				}
			}
			else {
				supported.push_back(spell_id);
			}
		}
		if (blocked.empty()) {
			return;
		}
		auto *buffs = c->GetBuffs();
		const int buff_count = c->GetMaxTotalSlots();
		bool faded = false;
		for (int slot = 0; slot < buff_count; ++slot) {
			if (buffs[slot].ticsremaining != PERMANENT_BUFF_DURATION) {
				continue;
			}
			const auto spell_id = buffs[slot].spellid;
			if (std::find(blocked.begin(), blocked.end(), spell_id) == blocked.end()) {
				continue;
			}
			if (std::find(supported.begin(), supported.end(), spell_id) != supported.end()) {
				continue;
			}
			c->BuffFadeBySlot(slot, false);
			faded = true;
		}
		if (faded) {
			c->CalcBonuses();
		}
	}

	// The autoload previously cast every clicky in slots 61-80 with no checks at all, so a
	// level-1 character could park a bag of raid clickies and have them all re-applied on
	// every zone-in.
	//
	// The two gates are deliberately different, because EQ treats these item effects
	// differently and a blanket equip check would remove intended behaviour:
	//   - Required level applies to everything. Stock gates item clicks on Click.Level2
	//     (client_packet.cpp:4725-4727, :10048); a vault clicky is not a way around it.
	//   - Class/race equipability applies ONLY to EquipClick items, whose effect exists
	//     solely because the item is worn. A plain inventory clicky (Click / Click2) is
	//     usable from a bag by classes that could never equip it, which is normal EQ
	//     behaviour and stays allowed. The separate vault class lock above
	//     (IsVaultClickyClassBlocked, active while Custom:AllowAllClassesClickItems is false)
	//     applies on top of these gates to all three click types.
	bool CanUseVaultClicky(Client *c, const EQ::ItemData *item, int16 charges, bool allow_expendable = false)
	{
		if (!c || !IsVaultClicky(item, allow_expendable) || !VaultClickyHasCharge(item, charges)) {
			return false;
		}
		if (item->Click.Level2 > 0 && c->GetLevel() < item->Click.Level2) {
			return false;
		}
		if (item->Click.Type == EQ::item::ItemEffectEquipClick
			&& !item->IsEquipable(c->GetBaseRace(), static_cast<uint16>(c->GetClassesBits()))) {
			return false;
		}
		if (IsVaultClickyClassBlocked(c, item, allow_expendable)) {
			return false;
		}
		return true;
	}

	// Keep the hot-path locker cache in step after a charge is spent, without rebuilding
	// the whole cache (and without erasing locker_cache, which would invalidate the
	// callers that already hold references or iterate a snapshot of its vectors).
	void UpdateCachedVaultClickyCharges(Client *c, int slot, int bag_slot, uint32 item_id, int16 charges, bool row_exists)
	{
		if (!c) {
			return;
		}
		auto it = locker_cache.find(c->CharacterID());
		if (it == locker_cache.end()) {
			return;
		}
		auto update = [&](std::vector<VaultClickyEntry> &entries) {
			for (auto eit = entries.begin(); eit != entries.end();) {
				if (eit->slot == slot && eit->bag_slot == bag_slot && eit->item_id == item_id) {
					if (!row_exists) {
						eit = entries.erase(eit);
						continue;
					}
					eit->charges = charges;
				}
				++eit;
			}
		};
		update(it->second.clicky_items);
		update(it->second.battle_items);
	}

	// Deleting a top-level bag row also deletes its children (NmsVaultDeleteItem with
	// bag_slot 0 removes the whole slot), so drop every cached entry for that slot.
	void EraseCachedVaultSlot(Client *c, int slot)
	{
		if (!c) {
			return;
		}
		auto it = locker_cache.find(c->CharacterID());
		if (it == locker_cache.end()) {
			return;
		}
		auto erase_slot = [&](std::vector<VaultClickyEntry> &entries) {
			entries.erase(
				std::remove_if(entries.begin(), entries.end(), [slot](const VaultClickyEntry &entry) {
					return entry.slot == slot;
				}),
				entries.end()
			);
		};
		erase_slot(it->second.clicky_items);
		erase_slot(it->second.battle_items);
	}

	// Spend one charge from the exact vault row a clicky effect came from. Returns false
	// only when a finite item cannot be billed (row gone, empty, or persistence failed),
	// in which case the caller must not cast: fail closed rather than allow a free use.
	// Unlimited (MaxCharges == -1) items are a no-op and never touch the database.
	bool ConsumeVaultClickyCharge(Client *c, int slot, int bag_slot, const EQ::ItemData *item, int16 &charges)
	{
		if (!c || !item) {
			return false;
		}
		if (!VaultItemUsesCharges(item)) {
			return true;
		}
		if (charges <= 0) {
			return false;
		}

		std::vector<NmsVaultItem> items;
		if (!NmsVaultLoad(c->CharacterID(), items)) {
			LogError(
				"NmsVault: could not load the vault to spend a charge from item {} for character {}",
				item->ID,
				c->CharacterID()
			);
			return false;
		}
		const auto *found = NmsVaultFind(items, slot, bag_slot);
		if (!found || found->item_id != item->ID || found->charges <= 0) {
			// The cache was stale (row withdrawn, moved, or already spent). Update it to
			// the truth so the same dead entry is not retried every tick.
			UpdateCachedVaultClickyCharges(c, slot, bag_slot, item->ID, 0, false);
			return false;
		}

		const int16 left = static_cast<int16>(found->charges - 1);
		const bool destroyed = left <= 0 && VaultClickyDestroyedAtZero(item);
		bool saved = false;
		if (destroyed) {
			saved = NmsVaultDeleteItem(c->CharacterID(), slot, bag_slot);
		}
		else {
			NmsVaultItem updated = *found;
			updated.charges = left;
			saved = NmsVaultSaveItem(c->CharacterID(), updated);
		}
		if (!saved) {
			LogError(
				"NmsVault: could not spend a charge from item {} slot {} bag {} for character {}",
				item->ID,
				slot,
				bag_slot,
				c->CharacterID()
			);
			return false;
		}

		charges = left;
		if (destroyed && bag_slot == 0 && item->IsClassBag()) {
			EraseCachedVaultSlot(c, slot);
		}
		else {
			UpdateCachedVaultClickyCharges(c, slot, bag_slot, item->ID, left, !destroyed);
		}
		if (left <= 0) {
			c->Message(Chat::Yellow, "[NMS] %s has no charges left.", item->Name);
		}
		return true;
	}

	// ---- BattleClicky: hostile clickies fired on engage (page 10) ----

	// The page takes detrimental clickies delivered either to the one chosen target or to
	// an area. Single-target spells go through SpellOnTarget; area spells go through
	// SpellFinished so the cast pipeline spreads them (SpellOnTarget would silently land
	// an AE on a single mob). Self, group, ground-ring and direction spells are refused:
	// a self spell would land on the wrong entity, and a ring/beam needs a client-chosen
	// origin that an automatic cast does not have.
	bool IsBattleClickySingleTargetSpell(uint16 spell_id)
	{
		switch (spells[spell_id].target_type) {
			case ST_Target:
			case ST_TargetOptional:
			case ST_Tap:
			case ST_Animal:
			case ST_Undead:
			case ST_Summoned:
			case ST_Plant:
			case ST_Giant:
			case ST_Dragon:
			case ST_Muramite:
				return true;
			default:
				return false;
		}
	}

	// ST_AETargetHateList with range 0 is delivered as a hate-list cast, which does
	// nothing for a client caster, so the page refuses that variant.
	bool IsBattleClickyAreaSpell(uint16 spell_id)
	{
		switch (spells[spell_id].target_type) {
			case ST_AEBard:
			case ST_AECaster:
			case ST_AEClientV1:
			case ST_AETarget:
			case ST_TargetAETap:
			case ST_UndeadAE:
			case ST_SummonedAE:
			case ST_TargetAENoPlayersPets:
			case ST_AreaClientOnly:
			case ST_AreaNPCOnly:
				return true;
			case ST_AETargetHateList:
				return spells[spell_id].range > 0;
			default:
				return false;
		}
	}

	// True when DetermineSpellTargets will centre the AE on the caster instead of on the
	// target: PB AE and songs, plus the client-only/NPC-only areas that fall back to the
	// caster when they carry no range.
	bool IsBattleClickyCasterCenteredSpell(uint16 spell_id)
	{
		switch (spells[spell_id].target_type) {
			case ST_AEBard:
			case ST_AECaster:
			case ST_AEClientV1:
				return true;
			case ST_AreaClientOnly:
			case ST_AreaNPCOnly:
				return spells[spell_id].range <= 0;
			default:
				return false;
		}
	}

	bool IsBattleClickySpell(uint16 spell_id)
	{
		if (!IsValidSpell(spell_id) || !IsDetrimentalSpell(spell_id)) {
			return false;
		}
		return IsBattleClickySingleTargetSpell(spell_id) || IsBattleClickyAreaSpell(spell_id);
	}

	bool IsBattleClickyItem(const EQ::ItemData *item)
	{
		return IsVaultClicky(item, true)
			&& IsBattleClickySpell(static_cast<uint16>(item->Click.Effect));
	}

	// Refuses a deposit into the BattleClicky page. Returns true when it was refused; the
	// message is sent here so every deposit path words it the same way.
	bool RefuseBattleClickyDeposit(Client *c, int slot, const EQ::ItemData *item)
	{
		if (slot < NMS_VAULT_BATTLE_BEGIN || slot > NMS_VAULT_BATTLE_END) {
			return false;
		}
		if (IsBattleClickyItem(item)) {
			if (IsVaultClickyClassBlocked(c, item, true)) {
				c->Message(Chat::Red, "[NMS] That clicky is class-locked to another class.");
				return true;
			}
			return false;
		}
		if (!IsVaultClicky(item, true)) {
			c->Message(Chat::Red, "[NMS] BattleClicky only takes clickable items.");
		}
		else if (!IsValidSpell(item->Click.Effect) || !IsDetrimentalSpell(static_cast<uint16>(item->Click.Effect))) {
			c->Message(Chat::Red, "[NMS] BattleClicky only takes hostile clickies (beneficial effects are refused).");
		}
		else {
			c->Message(Chat::Red, "[NMS] BattleClicky only takes hostile clickies that hit a target or an area (no self, group, ground-ring or direction effects).");
		}
		return true;
	}

	// Refuses a cursor item headed for Clicky 1/2 (slots 61-80) while the class lock is
	// active and the item -- or a clicky inside a bag being deposited -- is class-locked.
	// Clicky-slot bag children are applied by NmsVaultApplyClickies, so a bag gets the same
	// check as a directly deposited clicky. Page 10 is handled by RefuseBattleClickyDeposit.
	bool RefuseClickyClassLockDeposit(Client *c, int slot, const EQ::ItemInstance *inst)
	{
		if (!c || !inst || !inst->GetItem()
			|| slot < NMS_VAULT_CLICKY_BEGIN || slot > NMS_VAULT_CLICKY_END) {
			return false;
		}
		if (IsVaultClickyClassBlocked(c, inst->GetItem())) {
			c->Message(Chat::Red, "[NMS] That clicky is class-locked to another class.");
			return true;
		}
		if (!inst->IsClassBag()) {
			return false;
		}
		const auto *contents = inst->GetContents();
		if (!contents) {
			return false;
		}
		for (const auto &content : *contents) {
			if (content.second && IsVaultClickyClassBlocked(c, content.second->GetItem())) {
				c->Message(Chat::Red, "[NMS] That bag contains a clicky class-locked to another class.");
				return true;
			}
		}
		return false;
	}

	// The page ships as an option, so a stale vault can hold a page-10 item that no longer
	// passes IsBattleClickyItem; the fire path re-checks it rather than trusting the slot.
	// "Actively hitting" is read as: a live, targetable NPC that is attack-allowed and not
	// under crowd control or running away. The one-shot latch then keeps the volley to one
	// per target.
	bool BattleClickyTargetUsable(Client *c, Mob *target)
	{
		if (!c || !target || !zone || !zone->CanDoCombat() || c->IsDead() || c->IsZoning()) {
			return false;
		}
		if (!target->IsNPC() || target->HasDied() || target->IsDestroying() || !target->IsTargetable()) {
			return false;
		}
		if (!c->IsAttackAllowed(target)) {
			return false;
		}
		return !target->IsMezzed() && !target->IsCharmed()
			&& !target->IsFeared() && !target->IsFleeing();
	}

	// Automatic BattleClicky casts must not reach clients' untargetable NPCs, including the
	// secondary spells a clicky triggers and the rain beacons it leaves behind. Holding the
	// flag for the whole volley makes every cast made by the client inherit it.
	struct SkipUntargetableAEScope
	{
		explicit SkipUntargetableAEScope(Mob *mob)
			: mob(mob), previous(mob && mob->ShouldSkipUntargetableAE())
		{
			if (mob) {
				mob->SetSkipUntargetableAE(true);
			}
		}

		~SkipUntargetableAEScope()
		{
			if (mob) {
				mob->SetSkipUntargetableAE(previous);
			}
		}

		Mob *mob;
		bool previous;
	};

	int BattleClickyTimerId(const EQ::ItemData *item)
	{
		return item->RecastType != RECAST_TYPE_UNLINKED_ITEM
			? static_cast<int>(pTimerItemStart + item->RecastType)
			: static_cast<int>(pTimerNegativeItemReuse * item->ID);
	}

	void BattleClickyQueue(Client *c, Mob *target)
	{
		if (!c || !target || !RuleB(Custom, NMSVaultBattleClicky) || !NmsVaultEnabled()) {
			return;
		}
		if (!BattleClickyTargetUsable(c, target)) {
			return;
		}
		auto &state = battle_clicky_state[c->CharacterID()];
		if (state.latch && state.latch == target->GetID()) {
			return;
		}
		state.pending = target->GetID();
	}

	void BattleClickyDrain(Client *c)
	{
		auto it = battle_clicky_state.find(c->CharacterID());
		if (it == battle_clicky_state.end() || !it->second.pending) {
			return;
		}
		const uint32 target_id = it->second.pending;
		it->second.pending = 0;

		if (!RuleB(Custom, NMSVaultBattleClicky) || !NmsVaultEnabled()) {
			return;
		}

		auto *target = entity_list.GetMobID(target_id);
		if (!BattleClickyTargetUsable(c, target)) {
			return;
		}

		auto cached = locker_cache.find(c->CharacterID());
		if (cached == locker_cache.end() || cached->second.battle_items.empty()) {
			return;
		}

		// Latch only now that the volley is really starting: a target that died to the
		// triggering action, or a volley suppressed above, leaves the one shot unspent.
		it->second.latch = target_id;

		// Snapshot the page: spending a charge can update or drop a cache entry, and a
		// spell fired below may re-enter vault code. Iterating the live vector could
		// invalidate the reference mid-volley.
		const std::vector<VaultClickyEntry> battle_entries = cached->second.battle_items;
		SkipUntargetableAEScope untargetable_scope(c);
		for (const auto &cached_entry : battle_entries) {
			if (target->HasDied() || target->IsDestroying() || !target->IsTargetable()) {
				break;
			}
			VaultClickyEntry entry = cached_entry;
			const auto *item = database.GetItem(entry.item_id);
			if (!item || !IsBattleClickyItem(item) || !CanUseVaultClicky(c, item, entry.charges, true)) {
				continue;
			}
			const auto spell_id = static_cast<uint16>(item->Click.Effect);

			// The same item-recast timer an inventory click would set (linked RecastType
			// groups share it). Checked per item, in slot order, so two clickies in one
			// linked group fire once and the second is skipped, as on a real click.
			if (!c->GetPTimers().Expired(&database, BattleClickyTimerId(item), false)) {
				continue;
			}

			// SpellOnTarget does no range, facing or line-of-sight check of its own, and
			// SpellFinished emits a red "out of range" line on every failed cast, so the
			// guards live here. A caster-centred AE only needs the mob inside its blast;
			// a target-centred one needs the centre inside the spell's range.
			const bool area = IsBattleClickyAreaSpell(spell_id);
			if (IsBattleClickyCasterCenteredSpell(spell_id)) {
				if (c->CalculateDistance(target) > c->GetAOERange(spell_id)) {
					continue;
				}
			}
			else {
				const float range =
					static_cast<float>(spells[spell_id].range) + c->GetRangeDistTargetSizeMod(target);
				if (c->CalculateDistance(target) > c->GetActSpellRange(spell_id, range)) {
					continue;
				}
				if (!c->CheckLosFN(target)) {
					continue;
				}
			}

			// A fired charged clicky is a real item use: spend the charge only after every
			// guard above passed, so recast-blocked or out-of-range attempts stay free.
			// Unlimited (MaxCharges == -1) items are a no-op here. A failed debit skips the
			// cast rather than granting a free one.
			if (!ConsumeVaultClickyCharge(c, entry.slot, entry.bag_slot, item, entry.charges)) {
				continue;
			}

			// Area spells have to go through the cast pipeline to spread. Every form uses
			// SpellFinished (which also handles rain beacons) except the caster-centred
			// variants whose pre-dispatch target check rejects the null target that
			// DetermineSpellTargets leaves behind - ST_AEBard and the range-less
			// client/NPC-only areas. Those are spread directly instead of never firing.
			// No path spends mana or starts a spell/item recast, so the item timer below
			// stays the only cooldown.
			if (!area) {
				c->SpellOnTarget(spell_id, target);
			}
			else if (IsBattleClickyCasterCenteredSpell(spell_id)
				&& spells[spell_id].target_type != ST_AECaster
				&& spells[spell_id].target_type != ST_AEClientV1) {
				entity_list.AESpell(c, c, spell_id, false, 0);
			}
			else {
				c->SpellFinished(spell_id, target);
			}
			if (item->RecastDelay > 0) {
				c->SetItemCooldown(item->ID, false, item->RecastDelay);
			}
		}
	}

	// A vault click is a real item click: a beneficial group-target spell (a song, a group
	// buff, a group heal) has to land on the whole group, the same spread the cast pipeline
	// gives an item cast. The three group target types are named instead of using
	// IsGroupSpell() because that predicate also covers ST_AEBard, which the pipeline
	// delivers as an area effect rather than as a group buff.
	bool IsGroupVaultClicky(uint16 spell_id)
	{
		if (!IsValidSpell(spell_id) || !IsBeneficialSpell(spell_id)) {
			return false;
		}
		const auto target_type = spells[spell_id].target_type;
		return target_type == ST_Group
			|| target_type == ST_GroupTeleport
			|| target_type == ST_GroupNoPets;
	}

	// Songs are not set-and-forget buffs: a bard re-sings them every pulse, so a parked song
	// clicky has to keep a real (short) song duration and be fired again, not be frozen into
	// a permanent effect that never counts down.
	bool IsPulsingVaultClicky(uint16 spell_id)
	{
		return IsBuffSpell(spell_id)
			&& IsBeneficialSpell(spell_id)
			&& !IsDisciplineBuff(spell_id)
			&& !IsInvisibleSpell(spell_id)
			&& !IsEffectInSpell(spell_id, SE_DivineAura)
			&& IsBardSong(spell_id)
			&& IsPulsingBardSong(spell_id);
	}

	bool FindVaultClickyBuff(Mob *m, uint16 spell_id, int *tics_out)
	{
		if (!m) {
			return false;
		}
		auto *buffs = m->GetBuffs();
		const int buff_count = m->GetMaxTotalSlots();
		for (int slot = 0; slot < buff_count; ++slot) {
			if (buffs[slot].spellid != spell_id) {
				continue;
			}
			if (tics_out) {
				*tics_out = buffs[slot].ticsremaining;
			}
			return true;
		}
		return false;
	}

	// Beneficial buffs stay up for as long as the item is in the vault. Everything else keeps
	// the old one-shot on zone-in: an instant spell has no buff to hold, and re-applying
	// invisibility or Divine Aura every minute would interrupt the player. Songs are excluded
	// because they pulse (IsPulsingVaultClicky) instead of being held forever.
	bool IsPermanentVaultClicky(uint16 spell_id)
	{
		return IsBuffSpell(spell_id)
			&& IsBeneficialSpell(spell_id)
			&& !IsDisciplineBuff(spell_id)
			&& !IsInvisibleSpell(spell_id)
			&& !IsEffectInSpell(spell_id, SE_DivineAura)
			&& !IsPulsingVaultClicky(spell_id);
	}

	void KeepVaultClickyBuff(Client *c, uint16 spell_id)
	{
		auto *buffs = c->GetBuffs();
		const int buff_count = c->GetMaxTotalSlots();
		for (int slot = 0; slot < buff_count; ++slot) {
			if (buffs[slot].spellid != spell_id) {
				continue;
			}
			if (buffs[slot].ticsremaining != PERMANENT_BUFF_DURATION) {
				buffs[slot].ticsremaining = PERMANENT_BUFF_DURATION;
				c->SendBuffDurationPacket(buffs[slot], slot);
			}
			return;
		}
		// Blocked by a stronger buff or no free slot: try again on a later check, without the
		// "did not take hold" message AddBuff would send each time.
		if (c->CanBuffStack(spell_id, c->GetCasterLevel(spell_id)) >= 0) {
			c->ApplySpellBuff(spell_id, PERMANENT_BUFF_DURATION);
		}
	}

	// Group members are not the vault owner, so their copy keeps the spell's own duration: the
	// 60-second sweep tops it back up while the item is parked, and it lapses on its own once
	// the item is withdrawn instead of stranding a permanent buff on someone who may have
	// already left the group (or logged out).
	void KeepVaultClickyOnGroup(Client *c, uint16 spell_id)
	{
		if (!IsGroupVaultClicky(spell_id)) {
			return;
		}
		Group *group = c->GetGroup();
		if (!group) {
			return;
		}
		for (Mob *member : group->members) {
			if (!member || member == c || FindVaultClickyBuff(member, spell_id, nullptr)) {
				continue;
			}
			// Blocked by a stronger buff: retry on a later sweep, without the
			// "did not take hold" message AddBuff would send each time.
			if (member->CanBuffStack(spell_id, member->GetCasterLevel(spell_id)) < 0) {
				continue;
			}
			member->ApplySpellBuff(spell_id);
		}
	}

	// Deliver the click the way the item would: a beneficial group-target spell spreads to the
	// group, everything else lands on the owner only.
	void ApplyVaultClickyOnce(Client *c, uint16 spell_id)
	{
		if (IsGroupVaultClicky(spell_id)) {
			if (Group *group = c->GetGroup()) {
				group->CastGroupSpell(c, spell_id);
				return;
			}
		}
		c->SpellOnTarget(spell_id, c);
	}

	// Renew a running buff in place: reset its tick timer to the duration it was added with.
	// A sung song pulse refreshes its group copy the same way - AddBuff's bard-pulse path skips
	// the fade/re-add - so the buff icon never blinks off every six seconds.
	bool RenewVaultClickyBuff(Mob *m, uint16 spell_id)
	{
		if (!m) {
			return false;
		}
		auto *buffs = m->GetBuffs();
		const int buff_count = m->GetMaxTotalSlots();
		for (int slot = 0; slot < buff_count; ++slot) {
			if (buffs[slot].spellid != spell_id) {
				continue;
			}
			// The duration AddBuff would have given it, AA extensions included. Deliberately
			// not ticsinitial: a song parked by the old permanent path carries -1000 there,
			// which is 4294966296 as unsigned, and would make the pulse run for centuries.
			const int full = std::max(
				1,
				static_cast<int>(m->GetActSpellDuration(spell_id, m->CalcBuffDuration(m, m, spell_id)))
			);
			// Still counting down normally: leave it alone (and never shorten a longer
			// copy a real bard put on the same target).
			if (buffs[slot].ticsremaining > 1) {
				return true;
			}
			// One tick left, already expired, or the -1000 the old permanent path parked it
			// with: put the song's real duration back.
			buffs[slot].ticsremaining = full;
			// expiry for a beneficial buff is driven by this timer, not by ticsremaining
			// alone (BuffProcess only compares tics for detrimental and suppressed buffs).
			buffs[slot].InitExpirationTimer();
			if (m->IsClient()) {
				m->CastToClient()->SendBuffDurationPacket(buffs[slot], slot);
			}
			return true;
		}
		return false;
	}

	// Keep a parked song pulsing: renew its real (short) song duration on the owner and on
	// every group member who has it, and fire it once at whoever does not - a fresh deposit, a
	// dispel, a death, or a member who joined the group after the song started. Delivery is
	// per member rather than through Group::CastGroupSpell because this is a maintained
	// clicky effect, not a cast: a group member moving out of song range must not turn the
	// pulse into a re-cast every six seconds.
	void PulseVaultClickySong(Client *c, uint16 spell_id)
	{
		if (!RenewVaultClickyBuff(c, spell_id)) {
			// Not on the owner at all: fire the song once more, then top the group up below.
			if (c->CanBuffStack(spell_id, c->GetCasterLevel(spell_id)) < 0) {
				return;
			}
			c->SpellOnTarget(spell_id, c);
			if (!RenewVaultClickyBuff(c, spell_id)) {
				return;
			}
		}
		if (!IsGroupVaultClicky(spell_id)) {
			return;
		}
		Group *group = c->GetGroup();
		if (!group) {
			return;
		}
		for (Mob *member : group->members) {
			if (!member || member == c || RenewVaultClickyBuff(member, spell_id)) {
				continue;
			}
			// Blocked by a stronger song: retry on a later tick, without the
			// "did not take hold" message AddBuff would send each time.
			if (member->CanBuffStack(spell_id, member->GetCasterLevel(spell_id)) < 0) {
				continue;
			}
			member->ApplySpellBuff(spell_id);
		}
	}

	// True when another parked, unlimited clicky still grants this spell. Used to leave
	// that item's permanent buff alone when a charged copy of the same spell is also
	// parked: the permanent copy belongs to the unlimited provider, not to the charged one.
	bool VaultHasUnlimitedClickyProvider(Client *c, uint16 spell_id, int except_slot, int except_bag_slot)
	{
		if (!c) {
			return false;
		}
		auto it = locker_cache.find(c->CharacterID());
		if (it == locker_cache.end()) {
			return false;
		}
		for (const auto &entry : it->second.clicky_items) {
			if (entry.slot == except_slot && entry.bag_slot == except_bag_slot) {
				continue;
			}
			const auto *item = database.GetItem(entry.item_id);
			if (!IsVaultClicky(item) || VaultItemUsesCharges(item)) {
				continue;
			}
			if (static_cast<uint16>(item->Click.Effect) != spell_id || IsVaultClickyClassBlocked(c, item)) {
				continue;
			}
			return true;
		}
		return false;
	}

	// Finite-charge buffs must not inherit the unlimited-only permanent duration that
	// pre-fix builds could freeze onto a charged item's buff. Convert such a legacy copy
	// back to its natural duration once, so it expires normally and the next keep pass
	// bills a fresh charge. Naturally permanent click effects (formula 50/51) stay put.
	void NormalizeLegacyChargedVaultClickyBuff(Client *c, uint16 spell_id, int slot, int bag_slot)
	{
		if (!c || !IsBuffSpell(spell_id)) {
			return;
		}
		auto *buffs = c->GetBuffs();
		const int buff_count = c->GetMaxTotalSlots();
		int legacy_slot = -1;
		for (int buff_slot = 0; buff_slot < buff_count; ++buff_slot) {
			if (buffs[buff_slot].spellid != spell_id
				|| buffs[buff_slot].ticsremaining != PERMANENT_BUFF_DURATION) {
				continue;
			}
			legacy_slot = buff_slot;
			break;
		}
		if (legacy_slot < 0 || VaultHasUnlimitedClickyProvider(c, spell_id, slot, bag_slot)) {
			return;
		}
		const int natural = c->CalcBuffDuration(c, c, spell_id);
		if (natural <= 0) {
			return;
		}
		const int full = std::max(1, static_cast<int>(c->GetActSpellDuration(spell_id, natural)));
		if (full <= 0 || full == PERMANENT_BUFF_DURATION) {
			return;
		}
		buffs[legacy_slot].ticsremaining = full;
		buffs[legacy_slot].InitExpirationTimer();
		c->SendBuffDurationPacket(buffs[legacy_slot], legacy_slot);
	}

	// Apply one parked clicky. Unlimited clickies keep the original autoload/keep
	// behaviour (permanent buffs, pulsing songs, one-shots). Finite-charge clickies are
	// still autoloaded and auto-reapplied, but each actual cast spends one charge and
	// runs the spell's normal duration: spending the last charge leaves the normal
	// effect running and then lets it lapse, instead of freezing a finite-charge buff
	// up forever. Skips (already-buffed, blocked stack, depleted row) never bill.
	bool ApplyVaultClicky(Client *c, VaultClickyEntry &entry, const EQ::ItemData *item)
	{
		if (!CanUseVaultClicky(c, item, entry.charges)) {
			return false;
		}
		const auto spell_id = static_cast<uint16>(item->Click.Effect);
		if (VaultItemUsesCharges(item)) {
			const bool is_buff = IsPulsingVaultClicky(spell_id) || IsPermanentVaultClicky(spell_id);
			if (is_buff) {
				NormalizeLegacyChargedVaultClickyBuff(c, spell_id, entry.slot, entry.bag_slot);
				if (FindVaultClickyBuff(c, spell_id, nullptr)) {
					return true;
				}
				if (c->CanBuffStack(spell_id, c->GetCasterLevel(spell_id)) < 0) {
					return false;
				}
			}
			if (!ConsumeVaultClickyCharge(c, entry.slot, entry.bag_slot, item, entry.charges)) {
				return false;
			}
			ApplyVaultClickyOnce(c, spell_id);
			return true;
		}
		if (IsPulsingVaultClicky(spell_id)) {
			PulseVaultClickySong(c, spell_id);
		}
		else if (IsPermanentVaultClicky(spell_id)) {
			KeepVaultClickyBuff(c, spell_id);
			KeepVaultClickyOnGroup(c, spell_id);
		}
		else {
			ApplyVaultClickyOnce(c, spell_id);
		}
		return true;
	}

	void CollectClickySpells(const std::vector<NmsVaultItem> &items, int slot, std::vector<uint16> &out)
	{
		if (slot < NMS_VAULT_CLICKY_BEGIN || slot > NMS_VAULT_CLICKY_END) {
			return;
		}
		for (const auto &row : items) {
			if (row.slot != slot) {
				continue;
			}
			const auto *item = database.GetItem(row.item_id);
			if (IsVaultClicky(item)) {
				out.push_back(static_cast<uint16>(item->Click.Effect));
			}
		}
	}

	void FadeClickySpells(Client *c, const std::vector<uint16> &spells)
	{
		for (auto spell_id : spells) {
			c->BuffFadeBySpellID(spell_id);
		}
	}

	bool CursorPersisted(Client *c)
	{
		if (!c) {
			return false;
		}
		auto start = c->GetInv().cursor_cbegin();
		auto end = c->GetInv().cursor_cend();
		if (!database.SaveCursor(c->CharacterID(), start, end)) {
			return false;
		}
		// Count ONLY slot_id = slotCursor, and expect one row per non-empty queue.
		//
		// The old test COUNT(*)'d the whole cursor range and compared it to CursorSize().
		// Those two never had to agree: SaveCursor writes queue entries 1..N into
		// CURSOR_BAG_BEGIN..END, and UpdateInventorySlot ALSO writes the contents of a bag
		// sitting on the cursor into that same range via CalcSlotId(slotCursor, i)
		// (shareddb.cpp:444-458). One bag holding three items counted as four rows against a
		// CursorSize() of one, so deposits failed for anyone carrying a full bag. The two
		// kinds of row are indistinguishable by slot_id, so no count over that whole range
		// can be right - but slotCursor itself is never used for bag contents, so a count
		// restricted to it is unambiguous.
		//
		// The expected value is 0 or 1, not always 1: the caller (TakeCursorIfPersisted)
		// pops the deposited item BEFORE calling here, so the queue is legitimately empty in
		// the ordinary one-item case and SaveCursor correctly writes nothing.
		const int remaining = c->GetInv().CursorSize();
		auto results = database.QueryDatabase(fmt::format(
			"SELECT COUNT(*) FROM inventory WHERE character_id = {} AND slot_id = {}",
			c->CharacterID(),
			EQ::invslot::slotCursor
		));
		if (!results.Success() || results.RowCount() == 0) {
			return false;
		}
		auto row = results.begin();
		return Strings::ToInt(row[0]) == (remaining > 0 ? 1 : 0);
	}

	bool DeliverToPlayer(Client *c, EQ::ItemInstance *inst)
	{
		if (!c || !inst) {
			return false;
		}
		if (c->GetInv().CursorSize() >= EQ::invbag::CURSOR_BAG_COUNT) {
			return c->AutoPutLootInInventory(*inst, true, false);
		}

		// PushItemOnCursor returns SaveCursor's result - whether the cursor actually reached
		// the database. The old test compared CursorSize() before and after, but PushCursor
		// is a pure in-memory queue push, so it ALWAYS grew and a failed SaveCursor read as
		// success. On the withdraw path the vault row is deleted before this call, so the
		// item then existed in neither place after a relog. It also made the
		// AutoPutLootInInventory fallback below unreachable.
		const int before = c->GetInv().CursorSize();
		if (c->PushItemOnCursor(*inst, true)) {
			return true;
		}

		c->RollbackFailedItemPut(EQ::invslot::slotCursor, true);
		LogError(
			"NmsVault: cursor delivery for character {} did not persist (cursor held {} item(s) "
			"beforehand); the appended clone was rolled back and the item stays in the vault",
			c->CharacterID(),
			before
		);
		return false;
	}

	bool ParentIsBagWithSlot(const std::vector<NmsVaultItem> &items, int slot, int bag_slot)
	{
		const auto *parent = NmsVaultFind(items, slot, 0);
		if (!parent) {
			return false;
		}
		const auto *parent_item = database.GetItem(parent->item_id);
		return parent_item
			&& parent_item->IsClassBag()
			&& bag_slot >= 1
			&& bag_slot <= static_cast<int>(parent_item->BagSlots);
	}

	bool RestoreVaultSnapshot(uint32 character_id, const std::vector<NmsVaultItem> &snapshot)
	{
		bool ok = true;
		for (const auto &row : snapshot) {
			if (!NmsVaultSaveItem(character_id, row)) {
				ok = false;
			}
		}
		return ok;
	}

	bool VaultSlotOccupied(const std::vector<NmsVaultItem> &items, int slot)
	{
		for (const auto &item : items) {
			if (item.slot == slot) {
				return true;
			}
		}
		return false;
	}

	bool VaultSlotHasPersistedRows(uint32 character_id, int slot)
	{
		auto results = database.QueryDatabase(fmt::format(
			"SELECT COUNT(*) FROM character_nms_vault WHERE character_id = {} AND slot = {}",
			character_id,
			slot
		));
		if (!results.Success() || results.RowCount() == 0) {
			return true;
		}
		auto row = results.begin();
		return Strings::ToInt(row[0]) > 0;
	}

	enum class VaultRowState {
		Missing,
		Match,
		Mismatch,
		Unknown
	};

	VaultRowState ReadVaultRowState(uint32 character_id, const NmsVaultItem &item)
	{
		auto results = database.QueryDatabase(fmt::format(
			"SELECT item_id, charges, aug1, aug2, aug3, aug4, aug5, aug6, "
			"instnodrop, custom_data, ornament_icon, ornament_idfile, ornament_hero_model, guid "
			"FROM character_nms_vault WHERE character_id = {} AND slot = {} AND bag_slot = {} LIMIT 1",
			character_id,
			item.slot,
			item.bag_slot
		));
		if (!results.Success()) {
			return VaultRowState::Unknown;
		}
		if (results.RowCount() == 0) {
			return VaultRowState::Missing;
		}
		auto row = results.begin();
		// The per-instance state is part of the row's identity, not decoration. NmsVaultSaveItem
		// falls back to this after a failed REPLACE and treats Match as "saved" - so without
		// these fields a row still carrying the PREVIOUS instance's attunement or ornaments
		// would pass as the row we meant to write, silently keeping the old state.
		if (Strings::ToUnsignedInt(row[0]) != item.item_id
			|| static_cast<int16>(Strings::ToInt(row[1])) != item.charges
			|| Strings::ToUnsignedInt(row[2]) != item.aug[0]
			|| Strings::ToUnsignedInt(row[3]) != item.aug[1]
			|| Strings::ToUnsignedInt(row[4]) != item.aug[2]
			|| Strings::ToUnsignedInt(row[5]) != item.aug[3]
			|| Strings::ToUnsignedInt(row[6]) != item.aug[4]
			|| Strings::ToUnsignedInt(row[7]) != item.aug[5]
			|| (row[8] && Strings::ToInt(row[8]) != 0) != item.attuned
			|| std::string(row[9] ? row[9] : "") != item.custom_data
			|| (row[10] ? Strings::ToUnsignedInt(row[10]) : 0) != item.ornament_icon
			|| (row[11] ? Strings::ToUnsignedInt(row[11]) : 0) != item.ornament_idfile
			|| (row[12] ? Strings::ToUnsignedInt(row[12]) : 0) != item.ornament_hero_model
			|| (row[13] ? Strings::ToUnsignedBigInt(row[13]) : 0) != item.guid
		) {
			return VaultRowState::Mismatch;
		}
		return VaultRowState::Match;
	}

	bool CleanupVaultSlot(uint32 character_id, int slot)
	{
		auto results = database.QueryDatabase(fmt::format(
			"DELETE FROM character_nms_vault WHERE character_id = {} AND slot = {}",
			character_id,
			slot
		));
		const bool still_has = VaultSlotHasPersistedRows(character_id, slot);
		if (!results.Success() || still_has) {
			LogError(
				"NmsVault: failed to clean slot {} for character {}",
				slot,
				character_id
			);
			return false;
		}
		return true;
	}

	bool FinishFailedVaultSlotWrite(uint32 character_id, const NmsVaultItem &parent)
	{
		if (CleanupVaultSlot(character_id, parent.slot)) {
			return false;
		}
		const auto state = ReadVaultRowState(character_id, parent);
		// Only a POSITIVELY confirmed row counts as saved. Unknown means the verification
		// SELECT itself failed, so we do not know whether the row exists - and the caller
		// destroys the player's cursor item on a true return. Claiming a save we cannot
		// prove trades an unverified row for a guaranteed item loss; returning false hands
		// the item back instead. If a row did survive, the next REPLACE on the same primary
		// key collapses it, so the worst case here is a recoverable duplicate rather than
		// silently destroying something the player owned.
		if (state == VaultRowState::Match) {
			LogError(
				"NmsVault: slot {} for character {} remains after a failed write; treating the vault row as saved",
				parent.slot,
				character_id
			);
			return true;
		}
		if (state == VaultRowState::Unknown) {
			LogError(
				"NmsVault: could not verify slot {} for character {} after a failed write; "
				"returning the item to the player rather than assuming it was stored",
				parent.slot,
				character_id
			);
		}
		return false;
	}

	bool FinishFailedVaultChildWrite(uint32 character_id, const NmsVaultItem &item)
	{
		NmsVaultDeleteItem(character_id, item.slot, item.bag_slot);
		const auto state = ReadVaultRowState(character_id, item);
		// Same rule as FinishFailedVaultSlotWrite: an unverifiable row is not a saved row.
		if (state == VaultRowState::Match) {
			LogError(
				"NmsVault: child slot {} bag {} for character {} remains after a failed write; treating the vault row as saved",
				item.slot,
				item.bag_slot,
				character_id
			);
			return true;
		}
		if (state == VaultRowState::Unknown) {
			LogError(
				"NmsVault: could not verify child slot {} bag {} for character {} after a failed "
				"write; returning the item to the player rather than assuming it was stored",
				item.slot,
				item.bag_slot,
				character_id
			);
		}
		return false;
	}

	bool SaveVaultSlot(uint32 character_id, int slot, EQ::ItemInstance *inst)
	{
		if (!inst || !EnsureTables()) {
			return false;
		}

		auto parent = FromInstance(slot, 0, inst);
		if (inst->IsClassBag() && inst->IsNoneEmptyContainer()) {
			for (auto &content : *inst->GetContents()) {
				if (!content.second) {
					continue;
				}
				auto inner = FromInstance(slot, content.first + 1, content.second);
				if (!NmsVaultSaveItem(character_id, inner)) {
					return FinishFailedVaultSlotWrite(character_id, parent);
				}
			}
		}

		if (!NmsVaultSaveItem(character_id, parent)) {
			return FinishFailedVaultSlotWrite(character_id, parent);
		}
		return true;
	}

	bool DeletePersistedCursorRange(uint32 character_id)
	{
		auto results = database.QueryDatabase(fmt::format(
			"DELETE FROM inventory WHERE character_id = {} "
			"AND (slot_id = {} OR slot_id BETWEEN {} AND {})",
			character_id,
			EQ::invslot::slotCursor,
			EQ::invbag::CURSOR_BAG_BEGIN,
			EQ::invbag::CURSOR_BAG_END
		));
		return results.Success();
	}

	bool WipeThenPersistCursor(Client *c)
	{
		if (!DeletePersistedCursorRange(c->CharacterID())) {
			return false;
		}
		return CursorPersisted(c);
	}

	void RestoreTakenCursor(Client *c, EQ::ItemInstance *copy)
	{
		if (!c || !copy) {
			safe_delete(copy);
			return;
		}
		c->GetInv().PushCursorFront(*copy);
		c->SendItemPacket(EQ::invslot::slotCursor, copy, ItemPacketLimbo);
		CursorPersisted(c);
		safe_delete(copy);
	}

	EQ::ItemInstance *TakeCursorIfPersisted(Client *c)
	{
		auto *cursor = c->GetInv().GetItem(EQ::invslot::slotCursor);
		if (!cursor) {
			return nullptr;
		}
		auto *copy = cursor->Clone();
		if (!copy) {
			return nullptr;
		}
		c->DeleteItemInInventory(EQ::invslot::slotCursor, 0, true, false);
		if (WipeThenPersistCursor(c)) {
			return copy;
		}
		LogError(
			"NmsVault: cursor persist failed before vault write for character {}",
			c->CharacterID()
		);
		RestoreTakenCursor(c, copy);
		return nullptr;
	}

	void RestoreWithdrawOnFail(
		Client *c,
		EQ::ItemInstance *inst,
		int16 before,
		const NmsVaultItem &original,
		bool one_charge,
		const std::vector<NmsVaultItem> *snapshot
	)
	{
		const int16 left = inst->GetCharges();
		if (left < before) {
			if (left > 0) {
				NmsVaultItem leftover = original;
				leftover.charges = left;
				if (!NmsVaultSaveItem(c->CharacterID(), leftover)) {
					LogError(
						"NmsVault: leftover persist failed for character {} slot {} charges {}",
						c->CharacterID(),
						original.slot,
						left
					);
				}
			}
			return;
		}
		if (one_charge) {
			NmsVaultSaveItem(c->CharacterID(), original);
		}
		else if (snapshot) {
			RestoreVaultSnapshot(c->CharacterID(), *snapshot);
		}
		else {
			NmsVaultSaveItem(c->CharacterID(), original);
		}
	}

	void AfterVaultMutation(Client *c, int slot, const std::vector<uint16> &fade_spells)
	{
		NmsVaultRefreshCache(c);
		if (slot >= NMS_VAULT_PROC_PRIMARY && slot <= NMS_VAULT_MOD_END) {
			c->CalcBonuses();
		}
		FadeClickySpells(c, fade_spells);
	}

	void DepopVaultMerchant(Client *c)
	{
		if (!c || !c->GetNmsVaultMerchantId()) {
			return;
		}
		if (auto *npc = entity_list.GetNPCByID(static_cast<uint16>(c->GetNmsVaultMerchantId()))) {
			npc->Depop();
		}
		c->SetNmsVaultMerchantId(0);
		c->SetNmsVaultMerchant(false);
	}

	enum class ArmoryPresence {
		Absent,
		Present,
		Unknown
	};

	bool InstanceIsArmory(const EQ::ItemInstance *inst)
	{
		if (!inst) {
			return false;
		}
		if (NmsVaultIsArmoryItem(inst->GetID())) {
			return true;
		}
		if (!inst->IsClassBag() || !inst->GetItem()) {
			return false;
		}
		for (uint8 bag_slot = EQ::invbag::SLOT_BEGIN; bag_slot < inst->GetItem()->BagSlots; ++bag_slot) {
			if (InstanceIsArmory(inst->GetItem(bag_slot))) {
				return true;
			}
		}
		return false;
	}

	bool CharacterHasArmory(Client *c)
	{
		if (!c) {
			return false;
		}
		for (const int16 &slot_id : c->GetInventorySlots()) {
			if (InstanceIsArmory(c->GetInv().GetItem(slot_id))) {
				return true;
			}
		}
		// GetItem(slotCursor) is only the visible head; a buried queue copy still owns the key.
		for (auto it = c->GetInv().cursor_cbegin(); it != c->GetInv().cursor_cend(); ++it) {
			if (InstanceIsArmory(*it)) {
				return true;
			}
		}
		return false;
	}

	std::string ArmoryItemSql()
	{
		return fmt::format(
			"item_id >= {} AND (item_id % 1000000) = {}",
			NMS_VAULT_ARMORY_ITEM_ID,
			NMS_VAULT_ARMORY_ITEM_ID % 1000000u
		);
	}

	ArmoryPresence QueryArmoryPresence(const std::string &sql, bool invalidate_vault_ready)
	{
		auto results = database.QueryDatabase(sql);
		if (!results.Success()) {
			if (invalidate_vault_ready) {
				tables_checked = false;
				tables_ready = false;
			}
			return ArmoryPresence::Unknown;
		}
		return results.RowCount() > 0 ? ArmoryPresence::Present : ArmoryPresence::Absent;
	}

	ArmoryPresence VaultHasArmory(uint32 character_id)
	{
		return QueryArmoryPresence(
			fmt::format(
				"SELECT 1 FROM character_nms_vault WHERE character_id = {} AND {} LIMIT 1",
				character_id,
				ArmoryItemSql()
			),
			true
		);
	}

	ArmoryPresence CorpseHasArmory(uint32 character_id)
	{
		return QueryArmoryPresence(
			fmt::format(
				"SELECT 1 FROM character_corpse_items i "
				"INNER JOIN character_corpses c ON c.id = i.corpse_id "
				"WHERE c.charid = {} AND {} LIMIT 1",
				character_id,
				ArmoryItemSql()
			),
			false
		);
	}

	bool SlotFitsArmoryGrant(int16 slot)
	{
		return (slot >= EQ::invslot::GENERAL_BEGIN && slot <= EQ::invslot::GENERAL_END)
			|| (slot >= EQ::invbag::GENERAL_BAGS_BEGIN && slot <= EQ::invbag::GENERAL_BAGS_END);
	}

	bool RefuseArmoryDeposit(Client *c, const EQ::ItemInstance *inst)
	{
		if (!inst || !InstanceIsArmory(inst)) {
			return false;
		}
		if (c) {
			c->Message(Chat::Red, "[NMS] The Nautilus Vault cannot be stored here.");
		}
		return true;
	}
}

void NmsVaultRefreshCache(Client *c)
{
	if (!c) {
		return;
	}

	locker_cache.erase(c->CharacterID());
	if (!NmsVaultEnabled() || !EnsureTables()) {
		return;
	}

	LockerCache cache;
	std::vector<NmsVaultItem> items;
	if (!NmsVaultLoad(c->CharacterID(), items)) {
		return;
	}
	if (const auto *row = NmsVaultFind(items, NMS_VAULT_PROC_PRIMARY, 0)) {
		cache.primary = row->item_id;
		for (int i = 0; i < 6; ++i) {
			cache.primary_aug[i] = row->aug[i];
		}
	}
	if (const auto *row = NmsVaultFind(items, NMS_VAULT_PROC_RANGED, 0)) {
		cache.ranged = row->item_id;
		for (int i = 0; i < 6; ++i) {
			cache.ranged_aug[i] = row->aug[i];
		}
	}
	for (int i = 0; i < 4; ++i) {
		if (const auto *row = NmsVaultFind(items, NMS_VAULT_MOD_BEGIN + i, 0)) {
			cache.mods[i].item_id = row->item_id;
			for (int j = 0; j < 6; ++j) {
				cache.mods[i].aug[j] = row->aug[j];
			}
		}
	}
	if (const auto *row = NmsVaultFind(items, NMS_VAULT_PROC_SECONDARY, 0)) {
		cache.secondary = row->item_id;
		cache.secondary_charges = row->charges;
		for (int i = 0; i < 6; ++i) {
			cache.secondary_aug[i] = row->aug[i];
		}
		if (const auto *item = database.GetItem(row->item_id)) {
			cache.secondary_is_shield = item->ItemType == EQ::item::ItemTypeShield;
		}
	}
	for (const auto &row : items) {
		if (row.slot >= NMS_VAULT_CLICKY_BEGIN && row.slot <= NMS_VAULT_CLICKY_END) {
			VaultClickyEntry entry;
			entry.item_id = row.item_id;
			entry.slot = row.slot;
			entry.bag_slot = row.bag_slot;
			entry.charges = row.charges;
			cache.clicky_items.push_back(entry);
		}
		// Top-level only: a BattleClicky slot holds one clicky, never a bag, so a bag slot
		// row in that range is stale data and must not fire.
		if (row.bag_slot == 0
			&& row.slot >= NMS_VAULT_BATTLE_BEGIN
			&& row.slot <= NMS_VAULT_BATTLE_END) {
			VaultClickyEntry entry;
			entry.item_id = row.item_id;
			entry.slot = row.slot;
			entry.bag_slot = row.bag_slot;
			entry.charges = row.charges;
			cache.battle_items.push_back(entry);
		}
	}
	locker_cache[c->CharacterID()] = cache;
}

bool NmsVaultEnabled()
{
	return RuleB(Custom, NautilusVault);
}

// Public wrappers over the anonymous-namespace helpers, for the Craft Hoard. See nms_vault.h.
EQ::ItemInstance *NmsVaultTakeCursorIfPersisted(Client *c)
{
	return TakeCursorIfPersisted(c);
}

void NmsVaultRestoreTakenCursor(Client *c, EQ::ItemInstance *copy)
{
	RestoreTakenCursor(c, copy);
}

bool NmsVaultDeliverToPlayer(Client *c, EQ::ItemInstance *inst)
{
	return DeliverToPlayer(c, inst);
}

int NmsVaultPageForSlot(int slot)
{
	if (slot < NMS_VAULT_SLOT_MIN || slot > NMS_VAULT_SLOT_MAX) {
		return 1;
	}
	if (slot <= 60) {
		return ((slot - 1) / 10) + 1;
	}
	if (slot <= 70) {
		return 7;
	}
	if (slot <= 80) {
		return 8;
	}
	if (slot <= NMS_VAULT_MOD_END) {
		return 9;
	}
	return 10;
}

bool NmsVaultSlotValid(int slot)
{
	return slot >= NMS_VAULT_SLOT_MIN && slot <= NMS_VAULT_SLOT_MAX;
}

bool NmsVaultTablesReady()
{
	return EnsureTables();
}

bool NmsVaultLoad(uint32 character_id, std::vector<NmsVaultItem> &items)
{
	items.clear();
	if (!EnsureTables()) {
		return false;
	}

	auto results = database.QueryDatabase(fmt::format(
		"SELECT slot, bag_slot, item_id, charges, aug1, aug2, aug3, aug4, aug5, aug6, "
		"instnodrop, custom_data, ornament_icon, ornament_idfile, ornament_hero_model, guid "
		"FROM character_nms_vault WHERE character_id = {} ORDER BY slot, bag_slot",
		character_id
	));
	if (!results.Success()) {
		return false;
	}

	for (auto row = results.begin(); row != results.end(); ++row) {
		NmsVaultItem item;
		item.slot = Strings::ToInt(row[0]);
		item.bag_slot = Strings::ToInt(row[1]);
		item.item_id = Strings::ToUnsignedInt(row[2]);
		item.charges = static_cast<int16>(Strings::ToInt(row[3]));
		for (int i = 0; i < 6; ++i) {
			item.aug[i] = Strings::ToUnsignedInt(row[4 + i]);
		}
		// custom_data is the only nullable column here; Strings::To*(nullptr) would build a
		// std::string from a null pointer, so every field is guarded rather than just that
		// one - a NULL from a hand-edited row must not be undefined behaviour.
		item.attuned             = row[10] && Strings::ToInt(row[10]) != 0;
		item.custom_data         = row[11] ? row[11] : "";
		item.ornament_icon       = row[12] ? Strings::ToUnsignedInt(row[12]) : 0;
		item.ornament_idfile     = row[13] ? Strings::ToUnsignedInt(row[13]) : 0;
		item.ornament_hero_model = row[14] ? Strings::ToUnsignedInt(row[14]) : 0;
		item.guid                = row[15] ? Strings::ToUnsignedBigInt(row[15]) : 0;
		items.push_back(item);
	}
	return true;
}

static bool LoadVaultForClient(Client *c, std::vector<NmsVaultItem> &items)
{
	if (!c || !NmsVaultLoad(c->CharacterID(), items)) {
		if (c) {
			c->Message(Chat::Red, "[NMS] Could not read your vault.");
		}
		return false;
	}
	return true;
}

const NmsVaultItem *NmsVaultFind(const std::vector<NmsVaultItem> &items, int slot, int bag_slot)
{
	for (const auto &item : items) {
		if (item.slot == slot && item.bag_slot == bag_slot) {
			return &item;
		}
	}
	return nullptr;
}

bool NmsVaultSaveItem(uint32 character_id, const NmsVaultItem &item)
{
	if (!EnsureTables()) {
		return false;
	}

	auto results = database.QueryDatabase(fmt::format(
		"REPLACE INTO character_nms_vault "
		"(character_id, slot, bag_slot, item_id, charges, aug1, aug2, aug3, aug4, aug5, aug6, "
		"instnodrop, custom_data, ornament_icon, ornament_idfile, ornament_hero_model, guid) "
		"VALUES ({}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, '{}', {}, {}, {}, {})",
		character_id,
		item.slot,
		item.bag_slot,
		item.item_id,
		item.charges,
		item.aug[0],
		item.aug[1],
		item.aug[2],
		item.aug[3],
		item.aug[4],
		item.aug[5],
		item.attuned ? 1 : 0,
		// custom_data is free-form text written by quest scripts - the only non-numeric
		// value in this statement, and the only one that must be escaped.
		Strings::Escape(item.custom_data),
		item.ornament_icon,
		item.ornament_idfile,
		item.ornament_hero_model,
		item.guid
	));
	if (results.Success()) {
		return true;
	}
	return ReadVaultRowState(character_id, item) == VaultRowState::Match;
}

bool NmsVaultDeleteItem(uint32 character_id, int slot, int bag_slot)
{
	if (!EnsureTables()) {
		return false;
	}

	if (bag_slot == 0) {
		auto results = database.QueryDatabase(fmt::format(
			"DELETE FROM character_nms_vault WHERE character_id = {} AND slot = {}",
			character_id,
			slot
		));
		return results.Success() && results.RowsAffected() > 0;
	}

	auto results = database.QueryDatabase(fmt::format(
		"DELETE FROM character_nms_vault WHERE character_id = {} AND slot = {} AND bag_slot = {}",
		character_id,
		slot,
		bag_slot
	));
	return results.Success() && results.RowsAffected() > 0;
}

// ---- script-window panel (live-NMS style boxes; nms_window framework) ----

static int VaultWindowPageBase(int page)
{
	if (page >= 1 && page <= 6) {
		return (page - 1) * 10 + 1;
	}
	if (page == 7) {
		return NMS_VAULT_CLICKY_BEGIN;
	}
	if (page == 8) {
		return 71;
	}
	if (page == 10) {
		return NMS_VAULT_BATTLE_BEGIN;
	}
	return NMS_VAULT_PROC_PRIMARY;
}

static int VaultWindowPageSlots(int page)
{
	return page == 9 ? 7 : 10;
}

static std::string VaultWindowPageLabel(int page)
{
	if (page >= 1 && page <= 6) {
		return fmt::format("Bag {}", page);
	}
	if (page == 7) {
		return "Clicky 1";
	}
	if (page == 8) {
		return "Clicky 2";
	}
	if (page == 10) {
		return "BattleClicky";
	}
	return "Proc Locker";
}

// Builds (or rebuilds) the vault panel for the client's current page. Returns
// false when the script panel is off (Custom:NMSVaultScriptPanel, default off —
// the vault ships as the classic native list) or the client cannot render
// script windows, so the caller falls back to the classic VAULTDATA chat lines.
static bool NmsVaultRefreshWindowPanel(Client *c, int open_page, const std::vector<NmsVaultItem> &items)
{
	auto &wins = EQ::NMS::GetWindows(c);
	if (!RuleB(Custom, NMSVaultScriptPanel) || !wins.Capable() || !RuleB(Custom, NMSWindowEnabled)) {
		return false;
	}

	const std::string key = fmt::format("vault_{}", c->CharacterID());
	// The live NMS vault is a wide window: ten page tabs share one row and the
	// slot boxes stay square. At 400px the tabs wrapped to three rows and the
	// grid read as a single dark slab, so size for the row, not for a dialog.
	// 760 fits the longer "BattleClicky" tab in the same row as the rest.
	const int wid = wins.Open(key, "Nautilus Vault", 760, 420, EQ::NMS::WFNoResize);
	if (!wid) {
		return false;
	}

	wins.SetStyle(wid, "#101018", "#3E4A6E", 4, 1);
	wins.Clear(wid);

	// bank / merchant row (default grey face; solid gold reads as a progress bar)
	wins.AddButton(wid, "Bank", 900, "");
	wins.AddSameLine(wid);
	wins.AddButton(wid, "Merchant", 901, "");

	// page tabs: ten in one row, selected one lit the live-NMS blue
	for (int page = 1; page <= 10; ++page) {
		if (page > 1) {
			wins.AddSameLine(wid);
		}
		wins.AddButton(wid, VaultWindowPageLabel(page), page,
			page == open_page ? "#5AA9E6" : "");
	}

	// hint line sits between the tabs and the boxes, as on the live server
	int used = 0;
	for (int i = 0; i < VaultWindowPageSlots(open_page); ++i) {
		if (NmsVaultFind(items, VaultWindowPageBase(open_page) + i, 0)) {
			used++;
		}
	}
	const char *hint = "Put an item on your cursor and click an empty box to deposit it. Click an item to withdraw it.";
	if (open_page == 9) {
		hint = "Boxes 1-3 override your proc/shield. Boxes 4-7 (Foci/Skill Mod) lend skill mods, instrument mods and focus effects.";
	} else if (open_page == 7 || open_page == 8) {
		hint = "Clicky buffs parked in these boxes re-apply automatically on zone-in. "
			"Charged clickies spend one charge each time they apply.";
	} else if (open_page == 10) {
		hint = "Hostile clickies only, single-target or area. They fire at a new target on your "
			"first melee, ranged, ability or damaging-spell action against it, if the target is not "
			"mezzed, charmed, feared or fleeing. Area clickies affect only valid targets, never "
			"untargetable NPCs. "
			"Each clicky respects its own item recast; charged clickies spend one charge per fire.";
	}
	wins.AddText(wid, fmt::format("{}: {}/{} slots used. {}", VaultWindowPageLabel(open_page), used,
		VaultWindowPageSlots(open_page), hint), "#D9A641", true);

	// slot row: the live vault lays every box out in ONE row of numbered cells,
	// not a wrapped grid, so the page reads the same shape on every tab
	const int cols = VaultWindowPageSlots(open_page);
	const int count = cols;
	const int rows = 1;
	const int base = VaultWindowPageBase(open_page);
	const int cell = 38;   // matches the live box size at this font
	const int gx = 8;
	const int gy = 8;

	int canvas = wins.AddCanvas(wid, gx * 2 + cols * cell + 2, gy * 2 + rows * cell + 2);
	if (canvas >= 0) {
		wins.BeginCanvasFrame(wid, canvas);

		const uint32_t occupied_argb = 0xFF44527A;
		const uint32_t empty_argb    = 0xFF1E2230;

		// cell fills first (grid piece renders all cells), then per-box icon
		// pieces on top
		std::string colors;
		for (int i = 0; i < cols * rows; ++i) {
			const NmsVaultItem *row = NmsVaultFind(items, base + i, 0);
			if (!colors.empty()) {
				colors.push_back('\x1F');
			}
			colors += fmt::format("{},{}", i, row ? occupied_argb : empty_argb);
		}
		wins.AddCanvasGrid(wid, canvas, gx, gy, cols, rows, cell, cell, 100 + open_page, colors);

		// box numbers in the top-left corner, as the live client draws them
		for (int i = 0; i < cols; ++i) {
			wins.AddCanvasPiece(wid, canvas, EQ::NMS::PieceText,
				gx + i * cell + 3, gy + 1, 0, 0, 0xFF8E97AD, 10, 0, 0,
				fmt::format("{}", i + 1));
		}

		for (int i = 0; i < cols * rows; ++i) {
			const NmsVaultItem *row = NmsVaultFind(items, base + i, 0);
			if (!row) {
				continue;
			}

			// item icon (client art from ItemIcons\<id>.png); the short name
			// rides along as the no-art fallback label
			std::string label;
			uint32 icon_id = 0;
			if (const auto *itm = database.GetItem(row->item_id)) {
				icon_id = itm->Icon;
				label = itm->Name;
				size_t space = label.find(' ');
				if (space != std::string::npos) {
					label.resize(space);
				}
				if (label.size() > 7) {
					label.resize(7);
				}
			}
			if (label.empty()) {
				label = fmt::format("#{}", row->item_id);
			}
			wins.AddCanvasPiece(wid, canvas, EQ::NMS::PieceIcon,
				gx + (i % cols) * cell + 3, gy + (i / cols) * cell + 3,
				cell - 6, cell - 6, 0, icon_id, 0, 0, label);
		}
	}

	wins.Send(wid);
	return true;
}

// Window events for panels keyed "vault_*" (routed from nms_window.cpp).
// Buttons: 1-9 page tabs, 900 Bank, 901 Merchant. Grid: action 100+page with
// the cell index in value - occupied box withdraws, empty box deposits from
// the cursor.
void NmsVaultOnWindowEvent(Client *c, uint8 kind, uint16 action, uint32 value, uint32 window_id)
{
	if (!c || !NmsVaultEnabled()) {
		return;
	}

	if (kind == EQ::NMS::EventButton) {
		if (action >= 1 && action <= 10) {
			NmsVaultHandlePage(c, action);
			return;
		}
		if (action == 900) {
			NmsVaultHandleBank(c);
			EQ::NMS::GetWindows(c).SendLocalAction(static_cast<int>(window_id), 1);
			return;
		}
		if (action == 901) {
			NmsVaultHandleMerchant(c);
			return;
		}
		return;
	}

	if (kind == EQ::NMS::EventGrid && action >= 101 && action <= 110) {
		const int page = action - 100;
		const int cell = static_cast<int>(value);
		if (cell < 0 || cell >= VaultWindowPageSlots(page)) {
			return;
		}
		const int slot = VaultWindowPageBase(page) + cell;

		std::vector<NmsVaultItem> items;
		if (!NmsVaultLoad(c->CharacterID(), items)) {
			return;
		}

		if (NmsVaultFind(items, slot, 0)) {
			NmsVaultHandleWithdraw(c, slot, 0);
			return;
		}

		if (c->GetInv().GetItem(EQ::invslot::slotCursor)) {
			NmsVaultHandleDeposit(c, slot);
			return;
		}

		c->Message(Chat::White, "[NMS] Put an item on your cursor and click an empty box to deposit it.");
	}
}

void NmsVaultSendRefresh(Client *c, int open_page)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables()) {
		return;
	}

	std::vector<NmsVaultItem> items;
	if (!NmsVaultLoad(c->CharacterID(), items)) {
		return;
	}

	// Patched clients get the script-window panel (live-NMS style boxes) only
	// when Custom:NMSVaultScriptPanel is on (default off); everyone else keeps
	// the classic SIDL listbox fed by VAULTDATA lines.
	if (NmsVaultRefreshWindowPanel(c, open_page, items)) {
		return;
	}

	SendLine(c, "VAULTDATA|CLEAR");
	for (const auto &row : items) {
		if (row.bag_slot != 0) {
			continue;
		}
		const auto *item = database.GetItem(row.item_id);
		if (!item) {
			continue;
		}

		const int page = NmsVaultPageForSlot(row.slot);
		const bool is_bag = item->IsClassBag();
		const int bag_slots = is_bag ? item->BagSlots : 0;
		const std::string bag_contents = is_bag ? BagContentsField(items, row.slot) : "";

		SendLine(c, fmt::format(
			"VAULTDATA|ADD|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}|{}",
			page,
			row.slot,
			row.item_id,
			row.charges,
			item->Icon,
			SanitizeField(item->Name),
			bag_contents,
			row.aug[0],
			row.aug[1],
			row.aug[2],
			row.aug[3],
			row.aug[4],
			row.aug[5],
			item->NoDrop == 0 ? 1 : 0,
			bag_slots
		));
	}

	if (open_page < 1) {
		open_page = 1;
	}
	SendLine(c, fmt::format("VAULTDATA|OPEN|{}", open_page));
}

void NmsVaultHandlePage(Client *c, int page)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables()) {
		return;
	}
	// Clamp both ends. The page set is fixed at 1-10 (NmsVaultPageForSlot), and this value is
	// player-supplied - it is formatted straight into VAULTDATA|OPEN|{} and handed to the
	// client add-on, whose parser is not in this repo.
	if (page < NMS_VAULT_PAGE_MIN) {
		page = NMS_VAULT_PAGE_MIN;
	}
	if (page > NMS_VAULT_PAGE_MAX) {
		page = NMS_VAULT_PAGE_MAX;
	}
	NmsVaultSendRefresh(c, page);
}

static EQ::ItemInstance *PeekCursor(Client *c)
{
	auto *cursor = c->GetInv().GetItem(EQ::invslot::slotCursor);
	if (!cursor) {
		c->Message(Chat::Red, "[NMS] Put an item on your cursor first.");
		return nullptr;
	}
	return cursor;
}

void NmsVaultHandleDeposit(Client *c, int slot)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables() || !NmsVaultSlotValid(slot)) {
		return;
	}

	std::vector<NmsVaultItem> items;
	if (!LoadVaultForClient(c, items)) {
		return;
	}
	if (VaultSlotOccupied(items, slot)) {
		c->Message(Chat::Red, "[NMS] That vault slot is not empty.");
		return;
	}

	auto *cursor = PeekCursor(c);
	if (!cursor) {
		return;
	}
	if (RefuseArmoryDeposit(c, cursor)) {
		return;
	}
	if (RefuseBattleClickyDeposit(c, slot, cursor->GetItem())) {
		return;
	}
	if (RefuseClickyClassLockDeposit(c, slot, cursor)) {
		return;
	}
	if (slot >= NMS_VAULT_MOD_BEGIN && cursor->IsClassBag()) {
		c->Message(Chat::Red, "[NMS] Cannot deposit a container into that slot.");
		return;
	}

	auto *taken = TakeCursorIfPersisted(c);
	if (!taken) {
		c->Message(Chat::Red, "[NMS] Could not remove that item from your cursor.");
		return;
	}
	if (!SaveVaultSlot(c->CharacterID(), slot, taken)) {
		RestoreTakenCursor(c, taken);
		c->Message(Chat::Red, "[NMS] Could not save that item to the vault.");
		return;
	}
	safe_delete(taken);
	AfterVaultMutation(c, slot, {});
	NmsVaultSendRefresh(c, NmsVaultPageForSlot(slot));
}

void NmsVaultHandleWithdraw(Client *c, int slot, int quantity)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables() || !NmsVaultSlotValid(slot)) {
		return;
	}

	std::vector<NmsVaultItem> items;
	if (!LoadVaultForClient(c, items)) {
		return;
	}
	const auto *row = NmsVaultFind(items, slot, 0);
	if (!row) {
		c->Message(Chat::Red, "[NMS] That vault slot is empty.");
		return;
	}

	auto *inst = MakeInstance(*row);
	if (!inst) {
		c->Message(Chat::Red, "[NMS] Could not recreate that vault item.");
		return;
	}

	std::vector<NmsVaultItem> snapshot;
	for (const auto &inner : items) {
		if (inner.slot != slot) {
			continue;
		}
		snapshot.push_back(inner);
		if (inner.bag_slot <= 0) {
			continue;
		}
		// Re-validate the DB-sourced bag slot. The deposit path checks this, but the whole
		// bag withdraw re-reads rows and trusted them: an index at or beyond the bag's
		// BagSlots is dropped by UpdateInventorySlot's `i < BagSlots` loop the next time the
		// bag is saved, so the item silently disappears. Reachable from a hand-edited row or
		// from an item whose BagSlots shrank in item data after the deposit.
		if (!ParentIsBagWithSlot(items, slot, inner.bag_slot)) {
			LogError(
				"NmsVault: character {} slot {} has an out-of-range bag_slot {}; refusing the withdraw",
				c->CharacterID(),
				slot,
				inner.bag_slot
			);
			safe_delete(inst);
			c->Message(Chat::Red, "[NMS] That vault bag has a damaged entry - contact a GM.");
			return;
		}

		auto *bag_item = MakeInstance(inner);
		if (!bag_item) {
			safe_delete(inst);
			c->Message(Chat::Red, "[NMS] Could not recreate that vault bag.");
			return;
		}
		const uint8 bag_index = static_cast<uint8>(inner.bag_slot - 1);
		inst->PutItem(bag_index, *bag_item);
		safe_delete(bag_item);
		if (!inst->GetItem(bag_index)) {
			safe_delete(inst);
			c->Message(Chat::Red, "[NMS] Could not recreate that vault bag.");
			return;
		}
	}

	const NmsVaultItem original = *row;
	// Only a STACKABLE item may be split: there, charges is the stack size and taking one
	// leaves the rest behind. On a non-stackable item charges is the charge count of a
	// single physical item (a 20-charge clicky), so splitting it would hand the player a
	// second physical item and leave the original in the vault - duplication, repeatable
	// once per charge. Stock uses this exact test for the same reason (corpse.cpp:1703:
	// `count = inst->IsStackable() ? inst->GetCharges() : 1`).
	const bool one_charge = quantity == 1 && original.charges > 1 && inst->IsStackable();
	if (one_charge) {
		inst->SetCharges(1);
		NmsVaultItem remain = original;
		remain.charges = static_cast<int16>(original.charges - 1);
		// The withdrawn instance keeps the original serial; the remainder must NOT, or the
		// two halves of the split would both be live with the same one. Serials are what the
		// Bazaar uses to tell otherwise-identical stacks apart (item_instance.cpp), so a
		// collision is the one thing they cannot have. Zero means "assign a fresh serial on
		// the next withdraw" - MakeInstance only restores a stored serial when guid != 0.
		remain.guid = 0;
		if (!NmsVaultSaveItem(c->CharacterID(), remain)) {
			c->Message(Chat::Red, "[NMS] Could not update that vault item.");
			safe_delete(inst);
			return;
		}
	}
	else if (!NmsVaultDeleteItem(c->CharacterID(), slot, 0)) {
		c->Message(Chat::Red, "[NMS] Could not update that vault item.");
		safe_delete(inst);
		return;
	}

	const int16 before = inst->GetCharges();
	if (!DeliverToPlayer(c, inst)) {
		const int16 left = inst->GetCharges();
		RestoreWithdrawOnFail(c, inst, before, original, one_charge, &snapshot);
		if (left >= before) {
			c->Message(Chat::Red, "[NMS] Your inventory is full.");
			safe_delete(inst);
			return;
		}
	}

	std::vector<uint16> fade_spells;
	CollectClickySpells(items, slot, fade_spells);

	safe_delete(inst);
	AfterVaultMutation(c, slot, fade_spells);
	NmsVaultSendRefresh(c, NmsVaultPageForSlot(slot));
}

void NmsVaultHandleDepositBagItem(Client *c, int slot, int bag_slot)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables() || !NmsVaultSlotValid(slot)) {
		return;
	}

	std::vector<NmsVaultItem> items;
	if (!LoadVaultForClient(c, items)) {
		return;
	}
	if (!ParentIsBagWithSlot(items, slot, bag_slot)) {
		c->Message(Chat::Red, "[NMS] There is no bag in that vault slot.");
		return;
	}
	if (NmsVaultFind(items, slot, bag_slot)) {
		c->Message(Chat::Red, "[NMS] That bag slot is not empty.");
		return;
	}

	auto *inst = PeekCursor(c);
	if (!inst) {
		return;
	}
	if (RefuseArmoryDeposit(c, inst)) {
		return;
	}
	if (inst->IsClassBag()) {
		c->Message(Chat::Red, "[NMS] Cannot deposit a container into a vault bag.");
		return;
	}
	if (RefuseClickyClassLockDeposit(c, slot, inst)) {
		return;
	}

	auto *taken = TakeCursorIfPersisted(c);
	if (!taken) {
		c->Message(Chat::Red, "[NMS] Could not remove that item from your cursor.");
		return;
	}
	auto row = FromInstance(slot, bag_slot, taken);
	if (!NmsVaultSaveItem(c->CharacterID(), row)) {
		if (!FinishFailedVaultChildWrite(c->CharacterID(), row)) {
			RestoreTakenCursor(c, taken);
			c->Message(Chat::Red, "[NMS] Could not save that item to the vault.");
			return;
		}
	}
	safe_delete(taken);
	AfterVaultMutation(c, slot, {});
	NmsVaultSendRefresh(c, NmsVaultPageForSlot(slot));
}

void NmsVaultHandleWithdrawBagItem(Client *c, int slot, int bag_slot, int quantity)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables() || !NmsVaultSlotValid(slot)) {
		return;
	}

	std::vector<NmsVaultItem> items;
	if (!LoadVaultForClient(c, items)) {
		return;
	}
	if (!ParentIsBagWithSlot(items, slot, bag_slot)) {
		c->Message(Chat::Red, "[NMS] There is no bag in that vault slot.");
		return;
	}

	const auto *row = NmsVaultFind(items, slot, bag_slot);
	if (!row) {
		c->Message(Chat::Red, "[NMS] That bag slot is empty.");
		return;
	}

	auto *inst = MakeInstance(*row);
	if (!inst) {
		return;
	}

	const NmsVaultItem original = *row;
	// Stackable-only split, and the remainder gets a fresh serial - see the identical block
	// in NmsVaultHandleWithdraw for why on both counts.
	const bool one_charge = quantity == 1 && original.charges > 1 && inst->IsStackable();
	if (one_charge) {
		inst->SetCharges(1);
		NmsVaultItem remain = original;
		remain.charges = static_cast<int16>(original.charges - 1);
		remain.guid = 0;
		if (!NmsVaultSaveItem(c->CharacterID(), remain)) {
			c->Message(Chat::Red, "[NMS] Could not update that vault item.");
			safe_delete(inst);
			return;
		}
	}
	else if (!NmsVaultDeleteItem(c->CharacterID(), slot, bag_slot)) {
		c->Message(Chat::Red, "[NMS] Could not update that vault item.");
		safe_delete(inst);
		return;
	}

	const int16 before = inst->GetCharges();
	if (!DeliverToPlayer(c, inst)) {
		const int16 left = inst->GetCharges();
		RestoreWithdrawOnFail(c, inst, before, original, one_charge, nullptr);
		if (left >= before) {
			c->Message(Chat::Red, "[NMS] Your inventory is full.");
			safe_delete(inst);
			return;
		}
	}

	std::vector<uint16> fade_spells;
	if (slot >= NMS_VAULT_CLICKY_BEGIN && slot <= NMS_VAULT_CLICKY_END) {
		const auto *item = database.GetItem(original.item_id);
		if (IsVaultClicky(item)) {
			fade_spells.push_back(static_cast<uint16>(item->Click.Effect));
		}
	}

	safe_delete(inst);
	AfterVaultMutation(c, slot, fade_spells);
	NmsVaultSendRefresh(c, NmsVaultPageForSlot(slot));
}

void NmsVaultHandleBank(Client *c)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables()) {
		return;
	}

	c->SetNmsVaultBank(true);
	bank_anchor[c->CharacterID()] = BankAnchor{c->GetX(), c->GetY(), c->GetZ()};

	auto outapp = new EQApplicationPacket(OP_BankerChange, sizeof(BankerChange_Struct));
	auto *bc = reinterpret_cast<BankerChange_Struct *>(outapp->pBuffer);
	bc->copper = c->GetPP().copper;
	bc->silver = c->GetPP().silver;
	bc->gold = c->GetPP().gold;
	bc->platinum = c->GetPP().platinum;
	bc->copper_bank = c->GetPP().copper_bank;
	bc->silver_bank = c->GetPP().silver_bank;
	bc->gold_bank = c->GetPP().gold_bank;
	bc->platinum_bank = c->GetPP().platinum_bank;
	c->QueuePacket(outapp);
	safe_delete(outapp);

	// Inventory:LazyLoadBank keeps bank and shared-bank items from the client until they
	// stand near a real banker, so a vault bank opened anywhere else would show whatever
	// the client last had cached. Deliver both banks the same way BulkSendInventoryItems
	// does when the rule is off - one ItemPacketTrade per occupied slot.
	for (int16 slot_id = EQ::invslot::BANK_BEGIN; slot_id <= EQ::invslot::BANK_END; ++slot_id) {
		const EQ::ItemInstance *inst = c->GetInv().GetItem(slot_id);
		if (inst) {
			c->SendItemPacket(slot_id, inst, ItemPacketType::ItemPacketTrade);
		}
	}
	for (int16 slot_id = EQ::invslot::SHARED_BANK_BEGIN; slot_id <= EQ::invslot::SHARED_BANK_END; ++slot_id) {
		const EQ::ItemInstance *inst = c->GetInv().GetItem(slot_id);
		if (inst) {
			c->SendItemPacket(slot_id, inst, ItemPacketType::ItemPacketTrade);
		}
	}
}

void NmsVaultHandleMerchant(Client *c)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables()) {
		return;
	}

	if (c->GetNmsVaultMerchantId()) {
		if (auto *existing = entity_list.GetNPCByID(static_cast<uint16>(c->GetNmsVaultMerchantId()))) {
			c->SetNmsVaultMerchant(true);
			auto outapp = new EQApplicationPacket(OP_ShopRequest, sizeof(MerchantClick_Struct));
			auto *mco = reinterpret_cast<MerchantClick_Struct *>(outapp->pBuffer);
			mco->npc_id = existing->GetID();
			mco->player_id = 0;
			mco->command = MerchantActions::Open;
			mco->rate = 1.0f;
			mco->tab_display = 1;
			c->QueuePacket(outapp);
			safe_delete(outapp);
			c->SetMerchantSessionEntityID(existing->GetID());
			c->BulkSendMerchantInventory(existing->MerchantType, existing->GetNPCTypeID());
			return;
		}
		c->SetNmsVaultMerchantId(0);
		c->SetNmsVaultMerchant(false);
	}

	// Dedicated vault merchant template (v402): invisible, immune to every damage
	// source, unhateable, untargetable, and stocked from Dorinan's merchantlist so
	// the shop and Recover/Parcels tabs are unchanged. Fall back to the loremaster
	// and then the generic pick if the row is ever renamed or removed (both
	// fallbacks are the unprotected legacy behavior).
	auto pick = content_db.QueryDatabase(
		"SELECT id FROM npc_types WHERE name = 'Vault Merchant' AND merchant_id > 0 LIMIT 1"
	);
	if (!pick.Success() || pick.RowCount() == 0) {
		pick = content_db.QueryDatabase(
			"SELECT id FROM npc_types WHERE name = 'Loremaster_Dorinan' AND merchant_id > 0 LIMIT 1"
		);
	}
	if (!pick.Success() || pick.RowCount() == 0) {
		pick = content_db.QueryDatabase(
			"SELECT id FROM npc_types WHERE `class` = 41 AND merchant_id > 0 "
			"ORDER BY is_parcel_merchant DESC, id LIMIT 1"
		);
	}
	if (!pick.Success() || pick.RowCount() == 0) {
		c->Message(Chat::Red, "[NMS] No merchant template is available to open.");
		return;
	}

	const uint32 npc_id = Strings::ToUnsignedInt(pick.begin()[0]);
	const auto *npc_type = content_db.LoadNPCTypesData(npc_id);
	if (!npc_type) {
		c->Message(Chat::Red, "[NMS] Could not load a merchant template.");
		return;
	}

	auto *npc = new NPC(npc_type, nullptr, c->GetPosition(), GravityBehavior::Flying);
	entity_list.AddNPC(npc, true, true);
	npc->SetInvisible(1);
	c->SetNmsVaultMerchantId(npc->GetID());
	c->SetNmsVaultMerchant(true);

	auto outapp = new EQApplicationPacket(OP_ShopRequest, sizeof(MerchantClick_Struct));
	auto *mco = reinterpret_cast<MerchantClick_Struct *>(outapp->pBuffer);
	mco->npc_id = npc->GetID();
	mco->player_id = 0;
	mco->command = MerchantActions::Open;
	mco->rate = 1.0f;
	mco->tab_display = 1;
	c->QueuePacket(outapp);
	safe_delete(outapp);
	c->SetMerchantSessionEntityID(npc->GetID());
	c->BulkSendMerchantInventory(npc->MerchantType, npc->GetNPCTypeID());
}

bool NmsVaultBankAccess(Client *c)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables() || !c->GetNmsVaultBank()) {
		return false;
	}

	// Bounded to where the window was opened, using the same range stock allows from a banker
	// NPC (USE_NPC_RANGE2). Deliberately a pure query: this is called from nine sites,
	// several of them inside OPMoveCoin's multi-step coin moves, so it must not mutate
	// session state part-way through an operation. Walking away therefore SUSPENDS vault
	// banking rather than ending it - which is also how a real banker behaves, since you can
	// walk back and resume. No anchor means no open session.
	auto it = bank_anchor.find(c->CharacterID());
	if (it == bank_anchor.end()) {
		return false;
	}

	const float dx = c->GetX() - it->second.x;
	const float dy = c->GetY() - it->second.y;
	const float dz = c->GetZ() - it->second.z;
	return ((dx * dx) + (dy * dy) + (dz * dz)) <= static_cast<float>(USE_NPC_RANGE2);
}

bool NmsVaultIsMerchant(Client *c, uint16 entity_id)
{
	return c
		&& NmsVaultEnabled()
		&& EnsureTables()
		&& c->GetNmsVaultMerchant()
		&& entity_id
		&& c->GetNmsVaultMerchantId() == entity_id;
}

int NmsVaultTryDepositInstance(Client *c, EQ::ItemInstance *inst)
{
	if (!c || !inst || !NmsVaultEnabled() || !EnsureTables()) {
		return 0;
	}
	if (RefuseArmoryDeposit(c, inst)) {
		return 0;
	}

	std::vector<NmsVaultItem> items;
	if (!NmsVaultLoad(c->CharacterID(), items)) {
		return 0;
	}
	int slot = 0;
	for (int candidate = NMS_VAULT_SLOT_MIN; candidate <= 60; ++candidate) {
		if (!VaultSlotOccupied(items, candidate)) {
			slot = candidate;
			break;
		}
	}
	if (!slot) {
		return 0;
	}

	if (!SaveVaultSlot(c->CharacterID(), slot, inst)) {
		return 0;
	}
	AfterVaultMutation(c, slot, {});
	NmsVaultSendRefresh(c, NmsVaultPageForSlot(slot));
	return slot;
}

void NmsVaultApplyClickies(Client *c)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables()) {
		return;
	}

	std::vector<NmsVaultItem> items;
	if (!NmsVaultLoad(c->CharacterID(), items)) {
		return;
	}
	for (const auto &row : items) {
		if (row.bag_slot != 0
			|| row.slot < NMS_VAULT_CLICKY_BEGIN
			|| row.slot > NMS_VAULT_CLICKY_END) {
			continue;
		}
		auto apply_row = [&](const NmsVaultItem &vault_row) {
			const auto *item = database.GetItem(vault_row.item_id);
			if (!item) {
				return;
			}
			VaultClickyEntry entry;
			entry.item_id = vault_row.item_id;
			entry.slot = vault_row.slot;
			entry.bag_slot = vault_row.bag_slot;
			entry.charges = vault_row.charges;
			ApplyVaultClicky(c, entry, item);
		};
		apply_row(row);
		for (const auto &inner : items) {
			if (inner.slot != row.slot || inner.bag_slot <= 0) {
				continue;
			}
			apply_row(inner);
		}
	}
}

// Runs on the client's buff tic. Brings back vault clicky buffs lost to a dispel or death, and
// picks up an item as soon as it is deposited, since depositing rebuilds the cache. Songs pulse
// on every tic (that is what a song does); the rest only needs the 60-second sweep. Also drops
// vault-owned permanent buffs whose clicky just became class-locked (rule turned on or a class
// was removed) - see FadeStaleVaultClickyBuffs.
void NmsVaultKeepClickies(Client *c)
{
	if (!c || !NmsVaultEnabled()) {
		return;
	}
	auto cached = locker_cache.find(c->CharacterID());
	if (cached == locker_cache.end() || cached->second.clicky_items.empty()) {
		return;
	}
	const time_t now = time(nullptr);
	const bool sweep = now >= cached->second.next_clicky_check;
	if (sweep) {
		cached->second.next_clicky_check = now + 60;
	}

	// Clean up vault-owned permanent buffs whose clicky became class-locked or ran out
	// of charges, and make sure a finite item never inherits a stale permanent copy.
	FadeStaleVaultClickyBuffs(c, cached->second);

	// Snapshot the list: ApplyVaultClicky can spend a charge and update/remove cache
	// entries, so iterating the live vector could invalidate the reference.
	const std::vector<VaultClickyEntry> clicky_entries = cached->second.clicky_items;
	for (const auto &cached_entry : clicky_entries) {
		VaultClickyEntry entry = cached_entry;
		const auto *item = database.GetItem(entry.item_id);
		if (!CanUseVaultClicky(c, item, entry.charges)) {
			continue;
		}
		const auto spell_id = static_cast<uint16>(item->Click.Effect);
		if (VaultItemUsesCharges(item)) {
			// Finite-charge clickies keep autoloading/keeping while charges remain, but
			// each application (or re-application after a dispel/death) is a real cast:
			// ApplyVaultClicky bills one charge and casts at the spell's natural duration.
			// Affecting an already-running buff is free and does not extend it.
			if (IsPulsingVaultClicky(spell_id)) {
				ApplyVaultClicky(c, entry, item);
			}
			else if (sweep && IsPermanentVaultClicky(spell_id)) {
				ApplyVaultClicky(c, entry, item);
			}
			continue;
		}
		if (IsPulsingVaultClicky(spell_id)) {
			PulseVaultClickySong(c, spell_id);
		}
		else if (sweep && IsPermanentVaultClicky(spell_id)) {
			KeepVaultClickyBuff(c, spell_id);
			KeepVaultClickyOnGroup(c, spell_id);
		}
	}
}

void NmsVaultBattleClickyOnAction(Client *c, Mob *target)
{
	if (!c || !target) {
		return;
	}
	BattleClickyQueue(c, target);
}

void NmsVaultBattleClickyProcess(Client *c)
{
	if (!c) {
		return;
	}
	BattleClickyDrain(c);
}

void NmsVaultOnZoneIn(Client *c)
{
	if (!c) {
		return;
	}
	DepopVaultMerchant(c);
	c->SetNmsVaultBank(false);
	c->SetNmsVaultMerchant(false);
	c->SetNmsVaultMerchantId(0);
	bank_anchor.erase(c->CharacterID());
	battle_clicky_state.erase(c->CharacterID());
	NmsVaultRefreshCache(c);

	// The locker cache is populated here, but zone-in's own CalcBonuses has already run by
	// this point (Handle_Connect_OP_ZoneEntry precedes ClientReady in the connect sequence),
	// so without this the slot-82 bonuses were missing until some unrelated event - a buff
	// fade, an equipment change - happened to recalculate. Only worth a recalc when the
	// character actually has a locker item, since CalcBonuses is not cheap.
	// Only the SECONDARY locker slot feeds NmsVaultApplyLockerBonuses. Primary and ranged
	// feed NmsVaultProcItem, which is read live on each swing and needs no recalculation.
	auto cached = locker_cache.find(c->CharacterID());
	if (cached != locker_cache.end()) {
		// The locker cache loads after connect-time CalcBonuses, so any occupied slot
		// that feeds bonuses (82 shield, 84-87 mods) needs its own recalc here.
		bool has_bonus_slot = cached->second.secondary != 0;
		for (int i = 0; i < 4 && !has_bonus_slot; ++i) {
			has_bonus_slot = cached->second.mods[i].item_id != 0;
		}
		if (has_bonus_slot) {
			c->CalcBonuses();
		}
	}

	NmsVaultApplyClickies(c);

	// Zone-in also loads persisted buffs (LoadBuffs runs before CompleteConnect), so a
	// permanent vault clicky that is class-locked or depleted now would stay up until the
	// next buff tic. Fade it here too rather than leaving a stale copy for up to 6 seconds.
	{
		auto zonein = locker_cache.find(c->CharacterID());
		if (zonein != locker_cache.end()) {
			FadeStaleVaultClickyBuffs(c, zonein->second);
		}
	}

	NmsVaultGrantArmory(c);
}

void NmsVaultGrantArmory(Client *c)
{
	if (!c || !NmsVaultEnabled() || !EnsureTables()) {
		return;
	}
	const auto *item = database.GetItem(NMS_VAULT_ARMORY_ITEM_ID);
	if (!item) {
		return;
	}
	if (CharacterHasArmory(c)) {
		return;
	}
	if (VaultHasArmory(c->CharacterID()) != ArmoryPresence::Absent) {
		return;
	}
	if (CorpseHasArmory(c->CharacterID()) != ArmoryPresence::Absent) {
		return;
	}

	int16 slot = c->GetInv().FindFirstFreeSlotThatFitsItem(item);
	if (!SlotFitsArmoryGrant(slot)) {
		// SaveCursor persists at most CURSOR_BAG_COUNT entries and still returns true
		// when it drops the rest. Do not append a 201st in-memory ghost.
		if (c->GetInv().CursorSize() >= EQ::invbag::CURSOR_BAG_COUNT) {
			return;
		}
		slot = EQ::invslot::slotCursor;
	}

	auto *inst = database.CreateItem(item, item->MaxCharges);
	if (!inst) {
		return;
	}
	const bool saved = c->PutItemInInventory(slot, *inst, true);
	safe_delete(inst);
	if (!saved) {
		if (slot != EQ::invslot::slotCursor) {
			c->DeleteItemInInventory(slot, 0, true);
		}
		return;
	}
	if (slot == EQ::invslot::slotCursor && !CursorPersisted(c)) {
		return;
	}
	if (!CharacterHasArmory(c)) {
		return;
	}

	c->Message(
		Chat::Yellow,
		"[NMS] The Nautilus Vault has been bound to you. Right-click it to open storage, bank, merchant, Proc Locker, and clickies."
	);
}

bool NmsVaultTryOpenFromItem(Client *c, uint32 item_id)
{
	if (!c || !NmsVaultIsArmoryItem(item_id)) {
		return false;
	}
	if (!NmsVaultEnabled() || !EnsureTables()) {
		c->Message(Chat::Red, "[NMS] The Nautilus Vault is sealed.");
		return true;
	}
	NmsVaultHandlePage(c, 1);
	return true;
}

void NmsVaultOnClientDestroy(Client *c)
{
	if (!c) {
		return;
	}

	// Logout and link-death both land here. DepopVaultMerchant was previously reachable only
	// from zone-in and SendMerchantEnd, so camping with the vault shop open left a real NPC
	// entity spawned at the player's position for the life of the zone process, one per
	// occurrence. The cache entries are keyed by character id with no tie to a live Client,
	// so they also have to go: left behind, a re-login into the same zone process would read
	// the previous session's locker state at CalcBonuses time.
	DepopVaultMerchant(c);
	locker_cache.erase(c->CharacterID());
	battle_clicky_state.erase(c->CharacterID());
	bank_anchor.erase(c->CharacterID());
}

void NmsVaultOnMerchantEnd(Client *c)
{
	DepopVaultMerchant(c);
}

const EQ::ItemData *NmsVaultProcItem(Client *c, uint16 hand)
{
	if (!c || !NmsVaultEnabled()) {
		return nullptr;
	}

	auto it = locker_cache.find(c->CharacterID());
	if (it == locker_cache.end()) {
		return nullptr;
	}

	uint32 item_id = 0;
	if (hand == EQ::invslot::slotPrimary) {
		item_id = it->second.primary;
	}
	else if (hand == EQ::invslot::slotSecondary) {
		item_id = it->second.secondary;
	}
	else if (hand == EQ::invslot::slotRange) {
		item_id = it->second.ranged;
	}

	if (!item_id) {
		return nullptr;
	}

	const auto *item = database.GetItem(item_id);
	if (!item) {
		return nullptr;
	}

	// Same rule as the slot-82 bonuses: a locker item does nothing for a character who is
	// not permitted to wear it, so the locker cannot lend one class another class's proc.
	// Two bitmask tests on the per-swing path - IsEquipable is Races & ... && Classes & ...
	// and nothing more (item_data.cpp), so this costs nothing measurable. Item TYPE is
	// deliberately not restricted here: any permitted locker item overrides the held
	// weapon's proc, which is the intended behaviour.
	if (!item->IsEquipable(c->GetBaseRace(), static_cast<uint16>(c->GetClassesBits()))) {
		return nullptr;
	}
	return item;
}

// Fills out_augs with the equipped locker item's augment ItemData for the hand's locker
// slot (up to max_augs) so TryWeaponProc can roll locker-side aug procs. Read-only on
// the cache: this is called from the per-swing path and must not mutate shared state.
int NmsVaultProcAugs(Client *c, uint16 hand, const EQ::ItemData **out_augs, int max_augs)
{
	if (!c || !out_augs || max_augs <= 0 || !NmsVaultEnabled()) {
		return 0;
	}

	auto it = locker_cache.find(c->CharacterID());
	if (it == locker_cache.end()) {
		return 0;
	}

	const uint32 *aug_ids = nullptr;
	if (hand == EQ::invslot::slotPrimary) {
		aug_ids = it->second.primary_aug;
	}
	else if (hand == EQ::invslot::slotSecondary) {
		aug_ids = it->second.secondary_aug;
	}
	else if (hand == EQ::invslot::slotRange) {
		aug_ids = it->second.ranged_aug;
	}
	if (!aug_ids) {
		return 0;
	}

	int count = 0;
	for (int i = 0; i < 6 && count < max_augs; ++i) {
		if (aug_ids[i] == 0) {
			continue;
		}
		const auto *aug = database.GetItem(aug_ids[i]);
		if (aug) {
			out_augs[count++] = aug;
		}
	}
	return count;
}

void NmsVaultApplyLockerBonuses(Client *c, StatBonuses *b)
{
	if (!c || !b || !NmsVaultEnabled()) {
		return;
	}

	auto it = locker_cache.find(c->CharacterID());
	if (it == locker_cache.end() || !it->second.secondary) {
		return;
	}

	if (!it->second.secondary_is_shield) {
		return;
	}
	if (const auto *worn = c->GetInv().GetItem(EQ::invslot::slotSecondary)) {
		if (worn->GetItem() && worn->GetItem()->ItemType == EQ::item::ItemTypeShield) {
			return;
		}
	}

	auto *inst = database.CreateItem(
		it->second.secondary,
		it->second.secondary_charges,
		it->second.secondary_aug[0],
		it->second.secondary_aug[1],
		it->second.secondary_aug[2],
		it->second.secondary_aug[3],
		it->second.secondary_aug[4],
		it->second.secondary_aug[5]
	);
	if (!inst) {
		return;
	}

	// A locker item grants nothing to a character who could not wear it. The vault is
	// storage, not a way around the class/race gate: this call previously passed
	// is_tribute = true, whose ONLY effect in AddItemBonuses is to skip exactly this check
	// (bonuses.cpp:277), so a Wizard could park a Warrior-only shield in slot 82 and collect
	// its AC, HP, heroics and shield block. Checked here as well as in AddItemBonuses so the
	// SetShieldEquipped() below is covered too - that flag is not gated by the bonus call.
	// IsEquipable takes the multiclass bitmask, so a character holding several classes is
	// judged on all of them (CODEBASE.md 3.1 - never branch on GetClass()).
	// Cast is lossless: player classes run 1..16 and GetPlayerClassBit returns uint16
	// (classes.h), so the whole mask fits. Explicit only to keep MSVC quiet on new code.
	if (!inst->IsEquipable(c->GetBaseRace(), static_cast<uint16>(c->GetClassesBits()))) {
		safe_delete(inst);
		return;
	}

	c->AddItemBonuses(inst, b, false, false, 0, false);
	if (inst->GetItem() && inst->GetItem()->ItemType == EQ::item::ItemTypeShield) {
		c->SetShieldEquipped(true);
	}
	safe_delete(inst);
}

// Applies ONLY an item's instrument mods, skill mods, and focus effect (plus the same
// from its augs) to b - never stats, resists, or any other SPA. Mirrors the BardType
// switch, SkillModValue, and Focus blocks of AddItemBonuses (bonuses.cpp) so a mod-slot
// item behaves exactly like its worn counterpart for those three effects and nothing
// else. The focus block sets FocusEffects[type], which is what lets the parked item's
// focus compete best-wins in GetFocusEffect's locker list (spell_effects.cpp).
static void NmsVaultApplyFilteredItemMods(Client *c, const EQ::ItemInstance *inst, StatBonuses *b, bool is_augment = false)
{
	if (!inst || !inst->IsClassCommon()) {
		return;
	}
	if (is_augment && inst->GetAugmentType() == 0) {
		return;
	}

	const auto *item = inst->GetItem();
	if (!item) {
		return;
	}

	switch (item->BardType) {
		case EQ::item::ItemTypeAllInstrumentTypes: {
			if (item->BardValue > b->singingMod) {
				b->singingMod = item->BardValue;
			}
			if (item->BardValue > b->brassMod) {
				b->brassMod = item->BardValue;
			}
			if (item->BardValue > b->stringedMod) {
				b->stringedMod = item->BardValue;
			}
			if (item->BardValue > b->percussionMod) {
				b->percussionMod = item->BardValue;
			}
			if (item->BardValue > b->windMod) {
				b->windMod = item->BardValue;
			}
			break;
		}
		case EQ::item::ItemTypeSinging: {
			if (item->BardValue > b->singingMod) {
				b->singingMod = item->BardValue;
			}
			break;
		}
		case EQ::item::ItemTypeWindInstrument: {
			if (item->BardValue > b->windMod) {
				b->windMod = item->BardValue;
			}
			break;
		}
		case EQ::item::ItemTypeStringedInstrument: {
			if (item->BardValue > b->stringedMod) {
				b->stringedMod = item->BardValue;
			}
			break;
		}
		case EQ::item::ItemTypeBrassInstrument: {
			if (item->BardValue > b->brassMod) {
				b->brassMod = item->BardValue;
			}
			break;
		}
		case EQ::item::ItemTypePercussionInstrument: {
			if (item->BardValue > b->percussionMod) {
				b->percussionMod = item->BardValue;
			}
			break;
		}
	}

	if (item->SkillModValue != 0 && item->SkillModType <= EQ::skills::HIGHEST_SKILL) {
		if (
			(item->SkillModValue > 0 && b->skillmod[item->SkillModType] < item->SkillModValue) ||
			(item->SkillModValue < 0 && b->skillmod[item->SkillModType] > item->SkillModValue)
			) {
			b->skillmod[item->SkillModType] = item->SkillModValue;
		}
	}

	// Same focus treatment AddItemBonuses gives worn items: apply the focus spell so
	// FocusEffects[type] is set and GetFocusEffect's gate opens. The value itself is
	// not summed here - GetFocusEffect evaluates every candidate (worn and locker)
	// best-wins through CalcFocusEffect, so nothing double counts.
	if (c && item->Focus.Effect > 0 && item->Focus.Type == EQ::item::ItemEffectFocus) {
		c->ApplySpellsBonuses(item->Focus.Effect, item->Focus.Level, b, 0);
	}

	if (!is_augment) {
		for (int r = EQ::invaug::SOCKET_BEGIN; r <= EQ::invaug::SOCKET_END; ++r) {
			const auto *aug_i = inst->GetAugment(r);
			if (aug_i) {
				NmsVaultApplyFilteredItemMods(c, aug_i, b, true);
			}
		}
	}
}

void NmsVaultApplyModBonuses(Client *c, StatBonuses *b)
{
	if (!c || !b || !NmsVaultEnabled() || !RuleB(Custom, ProcLockerModSlots)) {
		return;
	}

	auto it = locker_cache.find(c->CharacterID());
	if (it == locker_cache.end()) {
		return;
	}

	for (int i = 0; i < 4; ++i) {
		const auto &mod = it->second.mods[i];
		if (!mod.item_id) {
			continue;
		}

		auto *inst = database.CreateItem(
			mod.item_id,
			1,
			mod.aug[0],
			mod.aug[1],
			mod.aug[2],
			mod.aug[3],
			mod.aug[4],
			mod.aug[5]
		);
		if (!inst) {
			continue;
		}

		// A parked item lends nothing to a character who could not wear it, and the
		// stock required-level gate applies (AddItemBonuses hard-skips below ReqLevel).
		if (!inst->IsEquipable(c->GetBaseRace(), static_cast<uint16>(c->GetClassesBits()))
			|| c->GetLevel() < inst->GetItemRequiredLevel(true)) {
			safe_delete(inst);
			continue;
		}

		NmsVaultApplyFilteredItemMods(c, inst, b);
		safe_delete(inst);
	}
}

// Fills out with the mod-slot items (and their augs) that carry a valid focus, for
// Mob::GetFocusEffect's per-cast scan. Read-only: hash lookups only, no instances.
int NmsVaultLockerFocusList(Client *c, const EQ::ItemData **out, int max)
{
	if (!c || !out || max <= 0 || !NmsVaultEnabled() || !RuleB(Custom, ProcLockerModSlots)) {
		return 0;
	}

	auto it = locker_cache.find(c->CharacterID());
	if (it == locker_cache.end()) {
		return 0;
	}

	int count = 0;
	for (int i = 0; i < 4 && count < max; ++i) {
		const auto &mod = it->second.mods[i];
		if (!mod.item_id) {
			continue;
		}
		const auto *item = database.GetItem(mod.item_id);
		if (!item) {
			continue;
		}

		// Same gate as NmsVaultApplyModBonuses: a parked item lends nothing to a
		// character who could not wear it. Required level includes its augments,
		// matching GetItemRequiredLevel(true) on the bonus path.
		int required_level = item->ReqLevel;
		for (int j = 0; j < 6; ++j) {
			const auto *req = mod.aug[j] ? database.GetItem(mod.aug[j]) : nullptr;
			if (req && req->ReqLevel > required_level) {
				required_level = req->ReqLevel;
			}
		}
		if (!item->IsEquipable(c->GetBaseRace(), static_cast<uint16>(c->GetClassesBits()))
			|| c->GetLevel() < required_level) {
			continue;
		}

		if (item->Focus.Type == EQ::item::ItemEffectFocus && item->Focus.Effect > 0 && IsValidSpell(item->Focus.Effect)) {
			out[count++] = item;
		}
		for (int j = 0; j < 6 && count < max; ++j) {
			if (!mod.aug[j]) {
				continue;
			}
			const auto *aug = database.GetItem(mod.aug[j]);
			if (aug && aug->Focus.Type == EQ::item::ItemEffectFocus && aug->Focus.Effect > 0 && IsValidSpell(aug->Focus.Effect)) {
				out[count++] = aug;
			}
		}
	}
	return count;
}
