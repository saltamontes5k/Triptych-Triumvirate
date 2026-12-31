// Generated 2026-12-31 from utils/sql/20261231_kithicor_runtime_v644.sql (keep in sync).
// v644 Kithicor/DoDH runtime journals + native Kithicor task reconciliation; the manifest check is kept in database_update_manifest_custom.cpp.
inline const std::string kKithicorRuntimeV644 = R"KITHICORV644(-- v644 (2026-12-31) -- Kithicor/DoDH runtime journals and native Kithicor task
-- reconciliation (v558 reversal).
--
-- Purpose: close the FORK_FIXES Kithicor/DoDH schema gap. Creates the eleven
-- runtime journal / scene-binding tables the ported b827 C++ and DoDH Lua
-- modules query, inserts the 11 Kithicor sod_scene_actor_bindings rows, and
-- repoints native Kithicor progression to the canonical 920191-920196 tasks
-- now that the native quest scripts are canonical (Decision 2).
--
-- Source: pinned upstream b827c9ac3d (2026-11-21):
--   utils/sql/optional/2026_11_15_kithicor_poison_custody.sql
--   utils/sql/optional/2026_11_15_kithicor_progression_journals.sql
--   utils/sql/sod/oceangreen/001_oceangreen_required.sql
--   utils/sql/sod/kithicor/001_kithicor_required.sql
-- kithicor_poison_custody adds the three generalized columns (recipe_kind,
-- recipe_context, abort_only) and the recipe_outbox index required by
-- common/shared_core/original_trade_custody.h Installed()/Generalized()/
-- TransformSchemaReady(). The scene tables keep the upstream names: the ward
-- table is sod_task_ward_uses (not sod_task_scene_ward_uses).
-- sod_task_reward_quotes and sod_task_popularity_events use the exact
-- Oceangreen 001 DDL (lines 1005-1022); common/sod_reward_quote.h covers
-- Kithicor 920191-920196 (Range) and zone/task_manager.cpp calls
-- SodRewardQuote::RecordCompletion for bound tasks.
-- dodh_hard_notebook_chests is the DoDH hard notebook chest journal queried by
-- zone/dodh_hard_notebook_chest.inc and zone/kithicor_poison_trade.inc; its
-- shape is inferred from those usages (shared_task_id+instance_id primary key,
-- nullable opened_by/looted_by/loot_guid).
-- Deliberately NOT created (Field-of-Scale-only stubbed runtime per Lead):
-- sod_original_delivery_decisions, sod_weighted_delivery_actions,
-- sod_original_message_selectors, sod_task_recipient_reward_inputs.
--
-- Content reconciliation (guarded, idempotent):
--   * tasks 920191-920196 re-enabled (disabled by v545/v558) while
--     303010-303012 stay enabled for legacy history.
--   * achievement_criteria ids 6327/7002552/7002553 repointed from the
--     custom 303010-303012 ids back to native 920191-920193. No other
--     criteria target either family (checked live 2026-12-31).
--   * tasksets selector rows (3,303010)/(4,303011)/(5,303012) removed and
--     (3,920191)/(4,920192)/(5,920193) inserted. (3,0)-(7,0),
--     (6,920194), (7,920196) are kept; 920195 is offered via direct selector.
-- Tasks / reward_sets / rewards / reward_sources / dynamic_zone_templates /
-- spawns from v528 already matched the b827 pack (68 activities, 23 rewards,
-- 3 DZ templates, 78 spawn rows each in spawngroup/spawnentry/spawn2) and are
-- not duplicated.
--
-- DDL is CREATE TABLE IF NOT EXISTS (InnoDB) and row writes are guarded, so a
-- repeated apply converges. The manifest check is read-only and uses only
-- information_schema plus pre-existing content tables, so it is safe before
-- the new tables exist. Requires the v528 Kithicor content rows, which run
-- earlier in the same manifest pass on a fresh upgrade.
--
-- Twin: utils/sql/20261231_kithicor_runtime_v644.sql (keep in sync).
-- Compiled copy: common/database/kithicor_runtime_v644.inc.
-- Rollback: utils/sql/20261231_kithicor_runtime_v644_rollback.sql.
-- 1. Kithicor/SoD/DoDH runtime journals (idempotent, InnoDB).
CREATE TABLE IF NOT EXISTS `kithicor_poison_custody` (
  `request_key` CHAR(32) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `character_id` INT UNSIGNED NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `inventory_epoch` BIGINT UNSIGNED NOT NULL,
  `inventory_token` BINARY(32) NOT NULL,
  `process_key` VARBINARY(96) NOT NULL,
  `client_key` VARBINARY(96) NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `shared_task_id` BIGINT UNSIGNED NOT NULL,
  `phase` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `chest` TINYINT UNSIGNED NOT NULL,
  `npc_type_id` INT UNSIGNED NOT NULL,
  `npc_entity_id` INT UNSIGNED NOT NULL,
  `npc_spawn_id` INT UNSIGNED NOT NULL,
  `source_slot` INT UNSIGNED NOT NULL,
  `source_guid` BIGINT UNSIGNED NOT NULL,
  `source_charges` SMALLINT UNSIGNED NOT NULL,
  `preimage` MEDIUMBLOB NOT NULL,
  `return_plan` MEDIUMBLOB NOT NULL COMMENT 'immutable no-debit full-vial/all-items/coin abort return plan',
  `postimage` MEDIUMBLOB NULL,
  `physical` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 intent with action reservation,1 debit/returns committed,2 no-debit full returns committed,3 abort-only intent without action authority',
  `settled` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 custody pending,1 memory publication OR exact dead-session physical reconciliation; never gameplay ACK',
  `created_at` INT UNSIGNED NOT NULL,
  `settled_at` INT UNSIGNED NULL,
  `recipe_kind` TINYINT UNSIGNED NOT NULL,
  `recipe_context` MEDIUMBLOB NULL,
  `abort_only` TINYINT UNSIGNED NOT NULL,
  PRIMARY KEY (`request_key`),
  KEY `actor_pending` (`character_id`,`settled`),
  KEY `old_session` (`character_id`,`inventory_epoch`),
  KEY `native_action` (`shared_task_id`,`phase`,`chest`),
  KEY `recipe_outbox` (`recipe_kind`,`physical`,`settled`,`request_key`)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `kithicor_mission_phases` (
  `shared_task_id` BIGINT UNSIGNED NOT NULL,
  `phase` TINYINT UNSIGNED NOT NULL,
  `task_id` INT UNSIGNED NOT NULL,
  `model_version` INT UNSIGNED NOT NULL,
  `ready` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `dynamic_zone_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `instance_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `scene_state` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 idle,1 active,2 success,3 failed',
  `started_at` INT UNSIGNED NOT NULL DEFAULT 0,
  `seed` CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `updated_at` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`shared_task_id`,`phase`)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `kithicor_mission_actions` (
  `shared_task_id` BIGINT UNSIGNED NOT NULL,
  `phase` TINYINT UNSIGNED NOT NULL,
  `action_id` SMALLINT UNSIGNED NOT NULL,
  `character_id` INT UNSIGNED NOT NULL,
  `item_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `status` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `updated_at` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`shared_task_id`,`phase`,`action_id`)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `kithicor_personal_burns` (
  `character_id` INT UNSIGNED NOT NULL,
  `occurrence_id` BIGINT UNSIGNED NOT NULL,
  `task_id` INT UNSIGNED NOT NULL,
  `spawn_id` INT UNSIGNED NOT NULL,
  `activity_id` TINYINT UNSIGNED NOT NULL,
  `cast_at` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`character_id`,`occurrence_id`,`spawn_id`)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `sod_scene_actor_bindings` (
  `task_id` INT UNSIGNED NOT NULL,
  `role` VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `npc_type_id` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`task_id`,`role`)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `sod_task_scene_runs` (
  `shared_task_id` BIGINT UNSIGNED NOT NULL PRIMARY KEY,
  `task_id` INT UNSIGNED NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `model_version` INT UNSIGNED NOT NULL,
  `state` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `started_at` INT UNSIGNED NOT NULL DEFAULT 0,
  `seed` CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `updated_at` INT UNSIGNED NOT NULL
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `sod_task_scene_actions` (
  `shared_task_id` BIGINT UNSIGNED NOT NULL,
  `action_id` TINYINT UNSIGNED NOT NULL,
  `character_id` INT UNSIGNED NOT NULL,
  `item_id` INT UNSIGNED NOT NULL,
  `status` TINYINT UNSIGNED NOT NULL,
  `updated_at` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`shared_task_id`,`action_id`)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `sod_task_ward_uses` (
  `shared_task_id` BIGINT UNSIGNED NOT NULL,
  `character_id` INT UNSIGNED NOT NULL,
  `used_at` BIGINT UNSIGNED NOT NULL COMMENT 'native server milliseconds',
  PRIMARY KEY (`shared_task_id`,`character_id`)
) ENGINE=InnoDB;

-- SoD reward quote / popularity journals (exact Oceangreen 001 DDL, lines
-- 1005-1022). Used by common/sod_reward_quote.h for Kithicor 920191-920196.
CREATE TABLE IF NOT EXISTS `sod_task_reward_quotes` (
  `task_id` INT UNSIGNED NOT NULL,
  `occurrence_kind` TINYINT UNSIGNED NOT NULL COMMENT '0=native personal occurrence; 1=canonical shared run',
  `occurrence_id` BIGINT UNSIGNED NOT NULL,
  `accepted_at` INT UNSIGNED NOT NULL,
  `model_version` INT UNSIGNED NOT NULL,
  `popularity_count` BIGINT UNSIGNED NOT NULL,
  `amount` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`task_id`,`occurrence_kind`,`occurrence_id`)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `sod_task_popularity_events` (
  `task_id` INT UNSIGNED NOT NULL,
  `occurrence_kind` TINYINT UNSIGNED NOT NULL,
  `occurrence_id` BIGINT UNSIGNED NOT NULL,
  `completed_at` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`task_id`,`occurrence_kind`,`occurrence_id`),
  KEY `task_window` (`task_id`,`completed_at`)
) ENGINE=InnoDB;

-- DoDH hard notebook chest journal (zone/dodh_hard_notebook_chest.inc).
-- opened_by/loot_guid default NULL: the code treats NULL as unopened/unlooted.
CREATE TABLE IF NOT EXISTS `dodh_hard_notebook_chests` (
  `shared_task_id` BIGINT UNSIGNED NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `item_id` INT UNSIGNED NOT NULL,
  `opened_by` INT UNSIGNED NULL DEFAULT NULL,
  `looted_by` INT UNSIGNED NULL DEFAULT NULL,
  `loot_guid` BIGINT UNSIGNED NULL DEFAULT NULL,
  PRIMARY KEY (`shared_task_id`,`instance_id`)
) ENGINE=InnoDB;
-- 2. Eleven Kithicor scene actor bindings (b827 001_kithicor_required.sql
--    lines 1236-1246). Written before the content reconciliation so a partial
--    apply still reads as pending and re-runs idempotently.
INSERT INTO `sod_scene_actor_bindings` (`task_id`,`role`,`npc_type_id`) VALUES
  (920192,'colonel_0',456900),
  (920192,'colonel_1',456900),
  (920192,'refugee_0',456901),
  (920192,'refugee_1',456901),
  (920193,'Selkith',456904),
  (920193,'victual_1',456910),
  (920193,'victual_2',456911),
  (920193,'victual_3',456912),
  (920193,'victual_4',456913),
  (920193,'victual_5',456914),
  (920193,'victual_6',456915)
ON DUPLICATE KEY UPDATE `npc_type_id` = VALUES(`npc_type_id`);
-- 3. Native Kithicor canonical content reconciliation (v558 reversal),
--    guarded so local edits survive and repeated applies are no-ops.
-- Re-enable the six native Kithicor tasks. 303010-303012 stay enabled.
UPDATE `tasks` SET `enabled` = 1 WHERE `id` IN (920191,920192,920193,920194,920195,920196) AND `enabled` = 0;

-- Repoint the three Kithicor achievement criteria from custom to native ids.
UPDATE `achievement_criteria` SET `target_id` = 920191 WHERE `id` = 6327 AND `target_id` = 303010;
UPDATE `achievement_criteria` SET `target_id` = 920192 WHERE `id` = 7002552 AND `target_id` = 303011;
UPDATE `achievement_criteria` SET `target_id` = 920193 WHERE `id` = 7002553 AND `target_id` = 303012;

-- Kithicor selector sets 3/4/5 move from the custom ids to the native ids.
-- (3,0)-(7,0), (6,920194) and (7,920196) are kept untouched. 920195 stays
-- direct-selector only and is not added to a taskset.
DELETE FROM `tasksets` WHERE (`id` = 3 AND `taskid` = 303010) OR (`id` = 4 AND `taskid` = 303011) OR (`id` = 5 AND `taskid` = 303012);
INSERT IGNORE INTO `tasksets` (`id`, `taskid`) VALUES (3,920191),(4,920192),(5,920193);
)KITHICORV644";
