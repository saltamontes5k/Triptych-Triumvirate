// Phase 0 duplicate-task cleanup (v545), generated 2026-12-12.
// Twin: utils/sql/20261212_phase0_task_dedupe_v545.sql (keep in sync).
// Rollback: utils/sql/20261212_phase0_task_dedupe_v545_rollback.sql
// Source: docs/upstream-content-port-plan.md, Phase 0.
inline const std::string kPhase0TaskDedupeV545 = [] {
  std::string s;
  s += R"P0D545_0(-- v545 (2026-12-12) -- Phase 0: duplicate task cleanup.
--
-- Source of truth: docs/upstream-content-port-plan.md (Phase 0) and the
-- 2026-12-12 live-peq analysis. 283 groups of enabled tasks share a title and
-- overlapping zone coverage; 7 groups are legitimate multi-assigned variants
-- (the LDON level brackets and a few dual-bracket quests) and are left
-- untouched. For the rest the canonical task is the one the quest tree
-- actually assigns (assign_task/assigntask/AssignTask/task_selector/...), else
-- the one in a taskset, else the one an achievement criterion expects, else the
-- richest.
--
-- 288 losing rows are disabled (never deleted) so no foreign reference
-- breaks and the change is trivially reversible. 111 achievement criteria
-- (115 rows, event_type 4 TaskComplete) pointed at task ids that no
-- script or taskset ever offers; they are repointed at the canonical id so those
-- achievements can fire. Five repoint losers are still named by read-only script
-- references and stay enabled; their criteria moved anyway.
--
-- Guard: schema shape and the exact live preimage (288 enabled losers,
-- 115 criteria rows). Idempotent: disabled rows stay disabled and a
-- repeated criteria repoint matches nothing.
-- Twin: utils/sql/20261212_phase0_task_dedupe_v545.sql (keep in sync).
-- Rollback: 20261212_phase0_task_dedupe_v545_rollback.sql

-- Guard: fail closed if the tables or the live preimage are not what this batch was written against.
DROP TEMPORARY TABLE IF EXISTS `_phase0_v545_guard`;
CREATE TEMPORARY TABLE `_phase0_v545_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_phase0_v545_guard` VALUES ((
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE()
     AND table_name IN ('tasks','task_activities','tasksets','achievement_criteria')) = 4
  AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
     AND table_name='tasks' AND column_name='enabled') = 1
  AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
     AND table_name='achievement_criteria' AND column_name='target_id') = 1
  AND (SELECT COUNT(*) FROM `tasks` WHERE `id` IN (4812,4813,4814,4824,4825,4826,4848,4849,4850,4855,4856,4867,4868,4885,4886,4891,4892,4904,4905,4927,4928,4932,4933,4934,4967,4968,4969,4971,4972,4973,4974,4975,4976,4977,4978,4979,4987,4988,4990,4992,5004,5005,5006,5007,5020,5021,5022,5023,5028,5029,5030,5031,5035,5036,5037,5038,5039,5040,5041,5042,5043,5077,5078,5079,5097,5501,5503,5505,5510,5511,5512,5513,5518,5519,5520,5521,5522,5523,5524,5525,5529,5530,5531,5535,5536,5537,5541,5542,5543,5547,5548,5549,5570,5571,5572,5573,5574,5575,5576,5577,5588,5589,5604,5605,5606,5607,5725,8624,301001,303010,303011,303012,303200,303203,303204,303205,303209,303210,303211,303212,303213,303217,303218,304100,304101,304102,304103,304104,304105,304106,304107,304108,304109,304110,304111,304115,304116,304117,500002,500241,500242,500243,500244,500245,500246,500247,500248,500249,500250,500251,500252,500253,500254,500255,500256,500257,500258,500260,500261,500262,500263,500264,500265,500266,500267,500268,505743,505755,505760,505762,505793,600041,600435,600560,600561,600602,625055,625058,920209,920210,920279,920362,920363,920368,920373,920374,3003679,3003690,3039802,3039803,3039804,3039807,3039808,3039812,3039814,3039908,3039909,3039910,3039911,3039912,3040007,3040101,3040102,3040103,3040104,3040105,3040106,3040107,3040108,3040201,3040203,3040207,3040208,3040309,3040310,3040311,3040312,3040317,3040318,3040319,3040320,3040402,3040403,3040404,3040405,3040406,3040416,3040417,3040419,3040420,3040429,3040430,3040431,3040432,3040433,3040435,3040436,3040437,3040438,3040468,3040501,3040503,3040504,3040506,3040507,3040508,3040510,3040511,3040512,3040513,3040515,3040601,3040602,3040604,3040702,3040703,3040704,3040705,3040706,3040707,3040708,3040710,3040711,3040712,3040714,3040715,3040801,3040802,3040803,3040805,3040808,3040809,3040810,3040811,3040812,3040813,3040814,3040815,3040816,3041004,3041005,3041006,3041007,3041008,3041011,3041013,3041014,3041015) AND `enabled` = 1) = 288
  AND (SELECT COUNT(*) FROM `achievement_criteria` WHERE `event_type` = 4
         AND `id` IN (6327,23270,7000621,7000622,7000623,7000626,7000627,7000631,7000633,7000634,7000635,7000636,7000637,7000638,7000639,7000640,7000641,7000648,7000649,7000651,7000655,7000656,7000664,7000665,7000666,7000667,7000668,7000693,7000694,7000695,7000696,7000702,7000703,7000704,7000705,7000706,7000716,7000717,7000718,7000719,7000720,7000775,7000785,7001873,7001874,7001875,7001876,7001877,7001879,7001880,7001881,7001882,7001905,7001907,7001908,7001910,7001911,7001912,7001914,7001915,7001916,7001917,7001919,7001920,7001922,7001923,7001924,7001964,7002152,7002153,7002155,7002156,7002158,7002160,7002161,7002166,7002167,7002168,7002169,7002170,7002171,7002172,7002174,7002175,7002176,7002178,7002179,7002180,7002181,7002182,7002184,7002187,7002188,7002189,7002190,7002191,7002192,7002193,7002194,7002195,7002484,7002485,7002486,7002487,7002488,7002491,7002493,7002494,7002495,7002496,7002497,7002498,7002502,7002552,7002553)) = 115
));
DROP TEMPORARY TABLE `_phase0_v545_guard`;

-- ---------- disable duplicate task rows ----------
UPDATE `tasks` SET `enabled` = 0 WHERE `enabled` = 1 AND `id` IN (4812,4813,4814,4824,4825,4826,4848,4849,4850,4855,4856,4867,4868,4885,4886,4891,4892,4904,4905,4927,4928,4932,4933,4934,4967,4968,4969,4971,4972,4973,4974,4975,4976,4977,4978,4979,4987,4988,4990,4992,5004,5005,5006,5007,5020,5021,5022,5023,5028,5029,5030,5031,5035,5036,5037,5038,5039,5040,5041,5042,5043,5077,5078,5079,5097,5501,5503,5505,5510,5511,5512,5513,5518,5519,5520,5521,5522,5523,5524,5525,5529,5530,5531,5535,5536,5537,5541,5542,5543,5547,5548,5549,5570,5571,5572,5573,5574,5575,5576,5577,5588,5589,5604,5605,5606,5607,5725,8624,301001,303010,303011,303012,303200,303203,303204,303205,303209,303210,303211,303212,303213,303217,303218,304100,304101,304102,304103,304104,304105,304106,304107,304108,304109,304110,304111,304115,304116,304117,500002,500241,500242,500243,500244,500245,500246,500247,500248,500249,500250,500251,500252,500253,500254,500255,500256,500257,500258,500260,500261,500262,500263,500264,500265,500266,500267,500268,505743,505755,505760,505762,505793,600041,600435,600560,600561,600602,625055,625058,920209,920210,920279,920362,920363,920368,920373,920374,3003679,3003690,3039802,3039803,3039804,3039807,3039808,3039812,3039814,3039908,3039909,3039910,3039911,3039912,3040007,3040101,3040102,3040103,3040104,3040105,3040106,3040107,3040108,3040201,3040203,3040207,3040208,3040309,3040310,3040311,3040312,3040317,3040318,3040319,3040320,3040402,3040403,3040404,3040405,3040406,3040416,3040417,3040419,3040420,3040429,3040430,3040431,3040432,3040433,3040435,3040436,3040437,3040438,3040468,3040501,3040503,3040504,3040506,3040507,3040508,3040510,3040511,3040512,3040513,3040515,3040601,3040602,3040604,3040702,3040703,3040704,3040705,3040706,3040707,3040708,3040710,3040711,3040712,3040714,3040715,3040801,3040802,3040803,3040805,3040808,3040809,3040810,3040811,3040812,3040813,3040814,3040815,3040816,3041004,3041005,3041006,3041007,3041008,3041011,3041013,3041014,3041015);

-- A Horse of Course: 3041005 -> 300112
UPDATE `achievement_criteria` SET `target_id` = 300112 WHERE `target_id` = 3041005 AND `event_type` = 4 AND `id` IN (7002485);

-- A Small Wager: 3040515 -> 600594
UPDATE `achievement_criteria` SET `target_id` = 600594 WHERE `target_id` = 3040515 AND `event_type` = 4 AND `id` IN (7001919);

-- A Taste for Honey: 3039911 -> 600464
UPDATE `achievement_criteria` SET `target_id` = 600464 WHERE `target_id` = 3039911 AND `event_type` = 4 AND `id` IN (7000667);

-- A Widow's Last Memory: 3039910 -> 600211
UPDATE `achievement_criteria` SET `target_id` = 600211 WHERE `target_id` = 3039910 AND `event_type` = 4 AND `id` IN (7000666);

-- Beasts of Sunderock: 3040714 -> 600424
UPDATE `achievement_criteria` SET `target_id` = 600424 WHERE `target_id` = 3040714 AND `event_type` = 4 AND `id` IN (7002178);

-- Beyond the Springs: 3040710 -> 600423
UPDATE `achievement_criteria` SET `target_id` = 600423 WHERE `target_id` = 3040710 AND `event_type` = 4 AND `id` IN (7002174);

-- Bile From Below: 3040812 -> 600660
UPDATE `achievement_criteria` SET `target_id` = 600660 WHERE `target_id` = 3040812 AND `event_type` = 4 AND `id` IN (7002191);

-- Birds of a Feather: 3040431 -> 600658
UPDATE `achievement_criteria` SET `target_id` = 600658 WHERE `target_id` = 3040431 AND `event_type` = 4 AND `id` IN (7001875);

-- Bitter Victuals: 303012 -> 920193
UPDATE `achievement_criteria` SET `target_id` = 920193 WHERE `target_id` = 303012 AND `event_type` = 4 AND `id` IN (7002553);

-- Blackfeather Roost, The Cliffs: 3040503 -> 600042
UPDATE `achievement_criteria` SET `target_id` = 600042 WHERE `target_id` = 3040503 AND `event_type` = 4 AND `id` IN (7001907);

-- Blackfeather Roost, The Ledge: 3040501 -> 600040
UPDATE `achievement_criteria` SET `target_id` = 600040 WHERE `target_id` = 3040501 AND `event_type` = 4 AND `id` IN (7001905);

-- Blackfeather Roost, The Mesa: 3040504 -> 600043
UPDATE `achievement_criteria` SET `target_id` = 600043 WHERE `target_id` = 3040504 AND `event_type` = 4 AND `id` IN (7001908);

-- Buzz on the Bixies: 3040317 -> 600483
UPDATE `achievement_criteria` SET `target_id` = 600483 WHERE `target_id` = 3040317 AND `event_type` = 4 AND `id` IN (7001922);

-- Buzzazar: 3039909 -> 600448
UPDATE `achievement_criteria` SET `target_id` = 600448 WHERE `target_id` = 3039909 AND `event_type` = 4 AND `id` IN (7000665);

-- Clay for Selana: 3040601 -> 600573
UPDATE `achievement_criteria` SET `target_id` = 600573 WHERE `target_id` = 3040601 AND `event_type` = 4 AND `id` IN (7002152);

-- Construction Junction, What's Your Function?: 3041006 -> 300000
UPDATE `achievement_criteria` SET `target_id` = 300000 WHERE `target_id` = 3041006 AND `event_type` = 4 AND `id` IN (7002486,7002497);

-- Cull the Goblins: 3040604 -> 600606
UPDATE `achievement_criteria` SET `target_id` = 600606 WHERE `target_id` = 3040604 AND `event_type` = 4 AND `id` IN (7002155);

-- Darwin's Award: 3041011 -> 300024
UPDATE `achievement_criteria` SET `target_id` = 300024 WHERE `target_id` = 3041011 AND `event_type` = 4 AND `id` IN (7002491,7002498);

-- Destroy! Knock the nests down!: 3040508 -> 600595
UPDATE `achievement_criteria` SET `target_id` = 600595 WHERE `target_id` = 3040508 AND `event_type` = 4 AND `id` IN (7001912);

-- Dromrek Must Die: 3040433 -> 600616
UPDATE `achievement_criteria` SET `target_id` = 600616 WHERE `target_id` = 3040433 AND `event_type` = 4 AND `id` IN (7001877);

-- Duskmold: 3040810 -> 600112
UPDATE `achievement_criteria` SET `target_id` = 600112 WHERE `target_id` = 3040810 AND `event_type` = 4 AND `id` IN (7002189);

-- Dyn`leth's Artillery: 3040703 -> 600011
UPDATE `achievement_criteria` SET `target_id` = 600011 WHERE `target_id` = 3040703 AND `event_type` = 4 AND `id` IN (7002167);

)P0D545_0";
  s += R"P0D545_1(-- Dyn`Leth's Mine: 3040705 -> 600013
UPDATE `achievement_criteria` SET `target_id` = 600013 WHERE `target_id` = 3040705 AND `event_type` = 4 AND `id` IN (7002169);

-- Earthy Extermination I: 3040801 -> 600426
UPDATE `achievement_criteria` SET `target_id` = 600426 WHERE `target_id` = 3040801 AND `event_type` = 4 AND `id` IN (7002180);

-- Earthy Extermination II: 3040802 -> 600427
UPDATE `achievement_criteria` SET `target_id` = 600427 WHERE `target_id` = 3040802 AND `event_type` = 4 AND `id` IN (7002181);

-- Earthy Extermination III: 3040803 -> 600428
UPDATE `achievement_criteria` SET `target_id` = 600428 WHERE `target_id` = 3040803 AND `event_type` = 4 AND `id` IN (7002182);

-- Elite's Insignia: 3040715 -> 600429
UPDATE `achievement_criteria` SET `target_id` = 600429 WHERE `target_id` = 3040715 AND `event_type` = 4 AND `id` IN (7002179);

-- Experienced Hunters Needed: 3039802 -> 600468
UPDATE `achievement_criteria` SET `target_id` = 600468 WHERE `target_id` = 3039802 AND `event_type` = 4 AND `id` IN (7000621);

-- Explore the Roost!: 3040511 -> 600590
UPDATE `achievement_criteria` SET `target_id` = 600590 WHERE `target_id` = 3040511 AND `event_type` = 4 AND `id` IN (7001915);

-- Feather for Your Cap: 3040203 -> 600571
UPDATE `achievement_criteria` SET `target_id` = 600571 WHERE `target_id` = 3040203 AND `event_type` = 4 AND `id` IN (7000651);

-- Find My Son: 3040510 -> 600648
UPDATE `achievement_criteria` SET `target_id` = 600648 WHERE `target_id` = 3040510 AND `event_type` = 4 AND `id` IN (7001914);

-- Forgetful Nanzie: 3041004 -> 300006
UPDATE `achievement_criteria` SET `target_id` = 300006 WHERE `target_id` = 3041004 AND `event_type` = 4 AND `id` IN (7002502,7002484);

-- Green Ooze Buds: 3039814 -> 600463
UPDATE `achievement_criteria` SET `target_id` = 600463 WHERE `target_id` = 3039814 AND `event_type` = 4 AND `id` IN (7000633);

-- Griffon Feathers: 3040513 -> 600570
UPDATE `achievement_criteria` SET `target_id` = 600570 WHERE `target_id` = 3040513 AND `event_type` = 4 AND `id` IN (7001917);

-- Handle With Care: 3040813 -> 600659
UPDATE `achievement_criteria` SET `target_id` = 600659 WHERE `target_id` = 3040813 AND `event_type` = 4 AND `id` IN (7002192);

-- Harass the Harpies!: 3040512 -> 600591
UPDATE `achievement_criteria` SET `target_id` = 600591 WHERE `target_id` = 3040512 AND `event_type` = 4 AND `id` IN (7001916);

-- Hardy Seeds: 3039812 -> 600577
UPDATE `achievement_criteria` SET `target_id` = 600577 WHERE `target_id` = 3039812 AND `event_type` = 4 AND `id` IN (7000631);

-- Harping on Harpies: 3040432 -> 600657
UPDATE `achievement_criteria` SET `target_id` = 600657 WHERE `target_id` = 3040432 AND `event_type` = 4 AND `id` IN (7001876);

-- Harpy Horrors: 3040429 -> 600656
UPDATE `achievement_criteria` SET `target_id` = 600656 WHERE `target_id` = 3040429 AND `event_type` = 4 AND `id` IN (7001873);

-- Heads Above the Rest: 3040311 -> 600467
UPDATE `achievement_criteria` SET `target_id` = 600467 WHERE `target_id` = 3040311 AND `event_type` = 4 AND `id` IN (7000695);

-- I Can Fly: 3041008 -> 300002
UPDATE `achievement_criteria` SET `target_id` = 300002 WHERE `target_id` = 3041008 AND `event_type` = 4 AND `id` IN (7002488,7002496);

-- Into the Void: 3040815 -> 600432
UPDATE `achievement_criteria` SET `target_id` = 600432 WHERE `target_id` = 3040815 AND `event_type` = 4 AND `id` IN (7002194);

-- Jokes on You: 3040319 -> 600030
UPDATE `achievement_criteria` SET `target_id` = 600030 WHERE `target_id` = 3040319 AND `event_type` = 4 AND `id` IN (7001924);

-- Jumjum Research: 3040312 -> 600450
UPDATE `achievement_criteria` SET `target_id` = 600450 WHERE `target_id` = 3040312 AND `event_type` = 4 AND `id` IN (7000696);

-- Kill the Miners: 3040805 -> 600433
UPDATE `achievement_criteria` SET `target_id` = 600433 WHERE `target_id` = 3040805 AND `event_type` = 4 AND `id` IN (7002184);

-- Kill the Queen of the Harpies!: 3040506 -> 600045
UPDATE `achievement_criteria` SET `target_id` = 600045 WHERE `target_id` = 3040506 AND `event_type` = 4 AND `id` IN (7001910);

-- Lost Souls I: 3040808 -> 600600
UPDATE `achievement_criteria` SET `target_id` = 600600 WHERE `target_id` = 3040808 AND `event_type` = 4 AND `id` IN (7002187);

-- Lost Souls II: 3040809 -> 600601
UPDATE `achievement_criteria` SET `target_id` = 600601 WHERE `target_id` = 3040809 AND `event_type` = 4 AND `id` IN (7002188);

-- Mash Brownies: 3041013 -> 300204
UPDATE `achievement_criteria` SET `target_id` = 300204 WHERE `target_id` = 3041013 AND `event_type` = 4 AND `id` IN (7002493);

-- Nhemen's Secret: 3040816 -> 600434
UPDATE `achievement_criteria` SET `target_id` = 600434 WHERE `target_id` = 3040816 AND `event_type` = 4 AND `id` IN (7002195);

-- No Place Like Home: 3040402 -> 600661
UPDATE `achievement_criteria` SET `target_id` = 600661 WHERE `target_id` = 3040402 AND `event_type` = 4 AND `id` IN (7000702);

-- Nothing to Stew About: 3040309 -> 600465
UPDATE `achievement_criteria` SET `target_id` = 600465 WHERE `target_id` = 3040309 AND `event_type` = 4 AND `id` IN (7000693);

-- Parlay with the Dromrek: 3040417 -> 600612
UPDATE `achievement_criteria` SET `target_id` = 600612 WHERE `target_id` = 3040417 AND `event_type` = 4 AND `id` IN (7000717);

-- Parlay with the Dromrek, Again: 3040419 -> 600613
UPDATE `achievement_criteria` SET `target_id` = 600613 WHERE `target_id` = 3040419 AND `event_type` = 4 AND `id` IN (7000719);

-- Pieces of the Past: 3040201 -> 600210
UPDATE `achievement_criteria` SET `target_id` = 600210 WHERE `target_id` = 3040201 AND `event_type` = 4 AND `id` IN (7000649);

-- Rain of Ruin: 303010 -> 920191
UPDATE `achievement_criteria` SET `target_id` = 920191 WHERE `target_id` = 303010 AND `event_type` = 4 AND `id` IN (6327);

-- Reakash's Revenge: 3003679 -> 600565
UPDATE `achievement_criteria` SET `target_id` = 600565 WHERE `target_id` = 3003679 AND `event_type` = 4 AND `id` IN (7000785);

-- Reduce the Dromrek Threat: 3040420 -> 600614
UPDATE `achievement_criteria` SET `target_id` = 600614 WHERE `target_id` = 3040420 AND `event_type` = 4 AND `id` IN (7000720);

-- Reduce the Scouts: 3040403 -> 600615
UPDATE `achievement_criteria` SET `target_id` = 600615 WHERE `target_id` = 3040403 AND `event_type` = 4 AND `id` IN (7000703);

-- Research the Dromrek: 3040416 -> 600611
UPDATE `achievement_criteria` SET `target_id` = 600611 WHERE `target_id` = 3040416 AND `event_type` = 4 AND `id` IN (7000716);

-- Return of the Moorwalkers: 3040208 -> 600471
UPDATE `achievement_criteria` SET `target_id` = 600471 WHERE `target_id` = 3040208 AND `event_type` = 4 AND `id` IN (7000656);

-- Rise of the Machines: 3041007 -> 300001
UPDATE `achievement_criteria` SET `target_id` = 300001 WHERE `target_id` = 3041007 AND `event_type` = 4 AND `id` IN (7002487);

-- Rites of Passage I: 3040711 -> 600663
UPDATE `achievement_criteria` SET `target_id` = 600663 WHERE `target_id` = 3040711 AND `event_type` = 4 AND `id` IN (7002175);

-- Rites of Passage II: 3040712 -> 600664
UPDATE `achievement_criteria` SET `target_id` = 600664 WHERE `target_id` = 3040712 AND `event_type` = 4 AND `id` IN (7002176);

-- Safe Passage: 303011 -> 920192
UPDATE `achievement_criteria` SET `target_id` = 920192 WHERE `target_id` = 303011 AND `event_type` = 4 AND `id` IN (7002552);

-- Scouting Sunderock: 3040702 -> 600010
UPDATE `achievement_criteria` SET `target_id` = 600010 WHERE `target_id` = 3040702 AND `event_type` = 4 AND `id` IN (7002166);

-- Serric Lives: 3040811 -> 600599
UPDATE `achievement_criteria` SET `target_id` = 600599 WHERE `target_id` = 3040811 AND `event_type` = 4 AND `id` IN (7002190);

-- She Haunts My Dreams: 3039912 -> 600472
UPDATE `achievement_criteria` SET `target_id` = 600472 WHERE `target_id` = 3039912 AND `event_type` = 4 AND `id` IN (7000668);

-- Soothe the Savage Beast?: 3040418 -> 600617
UPDATE `achievement_criteria` SET `target_id` = 600617 WHERE `target_id` = 3040418 AND `event_type` = 4 AND `id` IN (7000718);

-- Sowing Dissent: 3040607 -> 600579
UPDATE `achievement_criteria` SET `target_id` = 600579 WHERE `target_id` = 3040607 AND `event_type` = 4 AND `id` IN (7002158);

-- Stonehive Venom Stingers: 3039908 -> 600451
UPDATE `achievement_criteria` SET `target_id` = 600451 WHERE `target_id` = 3039908 AND `event_type` = 4 AND `id` IN (7000664);

-- Strike a Blow - Kill Harpies and Griffons!: 3040507 -> 600593
UPDATE `achievement_criteria` SET `target_id` = 600593 WHERE `target_id` = 3040507 AND `event_type` = 4 AND `id` IN (7001911);

-- Sweeping the Steppes: Goblins: 3040605 -> 600605
UPDATE `achievement_criteria` SET `target_id` = 600605 WHERE `target_id` = 3040605 AND `event_type` = 4 AND `id` IN (7002156);

-- The Ashengate Orders: 3040704 -> 600012
UPDATE `achievement_criteria` SET `target_id` = 600012 WHERE `target_id` = 3040704 AND `event_type` = 4 AND `id` IN (7002168);

-- The Bixie Evolution: 3040320 -> 600449
UPDATE `achievement_criteria` SET `target_id` = 600449 WHERE `target_id` = 3040320 AND `event_type` = 4 AND `id` IN (7001920);

-- The Blightfire Witches: 3040207 -> 600481
UPDATE `achievement_criteria` SET `target_id` = 600481 WHERE `target_id` = 3040207 AND `event_type` = 4 AND `id` IN (7000655);

-- The Darkwater Pools: 3040104 -> 600475
UPDATE `achievement_criteria` SET `target_id` = 600475 WHERE `target_id` = 3040104 AND `event_type` = 4 AND `id` IN (7000637);

-- The Depths of Darkhollow: 920279 -> 500303
UPDATE `achievement_criteria` SET `target_id` = 500303 WHERE `target_id` = 920279 AND `event_type` = 4 AND `id` IN (23270);

-- The Direwind Front: 3040706 -> 600737
UPDATE `achievement_criteria` SET `target_id` = 600737 WHERE `target_id` = 3040706 AND `event_type` = 4 AND `id` IN (7002170);

-- The Fallen Dragon: 3040007 -> 600478
UPDATE `achievement_criteria` SET `target_id` = 600478 WHERE `target_id` = 3040007 AND `event_type` = 4 AND `id` IN (7000648);

-- The Festering Combs: 3040318 -> 600477
UPDATE `achievement_criteria` SET `target_id` = 600477 WHERE `target_id` = 3040318 AND `event_type` = 4 AND `id` IN (7001923);

-- The Ghostpack Fens: 3040106 -> 600476
UPDATE `achievement_criteria` SET `target_id` = 600476 WHERE `target_id` = 3040106 AND `event_type` = 4 AND `id` IN (7000639);

-- The Golden Pick I: 3040101 -> 600455
UPDATE `achievement_criteria` SET `target_id` = 600455 WHERE `target_id` = 3040101 AND `event_type` = 4 AND `id` IN (7000634);

-- The Golden Pick II: 3040102 -> 600456
UPDATE `achievement_criteria` SET `target_id` = 600456 WHERE `target_id` = 3040102 AND `event_type` = 4 AND `id` IN (7000635);

-- The Golden Pick III: 3040103 -> 600457
UPDATE `achievement_criteria` SET `target_id` = 600457 WHERE `target_id` = 3040103 AND `event_type` = 4 AND `id` IN (7000636);

-- The Mucktail Mines: 3039808 -> 600458
UPDATE `achievement_criteria` SET `target_id` = 600458 WHERE `target_id` = 3039808 AND `event_type` = 4 AND `id` IN (7000627);

-- The Mucktail Quarry: 3039807 -> 600459
)P0D545_1";
  s += R"P0D545_2(UPDATE `achievement_criteria` SET `target_id` = 600459 WHERE `target_id` = 3039807 AND `event_type` = 4 AND `id` IN (7000626);

-- The Queen's Demise: 3041015 -> 300201
UPDATE `achievement_criteria` SET `target_id` = 300201 WHERE `target_id` = 3041015 AND `event_type` = 4 AND `id` IN (7002495);

-- The Rescue: 3041014 -> 300205
UPDATE `achievement_criteria` SET `target_id` = 300205 WHERE `target_id` = 3041014 AND `event_type` = 4 AND `id` IN (7002494);

-- The Slashclaw Cliffs: 3040105 -> 600473
UPDATE `achievement_criteria` SET `target_id` = 600473 WHERE `target_id` = 3040105 AND `event_type` = 4 AND `id` IN (7000638);

-- The Sulfur Springs: 3040708 -> 600421
UPDATE `achievement_criteria` SET `target_id` = 600421 WHERE `target_id` = 3040708 AND `event_type` = 4 AND `id` IN (7002172);

-- The Sunderock Geyser: 3040707 -> 600420
UPDATE `achievement_criteria` SET `target_id` = 600420 WHERE `target_id` = 3040707 AND `event_type` = 4 AND `id` IN (7002171);

-- The Ticking Crocodile: 3040107 -> 600474
UPDATE `achievement_criteria` SET `target_id` = 600474 WHERE `target_id` = 3040107 AND `event_type` = 4 AND `id` IN (7000640);

-- These Biscuits are Awfully Hard: 3040406 -> 600647
UPDATE `achievement_criteria` SET `target_id` = 600647 WHERE `target_id` = 3040406 AND `event_type` = 4 AND `id` IN (7000706);

-- They are Coming!: 3040468 -> 600649
UPDATE `achievement_criteria` SET `target_id` = 600649 WHERE `target_id` = 3040468 AND `event_type` = 4 AND `id` IN (7001964);

-- To Dull the Edge: 3040405 -> 600646
UPDATE `achievement_criteria` SET `target_id` = 600646 WHERE `target_id` = 3040405 AND `event_type` = 4 AND `id` IN (7000705);

-- Touchy Feely Flan: 3040310 -> 600466
UPDATE `achievement_criteria` SET `target_id` = 600466 WHERE `target_id` = 3040310 AND `event_type` = 4 AND `id` IN (7000694);

-- Treasure of the Dead: 3040609 -> 600216
UPDATE `achievement_criteria` SET `target_id` = 600216 WHERE `target_id` = 3040609 AND `event_type` = 4 AND `id` IN (7002160);

-- Tudor's Ale: 3040436 -> 600654
UPDATE `achievement_criteria` SET `target_id` = 600654 WHERE `target_id` = 3040436 AND `event_type` = 4 AND `id` IN (7001880);

-- Tudor's Beer: 3040435 -> 600653
UPDATE `achievement_criteria` SET `target_id` = 600653 WHERE `target_id` = 3040435 AND `event_type` = 4 AND `id` IN (7001879);

-- Tudor's Spirits: 3040438 -> 600651
UPDATE `achievement_criteria` SET `target_id` = 600651 WHERE `target_id` = 3040438 AND `event_type` = 4 AND `id` IN (7001882);

-- Tudor's Wine: 3040437 -> 600652
UPDATE `achievement_criteria` SET `target_id` = 600652 WHERE `target_id` = 3040437 AND `event_type` = 4 AND `id` IN (7001881);

-- Tuffein Mushrooms: 3040404 -> 600645
UPDATE `achievement_criteria` SET `target_id` = 600645 WHERE `target_id` = 3040404 AND `event_type` = 4 AND `id` IN (7000704);

-- Unearthed Power: 3040814 -> 600219
UPDATE `achievement_criteria` SET `target_id` = 600219 WHERE `target_id` = 3040814 AND `event_type` = 4 AND `id` IN (7002193);

-- Vermin Elimination: 3040430 -> 600650
UPDATE `achievement_criteria` SET `target_id` = 600650 WHERE `target_id` = 3040430 AND `event_type` = 4 AND `id` IN (7001874);

-- Wanted: Intrepid Explorer: 3039803 -> 600469
UPDATE `achievement_criteria` SET `target_id` = 600469 WHERE `target_id` = 3039803 AND `event_type` = 4 AND `id` IN (7000622);

-- Wanted: Supply Runner: 3039804 -> 600470
UPDATE `achievement_criteria` SET `target_id` = 600470 WHERE `target_id` = 3039804 AND `event_type` = 4 AND `id` IN (7000623);

-- Ways of Combat: 3003690 -> 600563
UPDATE `achievement_criteria` SET `target_id` = 600563 WHERE `target_id` = 3003690 AND `event_type` = 4 AND `id` IN (7000775);

-- Web of Curiosity: 3040610 -> 600603
UPDATE `achievement_criteria` SET `target_id` = 600603 WHERE `target_id` = 3040610 AND `event_type` = 4 AND `id` IN (7002161);

-- Witchlamps: 3040108 -> 600482
UPDATE `achievement_criteria` SET `target_id` = 600482 WHERE `target_id` = 3040108 AND `event_type` = 4 AND `id` IN (7000641);

-- Wood for Carving: 3040602 -> 600580
UPDATE `achievement_criteria` SET `target_id` = 600580 WHERE `target_id` = 3040602 AND `event_type` = 4 AND `id` IN (7002153);

)P0D545_2";
  return s;
}();
