// Generated 2026-12-31 from utils/sql/20261231_dodh_claims_tss_v646.sql (keep in sync).
// v646 DoDH level 68/69/70 claim tables + enable the five disabled Ashengate wing tasks.
// Source: nightstalker6669/EQEmu-Database releases/peq-rof2-2026-11-20-darkhollow-normal
//   migrations/darkhollow-normal68-70/10-LEVEL68-70-CLAIM-SCHEMA.sql
//   migrations/darkhollow-normal69/APPLY.sql (69 table only), and
//   migrations/tss-ashengate-wings/{10-ASHENGATE-VERGALID-SIDE-TASKS,20-ASHENGATE-FACTION-TASKS}.sql
// The claim-table DDL is the upstream shape: route 1 = level 69, route 2 = level 68, route 3 = level 70.
// The class lists match zone/dodh_spell_reward.h kLevel68/69/70ClassRewards (classes with a reward).
// The five disabled wing tasks were verified by the upstream Ashengate release (NATIVE-QUALIFICATIONS.json)
// and are inserted enabled by the manifest baseline; live had drifted to enabled=0. This restores the intended set.
//
// Manifest check (pending query; see common/database/database_update_manifest_custom.cpp):
//   SELECT 1 AS pending FROM DUAL WHERE
//     (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND engine='InnoDB'
//        AND table_name IN ('dodh_level68_claims','dodh_level69_claims','dodh_level70_claims')) <> 3
//     OR (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
//        AND table_name IN ('dodh_level68_claims','dodh_level69_claims','dodh_level70_claims')) <> 18
//     OR (SELECT COUNT(*) FROM information_schema.check_constraints WHERE constraint_schema=DATABASE()
//        AND table_name IN ('dodh_level68_claims','dodh_level69_claims','dodh_level70_claims')) <> 3
//     OR (SELECT COUNT(*) FROM tasks WHERE id IN (920362,920363,920368,920373,920374) AND enabled=1) <> 5;
//
// Twin: utils/sql/20261231_dodh_claims_tss_v646.sql (keep in sync).
// Rollback: utils/sql/20261231_dodh_claims_tss_v646_rollback.sql.

inline const std::string kDodhClaimsTssV646 =
R"V646A(-- v646 (2026-12-31) -- Depths of Darkhollow level 68/69/70 class-reward claim
-- tables, plus enable the five disabled TSS Ashengate wing tasks.
--
-- Why: zone/dodh_spell_reward.h routes the level 68/69/70 spell rewards to
-- dodh_level68_claims / dodh_level69_claims / dodh_level70_claims, and
-- zone/kithicor_poison_trade.inc reads/writes those six columns. The tables were
-- never created by the manifest, so the Brother Hidden Path (362107) hails failed
-- closed. The five Ashengate tasks (920362/920363/920368/920373/920374) are
-- required by the wing admission gate (tss_ashengate.h side_task) and the East
-- faction cycle, and are inserted enabled by the manifest baseline.

CREATE TABLE dodh_level69_claims (
  character_id INT UNSIGNED NOT NULL,
  route_id TINYINT UNSIGNED NOT NULL,
  class_id TINYINT UNSIGNED NOT NULL,
  item_id INT UNSIGNED NOT NULL,
  spell_id INT UNSIGNED NOT NULL,
  item_serial INT NOT NULL COMMENT 'Positive native ItemInstance serial persisted as inventory.guid at delivery',
  PRIMARY KEY (character_id,route_id),
  CONSTRAINT dodh_level69_claim_values CHECK
   (character_id>0 AND route_id=1 AND class_id IN(2,3,4,5,6,8,10,11,12,13,14,15)
    AND item_id>0 AND spell_id>0 AND item_serial>0)
) ENGINE=InnoDB DEFAULT CHARSET=ascii;

CREATE TABLE dodh_level68_claims (
  character_id INT UNSIGNED NOT NULL,
  route_id TINYINT UNSIGNED NOT NULL,
  class_id TINYINT UNSIGNED NOT NULL,
  item_id INT UNSIGNED NOT NULL,
  spell_id INT UNSIGNED NOT NULL,
  item_serial INT NOT NULL COMMENT 'Positive native ItemInstance serial persisted as inventory.guid at delivery',
  PRIMARY KEY (character_id,route_id),
  CONSTRAINT dodh_level68_claim_values CHECK
   (character_id>0 AND route_id=2 AND class_id IN(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16)
    AND item_id>0 AND spell_id>0 AND item_serial>0)
) ENGINE=InnoDB DEFAULT CHARSET=ascii;

CREATE TABLE dodh_level70_claims (
  character_id INT UNSIGNED NOT NULL,
  route_id TINYINT UNSIGNED NOT NULL,
  class_id TINYINT UNSIGNED NOT NULL,
  item_id INT UNSIGNED NOT NULL,
  spell_id INT UNSIGNED NOT NULL,
  item_serial INT NOT NULL COMMENT 'Positive native ItemInstance serial persisted as inventory.guid at delivery',
  PRIMARY KEY (character_id,route_id),
  CONSTRAINT dodh_level70_claim_values CHECK
   (character_id>0 AND route_id=3 AND class_id IN(2,6,10,11,12,13,14)
    AND item_id>0 AND spell_id>0 AND item_serial>0)
) ENGINE=InnoDB DEFAULT CHARSET=ascii;

-- Enable the five TSS wing tasks that the manifest baseline inserts enabled but
-- live had disabled out-of-band. 920362/920363 are the Vergalid side tasks used
-- by the wing admission gate; 920368 is stage 2 of the East cycle; 920373/920374
-- are the East/West wing completion tasks.
UPDATE tasks SET enabled=1 WHERE id IN (920362,920363,920368,920373,920374) AND enabled=0;
)V646A";
