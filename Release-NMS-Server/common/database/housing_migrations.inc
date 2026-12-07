#pragma once
// Generated 2026-12-07 from Release-NMS-Server/utils/sql/. Do not hand-edit.
// Chunked raw strings: MSVC caps a single string literal (~16 KB), so the migration
// is assembled from sequential chunks in a lambda. Chunks carry no leading newline:
// the reassembled string is byte-identical to the twin in utils/sql/.
//
// v538 housing access grants -- twin:
//   utils/sql/20261207_housing_access_v538.sql

inline const std::string kHousingAccessV538 = [] {
  std::string s;
  s += R"HOUSE538_0(-- v538 (2026-12-07) -- housing access grants (ACL).
--
-- One row per explicit permission grant on a plot. The owner is implicit and never
-- stored: nms_plot.owner_char_id / owner_guild_id already say who that is, and the
-- server treats the owner as tier 6 (all capabilities).
--
-- Tiers follow the Manage window's own combobox: 2 acquaintance, 3 friend,
-- 4 trustee, 5 co-owner, 6 owner (implicit). capability_mask stores this server's
-- policy for the tier at grant time (HousingTierCapabilities); the handlers enforce
-- from the tier, so an old row can never widen access by itself. The retail mask bit
-- semantics were never recovered -- this is labelled emulator policy.
--
-- door_id scopes the grant. That matches how the rest of nms_housing resolves a plot
-- (the client's estate id IS the lot door id); it is not zone-qualified, same as the
-- existing owner lookups.
--
-- Write path: #housing access <door_id> add|remove|list. The client's own edit
-- packet (0x3146) is still undecoded, so the Manage window displays the list
-- (0x485d) but cannot edit it yet.
--
-- Idempotent: CREATE TABLE IF NOT EXISTS.
-- Rollback: 20261207_housing_access_v538_rollback.sql

-- Guard: fail closed if this is not the housing schema.
DROP TEMPORARY TABLE IF EXISTS `_house_access_guard`;
CREATE TEMPORARY TABLE `_house_access_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_house_access_guard` VALUES ((
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE()
     AND table_name IN ('nms_plot','nms_neighborhood'))=2
  AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
     AND table_name='nms_plot' AND column_name IN ('door_id','owner_char_id','owner_guild_id','plot_type'))=4
));
DROP TEMPORARY TABLE `_house_access_guard`;

CREATE TABLE IF NOT EXISTS `nms_house_access` (
  `door_id`         INT UNSIGNED     NOT NULL,
  `grantee_type`    TINYINT UNSIGNED NOT NULL,  -- 0 character, 1 guild
  `grantee_id`      INT UNSIGNED     NOT NULL,
  `tier`            TINYINT UNSIGNED NOT NULL,  -- 2..5; 6 (owner) is implicit
  `capability_mask` INT UNSIGNED     NOT NULL,  -- policy at grant time, informational
  `granted_by`      INT UNSIGNED     NOT NULL DEFAULT 0,
  `granted_at`      DATETIME         NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`door_id`, `grantee_type`, `grantee_id`),
  KEY `idx_house_access_grantee` (`grantee_type`, `grantee_id`),
  CONSTRAINT `chk_house_access_tier` CHECK (`tier` BETWEEN 2 AND 5),
  CONSTRAINT `chk_house_access_type` CHECK (`grantee_type` IN (0,1))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Verification
SELECT 'v538_housing_access' AS k,
  (SELECT COUNT(*) FROM information_schema.columns
     WHERE table_schema=DATABASE() AND table_name='nms_house_access') AS columns,
  (SELECT COUNT(*) FROM nms_house_access) AS grants;
)HOUSE538_0";
  return s;
}();
