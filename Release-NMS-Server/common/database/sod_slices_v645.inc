// Generated 2026-12-31 from utils/sql/20261231_sod_slices_v645.sql (keep in sync).
// Split into two raw literals because MSVC C2026 caps a single string literal at 16,380 bytes; concatenation equals the twin body.
// v645 SoD slice runtime tables + Oceangreen/Field of Scale/Rathe static content reconciliation; the manifest check is kept in database_update_manifest_custom.cpp.

inline const std::string kSodSlicesV645 =
R"SODSLICESV645A(-- v645 (2026-12-31) -- Seeds of Destruction slice runtime tables and native
-- Oceangreen / Field of Scale / Rathe static content reconciliation.
--
-- Purpose: close the SoD slice schema and activation gap left after v528-v532
-- imported the static content and v644 added the Kithicor/DoDH runtime. Creates
-- the five remaining runtime tables used by the ported b827 FoS/Oceangreen C++
-- (zone/sod_food_delivery.cpp, zone/sod_message_admission.cpp,
-- zone/sod_original_transform.cpp, world/sod_original_transform_world.inc and
-- zone/task_client_state.cpp), inserts the two missing Oceangreen actor
-- bindings, enables the 21 native slice tasks that were still disabled, turns
-- on the three slice rules, and repoints the 14 in-scope legacy achievement
-- criteria to their native task ids.
--
-- Source: pinned upstream b827c9ac3d (2026-11-21) and nightstalker6669/
-- EQEmu-Database migrations (downloaded 2026-12-31):
--   migrations/field-of-scale/001_fos_food_custody_required.sql
--   migrations/field-of-scale/002_fos_original_transform_required.sql
--   migrations/field-of-scale/003_fos_message_selector_required.sql
--   migrations/sod/oceangreen/001_oceangreen_required.sql
--   migrations/field-of-scale/{004,005}_*.sql
--   migrations/rathe/APPLY.sql
--
-- kithicor_poison_custody already carries the 27-column generalized shape and
-- the recipe_outbox index from v644 (verified against live information_schema),
-- so the ALTERs from field-of-scale 001/002 are not repeated. No FoS/Rathe
-- content rows are missing from live: v528-v532 imported all 662 FoS, 179 Rathe
-- and 23-table Oceangreen row sets (float precision and the local live NPC/zone
-- tuning aside); they are not duplicated here.
--
-- sod_original_delivery_decisions is created directly in the FINAL 003 shape:
-- the 002 foundation/route/final CHECKs are replaced by the named
-- fos_delivery_foundation_v3 / fos_delivery_route_v3 / fos_delivery_final_v3
-- constraints (which accept 920200-920203 message admissions) plus the other
-- four 002 CHECKs named exactly as 003 leaves them behind (CONSTRAINT_1
-- request_key hex, CONSTRAINT_2 context_sha256 hex, CONSTRAINT_5 accepted-unit
-- bound, CONSTRAINT_6 counter-null tuple). This matches the metadata of the
-- table 002_CAPTURE_CHECK_BINDING + 003 leave behind; no 002->003 drop/recreate
-- is needed.
--
-- Content reconciliation (guarded, idempotent; # = row counts before -> after
-- on live peq 2026-12-31):
--   * sod_scene_actor_bindings: +2 Oceangreen rows (920180 Chief 467914,
--     920183 Kegrak 467912); the 11 Kithicor rows from v644 stay.
--   * tasks: 21 disabled native tasks enabled (Oceangreen 920175,920176,920177,
--     920181,920182,920190; Field of Scale 920198,920199,920204-920210;
--     Rathe 920216-920221). The 15 already-enabled slice tasks and all legacy
--     303xxx tasks/rules stay enabled. 920184-920189 do not exist upstream or
--     live (Oceangreen defines 10 tasks: 920175-920183 + 920190).
--   * rule_values: EnableOceangreenSlice / EnableFieldOfScaleSlice /
--     EnableRatheSlice false -> true (update + insert-if-missing; existing
--     notes are preserved).
--   * achievement_criteria: 14 legacy rows repointed by title -- Oceangreen
--     6341/6342/6346 (303000-303002 -> 920175-920177), 7002555/7002556
--     (303003-303004 -> 920178-920179), 6357/6358/6359 (303106/303109/303107
--     -> 920181/920190/920182); Rathe 6399-6404 (303031-303035/303030 ->
--     920217-920221/920216). DoDH 6318/6319/6326, Void and other legacy rows
--     stay untouched; the upstream packs define no achievement_criteria rows,
--     so no native criteria are added (native count 3 -> 17).
--   * tasksets 11-17/18-21 already match the upstream pack exactly (30 rows,
--     including personal markers (11,0),(13,0),(14,0) and Rathe (18,0),(19,0),
--     (20,0)); INSERT IGNORE below only re-asserts those rows for reruns.
--     Live taskset 11 also carries two pre-existing orphan rows (11,275),
--     (11,276) whose tasks are absent; they are left untouched (harmless:
--     null-safe SupportsTaskRewardMethod filters them).
--
-- DDL is CREATE TABLE IF NOT EXISTS (InnoDB) and row writes are guarded, so a
-- repeated apply converges. The manifest check is read-only and uses only
-- information_schema plus pre-existing content tables, so it is safe before
-- the new tables exist. Every binding insert runs before the content updates.
--
-- Twin: utils/sql/20261231_sod_slices_v645.sql (keep in sync).
-- Compiled copy: common/database/sod_slices_v645.inc.
-- Rollback: utils/sql/20261231_sod_slices_v645_rollback.sql.
-- 1. SoD slice runtime tables (idempotent, InnoDB, upstream CHECK shapes).
CREATE TABLE IF NOT EXISTS `sod_weighted_delivery_state` (
  `character_id` INT UNSIGNED NOT NULL,
  `task_id` INT UNSIGNED NOT NULL,
  `occurrence_id` BIGINT UNSIGNED NOT NULL,
  `activity_id` INT UNSIGNED NOT NULL,
  `recipe_model` INT UNSIGNED NOT NULL,
  `revision` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `carry_pounds` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `carry_expires_at` INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`character_id`,`task_id`,`occurrence_id`,`activity_id`),
  CHECK (`task_id`=920198 AND `activity_id`=1 AND `recipe_model`>0),
  CHECK (`carry_pounds`<10),
  CHECK ((`carry_pounds`=0 AND `carry_expires_at`=0) OR (`carry_pounds`>0 AND `carry_expires_at`>0))
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `sod_weighted_delivery_actions` (
  `request_key` CHAR(32) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `character_id` INT UNSIGNED NOT NULL,
  `task_id` INT UNSIGNED NOT NULL,
  `occurrence_id` BIGINT UNSIGNED NOT NULL,
  `activity_id` INT UNSIGNED NOT NULL,
  `accepted_time` INT UNSIGNED NOT NULL,
  `recipe_model` INT UNSIGNED NOT NULL,
  `context_blob` MEDIUMBLOB NOT NULL,
  `status` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `updated_at` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`request_key`),
  KEY `occurrence_status` (`character_id`,`task_id`,`occurrence_id`,`activity_id`,`status`),
  CHECK (`task_id`=920198 AND `activity_id`=1 AND `accepted_time`>0 AND `recipe_model`>0),
  CHECK (`status`<=3)
) ENGINE=InnoDB;

-- Final 003 shape: 002's unnamed foundation/route/final checks are replaced by
-- the named v3 constraints; the remaining four 002 checks are kept.
CREATE TABLE IF NOT EXISTS `sod_original_delivery_decisions` (
  `request_key` CHAR(32) CHARACTER SET ascii COLLATE ascii_bin NOT NULL PRIMARY KEY,
  `recipe_kind` TINYINT UNSIGNED NOT NULL,
  `model_version` INT UNSIGNED NOT NULL,
  `character_id` INT UNSIGNED NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `occurrence_kind` TINYINT UNSIGNED NOT NULL,
  `occurrence_id` BIGINT UNSIGNED NOT NULL,
  `activity_id` INT UNSIGNED NOT NULL,
  `task_id` INT UNSIGNED NOT NULL,
  `accepted_time` INT UNSIGNED NOT NULL,
  `context_sha256` CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `decision_kind` TINYINT UNSIGNED NOT NULL,
  `reject_reason` SMALLINT UNSIGNED NOT NULL,
  `tail_before_count` INT UNSIGNED NULL,
  `tail_target_count` INT UNSIGNED NULL,
  `primary_before_count` INT UNSIGNED NULL,
  `primary_target_count` INT UNSIGNED NULL,
  `root0_accepted_units` INT UNSIGNED NOT NULL,
  `root1_accepted_units` INT UNSIGNED NOT NULL,
  `root2_accepted_units` INT UNSIGNED NOT NULL,
  `root3_accepted_units` INT UNSIGNED NOT NULL,
  `created_at` BIGINT UNSIGNED NOT NULL,
  CONSTRAINT `CONSTRAINT_1` CHECK (OCTET_LENGTH(`request_key`)=32 AND BINARY `request_key` REGEXP '^[0-9a-f]{32}$'),
  CONSTRAINT `CONSTRAINT_2` CHECK (OCTET_LENGTH(`context_sha256`)=64 AND BINARY `context_sha256` REGEXP '^[0-9a-f]{64}$'),
  CONSTRAINT `CONSTRAINT_5` CHECK (`root0_accepted_units`<=4 AND `root1_accepted_units`<=4
         AND `root2_accepted_units`<=4 AND `root3_accepted_units`<=4),
  CONSTRAINT `CONSTRAINT_6` CHECK ((`tail_before_count` IS NULL AND `tail_target_count` IS NULL
          AND `primary_before_count` IS NULL AND `primary_target_count` IS NULL)
      OR (`tail_before_count` IS NOT NULL AND `tail_target_count` IS NOT NULL
          AND `primary_before_count` IS NOT NULL AND `primary_target_count` IS NOT NULL
          AND `tail_before_count`<=`tail_target_count` AND `tail_target_count`<=4
          AND `primary_before_count`<=`primary_target_count` AND `primary_target_count`<=1)),
  CONSTRAINT `fos_delivery_foundation_v3` CHECK ((`recipe_kind`=3 AND `model_version`>0 AND `character_id`>0 AND `account_id`>0
         AND `occurrence_id`>0 AND `accepted_time`>0) OR ((`occurrence_kind`=1 AND `task_id` BETWEEN 920200 AND 920203 AND `activity_id`=0) AND `recipe_kind`=3 AND `model_version`>0 AND `character_id`>0 AND `account_id`>0)),
)SODSLICESV645A"
R"SODSLICESV645B(  CONSTRAINT `fos_delivery_route_v3` CHECK (((`occurrence_kind`=1 AND `task_id`=920197 AND `activity_id` IN (0,1))
      OR (`occurrence_kind`=0 AND `task_id`=920207 AND `activity_id` IN (1,7,9))) OR (`occurrence_kind`=1 AND `task_id` BETWEEN 920200 AND 920203 AND `activity_id`=0)),
  CONSTRAINT `fos_delivery_final_v3` CHECK ((((`occurrence_kind`=1 AND `task_id`=920197 AND `activity_id` IN (0,1))
      OR (`occurrence_kind`=0 AND `task_id`=920207 AND `activity_id` IN (1,7,9))) AND (
    (`decision_kind`=1 AND `reject_reason`=0 AND (`root0_accepted_units` + `root1_accepted_units` + `root2_accepted_units` + `root3_accepted_units`)>0
     AND `tail_before_count` IS NOT NULL AND `tail_target_count` IS NOT NULL
     AND `primary_before_count` IS NOT NULL AND `primary_target_count` IS NOT NULL
     AND ((`occurrence_kind`=1
           AND `tail_target_count`+`primary_target_count` = `tail_before_count`+`primary_before_count`+(`root0_accepted_units` + `root1_accepted_units` + `root2_accepted_units` + `root3_accepted_units`))
       OR (`occurrence_kind`=0 AND (`root0_accepted_units` + `root1_accepted_units` + `root2_accepted_units` + `root3_accepted_units`)=1
           AND `tail_before_count`=0 AND `tail_target_count`=0
           AND `primary_before_count`=0 AND `primary_target_count`=1)))
    OR
    (`decision_kind`=2 AND `occurrence_kind`=1 AND `reject_reason` BETWEEN 1 AND 4 AND (`root0_accepted_units` + `root1_accepted_units` + `root2_accepted_units` + `root3_accepted_units`)=0
     AND ((`tail_before_count` IS NULL AND `tail_target_count` IS NULL
           AND `primary_before_count` IS NULL AND `primary_target_count` IS NULL)
       OR (`tail_before_count` IS NOT NULL AND `tail_target_count` IS NOT NULL
           AND `primary_before_count` IS NOT NULL AND `primary_target_count` IS NOT NULL
           AND `tail_target_count`=`tail_before_count` AND `primary_target_count`=`primary_before_count`)))
  )) OR ((`occurrence_kind`=1 AND `task_id` BETWEEN 920200 AND 920203 AND `activity_id`=0)
    AND `root0_accepted_units`<=1 AND `root1_accepted_units`<=1
    AND `root2_accepted_units`<=1 AND `root3_accepted_units`<=1
    AND `tail_before_count` IS NULL AND `tail_target_count` IS NULL
    AND `primary_before_count` IS NULL AND `primary_target_count` IS NULL
    AND ((`decision_kind`=1 AND `reject_reason`=0 AND (`root0_accepted_units`+`root1_accepted_units`+`root2_accepted_units`+`root3_accepted_units`)=1 AND `occurrence_id`>0 AND `accepted_time`>0)
      OR (`decision_kind`=2 AND `reject_reason` BETWEEN 1 AND 4 AND (`root0_accepted_units`+`root1_accepted_units`+`root2_accepted_units`+`root3_accepted_units`)=0 AND `occurrence_id`=0 AND `accepted_time`=0))))
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS `sod_original_message_selectors` (
  `request_key` CHAR(32) CHARACTER SET ascii COLLATE ascii_bin NOT NULL PRIMARY KEY,
  `character_id` INT UNSIGNED NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `task_id` INT UNSIGNED NOT NULL,
  `npc_type_id` INT UNSIGNED NOT NULL,
  `npc_entity_id` INT UNSIGNED NOT NULL,
  `npc_spawn_id` INT UNSIGNED NOT NULL,
  `selector_generation` BIGINT UNSIGNED NOT NULL,
  `state` TINYINT UNSIGNED NOT NULL,
  `native_nonce` BIGINT UNSIGNED NULL DEFAULT NULL,
  `native_roster_proof` VARBINARY(120) NULL DEFAULT NULL,
  `context_sha256` CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `created_at` INT UNSIGNED NOT NULL,
  `updated_at` INT UNSIGNED NOT NULL,
  UNIQUE KEY `native_nonce` (`character_id`,`native_nonce`),
  KEY `submitted_outbox` (`state`,`request_key`),
  CHECK (OCTET_LENGTH(`request_key`)=32 AND BINARY `request_key` REGEXP '^[0-9a-f]{32}$'),
  CHECK (OCTET_LENGTH(`context_sha256`)=64 AND BINARY `context_sha256` REGEXP '^[0-9a-f]{64}$'),
  CHECK (`task_id` BETWEEN 920200 AND 920203 AND `selector_generation`=1),
  CHECK ((`state` IN (0,2) AND `native_nonce` IS NULL AND `native_roster_proof` IS NULL)
      OR (`state`=1 AND `native_nonce` IS NOT NULL AND `native_nonce`>0
          AND `native_roster_proof` IS NOT NULL AND OCTET_LENGTH(`native_roster_proof`)=120))
) ENGINE=InnoDB;

-- Oceangreen 001: frozen native level-based EXP input per provider occurrence.
CREATE TABLE IF NOT EXISTS `sod_task_recipient_reward_inputs` (
  `character_id` INT UNSIGNED NOT NULL,
  `task_id` INT UNSIGNED NOT NULL,
  `occurrence_id` BIGINT UNSIGNED NOT NULL,
  `experience_amount` BIGINT UNSIGNED NOT NULL,
  PRIMARY KEY (`character_id`,`task_id`,`occurrence_id`)
) ENGINE=InnoDB;
-- 2. Two missing Oceangreen scene actor bindings (001_oceangreen_required).
--    Written before the content reconciliation so a partial apply still reads
--    as pending and re-runs idempotently.
INSERT INTO `sod_scene_actor_bindings` (`task_id`,`role`,`npc_type_id`) VALUES
  (920180,'Chief',467914),
  (920183,'Kegrak',467912)
ON DUPLICATE KEY UPDATE `npc_type_id` = VALUES(`npc_type_id`);
-- 3. Enable the 21 disabled native slice tasks. Guarded on enabled=0 and an
--    explicit id list so the 15 already-enabled slice tasks, Kithicor
--    920191-920196 and legacy 303xxx tasks are never touched.
UPDATE `tasks` SET `enabled` = 1 WHERE `id` IN (920175,920176,920177,920181,920182,920190) AND `enabled` = 0;
UPDATE `tasks` SET `enabled` = 1 WHERE `id` IN (920198,920199,920204,920205,920206,920207,920208,920209,920210) AND `enabled` = 0;
UPDATE `tasks` SET `enabled` = 1 WHERE `id` IN (920216,920217,920218,920219,920220,920221) AND `enabled` = 0;

-- 4. Turn on the three SoD slice rules (guarded update + insert-if-missing).
UPDATE `rule_values` SET `rule_value` = 'true' WHERE `ruleset_id` = 1 AND `rule_name` = 'SodProgression:EnableOceangreenSlice' AND `rule_value` <> 'true';
UPDATE `rule_values` SET `rule_value` = 'true' WHERE `ruleset_id` = 1 AND `rule_name` = 'SodProgression:EnableFieldOfScaleSlice' AND `rule_value` <> 'true';
UPDATE `rule_values` SET `rule_value` = 'true' WHERE `ruleset_id` = 1 AND `rule_name` = 'SodProgression:EnableRatheSlice' AND `rule_value` <> 'true';
INSERT INTO `rule_values` (`ruleset_id`,`rule_name`,`rule_value`,`notes`) VALUES
  (1,'SodProgression:EnableOceangreenSlice','true','Enable reviewed original Oceangreen completion, request and Void A/B routing. Does not lower zone status restrictions. Leave off until the entire content slice is reviewed and installed.'),
  (1,'SodProgression:EnableFieldOfScaleSlice','true','Enable matched Field of Scale requester/group missions, earned Void routing and J4. Leave off until complete matched content is installed.'),
  (1,'SodProgression:EnableRatheSlice','true','Enable the accepted Rathe group tasks and earned Void E/J5 admission slice')
ON DUPLICATE KEY UPDATE `rule_value` = VALUES(`rule_value`);

-- 5. Repoint the 14 in-scope legacy achievement criteria to native task ids.
--    Oceangreen (8): 6341,6342,6346,7002555,7002556,6357,6358,6359.
UPDATE `achievement_criteria` SET `target_id` = 920175 WHERE `id` = 6341 AND `target_id` = 303000;
UPDATE `achievement_criteria` SET `target_id` = 920176 WHERE `id` = 6342 AND `target_id` = 303001;
UPDATE `achievement_criteria` SET `target_id` = 920177 WHERE `id` = 6346 AND `target_id` = 303002;
UPDATE `achievement_criteria` SET `target_id` = 920178 WHERE `id` = 7002555 AND `target_id` = 303003;
UPDATE `achievement_criteria` SET `target_id` = 920179 WHERE `id` = 7002556 AND `target_id` = 303004;
UPDATE `achievement_criteria` SET `target_id` = 920181 WHERE `id` = 6357 AND `target_id` = 303106;
UPDATE `achievement_criteria` SET `target_id` = 920190 WHERE `id` = 6358 AND `target_id` = 303109;
UPDATE `achievement_criteria` SET `target_id` = 920182 WHERE `id` = 6359 AND `target_id` = 303107;
--    Rathe (6): 6399-6404.
UPDATE `achievement_criteria` SET `target_id` = 920217 WHERE `id` = 6399 AND `target_id` = 303031;
UPDATE `achievement_criteria` SET `target_id` = 920218 WHERE `id` = 6400 AND `target_id` = 303032;
UPDATE `achievement_criteria` SET `target_id` = 920219 WHERE `id` = 6401 AND `target_id` = 303033;
UPDATE `achievement_criteria` SET `target_id` = 920220 WHERE `id` = 6402 AND `target_id` = 303034;
UPDATE `achievement_criteria` SET `target_id` = 920221 WHERE `id` = 6403 AND `target_id` = 303035;
UPDATE `achievement_criteria` SET `target_id` = 920216 WHERE `id` = 6404 AND `target_id` = 303030;

-- 6. Re-assert the upstream tasksets 11-17 (FoS) and 18-21 (Rathe) rows.
--    Live already matches all 30; INSERT IGNORE only adds any missing row and
--    leaves the local orphan rows (11,275),(11,276) and tasksets 1/2/10 alone.
INSERT IGNORE INTO `tasksets` (`id`,`taskid`) VALUES
  (11,0),(11,920198),(12,920197),(13,0),(13,920199),(13,920205),(13,920206),
  (13,920207),(13,920208),(14,0),(14,920204),(15,920211),(15,920212),
  (15,920213),(15,920214),(15,920215),(16,920200),(17,920201),(17,920202),
  (17,920203),(18,0),(18,920216),(19,0),(19,920217),(19,920218),(19,920219),
  (20,0),(20,920220),(20,920221),(21,920222);
)SODSLICESV645B";
