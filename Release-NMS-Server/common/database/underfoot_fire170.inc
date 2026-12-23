// Generated 2026-12-23 from utils/sql/20261223_underfoot_fire170_v595.sql (keep in sync).
inline const std::string kUnderfootFire170V595 = [] {
  std::string s;
  s += R"UF595_0(-- v595 (2026-12-23) -- Underfoot Fire in the Hole baseline (Fire170).
-- Ported from the current upstream EQEmu-Database fire170 artifacts
-- (migrations/underfoot/fire170/actual-release/CONTENT-ACTUAL.json + foundation DDL).
-- The upstream staging/activation phases are collapsed into one EQS migration;
-- all 30 upstream enable flags are already active in the source rows.
-- EQS tailoring: task 920170 and DZ template 920170 use min_players=1 (1-6 solo policy).
-- Twin: utils/sql/20261223_underfoot_fire170_v595.sql (keep in sync).
SET NAMES utf8mb4;

DROP TEMPORARY TABLE IF EXISTS `_v595_pre`;
CREATE TEMPORARY TABLE `_v595_pre` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v595_pre` VALUES (((SELECT COUNT(*) FROM tasks WHERE id IN (920167,920168,920169,920170)) = 0
  AND (SELECT COUNT(*) FROM task_activities WHERE taskid IN (920167,920168,920169,920170)) = 0
  AND (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id=920170) = 0
  AND (SELECT COUNT(*) FROM npc_types WHERE id BETWEEN 490900 AND 490924) = 0
  AND (SELECT COUNT(*) FROM spawn2 WHERE id BETWEEN 304062000 AND 304062029) = 0
  AND (SELECT COUNT(*) FROM spawngroup WHERE id BETWEEN 304062000 AND 304062029) = 0
  AND (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID BETWEEN 304062000 AND 304062029) = 0
  AND (SELECT COUNT(*) FROM doors WHERE id BETWEEN 304062000 AND 304062005) = 0
  AND (SELECT COUNT(*) FROM loottable WHERE id BETWEEN 304062000 AND 304062012) = 0
  AND (SELECT COUNT(*) FROM lootdrop WHERE id BETWEEN 304062000 AND 304062012) = 0
  AND (SELECT COUNT(*) FROM loottable_entries WHERE loottable_id BETWEEN 304062000 AND 304062012) = 0
  AND (SELECT COUNT(*) FROM lootdrop_entries WHERE lootdrop_id BETWEEN 304062000 AND 304062012) = 0
  AND (SELECT COUNT(*) FROM rewards WHERE reward_id IN (3839201671,3839201681,3839201691,3839201701,3839201702,3839201703,3839201704,3839201705,3839201706)) = 0
  AND (SELECT COUNT(*) FROM reward_sets WHERE reward_set_id IN (920167,920168,920169,920170)) = 0
  AND (SELECT COUNT(*) FROM reward_sources WHERE reward_set_id IN (920167,920168,920169,920170)) = 0
  AND (SELECT COUNT(*) FROM reward_options WHERE reward_set_id IN (920167,920168,920169,920170)) = 0
  AND (SELECT COUNT(*) FROM reward_option_entries WHERE reward_set_id IN (920167,920168,920169,920170)) = 0
  AND (SELECT COUNT(*) FROM items WHERE id IN (47748,47749,47750,47751,47752,47753,47754,47755,47757,47758,47759,47760,47761,110231,110232,110240,110244,110259,110271,110272,110285,110286,110296,110297,119688,119691,119706,119727)) = 28
  AND (SELECT COUNT(*) FROM doors WHERE id=35650 AND zone='brellstemple' AND version=0 AND doorid=7 AND keyitem=0 AND nokeyring=0 AND lockpick=0 AND disable_timer=0 AND close_timer_ms=5000) = 1));
DROP TEMPORARY TABLE `_v595_pre`;

-- ---- Fire170 foundation tables (exact upstream DDL, IF NOT EXISTS for safe retry) ----
-- SOURCE ONLY. Apply through Database owner after exact migration review.
-- No backfill from generic activity counters or historical reward rows.
CREATE TABLE IF NOT EXISTS rof2_fire_construct_death_receipts (
 character_id INT UNSIGNED NOT NULL,
 task_id INT UNSIGNED NOT NULL,
 occurrence_id BIGINT UNSIGNED NOT NULL,
 accepted_time INT NOT NULL,
 accepted_slot INT NOT NULL,
 creator_character_id INT UNSIGNED NOT NULL,
 creator_task_id INT UNSIGNED NOT NULL,
 creator_occurrence_id BIGINT UNSIGNED NOT NULL,
 creator_accepted_time INT NOT NULL,
 creator_accepted_slot INT NOT NULL,
 native_click_sequence BIGINT UNSIGNED NOT NULL,
 original_item_id INT UNSIGNED NOT NULL,
 original_item_serial INT NOT NULL,
 original_item_slot SMALLINT NOT NULL,
 original_charges SMALLINT NOT NULL,
 original_caster_entity INT UNSIGNED NOT NULL,
 original_target_entity INT UNSIGNED NOT NULL,
 construct_npc_id INT UNSIGNED NOT NULL,
 construct_entity_id INT UNSIGNED NOT NULL,
 construct_spawn_id INT UNSIGNED NOT NULL,
 construct_zone_id INT UNSIGNED NOT NULL,
 construct_instance_id INT UNSIGNED NOT NULL,
 saved_at BIGINT UNSIGNED NOT NULL,
 claimed_at BIGINT UNSIGNED NULL,
 PRIMARY KEY (character_id,task_id,occurrence_id)
) ENGINE=InnoDB;
-- Intentionally no IF NOT EXISTS, REPLACE, IGNORE, upsert, foreign-key cascade,
-- player update, automatic pruning or destructive down migration. Preexisting
-- table/schema requires an exact owner review, never silent compatibility.

-- SOURCE ONLY. Not applied. Exact Database-owner schema review/GO required.
-- Finite Fire170 run/action custody ledger; no history/backfill/replay factory.
-- Native inventory debits and the first action insert share ONE strict transaction.
CREATE TABLE IF NOT EXISTS rof2_fire_run_actions (
 id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
 shared_task_id BIGINT UNSIGNED NOT NULL,
 action_kind TINYINT UNSIGNED NOT NULL,
 creator_character_id INT UNSIGNED NOT NULL,
 creator_local_occurrence BIGINT UNSIGNED NOT NULL,
 creator_accepted_time INT UNSIGNED NOT NULL,
 native_sequence BIGINT UNSIGNED NOT NULL,
 dynamic_zone_id INT UNSIGNED NOT NULL,
 zone_id INT UNSIGNED NOT NULL,
 instance_id INT UNSIGNED NOT NULL,
 source_role TINYINT UNSIGNED NOT NULL,
 source_door_sql_id INT UNSIGNED NULL,
 source_door_packet_id TINYINT UNSIGNED NULL,
 source_item_id INT UNSIGNED NULL,
 source_origin_token BINARY(16) NULL,
 source_item_serial INT NULL,
 source_item_slot SMALLINT NULL,
 source_item_charges SMALLINT NULL,
 inventory_debit_committed TINYINT UNSIGNED NOT NULL,
 state TINYINT UNSIGNED NOT NULL DEFAULT 0,
 published_role_mask TINYINT UNSIGNED NOT NULL DEFAULT 0,
 helper_entity_id INT UNSIGNED NULL,
 committed_at BIGINT UNSIGNED NOT NULL,
 native_published_at BIGINT UNSIGNED NULL,
 terminal_at BIGINT UNSIGNED NULL,
 guardian_death_snapshot MEDIUMTEXT NULL,
 terminal_actor_entity_id INT UNSIGNED NULL,
 terminal_corpse_entity_id INT UNSIGNED NULL,
 accepted_member_snapshot MEDIUMTEXT NULL,
 PRIMARY KEY (id),
 UNIQUE KEY one_action_per_run (shared_task_id,action_kind),
 CONSTRAINT fire_run_action_kind CHECK (action_kind IN (1,2,3,4,6)),
 CONSTRAINT fire_run_action_state CHECK (state IN (0,1,2,3)),
 CONSTRAINT fire_run_action_debit CHECK (inventory_debit_committed IN (0,1)),
 CONSTRAINT fire_run_actual_item CHECK ((action_kind=6 AND inventory_debit_committed=0 AND source_item_id IS NULL AND source_origin_token IS NULL AND source_item_serial IS NULL AND source_item_slot IS NULL AND source_item_charges IS NULL) OR ((action_kind IN(1,2,3,4) OR (action_kind=6 AND inventory_debit_committed=1)) AND source_item_id IS NOT NULL AND source_origin_token IS NOT NULL AND source_item_serial IS NOT NULL AND source_item_slot IS NOT NULL AND source_item_charges IS NOT NULL))
) ENGINE=InnoDB;
-- Kind1 inner vault,2 paired worship,3 retained mission VaultKey,4 one helper.
-- WorldFont reusable physical key is deliberately absent: no fake mission run,
-- global flag, keyring state, mission credit or completion-item factory.
-- State0 committed pending native publication,1 actual native published,
-- 2 actual terminal completion,3 terminal hold. Pending/unknown/lost helper
-- never retries, respawns or refunds automatically. Scene/actor IDs are audit
-- metadata, never original object lifetime, physical GUID or replay authority.
-- Real private native publication/arrival/barrier/dust receipts alone advance
-- state. Persisted generic counters/history do not create such receipts.
-- No IF NOT EXISTS, REPLACE, IGNORE, upsert, backfill, destructive inverse,
-- foreign-key cascade, auto-prune or player/quest/item updates.

-- R16 finite kind6: genuine Guardian custody first (state0/debit0,no item);
-- same row strict one-mold return reserves one chest (state0/debit1),
-- actual native chest registration1,positive original open/death/corpse2.
-- Guardian snapshot immutable;creator/native sequence become actual returning
-- holder accepted key/accept sequence at strict return. No reward delivery ledger.
-- Initial SOURCE DDL supersedes frozen13material/R15 initial DDL only if selected
)UF595_0";
  s += R"UF595_1(-- by Database owner; no ALTER/serving migration/backfill authority here.

-- SOURCE ONLY. Exact Database-owner review/GO required; never executed here.
-- Finite14 nonstackable one-unit Fire170 materials only. Seal UUID is native
-- custom_data rof2.fire170.origin.v1; runtime serial is audit, not durable GUID.
CREATE TABLE IF NOT EXISTS rof2_fire_run_item_origins (
 token BINARY(16) NOT NULL,
 shared_task_id BIGINT UNSIGNED NOT NULL,
 item_id INT UNSIGNED NOT NULL,
 origin_kind TINYINT UNSIGNED NOT NULL,
 state TINYINT UNSIGNED NOT NULL,
 producer_character_id INT UNSIGNED NOT NULL,
 producer_local_occurrence BIGINT UNSIGNED NOT NULL,
 producer_accepted_time INT UNSIGNED NOT NULL,
 producer_native_sequence BIGINT UNSIGNED NOT NULL,
 source_death_sequence BIGINT UNSIGNED NULL,
 source_npc_type_id INT UNSIGNED NULL,
 source_corpse_entity_id INT UNSIGNED NULL,
 source_loot_slot SMALLINT NULL,
 native_item_serial INT NOT NULL,
 native_item_slot SMALLINT NOT NULL,
 created_at BIGINT UNSIGNED NOT NULL,
 published_at BIGINT UNSIGNED NULL,
 consumed_at BIGINT UNSIGNED NULL,
 consumed_action_id BIGINT UNSIGNED NULL,
 consumed_output_token BINARY(16) NULL,
 consumed_by_character_id INT UNSIGNED NULL,
 PRIMARY KEY(token),
 KEY finite_run_item(shared_task_id,item_id,state),
 CONSTRAINT fire_origin_item CHECK(item_id IN(47748,47749,47750,47751,47752,47753,47754,47755,47756,47757,47758,47760,47761,47762)),
 CONSTRAINT fire_origin_kind CHECK(origin_kind IN(1,2,3)),
 CONSTRAINT fire_origin_state CHECK(state IN(0,1,2))
) ENGINE=InnoDB;
-- Kind1 actual original loot,2 original clay transform,3 original golem transform.
-- State0 transform pending memory publication,1 positively published,2 consumed.
-- Transform inserts0 plus consumes exact input seals in SAME strict inventory
-- transaction; only known COMMIT + actual memory publication can publish1.
-- Loot publishes1 only from private genuine positive native Save + corpse removal.
-- No creator==holder requirement: current-holder native root snapshots and
-- exact physical seals plus published same-run rows authorize use/transfer.
-- Retained mission VaultKey stays1; other material origins atomically consume2
-- with their inventory debit and, where relevant, finite run-action latch.
-- Unsealed/foreign-run/pending/consumed items reject before spend. No backfill,
-- tokenless lookup, item-ID/history factory, automatic retry/refund or regrant.
-- World47759 deliberately excluded: separate reusable physical permanent key.

-- Mold47758 origin1 additionally requires same genuine Guardian custody row,
-- sourceDeathSequence/NPC/corpse concordance;its original trade consumes to
-- SAME kind6 action ID,never a generic delivery or second reward path.

-- ---- fungal_item_operations foundation table (needed by the Fire/fungal native custody code) ----
-- SOURCE ONLY. Namespace/DDL owner must approve exact shape before application.
-- No IF NOT EXISTS: an existing object is drift, not permission to reuse it.
CREATE TABLE IF NOT EXISTS fungal_item_operations (
 outcome_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
 scope TINYINT UNSIGNED NOT NULL,
 task_id INT UNSIGNED NOT NULL,
 native_occurrence BIGINT UNSIGNED NOT NULL,
 activity_id TINYINT UNSIGNED NOT NULL,
 accepted_time INT UNSIGNED NOT NULL,
 recipient_character INT UNSIGNED NOT NULL,
 source_token BINARY(16) NOT NULL,
 actor_entity INT UNSIGNED NOT NULL,
 actor_spawn INT UNSIGNED NOT NULL,
 actor_npc INT UNSIGNED NOT NULL,
 source_identity VARBINARY(4096) NOT NULL,
 output_item INT UNSIGNED NOT NULL,
 output_quantity TINYINT UNSIGNED NOT NULL,
 output_serial INT UNSIGNED NOT NULL,
 output_slot SMALLINT NOT NULL,
 output_charges SMALLINT NOT NULL,
 output_identity VARBINARY(4096) NOT NULL,
 native_ack TINYINT UNSIGNED NOT NULL DEFAULT 0,
 PRIMARY KEY(outcome_id),
 UNIQUE KEY finite_native_operation(scope,task_id,native_occurrence,activity_id),
 UNIQUE KEY source_token(source_token),
 CONSTRAINT fungal_finite_operation CHECK (
  (scope=1 AND task_id=920141 AND activity_id=7 AND output_item=40997 AND output_quantity=1 AND actor_npc=481093)
  OR (scope=2 AND task_id=920143 AND activity_id=5 AND output_item=43586 AND output_quantity=2 AND actor_npc=481093)
  OR (scope=2 AND task_id=920143 AND activity_id=10 AND output_item=43587 AND output_quantity=1 AND actor_npc=481052)
 ),
 CONSTRAINT fungal_positive_identity CHECK(native_occurrence>0 AND accepted_time>0 AND recipient_character>0 AND actor_entity>0 AND actor_spawn>0 AND output_serial>0),
 CONSTRAINT fungal_ack CHECK(native_ack IN (0,1))
) ENGINE=InnoDB;
-- Outcome rows are immutable except native_ack: no REPLACE, delete, regrant,
-- history-derived insertion, or operation for any other task/stage is supported.

-- ---- Fire170 content rows (254 rows / 17 tables; upstream activated state) ----
INSERT INTO `tasks` (`id`,`type`,`duration`,`duration_code`,`title`,`description`,`reward_text`,`reward_id_list`,`cash_reward`,`exp_reward`,`reward_method`,`reward_points`,`reward_point_type`,`min_level`,`max_level`,`level_spread`,`min_players`,`max_players`,`repeatable`,`faction_reward`,`completion_emote`,`replay_timer_group`,`replay_timer_seconds`,`request_timer_group`,`request_timer_seconds`,`dz_template_id`,`lock_activity_id`,`faction_amount`,`enabled`) VALUES
(920167,2,0,0,'The Laws of Physics','Follow the original Gotonur experiment and Brell Temple acquisition route.','XP, coin and Brellium Tokens','',210000,-8501,3,0,0,85,0,0,1,1,1,0,'',920167,21600,0,0,0,-1,0,1),
(920168,2,0,0,'This Magic Moment','Follow the original Gotonur experiment and Brell Temple acquisition route.','XP, coin and Brellium Tokens','',210000,-8501,3,0,0,85,0,0,1,1,1,0,'',920168,21600,0,0,0,-1,0,1),
(920169,2,0,0,'Give my creation. . . Life!','Follow the original Gotonur experiment and Brell Temple acquisition route.','XP, coin and Brellium Tokens','',105000,-8501,3,0,0,85,0,0,1,1,1,0,'',920169,21600,0,0,0,-1,0,1),
(920170,1,21600,0,'Fire in the Hole','Follow the original Gotonur experiment and Brell Temple acquisition route.','XP, coin, Brellium Tokens; class spell where applicable','',210000,-8501,3,0,0,85,0,0,1,6,1,0,'',920170,21600,0,0,920170,17,0,1);

INSERT INTO `task_activities` (`taskid`,`activityid`,`req_activity_id`,`step`,`activitytype`,`target_name`,`goalmethod`,`goalcount`,`description_override`,`npc_match_list`,`item_id_list`,`item_list`,`dz_switch_id`,`min_x`,`min_y`,`min_z`,`max_x`,`max_y`,`max_z`,`skill_list`,`spell_list`,`zones`,`zone_version`,`optional`,`list_group`) VALUES
(920167,0,-1,0,3,'LootoneBallDungFoundation',0,1,'LootoneBallDungFoundation','','50745','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','486',0,0,0),
(920167,1,-1,0,3,'Loot10MetalEssenceCoreUnderquarry',0,10,'Loot10MetalEssenceCoreUnderquarry','','50744','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','482',0,0,0),
(920167,2,-1,1,5,'Create->activateactualCorporealConstruct->deathLichenCreep',2,1,'Create->activateactualCorporealConstruct->deathLichenCreep','','','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','487',0,0,0),
(920167,3,-1,2,4,'Gotonurfinalhail',2,1,'Gotonurfinalhail','490061','','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',0,0,0),
(920168,0,-1,0,3,'LootoneSynoviumMembraneArthicrex',0,1,'LootoneSynoviumMembraneArthicrex','','50747','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','485',0,0,0),
(920168,1,-1,0,3,'Loot10SparkEssenceLichen',0,10,'Loot10SparkEssenceLichen','','50748','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','487',0,0,0),
(920168,2,-1,1,5,'Create->activateactualIncorporealConstruct->deathFungalForest',2,1,'Create->activateactualIncorporealConstruct->deathFungalForest','','','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','481',0,0,0),
)UF595_1";
  s += R"UF595_2((920168,3,-1,2,4,'Gotonurfinalhail',2,1,'Gotonurfinalhail','490061','','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',0,0,0),
(920169,0,-1,0,3,'LootoneShardCoherenceFungal',0,1,'LootoneShardCoherenceFungal','','50750','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','481',0,0,0),
(920169,1,-1,0,3,'Loot10SpiritOrbUnderquarry',0,10,'Loot10SpiritOrbUnderquarry','','50751','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','482',0,0,0),
(920169,2,-1,1,5,'Create->activateactualTwistedHomunculus->deathBrellTemple',2,1,'Create->activateactualTwistedHomunculus->deathBrellTemple','','','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',0,0,0),
(920169,3,-1,2,4,'Gotonurfinalhail',2,1,'Gotonurfinalhail','490061','','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',0,0,0),
(920170,0,-1,0,3,'Jagged Shard',0,1,'Jagged Shard','','47748','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,1,-1,0,3,'Pulsing Sphere',0,1,'Pulsing Sphere','','47749','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,2,-1,0,3,'Chipped Claw',0,1,'Chipped Claw','','47750','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,3,-1,1,5,'inner vault door',2,1,'inner vault door','','','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,4,-1,2,3,'Vial of Purified Water',0,1,'Vial of Purified Water','','47761','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,5,-1,2,3,'Unstable Glob of Clay',0,1,'Unstable Glob of Clay','','47760','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,6,-1,3,5,'Unstable Mass of Clay',2,1,'Unstable Mass of Clay','','47762','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,7,-1,4,5,'worshipping area door',2,1,'worshipping area door','','47762','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,8,-1,5,3,'Crumbling Head',0,1,'Crumbling Head','','47751','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,9,-1,5,3,'Broken Torso',0,1,'Broken Torso','','47752','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,10,-1,5,3,'Cracking Legs',0,1,'Cracking Legs','','47753','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,11,-1,5,3,'Worn Arms',0,1,'Worn Arms','','47754','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,12,-1,5,3,'Eroding Feet',0,1,'Eroding Feet','','47755','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,13,-1,6,5,'Destructive Golem',2,1,'Destructive Golem','','47756','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,14,-1,7,5,'garden or pool hall',2,1,'garden or pool hall','','47756','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,15,-1,8,3,'Vault Key',0,1,'Vault Key','','47757','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,16,-1,9,2,'Vault Guardian',2,1,'Vault Guardian','490911','','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,17,-1,10,3,'Keystone Mold',0,1,'Keystone Mold','','47758','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0),
(920170,18,-1,11,1,'Gotonur',2,1,'Gotonur','490912','47758','',0,-9999999.0,-9999999.0,-9999999.0,9999999.0,9999999.0,9999999.0,'-1','0','490',1,0,0);

INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`dz_switch_id`,`compass_zone_id`,`compass_x`,`compass_y`,`compass_z`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
(920170,490,1,'Fire in the Hole',1,6,21600,0,490,-12.0,666.0,21.125,490,-12.0,666.0,21.125,248.0,1,0.0,0.0,-22.249500274658203,0.0);

INSERT INTO `rewards` (`reward_id`,`reward_type`,`reward_data_id`,`amount`,`description`,`enabled`) VALUES
(3839201671,4,21,40,'40 Brellium Tokens',1),
(3839201681,4,21,40,'40 Brellium Tokens',1),
(3839201691,4,21,20,'20 Brellium Tokens',1),
(3839201701,4,21,80,'80 Brellium Tokens',1),
(3839201702,0,119688,1,'Shared Bloodlust',1),
(3839201703,0,119706,1,'Call Skeleton Swarm',1),
(3839201704,0,119727,1,'Splash of Brimstone',1),
(3839201705,0,119691,1,'Holy Contravention',1),
(3839201706,0,47759,1,'Keystone',1);

INSERT INTO `reward_sets` (`reward_set_id`,`title`,`enabled`) VALUES
(920167,'The Laws of Physics',1),
(920168,'This Magic Moment',1),
(920169,'Give my creation. . . Life!',1),
(920170,'Fire in the Hole',1);

INSERT INTO `reward_sources` (`source_type`,`source_id`,`reward_set_id`,`enabled`) VALUES
(2,920167,920167,1),
(2,920168,920168,1),
(2,920169,920169,1),
(2,920170,920170,1);

INSERT INTO `reward_options` (`reward_set_id`,`option_id`,`sequence`,`label`,`common_to_all`,`flags`,`enabled`,`class_mask`) VALUES
(920167,1,1,'40 Brellium Tokens',1,0,1,65535),
(920168,1,1,'40 Brellium Tokens',1,0,1,65535),
(920169,1,1,'20 Brellium Tokens',1,0,1,65535),
(920170,1,1,'80 Brellium Tokens',1,0,1,65535),
(920170,2,2,'Shared Bloodlust',1,0,1,32768),
(920170,3,3,'Call Skeleton Swarm',1,0,1,1024),
(920170,4,4,'Splash of Brimstone',1,0,1,2048),
(920170,5,5,'Holy Contravention',1,0,1,2),
(920170,6,6,'Keystone',1,0,1,65535);

INSERT INTO `reward_option_entries` (`reward_set_id`,`option_id`,`sequence`,`reward_id`) VALUES
(920167,1,1,3839201671),
(920168,1,1,3839201681),
(920169,1,1,3839201691),
(920170,1,1,3839201701),
(920170,2,1,3839201702),
(920170,3,1,3839201703),
(920170,4,1,3839201704),
(920170,5,1,3839201705),
(920170,6,1,3839201706);

INSERT INTO `loottable` (`id`,`name`,`mincash`,`maxcash`,`avgcoin`,`done`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) VALUES
(304062000,'fire_hole_drop_ancient_gigyn_colossus',0,0,0,0,16,-1,NULL,NULL),
(304062001,'fire_hole_drop_timeworn_channeler',0,0,0,0,16,-1,NULL,NULL),
(304062002,'fire_hole_drop_cunning_fiend',0,0,0,0,16,-1,NULL,NULL),
(304062003,'fire_hole_drop_protector_of_purity',0,0,0,0,16,-1,NULL,NULL),
(304062004,'fire_hole_drop_protector_of_clay',0,0,0,0,16,-1,NULL,NULL),
(304062005,'fire_hole_drop_crumbling_construct',0,0,0,0,16,-1,NULL,NULL),
(304062006,'fire_hole_drop_broken_construct',0,0,0,0,16,-1,NULL,NULL),
(304062007,'fire_hole_drop_cracking_construct',0,0,0,0,16,-1,NULL,NULL),
(304062008,'fire_hole_drop_worn_construct',0,0,0,0,16,-1,NULL,NULL),
(304062009,'fire_hole_drop_eroding_construct',0,0,0,0,16,-1,NULL,NULL),
(304062010,'fire_hole_drop_keymaster',0,0,0,0,16,-1,NULL,NULL),
(304062011,'fire_hole_drop_vault_guardian',0,0,0,0,16,-1,NULL,NULL),
(304062012,'fire_hole_gear',0,0,0,0,16,-1,NULL,NULL);

INSERT INTO `lootdrop` (`id`,`name`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) VALUES
(304062000,'fire_hole_drop_ancient_gigyn_colossus',16,-1,NULL,NULL),
(304062001,'fire_hole_drop_timeworn_channeler',16,-1,NULL,NULL),
(304062002,'fire_hole_drop_cunning_fiend',16,-1,NULL,NULL),
(304062003,'fire_hole_drop_protector_of_purity',16,-1,NULL,NULL),
(304062004,'fire_hole_drop_protector_of_clay',16,-1,NULL,NULL),
(304062005,'fire_hole_drop_crumbling_construct',16,-1,NULL,NULL),
(304062006,'fire_hole_drop_broken_construct',16,-1,NULL,NULL),
(304062007,'fire_hole_drop_cracking_construct',16,-1,NULL,NULL),
(304062008,'fire_hole_drop_worn_construct',16,-1,NULL,NULL),
(304062009,'fire_hole_drop_eroding_construct',16,-1,NULL,NULL),
)UF595_2";
  s += R"UF595_3((304062010,'fire_hole_drop_keymaster',16,-1,NULL,NULL),
(304062011,'fire_hole_drop_vault_guardian',16,-1,NULL,NULL),
(304062012,'fire_hole_gear',16,-1,NULL,NULL);

INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`,`probability`) VALUES
(304062000,304062000,1,1,1,100.0),
(304062001,304062001,1,1,1,100.0),
(304062002,304062002,1,1,1,100.0),
(304062003,304062003,1,1,1,100.0),
(304062004,304062004,1,1,1,100.0),
(304062005,304062005,1,1,1,100.0),
(304062006,304062006,1,1,1,100.0),
(304062007,304062007,1,1,1,100.0),
(304062008,304062008,1,1,1,100.0),
(304062009,304062009,1,1,1,100.0),
(304062010,304062010,1,1,1,100.0),
(304062011,304062011,1,1,1,100.0),
(304062012,304062012,1,1,1,100.0);

INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`item_charges`,`equip_item`,`chance`,`disabled_chance`,`trivial_min_level`,`trivial_max_level`,`multiplier`,`npc_min_level`,`npc_max_level`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) VALUES
(304062000,47748,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062001,47749,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062002,47750,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062003,47761,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062004,47760,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062005,47751,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062006,47752,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062007,47753,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062008,47754,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062009,47755,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062010,47757,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062011,47758,1,0,100.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110231,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110232,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110240,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110244,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110259,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110271,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110272,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110285,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110286,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110296,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL),
(304062012,110297,1,0,1.0,0.0,0,0,1,0,0,16,-1,NULL,NULL);

INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
(490900,'an_ancient_gigyn_colossus','',85,649,16,1,350000,0,0,0,0,0,0.0,0,0,0,304062000,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490901,'a_timeworn_channeler','',85,653,12,1,350000,0,0,0,0,0,0.0,0,0,0,304062001,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490902,'a_cunning_fiend','',85,607,14,1,350000,0,0,0,0,0,0.0,0,0,0,304062002,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490903,'Protector_of_Purity','',88,608,1,1,500000,0,0,0,0,0,0.0,0,0,0,304062003,0,0,0,0,0,0,0,0,900,12000,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490904,'Protector_of_Clay','',88,608,1,1,500000,0,0,0,0,0,0.0,0,0,0,304062004,0,0,0,0,0,0,0,0,900,12000,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490905,'Crumbling_Construct','',88,649,1,1,500000,0,0,0,0,0,0.0,0,0,0,304062005,0,0,0,0,0,0,0,0,900,14000,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490906,'Broken_Construct','',88,649,1,1,500000,0,0,0,0,0,0.0,0,0,0,304062006,0,0,0,0,0,0,0,0,900,14000,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490907,'Cracking_Construct','',88,649,1,1,500000,0,0,0,0,0,0.0,0,0,0,304062007,0,0,0,0,0,0,0,0,900,14000,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490908,'Worn_Construct','',88,649,1,1,500000,0,0,0,0,0,0.0,0,0,0,304062008,0,0,0,0,0,0,0,0,900,14000,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490909,'Eroding_Construct','',88,649,1,1,500000,0,0,0,0,0,0.0,0,0,0,304062009,0,0,0,0,0,0,0,0,900,14000,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490910,'The_Keymaster','',88,653,1,1,500000,0,0,0,0,0,0.0,0,0,0,304062010,0,0,0,0,0,0,0,0,900,14000,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
)UF595_3";
  s += R"UF595_4((490911,'The_Vault_Guardian','',88,653,1,1,500000,0,0,0,0,0,0.0,0,0,0,304062011,0,0,0,0,0,0,0,0,900,14000,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490912,'Gotonur','',85,653,12,1,300000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,0,0,0,1,0,0,0),
(490913,'Destructive_Golem','',85,649,1,1,300000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,1.25,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,0,0,0,1,0,0,0),
(490914,'a_stone_chest','',1,378,62,1,1,0,0,0,0,0,0.0,0,0,0,304062012,0,0,0,0,0,0,0,0,0,0,-1,'','19,1^20,1',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,0,0,0,1,0,0,0),
(490915,'a_coldain_champion','',85,8,3,1,350000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490916,'a_gnomish_enigma','',85,12,14,1,350000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490917,'a_mischievous_construct','',85,524,14,1,350000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490918,'a_roaming_automaton','',85,457,1,1,350000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490919,'a_telmiran_allurist','',85,653,14,1,350000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490920,'a_timeworn_archmagus','',85,653,12,1,350000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490921,'an_ancient_automaton','',85,457,1,1,350000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,0.0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490922,'Corporeal_Construct','',85,649,1,1,400000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,1.25,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490923,'Incorporeal_Construct','',85,649,1,1,400000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,900,8500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,1.25,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0),
(490924,'Twisted_Homunculus','',85,649,1,1,400000,0,0,0,0,0,0.0,0,0,0,0,0,0,0,0,0,0,0,0,900,9500,-1,'','',0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,'IT10',28,28,7,1.25,0,0,0,0,0,0,0,0,0,0,0,0,0,0.0,30,0,75,75,75,75,80,75,75,0,0,1,0,1,0,0,0,0,1,0,100,0,0,0,1,0,100.0,100.0,0,0,0,0,0,0,0,0,0.0,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,-1,0,100,0,0,1,0,0,0);

INSERT INTO `spawngroup` (`id`,`name`,`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns`) VALUES
(304062000,'rof2_fire170_ancient_gigyn_colossus_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062001,'rof2_fire170_ancient_gigyn_colossus_02',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062002,'rof2_fire170_timeworn_channeler_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062003,'rof2_fire170_timeworn_channeler_02',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062004,'rof2_fire170_cunning_fiend_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062005,'rof2_fire170_cunning_fiend_02',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062006,'rof2_fire170_protector_of_purity_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062007,'rof2_fire170_protector_of_clay_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062008,'rof2_fire170_crumbling_construct_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062009,'rof2_fire170_broken_construct_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062010,'rof2_fire170_cracking_construct_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062011,'rof2_fire170_worn_construct_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062012,'rof2_fire170_eroding_construct_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062013,'rof2_fire170_keymaster_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062014,'rof2_fire170_vault_guardian_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062015,'rof2_fire170_gotonur_instance_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062016,'rof2_fire170_coldain_champion_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062017,'rof2_fire170_coldain_champion_02',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062018,'rof2_fire170_gnomish_enigma_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062019,'rof2_fire170_gnomish_enigma_02',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062020,'rof2_fire170_mischievous_construct_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062021,'rof2_fire170_mischievous_construct_02',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062022,'rof2_fire170_roaming_automaton_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062023,'rof2_fire170_roaming_automaton_02',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062024,'rof2_fire170_telmiran_allurist_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062025,'rof2_fire170_telmiran_allurist_02',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062026,'rof2_fire170_timeworn_archmagus_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062027,'rof2_fire170_timeworn_archmagus_02',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062028,'rof2_fire170_ancient_automaton_01',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0),
(304062029,'rof2_fire170_ancient_automaton_02',1,0.0,0.0,0.0,0.0,0.0,45000,15000,0,100,0);

INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) VALUES
(304062000,490900,100,1,0,0,16,-1,'',''),
(304062001,490900,100,1,0,0,16,-1,'',''),
(304062002,490901,100,1,0,0,16,-1,'',''),
)UF595_4";
  s += R"UF595_5((304062003,490901,100,1,0,0,16,-1,'',''),
(304062004,490902,100,1,0,0,16,-1,'',''),
(304062005,490902,100,1,0,0,16,-1,'',''),
(304062006,490903,100,1,0,0,16,-1,'',''),
(304062007,490904,100,1,0,0,16,-1,'',''),
(304062008,490905,100,1,0,0,16,-1,'',''),
(304062009,490906,100,1,0,0,16,-1,'',''),
(304062010,490907,100,1,0,0,16,-1,'',''),
(304062011,490908,100,1,0,0,16,-1,'',''),
(304062012,490909,100,1,0,0,16,-1,'',''),
(304062013,490910,100,1,0,0,16,-1,'',''),
(304062014,490911,100,1,0,0,16,-1,'',''),
(304062015,490912,100,1,0,0,16,-1,'',''),
(304062016,490915,100,1,0,0,16,-1,'',''),
(304062017,490915,100,1,0,0,16,-1,'',''),
(304062018,490916,100,1,0,0,16,-1,'',''),
(304062019,490916,100,1,0,0,16,-1,'',''),
(304062020,490917,100,1,0,0,16,-1,'',''),
(304062021,490917,100,1,0,0,16,-1,'',''),
(304062022,490918,100,1,0,0,16,-1,'',''),
(304062023,490918,100,1,0,0,16,-1,'',''),
(304062024,490919,100,1,0,0,16,-1,'',''),
(304062025,490919,100,1,0,0,16,-1,'',''),
(304062026,490920,100,1,0,0,16,-1,'',''),
(304062027,490920,100,1,0,0,16,-1,'',''),
(304062028,490921,100,1,0,0,16,-1,'',''),
(304062029,490921,100,1,0,0,16,-1,'','');

INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`path_when_zone_idle`,`_condition`,`cond_value`,`animation`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) VALUES
(304062000,304062000,'brellstemple',1,-40.0,180.0,5.75029993057251,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062001,304062001,'brellstemple',1,40.0,180.0,5.75029993057251,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062002,304062002,'brellstemple',1,0.0,95.0,10.079999923706055,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062003,304062003,'brellstemple',1,0.0,135.0,10.0802001953125,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062004,304062004,'brellstemple',1,0.0,225.0,6.750199794769287,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062005,304062005,'brellstemple',1,0.0,260.0,12.849300384521484,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062006,304062006,'brellstemple',1,-430.0,570.0,-13.25,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062007,304062007,'brellstemple',1,430.0,570.0,-13.25,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062008,304062008,'brellstemple',1,-285.0,875.0,-2.1538000106811523,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062009,304062009,'brellstemple',1,-290.0,960.0,0.75,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062010,304062010,'brellstemple',1,285.0,875.0,0.4772000014781952,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062011,304062011,'brellstemple',1,290.0,960.0,2.3062000274658203,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062012,304062012,'brellstemple',1,-300.0,1000.0,-1.0845999717712402,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062013,304062013,'brellstemple',1,0.0,1170.0,-3.9200000762939453,256.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062014,304062014,'brellstemple',1,0.0,775.0,30.079999923706055,256.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062015,304062015,'brellstemple',1,-12.0,666.0,25.08009910583496,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062016,304062016,'brellstemple',1,-75.0,500.0,18.559999465942383,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062017,304062017,'brellstemple',1,75.0,500.0,18.559999465942383,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062018,304062018,'brellstemple',1,-80.0,590.0,19.875,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062019,304062019,'brellstemple',1,80.0,590.0,19.875,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062020,304062020,'brellstemple',1,-220.0,680.0,17.0,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062021,304062021,'brellstemple',1,220.0,680.0,17.0,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062022,304062022,'brellstemple',1,-275.0,820.0,-0.5001000165939331,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062023,304062023,'brellstemple',1,275.0,820.0,-0.5001000165939331,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062024,304062024,'brellstemple',1,-315.0,910.0,1.0800000429153442,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062025,304062025,'brellstemple',1,315.0,910.0,3.1710000038146973,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062026,304062026,'brellstemple',1,-260.0,975.0,1.0800000429153442,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062027,304062027,'brellstemple',1,260.0,975.0,2.6610000133514404,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062028,304062028,'brellstemple',1,-300.0,935.0,-0.5,0.0,21601,0,0,0,0,1,0,16,-1,'',''),
(304062029,304062029,'brellstemple',1,300.0,935.0,0.018799999728798866,0.0,21601,0,0,0,0,1,0,16,-1,'','');

INSERT INTO `doors` (`id`,`doorid`,`zone`,`version`,`name`,`pos_y`,`pos_x`,`pos_z`,`heading`,`opentype`,`guild`,`lockpick`,`keyitem`,`nokeyring`,`triggerdoor`,`triggertype`,`disable_timer`,`doorisopen`,`door_param`,`dest_zone`,`dest_instance`,`dest_x`,`dest_y`,`dest_z`,`dest_heading`,`invert_state`,`incline`,`size`,`buffer`,`client_version_mask`,`is_ldon_door`,`close_timer_ms`,`dz_switch_id`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) VALUES
(304062000,1,'brellstemple',1,'OBJ_DOOR_BRELLS',283.3500061035156,0.0,12.7701997756958,384.0,77,0,32767,0,1,0,0,1,0,0,'NONE',0,0.0,0.0,0.0,0.0,0,0,85,0.0,4294967295,0,5000,0,16,-1,'',''),
(304062001,2,'brellstemple',1,'OBJ_DOOR_BRELLS',749.5,-236.0,11.770000457763672,332.8104248046875,77,0,32767,0,1,0,0,1,0,0,'NONE',0,0.0,0.0,0.0,0.0,0,0,85,0.0,4294967295,0,5000,0,16,-1,'',''),
(304062002,3,'brellstemple',1,'OBJ_DOOR_BRELLS',749.5,236.0,11.770000457763672,435.1895751953125,77,0,32767,0,1,0,0,1,0,0,'NONE',0,0.0,0.0,0.0,0.0,0,0,85,0.0,4294967295,0,5000,0,16,-1,'',''),
(304062003,4,'brellstemple',1,'OBJ_DOOR_BRELLS',1020.5499877929688,-251.1750030517578,-3.2300000190734863,412.5468444824219,77,0,32767,0,1,0,0,1,0,0,'NONE',0,0.0,0.0,0.0,0.0,0,0,85,0.0,4294967295,0,5000,0,16,-1,'',''),
(304062004,5,'brellstemple',1,'OBJ_DOOR_BRELLS',1020.5499877929688,251.1750030517578,-3.2300000190734863,355.4531555175781,77,0,32767,0,1,0,0,1,0,0,'NONE',0,0.0,0.0,0.0,0.0,0,0,85,0.0,4294967295,0,5000,0,16,-1,'',''),
(304062005,6,'brellstemple',1,'OBJ_DOOR_BRELLS',711.593994140625,0.0666700005531311,22.770000457763672,384.0,77,0,32767,47757,1,0,0,1,0,0,'NONE',0,0.0,0.0,0.0,0.0,0,0,100,0.0,4294967295,0,5000,0,16,-1,'','');

-- ---- Font door activation (preimage is asserted above and postimage below) ----
UPDATE `doors` SET `keyitem`=47759, `nokeyring`=1, `lockpick`=32767, `disable_timer`=0, `close_timer_ms`=30000 WHERE `id`=35650 AND `zone`='brellstemple' AND `version`=0 AND `doorid`=7 AND `keyitem`=0 AND `nokeyring`=0 AND `lockpick`=0 AND `disable_timer`=0 AND `close_timer_ms`=5000;

DROP TEMPORARY TABLE IF EXISTS `_v595_post`;
CREATE TEMPORARY TABLE `_v595_post` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v595_post` VALUES (((SELECT COUNT(*) FROM tasks WHERE id IN (920167,920168,920169,920170) AND enabled=1) = 4
  AND (SELECT COUNT(*) FROM tasks WHERE id IN (920167,920168,920169,920170) AND min_players=1) = 4
  AND (SELECT COUNT(*) FROM task_activities WHERE taskid IN (920167,920168,920169,920170)) = 31
  AND (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id=920170 AND min_players=1 AND max_players=6 AND zone_id=490 AND zone_version=1 AND BINARY name='Fire in the Hole') = 1
  AND (SELECT COUNT(*) FROM rewards WHERE reward_id IN (3839201671,3839201681,3839201691,3839201701,3839201702,3839201703,3839201704,3839201705,3839201706) AND enabled=1) = 9
  AND (SELECT COUNT(*) FROM reward_sets WHERE reward_set_id IN (920167,920168,920169,920170) AND enabled=1) = 4
  AND (SELECT COUNT(*) FROM reward_sources WHERE reward_set_id IN (920167,920168,920169,920170) AND enabled=1) = 4
  AND (SELECT COUNT(*) FROM reward_options WHERE reward_set_id IN (920167,920168,920169,920170) AND enabled=1) = 9
  AND (SELECT COUNT(*) FROM reward_option_entries WHERE reward_set_id IN (920167,920168,920169,920170)) = 9
  AND (SELECT COUNT(*) FROM loottable WHERE id BETWEEN 304062000 AND 304062012) = 13
  AND (SELECT COUNT(*) FROM lootdrop WHERE id BETWEEN 304062000 AND 304062012) = 13
)UF595_5";
  s += R"UF595_6(  AND (SELECT COUNT(*) FROM loottable_entries WHERE loottable_id BETWEEN 304062000 AND 304062012) = 13
  AND (SELECT COUNT(*) FROM lootdrop_entries WHERE lootdrop_id BETWEEN 304062000 AND 304062012) = 23
  AND (SELECT COUNT(*) FROM npc_types WHERE id BETWEEN 490900 AND 490924) = 25
  AND (SELECT COUNT(*) FROM spawn2 WHERE id BETWEEN 304062000 AND 304062029) = 30
  AND (SELECT COUNT(*) FROM spawngroup WHERE id BETWEEN 304062000 AND 304062029) = 30
  AND (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID BETWEEN 304062000 AND 304062029) = 30
  AND (SELECT COUNT(*) FROM doors WHERE id BETWEEN 304062000 AND 304062005) = 6
  AND (SELECT COUNT(*) FROM doors WHERE id=35650 AND keyitem=47759 AND nokeyring=1 AND lockpick=32767 AND disable_timer=0 AND close_timer_ms=30000) = 1
  AND (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name IN ('rof2_fire_construct_death_receipts','rof2_fire_run_actions','rof2_fire_run_item_origins','fungal_item_operations')) = 4));
DROP TEMPORARY TABLE `_v595_post`;
)UF595_6";
  return s;
}();
