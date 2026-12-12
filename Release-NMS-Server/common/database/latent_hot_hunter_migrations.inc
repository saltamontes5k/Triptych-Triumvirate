// Generated 2026-12-12 from utils/sql/20261212_latent_hot_hunter_v555.sql (keep in sync).
inline const std::string kLatentHotHunterV555 = [] {
  std::string s;
  s += R"LH555_0(-- v555 (2026-12-12) -- Phase 4c: LATENT (dormant) import of the last parked post-85 pack:
-- House of Thule quests + group missions, Hunter objectives, Slayer rewards, and the Pillars of
-- Alra Peacekeeper encounters.
--
-- STATUS: AUTHORED, NOT APPLIED. The authoring session queried live peq read-only (SELECT only);
-- it wrote no row, restarted no server, and did not touch common/database/database_update_manifest_custom.cpp,
-- common/version.h, any *_migrations.inc or any zone/ or common/ source. Audit record:
-- reference/phase4c_hot_hunter_manifest.json and utils/sql/receipts/555_20261212_latent_hot_hunter_v555.json.
--
-- UPSTREAM: nightstalker6669/EQEmu-Database release tag peq-rof2-2026-11-27-hot-hunter-slayer
-- (fresh-install seed; 34-migration order in the release's CANONICAL-SEED-COMPOSITION.json).
-- This batch imports the additive+dormant subset of these migrations (release-relative paths):
--   migrations/270-MAY-HOT-RUPKERR-PREREQUISITES-DRAFT.sql
--   migrations/300-MAY-HOT-BREORO-PREREQUISITES.sql
--   migrations/310-MAY-HOT-AUTHORED-PUBLIC-PREREQUISITES-POST-HUNTER.sql
--   migrations/320-MAY-HOT-ORIGINAL-MISSION-SCENES.sql
--   migrations/325-MAY-HOT-ORIGINAL-MISSION-HOSTILITY.sql  (faction row only; its npc UPDATE is folded in)
--   migrations/250-MAY-VOA-PEACEKEEPERS-EXPERT-VEILSLAYER.sql
--   migrations/260-MAY-VOA-PEACEKEEPER-LOOT.sql            (its npc UPDATEs are folded in)
--   migrations/70-MAY-SLAYER-TITLES.sql
--   migrations/80-MAY-SLAYER-RRRRIBIT-POISON-FROG.sql      (criterion only; its achievement enable is stripped)
--   migrations/85-MAY-SLAYER-AMBASSADOR.sql
--   migrations/110/160/180/190/200/210/220/230/240/340-MAY-*.sql  (INSERTed achievement_criteria rows only)
-- (60-MAY-SHARDS-LANDING-HUNTER-AND-NOVICE.sql contains no criteria INSERT and contributes nothing.)
--
-- WHAT LANDS (1054 rows):
--   House of Thule quests + group missions (773): zone 10 (version 20), dynamic_zone_templates 10
--     (920390-920399), npc_types 50, spawngroup 77, spawn2 77, spawnentry 77, loottable 10,
--     lootdrop 20, loottable_entries 20, lootdrop_entries 150, npc_faction 1 (304102572),
--     tasks 45 (enabled=0), task_activities 216, achievement_criteria 10 (enabled=0).
--   Hunter objectives (204): achievement_criteria rows only, enabled=0; parent achievements untouched.
--   Pillars of Alra Peacekeeper encounters (66): npc_types 4 (730974-730977), criteria 7 (enabled=0),
--     titles 1, rewards 3 (enabled=0), reward_source_entries 3, loottable 4, lootdrop 4,
--     loottable_entries 4, lootdrop_entries 36.
--   Slayer rewards (10): titles 3, rewards 3 (enabled=0), reward_source_entries 3; criterion 1 (enabled=0).
--   Latent audit registry (1): nms_latent_content row area='hot_hunter_slayer' (v553 table).
--
-- DORMANCY BY CONSTRUCTION: every inserted zone row and every inserted spawn2 row is instance
-- version 20, which a normal (version 0) boot never loads. All 45 tasks, all 222
-- achievement_criteria and all 6 rewards rows carry enabled=0. The 18 parent achievements are
-- neither inserted nor enabled: 17 are enabled=0 live and must stay 0; 11000084 was already
-- enabled=1 before this batch and is not touched. No rule_values, content_flags, min_status /
-- min_expansion, Character:MaxLevel, AA, spell, skill-cap or merc row is written. No quest script,
-- door, zone_point or base-world (version-0) spawn is added; there is no normal entry path.
--
-- TRANSFORMS applied by the generator (asserted by the post-insert block):
--   * tasks.enabled 1 -> 0; achievement_criteria.enabled 1 -> 0; rewards.enabled 1 -> 0.
--   * UPDATE achievements SET enabled=1 (320 id 1800010; 80 id 11000084) is STRIPPED.
--   * 325-hostility npc UPDATE is folded into the inserted rows (npc_faction_id 304102572 on the
--     30 authored mission hostiles) and 260 loot npc UPDATEs are folded into the 4 Peacekeeper
--     rows (loottable_id 304101791-304101794). The forward file therefore contains no UPDATE.
--   * the 10 mission supply chests are emitted as literal 40-column rows derived from the
--     upstream template chain migrations/por-deathknell-tower/00-tower-content.sql:150
--     (npc 381978 = union row over live npc 379014); the donor row is pinned in the guard.
--
-- MATERIALISATION: zone rows and the 44 non-chest npc_types rows are executed as the upstream
-- INSERT ... SELECT statements themselves, against donor rows that are SHA2-pinned in the guard:
-- zone donors 5556/5558-5562/5564-5567 (the ten public HoT rows, version 0) and the 40 mission
-- actor donors + 4 Peacekeeper donors + profile 752234. Nothing is invented or hand-transcribed
-- for those rows; drift in any donor fails the guard instead of inserting.
--
-- DEDUPE / COLLISION RESOLUTION: every owned id block was measured FREE in live peq (which already
-- carries v545-v554 out of band; db_version 9332/544 measured 2026-12-12). ONE upstream task title
-- collides: "What a Mess" (920407) is also the title of the disabled v547 task 3040521, so 920407
-- and its 3 activities are SKIPPED (recorded as a flip-time item). No renumbering was needed.
--
-- IDEMPOTENCE: a delete-by-owned-id block runs first (children before parents), then plain
-- INSERTs, then a fail-closed post-insert verification block. Re-running on an already-applied
-- database is safe; a foreign row inside any owned id block makes the guard abort before any write.
-- Guard and post-check are temporary CHECK tables, so the whole file must run as ONE multi-statement
-- script in ONE session (the world updater's QueryDatabaseMulti does exactly that).
--
-- Rollback twin: 20261212_latent_hot_hunter_v555_rollback.sql
-- Version 555 per batch instruction; re-grep the manifest max and version.h immediately before the
-- operator adds the manifest entry (AGENTS renumbering warning).
--
-- NOT APPLIED / NOT COMMITTED by the authoring session.

SET NAMES utf8mb4;
SET SESSION group_concat_max_len = 16777216;

-- ============================================================================
-- Guard: fail closed unless the schema, the donor preimage, the free-id blocks
-- and the dedupe preconditions are exactly what this batch was authored against.
-- Each id block allows "absent" (first run) or "exactly ours" (re-run) and rejects
-- any foreign row. 39 independent predicates.
-- ============================================================================
DROP TEMPORARY TABLE IF EXISTS `_phase4c_latent_v555_guard`;
CREATE TEMPORARY TABLE `_phase4c_latent_v555_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_phase4c_latent_v555_guard` VALUES ((
(
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name IN ('zone','dynamic_zone_templates','npc_types','spawngroup','spawn2','spawnentry','loottable','lootdrop','loottable_entries','lootdrop_entries','tasks','task_activities','achievement_criteria','achievements','achievement_components','titles','rewards','reward_source_entries','npc_faction','items','spells_new','faction_list','alternate_currency','nms_latent_content')) = 24
  AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND ((table_name='tasks' AND column_name='enabled') OR (table_name='tasks' AND column_name='dz_template_id') OR (table_name='tasks' AND column_name='lock_activity_id') OR (table_name='tasks' AND column_name='min_level') OR (table_name='tasks' AND column_name='min_players') OR (table_name='tasks' AND column_name='max_players') OR (table_name='tasks' AND column_name='replay_timer_group') OR (table_name='tasks' AND column_name='replay_timer_seconds') OR (table_name='task_activities' AND column_name='zone_version') OR (table_name='task_activities' AND column_name='npc_match_list') OR (table_name='task_activities' AND column_name='item_id_list') OR (table_name='task_activities' AND column_name='zones') OR (table_name='achievement_criteria' AND column_name='enabled') OR (table_name='achievement_criteria' AND column_name='component_sequence') OR (table_name='achievements' AND column_name='enabled') OR (table_name='achievement_components' AND column_name='component_id') OR (table_name='zone' AND column_name='version') OR (table_name='dynamic_zone_templates' AND column_name='zone_version') OR (table_name='spawn2' AND column_name='version') OR (table_name='spawn2' AND column_name='spawngroupID') OR (table_name='lootdrop_entries' AND column_name='item_id') OR (table_name='lootdrop_entries' AND column_name='lootdrop_id') OR (table_name='loottable_entries' AND column_name='loottable_id') OR (table_name='rewards' AND column_name='enabled') OR (table_name='reward_source_entries' AND column_name='sequence') OR (table_name='titles' AND column_name='title_set') OR (table_name='npc_types' AND column_name='npc_faction_id') OR (table_name='npc_faction' AND column_name='primaryfaction') OR (table_name='nms_latent_content' AND column_name='manifest_version'))) = 29
)LH555_0";
  s += R"LH555_1(  AND COALESCE((SELECT SHA2(GROUP_CONCAT(h ORDER BY id SEPARATOR ''),256) FROM (SELECT id, SHA2(JSON_ARRAY(`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`),256) h FROM npc_types WHERE id IN (700068,700074,700075,700142,701022,701024,701025,701043,702000,702006,702020,702037,703007,703010,703011,703038,704000,704004,704010,704012,705003,705017,705028,705032,706010,706021,706035,706045,709002,709003,709005,709007,710009,710014,710017,710018,711012,711016,711017,711019)) t),'') = '210f55f151b6faaf05de480e2b98ddf75129480c922e9caa07dddb23c3a462ba'
  AND COALESCE((SELECT SHA2(GROUP_CONCAT(h ORDER BY id SEPARATOR ''),256) FROM (SELECT id, SHA2(JSON_ARRAY(`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`),256) h FROM npc_types WHERE id IN (730048,730165,730283,730388,752234)) t),'') = 'b8f32bc156461892c96df3fb70aa93839f24a97b6f82091cae861a857954e7a8'
  AND COALESCE((SELECT SHA2(GROUP_CONCAT(h ORDER BY id SEPARATOR ''),256) FROM (SELECT id, SHA2(JSON_ARRAY(`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`),256) h FROM zone WHERE id IN (5560,5565,5561,5567,5556,5559,5566,5558,5562,5564)) t),'') = 'de5229f6c8eaf1d2cf574fca1de7987baf24b494e72b60c460afa2ec408f454e'
  AND COALESCE((SELECT SHA2(JSON_ARRAY(race,class,bodytype,gender,texture,helmtexture,size,runspeed,AC),256) FROM npc_types WHERE id=379014),'') = 'cd0db435e3d7b574facd58ea101a8ad890326f1f17e9ec3c3007dfd819207100'
  AND (SELECT COUNT(*) FROM zone WHERE version=0 AND short_name IN ('feerrott2','thulehouse1','housegarden','well','thulelibrary','fallen','thulehouse2','alkabormare','miragulmare','thuledream')) = 10
  AND (SELECT COUNT(*) FROM zone WHERE id IN (304101795,304101796,304101797,304101798,304101799,304101800,304101801,304101802,304101803,304101804)) IN (0,10)
  AND (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id IN (920390,920391,920392,920393,920394,920395,920396,920397,920398,920399)) IN (0,10)
  AND (SELECT COUNT(*) FROM npc_types WHERE id IN (304101815,304101816,304101817,304101818,304101837,304101881,304101882,304101883,304101884,304101904,304101932,304101933,304101934,304101935,304101949,304102017,304102018,304102019,304102020,304102021,304102022,304102023,304102024,304102025,304102026,304102027,304102028,304102029,304102030,304102031,304102032,304102033,304102034,304102035,304102036,304102037,304102038,304102039,304102040,304102041,304102042,304102043,304102044,304102045,304102046,304102047,304102048,304102049,304102050,304102051,730974,730975,730976,730977,304101837,304101904,304101949,304102021,304102026,304102031,304102036,304102041,304102046,304102051)) IN (0,54)
  AND (SELECT COUNT(*) FROM spawngroup WHERE id IN (304101858,304101859,304101860,304101861,304101862,304101863,304101864,304101917,304101918,304101919,304101920,304101921,304101922,304101923,304101978,304101979,304101980,304101981,304101982,304101983,304101984,304101985,304102136,304102137,304102138,304102139,304102140,304102141,304102142,304102148,304102149,304102150,304102151,304102152,304102153,304102154,304102155,304102160,304102161,304102162,304102163,304102164,304102165,304102166,304102172,304102173,304102174,304102175,304102176,304102177,304102178,304102179,304102184,304102185,304102186,304102187,304102188,304102189,304102190,304102191,304102196,304102197,304102198,304102199,304102200,304102201,304102202,304102203,304102208,304102209,304102210,304102211,304102212,304102213,304102214,304102215,304102216)) IN (0,77)
  AND (SELECT COUNT(*) FROM spawn2 WHERE id IN (304101838,304101839,304101840,304101841,304101842,304101843,304101844,304101905,304101906,304101907,304101908,304101909,304101910,304101911,304101950,304101951,304101952,304101953,304101954,304101955,304101956,304101957,304102052,304102053,304102054,304102055,304102056,304102057,304102058,304102064,304102065,304102066,304102067,304102068,304102069,304102070,304102071,304102076,304102077,304102078,304102079,304102080,304102081,304102082,304102088,304102089,304102090,304102091,304102092,304102093,304102094,304102095,304102100,304102101,304102102,304102103,304102104,304102105,304102106,304102107,304102112,304102113,304102114,304102115,304102116,304102117,304102118,304102119,304102124,304102125,304102126,304102127,304102128,304102129,304102130,304102131,304102132)) IN (0,77)
  AND (SELECT COUNT(*) FROM loottable WHERE id IN (304101878,304101929,304102010,304102220,304102221,304102222,304102223,304102224,304102225,304102226,304101791,304101792,304101793,304101794)) IN (0,14)
  AND (SELECT COUNT(*) FROM lootdrop WHERE id IN (304101879,304101880,304101930,304101931,304102015,304102016,304102227,304102228,304102229,304102230,304102231,304102232,304102233,304102234,304102235,304102236,304102237,304102238,304102239,304102240,304101787,304101788,304101789,304101790)) IN (0,24)
  AND (SELECT COUNT(*) FROM tasks WHERE id IN (920400,920401,920402,920403,920404,920405,920406,920408,920409,920410,920411,920412,920413,920414,920415,920416,920417,920418,920419,920420,920421,920422,920423,920424,920425,920426,920427,920428,920429,920430,920431,920432,920433,920434,920435,920380,920381,920382,920383,920384,920385,920386,920387,920388,920389)) IN (0,45)
)LH555_1";
  s += R"LH555_2(  AND (SELECT COUNT(*) FROM achievement_criteria WHERE id IN (304101805,304101806,304101807,304101808,304101809,304101810,304101811,304101812,304101813,304101814,304101760,304101761,304101762,304101763,304101764,304101765,304101766,304101767,304101768,304101769,304101770,304101771,304101772,304101773,304101776,304101777,304101778,304101779,304101780,304101781,304101782,304101034,304101070,304101071,304101072,304101073,304101074,304101075,304101076,304101077,304101078,304101079,304101080,304101081,304101082,304101083,304101084,304101085,304101086,304101087,304101088,304101089,304101090,304101091,304101092,304101093,304101094,304101095,304101096,304101097,304101098,304101099,304101100,304101101,304101102,304101103,304101104,304101105,304101106,304101107,304101108,304101109,304101110,304101180,304101181,304101182,304101183,304101184,304101185,304101186,304101187,304101188,304101189,304101190,304101191,304101192,304101193,304101194,304101195,304101196,304101197,304101198,304101199,304101200,304101201,304101202,304101203,304101204,304101205,304101206,304101207,304101208,304101209,304101227,304101228,304101229,304101230,304101319,304101320,304101321,304101322,304101323,304101324,304101325,304101326,304101327,304101328,304101329,304101330,304101331,304101332,304101333,304101334,304101335,304101336,304101337,304101338,304101339,304101340,304101341,304101397,304101398,304101399,304101400,304101401,304101402,304101403,304101404,304101405,304101406,304101503,304101504,304101505,304101506,304101507,304101508,304101509,304101510,304101511,304101512,304101513,304101514,304101515,304101516,304101517,304101518,304101519,304101520,304101521,304101522,304101523,304101524,304101626,304101627,304101628,304101629,304101630,304101631,304101632,304101633,304101634,304101635,304101636,304101637,304101638,304101639,304101640,304101641,304101642,304101643,304101644,304101645,304101646,304101647,304101648,304101649,304101650,304101651,304101705,304101706,304101707,304101708,304101709,304101710,304101711,304101712,304101713,304101714,304101715,304101716,304101717,304101718,304101719,304101720,304101721,304101722,304101723,304101724,304101725,304101726,304101727,304101728,304101729,304101730,304101731,304102350,304102351,304102352,304102353,304102354,304102355,304102356)) IN (0,222)
  AND (SELECT COUNT(*) FROM titles WHERE id IN (304101786,304101030,304101031,304101774)) IN (0,4)
  AND (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304101783,304101784,304101785,304101032,304101033,304101775)) IN (0,6)
  AND (SELECT COUNT(*) FROM npc_faction WHERE id IN (304102572)) IN (0,1)
  AND (SELECT COUNT(*) FROM task_activities WHERE taskid IN (920400,920401,920402,920403,920404,920405,920406,920408,920409,920410,920411,920412,920413,920414,920415,920416,920417,920418,920419,920420,920421,920422,920423,920424,920425,920426,920427,920428,920429,920430,920431,920432,920433,920434,920435,920380,920381,920382,920383,920384,920385,920386,920387,920388,920389)) IN (0,216)
  AND (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID IN (304101858,304101859,304101860,304101861,304101862,304101863,304101864,304101917,304101918,304101919,304101920,304101921,304101922,304101923,304101978,304101979,304101980,304101981,304101982,304101983,304101984,304101985,304102136,304102137,304102138,304102139,304102140,304102141,304102142,304102148,304102149,304102150,304102151,304102152,304102153,304102154,304102155,304102160,304102161,304102162,304102163,304102164,304102165,304102166,304102172,304102173,304102174,304102175,304102176,304102177,304102178,304102179,304102184,304102185,304102186,304102187,304102188,304102189,304102190,304102191,304102196,304102197,304102198,304102199,304102200,304102201,304102202,304102203,304102208,304102209,304102210,304102211,304102212,304102213,304102214,304102215,304102216)) IN (0,77)
  AND (SELECT COUNT(*) FROM loottable_entries WHERE loottable_id IN (304101878,304101929,304102010,304102220,304102221,304102222,304102223,304102224,304102225,304102226,304101791,304101792,304101793,304101794)) IN (0,24)
  AND (SELECT COUNT(*) FROM lootdrop_entries WHERE lootdrop_id IN (304101879,304101880,304101930,304101931,304102015,304102016,304102227,304102228,304102229,304102230,304102231,304102232,304102233,304102234,304102235,304102236,304102237,304102238,304102239,304102240,304101787,304101788,304101789,304101790)) IN (0,186)
  AND (SELECT COUNT(*) FROM reward_source_entries WHERE reward_id IN (304101783,304101784,304101785,304101032,304101033,304101775)) IN (0,6)
  AND (SELECT COUNT(*) FROM nms_latent_content WHERE area='hot_hunter_slayer') IN (0,1)
  AND (SELECT COUNT(*) FROM zone WHERE zoneidnumber IN (700,701,702,703,704,705,706,709,710,711) AND version=20) IN (0,10)
  AND (SELECT COUNT(*) FROM dynamic_zone_templates WHERE zone_id IN (700,701,702,703,704,705,706,709,710,711) AND zone_version=20) IN (0,10)
  AND (SELECT COUNT(*) FROM tasks WHERE title IN ('Uncovering the Truth','A Cursed Cure','The Beast of Rot','The Beast of the Unknown','The Beast of Rage','The Beast of Horror','Giladan''s Assistant','It Only gets Worse','Down in the Hole','All Alone','At Peace I Will Be','Interview with a Scholar','History of the World, Part 2','Book of Secrets','Raiders of the Sacred Tomes','Morzad Chronicle - Argan''s Memoir','Morzad Chronicle - Abbit''s Betrayal','Morzad Chronicle - Never Trust a Morzad','Morzad Chronicle - Dead or Alive or Other','Morzad Chronicle - The Morzad Confrontation','The Rivervale Ruins','Wastelands of Everfrost','Faydark''s Shadow','The Sword of Shadows','Beauty Lost','Please Release Me','Such a Prankster','Prisoner of the Portal','Bite of the Beast','Follower of Fear','At the Altar of Fear','Heretics Among Us','The Fallen Citadel','Erudin''s Apocalypse','The Destroyers'' Den','Fall of the Tae Ew','Welcome to My Nightmare','The Gardener','No Freedom in Death','The Stuff of Dreams','The Illuminating Truth','Redemption','Catastrophic Power','Miragul''s Vendetta','An Offering to Thule')) IN (0,45)
  AND (SELECT COUNT(*) FROM dynamic_zone_templates WHERE name IN ('Fall of the Tae Ew','Welcome to My Nightmare','The Gardener','No Freedom in Death','The Stuff of Dreams','The Illuminating Truth','Redemption','Catastrophic Power','Miragul''s Vendetta','An Offering to Thule')) IN (0,10)
  AND (SELECT COUNT(*) FROM titles WHERE prefix IN ('Gnome Slayer','Gnoll Slayer','Ambassador') OR suffix IN ('the Gnome Slayer','the Gnoll Slayer','the Ambassador','the Veilslayer')) IN (0,4)
  AND (SELECT COUNT(*) FROM achievements WHERE id IN (1800000,1800010,1800175,1870060,1870160,1870260,1900190,1900200,1972560,1972860,1973060,1973160,1973360,2075381,2076080,2076375,2076455,11000084)) = 18
  AND (SELECT COUNT(*) FROM achievements WHERE id IN (1800000,1800010,1800175,1870060,1870160,1870260,1900190,1900200,1972560,1972860,1973060,1973160,1973360,2075381,2076080,2076375,2076455) AND enabled=1) = 0
  AND (SELECT COUNT(*) FROM achievement_criteria WHERE achievement_id IN (1800000,1800010,1800175,1870060,1870160,1870260,1900190,1900200,1972560,1972860,1973060,1973160,1973360,2075381,2076080,2076375,2076455)) IN (0,211)
  AND (SELECT COUNT(DISTINCT component_id) FROM achievement_components WHERE component_id IN (300268,1800175,1870030,1870060,1870061,1870062,1870063,1870064,1870065,1870066,1870067,1870068,1870069,1870070,1870071,1870072,1870073,1870074,1870075,1870076,1870077,1870078,1870079,1870080,1870081,1870082,1870130,1870160,1870162,1870163,1870164,1870165,1870167,1870168,1870169,1870170,1870171,1870172,1870173,1870174,1870175,1870176,1870177,1870178,1870230,1870260,1870261,1870262,1870263,1870264,1870265,1870266,1870330,1870430,1870531,1870630,1870930,1871030,1871130,1900190,1900200,1900201,1900203,1972560,1972562,1972563,1972564,1972565,1972566,1972567,1972568,1972569,1972570,1972571,1972572,1972573,1972574,1972575,1972576,1972577,1972578,1972579,1972580,1972581,1972582,1972583,1972584,1972585,1972861,1972863,1972864,1972865,1972866,1972867,1972868,1972869,1972870,1972871,1972872,1972873,1972874,1972876,1972877,1972878,1972879,1972880,1972881,1972882,1972883,1972884,1973060,1973061,1973062,1973063,1973064,1973065,1973066,1973067,1973068,1973069,1973070,1973071,1973072,1973073,1973074,1973075,1973076,1973077,1973160,1973161,1973162,1973163,1973164,1973165,1973166,1973167,1973168,1973169,1973360,1973361,1973362,1973364,1973365,1973366,1973367,1973368,1973369,1973370,1973371,1973372,1973373,1973374,1973375,1973376,1973377,1973378,1973379,1973380,1973381,1973382,1973383,1973384,1973385,1973386,1973387,2075381,2075382,2075383,2075384,2075385,2075386,2075387,2075388,2075389,2075390,2075391,2075392,2075393,2075394,2075395,2075396,2075397,2075398,2075399,2075402,2076081,2076082,2076083,2076084,2076085,2076086,2076087,2076088,2076089,2076090,2100039,2100040,2100041,2100042,2100043,2100044,2100045,2100046,2100047,2100048,2100049,2100050,2100089,2100090,2100091,2100092,2100093,2100094,2100095,2100096,2100097,2100098,2100099,2100100,2100101,2100102,2100103)) = 222
  AND (SELECT COUNT(*) FROM items WHERE id IN (120154,120328,120334,120153,120104,120100,120336,120152,120120,120124,53758,53759,53760,53761,53762,120102,120105,120106,120122,120150,120161,120170,120349,120354,120356,120503,120511,120522,120526,120553,120557,120566,120765,120770,120777,120501,120502,120520,120527,120550,120559,120574,120724,120735,120767,120494,120500,120506,120510,120521,120552,120554,120577,120731,120752,120490,120505,120507,120509,120524,120528,120558,120561,120576,120758,120893,120900,120908,120920,120924,120966,120971,120973,121134,121169,120902,120906,120911,120922,120951,120958,120977,121125,121152,121176,120903,120909,120923,120926,120953,120959,120969,121129,121156,121177,120891,120904,120907,120925,120927,120960,120961,120967,121147,121171,128436,128442,128444,128500,128505,128525,128716,128722,128724,128405,128423,128445,128478,128494,128509,128685,128725,128703,128413,128419,128457,128476,128483,128506,128693,128699,128737,128406,128438,128453,128461,128471,128537,128686,128718,128733,49188,49189,49190,49191,49192,49193,49194,56158,56159,56160,56161,56162,56163,56164,56165,56167,56168,56169,56170,56171,56172,56173,64184,64185)) = 165
  AND (SELECT COUNT(*) FROM spells_new WHERE id=7652) = 1
  AND (SELECT COUNT(*) FROM faction_list WHERE id=680) = 1
  AND (SELECT COUNT(*) FROM alternate_currency WHERE id=22) = 1
  AND (SELECT COUNT(*) FROM npc_types WHERE id IN (700075,700135,701022,703004,703038,703011,703042,703046,703044,705032,705035,705003,705017,705023,705028,705034,705004,704014,704000,704004,704010,704012,706045,706035,706047,706048,702012,702020,702042,702006,702000,702037,702007,709003,709002,709034,709035,709036,709056,709074,709076,710043,710047,710008,710022,710017,710069,710066,710074,710068,710031,710035,710052,710060,710071,711016,711017,711129,711012,711010,711009,711013,711018,711019,706009,706010,706001,706003)) = 68
)
));

-- ============================================================================
)LH555_2";
  s += R"LH555_3(-- Owned-id delete block: removes only rows this batch owns (children first), so a
-- re-run starts from a clean slate. Never touches a pre-existing row.
-- ============================================================================
DELETE FROM `lootdrop_entries` WHERE lootdrop_id IN (304101879,304101880,304101930,304101931,304102015,304102016,304102227,304102228,304102229,304102230,304102231,304102232,304102233,304102234,304102235,304102236,304102237,304102238,304102239,304102240,304101787,304101788,304101789,304101790);
DELETE FROM `loottable_entries` WHERE loottable_id IN (304101878,304101929,304102010,304102220,304102221,304102222,304102223,304102224,304102225,304102226,304101791,304101792,304101793,304101794);
DELETE FROM `spawnentry` WHERE spawngroupID IN (304101858,304101859,304101860,304101861,304101862,304101863,304101864,304101917,304101918,304101919,304101920,304101921,304101922,304101923,304101978,304101979,304101980,304101981,304101982,304101983,304101984,304101985,304102136,304102137,304102138,304102139,304102140,304102141,304102142,304102148,304102149,304102150,304102151,304102152,304102153,304102154,304102155,304102160,304102161,304102162,304102163,304102164,304102165,304102166,304102172,304102173,304102174,304102175,304102176,304102177,304102178,304102179,304102184,304102185,304102186,304102187,304102188,304102189,304102190,304102191,304102196,304102197,304102198,304102199,304102200,304102201,304102202,304102203,304102208,304102209,304102210,304102211,304102212,304102213,304102214,304102215,304102216);
DELETE FROM `spawn2` WHERE id IN (304101838,304101839,304101840,304101841,304101842,304101843,304101844,304101905,304101906,304101907,304101908,304101909,304101910,304101911,304101950,304101951,304101952,304101953,304101954,304101955,304101956,304101957,304102052,304102053,304102054,304102055,304102056,304102057,304102058,304102064,304102065,304102066,304102067,304102068,304102069,304102070,304102071,304102076,304102077,304102078,304102079,304102080,304102081,304102082,304102088,304102089,304102090,304102091,304102092,304102093,304102094,304102095,304102100,304102101,304102102,304102103,304102104,304102105,304102106,304102107,304102112,304102113,304102114,304102115,304102116,304102117,304102118,304102119,304102124,304102125,304102126,304102127,304102128,304102129,304102130,304102131,304102132);
DELETE FROM `spawngroup` WHERE id IN (304101858,304101859,304101860,304101861,304101862,304101863,304101864,304101917,304101918,304101919,304101920,304101921,304101922,304101923,304101978,304101979,304101980,304101981,304101982,304101983,304101984,304101985,304102136,304102137,304102138,304102139,304102140,304102141,304102142,304102148,304102149,304102150,304102151,304102152,304102153,304102154,304102155,304102160,304102161,304102162,304102163,304102164,304102165,304102166,304102172,304102173,304102174,304102175,304102176,304102177,304102178,304102179,304102184,304102185,304102186,304102187,304102188,304102189,304102190,304102191,304102196,304102197,304102198,304102199,304102200,304102201,304102202,304102203,304102208,304102209,304102210,304102211,304102212,304102213,304102214,304102215,304102216);
DELETE FROM `task_activities` WHERE taskid IN (920400,920401,920402,920403,920404,920405,920406,920408,920409,920410,920411,920412,920413,920414,920415,920416,920417,920418,920419,920420,920421,920422,920423,920424,920425,920426,920427,920428,920429,920430,920431,920432,920433,920434,920435,920380,920381,920382,920383,920384,920385,920386,920387,920388,920389);
DELETE FROM `tasks` WHERE id IN (920400,920401,920402,920403,920404,920405,920406,920408,920409,920410,920411,920412,920413,920414,920415,920416,920417,920418,920419,920420,920421,920422,920423,920424,920425,920426,920427,920428,920429,920430,920431,920432,920433,920434,920435,920380,920381,920382,920383,920384,920385,920386,920387,920388,920389);
DELETE FROM `achievement_criteria` WHERE id IN (304101805,304101806,304101807,304101808,304101809,304101810,304101811,304101812,304101813,304101814,304101760,304101761,304101762,304101763,304101764,304101765,304101766,304101767,304101768,304101769,304101770,304101771,304101772,304101773,304101776,304101777,304101778,304101779,304101780,304101781,304101782,304101034,304101070,304101071,304101072,304101073,304101074,304101075,304101076,304101077,304101078,304101079,304101080,304101081,304101082,304101083,304101084,304101085,304101086,304101087,304101088,304101089,304101090,304101091,304101092,304101093,304101094,304101095,304101096,304101097,304101098,304101099,304101100,304101101,304101102,304101103,304101104,304101105,304101106,304101107,304101108,304101109,304101110,304101180,304101181,304101182,304101183,304101184,304101185,304101186,304101187,304101188,304101189,304101190,304101191,304101192,304101193,304101194,304101195,304101196,304101197,304101198,304101199,304101200,304101201,304101202,304101203,304101204,304101205,304101206,304101207,304101208,304101209,304101227,304101228,304101229,304101230,304101319,304101320,304101321,304101322,304101323,304101324,304101325,304101326,304101327,304101328,304101329,304101330,304101331,304101332,304101333,304101334,304101335,304101336,304101337,304101338,304101339,304101340,304101341,304101397,304101398,304101399,304101400,304101401,304101402,304101403,304101404,304101405,304101406,304101503,304101504,304101505,304101506,304101507,304101508,304101509,304101510,304101511,304101512,304101513,304101514,304101515,304101516,304101517,304101518,304101519,304101520,304101521,304101522,304101523,304101524,304101626,304101627,304101628,304101629,304101630,304101631,304101632,304101633,304101634,304101635,304101636,304101637,304101638,304101639,304101640,304101641,304101642,304101643,304101644,304101645,304101646,304101647,304101648,304101649,304101650,304101651,304101705,304101706,304101707,304101708,304101709,304101710,304101711,304101712,304101713,304101714,304101715,304101716,304101717,304101718,304101719,304101720,304101721,304101722,304101723,304101724,304101725,304101726,304101727,304101728,304101729,304101730,304101731,304102350,304102351,304102352,304102353,304102354,304102355,304102356);
DELETE FROM `reward_source_entries` WHERE reward_id IN (304101783,304101784,304101785,304101032,304101033,304101775);
DELETE FROM `rewards` WHERE reward_id IN (304101783,304101784,304101785,304101032,304101033,304101775);
DELETE FROM `titles` WHERE id IN (304101786,304101030,304101031,304101774);
DELETE FROM `npc_types` WHERE id IN (304101815,304101816,304101817,304101818,304101837,304101881,304101882,304101883,304101884,304101904,304101932,304101933,304101934,304101935,304101949,304102017,304102018,304102019,304102020,304102021,304102022,304102023,304102024,304102025,304102026,304102027,304102028,304102029,304102030,304102031,304102032,304102033,304102034,304102035,304102036,304102037,304102038,304102039,304102040,304102041,304102042,304102043,304102044,304102045,304102046,304102047,304102048,304102049,304102050,304102051,730974,730975,730976,730977,304101837,304101904,304101949,304102021,304102026,304102031,304102036,304102041,304102046,304102051);
DELETE FROM `npc_faction` WHERE id IN (304102572);
DELETE FROM `dynamic_zone_templates` WHERE id IN (920390,920391,920392,920393,920394,920395,920396,920397,920398,920399);
DELETE FROM `zone` WHERE id IN (304101795,304101796,304101797,304101798,304101799,304101800,304101801,304101802,304101803,304101804);
DELETE FROM `loottable` WHERE id IN (304101878,304101929,304102010,304102220,304102221,304102222,304102223,304102224,304102225,304102226,304101791,304101792,304101793,304101794);
DELETE FROM `lootdrop` WHERE id IN (304101879,304101880,304101930,304101931,304102015,304102016,304102227,304102228,304102229,304102230,304102231,304102232,304102233,304102234,304102235,304102236,304102237,304102238,304102239,304102240,304101787,304101788,304101789,304101790);
DELETE FROM `nms_latent_content` WHERE area='hot_hunter_slayer';

-- ---------- zone: 10 instance rows (version 20) from the pinned public donors ----------
INSERT INTO zone (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) SELECT 304101795,`zoneidnumber`,20,`short_name`,`long_name`,0,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,952.95,1022.59,38.1942,484.0,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,'',`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs` FROM zone WHERE id=5560;
)LH555_3";
  s += R"LH555_4(INSERT INTO zone (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) SELECT 304101796,`zoneidnumber`,20,`short_name`,`long_name`,0,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,0.0,-332.0,1.4607,0.0,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,'',`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs` FROM zone WHERE id=5565;
INSERT INTO zone (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) SELECT 304101797,`zoneidnumber`,20,`short_name`,`long_name`,0,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,102.16,-0.87,-31.5161,365.0,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,'',`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs` FROM zone WHERE id=5561;
INSERT INTO zone (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) SELECT 304101798,`zoneidnumber`,20,`short_name`,`long_name`,0,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,-42.4548,5.7731,14.6729,0.0,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,'',`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs` FROM zone WHERE id=5567;
)LH555_4";
  s += R"LH555_5(INSERT INTO zone (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) SELECT 304101799,`zoneidnumber`,20,`short_name`,`long_name`,0,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,0.0,0.0,-4.447,0.0,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,'',`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs` FROM zone WHERE id=5556;
INSERT INTO zone (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) SELECT 304101800,`zoneidnumber`,20,`short_name`,`long_name`,0,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,59.0,-15.0,-3.5,0.0,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,'',`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs` FROM zone WHERE id=5559;
INSERT INTO zone (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) SELECT 304101801,`zoneidnumber`,20,`short_name`,`long_name`,0,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,-91.0,338.0,62.1451,0.0,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,'',`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs` FROM zone WHERE id=5566;
)LH555_5";
  s += R"LH555_6(INSERT INTO zone (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) SELECT 304101802,`zoneidnumber`,20,`short_name`,`long_name`,0,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,1104.0,-86.0,-17.5838,420.0,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,'',`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs` FROM zone WHERE id=5558;
INSERT INTO zone (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) SELECT 304101803,`zoneidnumber`,20,`short_name`,`long_name`,0,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,-102.0,36.0,-111.7973,0.0,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,'',`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs` FROM zone WHERE id=5562;
INSERT INTO zone (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) SELECT 304101804,`zoneidnumber`,20,`short_name`,`long_name`,0,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,1282.0,-1139.0,0.6995,0.0,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,'',`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs` FROM zone WHERE id=5564;

-- ---------- dynamic_zone_templates: 10 rows (920390-920399) ----------
INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920390, 700, 20, 'Fall of the Tae Ew', 3, 6, 21600, 700, 2824.5, 537.375, 29.375, 350.0, 1, 952.95, 1022.59, 38.1942, 484.0);

INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920391, 701, 20, 'Welcome to My Nightmare', 3, 6, 21600, 701, -42.0, 211.0, 16.125, 182.0, 1, 0.0, -332.0, 1.4607, 0.0);

INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920392, 703, 20, 'The Gardener', 3, 6, 21600, 703, -1674.25, -855.75, -175.0, 231.0, 1, 102.16, -0.87, -31.5161, 365.0);

INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920393, 705, 20, 'No Freedom in Death', 3, 6, 21600, 705, -351.125, -246.25, 32.5, 202.0, 1, -42.4548, 5.7731, 14.6729, 0.0);

INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920394, 704, 20, 'The Stuff of Dreams', 3, 6, 21600, 704, -8.875, 28.875, -1.75, 256.0, 1, 0.0, 0.0, -4.447, 0.0);

INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920395, 706, 20, 'The Illuminating Truth', 3, 6, 21600, 706, 313.0, -340.0, 19.125, 250.0, 1, 59.0, -15.0, -3.5, 0.0);

)LH555_6";
  s += R"LH555_7(INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920396, 702, 20, 'Redemption', 3, 6, 21600, 702, 95.0, 314.0, 64.75, 508.0, 1, -91.0, 338.0, 62.1451, 0.0);

INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920397, 709, 20, 'Catastrophic Power', 3, 6, 21600, 702, 687.0, 542.0, 60.0, 406.0, 1, 1104.0, -86.0, -17.5838, 420.0);

INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920398, 710, 20, 'Miragul''s Vendetta', 3, 6, 21600, 710, 584.75, 648.5, 101.75, 247.0, 1, -102.0, 36.0, -111.7973, 0.0);

INSERT INTO `dynamic_zone_templates` (`id`, `zone_id`, `zone_version`, `name`, `min_players`, `max_players`, `duration_seconds`, `return_zone_id`, `return_x`, `return_y`, `return_z`, `return_h`, `override_zone_in`, `zone_in_x`, `zone_in_y`, `zone_in_z`, `zone_in_h`) VALUES
  (920399, 711, 20, 'An Offering to Thule', 3, 6, 21600, 711, 420.25, 807.5, 215.125, 383.0, 1, 1282.0, -1139.0, 0.6995, 0.0);


-- ---------- npc_faction: 1 row (304102572) ----------
INSERT INTO npc_faction (id,name,primaryfaction,ignore_primary_assist) VALUES (304102572,'HoT authored field mission hostiles',-10,0);

-- ---------- npc_types: 44 mission/peacekeeper actor rows via pinned donors ----------
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101815,'Trail_Captain_Aven',NULL,85,`race`,1,`bodytype`,120000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,0,0,0,0,0,`attack_count`,'','21,1^24,1^25,1',0,0,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,0,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,1,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,0,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=700075;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101816,'Signal_Hunter',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=700074;
)LH555_7";
  s += R"LH555_8(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101817,'Roadline_Sentry',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=700142;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101818,'The_Ambush_Caller',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=700068;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101881,'Lamplighter_Senn',NULL,85,`race`,1,`bodytype`,120000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,0,0,0,0,0,`attack_count`,'','21,1^24,1^25,1',0,0,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,0,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,1,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,0,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=701022;
)LH555_8";
  s += R"LH555_9(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101882,'Wick_Snatcher',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=701024;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101883,'False_Lamplighter',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=701043;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101884,'Keeper_of_the_Last_Wick',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=701025;
)LH555_9";
  s += R"LH555_10(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101932,'Seed_Marshal_Relwen',NULL,85,`race`,1,`bodytype`,120000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,0,0,0,0,0,`attack_count`,'','21,1^24,1^25,1',0,0,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,0,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,1,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,0,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=703038;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101933,'Silt_Burrower',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=703011;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101934,'Sluice_Stalker',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=703007;
)LH555_10";
  s += R"LH555_11(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304101935,'The_Runoff_Keeper',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=703010;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102017,'Survey_Chief_Orrin',NULL,85,`race`,1,`bodytype`,120000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,0,0,0,0,0,`attack_count`,'','21,1^24,1^25,1',0,0,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,0,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,1,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,0,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=705003;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102018,'Chalk-Eating_Viper',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=705028;
)LH555_11";
  s += R"LH555_12(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102019,'Lantern_Thief',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=705032;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102020,'Echo_Collector',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=705017;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102022,'Archivist_Lenna',NULL,85,`race`,1,`bodytype`,120000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,0,0,0,0,0,`attack_count`,'','21,1^24,1^25,1',0,0,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,0,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,1,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,0,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=704000;
)LH555_12";
  s += R"LH555_13(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102023,'Marginal_Scribe',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=704004;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102024,'Ledger_Binder',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=704010;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102025,'The_Unwritten_Editor',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=704012;
)LH555_13";
  s += R"LH555_14(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102027,'Signalkeeper_Thane',NULL,85,`race`,1,`bodytype`,120000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,0,0,0,0,0,`attack_count`,'','21,1^24,1^25,1',0,0,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,0,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,1,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,0,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=706010;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102028,'False_Beacon_Runner',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=706035;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102029,'Pier_Saboteur',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=706045;
)LH555_14";
  s += R"LH555_15(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102030,'Counterfeit_Captain',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=706021;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102032,'Watch_Clerk_Emara',NULL,85,`race`,1,`bodytype`,120000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,0,0,0,0,0,`attack_count`,'','21,1^24,1^25,1',0,0,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,0,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,1,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,0,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=702000;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102033,'Oath-Eater',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=702006;
)LH555_15";
  s += R"LH555_16(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102034,'False_Watch_Guard',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=702020;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102035,'Keeper_of_the_Second_Bell',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=702037;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102037,'Surveyor_Perin',NULL,85,`race`,1,`bodytype`,120000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,0,0,0,0,0,`attack_count`,'','21,1^24,1^25,1',0,0,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,0,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,1,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,0,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=709002;
)LH555_16";
  s += R"LH555_17(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102038,'Needle_Gnawer',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=709005;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102039,'Resonance_Guard',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=709007;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102040,'The_Compass_Breaker',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=709003;
)LH555_17";
  s += R"LH555_18(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102042,'Observer_Neris',NULL,85,`race`,1,`bodytype`,120000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,0,0,0,0,0,`attack_count`,'','21,1^24,1^25,1',0,0,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,0,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,1,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,0,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=710017;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102043,'Borrowed_Reflection',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=710014;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102044,'Shade_Courier',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=710018;
)LH555_18";
  s += R"LH555_19(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102045,'The_Image_Broker',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=710009;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102047,'Roadwarden_Sella',NULL,85,`race`,1,`bodytype`,120000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,0,0,0,0,0,`attack_count`,'','21,1^24,1^25,1',0,0,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,0,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,1,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,0,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=711012;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102048,'Roadside_Whisper',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=711016;
)LH555_19";
  s += R"LH555_20(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102049,'Junction_Watcher',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=711017;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 304102050,'The_Hollow_Standard',NULL,85,`race`,1,`bodytype`,250000,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,0,0,`greed`,0,0,0,304102572,0,0,1000,3500,`attack_count`,'','',14,12,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,0,`AC`,1,0,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,20,0,`scalerate`,0,0,0,0,0,`spellscale`,`healscale`,0,0,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,0,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,1,0,`stuck_behavior`,`model`,`flymode`,1,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id` FROM npc_types WHERE id=711019;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 730974,'#Peacekeeper_of_Anriella',donor.`lastname`,GREATEST(donor.level,96),donor.`race`,donor.`class`,donor.`bodytype`,profile.hp,donor.`mana`,donor.`gender`,donor.`texture`,donor.`helmtexture`,donor.`herosforgemodel`,donor.`size`,donor.`hp_regen_rate`,donor.`hp_regen_per_second`,donor.`mana_regen_rate`,304101791,0,donor.`greed`,donor.`alt_currency_id`,0,0,0,donor.`adventure_template_id`,donor.`trap_template`,profile.mindmg,profile.maxdmg,donor.`attack_count`,donor.`npcspecialattks`,'',donor.`aggroradius`,donor.`assistradius`,donor.`face`,donor.`luclin_hairstyle`,donor.`luclin_haircolor`,donor.`luclin_eyecolor`,donor.`luclin_eyecolor2`,donor.`luclin_beardcolor`,donor.`luclin_beard`,donor.`drakkin_heritage`,donor.`drakkin_tattoo`,donor.`drakkin_details`,donor.`armortint_id`,donor.`armortint_red`,donor.`armortint_green`,donor.`armortint_blue`,donor.`d_melee_texture1`,donor.`d_melee_texture2`,donor.`ammo_idfile`,donor.`prim_melee_type`,donor.`sec_melee_type`,donor.`ranged_type`,donor.`runspeed`,donor.`MR`,donor.`CR`,donor.`DR`,donor.`FR`,donor.`PR`,donor.`Corrup`,donor.`PhR`,donor.`see_invis`,donor.`see_invis_undead`,donor.`qglobal`,GREATEST(donor.AC,profile.AC),donor.`npc_aggro`,donor.`spawn_limit`,donor.`attack_speed`,donor.`attack_delay`,donor.`findable`,donor.`STR`,donor.`STA`,donor.`DEX`,donor.`AGI`,donor.`_INT`,donor.`WIS`,donor.`CHA`,donor.`see_hide`,donor.`see_improved_hide`,donor.`trackable`,donor.`isbot`,donor.`exclude`,donor.`ATK`,donor.`Accuracy`,donor.`Avoidance`,donor.`slow_mitigation`,donor.`version`,0,donor.`scalerate`,donor.`private_corpse`,donor.`unique_spawn_by_name`,donor.`underwater`,0,0,donor.`spellscale`,donor.`healscale`,donor.`no_target_hotkey`,donor.`raid_target`,donor.`armtexture`,donor.`bracertexture`,donor.`handtexture`,donor.`legtexture`,donor.`feettexture`,donor.`light`,donor.`walkspeed`,donor.`peqid`,donor.`unique_`,donor.`fixed`,donor.`ignore_despawn`,donor.`show_name`,donor.`untargetable`,donor.`charm_ac`,donor.`charm_min_dmg`,donor.`charm_max_dmg`,donor.`charm_attack_delay`,donor.`charm_accuracy_rating`,donor.`charm_avoidance_rating`,donor.`charm_atk`,1,1,donor.`stuck_behavior`,donor.`model`,donor.`flymode`,donor.`always_aggro`,donor.`exp_mod`,donor.`heroic_strikethrough`,donor.`faction_amount`,donor.`keeps_sold_items`,donor.`is_parcel_merchant`,donor.`multiquest_enabled`,donor.`npc_tint_id` FROM npc_types donor JOIN npc_types profile ON profile.id=752234 WHERE donor.id=730165;
)LH555_20";
  s += R"LH555_21(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 730975,'#Peacekeeper_of_Melretia',donor.`lastname`,GREATEST(donor.level,96),donor.`race`,donor.`class`,donor.`bodytype`,profile.hp,donor.`mana`,donor.`gender`,donor.`texture`,donor.`helmtexture`,donor.`herosforgemodel`,donor.`size`,donor.`hp_regen_rate`,donor.`hp_regen_per_second`,donor.`mana_regen_rate`,304101792,0,donor.`greed`,donor.`alt_currency_id`,0,0,0,donor.`adventure_template_id`,donor.`trap_template`,profile.mindmg,profile.maxdmg,donor.`attack_count`,donor.`npcspecialattks`,'',donor.`aggroradius`,donor.`assistradius`,donor.`face`,donor.`luclin_hairstyle`,donor.`luclin_haircolor`,donor.`luclin_eyecolor`,donor.`luclin_eyecolor2`,donor.`luclin_beardcolor`,donor.`luclin_beard`,donor.`drakkin_heritage`,donor.`drakkin_tattoo`,donor.`drakkin_details`,donor.`armortint_id`,donor.`armortint_red`,donor.`armortint_green`,donor.`armortint_blue`,donor.`d_melee_texture1`,donor.`d_melee_texture2`,donor.`ammo_idfile`,donor.`prim_melee_type`,donor.`sec_melee_type`,donor.`ranged_type`,donor.`runspeed`,donor.`MR`,donor.`CR`,donor.`DR`,donor.`FR`,donor.`PR`,donor.`Corrup`,donor.`PhR`,donor.`see_invis`,donor.`see_invis_undead`,donor.`qglobal`,GREATEST(donor.AC,profile.AC),donor.`npc_aggro`,donor.`spawn_limit`,donor.`attack_speed`,donor.`attack_delay`,donor.`findable`,donor.`STR`,donor.`STA`,donor.`DEX`,donor.`AGI`,donor.`_INT`,donor.`WIS`,donor.`CHA`,donor.`see_hide`,donor.`see_improved_hide`,donor.`trackable`,donor.`isbot`,donor.`exclude`,donor.`ATK`,donor.`Accuracy`,donor.`Avoidance`,donor.`slow_mitigation`,donor.`version`,0,donor.`scalerate`,donor.`private_corpse`,donor.`unique_spawn_by_name`,donor.`underwater`,0,0,donor.`spellscale`,donor.`healscale`,donor.`no_target_hotkey`,donor.`raid_target`,donor.`armtexture`,donor.`bracertexture`,donor.`handtexture`,donor.`legtexture`,donor.`feettexture`,donor.`light`,donor.`walkspeed`,donor.`peqid`,donor.`unique_`,donor.`fixed`,donor.`ignore_despawn`,donor.`show_name`,donor.`untargetable`,donor.`charm_ac`,donor.`charm_min_dmg`,donor.`charm_max_dmg`,donor.`charm_attack_delay`,donor.`charm_accuracy_rating`,donor.`charm_avoidance_rating`,donor.`charm_atk`,1,1,donor.`stuck_behavior`,donor.`model`,donor.`flymode`,donor.`always_aggro`,donor.`exp_mod`,donor.`heroic_strikethrough`,donor.`faction_amount`,donor.`keeps_sold_items`,donor.`is_parcel_merchant`,donor.`multiquest_enabled`,donor.`npc_tint_id` FROM npc_types donor JOIN npc_types profile ON profile.id=752234 WHERE donor.id=730283;
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 730976,'#Peacekeeper_of_Erion',donor.`lastname`,GREATEST(donor.level,96),donor.`race`,donor.`class`,donor.`bodytype`,profile.hp,donor.`mana`,donor.`gender`,donor.`texture`,donor.`helmtexture`,donor.`herosforgemodel`,donor.`size`,donor.`hp_regen_rate`,donor.`hp_regen_per_second`,donor.`mana_regen_rate`,304101793,0,donor.`greed`,donor.`alt_currency_id`,0,0,0,donor.`adventure_template_id`,donor.`trap_template`,profile.mindmg,profile.maxdmg,donor.`attack_count`,donor.`npcspecialattks`,'',donor.`aggroradius`,donor.`assistradius`,donor.`face`,donor.`luclin_hairstyle`,donor.`luclin_haircolor`,donor.`luclin_eyecolor`,donor.`luclin_eyecolor2`,donor.`luclin_beardcolor`,donor.`luclin_beard`,donor.`drakkin_heritage`,donor.`drakkin_tattoo`,donor.`drakkin_details`,donor.`armortint_id`,donor.`armortint_red`,donor.`armortint_green`,donor.`armortint_blue`,donor.`d_melee_texture1`,donor.`d_melee_texture2`,donor.`ammo_idfile`,donor.`prim_melee_type`,donor.`sec_melee_type`,donor.`ranged_type`,donor.`runspeed`,donor.`MR`,donor.`CR`,donor.`DR`,donor.`FR`,donor.`PR`,donor.`Corrup`,donor.`PhR`,donor.`see_invis`,donor.`see_invis_undead`,donor.`qglobal`,GREATEST(donor.AC,profile.AC),donor.`npc_aggro`,donor.`spawn_limit`,donor.`attack_speed`,donor.`attack_delay`,donor.`findable`,donor.`STR`,donor.`STA`,donor.`DEX`,donor.`AGI`,donor.`_INT`,donor.`WIS`,donor.`CHA`,donor.`see_hide`,donor.`see_improved_hide`,donor.`trackable`,donor.`isbot`,donor.`exclude`,donor.`ATK`,donor.`Accuracy`,donor.`Avoidance`,donor.`slow_mitigation`,donor.`version`,0,donor.`scalerate`,donor.`private_corpse`,donor.`unique_spawn_by_name`,donor.`underwater`,0,0,donor.`spellscale`,donor.`healscale`,donor.`no_target_hotkey`,donor.`raid_target`,donor.`armtexture`,donor.`bracertexture`,donor.`handtexture`,donor.`legtexture`,donor.`feettexture`,donor.`light`,donor.`walkspeed`,donor.`peqid`,donor.`unique_`,donor.`fixed`,donor.`ignore_despawn`,donor.`show_name`,donor.`untargetable`,donor.`charm_ac`,donor.`charm_min_dmg`,donor.`charm_max_dmg`,donor.`charm_attack_delay`,donor.`charm_accuracy_rating`,donor.`charm_avoidance_rating`,donor.`charm_atk`,1,1,donor.`stuck_behavior`,donor.`model`,donor.`flymode`,donor.`always_aggro`,donor.`exp_mod`,donor.`heroic_strikethrough`,donor.`faction_amount`,donor.`keeps_sold_items`,donor.`is_parcel_merchant`,donor.`multiquest_enabled`,donor.`npc_tint_id` FROM npc_types donor JOIN npc_types profile ON profile.id=752234 WHERE donor.id=730388;
)LH555_21";
  s += R"LH555_22(INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `mana`, `gender`, `texture`, `helmtexture`, `herosforgemodel`, `size`, `hp_regen_rate`, `hp_regen_per_second`, `mana_regen_rate`, `loottable_id`, `merchant_id`, `greed`, `alt_currency_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `attack_count`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `face`, `luclin_hairstyle`, `luclin_haircolor`, `luclin_eyecolor`, `luclin_eyecolor2`, `luclin_beardcolor`, `luclin_beard`, `drakkin_heritage`, `drakkin_tattoo`, `drakkin_details`, `armortint_id`, `armortint_red`, `armortint_green`, `armortint_blue`, `d_melee_texture1`, `d_melee_texture2`, `ammo_idfile`, `prim_melee_type`, `sec_melee_type`, `ranged_type`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `Corrup`, `PhR`, `see_invis`, `see_invis_undead`, `qglobal`, `AC`, `npc_aggro`, `spawn_limit`, `attack_speed`, `attack_delay`, `findable`, `STR`, `STA`, `DEX`, `AGI`, `_INT`, `WIS`, `CHA`, `see_hide`, `see_improved_hide`, `trackable`, `isbot`, `exclude`, `ATK`, `Accuracy`, `Avoidance`, `slow_mitigation`, `version`, `maxlevel`, `scalerate`, `private_corpse`, `unique_spawn_by_name`, `underwater`, `isquest`, `emoteid`, `spellscale`, `healscale`, `no_target_hotkey`, `raid_target`, `armtexture`, `bracertexture`, `handtexture`, `legtexture`, `feettexture`, `light`, `walkspeed`, `peqid`, `unique_`, `fixed`, `ignore_despawn`, `show_name`, `untargetable`, `charm_ac`, `charm_min_dmg`, `charm_max_dmg`, `charm_attack_delay`, `charm_accuracy_rating`, `charm_avoidance_rating`, `charm_atk`, `skip_global_loot`, `rare_spawn`, `stuck_behavior`, `model`, `flymode`, `always_aggro`, `exp_mod`, `heroic_strikethrough`, `faction_amount`, `keeps_sold_items`, `is_parcel_merchant`, `multiquest_enabled`, `npc_tint_id`) SELECT 730977,'#Peacekeeper_of_Fal`Kaa',donor.`lastname`,GREATEST(donor.level,96),donor.`race`,donor.`class`,donor.`bodytype`,profile.hp,donor.`mana`,donor.`gender`,donor.`texture`,donor.`helmtexture`,donor.`herosforgemodel`,donor.`size`,donor.`hp_regen_rate`,donor.`hp_regen_per_second`,donor.`mana_regen_rate`,304101794,0,donor.`greed`,donor.`alt_currency_id`,0,0,0,donor.`adventure_template_id`,donor.`trap_template`,profile.mindmg,profile.maxdmg,donor.`attack_count`,donor.`npcspecialattks`,'',donor.`aggroradius`,donor.`assistradius`,donor.`face`,donor.`luclin_hairstyle`,donor.`luclin_haircolor`,donor.`luclin_eyecolor`,donor.`luclin_eyecolor2`,donor.`luclin_beardcolor`,donor.`luclin_beard`,donor.`drakkin_heritage`,donor.`drakkin_tattoo`,donor.`drakkin_details`,donor.`armortint_id`,donor.`armortint_red`,donor.`armortint_green`,donor.`armortint_blue`,donor.`d_melee_texture1`,donor.`d_melee_texture2`,donor.`ammo_idfile`,donor.`prim_melee_type`,donor.`sec_melee_type`,donor.`ranged_type`,donor.`runspeed`,donor.`MR`,donor.`CR`,donor.`DR`,donor.`FR`,donor.`PR`,donor.`Corrup`,donor.`PhR`,donor.`see_invis`,donor.`see_invis_undead`,donor.`qglobal`,GREATEST(donor.AC,profile.AC),donor.`npc_aggro`,donor.`spawn_limit`,donor.`attack_speed`,donor.`attack_delay`,donor.`findable`,donor.`STR`,donor.`STA`,donor.`DEX`,donor.`AGI`,donor.`_INT`,donor.`WIS`,donor.`CHA`,donor.`see_hide`,donor.`see_improved_hide`,donor.`trackable`,donor.`isbot`,donor.`exclude`,donor.`ATK`,donor.`Accuracy`,donor.`Avoidance`,donor.`slow_mitigation`,donor.`version`,0,donor.`scalerate`,donor.`private_corpse`,donor.`unique_spawn_by_name`,donor.`underwater`,0,0,donor.`spellscale`,donor.`healscale`,donor.`no_target_hotkey`,donor.`raid_target`,donor.`armtexture`,donor.`bracertexture`,donor.`handtexture`,donor.`legtexture`,donor.`feettexture`,donor.`light`,donor.`walkspeed`,donor.`peqid`,donor.`unique_`,donor.`fixed`,donor.`ignore_despawn`,donor.`show_name`,donor.`untargetable`,donor.`charm_ac`,donor.`charm_min_dmg`,donor.`charm_max_dmg`,donor.`charm_attack_delay`,donor.`charm_accuracy_rating`,donor.`charm_avoidance_rating`,donor.`charm_atk`,1,1,donor.`stuck_behavior`,donor.`model`,donor.`flymode`,donor.`always_aggro`,donor.`exp_mod`,donor.`heroic_strikethrough`,donor.`faction_amount`,donor.`keeps_sold_items`,donor.`is_parcel_merchant`,donor.`multiquest_enabled`,donor.`npc_tint_id` FROM npc_types donor JOIN npc_types profile ON profile.id=752234 WHERE donor.id=730048;

-- ---------- npc_types: 10 mission chests derived from the upstream 381978 template ----------
INSERT INTO `npc_types` (`id`, `name`, `lastname`, `level`, `race`, `class`, `bodytype`, `hp`, `gender`, `texture`, `helmtexture`, `size`, `loottable_id`, `merchant_id`, `npc_spells_id`, `npc_spells_effects_id`, `npc_faction_id`, `adventure_template_id`, `trap_template`, `mindmg`, `maxdmg`, `npcspecialattks`, `special_abilities`, `aggroradius`, `assistradius`, `runspeed`, `MR`, `CR`, `DR`, `FR`, `PR`, `qglobal`, `AC`, `attack_delay`, `version`, `emoteid`, `raid_target`, `skip_global_loot`, `flymode`, `always_aggro`) VALUES
  (304101837, 'Survey_Supply_Chest', NULL, 1, 378, 62, 5, 1, 2, 2, 0, 3, 304101878, 0, 0, 0, 0, 0, 0, 0, 0, '', '21,1^24,1^25,1', 0, 0, 0, 35, 35, 35, 35, 35, 0, 335, 30, 20, 0, 0, 1, 0, 0),
  (304101904, 'Survey_Supply_Chest', NULL, 1, 378, 62, 5, 1, 2, 2, 0, 3, 304101929, 0, 0, 0, 0, 0, 0, 0, 0, '', '21,1^24,1^25,1', 0, 0, 0, 35, 35, 35, 35, 35, 0, 335, 30, 20, 0, 0, 1, 0, 0),
  (304101949, 'Survey_Supply_Chest', NULL, 1, 378, 62, 5, 1, 2, 2, 0, 3, 304102010, 0, 0, 0, 0, 0, 0, 0, 0, '', '21,1^24,1^25,1', 0, 0, 0, 35, 35, 35, 35, 35, 0, 335, 30, 20, 0, 0, 1, 0, 0),
  (304102021, 'Survey_Supply_Chest', NULL, 1, 378, 62, 5, 1, 2, 2, 0, 3, 304102220, 0, 0, 0, 0, 0, 0, 0, 0, '', '21,1^24,1^25,1', 0, 0, 0, 35, 35, 35, 35, 35, 0, 335, 30, 20, 0, 0, 1, 0, 0),
  (304102026, 'Survey_Supply_Chest', NULL, 1, 378, 62, 5, 1, 2, 2, 0, 3, 304102221, 0, 0, 0, 0, 0, 0, 0, 0, '', '21,1^24,1^25,1', 0, 0, 0, 35, 35, 35, 35, 35, 0, 335, 30, 20, 0, 0, 1, 0, 0),
  (304102031, 'Survey_Supply_Chest', NULL, 1, 378, 62, 5, 1, 2, 2, 0, 3, 304102222, 0, 0, 0, 0, 0, 0, 0, 0, '', '21,1^24,1^25,1', 0, 0, 0, 35, 35, 35, 35, 35, 0, 335, 30, 20, 0, 0, 1, 0, 0),
  (304102036, 'Survey_Supply_Chest', NULL, 1, 378, 62, 5, 1, 2, 2, 0, 3, 304102223, 0, 0, 0, 0, 0, 0, 0, 0, '', '21,1^24,1^25,1', 0, 0, 0, 35, 35, 35, 35, 35, 0, 335, 30, 20, 0, 0, 1, 0, 0),
  (304102041, 'Survey_Supply_Chest', NULL, 1, 378, 62, 5, 1, 2, 2, 0, 3, 304102224, 0, 0, 0, 0, 0, 0, 0, 0, '', '21,1^24,1^25,1', 0, 0, 0, 35, 35, 35, 35, 35, 0, 335, 30, 20, 0, 0, 1, 0, 0),
  (304102046, 'Survey_Supply_Chest', NULL, 1, 378, 62, 5, 1, 2, 2, 0, 3, 304102225, 0, 0, 0, 0, 0, 0, 0, 0, '', '21,1^24,1^25,1', 0, 0, 0, 35, 35, 35, 35, 35, 0, 335, 30, 20, 0, 0, 1, 0, 0),
  (304102051, 'Survey_Supply_Chest', NULL, 1, 378, 62, 5, 1, 2, 2, 0, 3, 304102226, 0, 0, 0, 0, 0, 0, 0, 0, '', '21,1^24,1^25,1', 0, 0, 0, 35, 35, 35, 35, 35, 0, 335, 30, 20, 0, 0, 1, 0, 0);


-- ---------- spawngroup: 77 row(s) ----------
INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101858, 'HoT 920380 304101838');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101859, 'HoT 920380 304101839');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101860, 'HoT 920380 304101840');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101861, 'HoT 920380 304101841');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101862, 'HoT 920380 304101842');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101863, 'HoT 920380 304101843');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101864, 'HoT 920380 304101844');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101917, 'HoT 920381 304101905');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101918, 'HoT 920381 304101906');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101919, 'HoT 920381 304101907');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101920, 'HoT 920381 304101908');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101921, 'HoT 920381 304101909');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101922, 'HoT 920381 304101910');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101923, 'HoT 920381 304101911');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101978, 'HoT 920382 304101950');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101979, 'HoT 920382 304101951');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101980, 'HoT 920382 304101952');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101981, 'HoT 920382 304101953');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101982, 'HoT 920382 304101954');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101983, 'HoT 920382 304101955');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101984, 'HoT 920382 304101956');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304101985, 'HoT 920382 304101957');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102136, 'HoT 920383 304102052');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102137, 'HoT 920383 304102053');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102138, 'HoT 920383 304102054');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102139, 'HoT 920383 304102055');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102140, 'HoT 920383 304102056');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102141, 'HoT 920383 304102057');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102142, 'HoT 920383 304102058');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102148, 'HoT 920384 304102064');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102149, 'HoT 920384 304102065');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102150, 'HoT 920384 304102066');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102151, 'HoT 920384 304102067');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102152, 'HoT 920384 304102068');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102153, 'HoT 920384 304102069');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102154, 'HoT 920384 304102070');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102155, 'HoT 920384 304102071');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102160, 'HoT 920385 304102076');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102161, 'HoT 920385 304102077');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102162, 'HoT 920385 304102078');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102163, 'HoT 920385 304102079');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102164, 'HoT 920385 304102080');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102165, 'HoT 920385 304102081');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102166, 'HoT 920385 304102082');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102172, 'HoT 920386 304102088');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102173, 'HoT 920386 304102089');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
)LH555_22";
  s += R"LH555_23(  (304102174, 'HoT 920386 304102090');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102175, 'HoT 920386 304102091');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102176, 'HoT 920386 304102092');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102177, 'HoT 920386 304102093');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102178, 'HoT 920386 304102094');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102179, 'HoT 920386 304102095');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102184, 'HoT 920387 304102100');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102185, 'HoT 920387 304102101');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102186, 'HoT 920387 304102102');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102187, 'HoT 920387 304102103');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102188, 'HoT 920387 304102104');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102189, 'HoT 920387 304102105');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102190, 'HoT 920387 304102106');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102191, 'HoT 920387 304102107');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102196, 'HoT 920388 304102112');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102197, 'HoT 920388 304102113');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102198, 'HoT 920388 304102114');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102199, 'HoT 920388 304102115');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102200, 'HoT 920388 304102116');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102201, 'HoT 920388 304102117');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102202, 'HoT 920388 304102118');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102203, 'HoT 920388 304102119');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102208, 'HoT 920389 304102124');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102209, 'HoT 920389 304102125');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102210, 'HoT 920389 304102126');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102211, 'HoT 920389 304102127');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102212, 'HoT 920389 304102128');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102213, 'HoT 920389 304102129');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102214, 'HoT 920389 304102130');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102215, 'HoT 920389 304102131');

INSERT INTO `spawngroup` (`id`, `name`) VALUES
  (304102216, 'HoT 920389 304102132');


-- ---------- spawn2: 77 row(s) ----------
INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101838, 304101858, 'feerrott2', 20, 962.95, 1034.59, 39.4834, 312.612, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101839, 304101859, 'feerrott2', 20, 886.95, 1000.59, 40.5, 101.781, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101840, 304101860, 'feerrott2', 20, 870.95, 989.59, 40.5, 96.822, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101841, 304101861, 'feerrott2', 20, 1021.95, 1012.59, 33.5605, 395.728, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101842, 304101862, 'feerrott2', 20, 1040.95, 1062.59, 41.815, 349.235, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101843, 304101863, 'feerrott2', 20, 1067.95, 1079.59, 41.7361, 346.503, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101844, 304101864, 'feerrott2', 20, 953.95, 1001.59, 34.644, 508.123, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101905, 304101917, 'thulehouse1', 20, 10.0, -320.0, 1.4607, 312.612, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101906, 304101918, 'thulehouse1', 20, -27.0, -277.0, 2.0237, 218.813, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101907, 304101919, 'thulehouse1', 20, -41.0, -253.0, 1.3728, 216.99, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101908, 304101920, 'thulehouse1', 20, 40.0, -279.0, 1.3319, 308.683, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101909, 304101921, 'thulehouse1', 20, 61.0, -260.0, 1.4565, 313.276, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101910, 304101922, 'thulehouse1', 20, 64.0, -225.0, 1.4565, 299.925, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101911, 304101923, 'thulehouse1', 20, 1.0, -347.0, 1.4607, 506.576, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101950, 304101978, 'housegarden', 20, 112.16, 11.13, -31.4331, 312.612, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101951, 304101979, 'housegarden', 20, 64.16, -22.87, -39.3731, 85.236, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101952, 304101980, 'housegarden', 20, 50.16, -9.87, -39.3731, 114.035, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101953, 304101981, 'housegarden', 20, 37.16, -23.87, -38.6729, 100.286, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101954, 304101982, 'housegarden', 20, 119.16, 43.13, -31.4188, 286.044, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101955, 304101983, 'housegarden', 20, 138.16, 75.13, -31.4188, 292.048, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101956, 304101984, 'housegarden', 20, 181.4483, 78.4352, -31.4188, 319.991, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304101957, 304101985, 'housegarden', 20, 103.16, -21.87, -31.5078, 508.123, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102052, 304102136, 'well', 20, -50.4548, -0.2269, 13.0613, 75.563, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102053, 304102137, 'well', 20, -69.4548, -21.2269, 11.0564, 64.0, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102054, 304102138, 'well', 20, -85.4548, -39.2269, 2.8513, 62.148, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102055, 304102139, 'well', 20, -70.7215, 5.7731, 11.8122, 128.0, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102056, 304102140, 'well', 20, -73.6548, -5.0269, 9.6824, 100.845, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102057, 304102141, 'well', 20, -87.2548, -24.6269, 1.2466, 79.417, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102058, 304102142, 'well', 20, -50.4548, -12.2269, 13.8588, 34.08, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102064, 304102148, 'thulelibrary', 20, 10.0, 12.0, -4.447, 312.612, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102065, 304102149, 'thulelibrary', 20, 6.0, 62.0, -4.4464, 263.861, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102066, 304102150, 'thulelibrary', 20, 58.0, 72.0, -4.4436, 311.258, 86400, 0, 0, 0, 1);

)LH555_23";
  s += R"LH555_24(INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102067, 304102151, 'thulelibrary', 20, -7.0, 53.0, -4.4485, 245.299, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102068, 304102152, 'thulelibrary', 20, -7.0, 81.0, -4.4494, 248.975, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102069, 304102153, 'thulelibrary', 20, -7.0, 93.0, -4.4481, 249.878, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102070, 304102154, 'thulelibrary', 20, 46.0, 98.0, -4.4481, 291.761, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102071, 304102155, 'thulelibrary', 20, 1.0, -9.0, -4.447, 502.983, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102076, 304102160, 'fallen', 20, 69.0, -3.0, -3.5, 312.612, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102077, 304102161, 'fallen', 20, 88.7427, 4.9038, -3.5, 335.943, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102078, 304102162, 'fallen', 20, 77.8094, 1.3038, -3.5, 325.805, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102079, 304102163, 'fallen', 20, 171.0, -22.0, 8.4209, 389.086, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102080, 304102164, 'fallen', 20, 150.0, -36.0, -3.5, 402.481, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102081, 304102165, 'fallen', 20, 210.0, 6.0, 8.351, 372.74, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102082, 304102166, 'fallen', 20, 60.0, -36.0, -3.5, 508.123, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102088, 304102172, 'thulehouse2', 20, -84.0, 353.0, 62.1451, 291.58, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102089, 304102173, 'thulehouse2', 20, -67.0, 392.0, 60.3032, 290.08, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102090, 304102174, 'thulehouse2', 20, -59.0, 420.0, 50.038, 286.319, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102091, 304102175, 'thulehouse2', 20, -134.0, 386.0, 62.1451, 196.473, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102092, 304102176, 'thulehouse2', 20, -144.0, 406.0, 62.1451, 202.05, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102093, 304102177, 'thulehouse2', 20, -162.0, 425.0, 62.1451, 200.224, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102094, 304102178, 'thulehouse2', 20, -162.0, 435.0, 62.1451, 204.512, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102095, 304102179, 'thulehouse2', 20, -90.0, 317.0, 62.3164, 508.123, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102100, 304102184, 'alkabormare', 20, 1114.0, -74.0, -17.3685, 312.612, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102101, 304102185, 'alkabormare', 20, 1042.0, -61.0, -22.8261, 159.233, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102102, 304102186, 'alkabormare', 20, 1006.0, -47.0, -26.0114, 158.863, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102103, 304102187, 'alkabormare', 20, 995.0, -79.0, -25.2213, 133.226, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102104, 304102188, 'alkabormare', 20, 1056.0, -151.0, -21.1242, 51.832, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102105, 304102189, 'alkabormare', 20, 1020.0, -169.0, -26.4339, 64.488, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102106, 304102190, 'alkabormare', 20, 968.0, -117.0, -25.3376, 109.738, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102107, 304102191, 'alkabormare', 20, 1105.0, -107.0, -14.5853, 508.123, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102112, 304102196, 'miragulmare', 20, -92.0, 48.0, -110.4015, 312.612, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102113, 304102197, 'miragulmare', 20, -50.0, 6.0, -114.6462, 426.641, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102114, 304102198, 'miragulmare', 20, -32.0, -15.0, -123.0596, 435.308, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102115, 304102199, 'miragulmare', 20, -19.0, -10.0, -126.8615, 425.239, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102116, 304102200, 'miragulmare', 20, -18.0, 53.0, -111.6208, 367.728, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102117, 304102201, 'miragulmare', 20, 15.0, 67.0, -113.7619, 362.894, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102118, 304102202, 'miragulmare', 20, 36.0, 36.0, -111.5743, 384.0, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102119, 304102203, 'miragulmare', 20, -101.0, 15.0, -112.9933, 508.123, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102124, 304102208, 'thuledream', 20, 1292.0, -1130.0, 1.2804, 324.285, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102125, 304102209, 'thuledream', 20, 1239.0, -1061.0, -0.5221, 214.944, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102126, 304102210, 'thuledream', 20, 1215.0, -1052.0, 1.6748, 202.524, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102127, 304102211, 'thuledream', 20, 1206.0, -1036.0, 4.8395, 204.199, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102128, 304102212, 'thuledream', 20, 1162.0, -1064.0, 1.5589, 173.519, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102129, 304102213, 'thuledream', 20, 1153.0, -1016.0, 9.5576, 190.06, 86400, 0, 0, 0, 1);

)LH555_24";
  s += R"LH555_25(INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102130, 304102214, 'thuledream', 20, 1132.0, -1042.0, 5.4165, 174.776, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102131, 304102215, 'thuledream', 20, 1102.0, -991.0, 7.8924, 184.075, 86400, 0, 0, 0, 1);

INSERT INTO `spawn2` (`id`, `spawngroupID`, `zone`, `version`, `x`, `y`, `z`, `heading`, `respawntime`, `variance`, `pathgrid`, `_condition`, `cond_value`) VALUES
  (304102132, 304102216, 'thuledream', 20, 1283.0, -1160.0, 4.2894, 508.123, 86400, 0, 0, 0, 1);


-- ---------- spawnentry: 77 row(s) ----------
INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101858, 304101815, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101859, 304101816, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101860, 304101816, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101861, 304101817, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101862, 304101817, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101863, 304101818, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101864, 304101837, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101917, 304101881, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101918, 304101882, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101919, 304101882, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101920, 304101883, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101921, 304101883, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101922, 304101884, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101923, 304101904, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101978, 304101932, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101979, 304101933, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101980, 304101933, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101981, 304101933, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101982, 304101934, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101983, 304101934, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101984, 304101935, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304101985, 304101949, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102136, 304102017, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102137, 304102018, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102138, 304102018, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102139, 304102019, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102140, 304102019, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102141, 304102020, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102142, 304102021, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102148, 304102022, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102149, 304102023, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102150, 304102023, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102151, 304102023, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102152, 304102024, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102153, 304102024, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102154, 304102025, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102155, 304102026, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102160, 304102027, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102161, 304102028, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102162, 304102028, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102163, 304102029, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102164, 304102029, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102165, 304102030, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102166, 304102031, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102172, 304102032, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102173, 304102033, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102174, 304102033, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102175, 304102034, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102176, 304102034, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102177, 304102034, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102178, 304102035, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102179, 304102036, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102184, 304102037, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102185, 304102038, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102186, 304102038, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102187, 304102038, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102188, 304102039, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102189, 304102039, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102190, 304102040, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102191, 304102041, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102196, 304102042, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102197, 304102043, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102198, 304102043, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102199, 304102043, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102200, 304102044, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102201, 304102044, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102202, 304102045, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102203, 304102046, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102208, 304102047, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102209, 304102048, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102210, 304102048, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102211, 304102048, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102212, 304102049, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102213, 304102049, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102214, 304102049, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102215, 304102050, 100, 1);

INSERT INTO `spawnentry` (`spawngroupID`, `npcID`, `chance`, `condition_value_filter`) VALUES
  (304102216, 304102051, 100, 1);


-- ---------- loottable: 14 row(s) ----------
INSERT INTO `loottable` (`id`, `name`) VALUES
  (304101878, 'HoT 920380 field supply chest');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304101929, 'HoT 920381 field supply chest');

)LH555_25";
  s += R"LH555_26(INSERT INTO `loottable` (`id`, `name`) VALUES
  (304102010, 'HoT 920382 field supply chest');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304102220, 'HoT 920383 field supply chest');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304102221, 'HoT 920384 field supply chest');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304102222, 'HoT 920385 field supply chest');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304102223, 'HoT 920386 field supply chest');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304102224, 'HoT 920387 field supply chest');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304102225, 'HoT 920388 field supply chest');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304102226, 'HoT 920389 field supply chest');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304101791, 'May VoA Hunter Peacekeeper of Anriella');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304101792, 'May VoA Hunter Peacekeeper of Melretia');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304101793, 'May VoA Hunter Peacekeeper of Erion');

INSERT INTO `loottable` (`id`, `name`) VALUES
  (304101794, 'May VoA Hunter Peacekeeper of Fal`Kaa');


-- ---------- lootdrop: 24 row(s) ----------
INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304101879, 'HoT 920380 period gear');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304101880, 'HoT 920380 spell fragments');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304101930, 'HoT 920381 period gear');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304101931, 'HoT 920381 spell fragments');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102015, 'HoT 920382 period gear');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102016, 'HoT 920382 spell fragments');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102227, 'HoT 920383 period gear');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102228, 'HoT 920383 spell fragments');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102229, 'HoT 920384 period gear');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102230, 'HoT 920384 spell fragments');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102231, 'HoT 920385 period gear');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102232, 'HoT 920385 spell fragments');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102233, 'HoT 920386 period gear');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102234, 'HoT 920386 spell fragments');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102235, 'HoT 920387 period gear');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102236, 'HoT 920387 spell fragments');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102237, 'HoT 920388 period gear');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102238, 'HoT 920388 spell fragments');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102239, 'HoT 920389 period gear');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304102240, 'HoT 920389 spell fragments');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304101787, 'May VoA Hunter Peacekeeper of Anriella');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304101788, 'May VoA Hunter Peacekeeper of Melretia');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304101789, 'May VoA Hunter Peacekeeper of Erion');

INSERT INTO `lootdrop` (`id`, `name`) VALUES
  (304101790, 'May VoA Hunter Peacekeeper of Fal`Kaa');


-- ---------- loottable_entries: 24 row(s) ----------
INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304101878, 304101879, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304101878, 304101880, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304101929, 304101930, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304101929, 304101931, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102010, 304102015, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102010, 304102016, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102220, 304102227, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102220, 304102228, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102221, 304102229, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102221, 304102230, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102222, 304102231, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102222, 304102232, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102223, 304102233, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102223, 304102234, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102224, 304102235, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102224, 304102236, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102225, 304102237, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102225, 304102238, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102226, 304102239, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304102226, 304102240, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304101791, 304101787, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304101792, 304101788, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304101793, 304101789, 1, 1, 1, 100);

INSERT INTO `loottable_entries` (`loottable_id`, `lootdrop_id`, `multiplier`, `droplimit`, `mindrop`, `probability`) VALUES
  (304101794, 304101790, 1, 1, 1, 100);


-- ---------- lootdrop_entries: 186 row(s) ----------
INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304101879, 120154, 1, 1, 1),
  (304101879, 120328, 1, 1, 1),
  (304101879, 120334, 1, 1, 1),
  (304101879, 120153, 1, 1, 1),
  (304101879, 120104, 1, 1, 1),
  (304101879, 120100, 1, 1, 1),
  (304101879, 120336, 1, 1, 1),
  (304101879, 120152, 1, 1, 1),
  (304101879, 120120, 1, 1, 1),
  (304101879, 120124, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304101880, 53758, 1, 1, 1),
  (304101880, 53759, 1, 1, 1),
  (304101880, 53760, 1, 1, 1),
  (304101880, 53761, 1, 1, 1),
  (304101880, 53762, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304101930, 120102, 1, 1, 1),
  (304101930, 120105, 1, 1, 1),
  (304101930, 120106, 1, 1, 1),
  (304101930, 120122, 1, 1, 1),
  (304101930, 120150, 1, 1, 1),
  (304101930, 120161, 1, 1, 1),
  (304101930, 120170, 1, 1, 1),
  (304101930, 120349, 1, 1, 1),
  (304101930, 120354, 1, 1, 1),
  (304101930, 120356, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304101931, 53758, 1, 1, 1),
  (304101931, 53759, 1, 1, 1),
  (304101931, 53760, 1, 1, 1),
  (304101931, 53761, 1, 1, 1),
  (304101931, 53762, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102015, 120503, 1, 1, 1),
  (304102015, 120511, 1, 1, 1),
  (304102015, 120522, 1, 1, 1),
  (304102015, 120526, 1, 1, 1),
  (304102015, 120553, 1, 1, 1),
  (304102015, 120557, 1, 1, 1),
  (304102015, 120566, 1, 1, 1),
  (304102015, 120765, 1, 1, 1),
  (304102015, 120770, 1, 1, 1),
  (304102015, 120777, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102016, 53758, 1, 1, 1),
  (304102016, 53759, 1, 1, 1),
  (304102016, 53760, 1, 1, 1),
  (304102016, 53761, 1, 1, 1),
  (304102016, 53762, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102227, 120501, 1, 1, 1),
  (304102227, 120502, 1, 1, 1),
  (304102227, 120520, 1, 1, 1),
  (304102227, 120527, 1, 1, 1),
  (304102227, 120550, 1, 1, 1),
  (304102227, 120559, 1, 1, 1),
  (304102227, 120574, 1, 1, 1),
  (304102227, 120724, 1, 1, 1),
  (304102227, 120735, 1, 1, 1),
  (304102227, 120767, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102228, 53758, 1, 1, 1),
  (304102228, 53759, 1, 1, 1),
  (304102228, 53760, 1, 1, 1),
  (304102228, 53761, 1, 1, 1),
  (304102228, 53762, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102229, 120494, 1, 1, 1),
  (304102229, 120500, 1, 1, 1),
  (304102229, 120506, 1, 1, 1),
  (304102229, 120510, 1, 1, 1),
  (304102229, 120521, 1, 1, 1),
  (304102229, 120552, 1, 1, 1),
  (304102229, 120554, 1, 1, 1),
  (304102229, 120577, 1, 1, 1),
  (304102229, 120731, 1, 1, 1),
  (304102229, 120752, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102230, 53758, 1, 1, 1),
  (304102230, 53759, 1, 1, 1),
  (304102230, 53760, 1, 1, 1),
  (304102230, 53761, 1, 1, 1),
  (304102230, 53762, 1, 1, 1);

)LH555_26";
  s += R"LH555_27(INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102231, 120490, 1, 1, 1),
  (304102231, 120505, 1, 1, 1),
  (304102231, 120507, 1, 1, 1),
  (304102231, 120509, 1, 1, 1),
  (304102231, 120524, 1, 1, 1),
  (304102231, 120528, 1, 1, 1),
  (304102231, 120558, 1, 1, 1),
  (304102231, 120561, 1, 1, 1),
  (304102231, 120576, 1, 1, 1),
  (304102231, 120758, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102232, 53758, 1, 1, 1),
  (304102232, 53759, 1, 1, 1),
  (304102232, 53760, 1, 1, 1),
  (304102232, 53761, 1, 1, 1),
  (304102232, 53762, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102233, 120893, 1, 1, 1),
  (304102233, 120900, 1, 1, 1),
  (304102233, 120908, 1, 1, 1),
  (304102233, 120920, 1, 1, 1),
  (304102233, 120924, 1, 1, 1),
  (304102233, 120966, 1, 1, 1),
  (304102233, 120971, 1, 1, 1),
  (304102233, 120973, 1, 1, 1),
  (304102233, 121134, 1, 1, 1),
  (304102233, 121169, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102234, 53758, 1, 1, 1),
  (304102234, 53759, 1, 1, 1),
  (304102234, 53760, 1, 1, 1),
  (304102234, 53761, 1, 1, 1),
  (304102234, 53762, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102235, 120902, 1, 1, 1),
  (304102235, 120906, 1, 1, 1),
  (304102235, 120911, 1, 1, 1),
  (304102235, 120922, 1, 1, 1),
  (304102235, 120951, 1, 1, 1),
  (304102235, 120958, 1, 1, 1),
  (304102235, 120977, 1, 1, 1),
  (304102235, 121125, 1, 1, 1),
  (304102235, 121152, 1, 1, 1),
  (304102235, 121176, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102236, 53758, 1, 1, 1),
  (304102236, 53759, 1, 1, 1),
  (304102236, 53760, 1, 1, 1),
  (304102236, 53761, 1, 1, 1),
  (304102236, 53762, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102237, 120903, 1, 1, 1),
  (304102237, 120909, 1, 1, 1),
  (304102237, 120923, 1, 1, 1),
  (304102237, 120926, 1, 1, 1),
  (304102237, 120953, 1, 1, 1),
  (304102237, 120959, 1, 1, 1),
  (304102237, 120969, 1, 1, 1),
  (304102237, 121129, 1, 1, 1),
  (304102237, 121156, 1, 1, 1),
  (304102237, 121177, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102238, 53758, 1, 1, 1),
  (304102238, 53759, 1, 1, 1),
  (304102238, 53760, 1, 1, 1),
  (304102238, 53761, 1, 1, 1),
  (304102238, 53762, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102239, 120891, 1, 1, 1),
  (304102239, 120904, 1, 1, 1),
  (304102239, 120907, 1, 1, 1),
  (304102239, 120925, 1, 1, 1),
  (304102239, 120927, 1, 1, 1),
  (304102239, 120960, 1, 1, 1),
  (304102239, 120961, 1, 1, 1),
  (304102239, 120967, 1, 1, 1),
  (304102239, 121147, 1, 1, 1),
  (304102239, 121171, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304102240, 53758, 1, 1, 1),
  (304102240, 53759, 1, 1, 1),
  (304102240, 53760, 1, 1, 1),
  (304102240, 53761, 1, 1, 1),
  (304102240, 53762, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304101787, 128436, 1, 1, 1),
  (304101787, 128442, 1, 1, 1),
  (304101787, 128444, 1, 1, 1),
  (304101787, 128500, 1, 1, 1),
  (304101787, 128505, 1, 1, 1),
  (304101787, 128525, 1, 1, 1),
  (304101787, 128716, 1, 1, 1),
  (304101787, 128722, 1, 1, 1),
  (304101787, 128724, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304101788, 128405, 1, 1, 1),
  (304101788, 128423, 1, 1, 1),
  (304101788, 128445, 1, 1, 1),
  (304101788, 128478, 1, 1, 1),
  (304101788, 128494, 1, 1, 1),
  (304101788, 128509, 1, 1, 1),
  (304101788, 128685, 1, 1, 1),
  (304101788, 128725, 1, 1, 1),
  (304101788, 128703, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304101789, 128413, 1, 1, 1),
  (304101789, 128419, 1, 1, 1),
  (304101789, 128457, 1, 1, 1),
  (304101789, 128476, 1, 1, 1),
  (304101789, 128483, 1, 1, 1),
  (304101789, 128506, 1, 1, 1),
  (304101789, 128693, 1, 1, 1),
  (304101789, 128699, 1, 1, 1),
  (304101789, 128737, 1, 1, 1);

INSERT INTO `lootdrop_entries` (`lootdrop_id`, `item_id`, `item_charges`, `chance`, `multiplier`) VALUES
  (304101790, 128406, 1, 1, 1),
  (304101790, 128438, 1, 1, 1),
  (304101790, 128453, 1, 1, 1),
  (304101790, 128461, 1, 1, 1),
  (304101790, 128471, 1, 1, 1),
  (304101790, 128537, 1, 1, 1),
  (304101790, 128686, 1, 1, 1),
  (304101790, 128718, 1, 1, 1),
  (304101790, 128733, 1, 1, 1);


-- ---------- tasks: 45 rows (enabled forced 0) ----------
INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `dz_template_id`, `repeatable`, `replay_timer_group`, `replay_timer_seconds`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `enabled`) VALUES
  (920400, 2, 'Uncovering the Truth', 'Recover the missing journal pages and learn what cursed Rupkerr’s expedition.', 85, 1, 1, 0, 1, 920400, 21600, 315000, 10, 22, 680, 10, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `dz_template_id`, `repeatable`, `replay_timer_group`, `replay_timer_seconds`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `enabled`) VALUES
  (920401, 2, 'A Cursed Cure', 'Help Rupkerr break the curse on the slain expedition members and put their spirits to rest.', 85, 1, 1, 0, 1, 920401, 21600, 315000, 10, 22, 680, 10, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `enabled`) VALUES
  (920402, 2, 'The Beast of Rot', 'Gather the ingredients for Researcher Breoro’s potion against Beast of Rot.', 85, 1, 1, 1, 158000, 5, 22, 680, 10, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `enabled`) VALUES
  (920403, 2, 'The Beast of the Unknown', 'Gather the ingredients for Researcher Breoro’s potion against Beast of the Unknown.', 85, 1, 1, 1, 158000, 5, 22, 680, 10, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `enabled`) VALUES
  (920404, 2, 'The Beast of Rage', 'Gather the ingredients for Researcher Breoro’s potion against Beast of Rage.', 85, 1, 1, 1, 158000, 5, 22, 680, 10, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `enabled`) VALUES
  (920405, 2, 'The Beast of Horror', 'Gather the ingredients for Researcher Breoro’s potion against Beast of Horror.', 85, 1, 1, 1, 158000, 5, 22, 680, 10, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920406, 2, 'Giladan''s Assistant', 'Giladan is tracing a seedbed blight. A route across the grounds is the first thing he needs, and the wasps are making it hard to survey.', 85, 1, 1, 0, 210000, 13, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920408, 2, 'It Only gets Worse', 'The pressure in the grounds is rising from below. Giladan needs both a lower reading and a safe route back to the upper terraces.', 85, 1, 1, 0, 210000, 13, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920409, 2, 'Down in the Hole', 'Dtaemi can hear roads through the stone but cannot walk them. Follow the nearest scorpion track and establish whether it leads anywhere useful.', 85, 1, 1, 0, 262000, 17, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920410, 2, 'All Alone', 'Dtaemi thinks the passage beyond the old spider shelf is still passable. A short sweep should tell you whether it can serve as an evacuation route.', 85, 1, 1, 0, 262000, 17, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920411, 2, 'At Peace I Will Be', 'A second witness is waiting across the cavern. Carry word that a route exists and bring back an answer that Dtaemi can trust.', 85, 1, 1, 0, 262000, 17, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920412, 2, 'Interview with a Scholar', 'Kintorom asks you to compare an accessible shelf with the marked route above it. A single index entry appears in both places.', 86, 1, 1, 0, 158000, 10, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920413, 2, 'History of the World, Part 2', 'The duplicated entry conceals a gap in the catalogue. Check the upper route and recover enough of it to tell Kintorom what went wrong.', 86, 1, 1, 0, 158000, 10, 22, 680, 10, 0, 0);

)LH555_27";
  s += R"LH555_28(INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920414, 1, 'Book of Secrets', 'Bring a group to cover both heights of the archive. Kintorom wants the false catalogue cleared and the surviving records checked together.', 87, 3, 6, 0, 158000, 10, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920415, 2, 'Raiders of the Sacred Tomes', 'The four reports point to the same landing. Verify the two approaches and confirm which patrol still answers to the firecallers.', 85, 1, 1, 0, 210000, 13, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920416, 2, 'Morzad Chronicle - Argan''s Memoir', 'Abbit has two witness marks from the first account. Stand where each witness stood and check whether they could have seen the same corridor.', 90, 1, 1, 0, 158000, 15, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920417, 2, 'Morzad Chronicle - Abbit''s Betrayal', 'The second account describes a patrol disappearing in plain sight. Walk its route and check what remains at its turning point.', 90, 1, 1, 0, 210000, 20, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920418, 2, 'Morzad Chronicle - Never Trust a Morzad', 'Abbit thinks a third witness has been repeating a planted story. Put the story under pressure by following the trail to the warded side of the floor.', 90, 1, 1, 0, 210000, 20, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920419, 2, 'Morzad Chronicle - Dead or Alive or Other', 'The last two accounts disagree over what happened to an entire watch. Clear the devourers at the approach, then ask a witness who knows these halls.', 90, 1, 1, 0, 210000, 20, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920420, 2, 'Morzad Chronicle - The Morzad Confrontation', 'The surviving evidence places the final meeting beyond the apparitions. Check the site, put down its surviving guard, and bring Abbit a conclusion.', 90, 1, 1, 0, 210000, 20, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920421, 2, 'The Rivervale Ruins', 'Dreezil remembers a usable lane through the ruins. Mark its surviving bend and check whether the raiders still control the approach.', 90, 1, 1, 0, 315000, 30, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920422, 2, 'Wastelands of Everfrost', 'Dagda is making a patrol route that can survive a hard snow. Check the ridge and clear the creatures that have made the near marker unsafe.', 90, 1, 1, 0, 210000, 20, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920423, 2, 'Faydark''s Shadow', 'Sionachie has reliable marks at the edge of the trees and none beyond it. Check the outer boundary and clear the bewitchers at the narrowest approach.', 90, 1, 1, 0, 210000, 20, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920424, 2, 'The Sword of Shadows', 'The emissary has heard a metallic echo below the castle. Find where it is loudest and trace its relation to the shadowed patrol.', 90, 1, 1, 0, 158000, 30, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920425, 2, 'Beauty Lost', 'Yilian wants an honest account of the garden. Cross it, check its far bed and clear the creatures that have been carrying the seeds away.', 90, 1, 1, 0, 315000, 30, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920426, 1, 'Please Release Me', 'Hiljorin needs a group to make two separate approaches safe. If both remain open, the guards can no longer keep the upper room closed.', 90, 1, 6, 0, 315000, 30, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920427, 1, 'Such a Prankster', 'Mylzital needs another pair of eyes on the missing markers. Check the outer planting, clear the stalkers and confirm what was moved.', 90, 1, 6, 0, 262000, 25, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920428, 2, 'Prisoner of the Portal', 'A voice behind the threshold says the far guards can hear its movements. Reduce their watch and approach the portal to confirm whose voice it is.', 90, 1, 1, 0, 315000, 30, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920429, 2, 'Bite of the Beast', 'Marza is tracking ambushes by the road. Check the nearest turn for tracks and clear enough of the pack to see how it is moving.', 90, 1, 1, 0, 210000, 20, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920430, 2, 'Follower of Fear', 'Alezra wants to know which gathering places stay occupied after dark. Follow the road beyond the first marker and test the watchers at its end.', 90, 1, 1, 0, 158000, 15, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920431, 2, 'At the Altar of Fear', 'Alezra needs a second route before the first can be declared safe. Check the edge of the altar paths and silence the watch nearby.', 90, 1, 1, 0, 158000, 15, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920432, 2, 'Heretics Among Us', 'Weligon needs a reliable witness before he can trust the patrol reports. Check the lower steps and speak to the civilian who is still there.', 85, 1, 1, 0, 210000, 13, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920433, 2, 'The Fallen Citadel', 'The civilian report names a route through the port offices. Clear its lower choke point and confirm which stairs still connect the floors.', 85, 1, 1, 0, 158000, 10, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920434, 2, 'Erudin''s Apocalypse', 'General Arbin needs a casualty report from the edge of the fire. Verify the western route and clear the firecallers keeping it closed.', 85, 1, 1, 0, 158000, 10, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `title`, `description`, `min_level`, `min_players`, `max_players`, `repeatable`, `cash_reward`, `reward_points`, `reward_point_type`, `faction_reward`, `faction_amount`, `dz_template_id`, `enabled`) VALUES
  (920435, 2, 'The Destroyers'' Den', 'The remaining patrols can reach the relief route from two sides. Clear the near patrol and check the approach on the far side of the courtyard.', 85, 1, 1, 0, 158000, 10, 22, 680, 10, 0, 0);

INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `reward_points`, `reward_point_type`, `min_level`, `min_players`, `max_players`, `repeatable`, `faction_reward`, `faction_amount`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (920380, 1, 21600, 'Fall of the Tae Ew', 'A pair of relay runners is stranded at the forest edge. Find their signaling points and stop the patrol that is following them toward the road.', 315000, 20, 22, 85, 3, 6, 1, 680, 20, 920380, 21600, 920390, 6, 0);

)LH555_28";
  s += R"LH555_29(INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `reward_points`, `reward_point_type`, `min_level`, `min_players`, `max_players`, `repeatable`, `faction_reward`, `faction_amount`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (920381, 1, 21600, 'Welcome to My Nightmare', 'A candle watch has reported the same movement in several empty halls. Compare the watch marks and clear the creatures drawing the lights off their route.', 315000, 20, 22, 85, 3, 6, 1, 680, 20, 920381, 21600, 920391, 7, 0);

INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `reward_points`, `reward_point_type`, `min_level`, `min_players`, `max_players`, `repeatable`, `faction_reward`, `faction_amount`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (920382, 1, 21600, 'The Gardener', 'A seed rescue crew has set up a temporary nursery near the entrance. Clear room for the seed trays and leave them three routes they can use when the water returns.', 315000, 40, 22, 85, 3, 6, 1, 680, 20, 920382, 21600, 920392, 7, 0);

INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `reward_points`, `reward_point_type`, `min_level`, `min_players`, `max_players`, `repeatable`, `faction_reward`, `faction_amount`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (920383, 1, 21600, 'No Freedom in Death', 'The cavern survey crew has lost its bearings. Bring two separate stretches of tunnel back into sight of its signal tower.', 315000, 60, 22, 85, 3, 6, 1, 680, 20, 920383, 21600, 920393, 6, 0);

INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `reward_points`, `reward_point_type`, `min_level`, `min_players`, `max_players`, `repeatable`, `faction_reward`, `faction_amount`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (920384, 1, 21600, 'The Stuff of Dreams', 'A reading room has begun editing physical records. Locate the two copies of the register, then cut off the scribes that keep changing them.', 315000, 40, 22, 85, 3, 6, 1, 680, 20, 920384, 21600, 920394, 6, 0);

INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `reward_points`, `reward_point_type`, `min_level`, `min_players`, `max_players`, `repeatable`, `faction_reward`, `faction_amount`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (920385, 1, 21600, 'The Illuminating Truth', 'The relief pier needs a usable signal before a second boat can come in. Inspect the approaches, then remove the parties sending false signals.', 262000, 33, 22, 85, 3, 6, 1, 680, 20, 920385, 21600, 920395, 7, 0);

INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `reward_points`, `reward_point_type`, `min_level`, `min_players`, `max_players`, `repeatable`, `faction_reward`, `faction_amount`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (920386, 1, 21600, 'Redemption', 'An empty hall contains three incompatible versions of the last watch. Find each witness marker, then defeat the patrol that is trying to erase them.', 315000, 60, 22, 85, 3, 6, 1, 680, 20, 920386, 21600, 920396, 7, 0);

INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `reward_points`, `reward_point_type`, `min_level`, `min_players`, `max_players`, `repeatable`, `faction_reward`, `faction_amount`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (920387, 1, 21600, 'Catastrophic Power', 'A survey camp is collecting conflicting readings from the same island. Check its two stations and stop the creatures feeding those false readings.', 315000, 25, 22, 85, 3, 6, 1, 680, 20, 920387, 21600, 920397, 6, 0);

INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `reward_points`, `reward_point_type`, `min_level`, `min_players`, `max_players`, `repeatable`, `faction_reward`, `faction_amount`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (920388, 1, 21600, 'Miragul''s Vendetta', 'The lower grounds have begun reflecting people who are no longer there. Find two viewpoints with different reflections, then defeat the shadow dispatch carrying the false images.', 315000, 60, 22, 85, 3, 6, 1, 680, 20, 920388, 21600, 920398, 7, 0);

INSERT INTO `tasks` (`id`, `type`, `duration`, `title`, `description`, `cash_reward`, `reward_points`, `reward_point_type`, `min_level`, `min_players`, `max_players`, `repeatable`, `faction_reward`, `faction_amount`, `replay_timer_group`, `replay_timer_seconds`, `dz_template_id`, `lock_activity_id`, `enabled`) VALUES
  (920389, 1, 21600, 'An Offering to Thule', 'An occupied road has a smaller supply route hidden beside it. Mark both turns, cut off the patrols and hold the junction long enough to send the signal.', 315000, 25, 22, 85, 3, 6, 1, 680, 20, 920389, 21600, 920399, 7, 0);


-- ---------- task_activities: 216 rows ----------
INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `item_id_list`, `spell_list`, `zones`, `zone_version`) VALUES
  (920400, 0, -1, 0, 3, 'Find the Missing Journal Pages', 0, 4, 'Find the Missing Journal Pages', NULL, '49188', '0', '700', 0),
  (920400, 1, -1, 1, 6, 'Reassemble the Journal', 2, 1, 'Reassemble the Journal', NULL, NULL, '0', '700', 0),
  (920400, 2, -1, 2, 1, 'Deliver the restored expedition journal to Rupkerr', 0, 1, 'Deliver the restored expedition journal to Rupkerr', '700075', '49189', '0', '700', 0),
  (920400, 3, -1, 3, 3, 'Recover the ritualist''s grimoire', 0, 1, 'Recover the ritualist''s grimoire', NULL, '49190', '0', '700', 0),
  (920400, 4, -1, 4, 1, 'Return the grimoire to Rupkerr', 0, 1, 'Return the grimoire to Rupkerr', '700075', '49190', '0', '700', 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `item_id_list`, `spell_list`, `zones`, `zone_version`) VALUES
  (920401, 0, -1, 0, 3, 'Loot Flesh Feeder''s Fang', 0, 1, 'Loot Flesh Feeder''s Fang', NULL, '49191', '0', '700', 0),
  (920401, 1, -1, 0, 3, 'Loot Rot Dog Saliva', 0, 1, 'Loot Rot Dog Saliva', NULL, '49192', '0', '700', 0),
  (920401, 2, -1, 0, 3, 'Loot Orbweaver Venom Sac', 0, 1, 'Loot Orbweaver Venom Sac', NULL, '49193', '0', '700', 0),
  (920401, 3, -1, 0, 3, 'Loot Adder Egg', 0, 1, 'Loot Adder Egg', NULL, '49194', '0', '700', 0),
  (920401, 4, -1, 1, 1, 'Deliver Flesh Feeder''s Fang to Rupkerr', 0, 1, 'Deliver Flesh Feeder''s Fang to Rupkerr', '700075', '49191', '0', '700', 0),
  (920401, 5, -1, 1, 1, 'Deliver Rot Dog Saliva to Rupkerr', 0, 1, 'Deliver Rot Dog Saliva to Rupkerr', '700075', '49192', '0', '700', 0),
  (920401, 6, -1, 1, 1, 'Deliver Orbweaver Venom Sac to Rupkerr', 0, 1, 'Deliver Orbweaver Venom Sac to Rupkerr', '700075', '49193', '0', '700', 0),
  (920401, 7, -1, 1, 1, 'Deliver Adder Egg to Rupkerr', 0, 1, 'Deliver Adder Egg to Rupkerr', '700075', '49194', '0', '700', 0),
  (920401, 8, -1, 2, 9, 'Read the incantation in the mists of the waterfall', 2, 1, 'Read the incantation in the mists of the waterfall', NULL, NULL, '7652', '700', 0),
  (920401, 9, -1, 3, 2, 'Release the spirits of slain expedition members', 0, 10, 'Release the spirits of slain expedition members', '700135', NULL, '0', '700', 0),
  (920401, 10, -1, 4, 4, 'Inform Rupkerr that you have done as he asked', 0, 1, 'Inform Rupkerr that you have done as he asked', '700075', NULL, '0', '700', 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `item_id_list`, `zones`, `zone_version`) VALUES
  (920402, 0, -1, 0, 13, 'Collect Rotdog Rib', 0, 2, 'Collect Rotdog Rib', NULL, '56158', '701', 0),
  (920402, 1, -1, 0, 13, 'Collect Bone Fragment', 0, 2, 'Collect Bone Fragment', NULL, '56159', '701', 0),
  (920402, 2, -1, 0, 13, 'Collect Snake Heart', 0, 2, 'Collect Snake Heart', NULL, '56160', '701', 0),
  (920402, 3, -1, 0, 13, 'Collect Essence of Rot', 0, 1, 'Collect Essence of Rot', NULL, '56161', '701', 0),
  (920402, 4, -1, 1, 1, 'Deliver to Researcher Breoro: Rotdog Rib', 0, 2, 'Deliver to Researcher Breoro: Rotdog Rib', '701022', '56158', '701', 0),
  (920402, 5, -1, 1, 1, 'Deliver to Researcher Breoro: Bone Fragment', 0, 2, 'Deliver to Researcher Breoro: Bone Fragment', '701022', '56159', '701', 0),
  (920402, 6, -1, 1, 1, 'Deliver to Researcher Breoro: Snake Heart', 0, 2, 'Deliver to Researcher Breoro: Snake Heart', '701022', '56160', '701', 0),
  (920402, 7, -1, 1, 1, 'Deliver to Researcher Breoro: Essence of Rot', 0, 1, 'Deliver to Researcher Breoro: Essence of Rot', '701022', '56161', '701', 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `item_id_list`, `zones`, `zone_version`) VALUES
  (920403, 0, -1, 0, 13, 'Collect Cube Goo', 0, 2, 'Collect Cube Goo', NULL, '56162', '701', 0),
  (920403, 1, -1, 0, 13, 'Collect Necromantic Trinket', 0, 2, 'Collect Necromantic Trinket', NULL, '56163', '701', 0),
  (920403, 2, -1, 0, 13, 'Collect Poison-Coated Fang', 0, 2, 'Collect Poison-Coated Fang', NULL, '56164', '701', 0),
  (920403, 3, -1, 0, 13, 'Collect Essence of the Unknown', 0, 1, 'Collect Essence of the Unknown', NULL, '56165', '701', 0),
  (920403, 4, -1, 1, 1, 'Deliver to Researcher Breoro: Cube Goo', 0, 2, 'Deliver to Researcher Breoro: Cube Goo', '701022', '56162', '701', 0),
  (920403, 5, -1, 1, 1, 'Deliver to Researcher Breoro: Necromantic Trinket', 0, 2, 'Deliver to Researcher Breoro: Necromantic Trinket', '701022', '56163', '701', 0),
  (920403, 6, -1, 1, 1, 'Deliver to Researcher Breoro: Poison-Coated Fang', 0, 2, 'Deliver to Researcher Breoro: Poison-Coated Fang', '701022', '56164', '701', 0),
  (920403, 7, -1, 1, 1, 'Deliver to Researcher Breoro: Essence of the Unknown', 0, 1, 'Deliver to Researcher Breoro: Essence of the Unknown', '701022', '56165', '701', 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `item_id_list`, `zones`, `zone_version`) VALUES
  (920404, 0, -1, 0, 13, 'Collect Pulsating Ectoplasm', 0, 2, 'Collect Pulsating Ectoplasm', NULL, '56167', '701', 0),
)LH555_29";
  s += R"LH555_30(  (920404, 1, -1, 0, 13, 'Collect Pile of Rust', 0, 4, 'Collect Pile of Rust', NULL, '56168', '701', 0),
  (920404, 2, -1, 0, 13, 'Collect Essence of Rage', 0, 1, 'Collect Essence of Rage', NULL, '56169', '701', 0),
  (920404, 3, -1, 1, 1, 'Deliver to Researcher Breoro: Pulsating Ectoplasm', 0, 2, 'Deliver to Researcher Breoro: Pulsating Ectoplasm', '701022', '56167', '701', 0),
  (920404, 4, -1, 1, 1, 'Deliver to Researcher Breoro: Pile of Rust', 0, 4, 'Deliver to Researcher Breoro: Pile of Rust', '701022', '56168', '701', 0),
  (920404, 5, -1, 1, 1, 'Deliver to Researcher Breoro: Essence of Rage', 0, 1, 'Deliver to Researcher Breoro: Essence of Rage', '701022', '56169', '701', 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `item_id_list`, `zones`, `zone_version`) VALUES
  (920405, 0, -1, 0, 13, 'Collect Bone Dust', 0, 2, 'Collect Bone Dust', NULL, '56170', '701', 0),
  (920405, 1, -1, 0, 13, 'Collect Shrunken Head', 0, 2, 'Collect Shrunken Head', NULL, '56171', '701', 0),
  (920405, 2, -1, 0, 13, 'Collect Troublesome Snake Skin', 0, 2, 'Collect Troublesome Snake Skin', NULL, '56172', '701', 0),
  (920405, 3, -1, 0, 13, 'Collect Essence of Horror', 0, 1, 'Collect Essence of Horror', NULL, '56173', '701', 0),
  (920405, 4, -1, 1, 1, 'Deliver to Researcher Breoro: Bone Dust', 0, 2, 'Deliver to Researcher Breoro: Bone Dust', '701022', '56170', '701', 0),
  (920405, 5, -1, 1, 1, 'Deliver to Researcher Breoro: Shrunken Head', 0, 2, 'Deliver to Researcher Breoro: Shrunken Head', '701022', '56171', '701', 0),
  (920405, 6, -1, 1, 1, 'Deliver to Researcher Breoro: Troublesome Snake Skin', 0, 2, 'Deliver to Researcher Breoro: Troublesome Snake Skin', '701022', '56172', '701', 0),
  (920405, 7, -1, 1, 1, 'Deliver to Researcher Breoro: Essence of Horror', 0, 1, 'Deliver to Researcher Breoro: Essence of Horror', '701022', '56173', '701', 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920406, 0, -1, 0, 5, 'Survey the beds just north of Giladan', 0, 1, 'Survey the beds just north of Giladan', NULL, '703', 0, -1714.0, 64.0, -105.9412, -1698.0, 80.0, -100.8036),
  (920406, 1, -1, 1, 2, 'Clear wasps from the northern beds', 0, 2, 'Clear wasps from the northern beds', '703004', '703', 0, 0, 0, 0, 0, 0, 0),
  (920406, 2, -1, 2, 4, 'Report the shape of the blight to Giladan', 0, 1, 'Report the shape of the blight to Giladan', '703038', '703', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920408, 0, -1, 0, 5, 'Reach the lower thornfrog shelves', 0, 1, 'Reach the lower thornfrog shelves', NULL, '703', 0, -1884.375, -229.625, -233.5728, -1868.375, -213.625, -228.0516),
  (920408, 1, -1, 1, 2, 'Break the lower shelf ambush', 0, 2, 'Break the lower shelf ambush', '703042|703046', '703', 0, 0, 0, 0, 0, 0, 0),
  (920408, 2, -1, 2, 4, 'Warn Gardener Aeriht about the lower shelf', 0, 1, 'Warn Gardener Aeriht about the lower shelf', '703044', '703', 0, 0, 0, 0, 0, 0, 0),
  (920408, 3, -1, 3, 4, 'Give Giladan both reports', 0, 1, 'Give Giladan both reports', '703038', '703', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920409, 0, -1, 0, 5, 'Locate the scorpion track northeast of Dtaemi', 0, 1, 'Locate the scorpion track northeast of Dtaemi', NULL, '705', 0, -717.75, -496.0, 19.604, -701.75, -480.0, 24.864),
  (920409, 1, -1, 1, 2, 'Clear the nearest dangerous scorpions', 0, 2, 'Clear the nearest dangerous scorpions', '705032|705035', '705', 0, 0, 0, 0, 0, 0, 0),
  (920409, 2, -1, 2, 4, 'Describe the track to Dtaemi', 0, 1, 'Describe the track to Dtaemi', '705003', '705', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920410, 0, -1, 0, 2, 'Clear the large spiders along the shelf', 0, 3, 'Clear the large spiders along the shelf', '705017|705023', '705', 0, 0, 0, 0, 0, 0, 0),
  (920410, 1, -1, 1, 5, 'Check the upper edge of the spider shelf', 0, 1, 'Check the upper edge of the spider shelf', NULL, '705', 0, -970.25, -362.5, 18.9885, -954.25, -346.5, 24.6762),
  (920410, 2, -1, 2, 4, 'Tell Dtaemi whether the shelf is clear', 0, 1, 'Tell Dtaemi whether the shelf is clear', '705003', '705', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920411, 0, -1, 0, 5, 'Cross the viper bend', 0, 1, 'Cross the viper bend', NULL, '705', 0, -691.375, -239.5, 18.2955, -675.375, -223.5, 24.1551),
  (920411, 1, -1, 1, 2, 'Make the bend safe for a crossing', 0, 2, 'Make the bend safe for a crossing', '705028|705034', '705', 0, 0, 0, 0, 0, 0, 0),
  (920411, 2, -1, 2, 4, 'Speak with the Fallen Soul', 0, 1, 'Speak with the Fallen Soul', '705004', '705', 0, 0, 0, 0, 0, 0, 0),
  (920411, 3, -1, 3, 4, 'Bring the Fallen Soul''s answer to Dtaemi', 0, 1, 'Bring the Fallen Soul''s answer to Dtaemi', '705003', '705', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920412, 0, -1, 0, 5, 'Find the codex shelf on the lower route', 0, 1, 'Find the codex shelf on the lower route', NULL, '704', 0, 23.375, 108.625, -5.9481, 39.375, 124.625, -0.7021),
  (920412, 1, -1, 1, 4, 'Ask the preoccupied scholar about the duplicated entry', 0, 1, 'Ask the preoccupied scholar about the duplicated entry', '704014', '704', 0, 0, 0, 0, 0, 0, 0),
  (920412, 2, -1, 2, 4, 'Compare the two accounts with Kintorom', 0, 1, 'Compare the two accounts with Kintorom', '704000', '704', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920413, 0, -1, 0, 5, 'Reach the top of the catalogue route', 0, 1, 'Reach the top of the catalogue route', NULL, '704', 0, -17.125, 79.875, 31.4268, -1.125, 95.875, 36.4979),
  (920413, 1, -1, 1, 2, 'Subdue the neglected tomes and their sentries', 0, 3, 'Subdue the neglected tomes and their sentries', '704004|704010', '704', 0, 0, 0, 0, 0, 0, 0),
  (920413, 2, -1, 2, 4, 'Report the gap in the upper catalogue', 0, 1, 'Report the gap in the upper catalogue', '704000', '704', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920414, 0, -1, 0, 2, 'Clear the lower codices', 0, 2, 'Clear the lower codices', '704012', '704', 0, 0, 0, 0, 0, 0, 0),
  (920414, 1, -1, 1, 2, 'Clear the upper watchers', 0, 2, 'Clear the upper watchers', '704010', '704', 0, 0, 0, 0, 0, 0, 0),
  (920414, 2, -1, 2, 4, 'Consult the scholar on the surviving register', 0, 1, 'Consult the scholar on the surviving register', '704014', '704', 0, 0, 0, 0, 0, 0, 0),
  (920414, 3, -1, 3, 4, 'Have a group member report to Kintorom', 0, 1, 'Have a group member report to Kintorom', '704000', '704', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920415, 0, -1, 0, 5, 'Inspect the south approach to the landing', 0, 1, 'Inspect the south approach to the landing', NULL, '706', 0, 248.0, -294.0, 7.0, 264.0, -278.0, 12.3403),
  (920415, 1, -1, 1, 2, 'Break the firecaller patrol', 0, 2, 'Break the firecaller patrol', '706045|706035', '706', 0, 0, 0, 0, 0, 0, 0),
  (920415, 2, -1, 2, 4, 'Compare the reports with General Arbin', 0, 1, 'Compare the reports with General Arbin', '706047', '706', 0, 0, 0, 0, 0, 0, 0),
  (920415, 3, -1, 3, 4, 'Take the confirmed route to the Spirit of Erud', 0, 1, 'Take the confirmed route to the Spirit of Erud', '706048', '706', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920416, 0, -1, 0, 5, 'Survey the first witness''s floor', 0, 1, 'Survey the first witness''s floor', NULL, '702', 0, -165.0, 362.0, 60.6451, -149.0, 378.0, 66.7755),
  (920416, 1, -1, 1, 5, 'Check the second witness''s corridor', 0, 1, 'Check the second witness''s corridor', NULL, '702', 0, -126.0, 455.0, 60.6451, -110.0, 471.0, 65.715),
  (920416, 2, -1, 2, 4, 'Compare the witness positions with Abbit', 0, 1, 'Compare the witness positions with Abbit', '702012', '702', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920417, 0, -1, 0, 2, 'Clear the nightmarish guardian patrol', 0, 2, 'Clear the nightmarish guardian patrol', '702020', '702', 0, 0, 0, 0, 0, 0, 0),
  (920417, 1, -1, 1, 5, 'Examine the far end of the patrol''s route', 0, 1, 'Examine the far end of the patrol''s route', NULL, '702', 0, -212.875, 555.0, 60.6451, -196.875, 571.0, 65.715),
  (920417, 2, -1, 2, 4, 'Tell Abbit where the patrol vanished', 0, 1, 'Tell Abbit where the patrol vanished', '702012', '702', 0, 0, 0, 0, 0, 0, 0);

)LH555_30";
  s += R"LH555_31(INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920418, 0, -1, 0, 5, 'Inspect the bend by the ghostly visions', 0, 1, 'Inspect the bend by the ghostly visions', NULL, '702', 0, -315.25, 205.75, 60.6451, -299.25, 221.75, 65.715),
  (920418, 1, -1, 1, 2, 'Disperse the visions hiding the bend', 0, 2, 'Disperse the visions hiding the bend', '702042', '702', 0, 0, 0, 0, 0, 0, 0),
  (920418, 2, -1, 2, 4, 'Tell Abbit what was hidden on the route', 0, 1, 'Tell Abbit what was hidden on the route', '702012', '702', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920419, 0, -1, 0, 2, 'Clear the soul devourers at the approach', 0, 2, 'Clear the soul devourers at the approach', '702006', '702', 0, 0, 0, 0, 0, 0, 0),
  (920419, 1, -1, 1, 4, 'Ask Lilth what became of the watch', 0, 1, 'Ask Lilth what became of the watch', '702000', '702', 0, 0, 0, 0, 0, 0, 0),
  (920419, 2, -1, 2, 4, 'Give Lilth''s account to Abbit', 0, 1, 'Give Lilth''s account to Abbit', '702012', '702', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920420, 0, -1, 0, 5, 'Reach the sealed landing', 0, 1, 'Reach the sealed landing', NULL, '702', 0, -212.875, 555.0, 60.6451, -196.875, 571.0, 65.715),
  (920420, 1, -1, 1, 2, 'Clear the apparition and the elemental guard', 0, 3, 'Clear the apparition and the elemental guard', '702037|702007', '702', 0, 0, 0, 0, 0, 0, 0),
  (920420, 2, -1, 2, 4, 'Show the conclusion to Lilth', 0, 1, 'Show the conclusion to Lilth', '702000', '702', 0, 0, 0, 0, 0, 0, 0),
  (920420, 3, -1, 3, 4, 'Close the account with Abbit', 0, 1, 'Close the account with Abbit', '702012', '702', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920421, 0, -1, 0, 5, 'Inspect the surviving bend in the lane', 0, 1, 'Inspect the surviving bend in the lane', NULL, '709', 0, 917.875, 226.75, -33.4547, 933.875, 242.75, -27.9591),
  (920421, 1, -1, 1, 2, 'Dislodge the Runnyeye raiders', 0, 2, 'Dislodge the Runnyeye raiders', '709003', '709', 0, 0, 0, 0, 0, 0, 0),
  (920421, 2, -1, 2, 4, 'Give Dreezil a route through the ruins', 0, 1, 'Give Dreezil a route through the ruins', '709002', '709', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920422, 0, -1, 0, 5, 'Reach the snow-orc ridge marker', 0, 1, 'Reach the snow-orc ridge marker', NULL, '709', 0, -1380.625, 445.5, -187.3183, -1364.625, 461.5, -181.9668),
  (920422, 1, -1, 1, 2, 'Clear the ice goblin and snow-orc patrol', 0, 3, 'Clear the ice goblin and snow-orc patrol', '709034|709035', '709', 0, 0, 0, 0, 0, 0, 0),
  (920422, 2, -1, 2, 4, 'Report the safer route to Dagda', 0, 1, 'Report the safer route to Dagda', '709036', '709', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920423, 0, -1, 0, 5, 'Check the shadowed edge of the trees', 0, 1, 'Check the shadowed edge of the trees', NULL, '709', 0, -4256.0, -448.375, -362.4684, -4240.0, -432.375, -356.8052),
  (920423, 1, -1, 1, 2, 'Quiet the bewitchers and nature-callers along the path', 0, 3, 'Quiet the bewitchers and nature-callers along the path', '709056|709074', '709', 0, 0, 0, 0, 0, 0, 0),
  (920423, 2, -1, 2, 4, 'Fix the border on Sionachie''s map', 0, 1, 'Fix the border on Sionachie''s map', '709076', '709', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920424, 0, -1, 0, 5, 'Find the metallic echo below the castle', 0, 1, 'Find the metallic echo below the castle', NULL, '710', 0, 572.0, 565.0, 93.7463, 588.0, 581.0, 99.1171),
  (920424, 1, -1, 1, 2, 'Clear the stalking shadows from the approach', 0, 2, 'Clear the stalking shadows from the approach', '710043', '710', 0, 0, 0, 0, 0, 0, 0),
  (920424, 2, -1, 2, 4, 'Report what made the echo to the emissary', 0, 1, 'Report what made the echo to the emissary', '710047', '710', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920425, 0, -1, 0, 5, 'Inspect the far shadowed bed', 0, 1, 'Inspect the far shadowed bed', NULL, '710', 0, 503.0, 353.0, 35.7464, 519.0, 369.0, 41.2522),
  (920425, 1, -1, 1, 2, 'Drive the feasting ravens away from the beds', 0, 3, 'Drive the feasting ravens away from the beds', '710008|710022', '710', 0, 0, 0, 0, 0, 0, 0),
  (920425, 2, -1, 2, 4, 'Tell Yilian what is still growing', 0, 1, 'Tell Yilian what is still growing', '710017', '710', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920426, 0, -1, 0, 2, 'Break the shadowed golem watch', 0, 2, 'Break the shadowed golem watch', '710069', '710', 0, 0, 0, 0, 0, 0, 0),
  (920426, 1, -1, 1, 2, 'Clear the unseen patrol', 0, 2, 'Clear the unseen patrol', '710066|710074', '710', 0, 0, 0, 0, 0, 0, 0),
  (920426, 2, -1, 2, 4, 'Tell Hiljorin when both approaches are clear', 0, 1, 'Tell Hiljorin when both approaches are clear', '710068', '710', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920427, 0, -1, 0, 5, 'Inspect the marker on the outer planting', 0, 1, 'Inspect the marker on the outer planting', NULL, '710', 0, 503.0, 353.0, 35.7464, 519.0, 369.0, 41.2522),
  (920427, 1, -1, 1, 2, 'Clear the stalkers crossing the planting', 0, 2, 'Clear the stalkers crossing the planting', '710031', '710', 0, 0, 0, 0, 0, 0, 0),
  (920427, 2, -1, 2, 4, 'Compare the marker positions with Mylzital', 0, 1, 'Compare the marker positions with Mylzital', '710035', '710', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920428, 0, -1, 0, 2, 'Clear the mephits watching the portal', 0, 2, 'Clear the mephits watching the portal', '710052|710060', '710', 0, 0, 0, 0, 0, 0, 0),
  (920428, 1, -1, 1, 5, 'Examine the upper guardian passage', 0, 1, 'Examine the upper guardian passage', NULL, '710', 0, 628.875, 1047.0, 135.403, 644.875, 1063.0, 141.1261),
  (920428, 2, -1, 2, 4, 'Report to the voice at the threshold', 0, 1, 'Report to the voice at the threshold', '710071', '710', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920429, 0, -1, 0, 5, 'Inspect the roadside turning', 0, 1, 'Inspect the roadside turning', NULL, '711', 0, 1276.0, -664.75, 1.7635, 1292.0, -648.75, 7.9851),
  (920429, 1, -1, 1, 2, 'Break the roadside ambush pack', 0, 3, 'Break the roadside ambush pack', '711016|711017|711129', '711', 0, 0, 0, 0, 0, 0, 0),
  (920429, 2, -1, 2, 4, 'Tell Marza where the pack is moving', 0, 1, 'Tell Marza where the pack is moving', '711012', '711', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920430, 0, -1, 0, 5, 'Follow the road to the shiverback rises', 0, 1, 'Follow the road to the shiverback rises', NULL, '711', 0, 547.5, -1129.5, 32.1346, 563.5, -1113.5, 37.8741),
  (920430, 1, -1, 1, 2, 'Clear the nightmares shadowing the road', 0, 2, 'Clear the nightmares shadowing the road', '711010', '711', 0, 0, 0, 0, 0, 0, 0),
  (920430, 2, -1, 2, 4, 'Report the occupied ground to Alezra', 0, 1, 'Report the occupied ground to Alezra', '711009', '711', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920431, 0, -1, 0, 5, 'Reach the lower altar approach', 0, 1, 'Reach the lower altar approach', NULL, '711', 0, 248.875, -1329.0, -7.8322, 264.875, -1313.0, -1.6598),
  (920431, 1, -1, 1, 2, 'Break the altar watch', 0, 3, 'Break the altar watch', '711013|711018|711019', '711', 0, 0, 0, 0, 0, 0, 0),
  (920431, 2, -1, 2, 4, 'Tell Marza which landmark to watch', 0, 1, 'Tell Marza which landmark to watch', '711012', '711', 0, 0, 0, 0, 0, 0, 0),
  (920431, 3, -1, 3, 4, 'Give Alezra both approaches', 0, 1, 'Give Alezra both approaches', '711009', '711', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
)LH555_31";
  s += R"LH555_32(  (920432, 0, -1, 0, 5, 'Check the dock stair landing', 0, 1, 'Check the dock stair landing', NULL, '706', 0, 303.0, 4.0, -5.0, 319.0, 20.0, 0.9528),
  (920432, 1, -1, 1, 4, 'Ask a wounded civilian for an account', 0, 1, 'Ask a wounded civilian for an account', '706009', '706', 0, 0, 0, 0, 0, 0, 0),
  (920432, 2, -1, 2, 4, 'Give Weligon the civilian''s account', 0, 1, 'Give Weligon the civilian''s account', '706010', '706', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920433, 0, -1, 0, 2, 'Clear the dangerous creatures at the dock offices', 0, 3, 'Clear the dangerous creatures at the dock offices', '706001|706003', '706', 0, 0, 0, 0, 0, 0, 0),
  (920433, 1, -1, 1, 5, 'Check the side approach to the offices', 0, 1, 'Check the side approach to the offices', NULL, '706', 0, 320.0, -31.0, -5.0, 336.0, -15.0, 1.1747),
  (920433, 2, -1, 2, 4, 'Report which floors still connect', 0, 1, 'Report which floors still connect', '706010', '706', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920434, 0, -1, 0, 5, 'Inspect the west approach to the fire line', 0, 1, 'Inspect the west approach to the fire line', NULL, '706', 0, 269.0, -290.0, 7.0, 285.0, -274.0, 12.3403),
  (920434, 1, -1, 1, 2, 'Scatter the firecallers at the crossing', 0, 2, 'Scatter the firecallers at the crossing', '706045', '706', 0, 0, 0, 0, 0, 0, 0),
  (920434, 2, -1, 2, 4, 'Give General Arbin the casualty route', 0, 1, 'Give General Arbin the casualty route', '706047', '706', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920435, 0, -1, 0, 2, 'Break the Crimson Hand patrol at the courtyard', 0, 3, 'Break the Crimson Hand patrol at the courtyard', '706035|706045', '706', 0, 0, 0, 0, 0, 0, 0),
  (920435, 1, -1, 1, 5, 'Inspect the far courtyard approach', 0, 1, 'Inspect the far courtyard approach', NULL, '706', 0, 357.0, -372.0, 7.0, 373.0, -356.0, 12.3403),
  (920435, 2, -1, 2, 4, 'Tell the Spirit of Erud the yard is clear', 0, 1, 'Tell the Spirit of Erud the yard is clear', '706048', '706', 0, 0, 0, 0, 0, 0, 0),
  (920435, 3, -1, 3, 4, 'Report the secured approaches to General Arbin', 0, 1, 'Report the secured approaches to General Arbin', '706047', '706', 0, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920380, 0, -1, 0, 5, 'Locate the west relay post', 0, 1, 'Locate the west relay post', NULL, '700', 20, 904.95, 995.59, 32.5, 916.95, 1007.59, 48.5),
  (920380, 1, -1, 0, 5, 'Locate the east relay post', 0, 1, 'Locate the east relay post', NULL, '700', 20, 999.95, 1058.59, 34.9362, 1011.95, 1070.59, 50.9362),
  (920380, 2, -1, 0, 2, 'Clear the signal hunters', 0, 2, 'Clear the signal hunters', '304101816', '700', 20, 0, 0, 0, 0, 0, 0),
  (920380, 3, -1, 0, 2, 'Defeat the roadline sentries', 0, 2, 'Defeat the roadline sentries', '304101817', '700', 20, 0, 0, 0, 0, 0, 0),
  (920380, 4, -1, 0, 2, 'Stop the Ambush Caller', 0, 1, 'Stop the Ambush Caller', '304101818', '700', 20, 0, 0, 0, 0, 0, 0),
  (920380, 5, -1, 1, 4, 'Tell Trail Captain Aven that the road is open', 0, 1, 'Tell Trail Captain Aven that the road is open', '304101815', '700', 20, 0, 0, 0, 0, 0, 0),
  (920380, 6, -1, 2, 11, 'Open the field supply chest', 2, 1, 'Open the field supply chest', '304101837', '700', 20, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920381, 0, -1, 0, 5, 'Check the near candle mark', 0, 1, 'Check the near candle mark', NULL, '701', 20, 12.0, -311.0, -6.5393, 24.0, -299.0, 9.4607),
  (920381, 1, -1, 0, 5, 'Check the doorway mark', 0, 1, 'Check the doorway mark', NULL, '701', 20, -58.0, -272.0, -6.5435, -46.0, -260.0, 9.4565),
  (920381, 2, -1, 0, 5, 'Check the far candle mark', 0, 1, 'Check the far candle mark', NULL, '701', 20, 24.0, -247.0, -6.7552, 36.0, -235.0, 9.2448),
  (920381, 3, -1, 0, 2, 'Defeat the wick snatchers', 0, 2, 'Defeat the wick snatchers', '304101882', '701', 20, 0, 0, 0, 0, 0, 0),
  (920381, 4, -1, 0, 2, 'Defeat the false lamplighters', 0, 2, 'Defeat the false lamplighters', '304101883', '701', 20, 0, 0, 0, 0, 0, 0),
  (920381, 5, -1, 0, 2, 'Defeat the Keeper of the Last Wick', 0, 1, 'Defeat the Keeper of the Last Wick', '304101884', '701', 20, 0, 0, 0, 0, 0, 0),
  (920381, 6, -1, 1, 4, 'Confirm the watch route with Lamplighter Senn', 0, 1, 'Confirm the watch route with Lamplighter Senn', '304101881', '701', 20, 0, 0, 0, 0, 0, 0),
  (920381, 7, -1, 2, 11, 'Open the field supply chest', 2, 1, 'Open the field supply chest', '304101904', '701', 20, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920382, 0, -1, 0, 5, 'Check the south survey flag', 0, 1, 'Check the south survey flag', NULL, '703', 20, 112.16, -28.87, -39.4188, 124.16, -16.87, -23.4188),
  (920382, 1, -1, 0, 5, 'Check the upper survey flag', 0, 1, 'Check the upper survey flag', NULL, '703', 20, 113.8483, -5.8314, -39.4188, 125.8483, 6.1686, -23.4188),
  (920382, 2, -1, 0, 5, 'Walk the sluice bank', 0, 1, 'Walk the sluice bank', NULL, '703', 20, 142.16, 67.13, -39.4188, 154.16, 79.13, -23.4188),
  (920382, 3, -1, 0, 2, 'Clear three silt burrowers', 0, 3, 'Clear three silt burrowers', '304101933', '703', 20, 0, 0, 0, 0, 0, 0),
  (920382, 4, -1, 0, 2, 'Clear the two sluice stalkers', 0, 2, 'Clear the two sluice stalkers', '304101934', '703', 20, 0, 0, 0, 0, 0, 0),
  (920382, 5, -1, 0, 2, 'Defeat the Runoff Keeper', 0, 1, 'Defeat the Runoff Keeper', '304101935', '703', 20, 0, 0, 0, 0, 0, 0),
  (920382, 6, -1, 1, 4, 'Report the nursery routes to Seed Marshal Relwen', 0, 1, 'Report the nursery routes to Seed Marshal Relwen', '304101932', '703', 20, 0, 0, 0, 0, 0, 0),
  (920382, 7, -1, 2, 11, 'Open the field supply chest', 2, 1, 'Open the field supply chest', '304101949', '703', 20, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920383, 0, -1, 0, 5, 'Take a bearing from the first sounding', 0, 1, 'Take a bearing from the first sounding', NULL, '705', 20, -46.4548, -14.2269, 7.8806, -34.4548, -2.2269, 23.8806),
  (920383, 1, -1, 0, 2, 'Clear the chalk-eating vipers', 0, 2, 'Clear the chalk-eating vipers', '304102018', '705', 20, 0, 0, 0, 0, 0, 0),
  (920383, 2, -1, 0, 5, 'Take a bearing from the second sounding', 0, 1, 'Take a bearing from the second sounding', NULL, '705', 20, -62.3215, 3.7731, 4.8358, -50.3215, 15.7731, 20.8358),
  (920383, 3, -1, 0, 2, 'Recover the route from the lantern thieves', 0, 2, 'Recover the route from the lantern thieves', '304102019', '705', 20, 0, 0, 0, 0, 0, 0),
  (920383, 4, -1, 0, 2, 'Defeat the Echo Collector', 0, 1, 'Defeat the Echo Collector', '304102020', '705', 20, 0, 0, 0, 0, 0, 0),
  (920383, 5, -1, 1, 4, 'Return the two bearings to Survey Chief Orrin', 0, 1, 'Return the two bearings to Survey Chief Orrin', '304102017', '705', 20, 0, 0, 0, 0, 0, 0),
  (920383, 6, -1, 2, 11, 'Open the field supply chest', 2, 1, 'Open the field supply chest', '304102021', '705', 20, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920384, 0, -1, 0, 5, 'Check the markings at the lower register', 0, 1, 'Check the markings at the lower register', NULL, '704', 20, 2.0, 36.0, -12.4453, 14.0, 48.0, 3.5547),
  (920384, 1, -1, 0, 5, 'Check the copy desk', 0, 1, 'Check the copy desk', NULL, '704', 20, -19.0, 22.0, -12.447, -7.0, 34.0, 3.553),
  (920384, 2, -1, 0, 2, 'Put down the marginal scribes', 0, 3, 'Put down the marginal scribes', '304102023', '704', 20, 0, 0, 0, 0, 0, 0),
  (920384, 3, -1, 0, 2, 'Break the two ledger binders', 0, 2, 'Break the two ledger binders', '304102024', '704', 20, 0, 0, 0, 0, 0, 0),
  (920384, 4, -1, 0, 2, 'Defeat the Unwritten Editor', 0, 1, 'Defeat the Unwritten Editor', '304102025', '704', 20, 0, 0, 0, 0, 0, 0),
  (920384, 5, -1, 1, 4, 'Show Archivist Lenna the agreed record', 0, 1, 'Show Archivist Lenna the agreed record', '304102022', '704', 20, 0, 0, 0, 0, 0, 0),
  (920384, 6, -1, 2, 11, 'Open the field supply chest', 2, 1, 'Open the field supply chest', '304102026', '704', 20, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920385, 0, -1, 0, 5, 'Check the near pier approach', 0, 1, 'Check the near pier approach', NULL, '706', 20, 71.0, 9.0, -11.5, 83.0, 21.0, 4.5),
  (920385, 1, -1, 0, 5, 'Check the dockside approach', 0, 1, 'Check the dockside approach', NULL, '706', 20, 115.0, -32.0, 1.3644, 127.0, -20.0, 17.3644),
  (920385, 2, -1, 0, 2, 'Catch the false beacon runners', 0, 2, 'Catch the false beacon runners', '304102028', '706', 20, 0, 0, 0, 0, 0, 0),
  (920385, 3, -1, 0, 2, 'Clear both pier saboteurs', 0, 2, 'Clear both pier saboteurs', '304102029', '706', 20, 0, 0, 0, 0, 0, 0),
  (920385, 4, -1, 0, 5, 'Check the signal from the far survey post', 0, 1, 'Check the signal from the far survey post', NULL, '706', 20, 156.0, -3.0, -0.0829, 168.0, 9.0, 15.9171),
  (920385, 5, -1, 0, 2, 'Defeat the Counterfeit Captain', 0, 1, 'Defeat the Counterfeit Captain', '304102030', '706', 20, 0, 0, 0, 0, 0, 0),
)LH555_32";
  s += R"LH555_33(  (920385, 6, -1, 1, 4, 'Tell Signalkeeper Thane the boat can come in', 0, 1, 'Tell Signalkeeper Thane the boat can come in', '304102027', '706', 20, 0, 0, 0, 0, 0, 0),
  (920385, 7, -1, 2, 11, 'Open the field supply chest', 2, 1, 'Open the field supply chest', '304102031', '706', 20, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920386, 0, -1, 0, 5, 'Check the entrance docket', 0, 1, 'Check the entrance docket', NULL, '702', 20, -80.0, 368.0, 54.1451, -68.0, 380.0, 70.1451),
  (920386, 1, -1, 0, 5, 'Inspect the old watch marker', 0, 1, 'Inspect the old watch marker', NULL, '702', 20, -133.0, 406.0, 54.1451, -121.0, 418.0, 70.1451),
  (920386, 2, -1, 0, 5, 'Reach the unsealed witness point', 0, 1, 'Reach the unsealed witness point', NULL, '702', 20, -156.0, 425.0, 54.1451, -144.0, 437.0, 70.1451),
  (920386, 3, -1, 0, 2, 'Defeat the oath-eaters', 0, 2, 'Defeat the oath-eaters', '304102033', '702', 20, 0, 0, 0, 0, 0, 0),
  (920386, 4, -1, 0, 2, 'Disarm the false watch guard', 0, 3, 'Disarm the false watch guard', '304102034', '702', 20, 0, 0, 0, 0, 0, 0),
  (920386, 5, -1, 0, 2, 'Defeat the Keeper of the Second Bell', 0, 1, 'Defeat the Keeper of the Second Bell', '304102035', '702', 20, 0, 0, 0, 0, 0, 0),
  (920386, 6, -1, 1, 4, 'Close the watch record with Clerk Emara', 0, 1, 'Close the watch record with Clerk Emara', '304102032', '702', 20, 0, 0, 0, 0, 0, 0),
  (920386, 7, -1, 2, 11, 'Open the field supply chest', 2, 1, 'Open the field supply chest', '304102036', '702', 20, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920387, 0, -1, 0, 5, 'Measure the west sightline', 0, 1, 'Measure the west sightline', NULL, '709', 20, 1052.0, -108.0, -31.8542, 1064.0, -96.0, -15.8542),
  (920387, 1, -1, 0, 2, 'Scatter the needle gnawers', 0, 3, 'Scatter the needle gnawers', '304102038', '709', 20, 0, 0, 0, 0, 0, 0),
  (920387, 2, -1, 0, 5, 'Measure the south sightline', 0, 1, 'Measure the south sightline', NULL, '709', 20, 1082.0, -171.0, -20.3112, 1094.0, -159.0, -4.3112),
  (920387, 3, -1, 0, 2, 'Defeat the resonance guards', 0, 2, 'Defeat the resonance guards', '304102039', '709', 20, 0, 0, 0, 0, 0, 0),
  (920387, 4, -1, 0, 2, 'Defeat the Compass Breaker', 0, 1, 'Defeat the Compass Breaker', '304102040', '709', 20, 0, 0, 0, 0, 0, 0),
  (920387, 5, -1, 1, 4, 'Compare the two sightings with Surveyor Perin', 0, 1, 'Compare the two sightings with Surveyor Perin', '304102037', '709', 20, 0, 0, 0, 0, 0, 0),
  (920387, 6, -1, 2, 11, 'Open the field supply chest', 2, 1, 'Open the field supply chest', '304102041', '709', 20, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920388, 0, -1, 0, 5, 'Look from the quiet viewpoint', 0, 1, 'Look from the quiet viewpoint', NULL, '710', 20, -75.0, 10.0, -120.1838, -63.0, 22.0, -104.1838),
  (920388, 1, -1, 0, 5, 'Look from the high viewpoint', 0, 1, 'Look from the high viewpoint', NULL, '710', 20, -49.0, 59.0, -108.4257, -37.0, 71.0, -92.4257),
  (920388, 2, -1, 0, 5, 'Find the space the couriers avoid', 0, 1, 'Find the space the couriers avoid', NULL, '710', 20, -19.0, 19.0, -122.5248, -7.0, 31.0, -106.5248),
  (920388, 3, -1, 0, 2, 'Disperse the borrowed reflections', 0, 3, 'Disperse the borrowed reflections', '304102043', '710', 20, 0, 0, 0, 0, 0, 0),
  (920388, 4, -1, 0, 2, 'Intercept the two shade couriers', 0, 2, 'Intercept the two shade couriers', '304102044', '710', 20, 0, 0, 0, 0, 0, 0),
  (920388, 5, -1, 0, 2, 'Defeat the Image Broker', 0, 1, 'Defeat the Image Broker', '304102045', '710', 20, 0, 0, 0, 0, 0, 0),
  (920388, 6, -1, 1, 4, 'Confirm the reflections with Observer Neris', 0, 1, 'Confirm the reflections with Observer Neris', '304102042', '710', 20, 0, 0, 0, 0, 0, 0),
  (920388, 7, -1, 2, 11, 'Open the field supply chest', 2, 1, 'Open the field supply chest', '304102046', '710', 20, 0, 0, 0, 0, 0, 0);

INSERT INTO `task_activities` (`taskid`, `activityid`, `req_activity_id`, `step`, `activitytype`, `target_name`, `goalmethod`, `goalcount`, `description_override`, `npc_match_list`, `zones`, `zone_version`, `min_x`, `min_y`, `min_z`, `max_x`, `max_y`, `max_z`) VALUES
  (920389, 0, -1, 0, 5, 'Survey the road fork', 0, 1, 'Survey the road fork', NULL, '711', 20, 1242.0, -1100.0, -9.474, 1254.0, -1088.0, 6.526),
  (920389, 1, -1, 0, 5, 'Find the sheltered turn', 0, 1, 'Find the sheltered turn', NULL, '711', 20, 1176.0, -1054.0, -3.3524, 1188.0, -1042.0, 12.6476),
  (920389, 2, -1, 0, 5, 'Locate the junction marker', 0, 1, 'Locate the junction marker', NULL, '711', 20, 1122.0, -1019.0, 2.9716, 1134.0, -1007.0, 18.9716),
  (920389, 3, -1, 0, 2, 'Clear three roadside whispers', 0, 3, 'Clear three roadside whispers', '304102048', '711', 20, 0, 0, 0, 0, 0, 0),
  (920389, 4, -1, 0, 2, 'Defeat the three junction watchers', 0, 3, 'Defeat the three junction watchers', '304102049', '711', 20, 0, 0, 0, 0, 0, 0),
  (920389, 5, -1, 0, 2, 'Defeat the Hollow Standard', 0, 1, 'Defeat the Hollow Standard', '304102050', '711', 20, 0, 0, 0, 0, 0, 0),
  (920389, 6, -1, 1, 4, 'Report the held junction to Roadwarden Sella', 0, 1, 'Report the held junction to Roadwarden Sella', '304102047', '711', 20, 0, 0, 0, 0, 0, 0),
  (920389, 7, -1, 2, 11, 'Open the field supply chest', 2, 1, 'Open the field supply chest', '304102051', '711', 20, 0, 0, 0, 0, 0, 0);


-- ---------- achievement_criteria: 222 rows (enabled forced 0) ----------
INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101805, 1800000, 1, 1, 1870030, 4, 3, 0, 920380, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101806, 1800000, 1, 2, 1870130, 4, 3, 0, 920381, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101807, 1800000, 1, 3, 1870330, 4, 3, 0, 920382, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101808, 1800000, 1, 4, 1870531, 4, 3, 0, 920383, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101809, 1800000, 1, 5, 1870430, 4, 3, 0, 920384, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101810, 1800000, 1, 6, 1870630, 4, 3, 0, 920385, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101811, 1800010, 1, 1, 1870230, 4, 3, 0, 920386, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101812, 1800010, 1, 2, 1870930, 4, 3, 0, 920387, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101813, 1800010, 1, 3, 1871030, 4, 3, 0, 920388, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101814, 1800010, 1, 4, 1871130, 4, 3, 0, 920389, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101760, 1973060, 1, 1, 1973060, 15, 3, 0, 730960, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101761, 1973060, 1, 2, 1973061, 15, 3, 0, 730961, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101762, 1973060, 1, 3, 1973062, 15, 3, 0, 730962, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101763, 1973060, 1, 4, 1973063, 15, 3, 0, 730963, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101764, 1973060, 1, 5, 1973064, 15, 3, 0, 730964, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
)LH555_33";
  s += R"LH555_34(  (304101765, 1973060, 1, 6, 1973065, 15, 3, 0, 730965, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101766, 1973060, 1, 7, 1973066, 15, 3, 0, 730966, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101767, 1973060, 1, 8, 1973067, 15, 3, 0, 730967, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101768, 1973060, 1, 9, 1973068, 15, 3, 0, 730968, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101769, 1973060, 1, 10, 1973069, 15, 3, 0, 730969, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101770, 1973060, 1, 11, 1973070, 15, 3, 0, 730970, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101771, 1973060, 1, 12, 1973071, 15, 3, 0, 730971, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101772, 1973060, 1, 17, 1973076, 15, 3, 0, 730972, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101773, 1973060, 1, 18, 1973077, 15, 3, 0, 730973, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101776, 1973060, 1, 13, 1973072, 15, 3, 0, 730974, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101777, 1973060, 1, 14, 1973073, 15, 3, 0, 730975, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101778, 1973060, 1, 15, 1973074, 15, 3, 0, 730976, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101779, 1973060, 1, 16, 1973075, 15, 3, 0, 730977, 47841280, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101780, 1900200, 1, 1, 1900200, 11, 3, 0, 1973060, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101781, 1900200, 1, 2, 1900201, 11, 3, 0, 1973160, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101782, 1900200, 1, 4, 1900203, 11, 3, 0, 1973360, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101034, 11000084, 1, 1, 300268, 3, 0, 0, 316, 0, 0, 100, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101070, 1870060, 1, 1, 1870060, 15, 3, 0, 700960, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101071, 1870060, 1, 2, 1870061, 15, 3, 0, 700961, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101072, 1870060, 1, 3, 1870062, 15, 3, 0, 700962, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101073, 1870060, 1, 4, 1870063, 15, 3, 0, 700963, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101074, 1870060, 1, 5, 1870064, 15, 3, 0, 700964, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101075, 1870060, 1, 6, 1870065, 15, 3, 0, 700965, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101076, 1870060, 1, 7, 1870066, 15, 3, 0, 700966, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101077, 1870060, 1, 8, 1870067, 15, 3, 0, 700143, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101078, 1870060, 1, 9, 1870068, 15, 3, 0, 700967, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101079, 1870060, 1, 10, 1870069, 15, 3, 0, 700968, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101080, 1870060, 1, 11, 1870070, 15, 3, 0, 700969, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101081, 1870060, 1, 12, 1870071, 15, 3, 0, 700970, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101082, 1870060, 1, 13, 1870072, 15, 3, 0, 700971, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101083, 1870060, 1, 14, 1870073, 15, 3, 0, 700972, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101084, 1870060, 1, 15, 1870074, 15, 3, 0, 700973, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101085, 1870060, 1, 16, 1870075, 15, 3, 0, 700974, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101086, 1870060, 1, 17, 1870076, 15, 3, 0, 700975, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101087, 1870060, 1, 18, 1870077, 15, 3, 0, 700976, 45875200, 0, 1, 0);

)LH555_34";
  s += R"LH555_35(INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101088, 1870060, 1, 19, 1870078, 15, 3, 0, 700977, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101089, 1870060, 1, 20, 1870079, 15, 3, 0, 700087, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101090, 1870060, 1, 21, 1870080, 15, 3, 0, 700978, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101091, 1870060, 1, 22, 1870081, 15, 3, 0, 700979, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101092, 1870060, 1, 23, 1870082, 15, 3, 0, 700980, 45875200, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101093, 1870160, 1, 1, 1870160, 15, 3, 0, 701960, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101094, 1870160, 1, 3, 1870162, 15, 3, 0, 701961, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101095, 1870160, 1, 4, 1870163, 15, 3, 0, 701962, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101096, 1870160, 1, 5, 1870164, 15, 3, 0, 701963, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101097, 1870160, 1, 6, 1870165, 15, 3, 0, 701964, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101098, 1870160, 1, 8, 1870167, 15, 3, 0, 701965, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101099, 1870160, 1, 9, 1870168, 15, 3, 0, 701966, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101100, 1870160, 1, 10, 1870169, 15, 3, 0, 701967, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101101, 1870160, 1, 11, 1870170, 15, 3, 0, 701968, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101102, 1870160, 1, 12, 1870171, 15, 3, 0, 701969, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101103, 1870160, 1, 13, 1870172, 15, 3, 0, 701970, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101104, 1870160, 1, 14, 1870173, 15, 3, 0, 701971, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101105, 1870160, 1, 15, 1870174, 15, 3, 0, 701972, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101106, 1870160, 1, 16, 1870175, 15, 3, 0, 701973, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101107, 1870160, 1, 17, 1870176, 15, 3, 0, 701974, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101108, 1870160, 1, 18, 1870177, 15, 3, 0, 701975, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101109, 1870160, 1, 19, 1870178, 15, 3, 0, 701976, 45940736, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101110, 1800175, 1, 1, 1800175, 11, 3, 0, 1870060, 0, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101180, 2075381, 1, 1, 2075381, 15, 3, 0, 753960, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101181, 2075381, 1, 2, 2075382, 15, 3, 0, 753961, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101182, 2075381, 1, 3, 2075383, 15, 3, 0, 753962, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101183, 2075381, 1, 4, 2075384, 15, 3, 0, 753963, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101184, 2075381, 1, 5, 2075385, 15, 3, 0, 753964, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101185, 2075381, 1, 6, 2075386, 15, 3, 0, 753965, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101186, 2075381, 1, 7, 2075387, 15, 3, 0, 753966, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101187, 2075381, 1, 8, 2075388, 15, 3, 0, 753967, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101188, 2075381, 1, 9, 2075389, 15, 3, 0, 753968, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101189, 2075381, 1, 10, 2075390, 15, 3, 0, 753969, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101190, 2075381, 1, 11, 2075391, 15, 3, 0, 753970, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
)LH555_35";
  s += R"LH555_36(  (304101191, 2075381, 1, 12, 2075392, 15, 3, 0, 753971, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101192, 2075381, 1, 13, 2075393, 15, 3, 0, 753972, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101193, 2075381, 1, 14, 2075394, 15, 3, 0, 753973, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101194, 2075381, 1, 15, 2075395, 15, 3, 0, 753975, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101195, 2075381, 1, 16, 2075396, 15, 3, 0, 753976, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101196, 2075381, 1, 17, 2075397, 15, 3, 0, 753977, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101197, 2075381, 1, 18, 2075398, 15, 3, 0, 753978, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101198, 2075381, 1, 19, 2075399, 15, 3, 0, 753979, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101199, 2075381, 1, 22, 2075402, 15, 3, 0, 753982, 49348608, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101200, 2076080, 1, 2, 2076081, 15, 3, 0, 760961, 49807360, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101201, 2076080, 1, 3, 2076082, 15, 3, 0, 760963, 49807360, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101202, 2076080, 1, 4, 2076083, 15, 3, 0, 760964, 49807360, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101203, 2076080, 1, 5, 2076084, 15, 3, 0, 760965, 49807360, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101204, 2076080, 1, 6, 2076085, 15, 3, 0, 760966, 49807360, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101205, 2076080, 1, 7, 2076086, 15, 3, 0, 760967, 49807360, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101206, 2076080, 1, 8, 2076087, 15, 3, 0, 760968, 49807360, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101207, 2076080, 1, 9, 2076088, 15, 3, 0, 760969, 49807360, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101208, 2076080, 1, 10, 2076089, 15, 3, 0, 760970, 49807360, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101209, 2076080, 1, 11, 2076090, 15, 3, 0, 760971, 49807360, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101227, 2076455, 1, 8, 2100096, 15, 3, 0, 764961, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101228, 2076455, 1, 10, 2100098, 15, 3, 0, 764962, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101229, 2076455, 1, 14, 2100102, 15, 3, 0, 764963, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101230, 2076455, 1, 15, 2100103, 15, 3, 0, 764964, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101319, 2076375, 1, 1, 2100040, 15, 3, 0, 763965, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101320, 2076375, 1, 2, 2100041, 15, 3, 0, 763967, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101321, 2076375, 1, 3, 2100042, 15, 3, 0, 763969, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101322, 2076375, 1, 4, 2100043, 15, 3, 0, 763971, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101323, 2076375, 1, 5, 2100044, 15, 3, 0, 763973, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101324, 2076375, 1, 6, 2100045, 15, 3, 0, 763975, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101325, 2076375, 1, 7, 2100046, 15, 3, 0, 763977, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101326, 2076375, 1, 8, 2100047, 15, 3, 0, 763979, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101327, 2076375, 1, 9, 2100048, 15, 3, 0, 763981, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101328, 2076375, 1, 10, 2100049, 15, 3, 0, 763983, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101329, 2076375, 1, 11, 2100039, 15, 3, 0, 763985, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101330, 2076455, 1, 1, 2100089, 15, 3, 0, 764966, 50069504, 0, 1, 0);

)LH555_36";
  s += R"LH555_37(INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101331, 2076455, 1, 2, 2100090, 15, 3, 0, 764968, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101332, 2076455, 1, 3, 2100091, 15, 3, 0, 764970, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101333, 2076455, 1, 4, 2100092, 15, 3, 0, 764972, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101334, 2076455, 1, 5, 2100093, 15, 3, 0, 764974, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101335, 2076455, 1, 6, 2100094, 15, 3, 0, 764976, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101336, 2076455, 1, 7, 2100095, 15, 3, 0, 764978, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101337, 2076455, 1, 9, 2100097, 15, 3, 0, 764980, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101338, 2076455, 1, 11, 2100099, 15, 3, 0, 764982, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101339, 2076455, 1, 12, 2100100, 15, 3, 0, 764984, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101340, 2076455, 1, 13, 2100101, 15, 3, 0, 764986, 50069504, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101341, 2076375, 1, 12, 2100050, 15, 3, 0, 763963, 50003968, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101397, 1973160, 1, 1, 1973160, 15, 3, 0, 731960, 47906816, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101398, 1973160, 1, 2, 1973161, 15, 3, 0, 731961, 47906816, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101399, 1973160, 1, 3, 1973162, 15, 3, 0, 731962, 47906816, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101400, 1973160, 1, 4, 1973163, 15, 3, 0, 731963, 47906816, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101401, 1973160, 1, 5, 1973164, 15, 3, 0, 731964, 47906816, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101402, 1973160, 1, 6, 1973165, 15, 3, 0, 731965, 47906816, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101403, 1973160, 1, 7, 1973166, 15, 3, 0, 731966, 47906816, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101404, 1973160, 1, 8, 1973167, 15, 3, 0, 731967, 47906816, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101405, 1973160, 1, 9, 1973168, 15, 3, 0, 731968, 47906816, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101406, 1973160, 1, 10, 1973169, 15, 3, 0, 731969, 47906816, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101503, 1972860, 1, 2, 1972861, 15, 3, 0, 728960, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101504, 1972860, 1, 4, 1972863, 15, 3, 0, 728961, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101505, 1972860, 1, 5, 1972864, 15, 3, 0, 728962, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101506, 1972860, 1, 6, 1972865, 15, 3, 0, 728963, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101507, 1972860, 1, 7, 1972866, 15, 3, 0, 728964, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101508, 1972860, 1, 8, 1972867, 15, 3, 0, 728965, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101509, 1972860, 1, 9, 1972868, 15, 3, 0, 728966, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101510, 1972860, 1, 10, 1972869, 15, 3, 0, 728967, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101511, 1972860, 1, 11, 1972870, 15, 3, 0, 728968, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101512, 1972860, 1, 12, 1972871, 15, 3, 0, 728969, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101513, 1972860, 1, 13, 1972872, 15, 3, 0, 728970, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101514, 1972860, 1, 14, 1972873, 15, 3, 0, 728971, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101515, 1972860, 1, 15, 1972874, 15, 3, 0, 728972, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
)LH555_37";
  s += R"LH555_38(  (304101516, 1972860, 1, 17, 1972876, 15, 3, 0, 728973, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101517, 1972860, 1, 18, 1972877, 15, 3, 0, 728974, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101518, 1972860, 1, 19, 1972878, 15, 3, 0, 728975, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101519, 1972860, 1, 20, 1972879, 15, 3, 0, 728976, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101520, 1972860, 1, 21, 1972880, 15, 3, 0, 728977, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101521, 1972860, 1, 22, 1972881, 15, 3, 0, 728978, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101522, 1972860, 1, 23, 1972882, 15, 3, 0, 728979, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101523, 1972860, 1, 24, 1972883, 15, 3, 0, 728980, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101524, 1972860, 1, 25, 1972884, 15, 3, 0, 728981, 47710208, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101626, 1972560, 1, 1, 1972560, 15, 3, 0, 725960, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101627, 1972560, 1, 3, 1972562, 15, 3, 0, 725961, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101628, 1972560, 1, 4, 1972563, 15, 3, 0, 725962, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101629, 1972560, 1, 5, 1972564, 15, 3, 0, 725963, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101630, 1972560, 1, 6, 1972565, 15, 3, 0, 725964, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101631, 1972560, 1, 7, 1972566, 15, 3, 0, 725965, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101632, 1972560, 1, 8, 1972567, 15, 3, 0, 725966, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101633, 1972560, 1, 9, 1972568, 15, 3, 0, 725967, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101634, 1972560, 1, 10, 1972569, 15, 3, 0, 725968, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101635, 1972560, 1, 11, 1972570, 15, 3, 0, 725969, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101636, 1972560, 1, 12, 1972571, 15, 3, 0, 725970, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101637, 1972560, 1, 13, 1972572, 15, 3, 0, 725971, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101638, 1972560, 1, 14, 1972573, 15, 3, 0, 725972, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101639, 1972560, 1, 15, 1972574, 15, 3, 0, 725973, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101640, 1972560, 1, 16, 1972575, 15, 3, 0, 725974, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101641, 1972560, 1, 17, 1972576, 15, 3, 0, 725975, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101642, 1972560, 1, 18, 1972577, 15, 3, 0, 725999, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101643, 1972560, 1, 19, 1972578, 15, 3, 0, 725976, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101644, 1972560, 1, 20, 1972579, 15, 3, 0, 725977, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101645, 1972560, 1, 21, 1972580, 15, 3, 0, 725978, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101646, 1972560, 1, 22, 1972581, 15, 3, 0, 725979, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101647, 1972560, 1, 23, 1972582, 15, 3, 0, 725980, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101648, 1972560, 1, 24, 1972583, 15, 3, 0, 725981, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101649, 1972560, 1, 25, 1972584, 15, 3, 0, 725982, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101650, 1972560, 1, 26, 1972585, 15, 3, 0, 725983, 47513600, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101651, 1900190, 1, 1, 1900190, 11, 3, 0, 1972560, 0, 0, 1, 0);

)LH555_38";
  s += R"LH555_39(INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101705, 1973360, 1, 1, 1973360, 15, 3, 0, 733960, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101706, 1973360, 1, 2, 1973361, 15, 3, 0, 733961, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101707, 1973360, 1, 3, 1973362, 15, 3, 0, 733962, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101708, 1973360, 1, 5, 1973364, 15, 3, 0, 733963, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101709, 1973360, 1, 6, 1973365, 15, 3, 0, 733964, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101710, 1973360, 1, 7, 1973366, 15, 3, 0, 733965, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101711, 1973360, 1, 8, 1973367, 15, 3, 0, 733966, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101712, 1973360, 1, 9, 1973368, 15, 3, 0, 733967, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101713, 1973360, 1, 10, 1973369, 15, 3, 0, 733968, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101714, 1973360, 1, 11, 1973370, 15, 3, 0, 733969, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101715, 1973360, 1, 12, 1973371, 15, 3, 0, 733970, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101716, 1973360, 1, 13, 1973372, 15, 3, 0, 733971, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101717, 1973360, 1, 14, 1973373, 15, 3, 0, 733972, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101718, 1973360, 1, 15, 1973374, 15, 3, 0, 733973, 48037888, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101719, 1973360, 1, 22, 1973381, 15, 3, 0, 734960, 48103424, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101720, 1973360, 1, 23, 1973382, 15, 3, 0, 734961, 48103424, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101721, 1973360, 1, 24, 1973383, 15, 3, 0, 734962, 48103424, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101722, 1973360, 1, 25, 1973384, 15, 3, 0, 734963, 48103424, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101723, 1973360, 1, 26, 1973385, 15, 3, 0, 734964, 48103424, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101724, 1973360, 1, 27, 1973386, 15, 3, 0, 734965, 48103424, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101725, 1973360, 1, 28, 1973387, 15, 3, 0, 734966, 48103424, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101726, 1973360, 1, 16, 1973375, 15, 3, 0, 735009, 48168960, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101727, 1973360, 1, 17, 1973376, 15, 3, 0, 735960, 48168960, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101728, 1973360, 1, 18, 1973377, 15, 3, 0, 735961, 48168960, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101729, 1973360, 1, 19, 1973378, 15, 3, 0, 735962, 48168960, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101730, 1973360, 1, 20, 1973379, 15, 3, 0, 735963, 48168960, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304101731, 1973360, 1, 21, 1973380, 15, 3, 0, 735964, 48168960, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304102350, 1870260, 1, 1, 1870260, 15, 3, 0, 304102241, 46006272, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304102351, 1870260, 1, 2, 1870261, 15, 3, 0, 304102242, 46006272, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304102352, 1870260, 1, 3, 1870262, 15, 3, 0, 304102243, 46006272, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304102353, 1870260, 1, 4, 1870263, 15, 3, 0, 304102244, 46006272, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304102354, 1870260, 1, 5, 1870264, 15, 3, 0, 304102245, 46006272, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304102355, 1870260, 1, 6, 1870265, 15, 3, 0, 304102246, 46006272, 0, 1, 0);

INSERT INTO `achievement_criteria` (`id`, `achievement_id`, `component_type`, `component_sequence`, `component_id`, `event_type`, `progress_mode`, `behavior`, `target_id`, `target_id2`, `target_value`, `required_count`, `enabled`) VALUES
  (304102356, 1870260, 1, 7, 1870266, 15, 3, 0, 304102247, 46006272, 0, 1, 0);


-- ---------- titles / rewards / reward_source_entries ----------
INSERT INTO `titles` (`id`, `prefix`, `suffix`, `title_set`) VALUES
  (304101786, '', 'the Veilslayer', 304101786);

)LH555_39";
  s += R"LH555_40(INSERT INTO `titles` (`id`, `prefix`, `suffix`, `title_set`) VALUES
  (304101030, 'Gnome Slayer', 'the Gnome Slayer', 304101030),
  (304101031, 'Gnoll Slayer', 'the Gnoll Slayer', 304101031);

INSERT INTO `titles` (`id`, `prefix`, `suffix`, `title_set`) VALUES
  (304101774, 'Ambassador', 'the Ambassador', 304101774);

INSERT INTO `rewards` (`reward_id`, `reward_type`, `reward_data_id`, `amount`, `description`, `enabled`) VALUES
  (304101783, 0, 64184, 1, 'Expert Veil Hunter''s Satchel', 0),
  (304101784, 0, 64185, 1, 'Satchel of the Veilslayer', 0),
  (304101785, 5, 304101786, 1, 'the Veilslayer', 0);

INSERT INTO `rewards` (`reward_id`, `reward_type`, `reward_data_id`, `amount`, `description`, `enabled`) VALUES
  (304101032, 5, 304101030, 1, 'Gnome Slayer title and suffix', 0),
  (304101033, 5, 304101031, 1, 'Gnoll Slayer title and suffix', 0);

INSERT INTO `rewards` (`reward_id`, `reward_type`, `reward_data_id`, `amount`, `description`, `enabled`) VALUES
  (304101775, 5, 304101774, 1, 'Ambassador title and suffix', 0);

INSERT INTO `reward_source_entries` (`source_type`, `source_id`, `sequence`, `reward_id`) VALUES
  (1, 1900200, 0, 304101783),
  (1, 1900205, 0, 304101784),
  (1, 1900205, 1, 304101785);

INSERT INTO `reward_source_entries` (`source_type`, `source_id`, `sequence`, `reward_id`) VALUES
  (1, 11000031, 0, 304101032),
  (1, 11000046, 0, 304101033);

INSERT INTO `reward_source_entries` (`source_type`, `source_id`, `sequence`, `reward_id`) VALUES
  (1, 11000028, 0, 304101775);


-- ---------- nms_latent_content: 1 audit registry row (v553 table) ----------
INSERT INTO `nms_latent_content` (`area`, `source_tag`, `manifest_version`, `state`, `imported_at`, `notes`) VALUES
  ('hot_hunter_slayer', 'nightstalker6669/EQEmu-Database peq-rof2-2026-11-27-hot-hunter-slayer (HoT/hunter subset)', 555, 'latent', '2026-12-12', 'Phase 4c latent House of Thule quests/group missions + Hunter objectives + Slayer rewards + Pillars Peacekeepers: instance zone version 20 only; tasks/criteria/rewards enabled=0; hunter actors/spawns, travel and runtime withheld for the flip.');

-- ============================================================================
-- Post-insert verification: fail closed unless every owned row landed with the
-- dormancy invariants intact (version 20 only, zero version-0 spawn, zero enabled
-- task/criteria/reward, no achievement enabled, no spawn link for the Peacekeepers,
-- registry stamped). 45 independent predicates.
-- ============================================================================
DROP TEMPORARY TABLE IF EXISTS `_phase4c_latent_v555_verify`;
CREATE TEMPORARY TABLE `_phase4c_latent_v555_verify`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_phase4c_latent_v555_verify` VALUES ((
(
  (SELECT COUNT(*) FROM zone WHERE id IN (304101795,304101796,304101797,304101798,304101799,304101800,304101801,304101802,304101803,304101804)) = 10
  AND (SELECT COUNT(*) FROM zone WHERE id IN (304101795,304101796,304101797,304101798,304101799,304101800,304101801,304101802,304101803,304101804) AND version=20) = 10
  AND (SELECT COUNT(*) FROM zone WHERE id IN (304101795,304101796,304101797,304101798,304101799,304101800,304101801,304101802,304101803,304101804) AND version<>20) = 0
  AND (SELECT COUNT(*) FROM zone WHERE id IN (304101795,304101796,304101797,304101798,304101799,304101800,304101801,304101802,304101803,304101804) AND min_status=0) = 10
  AND (SELECT COUNT(*) FROM zone WHERE id IN (304101795,304101796,304101797,304101798,304101799,304101800,304101801,304101802,304101803,304101804) AND COALESCE(flag_needed,'')='') = 10
  AND (SELECT COUNT(*) FROM zone WHERE id IN (304101795,304101796,304101797,304101798,304101799,304101800,304101801,304101802,304101803,304101804) AND short_name IN ('feerrott2','thulehouse1','housegarden','well','thulelibrary','fallen','thulehouse2','alkabormare','miragulmare','thuledream')) = 10
  AND (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id IN (920390,920391,920392,920393,920394,920395,920396,920397,920398,920399)) = 10
  AND (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id IN (920390,920391,920392,920393,920394,920395,920396,920397,920398,920399) AND zone_version=20) = 10
  AND (SELECT COUNT(*) FROM dynamic_zone_templates d JOIN zone z ON z.zoneidnumber=d.zone_id AND z.version=d.zone_version WHERE d.id IN (920390,920391,920392,920393,920394,920395,920396,920397,920398,920399) AND z.id IN (304101795,304101796,304101797,304101798,304101799,304101800,304101801,304101802,304101803,304101804)) = 10
  AND (SELECT COUNT(*) FROM npc_types WHERE id IN (304101815,304101816,304101817,304101818,304101837,304101881,304101882,304101883,304101884,304101904,304101932,304101933,304101934,304101935,304101949,304102017,304102018,304102019,304102020,304102021,304102022,304102023,304102024,304102025,304102026,304102027,304102028,304102029,304102030,304102031,304102032,304102033,304102034,304102035,304102036,304102037,304102038,304102039,304102040,304102041,304102042,304102043,304102044,304102045,304102046,304102047,304102048,304102049,304102050,304102051,730974,730975,730976,730977,304101837,304101904,304101949,304102021,304102026,304102031,304102036,304102041,304102046,304102051)) = 54
  AND (SELECT COUNT(*) FROM npc_types WHERE id IN (304101815,304101816,304101817,304101818,304101837,304101881,304101882,304101883,304101884,304101904,304101932,304101933,304101934,304101935,304101949,304102017,304102018,304102019,304102020,304102021,304102022,304102023,304102024,304102025,304102026,304102027,304102028,304102029,304102030,304102031,304102032,304102033,304102034,304102035,304102036,304102037,304102038,304102039,304102040,304102041,304102042,304102043,304102044,304102045,304102046,304102047,304102048,304102049,304102050,304102051) AND npc_faction_id=304102572) = 30
  AND (SELECT COUNT(*) FROM npc_types WHERE id IN (304101815,304101816,304101817,304101818,304101837,304101881,304101882,304101883,304101884,304101904,304101932,304101933,304101934,304101935,304101949,304102017,304102018,304102019,304102020,304102021,304102022,304102023,304102024,304102025,304102026,304102027,304102028,304102029,304102030,304102031,304102032,304102033,304102034,304102035,304102036,304102037,304102038,304102039,304102040,304102041,304102042,304102043,304102044,304102045,304102046,304102047,304102048,304102049,304102050,304102051)) = 50
  AND (SELECT COUNT(*) FROM npc_types WHERE id IN (730974,730975,730976,730977)) = 4
  AND (SELECT COUNT(*) FROM npc_types WHERE (id=304101837 AND loottable_id=304101878) OR (id=304101904 AND loottable_id=304101929) OR (id=304101949 AND loottable_id=304102010) OR (id=304102021 AND loottable_id=304102220) OR (id=304102026 AND loottable_id=304102221) OR (id=304102031 AND loottable_id=304102222) OR (id=304102036 AND loottable_id=304102223) OR (id=304102041 AND loottable_id=304102224) OR (id=304102046 AND loottable_id=304102225) OR (id=304102051 AND loottable_id=304102226)) = 10
  AND (SELECT COUNT(*) FROM npc_types WHERE (id=730974 AND loottable_id=304101791) OR (id=730975 AND loottable_id=304101792) OR (id=730976 AND loottable_id=304101793) OR (id=730977 AND loottable_id=304101794)) = 4
  AND (SELECT COUNT(*) FROM spawngroup WHERE id IN (304101858,304101859,304101860,304101861,304101862,304101863,304101864,304101917,304101918,304101919,304101920,304101921,304101922,304101923,304101978,304101979,304101980,304101981,304101982,304101983,304101984,304101985,304102136,304102137,304102138,304102139,304102140,304102141,304102142,304102148,304102149,304102150,304102151,304102152,304102153,304102154,304102155,304102160,304102161,304102162,304102163,304102164,304102165,304102166,304102172,304102173,304102174,304102175,304102176,304102177,304102178,304102179,304102184,304102185,304102186,304102187,304102188,304102189,304102190,304102191,304102196,304102197,304102198,304102199,304102200,304102201,304102202,304102203,304102208,304102209,304102210,304102211,304102212,304102213,304102214,304102215,304102216)) = 77
  AND (SELECT COUNT(*) FROM spawn2 WHERE id IN (304101838,304101839,304101840,304101841,304101842,304101843,304101844,304101905,304101906,304101907,304101908,304101909,304101910,304101911,304101950,304101951,304101952,304101953,304101954,304101955,304101956,304101957,304102052,304102053,304102054,304102055,304102056,304102057,304102058,304102064,304102065,304102066,304102067,304102068,304102069,304102070,304102071,304102076,304102077,304102078,304102079,304102080,304102081,304102082,304102088,304102089,304102090,304102091,304102092,304102093,304102094,304102095,304102100,304102101,304102102,304102103,304102104,304102105,304102106,304102107,304102112,304102113,304102114,304102115,304102116,304102117,304102118,304102119,304102124,304102125,304102126,304102127,304102128,304102129,304102130,304102131,304102132)) = 77
  AND (SELECT COUNT(*) FROM spawn2 WHERE id IN (304101838,304101839,304101840,304101841,304101842,304101843,304101844,304101905,304101906,304101907,304101908,304101909,304101910,304101911,304101950,304101951,304101952,304101953,304101954,304101955,304101956,304101957,304102052,304102053,304102054,304102055,304102056,304102057,304102058,304102064,304102065,304102066,304102067,304102068,304102069,304102070,304102071,304102076,304102077,304102078,304102079,304102080,304102081,304102082,304102088,304102089,304102090,304102091,304102092,304102093,304102094,304102095,304102100,304102101,304102102,304102103,304102104,304102105,304102106,304102107,304102112,304102113,304102114,304102115,304102116,304102117,304102118,304102119,304102124,304102125,304102126,304102127,304102128,304102129,304102130,304102131,304102132) AND version=20) = 77
  AND (SELECT COUNT(*) FROM spawn2 WHERE id IN (304101838,304101839,304101840,304101841,304101842,304101843,304101844,304101905,304101906,304101907,304101908,304101909,304101910,304101911,304101950,304101951,304101952,304101953,304101954,304101955,304101956,304101957,304102052,304102053,304102054,304102055,304102056,304102057,304102058,304102064,304102065,304102066,304102067,304102068,304102069,304102070,304102071,304102076,304102077,304102078,304102079,304102080,304102081,304102082,304102088,304102089,304102090,304102091,304102092,304102093,304102094,304102095,304102100,304102101,304102102,304102103,304102104,304102105,304102106,304102107,304102112,304102113,304102114,304102115,304102116,304102117,304102118,304102119,304102124,304102125,304102126,304102127,304102128,304102129,304102130,304102131,304102132) AND version=0) = 0
)LH555_40";
  s += R"LH555_41(  AND (SELECT COUNT(*) FROM spawn2 WHERE id IN (304101838,304101839,304101840,304101841,304101842,304101843,304101844,304101905,304101906,304101907,304101908,304101909,304101910,304101911,304101950,304101951,304101952,304101953,304101954,304101955,304101956,304101957,304102052,304102053,304102054,304102055,304102056,304102057,304102058,304102064,304102065,304102066,304102067,304102068,304102069,304102070,304102071,304102076,304102077,304102078,304102079,304102080,304102081,304102082,304102088,304102089,304102090,304102091,304102092,304102093,304102094,304102095,304102100,304102101,304102102,304102103,304102104,304102105,304102106,304102107,304102112,304102113,304102114,304102115,304102116,304102117,304102118,304102119,304102124,304102125,304102126,304102127,304102128,304102129,304102130,304102131,304102132) AND zone IN ('feerrott2','thulehouse1','housegarden','well','thulelibrary','fallen','thulehouse2','alkabormare','miragulmare','thuledream')) = 77
  AND (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID IN (304101858,304101859,304101860,304101861,304101862,304101863,304101864,304101917,304101918,304101919,304101920,304101921,304101922,304101923,304101978,304101979,304101980,304101981,304101982,304101983,304101984,304101985,304102136,304102137,304102138,304102139,304102140,304102141,304102142,304102148,304102149,304102150,304102151,304102152,304102153,304102154,304102155,304102160,304102161,304102162,304102163,304102164,304102165,304102166,304102172,304102173,304102174,304102175,304102176,304102177,304102178,304102179,304102184,304102185,304102186,304102187,304102188,304102189,304102190,304102191,304102196,304102197,304102198,304102199,304102200,304102201,304102202,304102203,304102208,304102209,304102210,304102211,304102212,304102213,304102214,304102215,304102216)) = 77
  AND (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID IN (304101858,304101859,304101860,304101861,304101862,304101863,304101864,304101917,304101918,304101919,304101920,304101921,304101922,304101923,304101978,304101979,304101980,304101981,304101982,304101983,304101984,304101985,304102136,304102137,304102138,304102139,304102140,304102141,304102142,304102148,304102149,304102150,304102151,304102152,304102153,304102154,304102155,304102160,304102161,304102162,304102163,304102164,304102165,304102166,304102172,304102173,304102174,304102175,304102176,304102177,304102178,304102179,304102184,304102185,304102186,304102187,304102188,304102189,304102190,304102191,304102196,304102197,304102198,304102199,304102200,304102201,304102202,304102203,304102208,304102209,304102210,304102211,304102212,304102213,304102214,304102215,304102216) AND npcID IN (304101815,304101816,304101817,304101818,304101837,304101881,304101882,304101883,304101884,304101904,304101932,304101933,304101934,304101935,304101949,304102017,304102018,304102019,304102020,304102021,304102022,304102023,304102024,304102025,304102026,304102027,304102028,304102029,304102030,304102031,304102032,304102033,304102034,304102035,304102036,304102037,304102038,304102039,304102040,304102041,304102042,304102043,304102044,304102045,304102046,304102047,304102048,304102049,304102050,304102051)) = 77
  AND (SELECT COUNT(*) FROM loottable WHERE id IN (304101878,304101929,304102010,304102220,304102221,304102222,304102223,304102224,304102225,304102226,304101791,304101792,304101793,304101794)) = 14
  AND (SELECT COUNT(*) FROM lootdrop WHERE id IN (304101879,304101880,304101930,304101931,304102015,304102016,304102227,304102228,304102229,304102230,304102231,304102232,304102233,304102234,304102235,304102236,304102237,304102238,304102239,304102240,304101787,304101788,304101789,304101790)) = 24
  AND (SELECT COUNT(*) FROM loottable_entries WHERE loottable_id IN (304101878,304101929,304102010,304102220,304102221,304102222,304102223,304102224,304102225,304102226,304101791,304101792,304101793,304101794)) = 24
  AND (SELECT COUNT(*) FROM lootdrop_entries WHERE lootdrop_id IN (304101879,304101880,304101930,304101931,304102015,304102016,304102227,304102228,304102229,304102230,304102231,304102232,304102233,304102234,304102235,304102236,304102237,304102238,304102239,304102240,304101787,304101788,304101789,304101790)) = 186
  AND (SELECT COUNT(*) FROM lootdrop_entries e LEFT JOIN items i ON i.id=e.item_id WHERE e.lootdrop_id IN (304101879,304101880,304101930,304101931,304102015,304102016,304102227,304102228,304102229,304102230,304102231,304102232,304102233,304102234,304102235,304102236,304102237,304102238,304102239,304102240,304101787,304101788,304101789,304101790) AND i.id IS NULL) = 0
  AND (SELECT COUNT(*) FROM tasks WHERE id IN (920400,920401,920402,920403,920404,920405,920406,920408,920409,920410,920411,920412,920413,920414,920415,920416,920417,920418,920419,920420,920421,920422,920423,920424,920425,920426,920427,920428,920429,920430,920431,920432,920433,920434,920435,920380,920381,920382,920383,920384,920385,920386,920387,920388,920389)) = 45
  AND (SELECT COUNT(*) FROM tasks WHERE id IN (920400,920401,920402,920403,920404,920405,920406,920408,920409,920410,920411,920412,920413,920414,920415,920416,920417,920418,920419,920420,920421,920422,920423,920424,920425,920426,920427,920428,920429,920430,920431,920432,920433,920434,920435,920380,920381,920382,920383,920384,920385,920386,920387,920388,920389) AND enabled<>0) = 0
  AND (SELECT COUNT(*) FROM tasks WHERE id IN (920380,920381,920382,920383,920384,920385,920386,920387,920388,920389) AND dz_template_id IN (920390,920391,920392,920393,920394,920395,920396,920397,920398,920399)) = 10
  AND (SELECT COUNT(*) FROM task_activities WHERE taskid IN (920400,920401,920402,920403,920404,920405,920406,920408,920409,920410,920411,920412,920413,920414,920415,920416,920417,920418,920419,920420,920421,920422,920423,920424,920425,920426,920427,920428,920429,920430,920431,920432,920433,920434,920435,920380,920381,920382,920383,920384,920385,920386,920387,920388,920389)) = 216
  AND (SELECT COUNT(*) FROM task_activities WHERE taskid IN (920400,920401,920402,920403,920404,920405,920406,920408,920409,920410,920411,920412,920413,920414,920415,920416,920417,920418,920419,920420,920421,920422,920423,920424,920425,920426,920427,920428,920429,920430,920431,920432,920433,920434,920435,920380,920381,920382,920383,920384,920385,920386,920387,920388,920389) AND zone_version=20) = 76
  AND (SELECT COUNT(*) FROM task_activities WHERE taskid IN (920400,920401,920402,920403,920404,920405,920406,920408,920409,920410,920411,920412,920413,920414,920415,920416,920417,920418,920419,920420,920421,920422,920423,920424,920425,920426,920427,920428,920429,920430,920431,920432,920433,920434,920435,920380,920381,920382,920383,920384,920385,920386,920387,920388,920389) AND zone_version=0) = 140
  AND (SELECT COUNT(*) FROM achievement_criteria WHERE id IN (304101805,304101806,304101807,304101808,304101809,304101810,304101811,304101812,304101813,304101814,304101760,304101761,304101762,304101763,304101764,304101765,304101766,304101767,304101768,304101769,304101770,304101771,304101772,304101773,304101776,304101777,304101778,304101779,304101780,304101781,304101782,304101034,304101070,304101071,304101072,304101073,304101074,304101075,304101076,304101077,304101078,304101079,304101080,304101081,304101082,304101083,304101084,304101085,304101086,304101087,304101088,304101089,304101090,304101091,304101092,304101093,304101094,304101095,304101096,304101097,304101098,304101099,304101100,304101101,304101102,304101103,304101104,304101105,304101106,304101107,304101108,304101109,304101110,304101180,304101181,304101182,304101183,304101184,304101185,304101186,304101187,304101188,304101189,304101190,304101191,304101192,304101193,304101194,304101195,304101196,304101197,304101198,304101199,304101200,304101201,304101202,304101203,304101204,304101205,304101206,304101207,304101208,304101209,304101227,304101228,304101229,304101230,304101319,304101320,304101321,304101322,304101323,304101324,304101325,304101326,304101327,304101328,304101329,304101330,304101331,304101332,304101333,304101334,304101335,304101336,304101337,304101338,304101339,304101340,304101341,304101397,304101398,304101399,304101400,304101401,304101402,304101403,304101404,304101405,304101406,304101503,304101504,304101505,304101506,304101507,304101508,304101509,304101510,304101511,304101512,304101513,304101514,304101515,304101516,304101517,304101518,304101519,304101520,304101521,304101522,304101523,304101524,304101626,304101627,304101628,304101629,304101630,304101631,304101632,304101633,304101634,304101635,304101636,304101637,304101638,304101639,304101640,304101641,304101642,304101643,304101644,304101645,304101646,304101647,304101648,304101649,304101650,304101651,304101705,304101706,304101707,304101708,304101709,304101710,304101711,304101712,304101713,304101714,304101715,304101716,304101717,304101718,304101719,304101720,304101721,304101722,304101723,304101724,304101725,304101726,304101727,304101728,304101729,304101730,304101731,304102350,304102351,304102352,304102353,304102354,304102355,304102356)) = 222
)LH555_41";
  s += R"LH555_42(  AND (SELECT COUNT(*) FROM achievement_criteria WHERE id IN (304101805,304101806,304101807,304101808,304101809,304101810,304101811,304101812,304101813,304101814,304101760,304101761,304101762,304101763,304101764,304101765,304101766,304101767,304101768,304101769,304101770,304101771,304101772,304101773,304101776,304101777,304101778,304101779,304101780,304101781,304101782,304101034,304101070,304101071,304101072,304101073,304101074,304101075,304101076,304101077,304101078,304101079,304101080,304101081,304101082,304101083,304101084,304101085,304101086,304101087,304101088,304101089,304101090,304101091,304101092,304101093,304101094,304101095,304101096,304101097,304101098,304101099,304101100,304101101,304101102,304101103,304101104,304101105,304101106,304101107,304101108,304101109,304101110,304101180,304101181,304101182,304101183,304101184,304101185,304101186,304101187,304101188,304101189,304101190,304101191,304101192,304101193,304101194,304101195,304101196,304101197,304101198,304101199,304101200,304101201,304101202,304101203,304101204,304101205,304101206,304101207,304101208,304101209,304101227,304101228,304101229,304101230,304101319,304101320,304101321,304101322,304101323,304101324,304101325,304101326,304101327,304101328,304101329,304101330,304101331,304101332,304101333,304101334,304101335,304101336,304101337,304101338,304101339,304101340,304101341,304101397,304101398,304101399,304101400,304101401,304101402,304101403,304101404,304101405,304101406,304101503,304101504,304101505,304101506,304101507,304101508,304101509,304101510,304101511,304101512,304101513,304101514,304101515,304101516,304101517,304101518,304101519,304101520,304101521,304101522,304101523,304101524,304101626,304101627,304101628,304101629,304101630,304101631,304101632,304101633,304101634,304101635,304101636,304101637,304101638,304101639,304101640,304101641,304101642,304101643,304101644,304101645,304101646,304101647,304101648,304101649,304101650,304101651,304101705,304101706,304101707,304101708,304101709,304101710,304101711,304101712,304101713,304101714,304101715,304101716,304101717,304101718,304101719,304101720,304101721,304101722,304101723,304101724,304101725,304101726,304101727,304101728,304101729,304101730,304101731,304102350,304102351,304102352,304102353,304102354,304102355,304102356) AND enabled<>0) = 0
  AND (SELECT COUNT(*) FROM achievement_criteria WHERE id IN (304101805,304101806,304101807,304101808,304101809,304101810,304101811,304101812,304101813,304101814,304101760,304101761,304101762,304101763,304101764,304101765,304101766,304101767,304101768,304101769,304101770,304101771,304101772,304101773,304101776,304101777,304101778,304101779,304101780,304101781,304101782,304101034,304101070,304101071,304101072,304101073,304101074,304101075,304101076,304101077,304101078,304101079,304101080,304101081,304101082,304101083,304101084,304101085,304101086,304101087,304101088,304101089,304101090,304101091,304101092,304101093,304101094,304101095,304101096,304101097,304101098,304101099,304101100,304101101,304101102,304101103,304101104,304101105,304101106,304101107,304101108,304101109,304101110,304101180,304101181,304101182,304101183,304101184,304101185,304101186,304101187,304101188,304101189,304101190,304101191,304101192,304101193,304101194,304101195,304101196,304101197,304101198,304101199,304101200,304101201,304101202,304101203,304101204,304101205,304101206,304101207,304101208,304101209,304101227,304101228,304101229,304101230,304101319,304101320,304101321,304101322,304101323,304101324,304101325,304101326,304101327,304101328,304101329,304101330,304101331,304101332,304101333,304101334,304101335,304101336,304101337,304101338,304101339,304101340,304101341,304101397,304101398,304101399,304101400,304101401,304101402,304101403,304101404,304101405,304101406,304101503,304101504,304101505,304101506,304101507,304101508,304101509,304101510,304101511,304101512,304101513,304101514,304101515,304101516,304101517,304101518,304101519,304101520,304101521,304101522,304101523,304101524,304101626,304101627,304101628,304101629,304101630,304101631,304101632,304101633,304101634,304101635,304101636,304101637,304101638,304101639,304101640,304101641,304101642,304101643,304101644,304101645,304101646,304101647,304101648,304101649,304101650,304101651,304101705,304101706,304101707,304101708,304101709,304101710,304101711,304101712,304101713,304101714,304101715,304101716,304101717,304101718,304101719,304101720,304101721,304101722,304101723,304101724,304101725,304101726,304101727,304101728,304101729,304101730,304101731,304102350,304102351,304102352,304102353,304102354,304102355,304102356) AND event_type=4) = 10
  AND (SELECT COUNT(*) FROM achievement_criteria WHERE id IN (304101805,304101806,304101807,304101808,304101809,304101810,304101811,304101812,304101813,304101814,304101760,304101761,304101762,304101763,304101764,304101765,304101766,304101767,304101768,304101769,304101770,304101771,304101772,304101773,304101776,304101777,304101778,304101779,304101780,304101781,304101782,304101034,304101070,304101071,304101072,304101073,304101074,304101075,304101076,304101077,304101078,304101079,304101080,304101081,304101082,304101083,304101084,304101085,304101086,304101087,304101088,304101089,304101090,304101091,304101092,304101093,304101094,304101095,304101096,304101097,304101098,304101099,304101100,304101101,304101102,304101103,304101104,304101105,304101106,304101107,304101108,304101109,304101110,304101180,304101181,304101182,304101183,304101184,304101185,304101186,304101187,304101188,304101189,304101190,304101191,304101192,304101193,304101194,304101195,304101196,304101197,304101198,304101199,304101200,304101201,304101202,304101203,304101204,304101205,304101206,304101207,304101208,304101209,304101227,304101228,304101229,304101230,304101319,304101320,304101321,304101322,304101323,304101324,304101325,304101326,304101327,304101328,304101329,304101330,304101331,304101332,304101333,304101334,304101335,304101336,304101337,304101338,304101339,304101340,304101341,304101397,304101398,304101399,304101400,304101401,304101402,304101403,304101404,304101405,304101406,304101503,304101504,304101505,304101506,304101507,304101508,304101509,304101510,304101511,304101512,304101513,304101514,304101515,304101516,304101517,304101518,304101519,304101520,304101521,304101522,304101523,304101524,304101626,304101627,304101628,304101629,304101630,304101631,304101632,304101633,304101634,304101635,304101636,304101637,304101638,304101639,304101640,304101641,304101642,304101643,304101644,304101645,304101646,304101647,304101648,304101649,304101650,304101651,304101705,304101706,304101707,304101708,304101709,304101710,304101711,304101712,304101713,304101714,304101715,304101716,304101717,304101718,304101719,304101720,304101721,304101722,304101723,304101724,304101725,304101726,304101727,304101728,304101729,304101730,304101731,304102350,304102351,304102352,304102353,304102354,304102355,304102356) AND event_type=11) = 5
  AND (SELECT COUNT(*) FROM achievement_criteria WHERE id IN (304101805,304101806,304101807,304101808,304101809,304101810,304101811,304101812,304101813,304101814,304101760,304101761,304101762,304101763,304101764,304101765,304101766,304101767,304101768,304101769,304101770,304101771,304101772,304101773,304101776,304101777,304101778,304101779,304101780,304101781,304101782,304101034,304101070,304101071,304101072,304101073,304101074,304101075,304101076,304101077,304101078,304101079,304101080,304101081,304101082,304101083,304101084,304101085,304101086,304101087,304101088,304101089,304101090,304101091,304101092,304101093,304101094,304101095,304101096,304101097,304101098,304101099,304101100,304101101,304101102,304101103,304101104,304101105,304101106,304101107,304101108,304101109,304101110,304101180,304101181,304101182,304101183,304101184,304101185,304101186,304101187,304101188,304101189,304101190,304101191,304101192,304101193,304101194,304101195,304101196,304101197,304101198,304101199,304101200,304101201,304101202,304101203,304101204,304101205,304101206,304101207,304101208,304101209,304101227,304101228,304101229,304101230,304101319,304101320,304101321,304101322,304101323,304101324,304101325,304101326,304101327,304101328,304101329,304101330,304101331,304101332,304101333,304101334,304101335,304101336,304101337,304101338,304101339,304101340,304101341,304101397,304101398,304101399,304101400,304101401,304101402,304101403,304101404,304101405,304101406,304101503,304101504,304101505,304101506,304101507,304101508,304101509,304101510,304101511,304101512,304101513,304101514,304101515,304101516,304101517,304101518,304101519,304101520,304101521,304101522,304101523,304101524,304101626,304101627,304101628,304101629,304101630,304101631,304101632,304101633,304101634,304101635,304101636,304101637,304101638,304101639,304101640,304101641,304101642,304101643,304101644,304101645,304101646,304101647,304101648,304101649,304101650,304101651,304101705,304101706,304101707,304101708,304101709,304101710,304101711,304101712,304101713,304101714,304101715,304101716,304101717,304101718,304101719,304101720,304101721,304101722,304101723,304101724,304101725,304101726,304101727,304101728,304101729,304101730,304101731,304102350,304102351,304102352,304102353,304102354,304102355,304102356) AND event_type=15) = 206
)LH555_42";
  s += R"LH555_43(  AND (SELECT COUNT(*) FROM achievement_criteria WHERE id IN (304101805,304101806,304101807,304101808,304101809,304101810,304101811,304101812,304101813,304101814,304101760,304101761,304101762,304101763,304101764,304101765,304101766,304101767,304101768,304101769,304101770,304101771,304101772,304101773,304101776,304101777,304101778,304101779,304101780,304101781,304101782,304101034,304101070,304101071,304101072,304101073,304101074,304101075,304101076,304101077,304101078,304101079,304101080,304101081,304101082,304101083,304101084,304101085,304101086,304101087,304101088,304101089,304101090,304101091,304101092,304101093,304101094,304101095,304101096,304101097,304101098,304101099,304101100,304101101,304101102,304101103,304101104,304101105,304101106,304101107,304101108,304101109,304101110,304101180,304101181,304101182,304101183,304101184,304101185,304101186,304101187,304101188,304101189,304101190,304101191,304101192,304101193,304101194,304101195,304101196,304101197,304101198,304101199,304101200,304101201,304101202,304101203,304101204,304101205,304101206,304101207,304101208,304101209,304101227,304101228,304101229,304101230,304101319,304101320,304101321,304101322,304101323,304101324,304101325,304101326,304101327,304101328,304101329,304101330,304101331,304101332,304101333,304101334,304101335,304101336,304101337,304101338,304101339,304101340,304101341,304101397,304101398,304101399,304101400,304101401,304101402,304101403,304101404,304101405,304101406,304101503,304101504,304101505,304101506,304101507,304101508,304101509,304101510,304101511,304101512,304101513,304101514,304101515,304101516,304101517,304101518,304101519,304101520,304101521,304101522,304101523,304101524,304101626,304101627,304101628,304101629,304101630,304101631,304101632,304101633,304101634,304101635,304101636,304101637,304101638,304101639,304101640,304101641,304101642,304101643,304101644,304101645,304101646,304101647,304101648,304101649,304101650,304101651,304101705,304101706,304101707,304101708,304101709,304101710,304101711,304101712,304101713,304101714,304101715,304101716,304101717,304101718,304101719,304101720,304101721,304101722,304101723,304101724,304101725,304101726,304101727,304101728,304101729,304101730,304101731,304102350,304102351,304102352,304102353,304102354,304102355,304102356) AND event_type=3) = 1
  AND (SELECT COUNT(*) FROM titles WHERE id IN (304101786,304101030,304101031,304101774)) = 4
  AND (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304101783,304101784,304101785,304101032,304101033,304101775)) = 6
  AND (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304101783,304101784,304101785,304101032,304101033,304101775) AND enabled<>0) = 0
  AND (SELECT COUNT(*) FROM reward_source_entries WHERE reward_id IN (304101783,304101784,304101785,304101032,304101033,304101775)) = 6
  AND (SELECT COUNT(*) FROM nms_latent_content WHERE area='hot_hunter_slayer' AND manifest_version=555 AND state='latent') = 1
  AND (SELECT COUNT(*) FROM achievements WHERE id IN (1800000,1800010,1800175,1870060,1870160,1870260,1900190,1900200,1972560,1972860,1973060,1973160,1973360,2075381,2076080,2076375,2076455) AND enabled=1) = 0
)
));

DROP TEMPORARY TABLE `_phase4c_latent_v555_guard`;
DROP TEMPORARY TABLE `_phase4c_latent_v555_verify`;

)LH555_43";
  return s;
}();
