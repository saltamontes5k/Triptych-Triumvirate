// Generated 2026-12-12 from utils/sql/20261212_collection_loot_v552.sql (keep in sync).
inline const std::string kCollectionLootV552 = [] {
  std::string s;
  s += R"CL552_0(-- v552 (2026-12-12) -- Phase 1 follow-up: corpse-loot collection sources and the
-- eight loot-only RoF2 collection sets.
--
-- v546 enabled only the 26 ground-sourced sets and left the eight corpse-loot-only
-- sets disabled because this binary raised Collect only on ground-spawn clicks. The
-- zone change in this batch (corpse.cpp) now credits Collect for a collectible looted
-- from a corpse, so this file lands the missing upstream sources and turns the sets on.
--
-- Source: nightstalker6669/EQEmu-Database migrations/rof2-may-collections/
-- 60-MAY-COLLECTIONS-LIVING-ACQUISITION.sql (loot pools, npc loot associations and the
-- Chapterhouse "living acquisition" donors) and 30-MAY-...-REWARDS.sql (rewards).
--
-- WHAT LANDS
--   * 8 loot tables (304098981-304098988), 8 loot drops (304099452..304099466),
--     8 loottable_entries, 67 lootdrop_entries for the RoF2 zones 753-760.
--   * npc_types.loottable_id for 115 existing NPCs that currently have NO loot table
--     (zones 753-759), exactly upstream's association list.
--   * Chapterhouse (760): one donor NPC cloned from 760007 with the collection loot
--     table, six spawngroups cloned from 113493/113510/113531/113552/113575/113580,
--     six spawnentries, and six stock spawn2 rows rewired to the cloned groups.
--   * 25 automatic rewards + 25 reward_source_entries for the eight loot sets and nine
--     zone metas, then the eight sets and nine metas enabled.
--   * April zones 763/764 (loot tables 304098991/992) stay excluded: those zones do not
--     exist in EQS.
--
-- Guard fails closed on the live preimage. Idempotent via an owned-id delete block.
-- Twin: utils/sql/20261212_collection_loot_v552.sql (keep in sync).
-- Rollback: 20261212_collection_loot_v552_rollback.sql

-- Guard: schema, free ids, exact source rows and disabled target achievements.
DROP TEMPORARY TABLE IF EXISTS `_col552_guard`;
CREATE TEMPORARY TABLE `_col552_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_col552_guard` VALUES ((
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE()
     AND table_name IN ('npc_types','spawngroup','spawnentry','spawn2','loottable','lootdrop',
       'loottable_entries','lootdrop_entries','achievements','rewards','reward_source_entries','items')) = 12
  AND (SELECT COUNT(*) FROM loottable WHERE id IN (304098981,304098982,304098983,304098984,304098985,304098986,304098987,304098988)) = 0
  AND (SELECT COUNT(*) FROM lootdrop WHERE id IN (304099452,304099454,304099456,304099458,304099460,304099462,304099464,304099466)) = 0
  AND (SELECT COUNT(*) FROM loottable_entries WHERE loottable_id IN (304098981,304098982,304098983,304098984,304098985,304098986,304098987,304098988)) = 0
  AND (SELECT COUNT(*) FROM lootdrop_entries WHERE lootdrop_id IN (304099452,304099454,304099456,304099458,304099460,304099462,304099464,304099466)) = 0
  AND (SELECT COUNT(*) FROM npc_types WHERE loottable_id IN (304098981,304098982,304098983,304098984,304098985,304098986,304098987,304098988)) = 0
  AND (SELECT COUNT(*) FROM npc_types WHERE id IN (753052,753067,753113,753131,753180,753225,753241,753254,753256,754090,754123,754144,754156,754161,754171,754174,754183,754186,754192,754195,754200,754203,754216,754218,754220,754263,754269,755001,755004,755006,756000,756002,756003,756004,756005,756009,756010,756011,756012,756014,756016,756021,756023,756024,756026,756028,756030,756034,756037,756041,757007,757010,757020,757021,757023,757038,757039,757041,757043,757044,757045,757046,758037,758039,758040,759014,759015,759016,759018,759019,759021,759022,759023,759025,759026,759027,759028,759029,759033,759034,759035,759041,759043,759044,759047,759048,759050,759052,759053,759054,759059,759061,759062,759065,759067,759069,759070,759071,759073,759077,759078,759081,759082,759083,759085,759086,759087,759089,759090,759091,759093,759094,759098,759099,759101) AND loottable_id = 0) = 115
  AND (SELECT COUNT(*) FROM npc_types WHERE id = 760007) = 1
  AND (SELECT COUNT(*) FROM spawngroup WHERE id IN (113493,113510,113531,113552,113575,113580)) = 6
  AND (SELECT COUNT(*) FROM spawnentry WHERE (spawngroupID=113493 AND npcID=760007) OR (spawngroupID=113510 AND npcID=760007) OR (spawngroupID=113531 AND npcID=760007) OR (spawngroupID=113552 AND npcID=760007) OR (spawngroupID=113575 AND npcID=760007) OR (spawngroupID=113580 AND npcID=760007)) = 6
  AND (SELECT COUNT(*) FROM spawn2 WHERE (id=152501 AND spawngroupID=113493) OR (id=152518 AND spawngroupID=113510) OR (id=152539 AND spawngroupID=113531) OR (id=152560 AND spawngroupID=113552) OR (id=152583 AND spawngroupID=113575) OR (id=152588 AND spawngroupID=113580)) = 6
  AND (SELECT COUNT(*) FROM spawngroup WHERE id IN (304098950,304098951,304098952,304098953,304098954,304098955)) = 0
  AND (SELECT COUNT(*) FROM npc_types WHERE id = 304098940) = 0
  AND (SELECT COUNT(*) FROM items WHERE id IN (77465,77466,77467,77468,77469,77470,77471,77472,77473,77343,77344,77345,77346,77347,77348,77349,77350,72284,72285,72286,72287,72288,72289,72290,72291,75962,75963,75964,75965,75966,75967,75968,75969,71035,71036,71037,71038,71039,71040,71041,71042,71043,71044,77335,77336,77337,77338,77339,77340,77341,77342,76585,76586,76587,76588,76589,76590,76591,76592,72556,72557,72558,72559,72560,72561,72562,72563)) = 67
  AND (SELECT COUNT(*) FROM achievements WHERE id IN (2000754,2000755,2000756,2000759,2000760,2020753,2020757,2040758,2080752,2080753,2080754,2080755,2080756,2080757,2080758,2080759,2080760) AND enabled = 0 AND has_reward = 1) = 17
  AND (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304098554,304098555,304098556,304098559,304098560,304098561,304098565,304098574,304098595,304098596,304098597,304098598,304098599,304098600,304098601,304098602,304098603,304098604,304098605,304098606,304098607,304098608,304098609,304098610,304098611)) = 0
  AND (SELECT COUNT(*) FROM reward_source_entries WHERE source_type = 1 AND source_id IN (2000754,2000755,2000756,2000759,2000760,2020753,2020757,2040758,2080752,2080753,2080754,2080755,2080756,2080757,2080758,2080759,2080760)) = 0
));
DROP TEMPORARY TABLE `_col552_guard`;

-- ---------- owned-id cleanup (idempotent re-run) ----------
DELETE FROM `reward_source_entries` WHERE `source_type` = 1 AND `source_id` IN (2000754,2000755,2000756,2000759,2000760,2020753,2020757,2040758,2080752,2080753,2080754,2080755,2080756,2080757,2080758,2080759,2080760);
DELETE FROM `rewards` WHERE `reward_id` IN (304098554,304098555,304098556,304098559,304098560,304098561,304098565,304098574,304098595,304098596,304098597,304098598,304098599,304098600,304098601,304098602,304098603,304098604,304098605,304098606,304098607,304098608,304098609,304098610,304098611);
UPDATE `achievements` SET `enabled` = 0 WHERE `enabled` = 1 AND `id` IN (2000754,2000755,2000756,2000759,2000760,2020753,2020757,2040758,2080752,2080753,2080754,2080755,2080756,2080757,2080758,2080759,2080760);
UPDATE `spawn2` SET `spawngroupID` = 113493 WHERE `id` = 152501 AND `spawngroupID` = 304098950;
UPDATE `spawn2` SET `spawngroupID` = 113510 WHERE `id` = 152518 AND `spawngroupID` = 304098951;
UPDATE `spawn2` SET `spawngroupID` = 113531 WHERE `id` = 152539 AND `spawngroupID` = 304098952;
UPDATE `spawn2` SET `spawngroupID` = 113552 WHERE `id` = 152560 AND `spawngroupID` = 304098953;
UPDATE `spawn2` SET `spawngroupID` = 113575 WHERE `id` = 152583 AND `spawngroupID` = 304098954;
UPDATE `spawn2` SET `spawngroupID` = 113580 WHERE `id` = 152588 AND `spawngroupID` = 304098955;
DELETE FROM `spawnentry` WHERE `spawngroupID` IN (304098950,304098951,304098952,304098953,304098954,304098955);
DELETE FROM `spawngroup` WHERE `id` IN (304098950,304098951,304098952,304098953,304098954,304098955);
DELETE FROM `npc_types` WHERE `id` = 304098940;
UPDATE `npc_types` SET `loottable_id` = 0 WHERE `loottable_id` IN (304098981,304098982,304098983,304098984,304098985,304098986,304098987,304098988);
DELETE FROM `lootdrop_entries` WHERE `lootdrop_id` IN (304099452,304099454,304099456,304099458,304099460,304099462,304099464,304099466);
DELETE FROM `loottable_entries` WHERE `loottable_id` IN (304098981,304098982,304098983,304098984,304098985,304098986,304098987,304098988);
DELETE FROM `lootdrop` WHERE `id` IN (304099452,304099454,304099456,304099458,304099460,304099462,304099464,304099466);
DELETE FROM `loottable` WHERE `id` IN (304098981,304098982,304098983,304098984,304098985,304098986,304098987,304098988);

-- ---------- loot pools ----------
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304098981,'May Collections 753'),
  (304098982,'May Collections 754'),
  (304098983,'May Collections 755'),
  (304098984,'May Collections 756'),
  (304098985,'May Collections 757'),
  (304098986,'May Collections 758'),
  (304098987,'May Collections 759'),
  (304098988,'May Collections 760');

INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304099452,'May Collectibles 753 2020753'),
  (304099454,'May Collectibles 754 2000754'),
  (304099456,'May Collectibles 755 2000755'),
  (304099458,'May Collectibles 756 2000756'),
  (304099460,'May Collectibles 757 2020757'),
  (304099462,'May Collectibles 758 2040758'),
  (304099464,'May Collectibles 759 2000759'),
  (304099466,'May Collectibles 760 2000760');

INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`,`probability`) VALUES
  (304098981,304099452,1,1,1,20),
  (304098982,304099454,1,1,1,20),
  (304098983,304099456,1,1,1,20),
  (304098984,304099458,1,1,1,20),
  (304098985,304099460,1,1,1,20),
  (304098986,304099462,1,1,1,20),
  (304098987,304099464,1,1,1,20),
  (304098988,304099466,1,1,1,20);

INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`item_charges`,`equip_item`,`chance`,`multiplier`) VALUES
  (304099452,77465,1,0,11.1111111,1),
  (304099452,77466,1,0,11.1111111,1),
  (304099452,77467,1,0,11.1111111,1),
  (304099452,77468,1,0,11.1111111,1),
  (304099452,77469,1,0,11.1111111,1),
  (304099452,77470,1,0,11.1111111,1),
  (304099452,77471,1,0,11.1111111,1),
  (304099452,77472,1,0,11.1111111,1),
  (304099452,77473,1,0,11.1111111,1),
  (304099454,77343,1,0,12.5,1),
  (304099454,77344,1,0,12.5,1),
  (304099454,77345,1,0,12.5,1),
  (304099454,77346,1,0,12.5,1),
  (304099454,77347,1,0,12.5,1),
  (304099454,77348,1,0,12.5,1),
  (304099454,77349,1,0,12.5,1),
  (304099454,77350,1,0,12.5,1),
  (304099456,72284,1,0,12.5,1),
  (304099456,72285,1,0,12.5,1),
  (304099456,72286,1,0,12.5,1),
  (304099456,72287,1,0,12.5,1),
  (304099456,72288,1,0,12.5,1),
  (304099456,72289,1,0,12.5,1),
  (304099456,72290,1,0,12.5,1),
  (304099456,72291,1,0,12.5,1),
  (304099458,75962,1,0,12.5,1),
  (304099458,75963,1,0,12.5,1),
  (304099458,75964,1,0,12.5,1),
  (304099458,75965,1,0,12.5,1),
  (304099458,75966,1,0,12.5,1),
  (304099458,75967,1,0,12.5,1),
  (304099458,75968,1,0,12.5,1),
  (304099458,75969,1,0,12.5,1),
  (304099460,71035,1,0,10,1),
  (304099460,71036,1,0,10,1),
  (304099460,71037,1,0,10,1),
  (304099460,71038,1,0,10,1),
  (304099460,71039,1,0,10,1),
  (304099460,71040,1,0,10,1),
)CL552_0";
  s += R"CL552_1(  (304099460,71041,1,0,10,1),
  (304099460,71042,1,0,10,1),
  (304099460,71043,1,0,10,1),
  (304099460,71044,1,0,10,1),
  (304099462,77335,1,0,12.5,1),
  (304099462,77336,1,0,12.5,1),
  (304099462,77337,1,0,12.5,1),
  (304099462,77338,1,0,12.5,1),
  (304099462,77339,1,0,12.5,1),
  (304099462,77340,1,0,12.5,1),
  (304099462,77341,1,0,12.5,1),
  (304099462,77342,1,0,12.5,1),
  (304099464,76585,1,0,12.5,1),
  (304099464,76586,1,0,12.5,1),
  (304099464,76587,1,0,12.5,1),
  (304099464,76588,1,0,12.5,1),
  (304099464,76589,1,0,12.5,1),
  (304099464,76590,1,0,12.5,1),
  (304099464,76591,1,0,12.5,1),
  (304099464,76592,1,0,12.5,1),
  (304099466,72556,1,0,12.5,1),
  (304099466,72557,1,0,12.5,1),
  (304099466,72558,1,0,12.5,1),
  (304099466,72559,1,0,12.5,1),
  (304099466,72560,1,0,12.5,1),
  (304099466,72561,1,0,12.5,1),
  (304099466,72562,1,0,12.5,1),
  (304099466,72563,1,0,12.5,1);

-- ---------- zones 753-759: existing NPCs that dropped nothing ----------
UPDATE `npc_types` SET `loottable_id` = 304098981 WHERE `id` IN (753052,753067,753113,753131,753180,753225,753241,753254,753256) AND `loottable_id` = 0;
UPDATE `npc_types` SET `loottable_id` = 304098982 WHERE `id` IN (754090,754123,754144,754156,754161,754171,754174,754183,754186,754192,754195,754200,754203,754216,754218,754220,754263,754269) AND `loottable_id` = 0;
UPDATE `npc_types` SET `loottable_id` = 304098983 WHERE `id` IN (755001,755004,755006) AND `loottable_id` = 0;
UPDATE `npc_types` SET `loottable_id` = 304098984 WHERE `id` IN (756000,756002,756003,756004,756005,756009,756010,756011,756012,756014,756016,756021,756023,756024,756026,756028,756030,756034,756037,756041) AND `loottable_id` = 0;
UPDATE `npc_types` SET `loottable_id` = 304098985 WHERE `id` IN (757007,757010,757020,757021,757023,757038,757039,757041,757043,757044,757045,757046) AND `loottable_id` = 0;
UPDATE `npc_types` SET `loottable_id` = 304098986 WHERE `id` IN (758037,758039,758040) AND `loottable_id` = 0;
UPDATE `npc_types` SET `loottable_id` = 304098987 WHERE `id` IN (759014,759015,759016,759018,759019,759021,759022,759023,759025,759026,759027,759028,759029,759033,759034,759035,759041,759043,759044,759047,759048,759050,759052,759053,759054,759059,759061,759062,759065,759067,759069,759070,759071,759073,759077,759078,759081,759082,759083,759085,759086,759087,759089,759090,759091,759093,759094,759098,759099,759101) AND `loottable_id` = 0;

-- ---------- Chapterhouse (760): living-acquisition donors ----------
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`,`summon_timer_override`,`rare_creature`) SELECT 304098940,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,304098988,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`,`summon_timer_override`,`rare_creature` FROM `npc_types` WHERE id = 760007;
INSERT INTO `spawngroup` (`id`,`name`,`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns`) SELECT 304098950,'May Chapterhouse jail group 1',`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns` FROM `spawngroup` WHERE id = 113493;
INSERT INTO `spawngroup` (`id`,`name`,`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns`) SELECT 304098951,'May Chapterhouse jail group 2',`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns` FROM `spawngroup` WHERE id = 113510;
INSERT INTO `spawngroup` (`id`,`name`,`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns`) SELECT 304098952,'May Chapterhouse jail group 3',`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns` FROM `spawngroup` WHERE id = 113531;
INSERT INTO `spawngroup` (`id`,`name`,`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns`) SELECT 304098953,'May Chapterhouse jail group 4',`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns` FROM `spawngroup` WHERE id = 113552;
INSERT INTO `spawngroup` (`id`,`name`,`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns`) SELECT 304098954,'May Chapterhouse jail group 5',`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns` FROM `spawngroup` WHERE id = 113575;
INSERT INTO `spawngroup` (`id`,`name`,`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns`) SELECT 304098955,'May Chapterhouse jail group 6',`spawn_limit`,`dist`,`max_x`,`min_x`,`max_y`,`min_y`,`delay`,`mindelay`,`despawn`,`despawn_timer`,`wp_spawns` FROM `spawngroup` WHERE id = 113580;
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) SELECT 304098950,304098940,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled` FROM `spawnentry` WHERE spawngroupID = 113493 AND npcID = 760007;
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) SELECT 304098951,304098940,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled` FROM `spawnentry` WHERE spawngroupID = 113510 AND npcID = 760007;
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) SELECT 304098952,304098940,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled` FROM `spawnentry` WHERE spawngroupID = 113531 AND npcID = 760007;
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) SELECT 304098953,304098940,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled` FROM `spawnentry` WHERE spawngroupID = 113552 AND npcID = 760007;
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) SELECT 304098954,304098940,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled` FROM `spawnentry` WHERE spawngroupID = 113575 AND npcID = 760007;
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`) SELECT 304098955,304098940,`chance`,`condition_value_filter`,`min_time`,`max_time`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled` FROM `spawnentry` WHERE spawngroupID = 113580 AND npcID = 760007;
UPDATE `spawn2` SET `spawngroupID` = 304098950 WHERE `id` = 152501 AND `spawngroupID` = 113493;
UPDATE `spawn2` SET `spawngroupID` = 304098951 WHERE `id` = 152518 AND `spawngroupID` = 113510;
UPDATE `spawn2` SET `spawngroupID` = 304098952 WHERE `id` = 152539 AND `spawngroupID` = 113531;
UPDATE `spawn2` SET `spawngroupID` = 304098953 WHERE `id` = 152560 AND `spawngroupID` = 113552;
)CL552_1";
  s += R"CL552_2(UPDATE `spawn2` SET `spawngroupID` = 304098954 WHERE `id` = 152583 AND `spawngroupID` = 113575;
UPDATE `spawn2` SET `spawngroupID` = 304098955 WHERE `id` = 152588 AND `spawngroupID` = 113580;

-- ---------- rewards for the eight loot sets and nine metas ----------
INSERT INTO `rewards` (`reward_id`,`reward_type`,`reward_data_id`,`amount`,`description`,`enabled`) VALUES
  (304098554,1,1,16610406,'May Collections normal experience',1),
  (304098555,1,1,16610406,'May Collections normal experience',1),
  (304098556,1,1,16610406,'May Collections normal experience',1),
  (304098559,1,1,18414643,'May Collections normal experience',1),
  (304098560,1,1,18414643,'May Collections normal experience',1),
  (304098561,1,1,18414643,'May Collections normal experience',1),
  (304098565,1,1,18414643,'May Collections normal experience',1),
  (304098574,1,1,18414643,'May Collections normal experience',1),
  (304098595,1,1,16610406,'May Collections normal experience',1),
  (304098596,0,133893,1,'May Collections item reward',1),
  (304098597,1,1,18414643,'May Collections normal experience',1),
  (304098598,0,133835,1,'May Collections item reward',1),
  (304098599,1,1,16610406,'May Collections normal experience',1),
  (304098600,0,133832,1,'May Collections item reward',1),
  (304098601,1,1,16610406,'May Collections normal experience',1),
  (304098602,0,133843,1,'May Collections item reward',1),
  (304098603,1,1,16610406,'May Collections normal experience',1),
  (304098604,0,133879,1,'May Collections item reward',1),
  (304098605,1,1,18414643,'May Collections normal experience',1),
  (304098606,0,133891,1,'May Collections item reward',1),
  (304098607,1,1,18414643,'May Collections normal experience',1),
  (304098608,0,133876,1,'May Collections item reward',1),
  (304098609,1,1,18414643,'May Collections normal experience',1),
  (304098610,0,133896,1,'May Collections item reward',1),
  (304098611,1,1,18414643,'May Collections normal experience',1);

INSERT INTO `reward_source_entries` (`source_type`,`source_id`,`sequence`,`reward_id`) VALUES
  (1,2000754,0,304098554),
  (1,2000755,0,304098555),
  (1,2000756,0,304098556),
  (1,2000759,0,304098559),
  (1,2000760,0,304098560),
  (1,2020753,0,304098561),
  (1,2020757,0,304098565),
  (1,2040758,0,304098574),
  (1,2080752,1,304098595),
  (1,2080753,0,304098596),
  (1,2080753,1,304098597),
  (1,2080754,0,304098598),
  (1,2080754,1,304098599),
  (1,2080755,0,304098600),
  (1,2080755,1,304098601),
  (1,2080756,0,304098602),
  (1,2080756,1,304098603),
  (1,2080757,0,304098604),
  (1,2080757,1,304098605),
  (1,2080758,0,304098606),
  (1,2080758,1,304098607),
  (1,2080759,0,304098608),
  (1,2080759,1,304098609),
  (1,2080760,0,304098610),
  (1,2080760,1,304098611);

UPDATE `achievements` SET `enabled` = 1 WHERE `enabled` = 0 AND `id` IN (2000754,2000755,2000756,2000759,2000760,2020753,2020757,2040758,2080752,2080753,2080754,2080755,2080756,2080757,2080758,2080759,2080760);

-- Postconditions.
DROP TEMPORARY TABLE IF EXISTS `_col552_post`;
CREATE TEMPORARY TABLE `_col552_post`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_col552_post` VALUES ((
  (SELECT COUNT(*) FROM loottable WHERE id IN (304098981,304098982,304098983,304098984,304098985,304098986,304098987,304098988)) = 8
  AND (SELECT COUNT(*) FROM lootdrop WHERE id IN (304099452,304099454,304099456,304099458,304099460,304099462,304099464,304099466)) = 8
  AND (SELECT COUNT(*) FROM loottable_entries WHERE loottable_id IN (304098981,304098982,304098983,304098984,304098985,304098986,304098987,304098988)) = 8
  AND (SELECT COUNT(*) FROM lootdrop_entries WHERE lootdrop_id IN (304099452,304099454,304099456,304099458,304099460,304099462,304099464,304099466)) = 67
  AND (SELECT COUNT(*) FROM npc_types WHERE loottable_id IN (304098981,304098982,304098983,304098984,304098985,304098986,304098987,304098988)) = 116
  AND (SELECT COUNT(*) FROM npc_types WHERE id = 304098940 AND loottable_id = 304098988) = 1
  AND (SELECT COUNT(*) FROM spawngroup WHERE id IN (304098950,304098951,304098952,304098953,304098954,304098955)) = 6
  AND (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID IN (304098950,304098951,304098952,304098953,304098954,304098955) AND npcID = 304098940) = 6
  AND (SELECT COUNT(*) FROM spawn2 WHERE (id=152501 AND spawngroupID=304098950) OR (id=152518 AND spawngroupID=304098951) OR (id=152539 AND spawngroupID=304098952) OR (id=152560 AND spawngroupID=304098953) OR (id=152583 AND spawngroupID=304098954) OR (id=152588 AND spawngroupID=304098955)) = 6
  AND (SELECT COUNT(*) FROM achievements WHERE id IN (2000754,2000755,2000756,2000759,2000760,2020753,2020757,2040758,2080752,2080753,2080754,2080755,2080756,2080757,2080758,2080759,2080760) AND enabled = 1) = 17
  AND (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304098554,304098555,304098556,304098559,304098560,304098561,304098565,304098574,304098595,304098596,304098597,304098598,304098599,304098600,304098601,304098602,304098603,304098604,304098605,304098606,304098607,304098608,304098609,304098610,304098611)) = 25
  AND (SELECT COUNT(*) FROM reward_source_entries WHERE source_type = 1 AND source_id IN (2000754,2000755,2000756,2000759,2000760,2020753,2020757,2040758,2080752,2080753,2080754,2080755,2080756,2080757,2080758,2080759,2080760)) = 25
));
DROP TEMPORARY TABLE `_col552_post`;

)CL552_2";
  return s;
}();
