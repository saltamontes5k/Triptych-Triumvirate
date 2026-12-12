// Generated 2026-12-12 from utils/sql/20261212_por_wiring_v550.sql (keep in sync).
inline const std::string kPorWiringV550 = [] {
  std::string s;
  s += R"P550_0(-- v550 (2026-12-12) -- Phase 3: Prophecy of Ro wiring - owned-scene/custody schema
-- plus the four upstream task rows that have no live equivalent (staged disabled).
--
-- Source of truth: docs/upstream-content-port-plan.md Phase 3 (PoR wiring:
-- Deathknell / Tower / Tunare / group theater) and upstream
-- nightstalker6669/EQEmu-Database main @ 4ed48b873679f8d85ca8e73d9668fd601ced081c
-- ("Add the Void G PEQ release", 2026-12-11). Packages read:
--   migrations/por-group-theater/00-owned-scene-schema.sql        (por_group_scene_state)
--   migrations/por-group-theater/10-stage-por-catalog.sql         (tasks/rewards; dedupe below)
--   migrations/por-deathknell/00-DEATHKNELL-PROGRESSION-SCHEMA.sql (por_deathknell_raid_credit)
--   migrations/por-deathknell/10-requester-tasks.sql              (920344/920345)
--   migrations/por-tunare/00-TUNARE-CUSTODY.sql                   (4 por_tunare_* tables)
--   migrations/por-tunare/10-TUNARE-TASKS.sql                     (920346-920349)
--
-- WHAT THIS IS
--   * Six empty, additive custody/scene tables, byte-for-byte the upstream DDL
--     (upstream IF NOT EXISTS on por_group_scene_state is retained; the other five
--     are created unconditionally and the guard proves they do not exist yet).
--     Nothing reads or writes them in EQS: their C++ consumers (owned-scene step
--     machine, Deathknell raid-credit ledger, Tunare chalice custody) are NOT in
--     this tree and stay owed. They are ported empty so a later runtime port has
--     its schema already staged.
--   * Four task rows whose titles have no live equivalent, imported DISABLED
--     (enabled=0), with their 7 task_activities plus the reward branch the upstream
--     catalog attaches to three of them (3 reward_sets, 3 reward_sources, 34
--     reward_options, 34 rewards, 34 reward_option_entries).
--
-- TASK DEDUPE -- measured live by SELECT on 2026-12-12; all 29 upstream titles:
--   IMPORTED disabled (4)
--     920335 Saga Skin Translations, 920336 Ao's Chime, 920337 The Theater of Blood,
--     920345 Legendary Berserker Bones.
--     These four are the only upstream titles absent from live tasks. They are
--     ALSO already implemented by the live Lua PoR port (poknowledge/Grand_Librarian_
--     Maelin.lua, arcstone/369083.lua, arcstone/369011.lua), so they must stay
--     disabled until that overlap is reconciled; this file only stages the rows.
--   SKIPPED - exact title already live (23)
--     920300 Skylance: The Library        -> 3010   920301 Skylance: The Oubliette  -> 3011
--     920302 Skylance: The Laboratory     -> 3012   920303 Saga Skins               -> 3000
--     920304 Preparing Your New Skins     -> 3001   920305 Become the Vessel        -> 3002
--     920306 Samples of Corruption        -> 3013   920307 The Key to the Past      -> 3014
--     920308 The Burning Prince           -> 3015   920310 The Chalice of Life      -> 3017
--     920326 Bring Me the Head of a Giant!-> 303225 920327 Bring Me Their Skulls!   -> 303226
--     920328 Paws for Effect!             -> 303227 920329 Bring Me Their Heads!    -> 303228
--     920330 Eye Want Them Dead!          -> 303229 920331 Bring Me Their Paws!     -> 303230
--     920332 Drachnid Heads               -> 303231 920333 Take Their Tentacles!    -> 303232
--     920334 Axe Them No Questions!       -> 303233 920344 Entrance to Daosheen's Chamber -> 3379
--     920346 Investigating the Elddar     -> 3025   920347 Questioning the Priest   -> 3026
--     920349 The Corruption of Ro         -> 3398
--   SKIPPED - same quest already live under a different title (2), mapped, not imported
--     920309 Message to the Past          -> live 3016 Message from the Past (por_helper.lua task map)
--     920348 The Key to Corruption        -> live 3027 Key to Corruption
--
-- WHAT IS NOT IMPORTED (all of it recorded with file:line in
-- reference/phase3_por_diff.json)
--   * every owned-scene instance row in the four packages: zone versions 10-12/20-22
--     (ids 6300-6313), their cloned doors/spawn2/spawnentry/spawngroup rows, all DZ
--     templates (920300-920309, 920340-920343, 920350-920352), the scene NPC copies
--     (371960-371965, 375960, 376960-376965, 377960, 379940-379951, 381946-381981),
--     tower traps 304088072-304088095 and every loot id (304084xxx/304087xxx/
--     304088xxx/304090xxx). EQS replaced that owned-instance design with public-zone
--     Lua content: theatera v0 already carries the Watchers + Ayonae Ro; the live
--     raid NPCs 380018-380059 already drop through the very loottables 92185-92191;
--     1500000522/1500000523 carry the Tunare instance actors. Importing the upstream
--     instances would add a dead parallel design whose C++/quests do not exist here.
--   * migrations/por-deathknell/30-progression-loot.sql: non-additive. It DELETEs
--     live lootdrop_entries (108337/108343/108320/108960/108963/108966/108969/
--     108975/108978) and re-adds the same items; the live DB already has them.
--   * migrations/por-deathknell/daosheen-crystal-spirit.sql and
--     suchun-wall-targetability.sql, plus every UPDATE in the four packages (zone
--     min_status/min_level, npc stat preimages, doors, merchantlist, npc_faction,
--     task enable flips, loot chance): non-additive; listed in the diff JSON.
--   * por-tunare/30-TUNARE-TAKISH-GROUND-DOOR.sql: UPDATE of an existing door bound
--     to an existing zone_point; non-additive and preimage-dependent.
--   * achievements/achievement_criteria (por-tunare/10-TUNARE-TASKS.sql:63-71): no
--     achievement rows are inserted and nothing is enabled.
--   * recipes 30752100/30752101 (por-group-theater catalog) and 304090000
--     (por-tunare tasks): superseded by live content - 991001 "Sealed Runed Silver
--     Box" already performs the 10x 84156 -> 84158 combine; Maelin summons the two
--     saga volumes (poknowledge/Grand_Librarian_Maelin.lua:146-156); 378059.lua:47
--     summons the Restored Figurine of Ro. Not imported to avoid a second path.
--   * rule_values, level/AA/merc rows, min_expansion/min_status changes: none
--     appear in these packages and none are touched.
--
-- COLLISION RESOLUTION: every owned id was measured FREE in live peq before
-- authoring (see reference/phase3_por_diff.json "measurements"): tasks
-- 920300-920349 = 0 rows, reward sets/rewards 920300-920352/3842000000-3842001279
-- = 0 rows, por_* tables = 0, and the 34 reward item ids = 34/34 present.
-- Published ids are kept; nothing is renumbered.
--
-- FAIL-CLOSED: a temporary CHECK guard asserts the schema, the free-id preimage,
-- the dedupe preimage and the reward item preimage before any write; a second
-- temporary CHECK table asserts the exact post-insert image. Any failure aborts
-- before the version is stamped. The DDL half is one-shot by design: if a
-- post-insert step ever fails, run the rollback twin first, then re-run.
--
-- Authored read-only against live peq (db_version.custom_version measured 544,
-- gate CUSTOM_BINARY_DATABASE_VERSION 545; the v545 payload is present but its
-- stamp was not advanced). NOT APPLIED by the authoring session.
-- Rollback: utils/sql/20261212_por_wiring_v550_rollback.sql
-- Diff/manifest: reference/phase3_por_diff.json

SET NAMES utf8mb4;

-- ============================================================================
-- Guard: fail closed unless the schema, the free ids and the dedupe preimage are
-- exactly what this batch was authored against. No foreign row may exist in any
-- owned range.
-- ============================================================================
DROP TEMPORARY TABLE IF EXISTS `_phase3_por_v550_guard`;
CREATE TEMPORARY TABLE `_phase3_por_v550_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_phase3_por_v550_guard` VALUES ((
	(SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE()
	   AND table_name IN ('tasks','task_activities','reward_sets','reward_sources','reward_options',
	     'rewards','reward_option_entries','items')) = 8
	AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
	   AND ((table_name='tasks' AND column_name IN ('enabled','reward_method','dz_template_id'))
	     OR (table_name='reward_sets' AND column_name IN ('enabled','title'))
	     OR (table_name='reward_sources' AND column_name IN ('enabled','source_type','source_id'))
	     OR (table_name='reward_options' AND column_name IN ('enabled','label','class_mask'))
	     OR (table_name='rewards' AND column_name IN ('enabled','reward_data_id'))
	     OR (table_name='reward_option_entries' AND column_name='reward_id'))) = 14
	AND (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE()
	   AND table_name IN ('por_group_scene_state','por_deathknell_raid_credit',
	     'por_tunare_chalice_sources','por_tunare_exchange_receipts','por_tunare_orgaf',
	     'por_tunare_reward_chests')) = 0
	AND (SELECT COUNT(*) FROM `tasks` WHERE id BETWEEN 920300 AND 920349) = 0
	AND (SELECT COUNT(*) FROM `task_activities` WHERE taskid BETWEEN 920300 AND 920349) = 0
	AND (SELECT COUNT(*) FROM `tasks` WHERE title IN ('Saga Skin Translations','Ao''s Chime','The Theater of Blood','Legendary Berserker Bones')) = 0
	AND (SELECT COUNT(*) FROM `reward_sets` WHERE reward_set_id IN (920335,920336,920337)) = 0
	AND (SELECT COUNT(*) FROM `reward_sources` WHERE reward_set_id IN (920335,920336,920337)) = 0
	AND (SELECT COUNT(*) FROM `reward_options` WHERE reward_set_id IN (920335,920336,920337)) = 0
	AND (SELECT COUNT(*) FROM `reward_option_entries` WHERE reward_set_id IN (920335,920336,920337)) = 0
	AND (SELECT COUNT(*) FROM `rewards` WHERE reward_id BETWEEN 3842001121 AND 3842001185) = 0
	AND (SELECT COUNT(*) FROM `items` WHERE id IN (77980,77981,77982,77983,77984,77985,77986,77987,77988,77989,77990,77991,77992,77993,77994,77995,77996,77997,77999,78000,78002,78003,78005,78006,78008,78009,78011,78012,78014,78015,78017,78018,84159,84163)) = 34
	-- dedupe preimage: the 23 exact-title live equivalents and the two renamed ones still exist
	AND (SELECT COUNT(*) FROM `tasks` WHERE
	     (id=3010 AND title='Skylance: The Library') OR (id=3011 AND title='Skylance: The Oubliette')
	  OR (id=3012 AND title='Skylance: The Laboratory') OR (id=3000 AND title='Saga Skins')
	  OR (id=3001 AND title='Preparing Your New Skins') OR (id=3002 AND title='Become the Vessel')
	  OR (id=3013 AND title='Samples of Corruption') OR (id=3014 AND title='The Key to the Past')
	  OR (id=3015 AND title='The Burning Prince') OR (id=3017 AND title='The Chalice of Life')
	  OR (id=303225 AND title='Bring Me the Head of a Giant!') OR (id=303226 AND title='Bring Me Their Skulls!')
	  OR (id=303227 AND title='Paws for Effect!') OR (id=303228 AND title='Bring Me Their Heads!')
	  OR (id=303229 AND title='Eye Want Them Dead!') OR (id=303230 AND title='Bring Me Their Paws!')
	  OR (id=303231 AND title='Drachnid Heads') OR (id=303232 AND title='Take Their Tentacles!')
)P550_0";
  s += R"P550_1(	  OR (id=303233 AND title='Axe Them No Questions!') OR (id=3379 AND title='Entrance to Daosheen''s Chamber')
	  OR (id=3025 AND title='Investigating the Elddar') OR (id=3026 AND title='Questioning the Priest')
	  OR (id=3398 AND title='The Corruption of Ro') OR (id=3016 AND title='Message from the Past')
	  OR (id=3027 AND title='Key to Corruption')) = 25
));
DROP TEMPORARY TABLE `_phase3_por_v550_guard`;

-- ============================================================================
-- Owned-scene / custody schema (exact upstream DDL, all empty)
-- ============================================================================
-- migrations/por-group-theater/00-owned-scene-schema.sql:1-17
CREATE TABLE IF NOT EXISTS por_group_scene_state (
    shared_task_id BIGINT UNSIGNED NOT NULL,
    task_id INT UNSIGNED NOT NULL,
    instance_id INT UNSIGNED NOT NULL,
    anchor_id INT UNSIGNED NOT NULL DEFAULT 0,
    character_id INT UNSIGNED NOT NULL,
    scene_step TINYINT UNSIGNED NOT NULL,
    PRIMARY KEY (shared_task_id, task_id, instance_id, anchor_id),
    CONSTRAINT por_group_scene_positive CHECK (
        shared_task_id > 0 AND instance_id > 0 AND character_id > 0
    ),
    CONSTRAINT por_group_scene_domain CHECK (
        (task_id = 920301 AND anchor_id = 0 AND scene_step = 1) OR
        (task_id = 920302 AND anchor_id = 0 AND scene_step BETWEEN 0 AND 9) OR
        (task_id = 920306 AND anchor_id BETWEEN 304081536 AND 304082047 AND scene_step = 1)
    )
) ENGINE=InnoDB;

-- migrations/por-deathknell/00-DEATHKNELL-PROGRESSION-SCHEMA.sql:1-10
CREATE TABLE por_deathknell_raid_credit (
    dz_uuid CHAR(36) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    stage VARCHAR(16) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    character_id INT UNSIGNED NOT NULL,
    instance_id INT UNSIGNED NOT NULL,
    input_guid BIGINT UNSIGNED NULL,
    output_guid BIGINT UNSIGNED NULL,
    PRIMARY KEY (dz_uuid, stage, character_id),
    KEY character_stage (character_id, stage)
) ENGINE=InnoDB;

-- migrations/por-tunare/00-TUNARE-CUSTODY.sql:1-44
CREATE TABLE por_tunare_chalice_sources (
    source_key CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    shared_task_id BIGINT NOT NULL,
    dynamic_zone_id INT UNSIGNED NOT NULL,
    dz_uuid CHAR(36) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    instance_id INT UNSIGNED NOT NULL,
    character_id INT UNSIGNED NOT NULL,
    npc_type_id INT UNSIGNED NOT NULL,
    corpse_loot_slot INT UNSIGNED NOT NULL,
    item_guid BIGINT UNSIGNED NOT NULL,
    created_at BIGINT UNSIGNED NOT NULL,
    PRIMARY KEY (source_key),
    UNIQUE KEY guardian_run (shared_task_id)
) ENGINE=InnoDB;

CREATE TABLE por_tunare_exchange_receipts (
    character_id INT UNSIGNED NOT NULL,
    source_key CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    request_key CHAR(32) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    output_guid BIGINT UNSIGNED NOT NULL,
    created_at BIGINT UNSIGNED NOT NULL,
    PRIMARY KEY (character_id),
    UNIQUE KEY source_receipt (source_key),
    UNIQUE KEY give_receipt (request_key)
) ENGINE=InnoDB;

CREATE TABLE por_tunare_orgaf (
    spawn_id INT UNSIGNED NOT NULL,
    shared_task_id BIGINT UNSIGNED NOT NULL,
    character_id INT UNSIGNED NOT NULL,
    fight_at BIGINT UNSIGNED NOT NULL,
    state TINYINT UNSIGNED NOT NULL DEFAULT 0,
    dead_at BIGINT UNSIGNED DEFAULT NULL,
    PRIMARY KEY (spawn_id),
    UNIQUE KEY key_task_run (shared_task_id)
) ENGINE=InnoDB;

CREATE TABLE por_tunare_reward_chests (
    shared_task_id BIGINT NOT NULL,
    character_id INT UNSIGNED NOT NULL,
    task_id INT UNSIGNED NOT NULL,
    created_at BIGINT UNSIGNED NOT NULL,
    PRIMARY KEY (shared_task_id)
) ENGINE=InnoDB;

-- ============================================================================
-- Task rows with no live equivalent, imported DISABLED (enabled=0).
-- Source rows:
--   920335-920337  migrations/por-group-theater/10-stage-por-catalog.sql:40-42
--   920345         migrations/por-deathknell/10-requester-tasks.sql:5
-- reward_method=3 on the three group tasks is the upstream post-state
-- (10-stage-por-catalog.sql:1177); the 20-enable-por-catalog.sql enable flips are
-- NOT applied, so all four stay enabled=0.
-- ============================================================================
INSERT INTO `tasks`
	(id,type,title,description,duration,min_level,min_players,max_players,
	 repeatable,dz_template_id,enabled,replay_timer_seconds,reward_method)
VALUES
	(920335,2,'Saga Skin Translations','Deliver both translation volumes to Maelin.',0,1,1,1,0,0,0,0,3),
	(920336,2,'Ao''s Chime','Allow Ao to clean the Tarnished Chime.',0,1,1,1,0,0,0,0,3),
	(920337,2,'The Theater of Blood','Present the enchanted chime to Arch Mage Galsin.',0,70,1,1,0,0,0,0,3);

INSERT INTO `tasks`
	(id,type,title,description,reward_text,reward_id_list,reward_method,repeatable,enabled)
VALUES
	(920345,0,'Legendary Berserker Bones','Bring Maelin the three distinct Legendary Berserker Bones while carrying your Enraged Flesh Charm.','','',0,0,0);

-- ============================================================================
-- Activities (7 rows): group catalog lines 80-83, requester tasks lines 13-15.
-- ============================================================================
INSERT INTO `task_activities`
	(taskid,activityid,step,activitytype,goalmethod,goalcount,description_override,
	 npc_match_list,item_id_list,zones,zone_version)
VALUES
	(920335,0,0,1,2,1,'Give this volume to Maelin','202125','88087','202',0),
	(920335,1,0,1,2,1,'Give this volume to Maelin','202125','88089','202',0),
	(920336,0,0,1,2,1,'Give Ao the Tarnished Chime','369083','36144','369',0),
	(920337,0,0,1,2,1,'Present the enchanted chime to Galsin','369011','84162','369',0);

INSERT INTO `task_activities`
	(taskid,activityid,step,activitytype,goalmethod,goalcount,description_override,zones,zone_version)
VALUES
	(920345,0,0,0,2,1,'Give Maelin the bone from Titanothon','202',0),
	(920345,1,0,0,2,1,'Give Maelin the bone from a Devastation commander','202',0),
	(920345,2,0,0,2,1,'Give Maelin the bone from a Sverag boss','202',0);

-- ============================================================================
-- Reward branch for the three group tasks, exactly as the upstream catalog
-- stages it (labels/descriptions are the live item names, as upstream selects).
-- reward_sets/reward_sources: 10-stage-por-catalog.sql:154-170
-- reward_options:            10-stage-por-catalog.sql:506-572
-- rewards:                   10-stage-por-catalog.sql:908-974
-- reward_option_entries:     10-stage-por-catalog.sql:1143-1176
-- ============================================================================
INSERT INTO `reward_sets` (reward_set_id,title,enabled) VALUES
	(920335,'Saga Skin Translations',1),
	(920336,'Ao''s Chime',1),
	(920337,'The Theater of Blood',1);

INSERT INTO `reward_sources` (source_type,source_id,reward_set_id,enabled) VALUES
	(2,920335,920335,1),
	(2,920336,920336,1),
	(2,920337,920337,1);

INSERT INTO `reward_options` (reward_set_id,option_id,sequence,label,common_to_all,flags,enabled,class_mask)
SELECT 920335,1,1,name,1,0,1,1 FROM items WHERE id=77980
UNION ALL
SELECT 920335,2,2,name,1,0,1,2 FROM items WHERE id=77996
UNION ALL
SELECT 920335,3,3,name,1,0,1,4 FROM items WHERE id=77988
UNION ALL
SELECT 920335,4,4,name,1,0,1,8 FROM items WHERE id=77994
UNION ALL
SELECT 920335,5,5,name,1,0,1,16 FROM items WHERE id=77990
UNION ALL
SELECT 920335,6,6,name,1,0,1,32 FROM items WHERE id=77999
UNION ALL
SELECT 920335,7,7,name,1,0,1,64 FROM items WHERE id=77984
UNION ALL
SELECT 920335,8,8,name,1,0,1,128 FROM items WHERE id=77992
UNION ALL
SELECT 920335,9,9,name,1,0,1,256 FROM items WHERE id=77982
UNION ALL
SELECT 920335,10,10,name,1,0,1,512 FROM items WHERE id=78002
UNION ALL
SELECT 920335,11,11,name,1,0,1,1024 FROM items WHERE id=78014
UNION ALL
SELECT 920335,12,12,name,1,0,1,2048 FROM items WHERE id=78008
UNION ALL
SELECT 920335,13,13,name,1,0,1,4096 FROM items WHERE id=78011
UNION ALL
SELECT 920335,14,14,name,1,0,1,8192 FROM items WHERE id=78005
UNION ALL
SELECT 920335,15,15,name,1,0,1,16384 FROM items WHERE id=78017
UNION ALL
SELECT 920335,16,16,name,1,0,1,32768 FROM items WHERE id=77986
UNION ALL
SELECT 920336,1,1,name,1,0,1,65535 FROM items WHERE id=84159
UNION ALL
SELECT 920336,2,2,name,1,0,1,1 FROM items WHERE id=77981
UNION ALL
SELECT 920336,3,3,name,1,0,1,2 FROM items WHERE id=77997
UNION ALL
SELECT 920336,4,4,name,1,0,1,4 FROM items WHERE id=77989
UNION ALL
SELECT 920336,5,5,name,1,0,1,8 FROM items WHERE id=77995
UNION ALL
SELECT 920336,6,6,name,1,0,1,16 FROM items WHERE id=77991
UNION ALL
SELECT 920336,7,7,name,1,0,1,32 FROM items WHERE id=78000
UNION ALL
SELECT 920336,8,8,name,1,0,1,64 FROM items WHERE id=77985
UNION ALL
SELECT 920336,9,9,name,1,0,1,128 FROM items WHERE id=77993
UNION ALL
SELECT 920336,10,10,name,1,0,1,256 FROM items WHERE id=77983
UNION ALL
SELECT 920336,11,11,name,1,0,1,512 FROM items WHERE id=78003
UNION ALL
SELECT 920336,12,12,name,1,0,1,1024 FROM items WHERE id=78015
UNION ALL
SELECT 920336,13,13,name,1,0,1,2048 FROM items WHERE id=78009
UNION ALL
SELECT 920336,14,14,name,1,0,1,4096 FROM items WHERE id=78012
UNION ALL
SELECT 920336,15,15,name,1,0,1,8192 FROM items WHERE id=78006
UNION ALL
SELECT 920336,16,16,name,1,0,1,16384 FROM items WHERE id=78018
UNION ALL
SELECT 920336,17,17,name,1,0,1,32768 FROM items WHERE id=77987
UNION ALL
SELECT 920337,1,1,name,1,0,1,65535 FROM items WHERE id=84163;

INSERT INTO `rewards` (reward_id,reward_type,reward_data_id,amount,description,enabled)
SELECT 3842001121,0,id,1,name,1 FROM items WHERE id=77980
UNION ALL
SELECT 3842001122,0,id,1,name,1 FROM items WHERE id=77996
UNION ALL
SELECT 3842001123,0,id,1,name,1 FROM items WHERE id=77988
UNION ALL
SELECT 3842001124,0,id,1,name,1 FROM items WHERE id=77994
UNION ALL
SELECT 3842001125,0,id,1,name,1 FROM items WHERE id=77990
UNION ALL
SELECT 3842001126,0,id,1,name,1 FROM items WHERE id=77999
UNION ALL
SELECT 3842001127,0,id,1,name,1 FROM items WHERE id=77984
UNION ALL
SELECT 3842001128,0,id,1,name,1 FROM items WHERE id=77992
UNION ALL
SELECT 3842001129,0,id,1,name,1 FROM items WHERE id=77982
UNION ALL
SELECT 3842001130,0,id,1,name,1 FROM items WHERE id=78002
UNION ALL
SELECT 3842001131,0,id,1,name,1 FROM items WHERE id=78014
UNION ALL
SELECT 3842001132,0,id,1,name,1 FROM items WHERE id=78008
UNION ALL
SELECT 3842001133,0,id,1,name,1 FROM items WHERE id=78011
UNION ALL
SELECT 3842001134,0,id,1,name,1 FROM items WHERE id=78005
UNION ALL
SELECT 3842001135,0,id,1,name,1 FROM items WHERE id=78017
UNION ALL
SELECT 3842001136,0,id,1,name,1 FROM items WHERE id=77986
UNION ALL
SELECT 3842001153,0,id,1,name,1 FROM items WHERE id=84159
UNION ALL
SELECT 3842001154,0,id,1,name,1 FROM items WHERE id=77981
UNION ALL
SELECT 3842001155,0,id,1,name,1 FROM items WHERE id=77997
UNION ALL
SELECT 3842001156,0,id,1,name,1 FROM items WHERE id=77989
UNION ALL
)P550_1";
  s += R"P550_2(SELECT 3842001157,0,id,1,name,1 FROM items WHERE id=77995
UNION ALL
SELECT 3842001158,0,id,1,name,1 FROM items WHERE id=77991
UNION ALL
SELECT 3842001159,0,id,1,name,1 FROM items WHERE id=78000
UNION ALL
SELECT 3842001160,0,id,1,name,1 FROM items WHERE id=77985
UNION ALL
SELECT 3842001161,0,id,1,name,1 FROM items WHERE id=77993
UNION ALL
SELECT 3842001162,0,id,1,name,1 FROM items WHERE id=77983
UNION ALL
SELECT 3842001163,0,id,1,name,1 FROM items WHERE id=78003
UNION ALL
SELECT 3842001164,0,id,1,name,1 FROM items WHERE id=78015
UNION ALL
SELECT 3842001165,0,id,1,name,1 FROM items WHERE id=78009
UNION ALL
SELECT 3842001166,0,id,1,name,1 FROM items WHERE id=78012
UNION ALL
SELECT 3842001167,0,id,1,name,1 FROM items WHERE id=78006
UNION ALL
SELECT 3842001168,0,id,1,name,1 FROM items WHERE id=78018
UNION ALL
SELECT 3842001169,0,id,1,name,1 FROM items WHERE id=77987
UNION ALL
SELECT 3842001185,0,id,1,name,1 FROM items WHERE id=84163;

INSERT INTO `reward_option_entries` (reward_set_id,option_id,sequence,reward_id) VALUES
	(920335,1,1,3842001121),
	(920335,2,2,3842001122),
	(920335,3,3,3842001123),
	(920335,4,4,3842001124),
	(920335,5,5,3842001125),
	(920335,6,6,3842001126),
	(920335,7,7,3842001127),
	(920335,8,8,3842001128),
	(920335,9,9,3842001129),
	(920335,10,10,3842001130),
	(920335,11,11,3842001131),
	(920335,12,12,3842001132),
	(920335,13,13,3842001133),
	(920335,14,14,3842001134),
	(920335,15,15,3842001135),
	(920335,16,16,3842001136),
	(920336,1,1,3842001153),
	(920336,2,2,3842001154),
	(920336,3,3,3842001155),
	(920336,4,4,3842001156),
	(920336,5,5,3842001157),
	(920336,6,6,3842001158),
	(920336,7,7,3842001159),
	(920336,8,8,3842001160),
	(920336,9,9,3842001161),
	(920336,10,10,3842001162),
	(920336,11,11,3842001163),
	(920336,12,12,3842001164),
	(920336,13,13,3842001165),
	(920336,14,14,3842001166),
	(920336,15,15,3842001167),
	(920336,16,16,3842001168),
	(920336,17,17,3842001169),
	(920337,1,1,3842001185);

-- ============================================================================
-- Post-insert fail-closed verification: exact counts, exact shape, no orphan
-- reward rows, custody tables still empty.
-- ============================================================================
DROP TEMPORARY TABLE IF EXISTS `_phase3_por_v550_verify`;
CREATE TEMPORARY TABLE `_phase3_por_v550_verify`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_phase3_por_v550_verify` VALUES ((
	-- six custody/scene tables exist with the expected column count
	(SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE()
	   AND table_name IN ('por_group_scene_state','por_deathknell_raid_credit',
	     'por_tunare_chalice_sources','por_tunare_exchange_receipts','por_tunare_orgaf',
	     'por_tunare_reward_chests')) = 6
	AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
	   AND table_name='por_group_scene_state') = 6
	AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
	   AND table_name='por_deathknell_raid_credit') = 6
	AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
	   AND table_name='por_tunare_chalice_sources') = 10
	AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
	   AND table_name='por_tunare_exchange_receipts') = 5
	AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
	   AND table_name='por_tunare_orgaf') = 6
	AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
	   AND table_name='por_tunare_reward_chests') = 4
	-- all six stay empty
	AND (SELECT COUNT(*) FROM `por_group_scene_state`) = 0
	AND (SELECT COUNT(*) FROM `por_deathknell_raid_credit`) = 0
	AND (SELECT COUNT(*) FROM `por_tunare_chalice_sources`) = 0
	AND (SELECT COUNT(*) FROM `por_tunare_exchange_receipts`) = 0
	AND (SELECT COUNT(*) FROM `por_tunare_orgaf`) = 0
	AND (SELECT COUNT(*) FROM `por_tunare_reward_chests`) = 0
	-- four tasks, all disabled, group reward_method=3, 920345 reward_method=0
	AND (SELECT COUNT(*) FROM `tasks` WHERE id IN (920335,920336,920337,920345) AND enabled=0) = 4
	AND (SELECT COUNT(*) FROM `tasks` WHERE id IN (920335,920336,920337) AND reward_method=3) = 3
	AND (SELECT COUNT(*) FROM `tasks` WHERE id=920345 AND reward_method=0) = 1
	AND (SELECT COUNT(*) FROM `tasks` WHERE id BETWEEN 920300 AND 920349) = 4
	AND (SELECT COUNT(*) FROM `task_activities` WHERE taskid IN (920335,920336,920337,920345)) = 7
	AND (SELECT COUNT(*) FROM `task_activities` WHERE
	     (taskid=920335 AND activityid IN (0,1)) OR (taskid=920336 AND activityid=0)
	  OR (taskid=920337 AND activityid=0) OR (taskid=920345 AND activityid IN (0,1,2))) = 7
	-- reward chain counts
	AND (SELECT COUNT(*) FROM `reward_sets` WHERE reward_set_id IN (920335,920336,920337)) = 3
	AND (SELECT COUNT(*) FROM `reward_sources` WHERE reward_set_id IN (920335,920336,920337)) = 3
	AND (SELECT COUNT(*) FROM `reward_options` WHERE reward_set_id IN (920335,920336,920337)) = 34
	AND (SELECT COUNT(*) FROM `rewards` WHERE reward_id IN (3842001121,3842001122,3842001123,3842001124,3842001125,3842001126,3842001127,3842001128,3842001129,3842001130,3842001131,3842001132,3842001133,3842001134,3842001135,3842001136,3842001153,3842001154,3842001155,3842001156,3842001157,3842001158,3842001159,3842001160,3842001161,3842001162,3842001163,3842001164,3842001165,3842001166,3842001167,3842001168,3842001169,3842001185)) = 34
	AND (SELECT COUNT(*) FROM `reward_option_entries` WHERE reward_set_id IN (920335,920336,920337)) = 34
	-- enabled flags are exactly the upstream staging values
	AND (SELECT COUNT(*) FROM `reward_sets` WHERE reward_set_id IN (920335,920336,920337) AND enabled=1) = 3
	AND (SELECT COUNT(*) FROM `reward_sources` WHERE reward_set_id IN (920335,920336,920337) AND enabled=1) = 3
	AND (SELECT COUNT(*) FROM `reward_options` WHERE reward_set_id IN (920335,920336,920337) AND enabled=1) = 34
	AND (SELECT COUNT(*) FROM `rewards` WHERE reward_id IN (3842001121,3842001122,3842001123,3842001124,3842001125,3842001126,3842001127,3842001128,3842001129,3842001130,3842001131,3842001132,3842001133,3842001134,3842001135,3842001136,3842001153,3842001154,3842001155,3842001156,3842001157,3842001158,3842001159,3842001160,3842001161,3842001162,3842001163,3842001164,3842001165,3842001166,3842001167,3842001168,3842001169,3842001185) AND enabled=1) = 34
	-- every option has an entry, every entry has a reward, every reward an item
	AND (SELECT COUNT(*) FROM `reward_options` ro WHERE ro.reward_set_id IN (920335,920336,920337)
	   AND NOT EXISTS (SELECT 1 FROM `reward_option_entries` e
	      WHERE e.reward_set_id=ro.reward_set_id AND e.option_id=ro.option_id)) = 0
	AND (SELECT COUNT(*) FROM `reward_option_entries` e WHERE e.reward_set_id IN (920335,920336,920337)
	   AND NOT EXISTS (SELECT 1 FROM `rewards` r WHERE r.reward_id=e.reward_id)) = 0
	AND (SELECT COUNT(*) FROM `rewards` r WHERE r.reward_id IN (3842001121,3842001122,3842001123,3842001124,3842001125,3842001126,3842001127,3842001128,3842001129,3842001130,3842001131,3842001132,3842001133,3842001134,3842001135,3842001136,3842001153,3842001154,3842001155,3842001156,3842001157,3842001158,3842001159,3842001160,3842001161,3842001162,3842001163,3842001164,3842001165,3842001166,3842001167,3842001168,3842001169,3842001185)
	   AND NOT EXISTS (SELECT 1 FROM `items` i WHERE i.id=r.reward_data_id)) = 0
	AND (SELECT COUNT(*) FROM `reward_sources` s WHERE s.reward_set_id IN (920335,920336,920337)
	   AND s.source_type=2 AND s.source_id=s.reward_set_id) = 3
	-- class masks: each class bit once per set (upstream branch shape)
	AND (SELECT SUM(class_mask) FROM `reward_options` WHERE reward_set_id=920335) = 65535
	AND (SELECT SUM(class_mask) FROM `reward_options` WHERE reward_set_id=920336) = 131070
	AND (SELECT SUM(class_mask) FROM `reward_options` WHERE reward_set_id=920337) = 65535
));
DROP TEMPORARY TABLE `_phase3_por_v550_verify`;

)P550_2";
  return s;
}();
