#include "../common/housing/evolving_item_custody_db.h"
#include "../common/evolving_items.h"

#include <cmath>
#include <unordered_set>

#include "../common/events/player_event_logs.h"
#include "../common/global_define.h"

#include "client.h"
#include "string_ids.h"
#include "worldserver.h"

extern WorldServer worldserver;
extern QueryServ*  QServ;
const std::string  SUB_TYPE_DELIMITER = ".";

namespace {
	// The RoF2 client only fills the low dword of its outgoing row ids; the
	// upper half of the 64-bit field can contain stale packet-buffer bytes (the
	// same reason activated needs its low-byte mask). Look up the exact row id
	// first, then its low-32-bit alias, but only accept a live row owned by this
	// character. This keeps real >32-bit row ids working while tolerating the
	// stock client's 32-bit field.
	CharacterEvolvingItemsRepository::CharacterEvolvingItems FindOwnedEvolveRowForClient(
		Database &db, const uint32 char_id, const uint64 raw_uid
	)
	{
		if (!raw_uid) {
			return CharacterEvolvingItemsRepository::NewEntity();
		}

		auto row = CharacterEvolvingItemsRepository::FindOne(db, raw_uid);
		if (row.id && row.character_id == char_id && row.deleted_at == 0) {
			return row;
		}

		const uint64 low_uid = static_cast<uint32>(raw_uid);
		if (low_uid && low_uid != raw_uid) {
			row = CharacterEvolvingItemsRepository::FindOne(db, low_uid);
			if (row.id && row.character_id == char_id && row.deleted_at == 0) {
				return row;
			}
		}

		return CharacterEvolvingItemsRepository::NewEntity();
	}
}

// ---------------------------------------------------------------------------
// Live instance lookup for an evolve row's item id.
//
// HasItem() answers a socketed augment with the SLOT_AUGMENT_GENERIC_RETURN
// sentinel (1001) instead of a slot, so GetItem(HasItem(id)) is null for every
// evolving augment: the tab lists the row, the toggle persists the row, and
// nothing in memory is ever lit. Walk worn items, carried items and the
// contents of carried containers, checking each one's sockets.
EQ::ItemInstance* Client::FindEvolvingItemInstance(uint32 item_id)
{
	auto scan_container = [item_id](EQ::ItemInstance *container) -> EQ::ItemInstance * {
		if (!container) {
			return nullptr;
		}

		if (container->GetID() == item_id) {
			return container;
		}

		for (uint8 s = EQ::invaug::SOCKET_BEGIN; s <= EQ::invaug::SOCKET_END; s++) {
			EQ::ItemInstance *aug = container->GetAugment(s);
			if (aug && aug->GetID() == item_id) {
				return aug;
			}
		}

		return nullptr;
	};

	// An item plus its sockets and (when it is a bag) its carried contents.
	auto scan_bag = [&](EQ::ItemInstance *container) -> EQ::ItemInstance * {
		if (EQ::ItemInstance *hit = scan_container(container)) {
			return hit;
		}

		if (!container || !container->IsClassBag()) {
			return nullptr;
		}

		for (uint8 bag_slot = EQ::invbag::SLOT_BEGIN; bag_slot <= EQ::invbag::SLOT_END; bag_slot++) {
			if (EQ::ItemInstance *hit = scan_container(container->GetItem(bag_slot))) {
				return hit;
			}
		}

		return nullptr;
	};

	auto scan_bucket = [&](auto &bucket) -> EQ::ItemInstance * {
		for (auto &[bucket_slot, inst] : bucket) {
			if (!inst) {
				continue;
			}
			if (EQ::ItemInstance *hit = scan_bag(inst)) {
				return hit;
			}
		}
		return nullptr;
	};

	if (EQ::ItemInstance *hit = scan_bucket(GetInv().GetWorn())) {
		return hit;
	}

	if (EQ::ItemInstance *hit = scan_bucket(GetInv().GetPersonal())) {
		return hit;
	}

	if (EQ::ItemInstance *hit = scan_bucket(GetInv().GetBank())) {
		return hit;
	}

	for (auto it = GetInv().cursor_cbegin(); it != GetInv().cursor_cend(); ++it) {
		if (EQ::ItemInstance *hit = scan_bag(*it)) {
			return hit;
		}
	}

	return nullptr;
}

void Client::DoEvolveItemToggle(const EQApplicationPacket *app)
{
	const auto in   = reinterpret_cast<EvolveItemToggle *>(app->pBuffer);
	auto       item = FindOwnedEvolveRowForClient(database, CharacterID(), in->unique_id);

	// The RoF2 client fills only the low byte of the activated dword; the
	// other three bytes are whatever was in its packet buffer (an ON request
	// for uid 30 arrived as 0x2DA87601). Reading the dword raw made every
	// non-zero high byte an ON, so a "turn it off" request carrying
	// 0x2DA87600 would still store 1. Only the low byte is the boolean.
	const bool requested_active = (in->activated & 0xFF) != 0;

	LogEvolveItemDetail(
		"Character ID <green>[{}] requested to set evolve item with unique id <yellow>[{}] to status <yellow>[{}] (raw <yellow>[{}])",
		CharacterID(),
		in->unique_id,
		requested_active ? 1 : 0,
		in->activated
	);

	if (!item.id) {
		LogInfo(
			"EVOTOGGLE reject char [{}] raw_uid [{}] low_uid [{}] action [{}] activated_raw [{}]",
			CharacterID(), in->unique_id, static_cast<uint32>(in->unique_id), in->action, in->activated
		);
		LogEvolveItemDetail(
			"Character ID <green>[{}] toggle evolve item unique id <yellow>[{}] failed (missing, deleted or not owned)",
			CharacterID(), in->unique_id);
		return;
	}
	if (item.id != in->unique_id) {
		LogInfo(
			"EVOTOGGLE low-dword uid alias char [{}] raw_uid [{}] resolved_uid [{}] item [{}]",
			CharacterID(), in->unique_id, item.id, item.item_id
		);
	}

	// Housing custody owns the row while it is held elsewhere: the zone thread may
	// not mutate activation state for an item that is held outside the inventory.
	try {
		if (Housing::EvolvingItemCustody::Held(database, item.id)) {
			return;
		}
	}
	catch (...) {
		return;
	}

	const bool was_active = item.activated != 0;
	item.activated        = requested_active ? 1 : 0;

	// Activation cap: keep at most MaxActiveEvolvingItems live items. Turning
	// one on while at the cap makes room by deactivating the least-progressed
	// active item (never the one being turned on, never a final-tier item).
	const int active_cap = RuleI(EvolvingItems, MaxActiveEvolvingItems);
	const auto *target_def = database.GetItem(item.item_id);
	const bool target_counts_toward_cap = target_def && target_def->EvolvingLevel < target_def->EvolvingMax;
	if (item.activated && !was_active && active_cap > 0 && target_counts_toward_cap) {
		for (int guard = 0; guard < 64 && CountActiveEvolvingItems(item.id) >= active_cap; ++guard) {
			auto victim = FindLeastProgressedActiveEvolvingItem(item.id);
			if (!victim.id) {
				break;
			}

			victim.activated = 0;
			CharacterEvolvingItemsRepository::ReplaceOne(database, victim);
			SetEvolvingItemActivatedForItem(victim.item_id, false);
			SendEvolvingPacket(EvolvingItems::Actions::UPDATE_ITEMS, victim);

			const auto *victim_def = database.GetItem(victim.item_id);
			Message(
				Chat::Yellow,
				"%s was deactivated - you can keep %i evolving item%s active at a time.",
				victim_def ? victim_def->Name : "An evolving item",
				active_cap,
				active_cap == 1 ? "" : "s"
			);
			LogEvolveItem(
				"Character ID <green>[{}] hit the evolving cap [{}] - deactivated item id [{}] uid [{}]",
				CharacterID(),
				active_cap,
				victim.item_id,
				victim.id
			);
		}
	}

	// HasItem answers a socketed augment with a sentinel, not a slot, so the
	// live instance comes from the socket-aware walk (a stale row must not crash).
	EQ::ItemInstance *inst = FindEvolvingItemInstance(item.item_id);
	if (inst && inst->IsEvolving() && inst->GetEvolveUniqueID() && inst->GetEvolveUniqueID() != item.id) {
		inst = nullptr;
	}

	if (inst) {
		inst->SetEvolveActivated(item.activated ? true : false);
	}
	else {
		Message(Chat::Yellow, "You are no longer carrying that item - activation saved for when you next hold it.");
	}

	CharacterEvolvingItemsRepository::ReplaceOne(database, item);

	SendEvolvingPacket(EvolvingItems::Actions::UPDATE_ITEMS, item);
}

void Client::SendEvolvingPacket(const int8 action, const CharacterEvolvingItemsRepository::CharacterEvolvingItems &item)
{
	auto       out  = std::make_unique<EQApplicationPacket>(OP_EvolveItem, sizeof(EvolveItemToggle));
	const auto data = reinterpret_cast<EvolveItemToggle *>(out->pBuffer);

	LogEvolveItemDetail(
		"Character ID <green>[{}] requested info for evolving item with unique id <yellow>[{}] status <yellow>[{}] "
		"percentage <yellow>[{}]",
		CharacterID(),
		item.id,
		item.activated,
		item.progression
	);

	data->action     = action;
	// The stock client never reads unknown_004; our dll uses it to name the
	// item an evolving id belongs to (a socketed augment is not in the client's
	// uid map, and the item packet carries augments as bare item ids).
	data->unknown_004 = item.item_id;
	data->unique_id  = item.id;
	data->percentage = item.progression;
	data->activated  = item.activated;

	QueuePacket(out.get());

	LogEvolveItem(
		"Sent evolve item with unique id <yellow>[{}] status <yellow>[{}] percentage <yellow>[{}] to Character ID "
		"<green>[{}]",
		data->unique_id,
		data->activated,
		data->percentage,
		CharacterID()
	);
}

// --- activation cap --------------------------------------------------------
// Only items that can still earn progression occupy a slot; a final-tier item
// (EvolvingLevel >= EvolvingMax) is skipped by the accrual path and is dead
// weight, so it never counts against the cap.

int Client::CountActiveEvolvingItems(uint64 exclude_id)
{
	auto rows = CharacterEvolvingItemsRepository::GetWhere(
		database,
		fmt::format(
			"`character_id` = {} AND `activated` = 1 AND `deleted_at` IS NULL",
			CharacterID()
		)
	);

	int count = 0;
	for (const auto &row : rows) {
		if (exclude_id && row.id == exclude_id) {
			continue;
		}

		const auto *def = database.GetItem(row.item_id);
		if (!def || def->EvolvingLevel >= def->EvolvingMax) {
			continue;
		}

		++count;
	}

	return count;
}

CharacterEvolvingItemsRepository::CharacterEvolvingItems
Client::FindLeastProgressedActiveEvolvingItem(uint64 exclude_id)
{
	auto rows = CharacterEvolvingItemsRepository::GetWhere(
		database,
		fmt::format(
			"`character_id` = {} AND `activated` = 1 AND `deleted_at` IS NULL",
			CharacterID()
		)
	);

	auto victim = CharacterEvolvingItemsRepository::NewEntity();
	bool found  = false;
	double victim_progression = 0.0;

	for (const auto &row : rows) {
		if (exclude_id && row.id == exclude_id) {
			continue;
		}

		const auto *def = database.GetItem(row.item_id);
		if (!def || def->EvolvingLevel >= def->EvolvingMax) {
			continue;
		}

		const uint64 amount = row.current_amount > 0 ? static_cast<uint64>(row.current_amount) : 0;
		const double progression = EvolvingItemsManager::Instance()->CalculateProgression(amount, row.item_id);
		if (!found || progression < victim_progression) {
			victim = row;
			victim_progression = progression;
			found  = true;
		}
	}

	return victim;
}

void Client::SetEvolvingItemActivatedForItem(uint32 item_id, bool activated)
{
	if (EQ::ItemInstance *inst = FindEvolvingItemInstance(item_id)) {
		inst->SetEvolveActivated(activated);
	}
}

// Characters can log in with more active rows than the cap allows (duplicate
// rows, an item re-lit after a tier-up). Shed the excess only - the player's
// chosen items must keep running.
void Client::NormalizeEvolvingItemActivation()
{
	const int cap = RuleI(EvolvingItems, MaxActiveEvolvingItems);

	// Tell our dinput8 dll which listing bound the Evolution tab uses this
	// zone-in: bound 22 (worn + their socketed augs) when
	// EvolvingItems:TabExcludeInventoryItems is set, the whole item array
	// otherwise. TAB_CONFIG is swallowed by the dll's evolve tap; the stock
	// client handler never sees this action.
	{
		auto out        = std::make_unique<EQApplicationPacket>(OP_EvolveItem, sizeof(EvolveItemToggle));
		const auto data = reinterpret_cast<EvolveItemToggle *>(out->pBuffer);
		data->action     = EvolvingItems::Actions::TAB_CONFIG;
		data->unique_id  = 0;
		data->percentage = RuleB(EvolvingItems, TabExcludeInventoryItems) ? 1 : 0;
		QueuePacket(out.get());
	}

	auto rows = CharacterEvolvingItemsRepository::GetWhere(
		database,
		fmt::format("`character_id` = {} AND `deleted_at` IS NULL", CharacterID())
	);

	// Trim only the EXCESS, least-progressed first. Clearing every activated
	// row when one was over the line punished players who had already chosen
	// their three: one stale extra activation (a duplicate row, a maxed item
	// re-lit) turned the whole set off at the next login, which reads to the
	// player as every item silently stopping.
	int trimmed = 0;
	if (cap > 0) {
		for (int guard = 0; guard < 64 && CountActiveEvolvingItems() > cap; ++guard) {
			auto victim = FindLeastProgressedActiveEvolvingItem(0);
			if (!victim.id) {
				break;
			}

			victim.activated = 0;
			CharacterEvolvingItemsRepository::ReplaceOne(database, victim);
			SetEvolvingItemActivatedForItem(victim.item_id, false);
			SendEvolvingPacket(EvolvingItems::Actions::UPDATE_ITEMS, victim);
			++trimmed;
		}

		if (trimmed) {
			// Keep the publish loop below in step with the trims.
			rows = CharacterEvolvingItemsRepository::GetWhere(
				database,
				fmt::format("`character_id` = {} AND `deleted_at` IS NULL", CharacterID())
			);
		}
	}

	// Publish every row's state, not just the cleared ones: the client's
	// per-item activated byte is set from the zone-in item packets, and a stale
	// "1" makes an inactive item read "Active: yes" (and stay tinted) until
	// something pushes the truth.
	for (auto &row : rows) {
		// Keep the stored percentage in step with current_amount; older rows
		// (notably transfer-created ones) can carry a stale 0 here, which would
		// also make them the first eviction/trim victim.
		const uint64 amount = row.current_amount > 0 ? static_cast<uint64>(row.current_amount) : 0;
		const double progression = std::round(
			EvolvingItemsManager::Instance()->CalculateProgression(amount, row.item_id)
		);
		if (row.progression != progression) {
			row.progression = progression;
			CharacterEvolvingItemsRepository::ReplaceOne(database, row);
		}
		SendEvolvingPacket(EvolvingItems::Actions::UPDATE_ITEMS, row);
	}

	if (trimmed) {
		Message(
			Chat::Yellow,
			"You may keep %i evolving item%s active at a time - the least-progressed extra ones were switched off.",
			cap,
			cap == 1 ? "" : "s"
		);
		LogEvolveItem(
			"Character ID <green>[{}] logged in over the evolve cap [{}] - switched off [{}] least-progressed item(s)",
			CharacterID(),
			cap,
			trimmed
		);
	}
}

// Per-instance accrual for one evolving item - a worn item or a socketed
// augment. Called by ProcessEvolvingItem for both.
void Client::ProcessEvolvingInstance(
	EQ::ItemInstance *inst,
	const uint64 exp,
	const Mob *mob,
	std::vector<EQ::ItemInstance *> &queue
)
{
	if (!inst) {
		return;
	}

	if (!inst->IsEvolving() || !inst->GetEvolveActivated()) {
		// The activation cap leaves most worn rows deactivated, and this gate
		// dropped them with no zone-log line at all - invisible to accrual
		// diagnosis. Log the first skip per instance serial (evolving items
		// only; non-evolving worn items are not part of this system).
		if (inst->IsEvolving()) {
			static std::unordered_set<uint32> skip_logged;
			if (skip_logged.size() > 4096) {
				skip_logged.clear();
			}
			if (skip_logged.insert(inst->GetSerialNumber()).second) {
				LogInfo("EVOACC item [{}] serial [{}] char [{}] uid [{}] SKIP evo [1] act [{}]",
					inst->GetID(), inst->GetSerialNumber(), CharacterID(),
					inst->GetEvolveUniqueID(), inst->GetEvolveActivated() ? 1 : 0);
			}
		}
		return;
	}

	// EvolvingItems:DelayUponEquipping is a one-shot window after the item is
	// equipped (or zoned in), not a per-gain cooldown. Several inventory paths
	// re-mark worn items (SetEvolveEquipped(false) then (true)), which re-arms
	// the timer on the same instance - observed re-arming inside the same
	// second as a successful gain. Gating every kill on the timer therefore
	// held each item to one gain per 30 s, and a stage-2 item (1/10 of the
	// stage-1 energy) never visibly moved. Latch the window once it has
	// elapsed for this instance; after that the item gains on every
	// qualifying kill. A fresh instance (login, zone-in, evolved tier) starts
	// unlatched and still waits the full delay.
	if (!inst->GetEvolveDelaySatisfied()) {
		if (inst->GetTimers().contains("evolve") && !inst->GetTimers().at("evolve").Check(false)) {
			return;
		}
		inst->SetEvolveDelaySatisfied(true);
	}

	if (!EvolvingItemsManager::Instance()->GetEvolvingItemsCache().contains(inst->GetID())) {
		LogEvolveItem(
			"Character ID {} has an evolving item that is not found in the db. Please check your "
			"items_evolving_details table for item id {}",
			CharacterID(),
			inst->GetID()
		);
		return;
	}

		auto const type     = EvolvingItemsManager::Instance()->GetEvolvingItemsCache().at(inst->GetID()).type;
		auto const sub_type = EvolvingItemsManager::Instance()->GetEvolvingItemsCache().at(inst->GetID()).sub_type;

		auto sub_types = Strings::Split(sub_type, SUB_TYPE_DELIMITER);
		auto has_sub_type = [&](uint32_t type) {
			return Strings::Contains(sub_types, std::to_string(type));
		};

		switch (type) {
			case EvolvingItems::Types::AMOUNT_OF_EXP: {
				LogEvolveItemDetail("Type <green>[{}] Processing sub_type", type);

				// Determine the evolve amount based on sub_type conditions. Specific
				// subtypes win over ALL_EXP (the old chain put ALL_EXP in every
				// branch, so ALL_EXP always took the group rate).
				uint64 evolve_amount = 0;
				auto add_rate = [&](double rate) {
					evolve_amount = static_cast<uint64>(static_cast<double>(exp) * rate / 100.0);
				};

				if (has_sub_type(EvolvingItems::SubTypes::GROUP_EXP) && IsGrouped()) {
					add_rate(RuleR(EvolvingItems, PercentOfGroupExperience));
				}
				else if (has_sub_type(EvolvingItems::SubTypes::RAID_EXP) && IsRaidGrouped()) {
					add_rate(RuleR(EvolvingItems, PercentOfRaidExperience));
				}
				else if (has_sub_type(EvolvingItems::SubTypes::SOLO_EXP)) {
					add_rate(RuleR(EvolvingItems, PercentOfSoloExperience));
				}
				else if (has_sub_type(EvolvingItems::SubTypes::ALL_EXP)) {
					if (IsRaidGrouped()) {
						add_rate(RuleR(EvolvingItems, PercentOfRaidExperience));
					}
					else if (IsGrouped()) {
						add_rate(RuleR(EvolvingItems, PercentOfGroupExperience));
					}
					else {
						add_rate(RuleR(EvolvingItems, PercentOfSoloExperience));
					}
				}

				inst->SetEvolveAddToCurrentAmount(evolve_amount);
				inst->CalculateEvolveProgression();

				auto e = CharacterEvolvingItemsRepository::SetCurrentAmountAndProgression(
					database, inst->GetEvolveUniqueID(), inst->GetEvolveCurrentAmount(), inst->GetEvolveProgression()
				);
				if (!e.id) {
					break;
				}

				SendEvolvingPacket(EvolvingItems::Actions::UPDATE_ITEMS, e);

				LogEvolveItem(
					"Processing Complete for item id <green>[{1}] Type 1 Amount of EXP - SubType <yellow>[{0}] - "
					"Assigned <yellow>[{2}] of exp to <green>[{1}]",
					sub_type,
					inst->GetID(),
					exp * 0.001
				);

				if (inst->GetEvolveProgression() >= 100) {
					queue.push_back(inst);
				}

				break;
			}
			case EvolvingItems::Types::SPECIFIC_MOB_RACE: {
				LogEvolveItemDetail("Type <green>[{}] Processing sub type", type);
				if (mob && has_sub_type(mob->GetRace())) {
					LogEvolveItemDetail("Sub_Type <green>[{}] Processing Item", sub_type);
					inst->SetEvolveAddToCurrentAmount(1);
					inst->CalculateEvolveProgression();

					auto e = CharacterEvolvingItemsRepository::SetCurrentAmountAndProgression(
						database,
						inst->GetEvolveUniqueID(),
						inst->GetEvolveCurrentAmount(),
						inst->GetEvolveProgression()
					);
					if (!e.id) {
						break;
					}

					SendEvolvingPacket(EvolvingItems::Actions::UPDATE_ITEMS, e);

					LogEvolveItem(
						"Processing Complete for item id <green>[{1}] Type 3 Specific Mob Race - SubType "
						"<yellow>[{0}] "
						"- Increased count by 1 for <green>[{1}]",
						sub_type,
						inst->GetID()
					);
				}

				if (inst->GetEvolveProgression() >= 100) {
					queue.push_back(inst);
				}

				break;
			}
			case EvolvingItems::Types::SPECIFIC_ZONE_ID: {
				LogEvolveItemDetail("Type <green>[{}] Processing sub type", type);
				if (mob && has_sub_type(mob->GetZoneID())) {
					LogEvolveItemDetail("Sub_Type <green>[{}] Processing Item", sub_type);
					inst->SetEvolveAddToCurrentAmount(1);
					inst->CalculateEvolveProgression();

					auto e = CharacterEvolvingItemsRepository::SetCurrentAmountAndProgression(
						database,
						inst->GetEvolveUniqueID(),
						inst->GetEvolveCurrentAmount(),
						inst->GetEvolveProgression()
					);
					if (!e.id) {
						break;
					}

					SendEvolvingPacket(EvolvingItems::Actions::UPDATE_ITEMS, e);

					LogEvolveItem(
						"Processing Complete for item id <green>[{1}] Type 4 Specific Zone ID - SubType "
						"<yellow>[{0}] "
						"- Increased count by 1 for <green>[{1}]",
						sub_type,
						inst->GetID()
					);
				}

				if (inst->GetEvolveProgression() >= 100) {
					queue.push_back(inst);
				}

				break;
			}
			case EvolvingItems::Types::NUMBER_OF_KILLS: {
				LogEvolveItemDetail("Type <green>[{}] Processing sub type", type);
				if (mob) {
					if (mob->GetLevel() >= Strings::ToUnsignedInt(sub_types.front()) ||
						Strings::ToUnsignedInt(sub_types.front()) == 0
					) {
						LogEvolveItemDetail("Sub_Type <green>[{}] Processing Item", sub_type);
						inst->SetEvolveAddToCurrentAmount(1);
						inst->CalculateEvolveProgression();

						auto e = CharacterEvolvingItemsRepository::SetCurrentAmountAndProgression(
							database,
							inst->GetEvolveUniqueID(),
							inst->GetEvolveCurrentAmount(),
							inst->GetEvolveProgression()
						);
						if (!e.id) {
							break;
						}

						SendEvolvingPacket(EvolvingItems::Actions::UPDATE_ITEMS, e);

						LogEvolveItem(
							"Processing Complete for item id <green>[{1}] Type 4 Specific Zone ID - SubType "
							"<yellow>[{0}] "
							"- Increased count by 1 for <green>[{1}]",
							sub_type,
							inst->GetID()
						);
					}
				}

				if (inst->GetEvolveProgression() >= 100) {
					queue.push_back(inst);
				}

				break;
			}
			case EvolvingItems::Types::POWER_SOURCE_ENERGY: {
				// Legacy ench/leg energy curve (mirrors the retired slot-21
				// system): GetBaseExpValueForKill yields a small float per
				// kill (con table, Character modifiers, gearscore-of-final-
				// item division, tier floors, loot buff x1.5, XPRate), stored
				// x100 against required_amount (10000 = the old 100% fill).
				// Raids are skipped exactly as the old hook skipped them.
				if (!mob || (GetRaid() && GetRaid()->RaidCount())) {
					static std::unordered_set<uint32> raid_skip_logged;
					if (raid_skip_logged.size() > 4096) {
						raid_skip_logged.clear();
					}
					if (raid_skip_logged.insert(inst->GetSerialNumber()).second) {
						LogInfo("EVOACC item [{}] serial [{}] char [{}] uid [{}] SKIP raid [{}] mob [{}]",
							inst->GetID(), inst->GetSerialNumber(), CharacterID(), inst->GetEvolveUniqueID(),
							GetRaid() ? (int)GetRaid()->RaidCount() : 0, mob ? 1 : 0);
					}
					break;
				}

				// Final-stage items have no upgrade chain (GetMaxUpgrade
				// returns null when the item IS the max tier) and no further
				// evolution - skip them; the retired slot-21 system likewise
				// never accrued fully-upgraded items.
				if (inst->GetEvolveLvl() >= inst->GetMaxEvolveLvl()) {
					// One line per instance, not per kill: every final-tier item
					// that is still activated reaches here on every kill.
					static std::unordered_set<uint32> final_tier_logged;
					if (final_tier_logged.size() > 4096) {
						final_tier_logged.clear();
					}
					if (final_tier_logged.insert(inst->GetSerialNumber()).second) {
						LogInfo("EVOACC item [{}] serial [{}] char [{}] uid [{}] final tier lvl [{}] max [{}]",
							inst->GetID(), inst->GetSerialNumber(), CharacterID(), inst->GetEvolveUniqueID(),
							(int)inst->GetEvolveLvl(), (int)inst->GetMaxEvolveLvl());
					}
					break;
				}

				const int conlevel = static_cast<int>(Mob::GetLevelCon(GetLevel(), mob->GetLevel()));
				// The energy floors key on the UPGRADE TARGET's tier (the
				// retired slot-21 caller passed the next tier's id), not the
				// item's own tier: tier+1 from a base item floors at 0.75,
				// tier+1 from an Enchanted item at the orb curve's 0.075.
				// The orb floor is 1/10 of the stage-1 floor, so a stage-2
				// item gained exactly one tenth of the same family's stage-1
				// item and sat at 0% in the tab's integer percentage. Native
				// evolving items therefore pass their own stage-2 floor
				// (EvolvingItems:EnergyRateFloorTier2, 0.25 = the authored
				// v444 3:1 ratio) instead of the orb rule.
				const int item_tier = static_cast<int>(inst->GetID() / 1000000) + 1;

				// Use the evolve chain's final tier, not GetMaxUpgrade's blind
				//+1,000,000 walk: 14 converted chains (base ids 1001-1014) have
				// unrelated, non-evolving items at +3,000,000, which made the
				// energy divisor use the wrong item's stat score.
				EQ::ItemInstance *max_upgrade = nullptr;
				const uint32 final_item_id = EvolvingItemsManager::Instance()->GetFinalItemID(*inst);
				if (final_item_id && final_item_id != inst->GetID()) {
					max_upgrade = database.CreateItem(final_item_id);
				}
				if (!max_upgrade) {
					max_upgrade = inst->GetMaxUpgrade(database);
				}
				const float energy = GetBaseExpValueForKill(
					conlevel, item_tier, max_upgrade ? max_upgrade : inst,
					RuleR(EvolvingItems, EnergyRateFloorTier2)
				);
				safe_delete(max_upgrade);

				const uint64 energy_units = static_cast<uint64>(energy * 100.0f + 0.5f);


				inst->SetEvolveAddToCurrentAmount(energy_units);
				inst->CalculateEvolveProgression();

				auto e = CharacterEvolvingItemsRepository::SetCurrentAmountAndProgression(
					database,
					inst->GetEvolveUniqueID(),
					inst->GetEvolveCurrentAmount(),
					inst->GetEvolveProgression()
				);
				if (!e.id) {
					break;
				}

				SendEvolvingPacket(EvolvingItems::Actions::UPDATE_ITEMS, e);

				LogEvolveItem(
					"Processing Complete for item id <green>[{1}] Type 5 Power Source Energy - conlevel <yellow>[{0}] "
					"- Assigned <yellow>[{2}] energy units for <green>[{1}]",
					conlevel,
					inst->GetID(),
					energy_units
				);

				if (inst->GetEvolveProgression() >= 100) {
					queue.push_back(inst);
				}

				break;
			}
			default: {
			}
	}
}

void Client::ProcessEvolvingItem(const uint64 exp, const Mob *mob)
{
	std::vector<EQ::ItemInstance *> queue{};

	for (auto &[worn_slot, worn_inst]: GetInv().GetWorn()) {
		if (!worn_inst) {
			continue;
		}

		ProcessEvolvingInstance(worn_inst, exp, mob, queue);

		// Socketed augments evolve as first-class items alongside their
		// worn parent.
		for (uint8 s = EQ::invaug::SOCKET_BEGIN; s <= EQ::invaug::SOCKET_END; s++) {
			if (EQ::ItemInstance *aug = worn_inst->GetAugment(s)) {
				ProcessEvolvingInstance(aug, exp, mob, queue);
			}
		}
	}

	if (queue.empty()) {
		return;
	}

	// A queued instance can be destroyed by an earlier completion in this
	// same batch (a parent that evolves carries and deletes its socketed
	// augs); verify each is still reachable before completing it.
	for (auto const &i: queue) {
		bool reachable = false;
		for (auto &[worn_slot, worn_inst]: GetInv().GetWorn()) {
			if (!worn_inst) {
				continue;
			}

			if (worn_inst == i) {
				reachable = true;
				break;
			}

			for (uint8 s = EQ::invaug::SOCKET_BEGIN; s <= EQ::invaug::SOCKET_END; s++) {
				if (worn_inst->GetAugment(s) == i) {
					reachable = true;
					break;
				}
			}

			if (reachable) {
				break;
			}
		}

		if (reachable) {
			DoEvolveCheckProgression(*i);
		}
	}
}

void Client::DoEvolveItemDisplayFinalResult(const EQApplicationPacket *app)
{
	const auto in        = reinterpret_cast<EvolveItemToggle *>(app->pBuffer);

	const uint32 item_id = static_cast<uint32>(in->unique_id & 0xFFFFFFFF);
	if (item_id == 0) {
		LogEvolveItem("Error - Item ID of final evolve item is blank.");
		return;
	}

	std::unique_ptr<EQ::ItemInstance> const inst(database.CreateItem(item_id));
	if (!inst) {
		return;
	}

	LogEvolveItemDetail(
		"Character ID <green>[{}] requested to view final evolve item id <yellow>[{}] for evolve item id <yellow>[{}]",
		CharacterID(),
		item_id,
		EvolvingItemsManager::Instance()->GetFirstItemInLoreGroupByItemID(item_id)
	);

	inst->SetEvolveProgression(100);

	LogEvolveItemDetail(
		"Sending final result for item id <yellow>[{}] to Character ID <green>[{}]", item_id, CharacterID()
	);
	SendItemPacket(0, inst.get(), ItemPacketViewLink);
}

namespace {
	// Carry the parts of an item that are not stored in the per-tier item data:
	// dye, attunement, script state, ornaments and charges.
	void CopyEvolveItemState(const EQ::ItemInstance &from, EQ::ItemInstance &to)
	{
		if (!from || !to) {
			return;
		}

		to.SetColor(from.GetColor());
		to.SetAttuned(from.IsAttuned());
		to.SetCustomDataString(from.GetCustomDataString());
		to.SetOrnamentIcon(from.GetOrnamentationIcon());
		to.SetOrnamentationIDFile(from.GetOrnamentationIDFile());
		to.SetOrnamentHeroModel(from.GetOrnamentHeroModel());
		to.SetCharges(from.GetCharges());
	}
}

void Client::CarryAugmentsOnEvolve(EQ::ItemInstance &old_inst, EQ::ItemInstance &new_inst)
{
	if (!old_inst || !new_inst) {
		return;
	}

	// The array is captured before carried augments are detached from the old
	// item: the parcel loop below must still know every socket's original id.
	auto const augs = old_inst.GetAugmentIDs();
	std::vector<bool> aug_carried(static_cast<size_t>(EQ::invaug::SOCKET_END) + 1, false);

	if (old_inst.IsAugmented()) {
		for (uint8 r = EQ::invaug::SOCKET_BEGIN; r <= EQ::invaug::SOCKET_END; r++) {
			EQ::ItemInstance *aug = old_inst.GetAugment(r);
			if (!aug) {
				continue;
			}

			new_inst.PutAugment(r, *aug);
			EQ::ItemInstance *carried = new_inst.GetAugment(r);
			aug_carried[r] = (carried && carried->GetID() == aug->GetID());
			if (aug_carried[r]) {
				// Detach the original from the old item. Its clone in the new
				// item keeps the same evolve uid/row, so the row must stay live
				// when the old item is deleted below; the old item no longer
				// contains it, so DeleteItemInInventory will not retire it.
				old_inst.DeleteAugment(r);
			}
		}
	}

	if (RuleB(EvolvingItems, EnableParcelMerchants) &&
		!RuleB(EvolvingItems, DestroyAugmentsOnEvolve) &&
		old_inst.IsAugmented()) {
		std::vector<CharacterParcelsRepository::CharacterParcels> parcels;
		int32 next_slot = FindNextFreeParcelSlotUsingMemory();
		for (uint8 r = EQ::invaug::SOCKET_BEGIN; r <= EQ::invaug::SOCKET_END; r++) {
			const uint32 item_id = (r < augs.size()) ? augs[r] : 0;
			if (!item_id || (r < aug_carried.size() && aug_carried[r])) {
				continue;
			}

			if (next_slot == INVALID_INDEX) {
				break;
			}

			CharacterParcelsRepository::CharacterParcels p{};
			p.char_id   = CharacterID();
			p.from_name = "Evolving Item Sub-System";
			p.note      = fmt::format(
				"System automatically removed from {} which recently evolved.",
				old_inst.GetItem() ? old_inst.GetItem()->Name : "an evolving item"
			);
			p.slot_id   = next_slot;
			p.sent_date = time(nullptr);
			p.item_id   = item_id;
			p.quantity  = 1;

			if (PlayerEventLogs::Instance()->IsEventEnabled(PlayerEvent::PARCEL_SEND)) {
				PlayerEvent::ParcelSend e{};
				e.from_player_name = p.from_name;
				e.to_player_name   = GetCleanName();
				e.item_id          = p.item_id;
				e.quantity         = 1;
				e.sent_date        = p.sent_date;
				RecordPlayerEventLog(PlayerEvent::PARCEL_SEND, e);
			}

			parcels.push_back(p);
			m_parcels.emplace(p.slot_id, p);
			next_slot = FindNextFreeParcelSlotUsingMemory();
		}

		if (!parcels.empty()) {
			CharacterParcelsRepository::InsertMany(database, parcels);
			SendParcelStatus();
			SendParcelIconStatus();
		}
	}
}

bool Client::DoEvolveCheckProgression(EQ::ItemInstance &inst)
{
	if (!inst) {
		return false;
	}

	if (inst.GetEvolveProgression() < 100 || inst.GetEvolveLvl() == inst.GetMaxEvolveLvl()) {
		return false;
	}

	const auto new_item_id = EvolvingItemsManager::Instance()->GetNextEvolveItemID(inst);
	if (!new_item_id) {
		return false;
	}

	std::unique_ptr<EQ::ItemInstance> new_inst(database.CreateItem(new_item_id));
	if (!new_inst) {
		return false;
	}

	const bool        old_active  = inst.GetEvolveActivated();
	const uint64      old_uid     = inst.GetEvolveUniqueID();
	const uint32      old_item_id = inst.GetID();
	const std::string old_name    = inst.GetItem() ? inst.GetItem()->Name : std::string();
	PlayerEvent::EvolveItem old_event{};
	EvolvingItemsManager::Instance()->LoadPlayerEvent(inst, old_event);

	// Socketed-augment evolution: the completed item may be an augment inside
	// a worn parent. RemoveItemBySerialNumber cannot unsocket, so handle it
	// here - unsocket the old tier, re-socket the evolved tier in place
	// (same family = same augtype fit), and push the updated parent.
	// Locate the parent by pointer identity: the queued `inst` is the exact
	// object RemoveAugment will hand back, and it must not be used after free.
	EQ::ItemInstance *sock_parent      = nullptr;
	int16             sock_parent_slot = INVALID_INDEX;
	uint8             sock_index       = 0;

	for (auto &[worn_slot, worn_inst] : GetInv().GetWorn()) {
		if (!worn_inst) {
			continue;
		}

		for (uint8 s = EQ::invaug::SOCKET_BEGIN; s <= EQ::invaug::SOCKET_END; s++) {
			if (worn_inst->GetAugment(s) == &inst) {
				sock_parent      = worn_inst;
				sock_parent_slot = worn_slot;
				sock_index       = s;
				break;
			}
		}

		if (sock_parent) {
			break;
		}
	}

	if (sock_parent) {
		CheckItemDiscoverability(new_item_id);

		CopyEvolveItemState(inst, *new_inst);
		new_inst->SetEvolveActivated(old_active);

		EQ::ItemInstance *old_aug = sock_parent->RemoveAugment(sock_index);
		sock_parent->PutAugment(sock_index, *new_inst);

		// The old tier's row must not survive the in-place replacement.
		if (old_uid) {
			CharacterEvolvingItemsRepository::SoftDelete(database, old_uid);
		}

		// Bind the evolved tier's row (the fresh instance starts unbound) and
		// arm its equip timer.
		PlayerEvent::EvolveItem new_event{};
		if (EQ::ItemInstance *socketed = sock_parent->GetAugment(sock_index)) {
			socketed->SetEvolveActivated(old_active);
			EvolvingItemsManager::Instance()->DoLootChecks(
				CharacterID(), static_cast<uint16>(sock_parent_slot), *socketed
			);

			EvolvingItemsManager::Instance()->LoadPlayerEvent(*socketed, new_event);
			new_event.status = "Evolved Item due to obtaining progression - New augment tier socketed in place.";
			RecordPlayerEventLog(PlayerEvent::EVOLVE_ITEM, new_event);
		}

		database.SaveInventory(CharacterID(), sock_parent, sock_parent_slot);
		SendItemPacket(sock_parent_slot, sock_parent, ItemPacketTrade);

		old_event.status = "Evolved Item due to obtaining progression - Old augment tier removed from its socket.";
		RecordPlayerEventLog(PlayerEvent::EVOLVE_ITEM, old_event);

		MessageString(Chat::Yellow, EVOLVE_ITEM_EVOLVED, old_name.c_str());

		LogEvolveItem(
			"Evolved socketed augment id <red>[{}] into item id <green>[{}] in place for Character ID <green>[{}]",
			old_item_id,
			new_item_id,
			CharacterID());

		CalcBonuses();
		safe_delete(old_aug);
		return true;
	}

	// Worn-item evolution: carry item state and socketed augments onto the
	// next tier before removing the old item.
	CopyEvolveItemState(inst, *new_inst);
	new_inst->SetEvolveActivated(old_active);
	CarryAugmentsOnEvolve(inst, *new_inst);
	CheckItemDiscoverability(new_item_id);

	RemoveItemBySerialNumber(inst.GetSerialNumber());
	old_event.status = "Evolved Item due to obtaining progression - Old Evolve Item removed from inventory.";
	RecordPlayerEventLog(PlayerEvent::EVOLVE_ITEM, old_event);

	PushItemOnCursor(*new_inst, true);
	PlayerEvent::EvolveItem new_event{};
	EvolvingItemsManager::Instance()->LoadPlayerEvent(*new_inst, new_event);
	new_event.status = "Evolved Item due to obtaining progression - New Evolve Item placed in inventory.";
	RecordPlayerEventLog(PlayerEvent::EVOLVE_ITEM, new_event);

	MessageString(Chat::Yellow, EVOLVE_ITEM_EVOLVED, old_name.c_str());

	LogEvolveItem(
		"Evolved item id <red>[{}] into item id <green>[{}] for Character ID <green>[{}]",
		old_item_id,
		new_item_id,
		CharacterID());

	CalcBonuses();
	return true;
}


void Client::SendEvolveXPTransferWindow()
{
	auto       out  = std::make_unique<EQApplicationPacket>(OP_EvolveItem, sizeof(EvolveItemToggle));
	const auto data = reinterpret_cast<EvolveItemToggle *>(out->pBuffer);

	data->action    = 1;

	QueuePacket(out.get());
}

bool Client::ResolveEvolveTransferItems(
	uint64            item1_unique_id,
	uint64            item2_unique_id,
	EQ::ItemInstance *&inst_from,
	EQ::ItemInstance *&inst_to
)
{
	inst_from = nullptr;
	inst_to   = nullptr;

	if (!item1_unique_id || !item2_unique_id) {
		return false;
	}

	// Client-supplied ids may carry stale upper dword bits; resolve them to
	// owned live rows first, then use the canonical row ids for every lookup.
	const auto row_from = FindOwnedEvolveRowForClient(database, CharacterID(), item1_unique_id);
	const auto row_to   = FindOwnedEvolveRowForClient(database, CharacterID(), item2_unique_id);
	if (!row_from.id || !row_to.id || row_from.id == row_to.id) {
		return false;
	}

	const auto slot_1 = GetInv().HasEvolvingItem(
		row_from.id, 1, invWherePersonal | invWhereWorn | invWhereCursor
	);
	const auto slot_2 = GetInv().HasEvolvingItem(
		row_to.id, 1, invWherePersonal | invWhereWorn | invWhereCursor
	);

	if (
		slot_1 == INVALID_INDEX || slot_2 == INVALID_INDEX || slot_1 == slot_2 ||
		slot_1 == EQ::invslot::SLOT_AUGMENT_GENERIC_RETURN ||
		slot_2 == EQ::invslot::SLOT_AUGMENT_GENERIC_RETURN
	) {
		return false;
	}

	inst_from = GetInv().GetItem(slot_1);
	inst_to   = GetInv().GetItem(slot_2);
	if (!inst_from || !inst_to || inst_from == inst_to) {
		inst_from = nullptr;
		inst_to   = nullptr;
		return false;
	}

	if (inst_from->GetEvolveUniqueID() != row_from.id || inst_to->GetEvolveUniqueID() != row_to.id) {
		inst_from = nullptr;
		inst_to   = nullptr;
		return false;
	}

	// Verify both rows are live, belong to this character and match the
	// resolved item. HasEvolvingItem can also answer uid 0 for any item with
	// default details, so the row identity is the authoritative check.
	if (
		row_from.item_id != inst_from->GetID() ||
		row_to.item_id != inst_to->GetID()
	) {
		inst_from = nullptr;
		inst_to   = nullptr;
		return false;
	}

	return true;
}

void Client::SendEvolveXPWindowDetails(const EQApplicationPacket *app)
{
	const auto in = reinterpret_cast<EvolveXPWindowReceive *>(app->pBuffer);

	EQ::ItemInstance *inst_from = nullptr;
	EQ::ItemInstance *inst_to   = nullptr;
	if (!ResolveEvolveTransferItems(in->item1_unique_id, in->item2_unique_id, inst_from, inst_to)) {
		return;
	}

	const auto results = EvolvingItemsManager::Instance()->DetermineTransferResults(*inst_from, *inst_to);

	if (!results.item_from_id || !results.item_to_id) {
		SendEvolveTransferResults(*inst_from, *inst_to, *inst_from, *inst_to, 0, 0);
		return;
	}

	std::unique_ptr<EQ::ItemInstance> inst_from_new(database.CreateItem(results.item_from_id));
	std::unique_ptr<EQ::ItemInstance> inst_to_new(database.CreateItem(results.item_to_id));
	if (!inst_from_new || !inst_to_new) {
		SendEvolveTransferResults(*inst_from, *inst_to, *inst_from, *inst_to, 0, 0);
		return;
	}

	CopyEvolveItemState(*inst_from, *inst_from_new);
	CopyEvolveItemState(*inst_to, *inst_to_new);
	inst_from_new->SetEvolveActivated(inst_from->GetEvolveActivated());
	inst_to_new->SetEvolveActivated(inst_to->GetEvolveActivated());
	inst_from_new->SetEvolveCurrentAmount(results.item_from_current_amount);
	inst_from_new->CalculateEvolveProgression();
	inst_to_new->SetEvolveCurrentAmount(results.item_to_current_amount);
	inst_to_new->CalculateEvolveProgression();

	SendEvolveTransferResults(
		*inst_from, *inst_to, *inst_from_new, *inst_to_new, results.compatibility, results.max_transfer_level);
}

void Client::DoEvolveTransferXP(const EQApplicationPacket *app)
{
	const auto in = reinterpret_cast<EvolveXPWindowReceive *>(app->pBuffer);

	EQ::ItemInstance *inst_from = nullptr;
	EQ::ItemInstance *inst_to   = nullptr;
	if (!ResolveEvolveTransferItems(in->item1_unique_id, in->item2_unique_id, inst_from, inst_to)) {
		Message(Chat::Red, "Transfer Failed.  Incompatible Items.");
		LogEvolveItem("Transfer Failed for Character ID <green>[{}] (resolve)", CharacterID());
		return;
	}

	const auto results = EvolvingItemsManager::Instance()->DetermineTransferResults(*inst_from, *inst_to);

	if (!results.item_from_id || !results.item_to_id) {
		Message(Chat::Red, "Transfer Failed.  Incompatible Items.");
		LogEvolveItem("Transfer Failed for Character ID <green>[{}]", CharacterID());
		return;
	}

	std::unique_ptr<EQ::ItemInstance> inst_from_new(database.CreateItem(results.item_from_id));
	std::unique_ptr<EQ::ItemInstance> inst_to_new(database.CreateItem(results.item_to_id));
	if (!inst_from_new || !inst_to_new) {
		Message(Chat::Red, "Transfer Failed.  Incompatible Items.");
		LogEvolveItem("Transfer Failed for Character ID <green>[{}]", CharacterID());
		return;
	}

	const uint32 to_old_id   = inst_to->GetID();
	const bool   from_active = inst_from->GetEvolveActivated();
	const bool   to_active   = inst_to->GetEvolveActivated();

	PlayerEvent::EvolveItem from_old_event{};
	PlayerEvent::EvolveItem to_old_event{};
	EvolvingItemsManager::Instance()->LoadPlayerEvent(*inst_from, from_old_event);
	EvolvingItemsManager::Instance()->LoadPlayerEvent(*inst_to, to_old_event);

	CopyEvolveItemState(*inst_from, *inst_from_new);
	CopyEvolveItemState(*inst_to, *inst_to_new);
	inst_from_new->SetEvolveActivated(from_active);
	inst_to_new->SetEvolveActivated(to_active);
	inst_from_new->SetEvolveCurrentAmount(results.item_from_current_amount);
	inst_from_new->CalculateEvolveProgression();
	inst_to_new->SetEvolveCurrentAmount(results.item_to_current_amount);
	inst_to_new->CalculateEvolveProgression();

	// Move socketed augments onto the replacement items before the old items
	// are deleted: carried augments keep their rows, extras are parceled.
	CarryAugmentsOnEvolve(*inst_from, *inst_from_new);
	CarryAugmentsOnEvolve(*inst_to, *inst_to_new);

	// Remove both originals before placing either replacement so a new item
	// whose id matches the other original cannot bind to its doomed row.
	RemoveItemBySerialNumber(inst_from->GetSerialNumber());
	from_old_event.status = "Transfer XP - Original FROM Evolve Item removed from inventory.";
	RecordPlayerEventLog(PlayerEvent::EVOLVE_ITEM, from_old_event);

	RemoveItemBySerialNumber(inst_to->GetSerialNumber());
	to_old_event.status = "Transfer XP - Original TO Evolve Item removed from inventory.";
	RecordPlayerEventLog(PlayerEvent::EVOLVE_ITEM, to_old_event);

	PushItemOnCursor(*inst_from_new, true);
	PlayerEvent::EvolveItem from_new_event{};
	EvolvingItemsManager::Instance()->LoadPlayerEvent(*inst_from_new, from_new_event);
	from_new_event.status = "Transfer XP - Updated FROM item placed in inventory.";
	RecordPlayerEventLog(PlayerEvent::EVOLVE_ITEM, from_new_event);

	PushItemOnCursor(*inst_to_new, true);
	PlayerEvent::EvolveItem to_new_event{};
	EvolvingItemsManager::Instance()->LoadPlayerEvent(*inst_to_new, to_new_event);
	to_new_event.status = "Transfer XP - Updated TO Evolve item placed in inventory.";
	RecordPlayerEventLog(PlayerEvent::EVOLVE_ITEM, to_new_event);

	LogEvolveItem(
		"Evolve Transfer XP resulted in evolved item id <red>[{}] into item id <green>[{}] for Character ID "
		"<green>[{}]",
		to_old_id,
		inst_to_new->GetID(),
		CharacterID()
	);

	CalcBonuses();
}

void Client::SendEvolveTransferResults(
	const EQ::ItemInstance &inst_from,
	const EQ::ItemInstance &inst_to,
	const EQ::ItemInstance &inst_from_new,
	const EQ::ItemInstance &inst_to_new,
	const uint32            compatibility,
	const uint32            max_transfer_level)
{
	std::stringstream           ss;
	cereal::BinaryOutputArchive ar(ss);

	EvolveXPWindowSend e{};
	e.action             = EvolvingItems::Actions::TRANSFER_WINDOW_DETAILS;
	e.compatibility      = compatibility;
	e.item1_unique_id    = inst_from.GetEvolveUniqueID();
	e.item2_unique_id    = inst_to.GetEvolveUniqueID();
	e.max_transfer_level = max_transfer_level;
	e.item1_present      = 1;
	e.item2_present      = 1;
	e.serialize_item_1   = inst_from_new.Serialize(0);
	e.serialize_item_2   = inst_to_new.Serialize(0);

	{
		ar(e);
	}

	uint32 packet_size = sizeof(EvolveItemMessaging) + ss.str().length();

	std::unique_ptr<EQApplicationPacket> out(new EQApplicationPacket(OP_EvolveItem, packet_size));
	const auto                           data = reinterpret_cast<EvolveItemMessaging *>(out->pBuffer);

	data->action                              = EvolvingItems::Actions::TRANSFER_WINDOW_DETAILS;
	memcpy(data->serialized_data, ss.str().data(), ss.str().length());

	QueuePacket(out.get());

	ss.str("");
	ss.clear();
}
