// Generated 2026-12-25 from utils/sql/20261225_seasonal_questline_fixes_v608.sql (keep in sync).
inline const std::string kSeasonalQuestlineFixesV608 = R"SEASONAL608(
-- v608 (2026-12-25) -- Seasonal questline repairs from the OpenEQ probe audit.
--
-- Tasks that could not load or complete:
--   * 612004 A Gift for Tinam had activity ids 5..10; TaskManager requires 0..N.
--     Renumber to 0..5; the butcher/baker scripts were renumbered in the same pass.
--   * All 34 custom seasonal tasks used TaskType::Task (0), whose single active-slot
--     cap deadlocked Erollisi's overlapping quests and 620013/620014. They become
--     Quest (2), the 19-slot type the legacy holiday tasks already use.
--   * 620012 Haunted Cave kill objectives were activitytype None (0); make them
--     Kill (2) with the two crescent NPC ids (1500200033 / 1500200034).
--   * 620015 Terror of Illis Taberish: the 32 named skinwalker ids (1500200040-71)
--     were not populated; set them and make activity 0 a Kill objective (goal 4).
--
-- Spawn fixes (all from the server collision map):
--   45020039-41 crescent Haunted Cave ghosts/shadows -> floor heights/valid floor;
--   144735/144741/144748 beastdomain harrowed goblin z 200/189/149 -> 245.44;
--   45020090-91 gfaydark Skinwalker + Elder: the 4440..4455 pocket is outside the
--     client map and has no server collision. Relocate to the flat safe-point area;
--     their quest scripts' scripted fake/elder points moved with them.
--   45020045-47 kithicor Cathil/A_Silly_Puppet/controller z 97 -> map floor;
--   76544 poknowledge #An_Easter_Bunny (0,0,0) -> main bank floor (-129).
--
-- spawn2_disabled had disabled all 23 frostfell-flagged goblin/Santug helper
-- spawns for instance 0 (global): re-enable them (disabled=0).
--
-- 3001002 Dreadful Mushroom: add the Shadowrest grave ground spawn so the
--   Witch's Wishes chain (brew -> grave -> mushroom -> Cikdew) has its source.
--
-- Quest scripts changed in lockstep (Release-NMS-Quests staging + runtime):
--   butcher/{Morky,Firin_McYorth,Hagbletha,Horgram,Ebenizer_Sprooket}.lua,
--   poknowledge/202405.lua, greatdivide/1500101004.lua, poknowledge/202403.lua,
--   poknowledge/202403.lua, beastdomain/728102.lua (new), global/spells/32782.pl
--   (new), kithicor/a_dressed-up_halfling.pl, kithicor/Barsin_the_Bone_Collector.pl,
--   qey2hh1/Rongol.lua+.pl, southkarana/Cikdew.pl, feerrott/Mugu.pl,
--   shadowrest/player.lua (new), gfaydark/1500200076-78.pl (renamed from
--   a_revealed_skinwalker1-3.pl), gfaydark/Skinwalker.pl,
--   kithicor/#Void_Defense_Controller.pl, and the 500219 assignment removals.
--
-- Twin: utils/sql/20261225_seasonal_questline_fixes_v608.sql (keep in sync).
-- Rollback: utils/sql/20261225_seasonal_questline_fixes_v608_rollback.sql.

-- 612004: activities 5..10 -> 0..5 (primary key order preserved; no collisions).
UPDATE `task_activities` SET `activityid` = `activityid` - 5
 WHERE `taskid` = 612004 AND `activityid` BETWEEN 5 AND 10;

-- 34 custom seasonal tasks: single Task slot -> Quest (19 slots).
UPDATE `tasks` SET `type` = 2
 WHERE `type` = 0 AND `id` BETWEEN 610000 AND 620999;

-- 620012: Kill objectives for the Ghost (1) and the two Shadows (goal 2).
UPDATE `task_activities` SET `activitytype` = 2, `npc_match_list` = '1500200033'
 WHERE `taskid` = 620012 AND `activityid` = 0;
UPDATE `task_activities` SET `activitytype` = 2, `npc_match_list` = '1500200034'
 WHERE `taskid` = 620012 AND `activityid` = 1;

-- 620015: restore the 32 named-skinwalker kill ids and make activity 0 a kill objective.
UPDATE `task_activities`
 SET `activitytype` = 2, `npc_match_list` = '1500200040|1500200041|1500200042|1500200043|1500200044|1500200045|1500200046|1500200047|1500200048|1500200049|1500200050|1500200051|1500200052|1500200053|1500200054|1500200055|1500200056|1500200057|1500200058|1500200059|1500200060|1500200061|1500200062|1500200063|1500200064|1500200065|1500200066|1500200067|1500200068|1500200069|1500200070|1500200071'
 WHERE `taskid` = 620015 AND `activityid` = 0;

-- Haunted Cave: place the ghosts on the crescent lower floor (was MISSING_FLOOR).
UPDATE `spawn2` SET `z` = -67.9 WHERE `id` = 45020039;
UPDATE `spawn2` SET `x` = -2380, `y` = 620, `z` = -68.1 WHERE `id` = 45020040;
UPDATE `spawn2` SET `x` = -2380, `y` = 640, `z` = -73.3 WHERE `id` = 45020041;

-- 612010: the three Beasts' Domain goblin spawns were 45-96u below the floor (245.44).
UPDATE `spawn2` SET `z` = 245.44 WHERE `id` IN (144735, 144741, 144748);

-- 620016: the gfaydark world's-rim pocket is outside the client map; relocate to the
-- flat area at the gfaydark safe point (all at map floor -3.84).
UPDATE `spawn2` SET `x` = 10, `y` = -20, `z` = -3.84 WHERE `id` = 45020090;
UPDATE `spawn2` SET `x` = 20, `y` = -30, `z` = -3.84 WHERE `id` = 45020091;

-- 620017: put Cathil, A_Silly_Puppet and the controller on the kithicor map floor.
UPDATE `spawn2` SET `z` = 114.39 WHERE `id` = 45020045;
UPDATE `spawn2` SET `z` = 117.33 WHERE `id` = 45020046;
UPDATE `spawn2` SET `z` = 110.95 WHERE `id` = 45020047;

-- Easter: #An_Easter_Bunny at (0,0,0) was 156.9u above the main-bank floor.
UPDATE `spawn2` SET `x` = 350, `y` = 320, `z` = -129 WHERE `id` = 76544;

-- spawn2_disabled blocked every frostfell-flagged goblin and helper globally.
UPDATE `spawn2_disabled` d
  JOIN `spawn2` s ON s.`id` = d.`spawn2_id`
   SET d.`disabled` = 0
 WHERE d.`disabled` = 1 AND d.`instance_id` = 0 AND FIND_IN_SET('frostfell', s.`content_flags`) > 0;

-- 620011: the Dreadful Mushroom had no source. Place it on the Shadowrest grave
-- (third headstone southeast, around /way -59,-170 = x -170, y -59 in DB coords);
-- shadowrest/player.lua advances activity 5 on zone-in and activity 6 on the click.
DELETE FROM `ground_spawns` WHERE `zoneid` = 187 AND `item` = 3001002;
INSERT INTO `ground_spawns`
  (`zoneid`,`version`,`max_x`,`min_x`,`max_y`,`min_y`,`max_z`,`heading`,`name`,`item`,
   `max_allowed`,`comment`,`respawn_timer`,`fix_z`,`min_expansion`,`max_expansion`,
   `content_flags`,`content_flags_disabled`)
VALUES
  (187, 0, -165, -172, -56, -61, -14, 0, '', 3001002,
   1, 'Dreadful Mushroom - The Witch''s Wishes grave', 300, 1, -1, -1,
   'peq_halloween', '');

-- 620016: the encounter moved from the off-map east pocket to the gfaydark safe
-- point. Retarget the objective text so it no longer points at the old spot.
UPDATE `task_activities` SET `description_override` = 'Find and hail the Skinwalker now hiding near the Greater Faydark safe point.'
 WHERE `taskid` = 620016 AND `activityid` = 0;
UPDATE `tasks` SET `description` = 'Enter the hiding spot near the Greater Faydark safe point and root out the true Skinwalker.'
 WHERE `id` = 620016;
)SEASONAL608";
