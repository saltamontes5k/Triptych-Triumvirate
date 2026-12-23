#include "evolving_items.h"
#include "item_instance.h"
#include "events/player_event_logs.h"
#include "repositories/character_evolving_items_repository.h"

#include <fmt/format.h>
#include <cmath>
#include <limits>

EvolvingItemsManager::EvolvingItemsManager()
{
	m_db         = nullptr;
	m_content_db = nullptr;
}

void EvolvingItemsManager::LoadEvolvingItems() const
{
	auto const &results = ItemsEvolvingDetailsRepository::All(*m_content_db);

	if (results.empty()) {
		return;
	}

	std::ranges::transform(
		results.begin(),
		results.end(),
		std::inserter(
			EvolvingItemsManager::Instance()->GetEvolvingItemsCache(),
			EvolvingItemsManager::Instance()->GetEvolvingItemsCache().end()
		),
		[](const ItemsEvolvingDetailsRepository::ItemsEvolvingDetails &x) {
			return std::make_pair(x.item_id, x);
		}
	);
}

void EvolvingItemsManager::SetDatabase(Database *db)
{
	m_db = db;
}

void EvolvingItemsManager::SetContentDatabase(Database *db)
{
	m_content_db = db;
}

double EvolvingItemsManager::CalculateProgression(const uint64 current_amount, const uint32 item_id)
{
	if (!EvolvingItemsManager::Instance()->GetEvolvingItemsCache().contains(item_id)) {
		return 0;
	}

	return EvolvingItemsManager::Instance()->GetEvolvingItemsCache().at(item_id).required_amount > 0
		? static_cast<double>(current_amount)
		  / static_cast<double>(EvolvingItemsManager::Instance()->GetEvolvingItemsCache().at(item_id).required_amount) * 100
		: 0;
}

void EvolvingItemsManager::DoLootChecks(const uint32 char_id, const uint16 slot_id, const EQ::ItemInstance &inst) const
{
	if (!inst) {
		return;
	}

	const bool should_be_equipped =
		inst.IsEvolving() && slot_id <= EQ::invslot::EQUIPMENT_END && slot_id >= EQ::invslot::EQUIPMENT_BEGIN;
	if (inst.GetEvolveEquipped() != should_be_equipped) {
		inst.SetEvolveEquipped(should_be_equipped);
	}

	if (!inst.IsEvolving()) {
		return;
	}

	const bool equipped = inst.GetEvolveEquipped();

	// Re-sync from an existing row. An instance that was re-socketed or moved
	// while the player had the item toggled on keeps whatever activated byte it
	// was born with, and ProcessEvolvingInstance then skips it for the whole
	// session - the zone log shows a live item stuck at act [0] while its row
	// says 1. A deleted or foreign row is treated as stale: we fall through and
	// bind/create a live row for this character instead of resurrecting it.
	if (inst.GetEvolveUniqueID()) {
		auto row = CharacterEvolvingItemsRepository::FindOne(*m_db, inst.GetEvolveUniqueID());
		if (row.id && row.character_id == char_id && row.deleted_at == 0) {
			inst.SetEvolveUniqueID(row.id);
			inst.SetEvolveCharID(row.character_id);
			inst.SetEvolveItemID(row.item_id);
			inst.SetEvolveActivated(row.activated != 0);
			inst.SetEvolveCurrentAmount(row.current_amount > 0 ? static_cast<uint64>(row.current_amount) : 0);
			inst.CalculateEvolveProgression();
			const uint32 final_item_id = row.final_item_id ? row.final_item_id : GetFinalItemID(inst);
			inst.SetEvolveFinalItemID(final_item_id);

			row.equipped     = equipped ? 1 : 0;
			row.progression  = inst.GetEvolveProgression();
			row.final_item_id = final_item_id;
			CharacterEvolvingItemsRepository::UpdateOne(*m_db, row);
			return;
		}

		// Stale/deleted/foreign row: do not carry its old progress onto the new
		// binding below. (Items with uid 0 may carry real in-memory progress,
		// e.g. a freshly created transfer result; only reset when a uid existed.)
		inst.SetEvolveUniqueID(0);
		inst.SetEvolveCharID(0);
		inst.SetEvolveItemID(0);
		inst.SetEvolveActivated(false);
		inst.SetEvolveCurrentAmount(0);
		inst.SetEvolveProgression(0);
		inst.SetEvolveFinalItemID(0);
	}

	// Duplicate-row guard: the login load and runtime socketing can each
	// create a row for the same (character, item), and the client's Evolution
	// tab binds against whichever row it finds first - a second row splits the
	// state (toggle writes one, accrual reads the other). Bind to the existing
	// live row when one is present.
	auto existing = CharacterEvolvingItemsRepository::GetWhere(
		*m_db,
		fmt::format(
			"`character_id` = '{}' AND `item_id` = '{}' AND `deleted_at` IS NULL",
			char_id,
			inst.GetID()
		)
	);

	if (!existing.empty()) {
		auto e = existing.front();

		inst.SetEvolveUniqueID(e.id);
		inst.SetEvolveCharID(e.character_id);
		inst.SetEvolveItemID(e.item_id);
		inst.SetEvolveActivated(e.activated != 0);
		inst.SetEvolveCurrentAmount(e.current_amount > 0 ? static_cast<uint64>(e.current_amount) : 0);
		inst.CalculateEvolveProgression();
		const uint32 final_item_id = e.final_item_id ? e.final_item_id : GetFinalItemID(inst);
		inst.SetEvolveFinalItemID(final_item_id);
		inst.SetEvolveEquipped(equipped);

		e.equipped      = equipped ? 1 : 0;
		e.progression   = inst.GetEvolveProgression();
		e.final_item_id = final_item_id;
		CharacterEvolvingItemsRepository::UpdateOne(*m_db, e);
		return;
	}

	auto e = CharacterEvolvingItemsRepository::NewEntity();

	e.character_id  = char_id;
	e.item_id       = inst.GetID();
	e.activated     = inst.GetEvolveActivated() ? 1 : 0;
	e.equipped      = equipped ? 1 : 0;
	e.final_item_id = GetFinalItemID(inst);
	e.current_amount = inst.GetEvolveCurrentAmount() > 0 ? static_cast<int64_t>(inst.GetEvolveCurrentAmount()) : 0;
	inst.CalculateEvolveProgression();
	e.progression   = inst.GetEvolveProgression();

	auto r = CharacterEvolvingItemsRepository::InsertOne(*m_db, e);
	if (!r.id) {
		return;
	}
	e.id = r.id;

	inst.SetEvolveUniqueID(e.id);
	inst.SetEvolveCharID(e.character_id);
	inst.SetEvolveItemID(e.item_id);
	inst.SetEvolveActivated(e.activated != 0);
	inst.SetEvolveEquipped(e.equipped);
	inst.SetEvolveFinalItemID(e.final_item_id);
}

uint32 EvolvingItemsManager::GetFinalItemID(const EQ::ItemInstance &inst) const
{
	if (!inst) {
		return 0;
	}

	// The map is keyed by item id, not by chain/level. Use an explicit
	// highest-level search so unrelated chains interleaved by item id cannot
	// affect the result and the comparator is never a non-strict ordering.
	uint32 final_item_id = 0;
	int    final_level   = -1;
	for (const auto &[item_id, details] : EvolvingItemsManager::Instance()->GetEvolvingItemsCache()) {
		if (details.item_evo_id != inst.GetEvolveLoreID()) {
			continue;
		}

		if (!final_item_id || details.item_evolve_level > final_level) {
			final_item_id = item_id;
			final_level   = details.item_evolve_level;
		}
	}

	return final_item_id;
}

uint32 EvolvingItemsManager::GetNextEvolveItemID(const EQ::ItemInstance &inst) const
{
	if (!inst) {
		return 0;
	}

	int8 const current_level = inst.GetEvolveLvl();

	const auto iterator = std::ranges::find_if(
		EvolvingItemsManager::Instance()->GetEvolvingItemsCache().cbegin(),
		EvolvingItemsManager::Instance()->GetEvolvingItemsCache().cend(),
		[&](const std::pair<uint32, ItemsEvolvingDetailsRepository::ItemsEvolvingDetails> &a) {
			return a.second.item_evo_id == inst.GetEvolveLoreID() &&
			       a.second.item_evolve_level == current_level + 1;
		}
	);

	if (iterator == std::end(EvolvingItemsManager::Instance()->GetEvolvingItemsCache())) {
		return 0;
	}

	return iterator->first;
}

ItemsEvolvingDetailsRepository::ItemsEvolvingDetails EvolvingItemsManager::GetEvolveItemDetails(const uint64 unique_id)
{
	if (GetEvolvingItemsCache().contains(unique_id)) {
		return GetEvolvingItemsCache().at(unique_id);
	}

	return ItemsEvolvingDetailsRepository::NewEntity();
}

std::vector<ItemsEvolvingDetailsRepository::ItemsEvolvingDetails> EvolvingItemsManager::GetEvolveIDItems(
	const uint32 evolve_id
)
{
	std::vector<ItemsEvolvingDetailsRepository::ItemsEvolvingDetails> e{};

	for (auto const &[key, value]: GetEvolvingItemsCache()) {
		if (value.item_evo_id == evolve_id) {
			e.push_back(value);
		}
	}

	std::ranges::sort(
		e.begin(),
		e.end(),
		[&](
		ItemsEvolvingDetailsRepository::ItemsEvolvingDetails const &a,
		ItemsEvolvingDetailsRepository::ItemsEvolvingDetails const &b
	) {
			return a.item_evolve_level < b.item_evolve_level;
		}
	);

	return e;
}

uint64 EvolvingItemsManager::GetTotalEarnedXP(const EQ::ItemInstance &inst)
{
	if (!inst) {
		return 0;
	}

	uint64 xp                 = inst.GetEvolveCurrentAmount();
	auto evolve_id_item_cache = GetEvolveIDItems(inst.GetEvolveLoreID());
	auto current_level        = inst.GetEvolveLvl();

	for (auto const &i: evolve_id_item_cache) {
		if (i.item_evolve_level < current_level) {
			xp += i.required_amount;
		}
	}

	return xp;
}

EvolveGetNextItem EvolvingItemsManager::GetNextItemByXP(const EQ::ItemInstance &inst_in, const int64 in_xp)
{
	EvolveGetNextItem ets{};
	if (!inst_in) {
		return ets;
	}

	const auto evolve_items = GetEvolveIDItems(inst_in.GetEvolveLoreID());
	if (evolve_items.empty()) {
		return ets;
	}

	const int8  current_level  = inst_in.GetEvolveLvl();
	const uint64 current_amount = inst_in.GetEvolveCurrentAmount();

	// The instance must be represented by the chain at its own level; otherwise
	// the transfer would rewrite the item from an unrelated tier.
	bool chain_matches_item = false;
	for (const auto &e : evolve_items) {
		if (e.item_evolve_level == current_level && e.item_id == inst_in.GetID()) {
			chain_matches_item = true;
			break;
		}
	}
	if (!chain_matches_item) {
		return ets;
	}

	int64  xp                 = in_xp > 0 ? in_xp : 0;
	uint32 max_transfer_level = 0;

	for (size_t i = 0; i < evolve_items.size(); ++i) {
		const auto &e = evolve_items[i];
		if (e.item_evolve_level < current_level) {
			continue;
		}

		const uint64 have = (e.item_evolve_level == current_level) ? current_amount : 0;
		const uint64 required = e.required_amount;
		if (!required) {
			// Chains without a positive requirement (preserved stock type-99
			// rows have required_amount=0) cannot accept transferred XP.
			return EvolveGetNextItem{};
		}

		const bool  has_next = (i + 1 < evolve_items.size());
		const int64 need     = (have >= required) ? 0 : static_cast<int64>(required - have);

		// No XP to apply to an already-current tier: leave it alone.
		if (xp == 0 && e.item_evolve_level == current_level) {
			ets.new_item_id         = e.item_id;
			ets.new_current_amount  = have;
			ets.from_current_amount = 0;
			ets.max_transfer_level  = max_transfer_level;
			return ets;
		}

		if (xp < need) {
			ets.new_item_id         = e.item_id;
			ets.new_current_amount  = have + static_cast<uint64>(xp);
			ets.from_current_amount = 0;
			ets.max_transfer_level  = max_transfer_level;
			return ets;
		}

		// Consume this tier's remaining requirement.
		xp -= need;
		max_transfer_level += 1;

		if (!has_next) {
			// Final tier: cap at 100% and return every leftover unit to FROM.
			ets.new_item_id         = e.item_id;
			ets.new_current_amount  = required;
			ets.from_current_amount = static_cast<uint64>(xp);
			ets.max_transfer_level  = max_transfer_level;
			return ets;
		}

		if (xp == 0) {
			// Exactly filled this tier. Advance the target to the next tier at 0%
			// instead of leaving it stalled at 100% of the old tier.
			ets.new_item_id         = evolve_items[i + 1].item_id;
			ets.new_current_amount  = 0;
			ets.from_current_amount = 0;
			ets.max_transfer_level  = max_transfer_level;
			return ets;
		}
	}

	// The loop can only exit through the returns above once a current chain is
	// found; return empty here for safety.
	return EvolveGetNextItem{};
}

EvolveTransfer EvolvingItemsManager::DetermineTransferResults(
	const EQ::ItemInstance &inst_from,
	const EQ::ItemInstance &inst_to
)
{
	EvolveTransfer ets{};
	if (!inst_from || !inst_to) {
		return ets;
	}
	if (&inst_from == &inst_to) {
		return ets;
	}
	if (inst_from.GetEvolveUniqueID() && inst_from.GetEvolveUniqueID() == inst_to.GetEvolveUniqueID()) {
		return ets;
	}

	auto evolving_details_inst_from = EvolvingItemsManager::Instance()->GetEvolveItemDetails(inst_from.GetID());
	auto evolving_details_inst_to   = EvolvingItemsManager::Instance()->GetEvolveItemDetails(inst_to.GetID());

	if (!evolving_details_inst_from.id || !evolving_details_inst_to.id) {
		return ets;
	}

	if (evolving_details_inst_from.type == evolving_details_inst_to.type) {
		uint32 compatibility = 0;
		uint64 xp            = 0;
		if (evolving_details_inst_from.sub_type == evolving_details_inst_to.sub_type) {
			compatibility = 100;
		}
		else {
			compatibility = 30;
		}

		xp           = EvolvingItemsManager::Instance()->GetTotalEarnedXP(inst_from) * compatibility / 100;
		if (xp > static_cast<uint64>(std::numeric_limits<int64>::max())) {
			xp = static_cast<uint64>(std::numeric_limits<int64>::max());
		}
		auto results = EvolvingItemsManager::Instance()->GetNextItemByXP(inst_to, xp);
		if (!results.new_item_id) {
			return ets;
		}

		ets.item_from_id             = EvolvingItemsManager::Instance()->GetFirstItemInLoreGroup(inst_from.GetEvolveLoreID());
		if (!ets.item_from_id) {
			return ets;
		}
		ets.item_from_current_amount = results.from_current_amount;
		ets.item_to_id               = results.new_item_id;
		ets.item_to_current_amount   = results.new_current_amount;
		ets.compatibility            = compatibility;
		ets.max_transfer_level       = results.max_transfer_level;
	}

	return ets;
}

uint32 EvolvingItemsManager::GetFirstItemInLoreGroup(const uint32 lore_id)
{
	for (auto const &[key, value]: GetEvolvingItemsCache()) {
		if (value.item_evo_id == lore_id && value.item_evolve_level == 1) {
			return key;
		}
	}

	return 0;
}

uint32 EvolvingItemsManager::GetFirstItemInLoreGroupByItemID(const uint32 item_id)
{
	for (auto const &[key, value]: GetEvolvingItemsCache()) {
		if (value.item_id == item_id) {
			for (auto const &[key2, value2]: GetEvolvingItemsCache()) {
				if (value2.item_evo_id == value.item_evo_id && value2.item_evolve_level == 1) {
					return key;
				}
			}
		}
	}

	return 0;
}

void EvolvingItemsManager::LoadPlayerEvent(const EQ::ItemInstance &inst, PlayerEvent::EvolveItem &e)
{
	if (!inst) {
		return;
	}

	e.item_id     = inst.GetID();
	e.item_name   = inst.GetItem() ? inst.GetItem()->Name : std::string();
	e.level       = inst.GetEvolveLvl();
	e.progression = inst.GetEvolveProgression();
	e.unique_id   = inst.GetEvolveUniqueID();
}
