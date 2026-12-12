// Generated 2026-12-12 from utils/sql/20261212_latent_rof2_missions_v547.sql (keep in sync).
inline const std::string kLatentRof2MissionsV547 = [] {
  std::string s;
  s += R"L547_0(-- v547 (2026-12-12) -- Phase 4: latent (dormant) import of the post-85 RoF2 mission packs.
--
-- Source of truth: docs/upstream-content-port-plan.md Phase 4 (latent import) and
-- upstream nightstalker6669/EQEmu-Database main @ 4ed48b87, migrations:
--   rof2-breeding-ancients/BREEDING-ANCIENTS.sql   rof2-zalikor/ZALIKOR.sql
--   rof2-rivervale/RIVERVALE.sql                   rof2-xorbb-hero/XORBB-HERO.sql
--   rof2-evantil/EVANTIL.sql                       rof2-grelleths-palace/GRELLETH.sql
--   rof2-chapterhouse-of-the-fallen/CHAPTERHOUSE.sql
--
-- WHAT THIS IS: the seven post-85 RoF mission/raid packs, imported INERT. Their zones,
-- actors and spawns live in zone versions 21/22/23, which a normal (version 0) boot never
-- loads. On top of that every task is forced enabled=0 and every reward row that has an
-- enabled column is forced enabled=0, so even a GM-forced instance has nothing offerable.
-- No era rule, min_status/min_expansion/content_flags, level cap, AA, merc or quest script
-- is touched. Nothing here becomes reachable in normal play.
--
-- IMPORTED (rows): zone 11 (versions 21/22/23), dynamic_zone_templates 11 (920400-920410),
-- npc_types 60, spawngroup 59, spawn2 59, spawnentry 59, loottable 13, lootdrop 24,
-- loottable_entries 24, lootdrop_entries 147, tasks 30, task_activities 158,
-- reward_sets 3, reward_sources 3, reward_options 3, rewards 6, reward_option_entries 6.
-- NOT imported: achievements (existing rows only; their enable UPDATEs are stripped),
-- achievement_criteria (27 upstream rows skipped), npc_spells/grids/doors/zone_points
-- (upstream packages contain none), rule_values / zone gating / level / merc / AA (none).
--
-- TRANSFORMS (applied by the generator, verified by the post-insert block):
--   * tasks.enabled 1 -> 0 on all 30 rows.
--   * reward_sets/reward_sources/reward_options/rewards enabled 1 -> 0.
--     (reward_option_entries has no enabled column in either lineage; parents are disabled.)
--   * 12 mission-chest npc_types rows are derived from upstream template chains that live
--     outside these seven packages; the resolved 40 columns are literalised here and the
--     remaining npc_types columns take our live defaults (defaulted columns are never
--     authored by the upstream chain either). Named sources are recorded in
--     reference/phase4_latent_import_manifest.json.
--   * zone/npc rows were materialised against live peq base rows (same row ids as upstream:
--     beastdomain 5869, breedinggrounds 5886, chapterhouse 5887, eviltree 5890,
--     grelleth 5891, xorbb 5894), so min_status/min_expansion/content_flags are bit-identical
--     to the live public rows. The only zone fields that differ from base are id, version,
--     long_name, safe_x/safe_y/safe_z/safe_heading and min_level (asserted below).
--   * EXCLUDED: the EVANTIL base-world spawn (spawn2 304102441 beastdomain version 0,
--     spawngroup 304102430, spawnentry 304102430 -> npc 728985). NPC 728985 (#Yioan) is
--     kept as a latent npc_types row but never spawned; the flip-later checklist re-adds the
--     base-zone requester spawn.
--
-- COLLISION RESOLUTION: every owned id block was measured FREE in live peq before authoring
-- (zone/spawngroup/spawn2/npc/loottable/lootdrop/task/dz/reward ranges = 0 occupied rows) and
-- there is no live task-title collision. No renumbering was needed; the published ids are kept.
-- A future conflict fails the guard instead of overwriting foreign rows.
--
-- This file is the twin of the proposed v547 manifest entry. It is idempotent: a delete-by-id
-- block scoped to the owned id lists runs first, then plain exact-column INSERTs, then a
-- fail-closed post-insert verification block. Re-running against an already-applied DB is safe.
-- Rollback: 20261212_latent_rof2_missions_v547_rollback.sql
--
-- Authored read-only against live peq (db_version.custom_version measured 544, gate
-- CUSTOM_BINARY_DATABASE_VERSION 545, v545 content present via out-of-band apply).
-- NOT APPLIED by the authoring session.

SET NAMES utf8mb4;

-- ============================================================================
-- Guard: fail closed unless the schema and the exact live preimage are what this
-- batch was written against. Every id check allows either "absent" (first run) or
-- "exactly our rows" (re-run), and rejects any foreign row inside the owned ids.
-- ============================================================================
DROP TEMPORARY TABLE IF EXISTS `_phase4_latent_v547_guard`;
CREATE TEMPORARY TABLE `_phase4_latent_v547_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_phase4_latent_v547_guard` VALUES ((
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE()
     AND table_name IN ('zone','dynamic_zone_templates','npc_types','spawngroup','spawn2','spawnentry',
       'loottable','lootdrop','loottable_entries','lootdrop_entries','tasks','task_activities',
       'reward_sets','reward_sources','reward_options','rewards','reward_option_entries','items',
       'achievements','achievement_criteria')) = 20
  AND   (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
     AND ((table_name='tasks' AND column_name='enabled') OR (table_name='tasks' AND column_name='reward_method')
       OR (table_name='tasks' AND column_name='dz_template_id') OR (table_name='tasks' AND column_name='replay_timer_group')
       OR (table_name='reward_sets' AND column_name='enabled') OR (table_name='reward_sources' AND column_name='enabled')
       OR (table_name='reward_options' AND column_name='enabled') OR (table_name='rewards' AND column_name='enabled')
       OR (table_name='dynamic_zone_templates' AND column_name='zone_version') OR (table_name='zone' AND column_name='version')
       OR (table_name='spawn2' AND column_name='version') OR (table_name='task_activities' AND column_name='zone_version'))) = 12
  AND   (SELECT COUNT(*) FROM zone WHERE (id=5869 AND zoneidnumber=728 AND short_name='beastdomain')
        OR (id=5886 AND zoneidnumber=757 AND short_name='breedinggrounds')
        OR (id=5887 AND zoneidnumber=760 AND short_name='chapterhouse')
        OR (id=5890 AND zoneidnumber=758 AND short_name='eviltree')
        OR (id=5891 AND zoneidnumber=759 AND short_name='grelleth')
        OR (id=5894 AND zoneidnumber=753 AND short_name='xorbb')) = 6
  AND   (SELECT COUNT(*) FROM items WHERE id IN (10019,10032,76551,76552,76553,76554,132905,132906,132910,132911,132912,132913,132914,132915,132916,132917,132918,132919,132920,132921,132922,132923,132924,132925,132926,132927,132929,132930,132931,132932,132934,132936,132937,132938,132939,132940,132941,132942,132943,132945,132946,132947,132948,132949,132951,132952,132953,132954,133080,133082,133083,133084,133086,133087,133088,133089,133090,133092,133093,133095,133097,133099,133100,133101,133102,133103,133105,133106,133107,133109,133110,133111,133112,133114,133115,133118,133119,133120,133121,133122,133123,133125,133127,133128,133129,133131,133132,133133,133166,133167,133168,133176,133875,133877,133880,133881,133883,133887,133889,133890,135610,135611,135613,135614,135616)) = 105
  AND   (SELECT COUNT(*) FROM zone WHERE id IN (
  304102371,304102383,304102395,304102416,304102417,304102442,304102443,304104000,304104001,304104100,304104101)) IN (0,11)
  AND   (SELECT COUNT(*) FROM zone WHERE id IN (
  304102371,304102383,304102395,304102416,304102417,304102442,304102443,304104000,304104001,304104100,304104101) AND NOT (version IN (21,22,23) AND short_name IN ('breedinggrounds','xorbb','eviltree','grelleth','chapterhouse'))) = 0
  AND   (SELECT COUNT(*) FROM zone WHERE short_name IN ('breedinggrounds','xorbb','eviltree','grelleth','chapterhouse') AND version IN (21,22,23) AND id NOT IN (
  304102371,304102383,304102395,304102416,304102417,304102442,304102443,304104000,304104001,304104100,304104101)) = 0
  AND   (SELECT COUNT(*) FROM npc_types WHERE id IN (
  757980,757981,757982,757983,757985,757986,757987,757988,753985,753986,753987,753989,753990,753991,753992,753995,
  753996,753997,753998,728985,758985,758986,758987,758988,758990,758991,758992,758993,759980,759981,759982,759983,
  759984,759986,759987,759988,759989,759990,760980,760981,760982,760983,760984,760986,760987,760988,760989,760990,
  757984,757989,753988,753993,753994,753999,758989,758994,759985,759991,760985,760991)) IN (0,60)
  AND   (SELECT COUNT(*) FROM npc_types WHERE id IN (
  757980,757981,757982,757983,757985,757986,757987,757988,753985,753986,753987,753989,753990,753991,753992,753995,
  753996,753997,753998,728985,758985,758986,758987,758988,758990,758991,758992,758993,759980,759981,759982,759983,
  759984,759986,759987,759988,759989,759990,760980,760981,760982,760983,760984,760986,760987,760988,760989,760990,
  757984,757989,753988,753993,753994,753999,758989,758994,759985,759991,760985,760991) AND name NOT IN ('a_rift_survey_captain','a_fearbind_scout','a_cairn_sentinel','the_rift_warden','a_brood_guard','a_razorcrest_whelp','an_emberjaw_whelp','Zalikor','Rivervale_courier','a_valley_lookout','a_ridge_signal_keeper','the_valley_marshal','a_ridge_runner','a_ridge_watchman','a_crownbound_watcher','a_tunnel_assayer','a_lower_claim_guard','an_upper_claim_guard','the_claim_foreman','#Yioan','a_root_surveyor','a_hollow_sentry','a_graft_watcher','the_graft_keeper','an_alaran_field_warden','a_breach_guard','a_nest_soldier','the_nest_keeper','an_expedition_quartermaster','a_transport_scout','a_supply_warden','a_salvage_guard','the_transport_overseer','an_expedition_dispatcher','a_court_lookout','a_court_signal_keeper','a_court_escort','the_court_commander','Chapterhouse_Advance_Scout','a_causeway_sentry','a_muster_sentry','a_north_watch_guard','Captain_of_the_Closed_Road','Chapterhouse_Court_Marshal','a_court_warder','a_defiled_warder','a_reliquary_warder','Keeper_of_the_Silent_Court','the_crownbound_overseer','a_field_cache','a_dragonbone_chest','a_rivervale_supply_chest','a_ridge_watch_cache','an_assayer_supply_cache','a_root_study_cache','an_ant_breach_cache','a_recovered_transport_cache','a_sealed_dispatch_cache','a_recovered_patrol_cache','a_recovered_reliquary')) = 0
  AND   (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id IN (
  920400,920401,920402,920403,920404,920405,920406,920407,920408,920409,920410)) IN (0,11)
  AND   (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id IN (
  920400,920401,920402,920403,920404,920405,920406,920407,920408,920409,920410) AND name NOT IN ('The Rise of the Ancients','Zalikor''s Lair','The Battle for Rivervale','The Return of King Xorbb','Find the Gems... Or Die!','Fear Not','Evantil: Heart of the Oak','The Machinations of Kotul','The Queen''s Decree','Run, You Fools!','A Matter of Life and Death')) = 0
  AND   (SELECT COUNT(*) FROM spawngroup WHERE id IN (
  304102361,304102362,304102363,304102364,304102365,304102373,304102374,304102375,304102376,304102377,304102385,304102386,304102387,304102388,304102389,304102396,
)L547_0";
  s += R"L547_1(  304102397,304102398,304102399,304102400,304102401,304102402,304102403,304102404,304102405,304102420,304102421,304102422,304102423,304102424,304102425,304102426,
  304102427,304102428,304102429,304104010,304104011,304104012,304104013,304104014,304104015,304104016,304104017,304104018,304104019,304104020,304104021,304104110,
  304104111,304104112,304104113,304104114,304104115,304104116,304104117,304104118,304104119,304104120,304104121)) IN (0,59)
  AND   (SELECT COUNT(*) FROM spawngroup WHERE id IN (
  304102361,304102362,304102363,304102364,304102365,304102373,304102374,304102375,304102376,304102377,304102385,304102386,304102387,304102388,304102389,304102396,
  304102397,304102398,304102399,304102400,304102401,304102402,304102403,304102404,304102405,304102420,304102421,304102422,304102423,304102424,304102425,304102426,
  304102427,304102428,304102429,304104010,304104011,304104012,304104013,304104014,304104015,304104016,304104017,304104018,304104019,304104020,304104021,304104110,
  304104111,304104112,304104113,304104114,304104115,304104116,304104117,304104118,304104119,304104120,304104121) AND name NOT IN ('Breeding Ancients officer','Breeding Ancients scout','Breeding Ancients sentinel','Breeding Ancients warden','Breeding Ancients chest','Zalikor a_brood_guard','Zalikor a_razorcrest_whelp','Zalikor an_emberjaw_whelp','Zalikor Zalikor','Zalikor a_dragonbone_chest','Rivervale Rivervale_courier','Rivervale a_valley_lookout','Rivervale a_ridge_signal_keeper','Rivervale the_valley_marshal','Rivervale a_rivervale_supply_chest','22 a_ridge_runner','22 a_ridge_watchman','22 a_crownbound_watcher','22 the_crownbound_overseer','22 a_ridge_watch_cache','23 a_tunnel_assayer','23 a_lower_claim_guard','23 an_upper_claim_guard','23 the_claim_foreman','23 an_assayer_supply_cache','Evantil 21 a_root_surveyor','Evantil 21 a_hollow_sentry','Evantil 21 a_graft_watcher','Evantil 21 the_graft_keeper','Evantil 21 a_root_study_cache','Evantil 22 an_alaran_field_warden','Evantil 22 a_breach_guard','Evantil 22 a_nest_soldier','Evantil 22 the_nest_keeper','Evantil 22 an_ant_breach_cache','Grelleth 21 an_expedition_quartermaster','Grelleth 21 a_transport_scout','Grelleth 21 a_supply_warden','Grelleth 21 a_salvage_guard','Grelleth 21 the_transport_overseer','Grelleth 21 a_recovered_transport_cache','Grelleth 22 an_expedition_dispatcher','Grelleth 22 a_court_lookout','Grelleth 22 a_court_signal_keeper','Grelleth 22 a_court_escort','Grelleth 22 the_court_commander','Grelleth 22 a_sealed_dispatch_cache','Chapterhouse 21 Chapterhouse_Advance_Scout','Chapterhouse 21 a_causeway_sentry','Chapterhouse 21 a_muster_sentry','Chapterhouse 21 a_north_watch_guard','Chapterhouse 21 Captain_of_the_Closed_Road','Chapterhouse 21 a_recovered_patrol_cache','Chapterhouse 22 Chapterhouse_Court_Marshal','Chapterhouse 22 a_court_warder','Chapterhouse 22 a_defiled_warder','Chapterhouse 22 a_reliquary_warder','Chapterhouse 22 Keeper_of_the_Silent_Court','Chapterhouse 22 a_recovered_reliquary')) = 0
  AND   (SELECT COUNT(*) FROM spawn2 WHERE id IN (
  304102366,304102367,304102368,304102369,304102370,304102378,304102379,304102380,304102381,304102382,304102390,304102391,304102392,304102393,304102394,304102406,
  304102407,304102408,304102409,304102410,304102411,304102412,304102413,304102414,304102415,304102431,304102432,304102433,304102434,304102435,304102436,304102437,
  304102438,304102439,304102440,304104040,304104041,304104042,304104043,304104044,304104045,304104046,304104047,304104048,304104049,304104050,304104051,304104140,
  304104141,304104142,304104143,304104144,304104145,304104146,304104147,304104148,304104149,304104150,304104151)) IN (0,59)
  AND   (SELECT COUNT(*) FROM spawn2 WHERE id IN (
  304102366,304102367,304102368,304102369,304102370,304102378,304102379,304102380,304102381,304102382,304102390,304102391,304102392,304102393,304102394,304102406,
  304102407,304102408,304102409,304102410,304102411,304102412,304102413,304102414,304102415,304102431,304102432,304102433,304102434,304102435,304102436,304102437,
  304102438,304102439,304102440,304104040,304104041,304104042,304104043,304104044,304104045,304104046,304104047,304104048,304104049,304104050,304104051,304104140,
  304104141,304104142,304104143,304104144,304104145,304104146,304104147,304104148,304104149,304104150,304104151) AND (version NOT IN (21,22,23) OR zone NOT IN ('breedinggrounds','xorbb','eviltree','grelleth','chapterhouse'))) = 0
  AND   (SELECT COUNT(*) FROM spawn2 WHERE id IN (
  304102366,304102367,304102368,304102369,304102370,304102378,304102379,304102380,304102381,304102382,304102390,304102391,304102392,304102393,304102394,304102406,
  304102407,304102408,304102409,304102410,304102411,304102412,304102413,304102414,304102415,304102431,304102432,304102433,304102434,304102435,304102436,304102437,
  304102438,304102439,304102440,304104040,304104041,304104042,304104043,304104044,304104045,304104046,304104047,304104048,304104049,304104050,304104051,304104140,
  304104141,304104142,304104143,304104144,304104145,304104146,304104147,304104148,304104149,304104150,304104151) AND version = 0) = 0
  AND   (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID IN (
  304102361,304102362,304102363,304102364,304102365,304102373,304102374,304102375,304102376,304102377,304102385,304102386,304102387,304102388,304102389,304102396,
  304102397,304102398,304102399,304102400,304102401,304102402,304102403,304102404,304102405,304102420,304102421,304102422,304102423,304102424,304102425,304102426,
  304102427,304102428,304102429,304104010,304104011,304104012,304104013,304104014,304104015,304104016,304104017,304104018,304104019,304104020,304104021,304104110,
  304104111,304104112,304104113,304104114,304104115,304104116,304104117,304104118,304104119,304104120,304104121)) IN (0,59)
  AND   (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID IN (
  304102361,304102362,304102363,304102364,304102365,304102373,304102374,304102375,304102376,304102377,304102385,304102386,304102387,304102388,304102389,304102396,
  304102397,304102398,304102399,304102400,304102401,304102402,304102403,304102404,304102405,304102420,304102421,304102422,304102423,304102424,304102425,304102426,
  304102427,304102428,304102429,304104010,304104011,304104012,304104013,304104014,304104015,304104016,304104017,304104018,304104019,304104020,304104021,304104110,
  304104111,304104112,304104113,304104114,304104115,304104116,304104117,304104118,304104119,304104120,304104121) AND npcID NOT IN (
  757980,757981,757982,757983,757985,757986,757987,757988,753985,753986,753987,753989,753990,753991,753992,753995,
  753996,753997,753998,728985,758985,758986,758987,758988,758990,758991,758992,758993,759980,759981,759982,759983,
  759984,759986,759987,759988,759989,759990,760980,760981,760982,760983,760984,760986,760987,760988,760989,760990,
  757984,757989,753988,753993,753994,753999,758989,758994,759985,759991,760985,760991)) = 0
  AND   (SELECT COUNT(*) FROM loottable WHERE id IN (
  304103010,304103013,304103016,304103025,304103027,304103019,304103022,304103029,304103032,304104070,304104071,304104170,304104171)) IN (0,13)
  AND   (SELECT COUNT(*) FROM loottable WHERE id IN (
  304103010,304103013,304103016,304103025,304103027,304103019,304103022,304103029,304103032,304104070,304104071,304104170,304104171) AND name NOT IN ('Breeding Ancients field cache','Zalikor dragonbone chest','Rivervale supply chest','Find the Gems sample: Bloodstone','Find the Gems sample: Star Ruby','The Return of King Xorbb supply cache','Find the Gems... Or Die! supply cache','Fear Not field cache','Evantil: Heart of the Oak field cache','The Machinations of Kotul field cache','The Queen''s Decree field cache','Run, You Fools! field cache','A Matter of Life and Death field cache')) = 0
  AND   (SELECT COUNT(*) FROM lootdrop WHERE id IN (
  304103011,304103012,304103014,304103015,304103017,304103018,304103026,304103028,304103020,304103021,304103023,304103024,304103030,304103031,304103033,304103034,
  304104080,304104081,304104082,304104083,304104180,304104181,304104182,304104183)) IN (0,24)
  AND   (SELECT COUNT(*) FROM lootdrop WHERE id IN (
  304103011,304103012,304103014,304103015,304103017,304103018,304103026,304103028,304103020,304103021,304103023,304103024,304103030,304103031,304103033,304103034,
  304104080,304104081,304104082,304104083,304104180,304104181,304104182,304104183) AND name NOT IN ('Breeding Ancients gear','Breeding Ancients Dreadmotes','Zalikor gear','Zalikor motes','Rivervale gear','Rivervale motes','Bloodstone','Star Ruby','The Return of King Xorbb gear','The Return of King Xorbb Dreadmotes','Find the Gems... Or Die! gear','Find the Gems... Or Die! Dreadmotes','Fear Not gear','Fear Not mote','Evantil: Heart of the Oak gear','Evantil: Heart of the Oak mote','The Machinations of Kotul gear','The Machinations of Kotul mote','The Queen''s Decree gear','The Queen''s Decree mote','Run, You Fools! gear','Run, You Fools! mote','A Matter of Life and Death gear','A Matter of Life and Death mote')) = 0
  AND   (SELECT COUNT(*) FROM loottable_entries WHERE loottable_id IN (
  304103010,304103013,304103016,304103025,304103027,304103019,304103022,304103029,304103032,304104070,304104071,304104170,304104171)) IN (0,24)
  AND   (SELECT COUNT(*) FROM loottable_entries WHERE loottable_id IN (
  304103010,304103013,304103016,304103025,304103027,304103019,304103022,304103029,304103032,304104070,304104071,304104170,304104171) AND lootdrop_id NOT IN (
  304103011,304103012,304103014,304103015,304103017,304103018,304103026,304103028,304103020,304103021,304103023,304103024,304103030,304103031,304103033,304103034,
  304104080,304104081,304104082,304104083,304104180,304104181,304104182,304104183)) = 0
  AND   (SELECT COUNT(*) FROM lootdrop_entries WHERE lootdrop_id IN (
  304103011,304103012,304103014,304103015,304103017,304103018,304103026,304103028,304103020,304103021,304103023,304103024,304103030,304103031,304103033,304103034,
  304104080,304104081,304104082,304104083,304104180,304104181,304104182,304104183)) IN (0,147)
  AND   (SELECT COUNT(*) FROM lootdrop_entries WHERE lootdrop_id IN (
  304103011,304103012,304103014,304103015,304103017,304103018,304103026,304103028,304103020,304103021,304103023,304103024,304103030,304103031,304103033,304103034,
)L547_1";
  s += R"L547_2(  304104080,304104081,304104082,304104083,304104180,304104181,304104182,304104183) AND item_id NOT IN (10019,10032,76551,76552,76553,76554,132905,132906,132910,132911,132912,132913,132914,132915,132916,132917,132918,132919,132920,132921,132922,132923,132924,132925,132926,132927,132929,132930,132931,132932,132934,132936,132937,132938,132939,132940,132941,132942,132943,132945,132946,132947,132948,132949,132951,132952,132953,132954,133080,133082,133083,133084,133086,133087,133088,133089,133090,133092,133093,133095,133097,133099,133100,133101,133102,133103,133105,133106,133107,133109,133110,133111,133112,133114,133115,133118,133119,133120,133121,133122,133123,133125,133127,133128,133129,133131,133132,133133,133166,133167,133168,133176,133875,133877,133880,133881,133883,133887,133889,133890,135610,135611,135613,135614,135616)) = 0
  AND   (SELECT COUNT(*) FROM tasks WHERE id IN (
  3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,
  3040528,3040529,3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541)) IN (0,30)
  AND   (SELECT COUNT(*) FROM tasks WHERE id IN (
  3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,
  3040528,3040529,3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541) AND title NOT IN ('A Chilling Rescue','Treading Lightly','Eggs as Bait','The Rise of the Ancients','Zalikor''s Lair','The Battle for Rivervale','The Return of King Xorbb','Find the Gems... Or Die!','Fun with Fungus','What a Mess','Forbidden Fruit','Searching for a Cure','Fear Not','Evantil: Heart of the Oak','Rise of the Swinetor','Dirty Tactics','Double Trouble','Halt of Decay','Raw Aggression','The Art of War','The Machinations of Kotul','The Queen''s Decree','Infiltrating the Burning Dead','Undead Maintenance','Breaking Bones','Organ Trail','Operation','Dead Gnomes Tell No Tales... Or Do They?','Run, You Fools!','A Matter of Life and Death')) = 0
  AND   (SELECT COUNT(*) FROM tasks WHERE title IN ('A Chilling Rescue','Treading Lightly','Eggs as Bait','The Rise of the Ancients','Zalikor''s Lair','The Battle for Rivervale','The Return of King Xorbb','Find the Gems... Or Die!','Fun with Fungus','What a Mess','Forbidden Fruit','Searching for a Cure','Fear Not','Evantil: Heart of the Oak','Rise of the Swinetor','Dirty Tactics','Double Trouble','Halt of Decay','Raw Aggression','The Art of War','The Machinations of Kotul','The Queen''s Decree','Infiltrating the Burning Dead','Undead Maintenance','Breaking Bones','Organ Trail','Operation','Dead Gnomes Tell No Tales... Or Do They?','Run, You Fools!','A Matter of Life and Death') AND id NOT IN (
  3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,
  3040528,3040529,3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541)) = 0
  AND   (SELECT COUNT(*) FROM task_activities WHERE taskid IN (
  3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,
  3040528,3040529,3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541)) IN (0,158)
  AND   (SELECT COUNT(*) FROM task_activities WHERE taskid IN (
  3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,
  3040528,3040529,3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541) AND activityid NOT BETWEEN 0 AND 7) = 0
  AND   (SELECT COUNT(*) FROM reward_sets WHERE reward_set_id IN (3040492,3040520,3040523)) IN (0,3)
  AND   (SELECT COUNT(*) FROM reward_sets WHERE reward_set_id IN (3040492,3040520,3040523) AND title NOT IN ('Zalikor''s Lair','Fun with Fungus','Searching for a Cure')) = 0
  AND   (SELECT COUNT(*) FROM reward_sources WHERE reward_set_id IN (3040492,3040520,3040523)) IN (0,3)
  AND   (SELECT COUNT(*) FROM reward_sources WHERE reward_set_id IN (3040492,3040520,3040523) AND source_id NOT IN (3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,3040528,3040529,3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541)) = 0
  AND   (SELECT COUNT(*) FROM reward_options WHERE reward_set_id IN (3040492,3040520,3040523)) IN (0,3)
  AND   (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304049202,304049203,304052001,304052002,304052301,304052302)) IN (0,6)
  AND   (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304049202,304049203,304052001,304052002,304052301,304052302) AND description NOT IN ('Zalikor completion AA','Zalikor completion coin','Evantil completion AA','Evantil completion coin','Evantil completion AA','Evantil completion coin')) = 0
  AND   (SELECT COUNT(*) FROM reward_option_entries WHERE reward_set_id IN (3040492,3040520,3040523)) IN (0,6)
  AND   (SELECT COUNT(*) FROM reward_option_entries WHERE reward_set_id IN (3040492,3040520,3040523) AND reward_id NOT IN (304049202,304049203,304052001,304052002,304052301,304052302)) = 0
));
DROP TEMPORARY TABLE `_phase4_latent_v547_guard`;

-- ============================================================================
-- Delete block: owned id ranges only (reverse dependency order; the schema has no
-- FK constraints on these tables, but this order is safe either way). Never
-- deletes player rows or any id outside the ledger below.
-- ============================================================================
DELETE FROM `reward_option_entries` WHERE `reward_set_id` IN (3040492,3040520,3040523);
DELETE FROM `rewards` WHERE `reward_id` IN (304049202,304049203,304052001,304052002,304052301,304052302);
DELETE FROM `reward_options` WHERE `reward_set_id` IN (3040492,3040520,3040523);
DELETE FROM `reward_sources` WHERE `reward_set_id` IN (3040492,3040520,3040523);
DELETE FROM `reward_sets` WHERE `reward_set_id` IN (3040492,3040520,3040523);
DELETE FROM `task_activities` WHERE `taskid` IN (
  3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,
  3040528,3040529,3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541);
DELETE FROM `tasks` WHERE `id` IN (
  3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,
  3040528,3040529,3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541);
DELETE FROM `lootdrop_entries` WHERE `lootdrop_id` IN (
  304103011,304103012,304103014,304103015,304103017,304103018,304103026,304103028,304103020,304103021,304103023,304103024,304103030,304103031,304103033,304103034,
  304104080,304104081,304104082,304104083,304104180,304104181,304104182,304104183);
DELETE FROM `loottable_entries` WHERE `loottable_id` IN (
  304103010,304103013,304103016,304103025,304103027,304103019,304103022,304103029,304103032,304104070,304104071,304104170,304104171);
DELETE FROM `lootdrop` WHERE `id` IN (
  304103011,304103012,304103014,304103015,304103017,304103018,304103026,304103028,304103020,304103021,304103023,304103024,304103030,304103031,304103033,304103034,
  304104080,304104081,304104082,304104083,304104180,304104181,304104182,304104183);
DELETE FROM `loottable` WHERE `id` IN (
  304103010,304103013,304103016,304103025,304103027,304103019,304103022,304103029,304103032,304104070,304104071,304104170,304104171);
DELETE FROM `spawnentry` WHERE `spawngroupID` IN (
  304102361,304102362,304102363,304102364,304102365,304102373,304102374,304102375,304102376,304102377,304102385,304102386,304102387,304102388,304102389,304102396,
  304102397,304102398,304102399,304102400,304102401,304102402,304102403,304102404,304102405,304102420,304102421,304102422,304102423,304102424,304102425,304102426,
  304102427,304102428,304102429,304104010,304104011,304104012,304104013,304104014,304104015,304104016,304104017,304104018,304104019,304104020,304104021,304104110,
  304104111,304104112,304104113,304104114,304104115,304104116,304104117,304104118,304104119,304104120,304104121);
DELETE FROM `spawn2` WHERE `id` IN (
  304102366,304102367,304102368,304102369,304102370,304102378,304102379,304102380,304102381,304102382,304102390,304102391,304102392,304102393,304102394,304102406,
  304102407,304102408,304102409,304102410,304102411,304102412,304102413,304102414,304102415,304102431,304102432,304102433,304102434,304102435,304102436,304102437,
  304102438,304102439,304102440,304104040,304104041,304104042,304104043,304104044,304104045,304104046,304104047,304104048,304104049,304104050,304104051,304104140,
  304104141,304104142,304104143,304104144,304104145,304104146,304104147,304104148,304104149,304104150,304104151);
DELETE FROM `spawngroup` WHERE `id` IN (
  304102361,304102362,304102363,304102364,304102365,304102373,304102374,304102375,304102376,304102377,304102385,304102386,304102387,304102388,304102389,304102396,
  304102397,304102398,304102399,304102400,304102401,304102402,304102403,304102404,304102405,304102420,304102421,304102422,304102423,304102424,304102425,304102426,
  304102427,304102428,304102429,304104010,304104011,304104012,304104013,304104014,304104015,304104016,304104017,304104018,304104019,304104020,304104021,304104110,
  304104111,304104112,304104113,304104114,304104115,304104116,304104117,304104118,304104119,304104120,304104121);
DELETE FROM `npc_types` WHERE `id` IN (
  757980,757981,757982,757983,757985,757986,757987,757988,753985,753986,753987,753989,753990,753991,753992,753995,
  753996,753997,753998,728985,758985,758986,758987,758988,758990,758991,758992,758993,759980,759981,759982,759983,
  759984,759986,759987,759988,759989,759990,760980,760981,760982,760983,760984,760986,760987,760988,760989,760990,
  757984,757989,753988,753993,753994,753999,758989,758994,759985,759991,760985,760991);
DELETE FROM `dynamic_zone_templates` WHERE `id` IN (
  920400,920401,920402,920403,920404,920405,920406,920407,920408,920409,920410);
DELETE FROM `zone` WHERE `id` IN (
  304102371,304102383,304102395,304102416,304102417,304102442,304102443,304104000,304104001,304104100,304104101);

-- ============================================================================
-- Inserts
-- ============================================================================
-- ---------- zone rows (versions 21-23; latent: a normal boot loads version 0 only) ----------
-- zone: 11 row(s), upstream column list (100 columns)
)L547_2";
  s += R"L547_3(INSERT INTO `zone` (`id`, `zoneidnumber`, `version`, `short_name`, `long_name`, `min_status`, `map_file_name`, `note`, `min_expansion`, `max_expansion`, `content_flags`, `content_flags_disabled`, `expansion`, `file_name`, `safe_x`, `safe_y`, `safe_z`, `safe_heading`, `graveyard_id`, `min_level`, `max_level`, `timezone`, `maxclients`, `ruleset`, `underworld`, `minclip`, `maxclip`, `fog_minclip`, `fog_maxclip`, `fog_blue`, `fog_red`, `fog_green`, `sky`, `ztype`, `zone_exp_multiplier`, `walkspeed`, `time_type`, `fog_red1`, `fog_green1`, `fog_blue1`, `fog_minclip1`, `fog_maxclip1`, `fog_red2`, `fog_green2`, `fog_blue2`, `fog_minclip2`, `fog_maxclip2`, `fog_red3`, `fog_green3`, `fog_blue3`, `fog_minclip3`, `fog_maxclip3`, `fog_red4`, `fog_green4`, `fog_blue4`, `fog_minclip4`, `fog_maxclip4`, `fog_density`, `flag_needed`, `canbind`, `cancombat`, `canlevitate`, `castoutdoor`, `hotzone`, `insttype`, `shutdowndelay`, `peqzone`, `bypass_expansion_check`, `suspendbuffs`, `rain_chance1`, `rain_chance2`, `rain_chance3`, `rain_chance4`, `rain_duration1`, `rain_duration2`, `rain_duration3`, `rain_duration4`, `snow_chance1`, `snow_chance2`, `snow_chance3`, `snow_chance4`, `snow_duration1`, `snow_duration2`, `snow_duration3`, `snow_duration4`, `gravity`, `type`, `skylock`, `fast_regen_hp`, `fast_regen_mana`, `fast_regen_endurance`, `npc_max_aggro_dist`, `client_update_range`, `underworld_teleport_index`, `lava_damage`, `min_lava_damage`, `idle_when_empty`, `seconds_before_idle`, `shard_at_player_count`, `allow_mercs`) VALUES
  ('304102371', '757', '21', 'breedinggrounds', 'The Breeding Grounds: The Rise of the Ancients', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '0.199', '23.304', '2.406', '0', '0', '85', '255', '0', '0', '1', '-1000', '500', '1000', '0', '1000', '0', '0', '0', '0', '0', '2.00', '0.4', '0', '0', '0', '0', '450', '450', '0', '0', '0', '0', '800', '0', '0', '0', '0', '800', '0', '0', '0', '0', '800', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '1', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1'),
  ('304102383', '757', '22', 'breedinggrounds', 'The Breeding Grounds: Zalikor''s Lair', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '493', '432', '26.8665', '96', '0', '85', '255', '0', '0', '1', '-1000', '500', '1000', '0', '1000', '0', '0', '0', '0', '0', '2.00', '0.4', '0', '0', '0', '0', '450', '450', '0', '0', '0', '0', '800', '0', '0', '0', '0', '800', '0', '0', '0', '0', '800', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '1', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1'),
  ('304102395', '753', '21', 'xorbb', 'The Valley of King Xorbb: The Battle for Rivervale', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '-1005', '-1410', '104.7146', '258', '0', '85', '255', '0', '0', '1', '-2100', '500', '5000', '500', '5000', '220', '200', '200', '1', '255', '2.00', '0.4', '2', '0', '0', '0', '450', '450', '200', '200', '220', '500', '5000', '200', '200', '220', '500', '5000', '200', '200', '220', '500', '5000', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '0', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1'),
  ('304102416', '753', '22', 'xorbb', 'Valley of King Xorbb: The Return of King Xorbb', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '-886', '-1380', '104.479', '258', '0', '85', '255', '0', '0', '1', '-2100', '500', '5000', '500', '5000', '220', '200', '200', '1', '255', '2.00', '0.4', '2', '0', '0', '0', '450', '450', '200', '200', '220', '500', '5000', '200', '200', '220', '500', '5000', '200', '200', '220', '500', '5000', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '0', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1'),
  ('304102417', '753', '23', 'xorbb', 'Valley of King Xorbb: Find the Gems... Or Die!', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '-305', '-95', '-452.3013', '258', '0', '85', '255', '0', '0', '1', '-2100', '500', '5000', '500', '5000', '220', '200', '200', '1', '255', '2.00', '0.4', '2', '0', '0', '0', '450', '450', '200', '200', '220', '500', '5000', '200', '200', '220', '500', '5000', '200', '200', '220', '500', '5000', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '0', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1'),
  ('304102442', '758', '21', 'eviltree', 'Evantil, the Vile Oak: Fear Not', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '-100', '-690', '3.6101', '0', '0', '85', '255', '0', '0', '1', '-500', '500', '4000', '1000', '4000', '220', '200', '200', '1', '255', '2.00', '0.4', '2', '0', '0', '0', '450', '450', '200', '200', '220', '1000', '4000', '200', '200', '220', '1000', '4000', '200', '200', '220', '1000', '4000', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '1', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1'),
  ('304102443', '758', '22', 'eviltree', 'Evantil, the Vile Oak: Evantil: Heart of the Oak', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '110', '-690', '18.7652', '0', '0', '85', '255', '0', '0', '1', '-500', '500', '4000', '1000', '4000', '220', '200', '200', '1', '255', '2.00', '0.4', '2', '0', '0', '0', '450', '450', '200', '200', '220', '1000', '4000', '200', '200', '220', '1000', '4000', '200', '200', '220', '1000', '4000', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '1', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1'),
  ('304104000', '759', '21', 'grelleth', 'Grelleth’s Palace: The Machinations of Kotul', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '410', '1665', '7.268', '0', '0', '85', '255', '0', '0', '1', '-500', '500', '4000', '0', '3500', '25', '30', '100', '0', '255', '2.00', '0.4', '1', '0', '0', '0', '450', '450', '30', '100', '25', '0', '3500', '30', '100', '25', '0', '3500', '30', '100', '25', '0', '3500', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '1', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1'),
  ('304104001', '759', '22', 'grelleth', 'Grelleth’s Palace: The Queen''s Decree', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '265', '2870', '11.2982', '0', '0', '85', '255', '0', '0', '1', '-500', '500', '4000', '0', '3500', '25', '30', '100', '0', '255', '2.00', '0.4', '1', '0', '0', '0', '450', '450', '30', '100', '25', '0', '3500', '30', '100', '25', '0', '3500', '30', '100', '25', '0', '3500', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '1', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1'),
  ('304104100', '760', '21', 'chapterhouse', 'Chapterhouse of the Fallen: Run, You Fools!', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '-59', '-118', '-2.07073', '0', '0', '85', '255', '0', '0', '1', '-500', '500', '3000', '100', '3000', '220', '200', '200', '1', '255', '2.00', '0.4', '0', '0', '0', '0', '450', '450', '200', '200', '220', '100', '3000', '200', '200', '220', '100', '3000', '200', '200', '220', '100', '3000', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '1', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1'),
  ('304104101', '760', '22', 'chapterhouse', 'Chapterhouse of the Fallen: A Matter of Life and Death', '0', NULL, NULL, '-1', '-1', NULL, NULL, '19', '', '75', '231', '-2.04607', '0', '0', '85', '255', '0', '0', '1', '-500', '500', '3000', '100', '3000', '220', '200', '200', '1', '255', '2.00', '0.4', '0', '0', '0', '0', '450', '450', '200', '200', '220', '100', '3000', '200', '200', '220', '100', '3000', '200', '200', '220', '100', '3000', '0.33', '', '0', '1', '1', '1', '0', '0', '600000', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0.4', '1', '0', '180', '180', '180', '600', '600', '0', '50', '10', '1', '60', '0', '1');

-- ---------- dynamic_zone_templates 920400-920410 (GM-requestable only; no quest scripts) ----------
-- dynamic_zone_templates: 11 row(s), upstream column list (17 columns)
INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920400, 757, 21, 'The Rise of the Ancients', 3, 6, 21600, 757, 421, 643, -35.963, 85, 1, 0.199, 23.304, 2.406, 0),
  (920401, 757, 22, 'Zalikor''s Lair', 3, 6, 21600, 757, 493, 432, 26.8665, 96, 1, 493, 432, 26.8665, 96),
  (920402, 753, 21, 'The Battle for Rivervale', 3, 6, 21600, 753, -945, -1410, 105.6255, 215, 1, -1005, -1410, 104.7146, 258),
  (920403, 753, 22, 'The Return of King Xorbb', 3, 6, 21600, 753, -945, -1410, 105.6255, 215, 1, -886, -1380, 104.479, 258),
  (920404, 753, 23, 'Find the Gems... Or Die!', 3, 6, 21600, 753, -305, -95, -452.3013, 353, 1, -305, -95, -452.3013, 258),
  (920405, 758, 21, 'Fear Not', 3, 6, 21600, 728, 2765, -600, 9.7762, 345, 1, -100, -690, 3.6101, 0),
  (920406, 758, 22, 'Evantil: Heart of the Oak', 3, 6, 21600, 728, 2765, -600, 9.7762, 345, 1, 110, -690, 18.7652, 0),
  (920407, 759, 21, 'The Machinations of Kotul', 3, 6, 21600, 759, 278, 1180, -2.9626, 128, 1, 410, 1665, 7.268, 0),
  (920408, 759, 22, 'The Queen''s Decree', 3, 6, 21600, 759, 278, 1180, -2.9626, 128, 1, 265, 2870, 11.2982, 0),
  (920409, 760, 21, 'Run, You Fools!', 3, 6, 21600, 760, -75, -123, -2.04607, 347, 1, -59, -118, -2.07073, 0),
  (920410, 760, 22, 'A Matter of Life and Death', 3, 6, 21600, 760, -75, -123, -2.04607, 347, 1, 75, 231, -2.04607, 0);

-- ---------- npc_types (mission actors; nothing spawns them at version 0) ----------
-- npc_types: 49 row(s), upstream column list (131 columns)
)L547_3";
  s += R"L547_4(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) VALUES
  ('757980', 'a_rift_survey_captain', '', '100', '522', '1', '1', '11000', '0', '0', '1', '0', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '1', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('757981', 'a_fearbind_scout', '', '95', '432', '1', '26', '10379', '0', '2', '0', '0', '0', '8', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '32', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '168', '0', '0', '0', '478', '1', '0', '0', '30', '0', '379', '379', '379', '379', '379', '379', '379', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('757982', 'a_cairn_sentinel', '', '95', '718', '1', '1', '11424', '0', '2', '3', '3', '0', '3', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '32', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '188', '0', '0', '0', '499', '1', '0', '0', '30', '0', '394', '394', '394', '394', '394', '394', '394', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('757983', 'the_rift_warden', '', '99', '604', '1', '3', '11000', '0', '2', '0', '0', '0', '16', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '32', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '0', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('757985', 'a_brood_guard', '', '100', '522', '1', '1', '11000', '0', '0', '1', '0', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '1', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('757986', 'a_razorcrest_whelp', '', '97', '432', '1', '26', '10379', '0', '2', '0', '0', '0', '8', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '26', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '168', '0', '0', '0', '478', '1', '0', '0', '30', '0', '379', '379', '379', '379', '379', '379', '379', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('757987', 'an_emberjaw_whelp', '', '97', '432', '1', '26', '10379', '0', '2', '0', '0', '0', '8', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '26', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '168', '0', '0', '0', '478', '1', '0', '0', '30', '0', '379', '379', '379', '379', '379', '379', '379', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('757988', 'Zalikor', '', '102', '530', '1', '26', '11000', '0', '2', '3', '3', '0', '40', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '26', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '0', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('753985', 'Rivervale_courier', '', '94', '11', '6', '1', '9776', '0', '0', '4', '0', '0', '3.5', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '5', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '156', '0', '0', '0', '466', '1', '0', '0', '30', '1', '370', '370', '370', '370', '370', '370', '370', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('753986', 'a_valley_lookout', '', '97', '433', '1', '1', '11211', '0', '2', '2', '2', '0', '3', '0', '0', '0', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '26', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11040', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '184', '0', '0', '0', '495', '0', '0', '0', '30', '0', '391', '391', '391', '391', '391', '391', '391', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('753987', 'a_ridge_signal_keeper', '', '97', '469', '1', '7', '10791', '0', '2', '0', '0', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '26', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '176', '0', '0', '0', '486', '1', '0', '0', '30', '0', '385', '385', '385', '385', '385', '385', '385', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('753989', 'the_valley_marshal', '', '102', '574', '1', '1', '11424', '0', '2', '1', '1', '0', '14', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '26', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '10922', '10922', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '188', '0', '0', '0', '499', '1', '0', '0', '30', '1', '394', '394', '394', '394', '394', '394', '394', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
)L547_4";
  s += R"L547_5(  ('753990', 'a_ridge_runner', '', '94', '11', '6', '1', '9776', '0', '0', '4', '0', '0', '3.5', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '5', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '156', '0', '0', '0', '466', '1', '0', '0', '30', '1', '370', '370', '370', '370', '370', '370', '370', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('753991', 'a_ridge_watchman', '', '97', '433', '1', '1', '11211', '0', '2', '2', '2', '0', '3', '0', '0', '0', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11040', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '184', '0', '0', '0', '495', '0', '0', '0', '30', '0', '391', '391', '391', '391', '391', '391', '391', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('753992', 'a_crownbound_watcher', '', '97', '469', '1', '7', '10791', '0', '2', '0', '0', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '176', '0', '0', '0', '486', '1', '0', '0', '30', '0', '385', '385', '385', '385', '385', '385', '385', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('753995', 'a_tunnel_assayer', '', '98', '433', '1', '1', '10584', '0', '2', '3', '3', '0', '3', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '172', '0', '0', '0', '482', '1', '0', '0', '30', '1', '382', '382', '382', '382', '382', '382', '382', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('753996', 'a_lower_claim_guard', '', '97', '433', '1', '1', '11211', '0', '2', '2', '2', '0', '3', '0', '0', '0', '304103025', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11040', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '184', '0', '0', '0', '495', '0', '0', '0', '30', '0', '391', '391', '391', '391', '391', '391', '391', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('753997', 'an_upper_claim_guard', '', '97', '433', '1', '1', '11211', '0', '2', '2', '2', '0', '3', '0', '0', '0', '304103027', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11040', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '184', '0', '0', '0', '495', '0', '0', '0', '30', '0', '391', '391', '391', '391', '391', '391', '391', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('753998', 'the_claim_foreman', '', '102', '574', '1', '1', '11424', '0', '2', '1', '1', '0', '14', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '10922', '10922', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '188', '0', '0', '0', '499', '1', '0', '0', '30', '1', '394', '394', '394', '394', '394', '394', '394', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('728985', '#Yioan', '', '97', '695', '1', '1', '10379', '0', '2', '14', '14', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '255', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '168', '0', '0', '0', '474', '1', '0', '0', '30', '0', '375', '375', '375', '375', '375', '375', '375', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('758985', 'a_root_surveyor', '', '98', '4', '1', '1', '10584', '0', '0', '4', '0', '0', '5', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '172', '0', '0', '0', '482', '1', '0', '0', '30', '1', '382', '382', '382', '382', '382', '382', '382', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('758986', 'a_hollow_sentry', '', '97', '496', '1', '25', '10584', '0', '2', '3', '3', '0', '20', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '172', '0', '0', '0', '482', '1', '0', '0', '30', '0', '382', '382', '382', '382', '382', '382', '382', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('758987', 'a_graft_watcher', '', '97', '695', '1', '1', '10584', '0', '2', '24', '24', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11458', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '172', '0', '0', '0', '482', '1', '0', '0', '30', '0', '382', '382', '382', '382', '382', '382', '382', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('758988', 'the_graft_keeper', '', '102', '496', '1', '25', '11000', '0', '2', '3', '3', '0', '20', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '0', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('758990', 'an_alaran_field_warden', '', '97', '695', '1', '1', '10379', '0', '2', '14', '14', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '255', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '168', '0', '0', '0', '474', '1', '0', '0', '30', '0', '375', '375', '375', '375', '375', '375', '375', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('758991', 'a_breach_guard', '', '97', '644', '1', '22', '9579', '0', '2', '3', '3', '0', '3', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '152', '0', '0', '0', '462', '1', '0', '0', '30', '0', '366', '366', '366', '366', '366', '366', '366', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
)L547_5";
  s += R"L547_6(  ('758992', 'a_nest_soldier', '', '97', '644', '1', '22', '10791', '0', '2', '3', '3', '0', '5', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '176', '0', '0', '0', '486', '1', '0', '0', '30', '0', '385', '385', '385', '385', '385', '385', '385', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('758993', 'the_nest_keeper', '', '102', '644', '1', '22', '10584', '0', '2', '3', '3', '0', '4', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '172', '0', '0', '0', '482', '1', '0', '0', '30', '0', '382', '382', '382', '382', '382', '382', '382', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('759980', 'an_expedition_quartermaster', '', '95', '695', '1', '1', '9975', '0', '2', '3', '3', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '3', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '12107', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '160', '0', '0', '0', '470', '1', '0', '0', '30', '0', '373', '373', '373', '373', '373', '373', '373', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('759981', 'a_transport_scout', '', '97', '696', '9', '1', '10584', '0', '2', '0', '0', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11523', '11523', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '172', '0', '0', '0', '482', '1', '0', '0', '30', '0', '382', '382', '382', '382', '382', '382', '382', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('759982', 'a_supply_warden', '', '97', '696', '15', '1', '11000', '0', '2', '0', '0', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '61', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '0', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('759983', 'a_salvage_guard', '', '97', '608', '1', '5', '11000', '0', '2', '7', '7', '0', '12', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '7', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '0', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('759984', 'the_transport_overseer', '', '102', '696', '1', '1', '10791', '0', '2', '2', '0', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11458', '10670', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '176', '0', '0', '0', '486', '1', '0', '0', '30', '0', '385', '385', '385', '385', '385', '385', '385', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('759986', 'an_expedition_dispatcher', '', '95', '695', '4', '1', '9975', '0', '2', '2', '2', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '2', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '12107', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '160', '0', '0', '0', '470', '1', '0', '0', '30', '0', '373', '373', '373', '373', '373', '373', '373', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('759987', 'a_court_lookout', '', '97', '696', '1', '1', '11000', '0', '2', '2', '0', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11458', '10670', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '0', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('759988', 'a_court_signal_keeper', '', '97', '696', '2', '1', '10791', '0', '2', '1', '1', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11802', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '176', '0', '0', '0', '486', '1', '0', '0', '30', '0', '385', '385', '385', '385', '385', '385', '385', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('759989', 'a_court_escort', '', '97', '696', '1', '1', '11424', '0', '2', '0', '0', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11458', '10670', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '188', '0', '0', '0', '499', '1', '0', '0', '30', '0', '394', '394', '394', '394', '394', '394', '394', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('759990', 'the_court_commander', '', '102', '696', '1', '1', '11424', '0', '2', '2', '0', '0', '7', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11458', '10670', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '188', '0', '0', '0', '499', '1', '0', '0', '30', '0', '394', '394', '394', '394', '394', '394', '394', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('760980', 'Chapterhouse_Advance_Scout', '', '100', '5', '3', '1', '11000', '0', '1', '3', '0', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '0', '1', '3', '0', '0', '3', '255', '0', '0', '0', '0', '0', '0', '0', '12148', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '1', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('760981', 'a_causeway_sentry', '', '97', '719', '1', '3', '10584', '0', '2', '1', '1', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '10654', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '172', '0', '0', '0', '482', '1', '0', '0', '30', '0', '382', '382', '382', '382', '382', '382', '382', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
)L547_6";
  s += R"L547_7(  ('760982', 'a_muster_sentry', '', '97', '60', '2', '3', '10584', '0', '2', '0', '0', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11846', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '172', '0', '0', '0', '482', '1', '0', '0', '30', '0', '382', '382', '382', '382', '382', '382', '382', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('760983', 'a_north_watch_guard', '', '97', '719', '1', '3', '10791', '0', '2', '2', '2', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '10619', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '176', '0', '0', '0', '486', '1', '0', '0', '30', '0', '385', '385', '385', '385', '385', '385', '385', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('760984', 'Captain_of_the_Closed_Road', '', '102', '60', '3', '3', '10791', '0', '2', '1', '1', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11664', '11441', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '176', '0', '0', '0', '486', '1', '0', '0', '30', '0', '385', '385', '385', '385', '385', '385', '385', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('760986', 'Chapterhouse_Court_Marshal', '', '100', '5', '3', '1', '11000', '0', '1', '3', '0', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '4', '-1', '', '19,1^20,1^24,1^25,1^35,1', '0', '0', '0', '1', '3', '0', '0', '3', '255', '0', '0', '0', '0', '0', '0', '0', '12148', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '1', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '100', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '0', '100', '0', '0', '1', '0', '0', '0'),
  ('760987', 'a_court_warder', '', '97', '60', '2', '3', '10791', '0', '2', '1', '1', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '11741', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '176', '0', '0', '0', '486', '1', '0', '0', '30', '0', '385', '385', '385', '385', '385', '385', '385', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('760988', 'a_defiled_warder', '', '97', '60', '3', '3', '10584', '0', '2', '0', '0', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '10616', '11440', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '172', '0', '0', '0', '482', '1', '0', '0', '30', '0', '382', '382', '382', '382', '382', '382', '382', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('760989', 'a_reliquary_warder', '', '97', '60', '3', '3', '10791', '0', '2', '1', '1', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '176', '0', '0', '0', '486', '1', '0', '0', '30', '0', '385', '385', '385', '385', '385', '385', '385', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  ('760990', 'Keeper_of_the_Silent_Court', '', '102', '60', '3', '3', '11000', '0', '2', '1', '1', '0', '6', '1', '0', '1', '0', '0', '0', '0', '0', '0', '-10', '0', '0', '0', '4', '-1', '', '', '25', '25', '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '0', '0', '0', '0', '0', '0', '0', '180', '0', '0', '0', '490', '1', '0', '0', '30', '1', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '100', '100', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '-1', '1', '100', '0', '0', '1', '0', '0', '0'),
  (753993, 'the_crownbound_overseer', '', 102, '469', '1', '7', '11211', '0', '2', '2', '2', '0', '8', '1', '0', '1', 0, 0, '0', '0', 0, 0, -10, 0, 0, '0', '4', '-1', '', '', 25, 25, '0', '0', '0', '0', '0', '0', '255', '0', '0', '0', '0', '0', '0', '0', '0', '0', 'IT10', '28', '28', '7', '1.25', '0', '0', '0', '0', '0', '0', '180', '0', '0', 0, '495', '1', '0', '0', '30', '0', '388', '388', '388', '388', '388', '388', '388', '0', '0', '1', '0', '1', '0', '0', '0', '0', '0', 0, 0, '0', '0', '0', '0', 0, '100', '100', '0', 0, '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '1', '0', '0', '0', '0', '0', '0', '0', '0', 1, '1', '0', '0', '-1', 1, '100', '0', '0', '1', '0', '0', '0');
-- npc_types: 11 row(s), upstream column list (40 columns)
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `gender`, `texture`, `helmtexture`, `size`, `loottable_id`, `merchant_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `qglobal`, `AC`, `attack_delay`, `version`, `emoteid`, `raid_target`, `skip_global_loot`, `flymode`, `always_aggro`) VALUES
  (757984, 'a_field_cache', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304103010, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0),
  (757989, 'a_dragonbone_chest', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304103013, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0),
  (753988, 'a_rivervale_supply_chest', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304103016, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0),
  (753994, 'a_ridge_watch_cache', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304103019, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0),
  (753999, 'an_assayer_supply_cache', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304103022, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0),
  (758989, 'a_root_study_cache', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304103029, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0),
  (758994, 'an_ant_breach_cache', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304103032, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0),
  (759985, 'a_recovered_transport_cache', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304104070, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0),
  (759991, 'a_sealed_dispatch_cache', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304104071, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0),
  (760985, 'a_recovered_patrol_cache', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304104170, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0),
  (760991, 'a_recovered_reliquary', '', '70', '378', 62, '5', '1', '2', '2', '0', '3', 304104171, 0, 0, 0, 0, 0, 0, '0', '0', '', '', 0, 0, 0, '35', '35', '35', '35', '35', 0, '335', '30', '20', 0, 0, 1, '0', 0);

-- ---------- spawngroup / spawn2 / spawnentry (version 21-23 mission actors only) ----------
-- spawngroup: 59 row(s), upstream column list (2 columns)
INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102361, 'Breeding Ancients officer'),
  (304102362, 'Breeding Ancients scout'),
  (304102363, 'Breeding Ancients sentinel'),
  (304102364, 'Breeding Ancients warden'),
  (304102365, 'Breeding Ancients chest'),
  (304102373, 'Zalikor a_brood_guard'),
  (304102374, 'Zalikor a_razorcrest_whelp'),
  (304102375, 'Zalikor an_emberjaw_whelp'),
  (304102376, 'Zalikor Zalikor'),
  (304102377, 'Zalikor a_dragonbone_chest'),
  (304102385, 'Rivervale Rivervale_courier'),
  (304102386, 'Rivervale a_valley_lookout'),
  (304102387, 'Rivervale a_ridge_signal_keeper'),
  (304102388, 'Rivervale the_valley_marshal'),
  (304102389, 'Rivervale a_rivervale_supply_chest'),
  (304102396, '22 a_ridge_runner'),
  (304102397, '22 a_ridge_watchman'),
  (304102398, '22 a_crownbound_watcher'),
  (304102399, '22 the_crownbound_overseer'),
  (304102400, '22 a_ridge_watch_cache'),
  (304102401, '23 a_tunnel_assayer'),
  (304102402, '23 a_lower_claim_guard'),
  (304102403, '23 an_upper_claim_guard'),
  (304102404, '23 the_claim_foreman'),
  (304102405, '23 an_assayer_supply_cache'),
  (304102420, 'Evantil 21 a_root_surveyor'),
  (304102421, 'Evantil 21 a_hollow_sentry'),
  (304102422, 'Evantil 21 a_graft_watcher'),
  (304102423, 'Evantil 21 the_graft_keeper'),
  (304102424, 'Evantil 21 a_root_study_cache'),
)L547_7";
  s += R"L547_8(  (304102425, 'Evantil 22 an_alaran_field_warden'),
  (304102426, 'Evantil 22 a_breach_guard'),
  (304102427, 'Evantil 22 a_nest_soldier'),
  (304102428, 'Evantil 22 the_nest_keeper'),
  (304102429, 'Evantil 22 an_ant_breach_cache'),
  (304104010, 'Grelleth 21 an_expedition_quartermaster'),
  (304104011, 'Grelleth 21 a_transport_scout'),
  (304104012, 'Grelleth 21 a_supply_warden'),
  (304104013, 'Grelleth 21 a_salvage_guard'),
  (304104014, 'Grelleth 21 the_transport_overseer'),
  (304104015, 'Grelleth 21 a_recovered_transport_cache'),
  (304104016, 'Grelleth 22 an_expedition_dispatcher'),
  (304104017, 'Grelleth 22 a_court_lookout'),
  (304104018, 'Grelleth 22 a_court_signal_keeper'),
  (304104019, 'Grelleth 22 a_court_escort'),
  (304104020, 'Grelleth 22 the_court_commander'),
  (304104021, 'Grelleth 22 a_sealed_dispatch_cache'),
  (304104110, 'Chapterhouse 21 Chapterhouse_Advance_Scout'),
  (304104111, 'Chapterhouse 21 a_causeway_sentry'),
  (304104112, 'Chapterhouse 21 a_muster_sentry'),
  (304104113, 'Chapterhouse 21 a_north_watch_guard'),
  (304104114, 'Chapterhouse 21 Captain_of_the_Closed_Road'),
  (304104115, 'Chapterhouse 21 a_recovered_patrol_cache'),
  (304104116, 'Chapterhouse 22 Chapterhouse_Court_Marshal'),
  (304104117, 'Chapterhouse 22 a_court_warder'),
  (304104118, 'Chapterhouse 22 a_defiled_warder'),
  (304104119, 'Chapterhouse 22 a_reliquary_warder'),
  (304104120, 'Chapterhouse 22 Keeper_of_the_Silent_Court'),
  (304104121, 'Chapterhouse 22 a_recovered_reliquary');
-- spawn2: 59 row(s), upstream column list (13 columns)
INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102366, 304102361, 'breedinggrounds', 21, -15.671, 52.944, -6.313, 0, 86400, 0, 0, 0, 1),
  (304102367, 304102362, 'breedinggrounds', 21, 34.349, 114.204, -27.257, 0, 90, 0, 0, 0, 1),
  (304102368, 304102363, 'breedinggrounds', 21, -69.551, 239.504, -25.542, 0, 90, 0, 0, 0, 1),
  (304102369, 304102364, 'breedinggrounds', 21, -180.851, 186.654, -49.211, 0, 90, 0, 0, 0, 1),
  (304102370, 304102365, 'breedinggrounds', 21, -32.351, 0.204, 3.008, 0, 86400, 0, 0, 0, 1),
  (304102378, 304102373, 'breedinggrounds', 22, 516, 418, 26.4743, 368, 86400, 0, 0, 0, 1),
  (304102379, 304102374, 'breedinggrounds', 22, 470, 523, 21.9054, 0, 90, 0, 0, 0, 1),
  (304102380, 304102375, 'breedinggrounds', 22, 449, 588, -24.1857, 0, 90, 0, 0, 0, 1),
  (304102381, 304102376, 'breedinggrounds', 22, 407, 715, -35.963, 24, 90, 0, 0, 0, 1),
  (304102382, 304102377, 'breedinggrounds', 22, 410, 650, -35.963, 64, 86400, 0, 0, 0, 1),
  (304102390, 304102385, 'xorbb', 21, -1040, -1410, 103.9175, 128, 86400, 0, 0, 0, 1),
  (304102391, 304102386, 'xorbb', 21, -1090, -1460, 104.0299, 120, 90, 0, 0, 0, 1),
  (304102392, 304102387, 'xorbb', 21, -1040, -1510, 104.8452, 0, 90, 0, 0, 0, 1),
  (304102393, 304102388, 'xorbb', 21, -1130, -1610, 104.3456, 48, 90, 0, 0, 0, 1),
  (304102394, 304102389, 'xorbb', 21, -973, -1410, 105.3798, 192, 86400, 0, 0, 0, 1),
  (304102406, 304102396, 'xorbb', 22, -856, -1380, 103.8845, 256, 86400, 0, 0, 0, 1),
  (304102407, 304102397, 'xorbb', 22, -803, -1410, 104.0928, 128, 90, 0, 0, 0, 1),
  (304102408, 304102398, 'xorbb', 22, -780, -1460, 104.9669, 0, 90, 0, 0, 0, 1),
  (304102409, 304102399, 'xorbb', 22, -780, -1560, 109.7551, 0, 90, 0, 0, 0, 1),
  (304102410, 304102400, 'xorbb', 22, -916, -1380, 105.7142, 192, 86400, 0, 0, 0, 1),
  (304102411, 304102401, 'xorbb', 23, -340, -95, -452.3013, 128, 86400, 0, 0, 0, 1),
  (304102412, 304102402, 'xorbb', 23, -410, -130, -452.3013, 128, 90, 0, 0, 0, 1),
  (304102413, 304102403, 'xorbb', 23, -410, -25, -452.3013, 128, 90, 0, 0, 0, 1),
  (304102414, 304102404, 'xorbb', 23, -480, 80, -452.3013, 0, 90, 0, 0, 0, 1),
  (304102415, 304102405, 'xorbb', 23, -340, -60, -452.3013, 192, 86400, 0, 0, 0, 1),
  (304102431, 304102420, 'eviltree', 21, -100, -650, 8.7036, 128, 86400, 0, 0, 0, 1),
  (304102432, 304102421, 'eviltree', 21, -160, -610, 2.7205, 0, 90, 0, 0, 0, 1),
  (304102433, 304102422, 'eviltree', 21, -100, -570, -0.5948, 0, 90, 0, 0, 0, 1),
  (304102434, 304102423, 'eviltree', 21, -160, -450, 0.4037, 0, 90, 0, 0, 0, 1),
  (304102435, 304102424, 'eviltree', 21, -40, -690, 3.5757, 128, 86400, 0, 0, 0, 1),
  (304102436, 304102425, 'eviltree', 22, 110, -650, 11.1067, 128, 86400, 0, 0, 0, 1),
  (304102437, 304102426, 'eviltree', 22, 160, -610, 4.2278, 0, 90, 0, 0, 0, 1),
  (304102438, 304102427, 'eviltree', 22, 55, -570, -1.8845, 0, 90, 0, 0, 0, 1),
  (304102439, 304102428, 'eviltree', 22, 55, -450, -5.9929, 0, 90, 0, 0, 0, 1),
  (304102440, 304102429, 'eviltree', 22, 160, -690, 19.9263, 128, 86400, 0, 0, 0, 1),
  (304104040, 304104010, 'grelleth', 21, 410, 1700, 7.1976, 128, 86400, 0, 0, 0, 1),
  (304104041, 304104011, 'grelleth', 21, 445, 1728, 7.6013, 0, 90, 0, 0, 0, 1),
  (304104042, 304104012, 'grelleth', 21, 410, 1760, 7.1938, 0, 90, 0, 0, 0, 1),
  (304104043, 304104013, 'grelleth', 21, 440, 1800, 6.7116, 0, 90, 0, 0, 0, 1),
  (304104044, 304104014, 'grelleth', 21, 410, 1830, 7.7608, 0, 90, 0, 0, 0, 1),
  (304104045, 304104015, 'grelleth', 21, 365, 1725, 7.1637, 128, 86400, 0, 0, 0, 1),
  (304104046, 304104016, 'grelleth', 22, 265, 2900, 11.4705, 128, 86400, 0, 0, 0, 1),
  (304104047, 304104017, 'grelleth', 22, 310, 2920, 10.0661, 0, 90, 0, 0, 0, 1),
  (304104048, 304104018, 'grelleth', 22, 330, 2950, 9.3292, 0, 90, 0, 0, 0, 1),
  (304104049, 304104019, 'grelleth', 22, 310, 2980, 9.6132, 0, 90, 0, 0, 0, 1),
  (304104050, 304104020, 'grelleth', 22, 280, 3030, 10.4586, 0, 90, 0, 0, 0, 1),
  (304104051, 304104021, 'grelleth', 22, 265, 2935, 11.1814, 128, 86400, 0, 0, 0, 1),
  (304104140, 304104110, 'chapterhouse', 21, -74, -126, -2.04607, 347, 86400, 0, 0, 0, 1),
  (304104141, 304104111, 'chapterhouse', 21, 0, -85, -2.07076, 250, 90, 0, 0, 0, 1),
  (304104142, 304104112, 'chapterhouse', 21, -60, 65, -2.07077, 250, 90, 0, 0, 0, 1),
  (304104143, 304104113, 'chapterhouse', 21, 48, 94, -2.07074, 250, 90, 0, 0, 0, 1),
  (304104144, 304104114, 'chapterhouse', 21, 91, 136, -2.07071, 385, 90, 0, 0, 0, 1),
  (304104145, 304104115, 'chapterhouse', 21, -75, -145, -2.04607, 0, 86400, 0, 0, 0, 1),
  (304104146, 304104116, 'chapterhouse', 22, 65, 205, -2.04607, 253, 86400, 0, 0, 0, 1),
  (304104147, 304104117, 'chapterhouse', 22, 81, 268, -2.07079, 129, 90, 0, 0, 0, 1),
  (304104148, 304104118, 'chapterhouse', 22, 35, 218, -2.04607, 129, 90, 0, 0, 0, 1),
  (304104149, 304104119, 'chapterhouse', 22, 165, 225, -2.07069, 320, 90, 0, 0, 0, 1),
  (304104150, 304104120, 'chapterhouse', 22, 239, 193, -1.61872, 467, 90, 0, 0, 0, 1),
  (304104151, 304104121, 'chapterhouse', 22, 91, 231, -2.04607, 457, 86400, 0, 0, 0, 1);
-- spawnentry: 59 row(s), upstream column list (4 columns)
INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102361, 757980, 100, 1),
  (304102362, 757981, 100, 1),
  (304102363, 757982, 100, 1),
  (304102364, 757983, 100, 1),
  (304102365, 757984, 100, 1),
  (304102373, 757985, 100, 1),
  (304102374, 757986, 100, 1),
  (304102375, 757987, 100, 1),
  (304102376, 757988, 100, 1),
  (304102377, 757989, 100, 1),
  (304102385, 753985, 100, 1),
  (304102386, 753986, 100, 1),
  (304102387, 753987, 100, 1),
  (304102388, 753989, 100, 1),
  (304102389, 753988, 100, 1),
  (304102396, 753990, 100, 1),
  (304102397, 753991, 100, 1),
  (304102398, 753992, 100, 1),
  (304102399, 753993, 100, 1),
  (304102400, 753994, 100, 1),
  (304102401, 753995, 100, 1),
  (304102402, 753996, 100, 1),
  (304102403, 753997, 100, 1),
  (304102404, 753998, 100, 1),
  (304102405, 753999, 100, 1),
  (304102420, 758985, 100, 1),
  (304102421, 758986, 100, 1),
  (304102422, 758987, 100, 1),
  (304102423, 758988, 100, 1),
  (304102424, 758989, 100, 1),
  (304102425, 758990, 100, 1),
  (304102426, 758991, 100, 1),
  (304102427, 758992, 100, 1),
  (304102428, 758993, 100, 1),
  (304102429, 758994, 100, 1),
  (304104010, 759980, 100, 1),
  (304104011, 759981, 100, 1),
  (304104012, 759982, 100, 1),
  (304104013, 759983, 100, 1),
  (304104014, 759984, 100, 1),
  (304104015, 759985, 100, 1),
  (304104016, 759986, 100, 1),
  (304104017, 759987, 100, 1),
  (304104018, 759988, 100, 1),
  (304104019, 759989, 100, 1),
  (304104020, 759990, 100, 1),
  (304104021, 759991, 100, 1),
  (304104110, 760980, 100, 1),
  (304104111, 760981, 100, 1),
  (304104112, 760982, 100, 1),
  (304104113, 760983, 100, 1),
  (304104114, 760984, 100, 1),
  (304104115, 760985, 100, 1),
  (304104116, 760986, 100, 1),
  (304104117, 760987, 100, 1),
  (304104118, 760988, 100, 1),
  (304104119, 760989, 100, 1),
  (304104120, 760990, 100, 1),
  (304104121, 760991, 100, 1);

-- ---------- loottable / lootdrop / entries (mission caches) ----------
-- loottable: 13 row(s), upstream column list (2 columns)
INSERT INTO `loottable` (`id`, `name`) VALUES
  (304103010, 'Breeding Ancients field cache'),
  (304103013, 'Zalikor dragonbone chest'),
  (304103016, 'Rivervale supply chest'),
  (304103025, 'Find the Gems sample: Bloodstone'),
  (304103027, 'Find the Gems sample: Star Ruby'),
  (304103019, 'The Return of King Xorbb supply cache'),
  (304103022, 'Find the Gems... Or Die! supply cache'),
  (304103029, 'Fear Not field cache'),
  (304103032, 'Evantil: Heart of the Oak field cache'),
  (304104070, 'The Machinations of Kotul field cache'),
  (304104071, 'The Queen''s Decree field cache'),
  (304104170, 'Run, You Fools! field cache'),
  (304104171, 'A Matter of Life and Death field cache');
-- lootdrop: 24 row(s), upstream column list (2 columns)
INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304103011, 'Breeding Ancients gear'),
  (304103012, 'Breeding Ancients Dreadmotes'),
  (304103014, 'Zalikor gear'),
  (304103015, 'Zalikor motes'),
  (304103017, 'Rivervale gear'),
  (304103018, 'Rivervale motes'),
  (304103026, 'Bloodstone'),
  (304103028, 'Star Ruby'),
  (304103020, 'The Return of King Xorbb gear'),
  (304103021, 'The Return of King Xorbb Dreadmotes'),
  (304103023, 'Find the Gems... Or Die! gear'),
  (304103024, 'Find the Gems... Or Die! Dreadmotes'),
  (304103030, 'Fear Not gear'),
  (304103031, 'Fear Not mote'),
  (304103033, 'Evantil: Heart of the Oak gear'),
  (304103034, 'Evantil: Heart of the Oak mote'),
  (304104080, 'The Machinations of Kotul gear'),
  (304104081, 'The Machinations of Kotul mote'),
  (304104082, 'The Queen''s Decree gear'),
  (304104083, 'The Queen''s Decree mote'),
  (304104180, 'Run, You Fools! gear'),
  (304104181, 'Run, You Fools! mote'),
  (304104182, 'A Matter of Life and Death gear'),
  (304104183, 'A Matter of Life and Death mote');
-- loottable_entries: 24 row(s), upstream column list (6 columns)
INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304103010, 304103011, 1, 1, 1, 100),
  (304103010, 304103012, 1, 1, 1, 100),
  (304103013, 304103014, 1, 1, 1, 100),
)L547_8";
  s += R"L547_9(  (304103013, 304103015, 1, 1, 1, 100),
  (304103016, 304103017, 1, 1, 1, 100),
  (304103016, 304103018, 1, 1, 1, 100),
  (304103025, 304103026, 1, 1, 1, 100),
  (304103027, 304103028, 1, 1, 1, 100),
  (304103019, 304103020, 1, 1, 1, 100),
  (304103019, 304103021, 1, 1, 1, 100),
  (304103022, 304103023, 1, 1, 1, 100),
  (304103022, 304103024, 1, 1, 1, 100),
  (304103029, 304103030, 1, 1, 1, 100),
  (304103029, 304103031, 1, 1, 1, 100),
  (304103032, 304103033, 1, 1, 1, 100),
  (304103032, 304103034, 1, 1, 1, 100),
  (304104070, 304104080, 1, 1, 1, 100),
  (304104070, 304104081, 1, 1, 1, 100),
  (304104071, 304104082, 1, 1, 1, 100),
  (304104071, 304104083, 1, 1, 1, 100),
  (304104170, 304104180, 1, 1, 1, 100),
  (304104170, 304104181, 1, 1, 1, 100),
  (304104171, 304104182, 1, 1, 1, 100),
  (304104171, 304104183, 1, 1, 1, 100);
-- lootdrop_entries: 147 row(s), upstream column list (5 columns)
INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304103011, 133127, 1, 1, 1),
  (304103011, 132936, 1, 1, 1),
  (304103011, 132920, 1, 1, 1),
  (304103011, 133121, 1, 1, 1),
  (304103011, 133083, 1, 1, 1),
  (304103011, 132914, 1, 1, 1),
  (304103011, 133887, 1, 1, 1),
  (304103011, 133099, 1, 1, 1),
  (304103011, 132911, 1, 1, 1),
  (304103011, 132948, 1, 1, 1),
  (304103012, 76551, 1, 1, 1),
  (304103012, 76552, 1, 1, 1),
  (304103012, 76553, 1, 1, 1),
  (304103012, 76554, 1, 1, 1),
  (304103014, 133123, 1, 1, 1),
  (304103014, 132925, 1, 1, 1),
  (304103014, 133889, 1, 1, 1),
  (304103014, 132937, 1, 1, 1),
  (304103014, 133114, 1, 1, 1),
  (304103014, 132947, 1, 1, 1),
  (304103014, 133089, 1, 1, 1),
  (304103014, 132913, 1, 1, 1),
  (304103014, 132940, 1, 1, 1),
  (304103014, 133176, 1, 1, 1),
  (304103015, 76551, 1, 1, 1),
  (304103015, 76552, 1, 1, 1),
  (304103015, 76553, 1, 1, 1),
  (304103015, 76554, 1, 1, 1),
  (304103017, 132919, 1, 1, 1),
  (304103017, 133080, 1, 1, 1),
  (304103017, 135613, 1, 1, 1),
  (304103017, 132910, 1, 1, 1),
  (304103017, 132929, 1, 1, 1),
  (304103017, 132932, 1, 1, 1),
  (304103017, 133133, 1, 1, 1),
  (304103018, 76551, 1, 1, 1),
  (304103018, 76552, 1, 1, 1),
  (304103018, 76553, 1, 1, 1),
  (304103018, 76554, 1, 1, 1),
  (304103026, 10019, 1, 1, 1),
  (304103028, 10032, 1, 1, 1),
  (304103020, 133881, 1, 1, 1),
  (304103020, 133101, 1, 1, 1),
  (304103020, 132906, 1, 1, 1),
  (304103020, 133115, 1, 1, 1),
  (304103020, 135610, 1, 1, 1),
  (304103021, 76551, 1, 1, 1),
  (304103021, 76552, 1, 1, 1),
  (304103021, 76553, 1, 1, 1),
  (304103021, 76554, 1, 1, 1),
  (304103023, 133087, 1, 1, 1),
  (304103023, 133880, 1, 1, 1),
  (304103023, 133128, 1, 1, 1),
  (304103023, 133106, 1, 1, 1),
  (304103023, 132922, 1, 1, 1),
  (304103023, 133131, 1, 1, 1),
  (304103023, 132916, 1, 1, 1),
  (304103023, 133107, 1, 1, 1),
  (304103023, 132953, 1, 1, 1),
  (304103023, 133168, 1, 1, 1),
  (304103024, 76551, 1, 1, 1),
  (304103024, 76552, 1, 1, 1),
  (304103024, 76553, 1, 1, 1),
  (304103024, 76554, 1, 1, 1),
  (304103030, 133084, 1, 1, 1),
  (304103030, 133883, 1, 1, 1),
  (304103030, 132954, 1, 1, 1),
  (304103030, 133118, 1, 1, 1),
  (304103030, 133122, 1, 1, 1),
  (304103030, 132952, 1, 1, 1),
  (304103030, 133109, 1, 1, 1),
  (304103030, 133166, 1, 1, 1),
  (304103030, 132942, 1, 1, 1),
  (304103030, 133100, 1, 1, 1),
  (304103030, 132923, 1, 1, 1),
  (304103031, 76551, 1, 1, 1),
  (304103031, 76552, 1, 1, 1),
  (304103031, 76553, 1, 1, 1),
  (304103031, 76554, 1, 1, 1),
  (304103033, 132917, 1, 1, 1),
  (304103033, 135611, 1, 1, 1),
  (304103033, 132945, 1, 1, 1),
  (304103033, 133092, 1, 1, 1),
  (304103033, 133109, 1, 1, 1),
  (304103033, 133088, 1, 1, 1),
  (304103033, 133129, 1, 1, 1),
  (304103033, 132939, 1, 1, 1),
  (304103033, 133112, 1, 1, 1),
  (304103033, 132924, 1, 1, 1),
  (304103034, 76551, 1, 1, 1),
  (304103034, 76552, 1, 1, 1),
  (304103034, 76553, 1, 1, 1),
  (304103034, 76554, 1, 1, 1),
  (304104080, 133877, 1, 1, 1),
  (304104080, 133082, 1, 1, 1),
  (304104080, 135614, 1, 1, 1),
  (304104080, 133120, 1, 1, 1),
  (304104080, 133890, 1, 1, 1),
  (304104080, 133132, 1, 1, 1),
  (304104080, 132915, 1, 1, 1),
  (304104080, 132931, 1, 1, 1),
  (304104080, 132918, 1, 1, 1),
  (304104080, 132943, 1, 1, 1),
  (304104081, 76551, 1, 1, 1),
  (304104081, 76552, 1, 1, 1),
  (304104081, 76553, 1, 1, 1),
  (304104081, 76554, 1, 1, 1),
  (304104082, 133095, 1, 1, 1),
  (304104082, 133110, 1, 1, 1),
  (304104082, 133103, 1, 1, 1),
  (304104082, 132926, 1, 1, 1),
  (304104082, 133086, 1, 1, 1),
  (304104082, 132941, 1, 1, 1),
  (304104082, 133167, 1, 1, 1),
  (304104082, 132949, 1, 1, 1),
  (304104082, 133093, 1, 1, 1),
  (304104082, 132951, 1, 1, 1),
  (304104083, 76551, 1, 1, 1),
  (304104083, 76552, 1, 1, 1),
  (304104083, 76553, 1, 1, 1),
  (304104083, 76554, 1, 1, 1),
  (304104180, 132912, 1, 1, 1),
  (304104180, 132927, 1, 1, 1),
  (304104180, 132934, 1, 1, 1),
  (304104180, 133090, 1, 1, 1),
  (304104180, 133097, 1, 1, 1),
  (304104180, 133111, 1, 1, 1),
  (304104180, 133125, 1, 1, 1),
  (304104180, 133875, 1, 1, 1),
  (304104181, 76551, 1, 1, 1),
  (304104181, 76552, 1, 1, 1),
  (304104181, 76553, 1, 1, 1),
  (304104181, 76554, 1, 1, 1),
  (304104182, 132905, 1, 1, 1),
  (304104182, 132921, 1, 1, 1),
  (304104182, 132930, 1, 1, 1),
  (304104182, 132938, 1, 1, 1),
  (304104182, 132946, 1, 1, 1),
  (304104182, 133097, 1, 1, 1),
  (304104182, 133102, 1, 1, 1),
  (304104182, 133105, 1, 1, 1),
  (304104182, 133119, 1, 1, 1),
  (304104182, 135616, 1, 1, 1),
  (304104183, 76551, 1, 1, 1),
  (304104183, 76552, 1, 1, 1),
  (304104183, 76553, 1, 1, 1),
  (304104183, 76554, 1, 1, 1);

-- ---------- tasks + activities (enabled forced to 0) ----------
-- tasks: 4 row(s), upstream column list (15 columns)
INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `min_level`, `min_players`, `max_players`, `repeatable`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (3040488, 2, 0, 'A Chilling Rescue', 'Heat the rescue line and find the missing surveyor.', 187500, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040489, 2, 0, 'Treading Lightly', 'Walk the shelves surveyed by Asupi and record two observations.', 337500, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040490, 2, 0, 'Eggs as Bait', 'Help the broodmother expose the predators hunting her clutches.', 225000, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040491, 1, 21600, 'The Rise of the Ancients', 'Retake the surveyed chamber and contain the rift.', 450000, 85, 3, 6, 1, 3040491, 21600, 920400, 1, 0);
-- tasks: 4 row(s), upstream column list (15 columns)
INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `reward_method`, `min_level`, `min_players`, `max_players`, `repeatable`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (3040492, 1, 21600, 'Zalikor''s Lair', 'Clear the brood''s escape route and defeat Zalikor.', 3, 85, 3, 6, 1, 3040492, 21600, 920401, 6, 0),
  (3040493, 1, 21600, 'The Battle for Rivervale', 'Clear the messenger road before the valley patrol cuts it off.', 0, 85, 3, 6, 1, 3040493, 21600, 920402, 6, 0),
  (3040494, 1, 21600, 'The Return of King Xorbb', 'Quiet the ridge watch before the crownbound overseer closes the upper path.', 0, 85, 3, 6, 1, 3040494, 21600, 920403, 6, 0),
  (3040495, 1, 21600, 'Find the Gems... Or Die!', 'Recover two missing samples and secure the assay station.', 0, 85, 3, 6, 1, 3040495, 21600, 920404, 6, 0);
-- tasks: 14 row(s), upstream column list (16 columns)
INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `reward_method`, `cash_reward`, `min_level`, `min_players`, `max_players`, `repeatable`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (3040520, 1, 0, 'Fun with Fungus', 'Compare two fungus beds and report which saplings are disturbing them.', 3, 0, 85, 1, 6, 0, 0, 0, 0, -1, 0),
  (3040521, 2, 0, 'What a Mess', 'Help Tally make the upper path safe after the ants scatter its markers.', 0, 0, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040522, 2, 0, 'Forbidden Fruit', 'Trace the contamination at the fruit bough and clear the feeders.', 0, 262500, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040523, 2, 0, 'Searching for a Cure', 'Trace the feeding site in Evantil and bring the results back to Yioan.', 3, 0, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040524, 1, 21600, 'Fear Not', 'Clear the root hollow and stop the graft keeper.', 0, 375000, 85, 3, 6, 1, 3040524, 21600, 920405, 6, 0),
  (3040525, 1, 21600, 'Evantil: Heart of the Oak', 'Reopen the field trail by clearing the ant breach and defeating the nest keeper.', 0, 450000, 85, 3, 6, 1, 3040525, 21600, 920406, 6, 0),
  (3040526, 1, 0, 'Rise of the Swinetor', 'Map the tracks just beyond the camp and tell Reena what the patrols are doing.', 0, 150000, 85, 1, 6, 0, 0, 0, 0, -1, 0),
  (3040527, 1, 0, 'Dirty Tactics', 'Warn Ain and clear the scouts before inspecting their approach to the camp.', 0, 187500, 85, 1, 6, 0, 0, 0, 0, -1, 0),
  (3040528, 1, 0, 'Double Trouble', 'Coordinate with Relco to break the teams that train and control the forward beasts.', 0, 0, 85, 1, 6, 0, 0, 0, 0, -1, 0),
  (3040529, 1, 0, 'Halt of Decay', 'Locate the edge of the warded ground and interrupt the priests monitoring it.', 0, 150000, 85, 1, 6, 0, 0, 0, 0, -1, 0),
  (3040530, 1, 0, 'Raw Aggression', 'Use Sherri’s survey to push back the palace guard before it reinforces the crossing.', 0, 150000, 85, 1, 6, 0, 0, 0, 0, -1, 0),
  (3040531, 1, 0, 'The Art of War', 'Track evidence of supplies being moved toward the palace and confirm the plan with Ain.', 0, 112500, 85, 1, 6, 0, 0, 0, 0, -1, 0),
  (3040532, 1, 21600, 'The Machinations of Kotul', 'Stop an isolated transport operation before its officer can secure the loading ground.', 0, 225000, 85, 3, 6, 1, 3040532, 21600, 920407, 7, 0),
  (3040533, 1, 21600, 'The Queen''s Decree', 'Disrupt a court order by clearing its signal outpost and confronting the commander sent to enforce it.', 0, 225000, 85, 3, 6, 1, 3040533, 21600, 920408, 7, 0);
-- tasks: 8 row(s), upstream column list (17 columns)
INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `reward_method`, `reward_id_list`, `cash_reward`, `min_level`, `min_players`, `max_players`, `repeatable`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (3040534, 2, 0, 'Infiltrating the Burning Dead', 'Sir Birton needs verified reports from the crews beneath Chapterhouse. Use the Burning Dead Robes to keep your cover.', 0, '', 450000, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040535, 2, 0, 'Undead Maintenance', 'Inspect the lower bay for Yarin and make it safe for the next shift.', 0, '', 0, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040536, 2, 0, 'Breaking Bones', 'Clear Plinki’s storage detail and count the abandoned supplies.', 0, '', 0, 85, 1, 1, 0, 0, 0, 0, -1, 0),
)L547_9";
  s += R"L547_10(  (3040537, 2, 0, 'Organ Trail', 'Trace the missing material through the lower galleries for Orson.', 0, '', 0, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040538, 2, 0, 'Operation', 'Bertrand needs the intake records checked. Bring Gertrude a report once the workroom is secure.', 0, '70735', 112500, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040539, 2, 0, 'Dead Gnomes Tell No Tales... Or Do They?', 'Help Wilfred trace the missing workers from their last station to the old lower rooms.', 0, '', 150000, 85, 1, 1, 0, 0, 0, 0, -1, 0),
  (3040540, 1, 21600, 'Run, You Fools!', 'Break the watch that is trapping travelers in the north yard.', 0, '', 150000, 85, 3, 6, 1, 3040540, 21600, 920409, 7, 0),
  (3040541, 1, 21600, 'A Matter of Life and Death', 'Interrupt the ward stations that sustain the old court and expose its keeper.', 0, '', 300000, 85, 3, 6, 1, 3040541, 21600, 920410, 7, 0);
-- task_activities: 144 row(s), upstream column list (18 columns)
INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (3040488, 0, -1, 0, 2, 'Clear scavengers from the rescue supply line', 0, 2, 'Clear scavengers from the rescue supply line', '757021|757039|757046', '757', 0, 0, 0, 0, 0, 0, 0),
  (3040488, 1, -1, 1, 4, 'Make contact with the stranded surveyor', 0, 1, 'Make contact with the stranded surveyor', '757017', '757', 0, 0, 0, 0, 0, 0, 0),
  (3040488, 2, -1, 2, 4, 'Report the recovery to Foreman Sukar', 0, 1, 'Report the recovery to Foreman Sukar', '757003', '757', 0, 0, 0, 0, 0, 0, 0),
  (3040489, 0, -1, 0, 4, 'Ask Asupi about the quiet route', 0, 1, 'Ask Asupi about the quiet route', '757035', '757', 0, 0, 0, 0, 0, 0, 0),
  (3040489, 1, -1, 1, 5, 'Survey the lower shelf above the clutches', 0, 1, 'Survey the lower shelf above the clutches', NULL, '757', 0, 73.449, 251.50400000000002, -30.535, 89.449, 267.504, -20.535),
  (3040489, 2, -1, 2, 5, 'Survey the upper shelf beyond the bend', 0, 1, 'Survey the upper shelf beyond the bend', NULL, '757', 0, 147, 330, -30.542, 163, 346, -20.542),
  (3040489, 3, -1, 3, 4, 'Report both bearings to Foreman Sukar', 0, 1, 'Report both bearings to Foreman Sukar', '757003', '757', 0, 0, 0, 0, 0, 0, 0),
  (3040490, 0, -1, 0, 4, 'Hear the broodmother''s plan for the decoy', 0, 1, 'Hear the broodmother''s plan for the decoy', '757047', '757', 0, 0, 0, 0, 0, 0, 0),
  (3040490, 1, -1, 1, 5, 'Check the decoy shelf for predator tracks', 0, 1, 'Check the decoy shelf for predator tracks', NULL, '757', 0, 286, 1193.75, -43.518, 302, 1209.75, -33.518),
  (3040490, 2, -1, 2, 2, 'Drive off the predators hunting the clutches', 0, 2, 'Drive off the predators hunting the clutches', '757062|757063|757065', '757', 0, 0, 0, 0, 0, 0, 0),
  (3040490, 3, -1, 3, 4, 'Tell the broodmother what you found', 0, 1, 'Tell the broodmother what you found', '757047', '757', 0, 0, 0, 0, 0, 0, 0),
  (3040490, 4, -1, 4, 4, 'Bring the evidence back to Foreman Sukar', 0, 1, 'Bring the evidence back to Foreman Sukar', '757003', '757', 0, 0, 0, 0, 0, 0, 0),
  (3040491, 0, -1, 0, 4, 'Listen to the survey captain''s briefing', 0, 1, 'Listen to the survey captain''s briefing', '757980', '757', 21, 0, 0, 0, 0, 0, 0),
  (3040491, 1, -1, 1, 2, 'Defeat the fearbind scout', 0, 1, 'Defeat the fearbind scout', '757981', '757', 21, 0, 0, 0, 0, 0, 0),
  (3040491, 2, -1, 1, 2, 'Defeat the cairn sentinel', 0, 1, 'Defeat the cairn sentinel', '757982', '757', 21, 0, 0, 0, 0, 0, 0),
  (3040491, 3, -1, 2, 5, 'Inspect the rift at the bend in the cavern', 0, 1, 'Inspect the rift at the bend in the cavern', NULL, '757', 21, -129.751, 269.344, -32.908, -113.751, 285.344, -22.908),
  (3040491, 4, -1, 3, 2, 'Defeat the rift warden', 0, 1, 'Defeat the rift warden', '757983', '757', 21, 0, 0, 0, 0, 0, 0),
  (3040491, 5, -1, 4, 4, 'Give the survey captain your report', 0, 1, 'Give the survey captain your report', '757980', '757', 21, 0, 0, 0, 0, 0, 0),
  (3040491, 6, -1, 5, 11, 'Open the field cache', 2, 1, 'Open the field cache', '757984', '757', 21, 0, 0, 0, 0, 0, 0),
  (3040492, 0, -1, 0, 4, 'Speak with the brood guard', 0, 1, 'Speak with the brood guard', '757985', '757', 22, 0, 0, 0, 0, 0, 0),
  (3040492, 1, -1, 1, 2, 'Defeat the razorcrest whelp', 0, 1, 'Defeat the razorcrest whelp', '757986', '757', 22, 0, 0, 0, 0, 0, 0),
  (3040492, 2, -1, 1, 2, 'Defeat the emberjaw whelp', 0, 1, 'Defeat the emberjaw whelp', '757987', '757', 22, 0, 0, 0, 0, 0, 0),
  (3040492, 3, -1, 2, 5, 'Inspect the lower bend', 0, 1, 'Inspect the lower bend', NULL, '757', 22, 408, 606, -41.963, 432, 630, -29.963),
  (3040492, 4, -1, 3, 2, 'Defeat Zalikor', 0, 1, 'Defeat Zalikor', '757988', '757', 22, 0, 0, 0, 0, 0, 0),
  (3040492, 5, -1, 4, 5, 'Return to the brood''s cache', 0, 1, 'Return to the brood''s cache', NULL, '757', 22, 398, 638, -41.963, 422, 662, -29.963),
  (3040492, 6, -1, 5, 11, 'Open the dragonbone chest', 2, 1, 'Open the dragonbone chest', '757989', '757', 22, 0, 0, 0, 0, 0, 0),
  (3040493, 0, -1, 0, 4, 'Speak with the Rivervale courier', 0, 1, 'Speak with the Rivervale courier', '753985', '753', 21, 0, 0, 0, 0, 0, 0),
  (3040493, 1, -1, 1, 2, 'Defeat the valley lookout', 0, 1, 'Defeat the valley lookout', '753986', '753', 21, 0, 0, 0, 0, 0, 0),
  (3040493, 2, -1, 1, 2, 'Defeat the ridge signal keeper', 0, 1, 'Defeat the ridge signal keeper', '753987', '753', 21, 0, 0, 0, 0, 0, 0),
  (3040493, 3, -1, 2, 5, 'Inspect the ridge marker along the messenger road', 0, 1, 'Inspect the ridge marker along the messenger road', NULL, '753', 21, -1102, -1572, 98.959, -1078, -1548, 110.959),
  (3040493, 4, -1, 3, 2, 'Defeat the valley marshal', 0, 1, 'Defeat the valley marshal', '753989', '753', 21, 0, 0, 0, 0, 0, 0),
  (3040493, 5, -1, 4, 4, 'Report that the road is clear', 0, 1, 'Report that the road is clear', '753985', '753', 21, 0, 0, 0, 0, 0, 0),
  (3040493, 6, -1, 5, 11, 'Open the supply chest', 2, 1, 'Open the supply chest', '753988', '753', 21, 0, 0, 0, 0, 0, 0),
  (3040520, 0, -1, 0, 4, 'Get the survey bearings from Gevani', 0, 1, 'Get the survey bearings from Gevani', '758027', '758', 0, 0, 0, 0, 0, 0, 0),
  (3040520, 1, -1, 1, 5, 'Survey the western fungus bed', 0, 1, 'Survey the western fungus bed', NULL, '758', 0, -112, -622, -3.0146, -88, -598, 8.9854),
  (3040520, 2, -1, 2, 5, 'Survey the eastern fungus bed', 0, 1, 'Survey the eastern fungus bed', NULL, '758', 0, 43, -542, -11.5747, 67, -518, 0.4253),
  (3040520, 3, -1, 3, 2, 'Clear two of the saplings affecting the beds', 0, 2, 'Clear two of the saplings affecting the beds', '758011|758015|758016', '758', 0, 0, 0, 0, 0, 0, 0),
  (3040520, 4, -1, 4, 4, 'Report the findings to Gevani', 0, 1, 'Report the findings to Gevani', '758027', '758', 0, 0, 0, 0, 0, 0, 0),
  (3040521, 0, -1, 0, 5, 'Inspect the branch beside Tally', 0, 1, 'Inspect the branch beside Tally', NULL, '758', 0, 33, -132, 964.169, 57, -108, 976.169),
  (3040521, 1, -1, 1, 2, 'Clear two ants near the upper path', 0, 2, 'Clear two ants near the upper path', '758046|758053', '758', 0, 0, 0, 0, 0, 0, 0),
  (3040521, 2, -1, 2, 4, 'Report the path condition to Tally', 0, 1, 'Report the path condition to Tally', '758052', '758', 0, 0, 0, 0, 0, 0, 0),
  (3040522, 0, -1, 0, 5, 'Inspect the fruit bough', 0, 1, 'Inspect the fruit bough', NULL, '758', 0, -12, 28, 1160.559, 12, 52, 1172.559),
  (3040522, 1, -1, 1, 2, 'Drive off the tree frogs feeding near the bough', 0, 1, 'Drive off the tree frogs feeding near the bough', '758036', '758', 0, 0, 0, 0, 0, 0, 0),
  (3040522, 2, -1, 2, 4, 'Report the condition of the fruit bough to Bally', 0, 1, 'Report the condition of the fruit bough to Bally', '758061', '758', 0, 0, 0, 0, 0, 0, 0),
  (3040523, 0, -1, 0, 5, 'Inspect the feeding site near the upper bough', 0, 1, 'Inspect the feeding site near the upper bough', NULL, '758', 0, 36, 3, 1160.559, 60, 27, 1172.559),
  (3040523, 1, -1, 1, 2, 'Clear two wretched Alarans around the site', 0, 2, 'Clear two wretched Alarans around the site', '758037|758039|758040', '758', 0, 0, 0, 0, 0, 0, 0),
  (3040523, 2, -1, 2, 4, 'Report the observations to Yioan', 0, 1, 'Report the observations to Yioan', '728985', '728', 0, 0, 0, 0, 0, 0, 0),
  (3040524, 0, -1, 0, 4, 'Meet the field guide', 0, 1, 'Meet the field guide', '758985', '758', 21, 0, 0, 0, 0, 0, 0),
  (3040524, 1, -1, 1, 2, 'Defeat the first sentry', 0, 1, 'Defeat the first sentry', '758986', '758', 21, 0, 0, 0, 0, 0, 0),
  (3040524, 2, -1, 1, 2, 'Defeat the second sentry', 0, 1, 'Defeat the second sentry', '758987', '758', 21, 0, 0, 0, 0, 0, 0),
  (3040524, 3, -1, 2, 5, 'Inspect the marked terrain', 0, 1, 'Inspect the marked terrain', NULL, '758', 21, -172, -542, -10.1014, -148, -518, 1.8986),
  (3040524, 4, -1, 3, 2, 'Defeat the keeper', 0, 1, 'Defeat the keeper', '758988', '758', 21, 0, 0, 0, 0, 0, 0),
  (3040524, 5, -1, 4, 4, 'Report to the field guide', 0, 1, 'Report to the field guide', '758985', '758', 21, 0, 0, 0, 0, 0, 0),
  (3040524, 6, -1, 5, 11, 'Open the field cache', 2, 1, 'Open the field cache', '758989', '758', 21, 0, 0, 0, 0, 0, 0),
  (3040525, 0, -1, 0, 4, 'Meet the field guide', 0, 1, 'Meet the field guide', '758990', '758', 22, 0, 0, 0, 0, 0, 0),
  (3040525, 1, -1, 1, 2, 'Defeat the first sentry', 0, 1, 'Defeat the first sentry', '758991', '758', 22, 0, 0, 0, 0, 0, 0),
  (3040525, 2, -1, 1, 2, 'Defeat the second sentry', 0, 1, 'Defeat the second sentry', '758992', '758', 22, 0, 0, 0, 0, 0, 0),
  (3040525, 3, -1, 2, 5, 'Inspect the marked terrain', 0, 1, 'Inspect the marked terrain', NULL, '758', 22, 98, -462, -14.4615, 122, -438, -2.461499999999999),
  (3040525, 4, -1, 3, 2, 'Defeat the keeper', 0, 1, 'Defeat the keeper', '758993', '758', 22, 0, 0, 0, 0, 0, 0),
  (3040525, 5, -1, 4, 4, 'Report to the field guide', 0, 1, 'Report to the field guide', '758990', '758', 22, 0, 0, 0, 0, 0, 0),
  (3040525, 6, -1, 5, 11, 'Open the field cache', 2, 1, 'Open the field cache', '758994', '758', 22, 0, 0, 0, 0, 0, 0),
  (3040526, 0, -1, 0, 5, 'Survey the camp outlook', 0, 1, 'Survey the camp outlook', NULL, '759', 0, 353, 1713, 1.1637000000000004, 377, 1737, 13.1637),
  (3040526, 1, -1, 1, 5, 'Check the track beyond camp', 0, 1, 'Check the track beyond camp', NULL, '759', 0, 413, 1698, 1.1291000000000002, 437, 1722, 13.129100000000001),
  (3040526, 2, -1, 2, 2, 'Break a scout patrol', 0, 1, 'Break a scout patrol', '759015|759018|759021|759022|759026', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040526, 3, -1, 3, 4, 'Report the patrol movements to Reena', 0, 1, 'Report the patrol movements to Reena', '759008', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040527, 0, -1, 0, 4, 'Get Ain’s warning', 0, 1, 'Get Ain’s warning', '759007', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040527, 1, -1, 1, 2, 'Remove two scouts', 0, 2, 'Remove two scouts', '759015|759018|759021|759022|759026', '759', 0, 0, 0, 0, 0, 0, 0),
)L547_10";
  s += R"L547_11(  (3040527, 2, -1, 2, 5, 'Inspect the scouts’ approach', 0, 1, 'Inspect the scouts’ approach', NULL, '759', 0, 423, 1753, 1.6908000000000003, 447, 1777, 13.6908),
  (3040527, 3, -1, 3, 4, 'Report to Reena', 0, 1, 'Report to Reena', '759008', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040528, 0, -1, 0, 4, 'Speak with Relco', 0, 1, 'Speak with Relco', '759013', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040528, 1, -1, 1, 2, 'Defeat the beast handlers', 0, 2, 'Defeat the beast handlers', '759016|759019|759023|759025|759034|759061', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040528, 2, -1, 2, 2, 'Drive back the guard beasts', 0, 2, 'Drive back the guard beasts', '759020|759024|759037|759038|759040|759057|759063|759064', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040528, 3, -1, 3, 4, 'Report the result to Relco', 0, 1, 'Report the result to Relco', '759013', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040528, 4, -1, 4, 4, 'Tell Reena the forward defenses are scattered', 0, 1, 'Tell Reena the forward defenses are scattered', '759008', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040529, 0, -1, 0, 4, 'Consult Jaris at camp', 0, 1, 'Consult Jaris at camp', '759010', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040529, 1, -1, 1, 5, 'Inspect the perimeter marks', 0, 1, 'Inspect the perimeter marks', NULL, '759', 0, -74, 2268, 1.3651999999999997, -50, 2292, 13.3652),
  (3040529, 2, -1, 2, 2, 'Remove the priests guarding the perimeter', 0, 2, 'Remove the priests guarding the perimeter', '759027|759028|759033|759059', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040529, 3, -1, 3, 4, 'Confirm the perimeter findings with Jaris', 0, 1, 'Confirm the perimeter findings with Jaris', '759010', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040529, 4, -1, 4, 4, 'Report to Reena', 0, 1, 'Report to Reena', '759008', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040530, 0, -1, 0, 4, 'Obtain Sherri’s patrol survey', 0, 1, 'Obtain Sherri’s patrol survey', '759001', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040530, 1, -1, 1, 5, 'Survey the forward crossing', 0, 1, 'Survey the forward crossing', NULL, '759', 0, 232, 3068, 5.2826, 256, 3092, 17.282600000000002),
  (3040530, 2, -1, 2, 2, 'Defeat the forward palace guard', 0, 3, 'Defeat the forward palace guard', '759014|759044|759047|759050|759053|759054|759078', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040530, 3, -1, 3, 4, 'Report the clearing to Reena', 0, 1, 'Report the clearing to Reena', '759008', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040531, 0, -1, 0, 5, 'Inspect the lower supply track', 0, 1, 'Inspect the lower supply track', NULL, '759', 0, 306, 2898, 3.6175999999999995, 330, 2922, 15.6176),
  (3040531, 1, -1, 1, 5, 'Inspect the forward supply route', 0, 1, 'Inspect the forward supply route', NULL, '759', 0, 648, 1828, 1.5138999999999996, 672, 1852, 13.5139),
  (3040531, 2, -1, 2, 2, 'Defeat the Chateau defenders', 0, 2, 'Defeat the Chateau defenders', '759081|759082', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040531, 3, -1, 3, 4, 'Compare your findings with Ain', 0, 1, 'Compare your findings with Ain', '759007', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040531, 4, -1, 4, 4, 'Report the full survey to Reena', 0, 1, 'Report the full survey to Reena', '759008', '759', 0, 0, 0, 0, 0, 0, 0),
  (3040532, 0, -1, 0, 4, 'Receive the quartermaster’s report', 0, 1, 'Receive the quartermaster’s report', '759980', '759', 21, 0, 0, 0, 0, 0, 0),
  (3040532, 1, -1, 1, 2, 'Defeat the transport scout', 0, 1, 'Defeat the transport scout', '759981', '759', 21, 0, 0, 0, 0, 0, 0),
  (3040532, 2, -1, 1, 2, 'Clear the supply warden', 0, 1, 'Clear the supply warden', '759982', '759', 21, 0, 0, 0, 0, 0, 0),
  (3040532, 3, -1, 1, 2, 'Defeat the salvage guard', 0, 1, 'Defeat the salvage guard', '759983', '759', 21, 0, 0, 0, 0, 0, 0),
  (3040532, 4, -1, 2, 5, 'Survey the abandoned freight yard', 0, 1, 'Survey the abandoned freight yard', NULL, '759', 21, 358, 1798, 0.8768000000000002, 382, 1822, 12.8768),
  (3040532, 5, -1, 3, 2, 'Stop the transport overseer', 0, 1, 'Stop the transport overseer', '759984', '759', 21, 0, 0, 0, 0, 0, 0),
  (3040532, 6, -1, 4, 4, 'Confirm the operation is over', 0, 1, 'Confirm the operation is over', '759980', '759', 21, 0, 0, 0, 0, 0, 0),
  (3040532, 7, -1, 5, 11, 'Open the recovered transport cache', 2, 1, 'Open the recovered transport cache', '759985', '759', 21, 0, 0, 0, 0, 0, 0),
  (3040533, 0, -1, 0, 4, 'Receive the dispatcher’s report', 0, 1, 'Receive the dispatcher’s report', '759986', '759', 22, 0, 0, 0, 0, 0, 0),
  (3040533, 1, -1, 1, 2, 'Defeat the court lookout', 0, 1, 'Defeat the court lookout', '759987', '759', 22, 0, 0, 0, 0, 0, 0),
  (3040533, 2, -1, 1, 2, 'Stop the signal keeper', 0, 1, 'Stop the signal keeper', '759988', '759', 22, 0, 0, 0, 0, 0, 0),
  (3040533, 3, -1, 1, 2, 'Break the court escort', 0, 1, 'Break the court escort', '759989', '759', 22, 0, 0, 0, 0, 0, 0),
  (3040533, 4, -1, 2, 5, 'Inspect the signal rise', 0, 1, 'Inspect the signal rise', NULL, '759', 22, 233, 2983, 5.3118, 257, 3007, 17.311799999999998),
  (3040533, 5, -1, 3, 2, 'Defeat the court commander', 0, 1, 'Defeat the court commander', '759990', '759', 22, 0, 0, 0, 0, 0, 0),
  (3040533, 6, -1, 4, 4, 'Confirm the decree’s courier cannot depart', 0, 1, 'Confirm the decree’s courier cannot depart', '759986', '759', 22, 0, 0, 0, 0, 0, 0),
  (3040533, 7, -1, 5, 11, 'Open the sealed dispatch cache', 2, 1, 'Open the sealed dispatch cache', '759991', '759', 22, 0, 0, 0, 0, 0, 0),
  (3040534, 0, -1, 0, 4, 'Speak to Falsin while wearing the Burning Dead disguise', 2, 1, 'Speak to Falsin while wearing the Burning Dead disguise', '760109', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040534, 1, -1, 1, 4, 'Earn Undead Maintenance and report to Yarin while disguised', 2, 1, 'Earn Undead Maintenance and report to Yarin while disguised', '760100', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040534, 2, -1, 2, 4, 'Earn Breaking Bones and report to Plinki while disguised', 2, 1, 'Earn Breaking Bones and report to Plinki while disguised', '760104', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040534, 3, -1, 3, 4, 'Earn Organ Trail and report to Orson while disguised', 2, 1, 'Earn Organ Trail and report to Orson while disguised', '760101', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040534, 4, -1, 4, 4, 'Return the three verified reports to Sir Birton', 2, 1, 'Return the three verified reports to Sir Birton', '760079', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040535, 0, -1, 0, 5, 'Inspect the corner of the lower bay near Yarin', 0, 1, 'Inspect the corner of the lower bay near Yarin', NULL, '760', 0, 766, 19, -97.071, 784, 37, -87.071),
  (3040535, 1, -1, 1, 2, 'Clear two loose failed experiments', 0, 2, 'Clear two loose failed experiments', '760052', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040535, 2, -1, 2, 4, 'Report to Yarin while disguised', 2, 1, 'Report to Yarin while disguised', '760100', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040536, 0, -1, 0, 2, 'Defeat three failed experiments', 0, 3, 'Defeat three failed experiments', '760052', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040536, 1, -1, 1, 5, 'Check the storage racks near Jurso’s station', 0, 1, 'Check the storage racks near Jurso’s station', NULL, '760', 0, 610, 6, -97.071, 628, 24, -87.071),
  (3040536, 2, -1, 2, 5, 'Confirm the far end of the storage aisle', 0, 1, 'Confirm the far end of the storage aisle', NULL, '760', 0, 756, 93, -97.07094, 774, 111, -87.07094),
  (3040536, 3, -1, 3, 4, 'Report to Plinki while disguised', 2, 1, 'Report to Plinki while disguised', '760104', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040537, 0, -1, 0, 5, 'Check the spill outside the south workroom', 0, 1, 'Check the spill outside the south workroom', NULL, '760', 0, 857, -401, -97.07093, 875, -383, -87.07093),
  (3040537, 1, -1, 1, 5, 'Inspect the supply station near Sir Graxton', 0, 1, 'Inspect the supply station near Sir Graxton', NULL, '760', 0, 54, 215, -97.07099, 72, 233, -87.07099),
  (3040537, 2, -1, 2, 2, 'Clear two escaped failed experiments', 0, 2, 'Clear two escaped failed experiments', '760052', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040537, 3, -1, 3, 4, 'Report to Orson while disguised', 2, 1, 'Report to Orson while disguised', '760101', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040538, 0, -1, 0, 4, 'Get instructions from Bertrand while disguised', 2, 1, 'Get instructions from Bertrand while disguised', '760018', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040538, 1, -1, 1, 5, 'Inspect the patient holding area', 0, 1, 'Inspect the patient holding area', NULL, '760', 0, 39, -332, -97.07065, 57, -314, -87.07065),
  (3040538, 2, -1, 2, 2, 'Remove two failed experiments before they reach the patients', 0, 2, 'Remove two failed experiments before they reach the patients', '760052', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040538, 3, -1, 3, 4, 'Report your findings to Gertrude while disguised', 2, 1, 'Report your findings to Gertrude while disguised', '760021', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040539, 0, -1, 0, 4, 'Speak to Wilfred about the missing workers while disguised', 2, 1, 'Speak to Wilfred about the missing workers while disguised', '760122', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040539, 1, -1, 1, 5, 'Read the marks by the corridor outside Gibble’s station', 0, 1, 'Read the marks by the corridor outside Gibble’s station', NULL, '760', 0, 900, -327, -97.071, 918, -309, -87.071),
  (3040539, 2, -1, 2, 2, 'Quiet one of the undead halflings in the deeper halls', 0, 1, 'Quiet one of the undead halflings in the deeper halls', '760036', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040539, 3, -1, 3, 4, 'Give the report to Gibble while disguised', 2, 1, 'Give the report to Gibble while disguised', '760117', '760', 0, 0, 0, 0, 0, 0, 0),
  (3040540, 0, -1, 0, 4, 'Get the advance scout’s report', 0, 1, 'Get the advance scout’s report', '760980', '760', 21, 0, 0, 0, 0, 0, 0),
  (3040540, 1, -1, 1, 2, 'Break the causeway sentry', 0, 1, 'Break the causeway sentry', '760981', '760', 21, 0, 0, 0, 0, 0, 0),
  (3040540, 2, -1, 1, 2, 'Break the muster sentry', 0, 1, 'Break the muster sentry', '760982', '760', 21, 0, 0, 0, 0, 0, 0),
  (3040540, 3, -1, 1, 2, 'Break the north guard', 0, 1, 'Break the north guard', '760983', '760', 21, 0, 0, 0, 0, 0, 0),
  (3040540, 4, -1, 2, 5, 'Cross the muster ground', 0, 1, 'Cross the muster ground', NULL, '760', 21, 6, 182, -7.04607, 24, 200, 2.95393),
  (3040540, 5, -1, 3, 2, 'Defeat the Captain of the Closed Road', 0, 1, 'Defeat the Captain of the Closed Road', '760984', '760', 21, 0, 0, 0, 0, 0, 0),
  (3040540, 6, -1, 4, 4, 'Signal the advance scout', 0, 1, 'Signal the advance scout', '760980', '760', 21, 0, 0, 0, 0, 0, 0),
  (3040540, 7, -1, 5, 11, 'Open the recovered patrol cache', 2, 1, 'Open the recovered patrol cache', '760985', '760', 21, 0, 0, 0, 0, 0, 0),
  (3040541, 0, -1, 0, 4, 'Get the court marshal’s report', 0, 1, 'Get the court marshal’s report', '760986', '760', 22, 0, 0, 0, 0, 0, 0),
  (3040541, 1, -1, 1, 2, 'Remove the court warder', 0, 1, 'Remove the court warder', '760987', '760', 22, 0, 0, 0, 0, 0, 0),
  (3040541, 2, -1, 1, 2, 'Remove the defiled warder', 0, 1, 'Remove the defiled warder', '760988', '760', 22, 0, 0, 0, 0, 0, 0),
)L547_11";
  s += R"L547_12(  (3040541, 3, -1, 1, 2, 'Remove the reliquary warder', 0, 1, 'Remove the reliquary warder', '760989', '760', 22, 0, 0, 0, 0, 0, 0),
  (3040541, 4, -1, 2, 5, 'Inspect the stripped altar', 0, 1, 'Inspect the stripped altar', NULL, '760', 22, 198, 190, -7.04607, 216, 208, 2.95393),
  (3040541, 5, -1, 3, 2, 'Defeat the Keeper of the Silent Court', 0, 1, 'Defeat the Keeper of the Silent Court', '760990', '760', 22, 0, 0, 0, 0, 0, 0),
  (3040541, 6, -1, 4, 4, 'Report to the court marshal', 0, 1, 'Report to the court marshal', '760986', '760', 22, 0, 0, 0, 0, 0, 0),
  (3040541, 7, -1, 5, 11, 'Open the recovered reliquary', 2, 1, 'Open the recovered reliquary', '760991', '760', 22, 0, 0, 0, 0, 0, 0);
-- task_activities: 14 row(s), upstream column list (19 columns)
INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `item_id_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (3040494, 0, -1, 0, 4, 'Speak with the ridge runner', 0, 1, 'Speak with the ridge runner', '753990', NULL, '753', 22, 0, 0, 0, 0, 0, 0),
  (3040494, 1, -1, 1, 2, 'Defeat the ridge watchman', 0, 1, 'Defeat the ridge watchman', '753991', NULL, '753', 22, 0, 0, 0, 0, 0, 0),
  (3040494, 2, -1, 1, 2, 'Defeat the crownbound watcher', 0, 1, 'Defeat the crownbound watcher', '753992', NULL, '753', 22, 0, 0, 0, 0, 0, 0),
  (3040494, 3, -1, 2, 5, 'Inspect the ridge survey post', 0, 1, 'Inspect the ridge survey post', NULL, NULL, '753', 22, -815, -1522, 101.4464, -791, -1498, 113.4464),
  (3040494, 4, -1, 3, 2, 'Defeat the crownbound overseer', 0, 1, 'Defeat the crownbound overseer', '753993', NULL, '753', 22, 0, 0, 0, 0, 0, 0),
  (3040494, 5, -1, 4, 4, 'Report to the ridge runner', 0, 1, 'Report to the ridge runner', '753990', NULL, '753', 22, 0, 0, 0, 0, 0, 0),
  (3040494, 6, -1, 5, 11, 'Open the ridge watch cache', 2, 1, 'Open the ridge watch cache', '753994', NULL, '753', 22, 0, 0, 0, 0, 0, 0),
  (3040495, 0, -1, 0, 4, 'Speak with the tunnel assayer', 0, 1, 'Speak with the tunnel assayer', '753995', NULL, '753', 23, 0, 0, 0, 0, 0, 0),
  (3040495, 1, -1, 1, 3, 'Recover the Bloodstone', 0, 1, 'Recover the Bloodstone', '753996', '10019', '753', 23, 0, 0, 0, 0, 0, 0),
  (3040495, 2, -1, 1, 3, 'Recover the Star Ruby', 0, 1, 'Recover the Star Ruby', '753997', '10032', '753', 23, 0, 0, 0, 0, 0, 0),
  (3040495, 3, -1, 2, 5, 'Inspect the assay mark in the tunnel', 0, 1, 'Inspect the assay mark in the tunnel', NULL, NULL, '753', 23, -457, -2, -458.3013, -433, 22, -446.3013),
  (3040495, 4, -1, 3, 2, 'Defeat the claim foreman', 0, 1, 'Defeat the claim foreman', '753998', NULL, '753', 23, 0, 0, 0, 0, 0, 0),
  (3040495, 5, -1, 4, 4, 'Report the samples to the assayer', 0, 1, 'Report the samples to the assayer', '753995', NULL, '753', 23, 0, 0, 0, 0, 0, 0),
  (3040495, 6, -1, 5, 11, 'Open the assayer supply cache', 2, 1, 'Open the assayer supply cache', '753999', NULL, '753', 23, 0, 0, 0, 0, 0, 0);

-- ---------- reward chain (enabled forced to 0 on every row that has the column) ----------
-- reward_sets: 3 row(s), upstream column list (3 columns)
INSERT INTO `reward_sets` (`reward_set_id`, `title`, `enabled`) VALUES
  (3040492, 'Zalikor''s Lair', 0),
  (3040520, 'Fun with Fungus', 0),
  (3040523, 'Searching for a Cure', 0);
-- reward_sources: 3 row(s), upstream column list (4 columns)
INSERT INTO `reward_sources` (`source_type`, `source_id`, `reward_set_id`, `enabled`) VALUES
  (2, 3040492, 3040492, 0),
  (2, 3040520, 3040520, 0),
  (2, 3040523, 3040523, 0);
-- reward_options: 3 row(s), upstream column list (6 columns)
INSERT INTO `reward_options` (`reward_set_id`, `option_id`, `sequence`, `label`, `common_to_all`, `enabled`) VALUES
  (3040492, 1, 1, 'Completion rewards', 1, 0),
  (3040520, 1, 1, 'Completion rewards', 1, 0),
  (3040523, 1, 1, 'Completion rewards', 1, 0);
-- rewards: 6 row(s), upstream column list (6 columns)
INSERT INTO `rewards` (`reward_id`, `reward_type`, `reward_data_id`, `amount`, `description`, `enabled`) VALUES
  (304049202, 2, 0, 2, 'Zalikor completion AA', 0),
  (304049203, 3, 0, 150000, 'Zalikor completion coin', 0),
  (304052001, 2, 0, 4, 'Evantil completion AA', 0),
  (304052002, 3, 0, 300000, 'Evantil completion coin', 0),
  (304052301, 2, 0, 4, 'Evantil completion AA', 0),
  (304052302, 3, 0, 300000, 'Evantil completion coin', 0);
-- reward_option_entries: 6 row(s), upstream column list (4 columns)
INSERT INTO `reward_option_entries` (`reward_set_id`, `option_id`, `sequence`, `reward_id`) VALUES
  (3040492, 1, 1, 304049202),
  (3040492, 1, 2, 304049203),
  (3040520, 1, 1, 304052001),
  (3040520, 1, 2, 304052002),
  (3040523, 1, 1, 304052301),
  (3040523, 1, 2, 304052302);

-- ============================================================================
-- Post-insert verification: fail closed unless every owned row landed with the
-- dormancy invariants intact (versions 21-23 only, no version-0 spawn, no enabled
-- task/reward, no achievement enable, zone gating identical to the public rows).
-- ============================================================================
DROP TEMPORARY TABLE IF EXISTS `_phase4_latent_v547_verify`;
CREATE TEMPORARY TABLE `_phase4_latent_v547_verify`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_phase4_latent_v547_verify` VALUES ((
  (SELECT COUNT(*) FROM zone WHERE id IN (
  304102371,304102383,304102395,304102416,304102417,304102442,304102443,304104000,304104001,304104100,304104101)) = 11
  AND   (SELECT COUNT(*) FROM zone WHERE id IN (
  304102371,304102383,304102395,304102416,304102417,304102442,304102443,304104000,304104001,304104100,304104101) AND version IN (21,22,23)) = 11
  AND   (SELECT COUNT(*) FROM zone WHERE id IN (
  304102371,304102383,304102395,304102416,304102417,304102442,304102443,304104000,304104001,304104100,304104101) AND version NOT IN (21,22,23)) = 0
  AND   (SELECT COUNT(*) FROM zone WHERE id IN (5869,5886,5887,5890,5891,5894) AND COALESCE(version,0) = 0) = 6
  AND   (SELECT COUNT(*) FROM zone z JOIN zone b ON b.id IN (5869,5886,5887,5890,5891,5894) AND b.short_name = z.short_name
       WHERE z.id IN (
  304102371,304102383,304102395,304102416,304102417,304102442,304102443,304104000,304104001,304104100,304104101) AND NOT (z.min_status <=> b.min_status AND z.min_expansion <=> b.min_expansion
         AND z.max_expansion <=> b.max_expansion AND z.content_flags <=> b.content_flags
         AND z.content_flags_disabled <=> b.content_flags_disabled)) = 0
  AND   (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id IN (
  920400,920401,920402,920403,920404,920405,920406,920407,920408,920409,920410)) = 11
  AND   (SELECT COUNT(*) FROM npc_types WHERE id IN (
  757980,757981,757982,757983,757985,757986,757987,757988,753985,753986,753987,753989,753990,753991,753992,753995,753996,753997,
  753998,728985,758985,758986,758987,758988,758990,758991,758992,758993,759980,759981,759982,759983,759984,759986,759987,759988,
  759989,759990,760980,760981,760982,760983,760984,760986,760987,760988,760989,760990,757984,757989,753988,753993,753994,753999,
  758989,758994,759985,759991,760985,760991)) = 60
  AND   (SELECT COUNT(*) FROM spawngroup WHERE id IN (
  304102361,304102362,304102363,304102364,304102365,304102373,304102374,304102375,304102376,304102377,304102385,304102386,304102387,304102388,304102389,304102396,304102397,304102398,
  304102399,304102400,304102401,304102402,304102403,304102404,304102405,304102420,304102421,304102422,304102423,304102424,304102425,304102426,304102427,304102428,304102429,304104010,
  304104011,304104012,304104013,304104014,304104015,304104016,304104017,304104018,304104019,304104020,304104021,304104110,304104111,304104112,304104113,304104114,304104115,304104116,
  304104117,304104118,304104119,304104120,304104121)) = 59
  AND   (SELECT COUNT(*) FROM spawn2 WHERE id IN (
  304102366,304102367,304102368,304102369,304102370,304102378,304102379,304102380,304102381,304102382,304102390,304102391,304102392,304102393,304102394,304102406,304102407,304102408,
  304102409,304102410,304102411,304102412,304102413,304102414,304102415,304102431,304102432,304102433,304102434,304102435,304102436,304102437,304102438,304102439,304102440,304104040,
  304104041,304104042,304104043,304104044,304104045,304104046,304104047,304104048,304104049,304104050,304104051,304104140,304104141,304104142,304104143,304104144,304104145,304104146,
  304104147,304104148,304104149,304104150,304104151)) = 59
  AND   (SELECT COUNT(*) FROM spawn2 WHERE id IN (
  304102366,304102367,304102368,304102369,304102370,304102378,304102379,304102380,304102381,304102382,304102390,304102391,304102392,304102393,304102394,304102406,304102407,304102408,
  304102409,304102410,304102411,304102412,304102413,304102414,304102415,304102431,304102432,304102433,304102434,304102435,304102436,304102437,304102438,304102439,304102440,304104040,
  304104041,304104042,304104043,304104044,304104045,304104046,304104047,304104048,304104049,304104050,304104051,304104140,304104141,304104142,304104143,304104144,304104145,304104146,
  304104147,304104148,304104149,304104150,304104151) AND version IN (21,22,23)) = 59
  AND   (SELECT COUNT(*) FROM spawn2 WHERE id IN (
  304102366,304102367,304102368,304102369,304102370,304102378,304102379,304102380,304102381,304102382,304102390,304102391,304102392,304102393,304102394,304102406,304102407,304102408,
  304102409,304102410,304102411,304102412,304102413,304102414,304102415,304102431,304102432,304102433,304102434,304102435,304102436,304102437,304102438,304102439,304102440,304104040,
  304104041,304104042,304104043,304104044,304104045,304104046,304104047,304104048,304104049,304104050,304104051,304104140,304104141,304104142,304104143,304104144,304104145,304104146,
  304104147,304104148,304104149,304104150,304104151) AND version = 0) = 0
  AND   (SELECT COUNT(*) FROM spawn2 WHERE version = 0 AND spawngroupID IN (
  304102361,304102362,304102363,304102364,304102365,304102373,304102374,304102375,304102376,304102377,304102385,304102386,304102387,304102388,304102389,304102396,304102397,304102398,
  304102399,304102400,304102401,304102402,304102403,304102404,304102405,304102420,304102421,304102422,304102423,304102424,304102425,304102426,304102427,304102428,304102429,304104010,
  304104011,304104012,304104013,304104014,304104015,304104016,304104017,304104018,304104019,304104020,304104021,304104110,304104111,304104112,304104113,304104114,304104115,304104116,
  304104117,304104118,304104119,304104120,304104121)) = 0
  AND   (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID IN (
  304102361,304102362,304102363,304102364,304102365,304102373,304102374,304102375,304102376,304102377,304102385,304102386,304102387,304102388,304102389,304102396,304102397,304102398,
)L547_12";
  s += R"L547_13(  304102399,304102400,304102401,304102402,304102403,304102404,304102405,304102420,304102421,304102422,304102423,304102424,304102425,304102426,304102427,304102428,304102429,304104010,
  304104011,304104012,304104013,304104014,304104015,304104016,304104017,304104018,304104019,304104020,304104021,304104110,304104111,304104112,304104113,304104114,304104115,304104116,
  304104117,304104118,304104119,304104120,304104121)) = 59
  AND   (SELECT COUNT(*) FROM spawnentry WHERE npcID = 728985) = 0
  AND   (SELECT COUNT(*) FROM loottable WHERE id IN (
  304103010,304103013,304103016,304103025,304103027,304103019,304103022,304103029,304103032,304104070,304104071,304104170,304104171)) = 13
  AND   (SELECT COUNT(*) FROM lootdrop WHERE id IN (
  304103011,304103012,304103014,304103015,304103017,304103018,304103026,304103028,304103020,304103021,304103023,304103024,304103030,304103031,304103033,304103034,304104080,304104081,
  304104082,304104083,304104180,304104181,304104182,304104183)) = 24
  AND   (SELECT COUNT(*) FROM loottable_entries WHERE loottable_id IN (
  304103010,304103013,304103016,304103025,304103027,304103019,304103022,304103029,304103032,304104070,304104071,304104170,304104171)) = 24
  AND   (SELECT COUNT(*) FROM lootdrop_entries WHERE lootdrop_id IN (
  304103011,304103012,304103014,304103015,304103017,304103018,304103026,304103028,304103020,304103021,304103023,304103024,304103030,304103031,304103033,304103034,304104080,304104081,
  304104082,304104083,304104180,304104181,304104182,304104183)) = 147
  AND   (SELECT COUNT(*) FROM tasks WHERE id IN (
  3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,3040528,3040529,
  3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541)) = 30
  AND   (SELECT COUNT(*) FROM tasks WHERE id IN (
  3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,3040528,3040529,
  3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541) AND enabled <> 0) = 0
  AND   (SELECT COUNT(*) FROM task_activities WHERE taskid IN (
  3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,3040528,3040529,
  3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541)) = 158
  AND   (SELECT COUNT(*) FROM reward_sets WHERE reward_set_id IN (3040492,3040520,3040523)) = 3
  AND   (SELECT COUNT(*) FROM reward_sets WHERE reward_set_id IN (3040492,3040520,3040523) AND enabled <> 0) = 0
  AND   (SELECT COUNT(*) FROM reward_sources WHERE reward_set_id IN (3040492,3040520,3040523)) = 3
  AND   (SELECT COUNT(*) FROM reward_sources WHERE reward_set_id IN (3040492,3040520,3040523) AND enabled <> 0) = 0
  AND   (SELECT COUNT(*) FROM reward_options WHERE reward_set_id IN (3040492,3040520,3040523)) = 3
  AND   (SELECT COUNT(*) FROM reward_options WHERE reward_set_id IN (3040492,3040520,3040523) AND enabled <> 0) = 0
  AND   (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304049202,304049203,304052001,304052002,304052301,304052302)) = 6
  AND   (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304049202,304049203,304052001,304052002,304052301,304052302) AND enabled <> 0) = 0
  AND   (SELECT COUNT(*) FROM reward_option_entries WHERE reward_set_id IN (3040492,3040520,3040523)) = 6
  AND   (SELECT COUNT(*) FROM achievements WHERE id IN (2075725,2075730,2075330,2075830,2075930,2076030) AND enabled = 1) = 0
));
DROP TEMPORARY TABLE `_phase4_latent_v547_verify`;

)L547_13";
  return s;
}();
