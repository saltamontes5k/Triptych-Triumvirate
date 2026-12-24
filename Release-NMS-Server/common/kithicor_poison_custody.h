#pragma once
// H1 bridge adapter: the full upstream original_trade_custody engine is not part
// of the inventory-session slice. If a Kithicor poison journal is installed, the
// session gate must still treat pending rows as busy and must never silently drop
// them at complete-delete. A later shared-core port replaces this file.
#include "database.h"
#include <cstdint>
#include <stdexcept>
#include <string>

namespace KithicorPoisonCustody {
inline bool Pending(Database& db, uint32_t character) {
	auto schema = db.QueryDatabase(
		"SELECT COUNT(*),COALESCE(SUM(engine='InnoDB'),0) FROM information_schema.tables "
		"WHERE table_schema=DATABASE() AND table_name='kithicor_poison_custody'");
	if (!schema.Success() || schema.RowCount() != 1)
		throw std::runtime_error("Kithicor custody schema unavailable");
	const auto yes = schema.begin()[0] && std::string(schema.begin()[0]) == "1";
	if (!yes) return false;
	const auto innodb = schema.begin()[1] && std::string(schema.begin()[1]) == "1";
	if (!innodb) throw std::runtime_error("Kithicor custody engine differs");
	auto rows = db.QueryDatabase(
		"SELECT request_key FROM kithicor_poison_custody WHERE character_id=" + std::to_string(character) +
		" AND settled=0 FOR UPDATE");
	if (!rows.Success()) throw std::runtime_error("Kithicor custody pending check unavailable");
	return rows.RowCount() != 0;
}

template <class Lease>
inline void ReconcilePhysicalUnderTransaction(Database& db, const Lease& lease) {
	if (Pending(db, lease.actor.character_id))
		throw std::runtime_error("Kithicor poison custody is pending and has no H1 settlement path");
}
}
