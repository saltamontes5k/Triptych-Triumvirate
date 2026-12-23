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

namespace {
	std::mutex g_evolve_row_owner_mutex;
	std::unordered_map<uint64, const EQ::ItemInstance *> g_evolve_row_owners;
}

void EvolvingItemsManager::RegisterEvolveRowOwner(uint64 row_id, const EQ::ItemInstance *inst) const
{
	if (!row_id || !inst) {
		return;
	}
	std::scoped_lock lock(g_evolve_row_owner_mutex);
	g_evolve_row_owners[row_id] = inst;
}

void EvolvingItemsManager::UnregisterEvolveRowOwner(uint64 row_id) const
{
	if (!row_id) {
		return;
	}
	std::scoped_lock lock(g_evolve_row_owner_mutex);
	g_evolve_row_owners.erase(row_id);
}

const EQ::ItemInstance *EvolvingItemsManager::GetEvolveRowOwner(uint64 row_id) const
{
	std::scoped_lock lock(g_evolve_row_owner_mutex);
	auto it = g_evolve_row_owners.find(row_id);
	return it != g_evolve_row_owners.end() ? it->second : nullptr;
}

void EvolvingItemsManager::UnregisterEvolveRowOwners(const EQ::ItemInstance &inst) const
{
	std::function<void(const EQ::ItemInstance &)> visit = [&](const EQ::ItemInstance &node) {
		if (node.IsEvolving() && node.GetEvolveUniqueID()) {
			std::scoped_lock lock(g_evolve_row_owner_mutex);
			auto it = g_evolve_row_owners.find(node.GetEvolveUniqueID());
			if (it != g_evolve_row_owners.end() && it->second == &node) {
				g_evolve_row_owners.erase(it);
			}
		}

		auto *contents = const_cast<EQ::ItemInstance &>(node).GetContents();
		if (!contents) {
			return;
		}
		for (auto &[slot, child] : *contents) {
			if (child) {
				visit(*child);
			}
		}
	};
	visit(inst);
}

void EvolvingItemsManager::TransferEvolveRowOwners(const EQ::ItemInstance &from, const EQ::ItemInstance &to) const
{
	std::function<void(const EQ::ItemInstance &, const EQ::ItemInstance &)> visit =
		[&](const EQ::ItemInstance &from_node, const EQ::ItemInstance &to_node) {
			if (from_node.IsEvolving() && from_node.GetEvolveUniqueID()) {
				std::scoped_lock lock(g_evolve_row_owner_mutex);
				auto it = g_evolve_row_owners.find(from_node.GetEvolveUniqueID());
				if (it != g_evolve_row_owners.end() && it->second == &from_node) {
					it->second = &to_node;
				}
			}

			auto *from_contents = const_cast<EQ::ItemInstance &>(from_node).GetContents();
			auto *to_contents   = const_cast<EQ::ItemInstance &>(to_node).GetContents();
			if (!from_contents || !to_contents) {
				return;
			}
			for (auto &[slot, from_child] : *from_contents) {
				if (!from_child) {
					continue;
				}
				auto it = to_contents->find(slot);
				if (it != to_contents->end() && it->second) {
					visit(*from_child, *it->second);
				}
			}
		};
	visit(from, to);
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
	if (!inst || !m_db) {
		return;
	}

	const bool slot_is_equipment =
		slot_id >= EQ::invslot::EQUIPMENT_BEGIN && slot_id <= EQ::invslot::EQUIPMENT_END;

	auto create_row = [&](EQ::ItemInstance &target, const bool equipped) -> bool {
		auto e = CharacterEvolvingItemsRepository::NewEntity();

		e.character_id   = char_id;
		e.item_id        = target.GetID();
		e.activated      = target.GetEvolveActivated() ? 1 : 0;
		e.equipped       = equipped ? 1 : 0;
		e.final_item_id  = GetFinalItemID(target);
		e.current_amount = target.GetEvolveCurrentAmount() > 0
			? static_cast<int64_t>(target.GetEvolveCurrentAmount()) : 0;
		target.CalculateEvolveProgression();
		e.progression = target.GetEvolveProgression();

		auto r = CharacterEvolvingItemsRepository::InsertOne(*m_db, e);
		if (!r.id) {
			return false;
		}
		e.id = r.id;

		target.SetEvolveUniqueID(e.id);
		target.SetEvolveCharID(e.character_id);
		target.SetEvolveItemID(e.item_id);
		target.SetEvolveActivated(e.activated != 0);
		target.SetEvolveEquipped(equipped);
		target.SetEvolveFinalItemID(e.final_item_id);
		if (target.GetSerialNumber()) {
			RegisterEvolveRowOwner(e.id, &target);
		}
		return true;
	};

	auto sync_from_row = [&](EQ::ItemInstance &target,
		const CharacterEvolvingItemsRepository::CharacterEvolvingItems &row, const bool equipped) -> bool {
		target.SetEvolveUniqueID(row.id);
		target.SetEvolveCharID(row.character_id);
		target.SetEvolveItemID(row.item_id);
		target.SetEvolveActivated(row.activated != 0);
		target.SetEvolveCurrentAmount(row.current_amount > 0 ? static_cast<uint64>(row.current_amount) : 0);
		target.CalculateEvolveProgression();
		const uint32 final_item_id = row.final_item_id ? row.final_item_id : GetFinalItemID(target);
		target.SetEvolveFinalItemID(final_item_id);
		target.SetEvolveEquipped(equipped);

		auto updated          = row;
		updated.equipped      = equipped ? 1 : 0;
		updated.progression   = target.GetEvolveProgression();
		updated.final_item_id = final_item_id;
		CharacterEvolvingItemsRepository::UpdateOne(*m_db, updated);
		if (target.GetSerialNumber()) {
			RegisterEvolveRowOwner(row.id, &target);
		}
		return true;
	};

	// Visit an item, its socketed augments and its carried contents. Rows are
	// owned by the live ItemInstance pointer: two copies may carry the same uid
	// (login duplication, Clone() without clearing evolve state), so a row that
	// is already owned by another instance must never be shared - the newcomer
	// gets its own row cloned from its in-hand state instead.
	std::function<void(EQ::ItemInstance &, bool)> bind_tree = [&](EQ::ItemInstance &target, const bool parent_equipped) {
		if (!target) {
			return;
		}

		if (target.IsEvolving()) {
			const bool should_be_equipped = parent_equipped;
			if (target.GetEvolveEquipped() != should_be_equipped) {
				target.SetEvolveEquipped(should_be_equipped);
			}

			const bool equipped = target.GetEvolveEquipped();
			bool       bound    = false;

			if (target.GetEvolveUniqueID()) {
				auto row = CharacterEvolvingItemsRepository::FindOne(*m_db, target.GetEvolveUniqueID());
				if (row.id && row.character_id == char_id && row.deleted_at == 0) {
					const EQ::ItemInstance *owner = GetEvolveRowOwner(row.id);
					if (!owner || owner == &target) {
						sync_from_row(target, row, equipped);
						bound = true;
					} else {
						// Duplicate copy that inherited the uid: keep the original
						// row/progress for its live owner and give this copy its
						// own row carrying its copied progress/activation.
						bound = create_row(target, equipped);
					}
				}

				if (!bound) {
					// Stale/deleted/foreign row: do not carry old progress.
					target.SetEvolveUniqueID(0);
					target.SetEvolveCharID(0);
					target.SetEvolveItemID(0);
					target.SetEvolveActivated(false);
					target.SetEvolveCurrentAmount(0);
					target.SetEvolveProgression(0);
					target.SetEvolveFinalItemID(0);
				}
			}

			if (!bound && !target.GetEvolveUniqueID()) {
				// No usable uid: adopt a live row no other loaded instance owns
				// (storage returns, re-puts after unregister), or create a fresh
				// row. Never bind to a row owned by another live copy.
				auto existing = CharacterEvolvingItemsRepository::GetWhere(
					*m_db,
					fmt::format(
						"`character_id` = '{}' AND `item_id` = '{}' AND `deleted_at` IS NULL ORDER BY `id` ASC",
						char_id,
						target.GetID()
					)
				);

				for (const auto &existing_row : existing) {
					if (!GetEvolveRowOwner(existing_row.id)) {
						sync_from_row(target, existing_row, equipped);
						bound = true;
						break;
					}
				}

				if (!bound) {
					bound = create_row(target, equipped);
				}
			}
		}

		auto *contents = const_cast<EQ::ItemInstance &>(target).GetContents();
		if (!contents) {
			return;
		}

		if (target.GetItem() && target.GetItem()->IsClassCommon()) {
			for (uint8 s = EQ::invaug::SOCKET_BEGIN; s <= EQ::invaug::SOCKET_END; ++s) {
				auto it = contents->find(s);
				if (it != contents->end() && it->second) {
					bind_tree(*it->second, parent_equipped);
				}
			}
		}

		if (target.IsClassBag()) {
			for (auto &[bag_slot, child] : *contents) {
				if (child) {
					bind_tree(*child, false);
				}
			}
		}
	};

	bind_tree(const_cast<EQ::ItemInstance &>(inst), slot_is_equipment);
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
