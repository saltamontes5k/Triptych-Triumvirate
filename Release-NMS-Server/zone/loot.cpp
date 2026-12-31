#include "../common/global_define.h"
#include "../common/data_verification.h"

#include "../common/loot.h"
#include "client.h"
#include "entity.h"
#include "mob.h"
#include "npc.h"
#include "zonedb.h"
#include "global_loot_manager.h"
#include "../common/repositories/criteria/content_filter_criteria.h"
#include "../common/repositories/global_loot_repository.h"
#include "quest_parser_collection.h"
#include "sod_progression.h"
#include "../common/sod_solo_loot.h"
#include <algorithm>
#include <optional>

#ifdef _WINDOWS
#define snprintf	_snprintf
#endif

// Spawn-time eligibility gate for a loot source. Shared by AddLootTable() (capture at spawn)
// and RestorePersonalLootTape() (rebuild after a zone-state resume) so the replay tape's
// gates cannot drift apart: load the table, then require it to exist and pass content
// filtering. Returns nullptr when the source is ineligible.
static LoottableRepository::Loottable *LoadEligibleLootTable(uint32 loottable_id)
{
	zone->LoadLootTable(loottable_id);

	auto *l = zone->GetLootTable(loottable_id);
	if (!l) {
		return nullptr;
	}

	auto content_flags = ContentFlags{
		.min_expansion = l->min_expansion,
		.max_expansion = l->max_expansion,
		.content_flags = l->content_flags,
		.content_flags_disabled = l->content_flags_disabled
	};

	return WorldContentService::Instance()->DoesPassContentFiltering(content_flags) ? l : nullptr;
}

void NPC::AddLootTable(uint32 loottable_id, bool is_global)
{
	// check if it's a GM spawn
	if (!npctype_id) {
		return;
	}

	if (m_resumed_from_zone_suspend) {
		LogZoneState("NPC [{}] is resuming from zone suspend, skipping", GetCleanName());
		return;
	}

	// NMS Fabled season: DoUpgradeLoot forces the Legendary tier only for the named's own table,
	// never for global loot. Scoped to this call; AddLootTable is synchronous.
	m_loading_global_loot = is_global;

	if (!is_global) {
		m_loot_copper   = 0;
		m_loot_silver   = 0;
		m_loot_gold     = 0;
		m_loot_platinum = 0;
	}

	const auto *l = LoadEligibleLootTable(loottable_id);
	if (!l) {
		m_loading_global_loot = false;
		return;
	}

	LogLootDetail(
		"Attempting to load loot [{}] loottable [{}] ({}) is_global [{}]",
		GetCleanName(),
		loottable_id,
		l->name,
		is_global
	);

	// NMS personal replay rolls (mode 5): record this table in the replay tape once every
	// early-out has passed, so filtered/skipped tables are never captured. is_global is part
	// of the identity (cash rolls only for the NPC's own table; DoUpgradeLoot's Fabled forcing
	// keys off it). Suppressed while the roll sink is set so a death-time RollIndependentLoot
	// reroll never pollutes the spawn-time tape.
	if (!m_loot_item_sink) {
		m_loot_source_tables.push_back({loottable_id, is_global});
	}

	uint32 min_cash = l->mincash;
	uint32 max_cash = l->maxcash;
	if (min_cash > max_cash) {
		const uint32 t = min_cash;
		min_cash = max_cash;
		max_cash = t;
	}

	uint32 cash = 0;
	if (!is_global) {
		if (max_cash > 0 && l->avgcoin > 0 && EQ::ValueWithin(l->avgcoin, min_cash, max_cash)) {
			const float upper_chance  = static_cast<float>(l->avgcoin - min_cash) /
										static_cast<float>(max_cash - min_cash);
			const float avg_cash_roll = static_cast<float>(zone->random.Real(0.0, 1.0));

			if (avg_cash_roll < upper_chance) {
				cash = zone->random.Int(l->avgcoin, max_cash);
			}
			else {
				cash = zone->random.Int(min_cash, l->avgcoin);
			}
		}
		else {
			cash = zone->random.Int(min_cash, max_cash);
		}
	}

	if (cash != 0) {
		m_loot_platinum = cash / 1000;
		cash -= m_loot_platinum * 1000;

		m_loot_gold = cash / 100;
		cash -= m_loot_gold * 100;

		m_loot_silver = cash / 10;
		cash -= m_loot_silver * 10;

		m_loot_copper = cash;
	}

	const uint32 global_loot_multiplier = RuleI(Zone, GlobalLootMultiplier);
	for (auto    &lte: zone->GetLootTableEntries(loottable_id)) {
		for (uint32 k = 1; k <= (lte.multiplier * global_loot_multiplier); k++) {
			const uint8 drop_limit   = lte.droplimit;
			const uint8 minimum_drop = lte.mindrop;
			const float probability  = lte.probability;

			float drop_chance = 0.0f;
			if (EQ::ValueWithin(probability, 0.0f, 100.0f)) {
				drop_chance = static_cast<float>(zone->random.Real(0.0, 100.0));
			}

			if (probability != 0.0 && (probability == 100.0 || drop_chance <= probability)) {
				AddLootDropTable(lte.lootdrop_id, drop_limit, minimum_drop);
			}
		}
	}

	LogLootDetail(
		"Loaded [{}] Loot Table [{}] is_global [{}]",
		GetCleanName(),
		loottable_id,
		is_global
	);

	m_loading_global_loot = false;
}

// NMS-LOCAL: loot SELECTION, extracted from AddLootDropTable so the same traversal can also
// replay a personal roll (RollPersonalLoot, mode 5) without creating anything.
//
// These two traversals decide WHICH rows come out of a lootdrop; they create nothing.
// Everything that turns a selected row into a real item -- allocating the LootItem, upgrading
// the tier, equipping the NPC, firing packets, updating the equipment light -- stays in
// AddLootDrop()/AddLootDropFixed() or in the caller's callback.
//
// WHY A CALLBACK AND NOT A RETURNED VECTOR
// ---------------------------------------
// AddLootDrop() can call DoUpgradeLoot(), which consumes zone->random. The existing stream
// therefore interleaves selection and materialization:
//
//     chance roll -> AddLootDrop -> (maybe upgrade roll) -> next chance roll
//
// Collecting selections first and materializing afterwards would reorder that stream (all
// selection rolls, then all upgrade rolls) and change which items drop. on_selected is invoked
// SYNCHRONOUSLY, at exactly the points where the previous code called AddLootDrop, so the draw
// order is unchanged.
//
// The callbacks are templates rather than std::function so they inline into the selection
// loops: no type erasure, no indirect branch.
//
// meets_level is injected rather than called directly because the two paths use it
// differently -- the independent path asks for the verbose form (which logs every rejection),
// the weighted path uses the non-verbose default. That asymmetry is preserved deliberately.
template <typename MeetsLevelFn, typename OnSelectedFn>
static void RollLootDropTableIndependent(
	const std::vector<LootdropEntriesRepository::LootdropEntries> &le,
	EQ::Random &rng,
	MeetsLevelFn &&meets_level,
	OnSelectedFn &&on_selected)
{
	// Flat scan: every entry gets `multiplier` independent chances. No weighting, no
	// droplimit, no mindrop. The level check runs AFTER the roll, so the roll is consumed
	// even when the entry is rejected -- moving it would shift the stream.
	for (const auto &e: le) {
		for (int j = 0; j < e.multiplier; ++j) {
			if (rng.Real(0.0, 100.0) <= e.chance && meets_level(e, true)) {
				// Passed through unchanged, including a null result. The previous code
				// dereferenced it in both AddLootDrop and the log below; that hazard is
				// pre-existing and is NOT fixed here.
				const EQ::ItemData *database_item = database.GetItem(e.item_id);
				on_selected(e, database_item);
			}
		}
	}
}

// Weighted selection. Returns false only when no entry survives the item-exists + level
// filter, which is the case that made the previous code return early and SKIP
// UpdateEquipmentLight(). Returns true when the traversal runs to completion, i.e. when the
// previous code would have reached it.
template <typename MeetsLevelFn, typename OnSelectedFn>
static bool RollLootDropTableWeighted(
	const std::vector<LootdropEntriesRepository::LootdropEntries> &le,
	uint8 drop_limit,
	uint8 min_drop,
	EQ::Random &rng,
	MeetsLevelFn &&meets_level,
	OnSelectedFn &&on_selected)
{
	float roll_t                   = 0.0f;
	float no_loot_prob             = 1.0f;
	bool  roll_table_chance_bypass = false;
	bool  active_item_list         = false;

	// Pass 1 consumes no randomness: pure arithmetic over the filtered entries.
	for (const auto &e: le) {
		const EQ::ItemData *db_item = database.GetItem(e.item_id);
		if (db_item && meets_level(e, false)) {
			roll_t += e.chance;

			if (e.chance >= 100) {
				roll_table_chance_bypass = true;
			}
			else {
				no_loot_prob *= (100 - e.chance) / 100.0f;
			}

			active_item_list = true;
		}
	}

	if (!active_item_list) {
		return false;
	}

	// This will pick one item per iteration until mindrop.
	// Don't let the compare against chance fool you.
	// The roll isn't 0-100, its 0-total and it picks the item, we're just
	// looping to find the lucky item, descremening otherwise. This is ok,
	// items with chance 60 are 6 times more likely than items chance 10.
	int drops = 0;

	// translate above for loop using l and le
	for (int i = 0; i < drop_limit; ++i) {
		// The || short-circuits: while min_drop is unmet, or while a chance>=100 entry
		// bypasses the gate, Real(0,1) is NOT drawn. Preserve that.
		if (drops < min_drop || roll_table_chance_bypass || (float) rng.Real(0.0, 1.0) >= no_loot_prob) {
			float           roll = (float) rng.Real(0.0, roll_t);
			for (const auto &e: le) {
				const auto *db_item = database.GetItem(e.item_id);
				if (db_item) {
					// if it doesn't meet the requirements do nothing
					if (!meets_level(e, false)) {
						continue;
					}

					if (roll < e.chance) {
						// Synchronous: any upgrade roll happens inside this call, i.e. BEFORE
						// the extra-copy roll below.
						on_selected(e, db_item);
						drops++;

						uint8 charges = e.multiplier;
						charges = EQ::ClampLower(charges, static_cast<uint8>(1));

						for (int k = 1; k < charges; ++k) {
							float c_roll = static_cast<float>(rng.Real(0.0, 100.0));
							if (c_roll <= e.chance) {
								on_selected(e, db_item);
							}
						}

						break;
					}
					else {
						roll -= e.chance;
					}
				}
			}
		}
	}

	return true;
}

void NPC::AddLootDropTable(uint32 lootdrop_id, uint8 drop_limit, uint8 min_drop)
{
	const auto l  = zone->GetLootdrop(lootdrop_id);
	const auto le = zone->GetLootdropEntries(lootdrop_id);
	if (l.id == 0 || le.empty()) {
		return;
	}

	// Delegates to the NPC method so the verbose logging path keeps using
	// GetCleanName()/database.CreateItemLink() exactly as before.
	auto meets_level = [this](const LootdropEntriesRepository::LootdropEntries &e, bool verbose) {
		return MeetsLootDropLevelRequirements(e, verbose);
	};

	// if this lootdrop is droplimit=0 and mindrop 0, scan list once and return
	if (drop_limit == 0 && min_drop == 0) {
		RollLootDropTableIndependent(
			le, zone->random, meets_level,
			[this, lootdrop_id](const LootdropEntriesRepository::LootdropEntries &e, const EQ::ItemData *database_item) {
				AddLootDrop(database_item, e);
				LogLootDetail(
					"---- NPC (Rolled) [{}] Lootdrop [{}] Item [{}] ({}) Chance [{}] Multiplier [{}]",
					GetCleanName(),
					lootdrop_id,
					database_item->Name,
					e.item_id,
					e.chance,
					e.multiplier
				);
			}
		);
		// No UpdateEquipmentLight() on this path, same as before.
		return;
	}

	if (le.size() > 100 && drop_limit == 0) {
		drop_limit = 10;
	}

	if (drop_limit < min_drop) {
		drop_limit = min_drop;
	}

	// No success log on this path, same as before.
	if (RollLootDropTableWeighted(
			le, drop_limit, min_drop, zone->random, meets_level,
			[this](const LootdropEntriesRepository::LootdropEntries &e, const EQ::ItemData *db_item) {
				AddLootDrop(db_item, e);
			})) {
		UpdateEquipmentLight();
	}
}

bool NPC::MeetsLootDropLevelRequirements(LootdropEntriesRepository::LootdropEntries loot_drop, bool verbose)
{
	if (loot_drop.npc_min_level > 0 && GetLevel() < loot_drop.npc_min_level) {
		if (verbose) {
			LogLootDetail(
				"NPC [{}] does not meet loot_drop level requirements (min_level) level [{}] current [{}] for item [{}]",
				GetCleanName(),
				loot_drop.npc_min_level,
				GetLevel(),
				database.CreateItemLink(loot_drop.item_id)
			);
		}
		return false;
	}

	if (loot_drop.npc_max_level > 0 && GetLevel() > loot_drop.npc_max_level) {
		if (verbose) {
			LogLootDetail(
				"NPC [{}] does not meet loot_drop level requirements (max_level) level [{}] current [{}] for item [{}]",
				GetCleanName(),
				loot_drop.npc_max_level,
				GetLevel(),
				database.CreateItemLink(loot_drop.item_id)
			);
		}
		return false;
	}

	return true;
}

uint32 NPC::DoUpgradeLoot(uint32 itemID) {
	// NMS Fabled season: a promoted named's own drops are forced to the season tier (Legendary).
	// Global loot keeps the normal roll. Items with no variant at that tier fall through below.
	if (IsFabled() && !m_loading_global_loot) {
		const uint32 base   = itemID % 1000000;
		const uint32 forced = base + static_cast<uint32>(GetFabledLootTier()) * 1000000;
		if (forced > itemID && database.GetItem(forced)) {
			return forced;
		}
	}

	if (RuleB(Custom, DoItemUpgrades)) {
		// roll MUST be a real, not an integer. Truncating it to uint32 bucketed every rate to a
		// whole percent: a configured 5.0 matched rolls 0-5 inclusive, which is 6%, and anything
		// below 1.0 (a 0.5% legendary, say) rounded up to a full 1%. The rates in the rules are
		// now the rates players actually get.
		double roll  = zone->random.Real(0.0, 100.0);
		uint32 newID = itemID % 1000000;

		// TODO: Affix system will need to update this
		uint32 currentTier = itemID / 1000000;

		if (roll <= RuleR(Custom, Tier2ItemDropRate) && currentTier < 2) {
			newID += 2000000;
		} else if (roll <= RuleR(Custom, Tier1ItemDropRate) && currentTier < 1) {
			newID += 1000000;
		}

		if (database.GetItem(newID) && newID > itemID) {
			itemID = newID;
		}
	}

	return itemID;
}

bool NPC::SuppressSodStockLoot(uint32 item) const {
 if(!RuleB(SodProgression,EnableOceangreenSlice)||!zone||zone->GetInstanceVersion()!=0||zone->GetInstanceID()!=0)return false;
 return (zone->GetZoneID()==468&&item==17342&&SodSoloLoot::InsigniaChance(GetNPCTypeID())) ||
  (zone->GetZoneID()==466&&item==17312&&GetNPCTypeID()==466057);
}
static std::optional<uint64_t> SodEvilOccurrence(Client& c) {
 if(!c.IsTaskActive(920182))return std::nullopt;
 auto q=database.QueryDatabase(fmt::format("SELECT occurrence_id FROM character_task_reward_instances WHERE character_id={} AND task_id=920182",c.CharacterID()));
 if(!q.Success()||q.RowCount()!=1)return std::nullopt;return SharedTaskAdmission::Number(q.begin()[0]);
}
void NPC::CaptureSodEvilCohort(Mob* attacker) {
 if(!SuppressSodStockLoot(17312)||m_sod_aggro_observed)return;
 m_sod_aggro_observed=true;
 auto* owner=attacker?attacker->GetUltimateOwner():nullptr;
 if(!owner||!owner->IsClient())return;
 for(auto* member:owner->CastToClient()->GetRaidOrGroupOrSelf(true)) {
  if(!member||!member->IsClient())continue;
  auto* c=member->CastToClient();auto occurrence=SodEvilOccurrence(*c);
  if(occurrence&&*occurrence)m_sod_evil_cohort.emplace(c->CharacterID(),*occurrence);
 }
}
void NPC::AddSodDeathLoot(Client* credited,Mob* actual_killer) {
 if(m_sod_loot_finalized)return;m_sod_loot_finalized=true;
 if(RuleB(SodProgression,EnableOceangreenSlice)&&zone&&zone->GetZoneID()==468&&zone->GetInstanceVersion()==2&&
  GetNPCTypeID()==467915&&actual_killer) {
  auto* owner=actual_killer->GetUltimateOwner();
  if(owner&&owner->IsClient()&&owner->GetHP()>0) {
   auto* c=owner->CastToClient();
   auto ready=database.QueryDatabase(fmt::format("SELECT r.state FROM sod_task_scene_runs r JOIN sod_task_scene_actions a ON a.shared_task_id=r.shared_task_id AND a.action_id=1 AND a.status=1 WHERE r.shared_task_id={} AND r.task_id=920180 AND r.instance_id={} AND r.state=5",c->GetSharedTaskId(),zone->GetInstanceID()));
   if(ready.Success()&&ready.RowCount()==1&&SodProgression::MissionEntry(database,content_db,c->CharacterID(),c->GetSharedTaskId(),468,2,zone->GetInstanceID(),false))
    SpellFinished(17532,c); // Native single-target effect, before NPC entity/caster removal.
  }
 }

 if(SuppressSodStockLoot(17342)) {
  while(std::any_of(m_loot_items.begin(),m_loot_items.end(),[](const LootItem* i){return i&&i->item_id==17342;}))RemoveItem(17342); // Remove every stock copy, including multiplier2.
  m_sod_adding_owned_loot=true;
  if(zone->random.Real(0.0,100.0)<SodSoloLoot::InsigniaChance(GetNPCTypeID()))AddItem(17342,1,false);
  m_sod_adding_owned_loot=false;
 }
 if(SuppressSodStockLoot(17312)) {
  while(std::any_of(m_loot_items.begin(),m_loot_items.end(),[](const LootItem* i){return i&&i->item_id==17312;}))RemoveItem(17312);
  if(!credited||!m_sod_aggro_observed)return;
  const auto cohort=credited->GetRaidOrGroupOrSelf(true);if(cohort.empty())return;
  for(auto* member:cohort) {
   if(!member||!member->IsClient())return;
   auto* c=member->CastToClient();auto it=m_sod_evil_cohort.find(c->CharacterID());auto occurrence=SodEvilOccurrence(*c);
   if(it==m_sod_evil_cohort.end()||!occurrence||*occurrence!=it->second)return;
  }
  m_sod_adding_owned_loot=true;
  if(zone->random.Real(0.0,100.0)<26.241)AddItem(17312,1,false);
  m_sod_adding_owned_loot=false;
 }
}

void NPC::AddLootDrop(
	const EQ::ItemData *item2,
	LootdropEntriesRepository::LootdropEntries loot_drop,
	bool wear_change,
	uint32 augment_one,
	uint32 augment_two,
	uint32 augment_three,
	uint32 augment_four,
	uint32 augment_five,
	uint32 augment_six
)
{
	if (m_resumed_from_zone_suspend) {
		LogZoneState("NPC [{}] is resuming from zone suspend, skipping", GetCleanName());
		return;
	}

	// Null guard: the independent loot path (droplimit 0) passes through whatever GetItem
	// returned, and a lootdrop entry can reference a deleted item id. AddLootDropFixed
	// null-checks below, so a null here is a safe no-op, not a crash.
	if (!item2) {
		return;
	}
	if(!m_sod_adding_owned_loot&&SuppressSodStockLoot(item2->ID))return;
	if (item2 && RuleB(Custom, DoItemUpgrades) && item2->ID <= 1000000 && !IsPet()) {
		item2 = database.GetItem(DoUpgradeLoot(item2->ID));
	}

	AddLootDropFixed(item2, loot_drop, wear_change, augment_one, augment_two, augment_three, augment_four, augment_five, augment_six);
}

//if itemlist is null, just send wear changes
void NPC::AddLootDropFixed(
	const EQ::ItemData *item2,
	LootdropEntriesRepository::LootdropEntries loot_drop,
	bool wear_change,
	uint32 augment_one,
	uint32 augment_two,
	uint32 augment_three,
	uint32 augment_four,
	uint32 augment_five,
	uint32 augment_six
)
{
	if (m_resumed_from_zone_suspend) {
		LogZoneState("NPC [{}] is resuming from zone suspend, skipping", GetCleanName());
		return;
	}

	if (!item2) {
		return;
	}
	if(!m_sod_adding_owned_loot&&SuppressSodStockLoot(item2->ID))return;

	// RollIndependentLoot: collect the roll for /nmsloot instead of adding it to this NPC
	if (m_loot_item_sink) {
		auto item = new LootItem{};
		item->item_id           = item2->ID;
		item->charges           = loot_drop.item_charges;
		item->aug_1             = augment_one;
		item->aug_2             = augment_two;
		item->aug_3             = augment_three;
		item->aug_4             = augment_four;
		item->aug_5             = augment_five;
		item->aug_6             = augment_six;
		item->attuned           = false;
		item->equip_slot        = EQ::invslot::SLOT_INVALID;
		item->lootdrop_id       = loot_drop.lootdrop_id;
		item->trivial_min_level = loot_drop.trivial_min_level;
		item->trivial_max_level = loot_drop.trivial_max_level;
		m_loot_item_sink->push_back(item);
		return;
	}

	auto item = new LootItem;

	if (EQEmuLogSys::Instance()->log_settings[Logs::Loot].is_category_enabled == 1) {
		EQ::SayLinkEngine linker;
		linker.SetLinkType(EQ::saylink::SayLinkItemData);
		linker.SetItemData(item2);

		LogLoot(
			"NPC [{}] Item ({}) [{}] charges [{}] chance [{}] trivial min/max [{}/{}] npc min/max [{}/{}]",
			GetName(),
			item2->ID,
			linker.GenerateLink(),
			loot_drop.item_charges,
			loot_drop.chance,
			loot_drop.trivial_min_level,
			loot_drop.trivial_max_level,
			loot_drop.npc_min_level,
			loot_drop.npc_max_level
		);
	}

	EQApplicationPacket *outapp               = nullptr;
	WearChange_Struct   *p_wear_change_struct = nullptr;
	if (wear_change) {
		outapp               = new EQApplicationPacket(OP_WearChange, sizeof(WearChange_Struct));
		p_wear_change_struct = (WearChange_Struct *) outapp->pBuffer;
		p_wear_change_struct->spawn_id = GetID();
		p_wear_change_struct->material = 0;
	}

	item->item_id           = item2->ID;
	item->charges           = loot_drop.item_charges;
	item->aug_1             = augment_one;
	item->aug_2             = augment_two;
	item->aug_3             = augment_three;
	item->aug_4             = augment_four;
	item->aug_5             = augment_five;
	item->aug_6             = augment_six;
	item->attuned           = false;
	item->trivial_min_level = loot_drop.trivial_min_level;
	item->trivial_max_level = loot_drop.trivial_max_level;
	item->equip_slot        = EQ::invslot::SLOT_INVALID;

	// unsure if required to equip, YOLO for now
	if (item2->ItemType == EQ::item::ItemTypeBow) {
		SetBowEquipped(true);
	}

	if (item2->ItemType == EQ::item::ItemTypeArrow) {
		SetArrowEquipped(true);
	}

	bool found = false; // track if we found an empty slot we fit into

	int found_slot = INVALID_INDEX; // for multi-slot items

	auto *inst = database.CreateItem(
		item2->ID,
		loot_drop.item_charges,
		augment_one,
		augment_two,
		augment_three,
		augment_four,
		augment_five,
		augment_six
	);

	if (!inst) {
		safe_delete(outapp);
		safe_delete(item);
		return;
	}

	if (loot_drop.equip_item > 0) {
		uint8              equipment_slot = UINT8_MAX;
		const EQ::ItemData *compitem      = nullptr;

		// Equip rules are as follows:
		// If the item has the NoPet flag set it will not be equipped.
		// An empty slot takes priority. The first empty one that an item can
		// fit into will be the one picked for the item.
		// AC is the primary choice for which item gets picked for a slot.
		// If AC is identical HP is considered next.
		// If an item can fit into multiple slots we'll pick the last one where
		// it is an improvement.

		if (item2->ItemType != EQ::item::ItemTypeAugmentation && !item2->NoPet) {
			std::vector<int> custom_order = {
				EQ::invslot::slotPrimary,
				EQ::invslot::slotSecondary,
				EQ::invslot::slotRange,
				EQ::invslot::slotCharm,
				EQ::invslot::slotEar1,
				EQ::invslot::slotHead,
				EQ::invslot::slotFace,
				EQ::invslot::slotEar2,
				EQ::invslot::slotNeck,
				EQ::invslot::slotShoulders,
				EQ::invslot::slotArms,
				EQ::invslot::slotBack,
				EQ::invslot::slotWrist1,
				EQ::invslot::slotWrist2,
				EQ::invslot::slotHands,
				EQ::invslot::slotFinger1,
				EQ::invslot::slotFinger2,
				EQ::invslot::slotChest,
				EQ::invslot::slotLegs,
				EQ::invslot::slotFeet,
				EQ::invslot::slotWaist
			};

			for (int i : custom_order) {
				if (found) break;

                // If we're checking the secondary slot, skip it if a 2h weapon is already equipped in primary.
                if (i == EQ::invslot::slotSecondary && equipment[EQ::invslot::slotPrimary] != 0) {
                    const EQ::ItemData *primary_item = database.GetItem(equipment[EQ::invslot::slotPrimary]);
                    if (primary_item && primary_item->IsType2HWeapon()) {
                        continue; // Skip equipping secondary if primary is a two-handed weapon
                    }
                }

				// skip it if something is already equipped in secondary.
				if (i == EQ::invslot::slotPrimary && equipment[EQ::invslot::slotSecondary] != 0) {
					if (item2 && item2->IsType2HWeapon()) {
						continue; // Skip equipping 2h weapon in primary if secondary has an item
					}
				}

				const uint32 slots = (1 << i);
				if (inst->GetItemSlots(true) & slots) {
					if (equipment[i]) {
						compitem = database.GetItem(equipment[i]);
						if (!compitem) {
							continue;
						}

						if (item2->AC > compitem->AC || (item2->AC == compitem->AC && item2->HP > compitem->HP)) {
							// item would be an upgrade
							if (item2->Slots != slots) {
								found_slot = i;
							}
							else {
								// Unequip old item
								auto *old_item = GetItem(i);
								if (!old_item) {
									continue;
								}

								old_item->equip_slot = EQ::invslot::SLOT_INVALID;

								equipment[i] = item2->ID;
								found_slot = i;
								found = true;
							}
						}
					} else {
						equipment[i] = item2->ID;
						found_slot = i;
						found = true;
					}
				}
			}
		}
		// Possible slot was found but not selected. Pick it now.
		if (!found && found_slot >= 0) {
			equipment[found_slot] = item2->ID;

			found = true;
		}

		uint32 equipment_material;
		if (
			item2->Material <= 0 ||
			(
				item2->Slots & (
					(1 << EQ::invslot::slotPrimary) |
					(1 << EQ::invslot::slotSecondary)
				)
			)
			) {
			equipment_material = Strings::ToUnsignedInt(&item2->IDFile[2]);
		}
		else {
			equipment_material = item2->Material;
		}

		if (found_slot == EQ::invslot::slotPrimary) {
			equipment_slot = EQ::textures::weaponPrimary;

			if (item2->Damage > 0) {
				SendAddPlayerState(PlayerState::PrimaryWeaponEquipped);

				if (!RuleB(Combat, ClassicNPCBackstab)) {
					SetFacestab(true);
				}
			}

			if (item2->IsType2HWeapon()) {
				if (!HasShieldEquipped()) {
					SetTwoHanderEquipped(true);
					equipment[EQ::invslot::slotSecondary] = 0;
					auto secondary = GetItem(EQ::invslot::slotSecondary);
					if (secondary) {
						secondary->equip_slot = EQ::invslot::SLOT_INVALID;
					}
				}
			}
		}
		else if (
			found_slot == EQ::invslot::slotSecondary &&
			(
				GetOwner() ||
				(CanThisClassDualWield() && zone->random.Roll(NPC_DW_CHANCE)) ||
				item2->Damage == 0
			) &&
			(
				item2->IsType1HWeapon() ||
				item2->ItemType == EQ::item::ItemTypeShield ||
				item2->ItemType == EQ::item::ItemTypeLight
			)
			) {
			if (!HasTwoHanderEquipped()) {
				equipment_slot = EQ::textures::weaponSecondary;

				if (item2->Damage > 0) {
					SendAddPlayerState(PlayerState::SecondaryWeaponEquipped);
				}
			} else {
				equipment[EQ::invslot::slotSecondary] = 0;
				auto secondary = GetItem(EQ::invslot::slotSecondary);
				if (secondary) {
					secondary->equip_slot = EQ::invslot::SLOT_INVALID;
				}
				found = false;
				found_slot = INVALID_INDEX;
			}
		}
		else if (found_slot == EQ::invslot::slotHead) {
			equipment_slot = EQ::textures::armorHead;
		}
		else if (found_slot == EQ::invslot::slotChest) {
			equipment_slot = EQ::textures::armorChest;
		}
		else if (found_slot == EQ::invslot::slotArms) {
			equipment_slot = EQ::textures::armorArms;
		}
		else if (EQ::ValueWithin(found_slot, EQ::invslot::slotWrist1, EQ::invslot::slotWrist2)) {
			equipment_slot = EQ::textures::armorWrist;
		}
		else if (found_slot == EQ::invslot::slotHands) {
			equipment_slot = EQ::textures::armorHands;
		}
		else if (found_slot == EQ::invslot::slotLegs) {
			equipment_slot = EQ::textures::armorLegs;
		}
		else if (found_slot == EQ::invslot::slotFeet) {
			equipment_slot = EQ::textures::armorFeet;
		}

		if (equipment_slot != UINT8_MAX) {
			if (wear_change) {
				p_wear_change_struct->wear_slot_id = equipment_slot;
				p_wear_change_struct->material     = equipment_material;
			}
		}

		if (found) {
			item->equip_slot = found_slot;
		}
	}

	if (found_slot != INVALID_INDEX) {
		GetInv().PutItem(found_slot, *inst);
	}

	if (parse->HasQuestSub(GetNPCTypeID(), EVENT_LOOT_ADDED)) {
		std::vector<std::any> args = {inst};
		parse->EventNPC(EVENT_LOOT_ADDED, this, nullptr, "", 0, &args);
	}

	item->lootdrop_id = loot_drop.lootdrop_id;
	m_loot_items.push_back(item);

	if (found) {
		CalcBonuses();
	}

	if (IsRecordLootStats()) {
		m_rolled_items.emplace_back(item->item_id);
	}

	//sync with Mob::GetEquipmentMaterial
	switch (GetRace()) {
		case Race::Wrulon:
		case Race::Phoenix:
		case Race::Spider:
		case Race::Worg:
			safe_delete(outapp);
			safe_delete(inst);
			return;
	}

	wear_change = wear_change && (IsPlayerRace(GetRace()) || (found_slot == EQ::invslot::slotPrimary || found_slot == EQ::invslot::slotSecondary));

	if (wear_change && outapp) {
		entity_list.QueueClients(this, outapp);
	}

	UpdateEquipmentLight();

	if (UpdateActiveLight()) {
		SendAppearancePacket(AppearanceType::Light, GetActiveLightType());
	}

	safe_delete(outapp);
	safe_delete(inst);
}

void NPC::AddItem(const EQ::ItemData *item, uint16 charges, bool equip_item)
{
	auto l = LootdropEntriesRepository::NewNpcEntity();

	l.equip_item   = static_cast<uint8>(equip_item ? 1 : 0);
	l.item_charges = charges;

	AddLootDropFixed(item, l, true);
}

void NPC::AddItem(
	uint32 item_id,
	uint16 charges,
	bool equip_item,
	uint32 augment_one,
	uint32 augment_two,
	uint32 augment_three,
	uint32 augment_four,
	uint32 augment_five,
	uint32 augment_six
)
{
	const auto *item = database.GetItem(item_id);
	if (!item) {
		return;
	}

	auto l = LootdropEntriesRepository::NewNpcEntity();

	l.equip_item   = static_cast<uint8>(equip_item ? 1 : 0);
	l.item_charges = charges;

	AddLootDropFixed(
		item,
		l,
		true,
		augment_one,
		augment_two,
		augment_three,
		augment_four,
		augment_five,
		augment_six
	);
}

void NPC::AddItemFixed(
	uint32 item_id,
	uint16 charges,
	bool equip_item,
	uint32 augment_one,
	uint32 augment_two,
	uint32 augment_three,
	uint32 augment_four,
	uint32 augment_five,
	uint32 augment_six
)
{
	const auto *item = database.GetItem(item_id);
	if (!item) {
		return;
	}

	auto l = LootdropEntriesRepository::NewNpcEntity();

	l.equip_item   = static_cast<uint8>(equip_item ? 1 : 0);
	l.item_charges = charges;

	AddLootDropFixed(
		item,
		l,
		true,
		augment_one,
		augment_two,
		augment_three,
		augment_four,
		augment_five,
		augment_six
	);
}

void NPC::AddLootTable()
{
	AddLootTable(m_loottable_id);
}

void NPC::CheckGlobalLootTables()
{
	const auto &l = zone->GetGlobalLootTables(this);
	for (const auto &e: l) {
		AddLootTable(e, true);
	}
}

// /nmsloot: roll this NPC's loot tables into out without touching its own loot. The sink in
// AddLootDropTable diverts every roll while it is set; coin is saved and restored so the
// real corpse keeps its money split.
void NPC::RollIndependentLoot(LootItems &out)
{
	if (!npctype_id || !zone) {
		return;
	}

	m_loot_item_sink = &out;
	const uint32 copper = m_loot_copper;
	const uint32 silver = m_loot_silver;
	const uint32 gold   = m_loot_gold;
	const uint32 plat   = m_loot_platinum;

	AddLootTable(m_loottable_id, false);
	if (DropsGlobalLoot()) {
		CheckGlobalLootTables();
	}

	m_loot_copper   = copper;
	m_loot_silver   = silver;
	m_loot_gold     = gold;
	m_loot_platinum = plat;
	m_loot_item_sink = nullptr;
}

// NMS personal replay rolls (mode 5): replay the tape captured at spawn and return the rolled
// items by value. This is not a second loot pipeline and does not call AddLootTable(): calling
// that would roll cash, push a fresh entry onto m_loot_source_tables and fire packets.
// Everything here is read-only apart from zone->random.
//
// RNG fidelity is the whole point: the extracted traversals invoke on_selected at exactly the
// points where AddLootDropTable called AddLootDrop, and AddLootDrop can call DoUpgradeLoot,
// which consumes zone->random. The normal stream interleaves
//     selection roll -> upgrade roll -> next selection roll -> ...
// so the replay upgrades INSIDE the callback, before the traversal draws again; collecting
// selections first would reorder the stream and change which items come out. The upgrade guard
// is verbatim from AddLootDrop: when it does not pass, no upgrade RNG is consumed -- exactly
// what the normal path does. m_loading_global_loot is scoped to the DoUpgradeLoot call alone,
// so a later vector allocation can never leave the NPC in the wrong global-loot context.
//
// Items only: no cash, no corpse, no m_loot_items, no equipment, no EVENT_LOOT_ADDED.
// Death-time upgrades (LootBuff, seasonal/hardcore) are the dispatcher's job at kill time.
NPC::PersonalLootRoll NPC::RollPersonalLoot()
{
	PersonalLootRoll roll;

	// No captured history means we must not invent one. Emptiness is the only test: a
	// zone-suspend restored NPC gets its tape rebuilt by RestorePersonalLootTape(), so an
	// empty tape here means the NPC has no replayable table sources at all. Callers treat
	// false as "personal replay unavailable, keep native loot".
	roll.source_history_available = !m_loot_source_tables.empty();
	if (!roll.source_history_available) {
		return roll;
	}

	// Local scope guard: a local class carries the enclosing member's access rights, so this
	// reaches the protected member without a setter or friendship.
	struct LoadingGlobalLootScope {
		NPC &npc;
		bool prior;

		LoadingGlobalLootScope(NPC &n, bool is_global) : npc(n), prior(n.m_loading_global_loot) {
			npc.m_loading_global_loot = is_global;
		}

		~LoadingGlobalLootScope() { npc.m_loading_global_loot = prior; }
	};

	for (const auto &src : m_loot_source_tables) {
		// Same lookup AddLootTable performs. Content filtering and global-rule evaluation are
		// deliberately NOT re-run: the tape holds the already-resolved sources, and re-running
		// rules now would test against current zone/hot-zone state instead of spawn-time state.
		zone->LoadLootTable(src.loottable_id);

		const auto *l = zone->GetLootTable(src.loottable_id);
		if (!l) {
			continue;
		}

		const uint32 global_loot_multiplier = RuleI(Zone, GlobalLootMultiplier);
		for (auto    &lte : zone->GetLootTableEntries(src.loottable_id)) {
			for (uint32 k = 1; k <= (lte.multiplier * global_loot_multiplier); k++) {
				const uint8 drop_limit   = lte.droplimit;
				const uint8 minimum_drop = lte.mindrop;
				const float probability  = lte.probability;

				float drop_chance = 0.0f;
				if (EQ::ValueWithin(probability, 0.0f, 100.0f)) {
					drop_chance = static_cast<float>(zone->random.Real(0.0, 100.0));
				}

				if (probability != 0.0 && (probability == 100.0 || drop_chance <= probability)) {
					const auto ld = zone->GetLootdrop(lte.lootdrop_id);
					const auto le = zone->GetLootdropEntries(lte.lootdrop_id);
					if (ld.id == 0 || le.empty()) {
						continue;
					}

					auto meets_level = [this](const LootdropEntriesRepository::LootdropEntries &e, bool verbose) {
						return MeetsLootDropLevelRequirements(e, verbose);
					};

					auto on_selected = [&](const LootdropEntriesRepository::LootdropEntries &e, const EQ::ItemData *db_item) {
						// Defensive divergence: the independent traversal hands on null items
						// and the normal path dereferences them; a replay is read-only, so it
						// skips a null instead of reproducing the crash.
						if (!db_item) {
							return;
						}

						uint32 final_item_id = db_item->ID;

						// Verbatim from AddLootDrop: when this does not hold, the normal path
						// calls no DoUpgradeLoot and consumes no upgrade RNG.
						if (RuleB(Custom, DoItemUpgrades) && final_item_id <= 1000000 && !IsPet()) {
							const LoadingGlobalLootScope scope(*this, src.is_global);
							final_item_id = DoUpgradeLoot(final_item_id);
						}

						PersonalLootRollResult result;
						result.item_id             = final_item_id;
						result.charges             = static_cast<uint16>(e.item_charges);
						result.source_loottable_id = src.loottable_id;
						result.source_is_global    = src.is_global;
						result.source_lootdrop_id  = lte.lootdrop_id;
						roll.items.push_back(std::move(result));
					};

					// Path selection uses the original droplimit/mindrop, exactly as
					// AddLootDropTable does; the normalization clamps belong to the weighted
					// branch only and never feed back into this decision.
					if (drop_limit == 0 && minimum_drop == 0) {
						RollLootDropTableIndependent(le, zone->random, meets_level, on_selected);
					}
					else {
						uint8 norm_drop_limit = drop_limit;
						if (le.size() > 100 && drop_limit == 0) {
							norm_drop_limit = 10;
						}
						if (norm_drop_limit < minimum_drop) {
							norm_drop_limit = minimum_drop;
						}

						RollLootDropTableWeighted(le, norm_drop_limit, minimum_drop, zone->random, meets_level, on_selected);
					}
				}
			}
		}
	}

	return roll;
}

// Mode 5 replay tape rebuild for zone-state-resumed NPCs. LoadNPCState() restores the saved
// physical loot without calling AddLootTable(), so m_loot_source_tables would stay empty and
// RollPersonalLoot() would report source history unavailable -- leaving the corpse physically
// lootable and silently bypassing Custom:LootSystem=5. Re-derive the tape from the same
// eligibility gates AddLootTable() applies at spawn (table exists and passes content
// filtering; local table first, then every global table that qualifies for this NPC).
// Nothing is rolled here, and no cash or physical loot is touched.
void NPC::RestorePersonalLootTape()
{
	m_loot_source_tables.clear();
	if (!npctype_id || !zone) {
		return;
	}

	// Same order as Spawn2::Process: local table first, then CheckGlobalLootTables()'s list.
	// is_global is part of the entry's identity (Fabled forcing, cash rolls), so it must match.
	if (LoadEligibleLootTable(m_loottable_id)) {
		m_loot_source_tables.push_back({m_loottable_id, false});
	}
	if (DropsGlobalLoot()) {
		for (const auto &loottable_id : zone->GetGlobalLootTables(this)) {
			const auto id = static_cast<uint32>(loottable_id);
			if (LoadEligibleLootTable(id)) {
				m_loot_source_tables.push_back({id, true});
			}
		}
	}
}

// Pure read, no RNG, no mutation: every final id must resolve before the dispatcher strips
// any corpse row, because stripped rows cannot be restored.
bool NPC::ValidatePersonalLootItems(const PersonalLootRoll &roll)
{
	for (const auto &item : roll.items) {
		if (!database.GetItem(item.item_id)) {
			return false;
		}
	}
	return true;
}

// Death-time upgrades on a personal roll, mirroring the two physical passes in NPC::Death: the
// LootBuff pass and the combined seasonal/hardcore pass. The passes are independent -- each
// calls DoUpgradeLoot() once per item, so an item can be upgraded twice when both fire,
// exactly like the physical loot. Pure RNG consumption, no messages: each recipient has their
// own roll, so broadcasting one recipient's upgrade to the group would be noise.
void NPC::ApplyPersonalDeathUpgrades(std::vector<PersonalLootRollResult> &items, bool loot_buff_enabled, bool seasonal_or_hardcore)
{
	if (loot_buff_enabled) {
		for (auto &item : items) {
			item.item_id = DoUpgradeLoot(item.item_id);
		}
	}

	if (seasonal_or_hardcore) {
		for (auto &item : items) {
			item.item_id = DoUpgradeLoot(item.item_id);
		}
	}
}

void ZoneDatabase::LoadGlobalLoot()
{
	const auto &l = GlobalLootRepository::GetWhere(
		*this,
		fmt::format(
			"`enabled` = 1 {}",
			ContentFilterCriteria::apply()
		)
	);

	if (l.empty()) {
		return;
	}

	LogInfo(
		"Loaded [{}] Global Loot Entr{}.",
		Strings::Commify(l.size()),
		l.size() != 1 ? "ies" : "y"
	);

	const std::string &zone_id = std::to_string(zone->GetZoneID());

	for (const auto &e: l) {
		if (!e.zone.empty()) {
			const auto &zones = Strings::Split(e.zone, "|");

			if (!Strings::Contains(zones, zone_id)) {
				continue;
			}
		}

		GlobalLootEntry gle(e.id, e.loottable_id, e.description);

		if (e.min_level) {
			gle.AddRule(GlobalLoot::RuleTypes::LevelMin, e.min_level);
		}

		if (e.max_level) {
			gle.AddRule(GlobalLoot::RuleTypes::LevelMax, e.max_level);
		}

		if (e.rare) {
			gle.AddRule(GlobalLoot::RuleTypes::Rare, e.rare);
		}

		if (e.raid) {
			gle.AddRule(GlobalLoot::RuleTypes::Raid, e.raid);
		}

		if (!e.race.empty()) {
			const auto &races = Strings::Split(e.race, "|");

			for (const auto &r: races) {
				gle.AddRule(GlobalLoot::RuleTypes::Race, Strings::ToInt(r));
			}
		}

		if (!e.class_.empty()) {
			const auto &classes = Strings::Split(e.class_, "|");

			for (const auto &c: classes) {
				gle.AddRule(GlobalLoot::RuleTypes::Class, Strings::ToInt(c));
			}
		}

		if (!e.bodytype.empty()) {
			const auto &bodytypes = Strings::Split(e.bodytype, "|");

			for (const auto &b: bodytypes) {
				gle.AddRule(GlobalLoot::RuleTypes::BodyType, Strings::ToInt(b));
			}
		}

		if (e.hot_zone) {
			gle.AddRule(GlobalLoot::RuleTypes::HotZone, e.hot_zone);
		}

		zone->AddGlobalLootEntry(gle);
	}
}


LootItem *NPC::GetItem(int slot_id)
{
	LootItems::iterator cur, end;
	cur = m_loot_items.begin();
	end = m_loot_items.end();
	for (; cur != end; ++cur) {
		LootItem *item = *cur;
		if (item && item->equip_slot == slot_id) {
			return item;
		}
	}
	return (nullptr);
}

void NPC::RemoveItem(uint32 item_id, uint16 quantity, uint16 slot)
{
	LootItems::iterator cur, end;
	cur = m_loot_items.begin();
	end = m_loot_items.end();
	for(; cur != end; ++cur) {
		LootItem *item = *cur;
		if (item->item_id == item_id && slot <= 0 && quantity <= 0) {
			m_loot_items.erase(cur);
			UpdateEquipmentLight();
			if (UpdateActiveLight()) { SendAppearancePacket(AppearanceType::Light, GetActiveLightType()); }
			if (item->equip_slot >= EQ::invslot::EQUIPMENT_BEGIN && item->equip_slot <= EQ::invslot::EQUIPMENT_END) {
				equipment[item->equip_slot] = 0;
				SendWearChange(EQ::InventoryProfile::CalcMaterialFromSlot(item->equip_slot));
				GetInv().DeleteItem(item->equip_slot);
			}
			CalcBonuses();
			safe_delete(item);
			return;
		}
		else if (item->item_id == item_id && item->equip_slot == slot && quantity >= 1) {
			if (item->charges <= quantity) {
				m_loot_items.erase(cur);
				UpdateEquipmentLight();
				if (UpdateActiveLight()) { SendAppearancePacket(AppearanceType::Light, GetActiveLightType()); }
				if (item->equip_slot >= EQ::invslot::EQUIPMENT_BEGIN && item->equip_slot <= EQ::invslot::EQUIPMENT_END) {
					equipment[item->equip_slot] = 0;
					SendWearChange(EQ::InventoryProfile::CalcMaterialFromSlot(item->equip_slot));
					GetInv().DeleteItem(item->equip_slot);
				}
				CalcBonuses();
				safe_delete(item);
			}
			else {
				item->charges -= quantity;
			}
			return;
		}
	}
}

void NPC::CheckTrivialMinMaxLevelDrop(Mob *killer)
{
	if (killer == nullptr || !killer->IsClient()) {
		return;
	}

	uint16 killer_level = killer->GetLevel();
	uint8  material;

	auto cur = m_loot_items.begin();
	while (cur != m_loot_items.end()) {
		if (!(*cur)) {
			return;
		}

		uint16 trivial_min_level     = (*cur)->trivial_min_level;
		uint16 trivial_max_level     = (*cur)->trivial_max_level;
		bool   fits_trivial_criteria = (
			(trivial_min_level > 0 && killer_level < trivial_min_level) ||
			(trivial_max_level > 0 && killer_level > trivial_max_level)
		);

		if (fits_trivial_criteria) {
			material = EQ::InventoryProfile::CalcMaterialFromSlot((*cur)->equip_slot);
			if (material != EQ::textures::materialInvalid) {
				SendWearChange(material);
			}

			cur = m_loot_items.erase(cur);
			continue;
		}
		++cur;
	}

	UpdateEquipmentLight();
	if (UpdateActiveLight()) {
		SendAppearancePacket(AppearanceType::Light, GetActiveLightType());
	}
}

void NPC::ClearLootItems()
{
	LootItems::iterator cur, end;
	cur = m_loot_items.begin();
	end = m_loot_items.end();
	for (; cur != end; ++cur) {
		LootItem *item = *cur;
		safe_delete(item);
	}
	m_loot_items.clear();

	UpdateEquipmentLight();
	if (UpdateActiveLight()) {
		SendAppearancePacket(AppearanceType::Light, GetActiveLightType());
	}
}

void NPC::QueryLoot(Client *to, bool is_pet_query)
{
	if (!m_loot_items.empty()) {
		if (!is_pet_query) {
			to->Message(
				Chat::White,
				fmt::format(
					"Loot | {} ({}) ID: {} Loottable ID: {}",
					GetName(),
					GetID(),
					GetNPCTypeID(),
					GetLoottableID()
				).c_str()
			);
		}

		int item_count = 0;

		for (auto current_item: m_loot_items) {
			int item_number = (item_count + 1);
			if (!current_item) {
				LogError("ItemList error, null item.");
				continue;
			}

			if (!current_item->item_id || !database.GetItem(current_item->item_id)) {
				LogError("Database error, invalid item.");
				continue;
			}

			EQ::SayLinkEngine linker;
			linker.SetLinkType(EQ::saylink::SayLinkLootItem);
			linker.SetLootData(current_item);

			to->Message(
				Chat::White,
				fmt::format(
					"Item {} | {} ({}){}",
					item_number,
					linker.GenerateLink().c_str(),
					current_item->item_id,
					(
						current_item->charges > 1 ?
							fmt::format(
								" Amount: {}",
								current_item->charges
							) :
							""
					)
				).c_str()
			);
			item_count++;
		}
	}

	if (!is_pet_query) {
		if (m_loot_platinum || m_loot_gold || m_loot_silver || m_loot_copper) {
			to->Message(
				Chat::White,
				fmt::format(
					"Money | {}",
					Strings::Money(
						m_loot_platinum,
						m_loot_gold,
						m_loot_silver,
						m_loot_copper
					)
				).c_str()
			);
		}
	}
}

bool NPC::HasItem(uint32 item_id)
{
	if (!database.GetItem(item_id)) {
		return false;
	}

	for (auto loot_item: m_loot_items) {
		if (!loot_item) {
			LogError("NPC::HasItem() - ItemList error, null item");
			continue;
		}

		if (!loot_item->item_id || !database.GetItem(loot_item->item_id)) {
			LogError("NPC::HasItem() - Database error, invalid item");
			continue;
		}

		if (loot_item->item_id == item_id) {
			return true;
		}
	}
	return false;
}

uint32 NPC::CountItem(uint32 item_id)
{
	uint32 item_count = 0;
	if (!database.GetItem(item_id)) {
		return item_count;
	}

	for (auto loot_item: m_loot_items) {
		if (!loot_item) {
			LogError("NPC::CountItem() - ItemList error, null item");
			continue;
		}

		if (!loot_item->item_id || !database.GetItem(loot_item->item_id)) {
			LogError("NPC::CountItem() - Database error, invalid item");
			continue;
		}

		if (loot_item->item_id == item_id) {
			item_count += loot_item->charges > 0 ? loot_item->charges : 1;
		}
	}
	return item_count;
}

uint32 NPC::GetLootItemIDBySlot(uint16 loot_slot)
{
	for (auto loot_item: m_loot_items) {
		if (loot_item->lootslot == loot_slot) {
			return loot_item->item_id;
		}
	}
	return 0;
}

uint16 NPC::GetFirstLootSlotByItemID(uint32 item_id)
{
	for (auto loot_item: m_loot_items) {
		if (loot_item->item_id == item_id) {
			return loot_item->lootslot;
		}
	}
	return 0;
}

void NPC::AddLootCash(
	uint32 in_copper,
	uint32 in_silver,
	uint32 in_gold,
	uint32 in_platinum
)
{
	m_loot_copper   = in_copper >= 0 ? in_copper : 0;
	m_loot_silver   = in_silver >= 0 ? in_silver : 0;
	m_loot_gold     = in_gold >= 0 ? in_gold : 0;
	m_loot_platinum = in_platinum >= 0 ? in_platinum : 0;
}

void NPC::RemoveLootCash()
{
	m_loot_copper   = 0;
	m_loot_silver   = 0;
	m_loot_gold     = 0;
	m_loot_platinum = 0;
}
