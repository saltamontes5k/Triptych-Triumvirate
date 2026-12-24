// Generated 2026-12-24 from utils/sql/20261224_housing_inventory_sessions_v604.sql (keep in sync).
inline const std::string kHousingInventorySessionsV604 = R"HINV604(-- v604 (2026-12-24) -- H1 inventory-session cutover.
-- The v500 session tables existed live but were absent from the manifest.
-- (Re)create them idempotently for fresh installs and clear the old v500
-- lease rows at this maintenance boot: all zone processes are stopped before
-- world runs migrations, so any active/released=0 row is stale. Upstream
-- ZoneReservation starts a fresh epoch; the old history rows remain as audit.
CREATE TABLE IF NOT EXISTS `housing_inventory_sessions` (
  `character_id` INT UNSIGNED NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `epoch` BIGINT UNSIGNED NOT NULL,
  `token` BINARY(32) NOT NULL,
  `process_key` VARBINARY(96) NOT NULL,
  `client_key` VARBINARY(96) NOT NULL,
  `zone_id` INT UNSIGNED NOT NULL,
  `instance_id` SMALLINT UNSIGNED NOT NULL,
  `active` TINYINT UNSIGNED NOT NULL,
  PRIMARY KEY (`character_id`),
  CONSTRAINT `housing_inventory_session_state` CHECK (`epoch`>0 AND `active`<=1 AND `zone_id`>0)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `housing_inventory_session_history` (
  `character_id` INT UNSIGNED NOT NULL,
  `epoch` BIGINT UNSIGNED NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `token` BINARY(32) NOT NULL,
  `process_key` VARBINARY(96) NOT NULL,
  `client_key` VARBINARY(96) NOT NULL,
  `zone_id` INT UNSIGNED NOT NULL,
  `instance_id` SMALLINT UNSIGNED NOT NULL,
  `released` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`character_id`,`epoch`),
  UNIQUE KEY `housing_inventory_claim_identity` (`character_id`,`process_key`,`client_key`),
  CONSTRAINT `housing_inventory_history_state` CHECK (`epoch`>0 AND `released`<=1 AND `zone_id`>0)
) ENGINE=InnoDB;

UPDATE `housing_inventory_sessions` SET `active`=0 WHERE `active`=1;
UPDATE `housing_inventory_session_history` SET `released`=1 WHERE `released`=0;
)HINV604";
