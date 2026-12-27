#ifndef EQEMU_HOUSING_CHARACTER_ABANDON_H
#define EQEMU_HOUSING_CHARACTER_ABANDON_H
#include "admission_guard.h"
#include "../strings.h"
#include <cstdint>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace Housing::CharacterAbandon {
enum class Result { None, Abandoned, Unavailable };

// Destructive per-character cleanup for the approved deletion policy. For each
// active personal estate owned by the character: deactivate its house/crate
// native subtree, detach the plot, retire live placement reservations, and mark
// the estate inactive. Historical rows (custody, receipts, houses, receipts)
// remain as an inert archive. Everything rolls back if the character would still
// fail the normal deletion clearance afterwards, so an unrelated blocker can
// never half-abandon an estate.
inline Result PersonalEstates(Database& db, uint32_t character, bool enabled) noexcept {
	if (!enabled) {
		return Result::None;
	}
	if (!character || db.GetStatus() != DBcore::Connected) {
		return Result::Unavailable;
	}
	try {
		if (!db.TransactionBegin().Success()) {
			return Result::Unavailable;
		}
		bool changed = false;
		try {
			const auto character_id = std::to_string(character);
			auto estates = db.QueryDatabase(
				"SELECT `id` FROM `housing_estates` WHERE `owner_kind`=1 AND `owner_id`=" + character_id +
				" AND `active`=1 ORDER BY `id` FOR UPDATE",
				false
			);
			if (!estates.Success()) {
				throw std::runtime_error("estates");
			}
			for (auto estate_row : estates) {
				if (!estate_row[0]) {
					throw std::runtime_error("estate id");
				}
				const auto estate_id = std::to_string(Strings::ToUnsignedInt(estate_row[0]));
				auto roots = db.QueryDatabase(
					"SELECT `native_id` FROM `housing_native_estates` WHERE `ownership_estate_id`=" + estate_id +
					" AND `active`=1 FOR UPDATE",
					false
				);
				if (!roots.Success()) {
					throw std::runtime_error("roots");
				}
				std::vector<uint32_t> frontier;
				std::set<uint32_t> seen;
				for (auto row : roots) {
					if (!row[0]) {
						continue;
					}
					const auto native_id = Strings::ToUnsignedInt(row[0]);
					frontier.push_back(native_id);
					seen.insert(native_id);
				}
				const auto detached = db.QueryDatabase(
					"UPDATE `housing_native_estates` SET `ownership_estate_id`=NULL WHERE `ownership_estate_id`=" + estate_id +
					" AND `active`=1",
					false
				);
				if (!detached.Success()) {
					throw std::runtime_error("detach");
				}
				std::vector<uint32_t> descendants;
				while (!frontier.empty()) {
					std::string in_list;
					for (auto native_id : frontier) {
						if (!in_list.empty()) {
							in_list += ",";
						}
						in_list += std::to_string(native_id);
					}
					auto children = db.QueryDatabase(
						"SELECT `native_id` FROM `housing_native_estates` WHERE `parent_native_id` IN (" + in_list + ") FOR UPDATE",
						false
					);
					if (!children.Success()) {
						throw std::runtime_error("children");
					}
					frontier.clear();
					for (auto child : children) {
						if (!child[0]) {
							continue;
						}
						const auto native_id = Strings::ToUnsignedInt(child[0]);
						if (seen.insert(native_id).second) {
							frontier.push_back(native_id);
							descendants.push_back(native_id);
						}
					}
					if (descendants.size() > 10000) {
						throw std::runtime_error("descendant bound");
					}
				}
				if (!descendants.empty()) {
					std::string in_list;
					for (auto native_id : descendants) {
						if (!in_list.empty()) {
							in_list += ",";
						}
						in_list += std::to_string(native_id);
					}
					auto deactivated = db.QueryDatabase(
						"UPDATE `housing_native_estates` SET `active`=0 WHERE `native_id` IN (" + in_list + ")",
						false
					);
					if (!deactivated.Success()) {
						throw std::runtime_error("deactivate descendants");
					}
				}
				auto reservations = db.QueryDatabase(
					"UPDATE `housing_live_placement_reservations` SET `state`=2 WHERE `estate_id`=" + estate_id +
					" AND `state` IN (0,1)",
					false
				);
				if (!reservations.Success()) {
					throw std::runtime_error("reservations");
				}
				auto inactive = db.QueryDatabase(
					"UPDATE `housing_estates` SET `active`=0 WHERE `id`=" + estate_id + " AND `active`=1",
					false
				);
				if (!inactive.Success() || inactive.RowsAffected() != 1) {
					throw std::runtime_error("estate inactive");
				}
				changed = true;
			}
			if (changed) {
				auto trophy_state = db.QueryDatabase(
					"UPDATE `housing_trophy_benefit_state` SET `enabled`=0 WHERE `character_id`=" + character_id +
					" AND `enabled`=1",
					false
				);
				if (!trophy_state.Success()) {
					throw std::runtime_error("trophy state");
				}
				if (CheckHousingCharacterMaintenance(db, character, true) != InventoryAdmission::Allowed) {
					throw std::runtime_error("post-abandon clearance");
				}
			}
		} catch (...) {
			db.TransactionRollback();
			return Result::Unavailable;
		}
		if (!db.TransactionCommit().Success()) {
			db.TransactionRollback();
			return Result::Unavailable;
		}
		return changed ? Result::Abandoned : Result::None;
	} catch (...) {
		return Result::Unavailable;
	}
}
}
#endif
