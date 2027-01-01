// Generated 2026-12-31 from utils/sql/20261231_soulmarks_v648.sql (keep in sync).
// v648 account soulmarks (upstream stock 9329 account_soulmarks table) plus the
// one-time import of legacy data_buckets '<account_id>-CheaterFlag' rows as
// native type-2 (warning) records; the manifest check is kept in
// database_update_manifest_custom.cpp.

inline const std::string kSoulmarksV648 =
R"SOULMARKSV648(-- v648 (2026-12-31) -- Account soulmarks: upstream EQEmu 9329 table
-- (ported to the custom manifest because the stock 9329 rung can never run
-- above this tree's 9332 gate), plus a one-time import of the legacy
-- data_buckets '<account_id>-CheaterFlag' flags as native type-2 (warning)
-- records. Buckets are removed only after the copy; the import is guarded
-- and re-runnable.
CREATE TABLE IF NOT EXISTS `account_soulmarks` (
    `id` bigint unsigned NOT NULL AUTO_INCREMENT,
    `account_id` int NOT NULL,
    `character_id` int unsigned NOT NULL,
    `character_name` varchar(64) NOT NULL,
    `gm_account_id` int NOT NULL,
    `gm_character_id` int unsigned NOT NULL,
    `gm_character_name` varchar(64) NOT NULL,
    `type` tinyint unsigned NOT NULL,
    `text` varchar(255) NOT NULL,
    `created_at` datetime NOT NULL,
    `updated_at` datetime DEFAULT NULL,
    `deleted_at` datetime DEFAULT NULL,
    `revision` int unsigned NOT NULL DEFAULT 1,
    PRIMARY KEY (`id`),
    KEY `idx_account_active` (`account_id`, `deleted_at`, `created_at`),
    KEY `idx_character_id` (`character_id`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1
  COLLATE=latin1_swedish_ci;

INSERT INTO `account_soulmarks`
    (`account_id`, `character_id`, `character_name`, `gm_account_id`, `gm_character_id`, `gm_character_name`, `type`, `text`, `created_at`, `revision`)
SELECT
    CAST(SUBSTRING_INDEX(b.`key`, '-', 1) AS UNSIGNED),
    COALESCE((SELECT c.id FROM character_data c
              WHERE c.account_id = CAST(SUBSTRING_INDEX(b.`key`, '-', 1) AS UNSIGNED)
                AND c.deleted_at IS NULL
              ORDER BY c.id ASC LIMIT 1), 0),
    COALESCE((SELECT c.name FROM character_data c
              WHERE c.account_id = CAST(SUBSTRING_INDEX(b.`key`, '-', 1) AS UNSIGNED)
                AND c.deleted_at IS NULL
              ORDER BY c.id ASC LIMIT 1), ''),
    0, 0, 'Legacy CheaterFlag',
    2,
    LEFT(b.`value`, 255),
    NOW(),
    1
FROM data_buckets b
WHERE b.`key` REGEXP '^[0-9]+-CheaterFlag$'
  AND NOT EXISTS (
      SELECT 1 FROM account_soulmarks sm
      WHERE sm.account_id = CAST(SUBSTRING_INDEX(b.`key`, '-', 1) AS UNSIGNED)
        AND sm.gm_character_name = 'Legacy CheaterFlag'
        AND sm.deleted_at IS NULL
        AND sm.text = LEFT(b.`value`, 255)
  );

DELETE b FROM data_buckets b
WHERE b.`key` REGEXP '^[0-9]+-CheaterFlag$';
)SOULMARKSV648";
