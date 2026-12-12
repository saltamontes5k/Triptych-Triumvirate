// Generated 2026-12-12 from utils/sql/20261212_guild_banners_v549.sql (keep in sync).
inline const std::string kGuildBannersV549 = [] {
  std::string s;
  s += R"G549_0(-- v549 (2026-12-12) -- Phase 5: durable guild banners (one row per guild).
--
-- Source of truth: docs/upstream-content-port-plan.md Phase 5 and the upstream
-- package nightstalker6669/EQEmu-Database migrations/rof2-guild-banners/
-- 00-GUILD-BANNERS-PRELIMINARY.sql (schema only).
--
-- Our binary does not yet implement the GuildBanner opcode/runtime half, so this
-- batch lands the storage contract only: the table is inert until the runtime
-- port lands. Keeping the schema identical to the upstream contract means the
-- code port can drop in without a second migration.
--
-- Offline bazaar Phase 5 item is NOT imported here: EQS already ships its own
-- offline-trader/parcel implementation (offline_character_sessions,
-- character_offline_transactions, character_parcels) which supersedes the
-- upstream bazaar_offline_stalls / bazaar_offline_parcel_quotes design.
--
-- Idempotent (CREATE TABLE IF NOT EXISTS + guarded preimage).
-- Rollback: 20261212_guild_banners_v549_rollback.sql

-- Guard: fail closed if the guilds table shape is not the one this FK targets.
DROP TEMPORARY TABLE IF EXISTS `_guild_banners_v549_guard`;
CREATE TEMPORARY TABLE `_guild_banners_v549_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_guild_banners_v549_guard` VALUES ((
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE()
     AND table_name='guilds') = 1
  AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
     AND table_name='guilds' AND column_name='id') = 1
));
DROP TEMPORARY TABLE `_guild_banners_v549_guard`;

CREATE TABLE IF NOT EXISTS `guild_banners` (
    `guild_id` INT NOT NULL,
    `zone_id` INT UNSIGNED NOT NULL,
    `zone_version` INT NOT NULL,
    `instance_id` INT UNSIGNED NOT NULL DEFAULT 0,
    `planter_char_id` INT UNSIGNED NOT NULL,
    `banner_type` INT UNSIGNED NOT NULL,
    `x` FLOAT NOT NULL,
    `y` FLOAT NOT NULL,
    `z` FLOAT NOT NULL,
    `heading` FLOAT NOT NULL,
    `planted_at` BIGINT UNSIGNED NOT NULL,
    `upgrade_expires_at` BIGINT UNSIGNED NOT NULL,
    `base_expires_at` BIGINT UNSIGNED NOT NULL,
    `revision` BIGINT UNSIGNED NOT NULL,
    PRIMARY KEY (`guild_id`),
    KEY `guild_banners_zone_instance_idx` (`zone_id`,`zone_version`,`instance_id`),
    CONSTRAINT `guild_banners_guild_fk`
        FOREIGN KEY (`guild_id`) REFERENCES `guilds` (`id`) ON DELETE CASCADE
) ENGINE=InnoDB;

)G549_0";
  return s;
}();
