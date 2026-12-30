// Generated 2026-12-30 from utils/sql/20261230_charm_of_lore_task_v629.sql (keep in sync).
inline const std::string kForkCharmOfLoreTaskV629 =
	std::string(R"F05CHARM629(-- v629 (2026-12-30) -- Charm of Lore task 3666 fits the 20-step loader (fork F05).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F05: the fork's
-- Release-NMS-Server/utils/sql/fork/2026_12_17_charm_of_lore_task.sql (fork
-- commits 3041daec6, 4ecc23cf8 and 28666f04a, tip d3b4e7162).
--
-- The release task has 37 Deliver steps, activity 0-36, one per artifact
-- 58715-58750 and 58767, with step = activityid + 1 so only one is open at a
-- time. The zone loader loads 20 activities per task (MAXACTIVITIESPERTASK in
-- common/tasks.h), so the task completed at the 20th artifact and an artifact
-- brought out of order could not be credited.
--
-- This migration reshapes the task:
--   activity 0-18   one artifact each (58715-58733), all open at once (step 1)
--   activity 19     the last 18 artifacts (58734-58750 and 58767) as one
--                   script-counted step (goalmethod 2, goalcount 18)
--   activity 20-36  deleted
-- It then adds the global data bucket nms_fork:charm_of_lore_tasks='grouped',
-- which crescent/#Librarian_Hemfar.pl and global/items/CHRMSerpentSeeker.lua
-- read. Existing character progress on activities 0-18 is kept, and Hemfar's
-- lore_reconcile() credits the rest from the character's artifact ledger the
-- next time the character talks to him or hands him an artifact. Zones load
-- tasks at boot (or #reload tasks).
--
-- Each statement only changes rows that still match the complete release shape
-- and does nothing when the global marker already exists, so it is safe to run
-- again and leaves a locally customised task alone. The manifest check runs
-- the migration only while task 3666 still has its 37-row release shape
-- (activities 0-36 with the release steps/goalmethods/goalcounts/item ids) and
-- the global marker is absent.
--
-- Twin: utils/sql/20261230_charm_of_lore_task_v629.sql (keep in sync).
-- Compiled copy: common/database/fork_charm_of_lore_task_v629.inc
--   (generated from the twin, manifest entry v629).
-- Rollback: utils/sql/20261230_charm_of_lore_task_v629_rollback.sql (manual,
-- restores the release 37-step shape and removes the marker).
-- Scripts: Release-NMS-Quests/crescent/#Librarian_Hemfar.pl,
--   Release-NMS-Quests/global/items/CHRMSerpentSeeker.lua.
--
-- VERIFY is the read-only query at the end. It returns no rows on the target
-- shape and reports unexpected/missing activities or a missing/conflicting
-- marker.
-- ============================================================================

-- Each step's release item id is written out as a string literal. A CAST to
-- CHAR takes the connection's character set (utf8mb4 when world runs
-- database:updates against MariaDB 11), and MariaDB refuses to compare that with
-- the latin1 item_id_list (error 1267, "Illegal mix of collations"), which
-- stopped the whole file. A literal takes the column's character set.
-- Compare the complete release tail, including text and all filters, before touching
-- the task. A prior interrupted run may have opened some steps or grouped number 19.
-- HEX and literals avoid dependence on the MariaDB connection character set.
UPDATE `task_activities`
   SET step = 1,
       goalmethod = CASE WHEN activityid = 19 THEN 2 ELSE goalmethod END,
       goalcount = CASE WHEN activityid = 19 THEN 18 ELSE goalcount END,
       description_override = CASE WHEN activityid = 19 THEN 'Give Hemfar the last eighteen artifacts of the Serpent''s Spine' ELSE description_override END,
       item_id_list = CASE WHEN activityid = 19 THEN '58734|58735|58736|58737|58738|58739|58740|58741|58742|58743|58744|58745|58746|58747|58748|58749|58750|58767' ELSE item_id_list END
 WHERE taskid = 3666 AND activityid <= 19
   AND (SELECT COUNT(*) FROM data_buckets WHERE `key` = 'nms_fork:charm_of_lore_tasks' AND character_id = 0
             AND account_id = 0 AND bot_id = 0 AND npc_id = 0 AND zone_id = 0 AND instance_id = 0) <= 1
   AND NOT EXISTS (SELECT 1 FROM data_buckets WHERE `key` = 'nms_fork:charm_of_lore_tasks' AND character_id = 0
             AND account_id = 0 AND bot_id = 0 AND npc_id = 0 AND zone_id = 0 AND instance_id = 0
             AND (COALESCE(HEX(`value`),'') <> HEX('grouped') OR COALESCE(expires,-1) <> 0))
   AND (SELECT COUNT(*) = 37 AND SUM(CASE WHEN req_activity_id = -1 AND activitytype = 1 AND npc_match_list = '394227'
       AND target_name = '#Librarian_Hemfar' AND item_list = '' AND zones = ''
       AND skill_list = '' AND spell_list = '' AND dz_switch_id = 0 AND min_x = 0 AND min_y = 0 AND min_z = 0
       AND max_x = 0 AND max_y = 0 AND max_z = 0 AND zone_version = -1
       AND optional = 0 AND list_group = 0
       AND (((activityid BETWEEN 0 AND 18 AND goalmethod = 0 AND goalcount = 1
         AND HEX(item_id_list) = HEX(CASE activityid
           WHEN 0 THEN '58715' WHEN 1 THEN '58716' WHEN 2 THEN '58717' WHEN 3 THEN '58718'
           WHEN 4 THEN '58719' WHEN 5 THEN '58720' WHEN 6 THEN '58721' WHEN 7 THEN '58722'
           WHEN 8 THEN '58723' WHEN 9 THEN '58724' WHEN 10 THEN '58725' WHEN 11 THEN '58726'
           WHEN 12 THEN '58727' WHEN 13 THEN '58728' WHEN 14 THEN '58729' WHEN 15 THEN '58730'
           WHEN 16 THEN '58731' WHEN 17 THEN '58732' WHEN 18 THEN '58733' END)) AND step IN (1, activityid + 1))
          OR (activityid = 19 AND step = 20 AND goalmethod = 0 AND goalcount = 1 AND item_id_list = '58734'
         AND HEX(description_override) = HEX('Give Hemfar the Illegible Diary of Lorekeeper Baeldon'))
          OR (activityid = 19 AND step = 1 AND goalmethod = 2 AND goalcount = 18
         AND HEX(description_override) = HEX('Give Hemfar the last eighteen artifacts of the Serpent''s Spine')
         AND item_id_list = '58734|58735|58736|58737|58738|58739|58740|58741|58742|58743|58744|58745|58746|58747|58748|58749|58750|58767')
          OR (activityid BETWEEN 20 AND 36 AND step = activityid + 1 AND goalcount = 1 AND goalmethod = 0
         AND CASE activityid
             WHEN 20 THEN item_id_list = '58735' AND HEX(description_override) = HEX('Give Hemfar the Runed Sash of the Wraithguard')
             WHEN 21 THEN item_id_list = '58736' AND HEX(description_override) = HEX('Give Hemfar the Krithgorian Royal Crest')
             WHEN 22 THEN item_id_list = '58737' AND HEX(description_override) = HEX('Give Hemfar the Lock of Veldyn''s Hair')
             WHEN 23 THEN item_id_list = '58738' AND HEX(description_override) = HEX('Give Hemfar the Elven Child''s Vinewand')
             WHEN 24 THEN item_id_list = '58739' AND HEX(description_override) = HEX('Give Hemfar the Trinket of the Scale')
             WHEN 25 THEN item_id_list = '58740' AND HEX(description_override) = HEX('Give Hemfar the Relicstone Torch')
             WHEN 26 THEN item_id_list = '58741' AND HEX(description_override) = HEX('Give Hemfar the Vergalid Scale')
             WHEN 27 THEN item_id_list = '58742' AND HEX(description_override) = HEX('Give Hemfar the Direwind Totem')
             WHEN 28 THEN item_id_list = '58743' AND HEX(description_override) = HEX('Give Hemfar the Gate Guardian Core')
             WHEN 29 THEN item_id_list = '58744' AND HEX(description_override) = HEX('Give Hemfar Doomfount''s Essence')
             WHEN 30 THEN item_id_list = '58745' AND HEX(description_override) = HEX('Give Hemfar Oblivion''s Dark Core')
             WHEN 31 THEN item_id_list = '58746' AND HEX(description_override) = HEX('Give Hemfar the Ebonheart of Lethar the Black')
             WHEN 32 THEN item_id_list = '58747' AND HEX(description_override) = HEX('Give Hemfar the Elddar Moonlocket')
             WHEN 33 THEN item_id_list = '58748' AND HEX(description_override) = HEX('Give Hemfar Ambersnout''s Snout')
             WHEN 34 THEN item_id_list = '58749' AND HEX(description_override) = HEX('Give Hemfar the Core of the Tyrant')
             WHEN 35 THEN item_id_list = '58750' AND HEX(description_override) = HEX('Give Hemfar the Linguist''s Note')
             WHEN 36 THEN item_id_list = '58767' AND HEX(description_override) = HEX('Give Hemfar the Preserved Hairy Halfling Foot')
             ELSE 0 END))
           THEN 1 ELSE 0 END) = 37
          FROM (SELECT * FROM task_activities WHERE taskid = 3666 LIMIT 38) snapshot_rows);

DELETE FROM task_activities
 WHERE taskid = 3666 AND activityid BETWEEN 20 AND 36
   AND (SELECT COUNT(*) FROM data_buckets WHERE `key` = 'nms_fork:charm_of_lore_tasks' AND character_id = 0
             AND account_id = 0 AND bot_id = 0 AND npc_id = 0 AND zone_id = 0 AND instance_id = 0) <= 1
   AND NOT EXISTS (SELECT 1 FROM data_buckets WHERE `key` = 'nms_fork:charm_of_lore_tasks' AND character_id = 0
             AND account_id = 0 AND bot_id = 0 AND npc_id = 0 AND zone_id = 0 AND instance_id = 0
             AND (COALESCE(HEX(`value`),'') <> HEX('grouped') OR COALESCE(expires,-1) <> 0))
   AND (SELECT COUNT(*) = 37 AND SUM(CASE WHEN req_activity_id = -1 AND activitytype = 1 AND npc_match_list = '394227'
       AND target_name = '#Librarian_Hemfar' AND item_list = '' AND zones = ''
       AND skill_list = '' AND spell_list = '' AND dz_switch_id = 0 AND min_x = 0 AND min_y = 0 AND min_z = 0
       AND max_x = 0 AND max_y = 0 AND max_z = 0 AND zone_version = -1
       AND optional = 0 AND list_group = 0
       AND ((step = 1 AND ((activityid BETWEEN 0 AND 18 AND goalmethod = 0 AND goalcount = 1
         AND HEX(item_id_list) = HEX(CASE activityid
           WHEN 0 THEN '58715' WHEN 1 THEN '58716' WHEN 2 THEN '58717' WHEN 3 THEN '58718'
           WHEN 4 THEN '58719' WHEN 5 THEN '58720' WHEN 6 THEN '58721' WHEN 7 THEN '58722'
           WHEN 8 THEN '58723' WHEN 9 THEN '58724' WHEN 10 THEN '58725' WHEN 11 THEN '58726'
           WHEN 12 THEN '58727' WHEN 13 THEN '58728' WHEN 14 THEN '58729' WHEN 15 THEN '58730'
           WHEN 16 THEN '58731' WHEN 17 THEN '58732' WHEN 18 THEN '58733' END)) OR (activityid = 19 AND step = 1 AND goalmethod = 2 AND goalcount = 18
         AND HEX(description_override) = HEX('Give Hemfar the last eighteen artifacts of the Serpent''s Spine')
         AND item_id_list = '58734|58735|58736|58737|58738|58739|58740|58741|58742|58743|58744|58745|58746|58747|58748|58749|58750|58767'))) OR (activityid BETWEEN 20 AND 36 AND step = activityid + 1 AND goalcount = 1 AND goalmethod = 0
         AND CASE activityid
             WHEN 20 THEN item_id_list = '58735' AND HEX(description_override) = HEX('Give Hemfar the Runed Sash of the Wraithguard')
             WHEN 21 THEN item_id_list = '58736' AND HEX(description_override) = HEX('Give Hemfar the Krithgorian Royal Crest')
             WHEN 22 THEN item_id_list = '58737' AND HEX(description_override) = HEX('Give Hemfar the Lock of Veldyn''s Hair')
             WHEN 23 THEN item_id_list = '58738' AND HEX(description_override) = HEX('Give Hemfar the Elven Child''s Vinewand')
             WHEN 24 THEN item_id_list = '58739' AND HEX(description_override) = HEX('Give Hemfar the Trinket of the Scale')
             WHEN 25 THEN item_id_list = '58740' AND HEX(description_override) = HEX('Give Hemfar the Relicstone Torch')
             WHEN 26 THEN item_id_list = '58741' AND HEX(description_override) = HEX('Give Hemfar the Vergalid Scale')
             WHEN 27 THEN item_id_list = '58742' AND HEX(description_override) = HEX('Give Hemfar the Direwind Totem')
             WHEN 28 THEN item_id_list = '58743' AND HEX(description_override) = HEX('Give Hemfar the Gate Guardian Core')
             WHEN 29 THEN item_id_list = '58744' AND HEX(description_override) = HEX('Give Hemfar Doomfount''s Essence')
             WHEN 30 THEN item_id_list = '58745' AND HEX(description_override) = HEX('Give Hemfar Oblivion''s Dark Core')
             WHEN 31 THEN item_id_list = '58746' AND HEX(description_override) = HEX('Give Hemfar the Ebonheart of Lethar the Black')
             WHEN 32 THEN item_id_list = '58747' AND HEX(description_override) = HEX('Give Hemfar the Elddar Moonlocket')
             WHEN 33 THEN item_id_list = '58748' AND HEX(description_override) = HEX('Give Hem)F05CHARM629") +
		R"F05CHARM629(far Ambersnout''s Snout')
             WHEN 34 THEN item_id_list = '58749' AND HEX(description_override) = HEX('Give Hemfar the Core of the Tyrant')
             WHEN 35 THEN item_id_list = '58750' AND HEX(description_override) = HEX('Give Hemfar the Linguist''s Note')
             WHEN 36 THEN item_id_list = '58767' AND HEX(description_override) = HEX('Give Hemfar the Preserved Hairy Halfling Foot')
             ELSE 0 END))
           THEN 1 ELSE 0 END) = 37
          FROM (SELECT * FROM task_activities WHERE taskid = 3666 LIMIT 38) snapshot_rows);

-- Publish the global marker only after the complete target layout exists.
INSERT INTO data_buckets (`key`, `value`, expires)
SELECT 'nms_fork:charm_of_lore_tasks', 'grouped', 0 FROM DUAL
 WHERE NOT EXISTS (SELECT 1 FROM data_buckets WHERE `key` = 'nms_fork:charm_of_lore_tasks' AND character_id = 0
             AND account_id = 0 AND bot_id = 0 AND npc_id = 0 AND zone_id = 0 AND instance_id = 0)
   AND (SELECT COUNT(*) = 20 AND SUM(CASE WHEN req_activity_id = -1 AND activitytype = 1 AND npc_match_list = '394227'
       AND target_name = '#Librarian_Hemfar' AND item_list = '' AND zones = ''
       AND skill_list = '' AND spell_list = '' AND dz_switch_id = 0 AND min_x = 0 AND min_y = 0 AND min_z = 0
       AND max_x = 0 AND max_y = 0 AND max_z = 0 AND zone_version = -1
       AND optional = 0 AND list_group = 0
       AND step = 1 AND ((activityid BETWEEN 0 AND 18 AND goalmethod = 0 AND goalcount = 1
         AND HEX(item_id_list) = HEX(CASE activityid
           WHEN 0 THEN '58715' WHEN 1 THEN '58716' WHEN 2 THEN '58717' WHEN 3 THEN '58718'
           WHEN 4 THEN '58719' WHEN 5 THEN '58720' WHEN 6 THEN '58721' WHEN 7 THEN '58722'
           WHEN 8 THEN '58723' WHEN 9 THEN '58724' WHEN 10 THEN '58725' WHEN 11 THEN '58726'
           WHEN 12 THEN '58727' WHEN 13 THEN '58728' WHEN 14 THEN '58729' WHEN 15 THEN '58730'
           WHEN 16 THEN '58731' WHEN 17 THEN '58732' WHEN 18 THEN '58733' END)) OR (activityid = 19 AND step = 1 AND goalmethod = 2 AND goalcount = 18
         AND HEX(description_override) = HEX('Give Hemfar the last eighteen artifacts of the Serpent''s Spine')
         AND item_id_list = '58734|58735|58736|58737|58738|58739|58740|58741|58742|58743|58744|58745|58746|58747|58748|58749|58750|58767'))
           THEN 1 ELSE 0 END) = 20
          FROM (SELECT * FROM task_activities WHERE taskid = 3666 LIMIT 21) snapshot_rows);

-- VERIFY (read-only): missing steps and non-global markers also require attention.
SELECT 'F05 Charm of Lore unexpected activity' AS `check`, activityid, step, goalmethod, goalcount
  FROM task_activities
 WHERE taskid = 3666 AND COALESCE((req_activity_id = -1 AND activitytype = 1 AND npc_match_list = '394227'
       AND target_name = '#Librarian_Hemfar' AND item_list = '' AND zones = ''
       AND skill_list = '' AND spell_list = '' AND dz_switch_id = 0 AND min_x = 0 AND min_y = 0 AND min_z = 0
       AND max_x = 0 AND max_y = 0 AND max_z = 0 AND zone_version = -1
       AND optional = 0 AND list_group = 0 AND step = 1 AND ((activityid BETWEEN 0 AND 18 AND goalmethod = 0 AND goalcount = 1
         AND HEX(item_id_list) = HEX(CASE activityid
           WHEN 0 THEN '58715' WHEN 1 THEN '58716' WHEN 2 THEN '58717' WHEN 3 THEN '58718'
           WHEN 4 THEN '58719' WHEN 5 THEN '58720' WHEN 6 THEN '58721' WHEN 7 THEN '58722'
           WHEN 8 THEN '58723' WHEN 9 THEN '58724' WHEN 10 THEN '58725' WHEN 11 THEN '58726'
           WHEN 12 THEN '58727' WHEN 13 THEN '58728' WHEN 14 THEN '58729' WHEN 15 THEN '58730'
           WHEN 16 THEN '58731' WHEN 17 THEN '58732' WHEN 18 THEN '58733' END)) OR (activityid = 19 AND step = 1 AND goalmethod = 2 AND goalcount = 18
         AND HEX(description_override) = HEX('Give Hemfar the last eighteen artifacts of the Serpent''s Spine')
         AND item_id_list = '58734|58735|58736|58737|58738|58739|58740|58741|58742|58743|58744|58745|58746|58747|58748|58749|58750|58767'))),0) = 0
UNION ALL
SELECT 'F05 missing activity', expected.id, NULL, NULL, NULL FROM (SELECT 0 AS id UNION ALL SELECT 1 UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4
        UNION ALL SELECT 5 UNION ALL SELECT 6 UNION ALL SELECT 7 UNION ALL SELECT 8 UNION ALL SELECT 9
        UNION ALL SELECT 10 UNION ALL SELECT 11 UNION ALL SELECT 12 UNION ALL SELECT 13 UNION ALL SELECT 14
        UNION ALL SELECT 15 UNION ALL SELECT 16 UNION ALL SELECT 17 UNION ALL SELECT 18 UNION ALL SELECT 19) expected
 LEFT JOIN task_activities a ON a.taskid = 3666 AND a.activityid = expected.id WHERE a.taskid IS NULL
UNION ALL
SELECT 'F05 flag missing or conflicting', NULL, NULL, NULL, NULL FROM DUAL
 WHERE (SELECT COUNT(*) FROM data_buckets WHERE `key` = 'nms_fork:charm_of_lore_tasks' AND character_id = 0
             AND account_id = 0 AND bot_id = 0 AND npc_id = 0 AND zone_id = 0 AND instance_id = 0) <> 1
    OR NOT EXISTS (SELECT 1 FROM data_buckets WHERE `key` = 'nms_fork:charm_of_lore_tasks' AND character_id = 0
             AND account_id = 0 AND bot_id = 0 AND npc_id = 0 AND zone_id = 0 AND instance_id = 0 AND HEX(`value`) = HEX('grouped') AND expires = 0);
)F05CHARM629";
