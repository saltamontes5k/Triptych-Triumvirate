// Generated 2026-12-12 from utils/sql/20261212_latent_registry_v553.sql (keep in sync).
inline const std::string kLatentRegistryV553 = [] {
  std::string s;
  s += R"LR553_0(-- v553 (2026-12-12) -- Phase 4 follow-up: latent-content registry.
--
-- docs/upstream-content-port-plan.md section 5.1 requires the latent RoF2 batch to be
-- stamped with a registry row so a future flip is auditable. The v547 import was applied
-- without one; this batch adds the registry table and records every batch that is
-- deliberately staged but not live, including the disabled copies imported by v548 and
-- the staged PoR shells from v550.
--
-- Rows describe state only; nothing here makes content reachable.
-- Twin: utils/sql/20261212_latent_registry_v553.sql (keep in sync).
-- Rollback: 20261212_latent_registry_v553_rollback.sql

DROP TABLE IF EXISTS `nms_latent_content`;
CREATE TABLE `nms_latent_content` (
  `area`            VARCHAR(64)  NOT NULL,
  `source_tag`      VARCHAR(128) NOT NULL,
  `manifest_version` INT UNSIGNED NOT NULL,
  `state`           ENUM('latent','staged_disabled','superseded') NOT NULL,
  `imported_at`     DATE NOT NULL,
  `notes`           VARCHAR(512) NOT NULL,
  PRIMARY KEY (`area`)
) ENGINE=InnoDB;

INSERT INTO `nms_latent_content`
  (`area`,`source_tag`,`manifest_version`,`state`,`imported_at`,`notes`)
VALUES
  ('rof2_post85_missions',
   'nightstalker6669/EQEmu-Database peq-rof2-2026-12-02..12-03 mission packs',
   547,'latent','2026-12-12',
   'Zone versions 21-23 only; tasks and rewards enabled=0; no version-0 spawn; flip per plan section 5.4.'),
  ('sod_void_fg_mission_copies',
   'nightstalker6669/EQEmu-Database peq-rof2-2026-12-11-sod-void-g',
   548,'staged_disabled','2026-12-12',
   'Twelve upstream mission/raid task copies land disabled because EQS titles 303040-303051 already exist.'),
  ('por_staged_shells',
   'nightstalker6669/EQEmu-Database por-group-theater / por-deathknell / por-tunare',
   550,'staged_disabled','2026-12-12',
   'Four PoR task shells are do-not-enable until the live Lua flows are reconciled; six custody tables are empty.');

)LR553_0";
  return s;
}();
