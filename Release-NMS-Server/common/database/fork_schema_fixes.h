#pragma once

#include <string>
#include <vector>

// Table changes that upstream's database release lacks although its version
// numbers say they were made, so no migration will ever make them up (F154,
// Russianranger/Triptych-Triumvirate FORK_FIXES.md; see
// docs/fork-remaining-fixes-2026-12.md). DatabaseUpdate::ApplyForkSchemaFixes
// runs these on every update check. Each repair is one statement, which the
// database applies completely or not at all.
struct ForkSchemaFix {
	std::string table;   // shown in the log
	std::string pending; // returns a row while the table needs the repair
	std::string blocked; // returns a row when the repair could lose data, empty when it cannot
	std::string repair;
};

static const std::vector<ForkSchemaFix> kForkSchemaFixes = {
	// What players sell to a merchant. Without the table every sale logs an error,
	// and the merchant forgets the item when the zone shuts down.
	ForkSchemaFix{
		.table = "merchantlist_temp",
		.pending = R"SQL(
SELECT 1 FROM DUAL
 WHERE NOT EXISTS (SELECT 1 FROM information_schema.tables
                    WHERE table_schema = DATABASE() AND table_name = 'merchantlist_temp')
)SQL",
		.blocked = "",
		.repair = R"SQL(
CREATE TABLE `merchantlist_temp` (
  `npcid` int(10) unsigned NOT NULL DEFAULT 0,
  `slot` int(11) unsigned NOT NULL DEFAULT 0,
  `zone_id` int(11) NOT NULL DEFAULT 0,
  `instance_id` int(11) NOT NULL DEFAULT 0,
  `itemid` int(10) unsigned NOT NULL DEFAULT 0,
  `charges` int(10) unsigned NOT NULL DEFAULT 1,
  PRIMARY KEY (`npcid`, `slot`, `zone_id`, `instance_id`),
  KEY `npcid_2` (`npcid`, `itemid`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1 COLLATE=latin1_swedish_ci
)SQL",
	},
	// Upstream migration 9282. The server reads the new column names, so with
	// Spells:EnableSpellBuckets on no spell bucket ever applied. The release table is
	// empty. A table with rows in the old layout stays as it is, for its owner to convert.
	ForkSchemaFix{
		.table = "spell_buckets",
		.pending = R"SQL(
SELECT 1 FROM information_schema.columns
 WHERE table_schema = DATABASE() AND table_name = 'spell_buckets'
   AND column_name IN ('spellid', 'key', 'value')
HAVING COUNT(*) = 3
)SQL",
		.blocked = "SELECT 1 FROM `spell_buckets` LIMIT 1",
		.repair = R"SQL(
ALTER TABLE `spell_buckets`
  CHANGE COLUMN `spellid` `spell_id` int UNSIGNED NOT NULL FIRST,
  CHANGE COLUMN `key` `bucket_name` varchar(100) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT '' AFTER `spell_id`,
  CHANGE COLUMN `value` `bucket_value` varchar(100) CHARACTER SET latin1 COLLATE latin1_swedish_ci NOT NULL DEFAULT '' AFTER `bucket_name`,
  ADD COLUMN `bucket_comparison` tinyint UNSIGNED NOT NULL DEFAULT 0 AFTER `bucket_value`,
  DROP PRIMARY KEY,
  ADD PRIMARY KEY (`spell_id`) USING BTREE
)SQL",
	},
	// Upstream migration 9287. The column only gets wider, so no value changes.
	ForkSchemaFix{
		.table = "npc_types",
		.pending = R"SQL(
SELECT 1 FROM information_schema.columns
 WHERE table_schema = DATABASE() AND table_name = 'npc_types' AND column_name = 'walkspeed'
   AND data_type IN ('tinyint', 'smallint', 'mediumint', 'int')
)SQL",
		.blocked = "",
		.repair = "ALTER TABLE `npc_types` MODIFY COLUMN `walkspeed` float NOT NULL DEFAULT 0",
	},
};
