// Generated 2026-12-26 from utils/sql/20261226_fork_loping_vrald_task_v619.sql (keep in sync).
inline const std::string kForkLopingVraldTaskV619 = R"RF619(-- v619 (2026-12-26) -- Vrald's Lost Brother (task 302000) ends on its hand-in (fork F115).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F115 (fork commit
-- 633dc6da8; guards hardened in 28666f04a). Task 302000 has 21 activities
-- but the zone loader keeps 0-19, so Wegar's Last Words being looted
-- (activity 19) completed the task and the hand-in to Vrald (activity 20)
-- never existed. Rewrite activity 19 as the hand-in to Vrald 443155 and
-- delete activity 20; each statement runs only on the complete release
-- shape. Zones load tasks at boot (or #reload tasks).

UPDATE `task_activities`
   SET activitytype = 1, target_name = 'Vrald', npc_match_list = '443155',
       description_override = 'Deliver 1 Wegar''s Last Words to Vrald'
 WHERE taskid = 302000 AND activityid = 19 AND req_activity_id = -1 AND step = activityid + 1 AND goalmethod = 0 AND goalcount = 1
       AND item_id_list = '36636' AND item_list = 'Wegar''s Last Words' AND zones = '443'
       AND skill_list = '-1' AND spell_list = '0' AND dz_switch_id = 0 AND min_x = 0 AND min_y = 0 AND min_z = 0
       AND max_x = 0 AND max_y = 0 AND max_z = 0 AND zone_version = -1
       AND optional = 0 AND list_group = 0
   AND activitytype = 3 AND target_name = '' AND npc_match_list = ''
   AND HEX(description_override) = HEX('Loot 1 Wegar''s Last Words')
   AND (SELECT COUNT(*) = 21 AND SUM(CASE WHEN activityid BETWEEN 0 AND 18 OR (activityid = 20 AND req_activity_id = -1 AND step = activityid + 1 AND goalmethod = 0 AND goalcount = 1
       AND item_id_list = '36636' AND item_list = 'Wegar''s Last Words' AND zones = '443'
       AND skill_list = '-1' AND spell_list = '0' AND dz_switch_id = 0 AND min_x = 0 AND min_y = 0 AND min_z = 0
       AND max_x = 0 AND max_y = 0 AND max_z = 0 AND zone_version = -1
       AND optional = 0 AND list_group = 0 AND activitytype = 1 AND HEX(target_name) = HEX('Vrald') AND npc_match_list = '443155'
       AND HEX(description_override) = HEX('Deliver 1 Wegar''s Last Words to Vrald')) OR activityid = 19
           THEN 1 ELSE 0 END) = 21
          FROM (SELECT * FROM task_activities WHERE taskid = 302000 LIMIT 22) snapshot_rows);

DELETE FROM task_activities
 WHERE taskid = 302000 AND activityid = 20 AND req_activity_id = -1 AND step = activityid + 1 AND goalmethod = 0 AND goalcount = 1
       AND item_id_list = '36636' AND item_list = 'Wegar''s Last Words' AND zones = '443'
       AND skill_list = '-1' AND spell_list = '0' AND dz_switch_id = 0 AND min_x = 0 AND min_y = 0 AND min_z = 0
       AND max_x = 0 AND max_y = 0 AND max_z = 0 AND zone_version = -1
       AND optional = 0 AND list_group = 0 AND activitytype = 1 AND HEX(target_name) = HEX('Vrald') AND npc_match_list = '443155'
       AND HEX(description_override) = HEX('Deliver 1 Wegar''s Last Words to Vrald')
   AND (SELECT COUNT(*) = 21 AND SUM(CASE WHEN activityid BETWEEN 0 AND 18 OR (activityid IN (19,20) AND req_activity_id = -1 AND step = activityid + 1 AND goalmethod = 0 AND goalcount = 1
       AND item_id_list = '36636' AND item_list = 'Wegar''s Last Words' AND zones = '443'
       AND skill_list = '-1' AND spell_list = '0' AND dz_switch_id = 0 AND min_x = 0 AND min_y = 0 AND min_z = 0
       AND max_x = 0 AND max_y = 0 AND max_z = 0 AND zone_version = -1
       AND optional = 0 AND list_group = 0 AND activitytype = 1 AND HEX(target_name) = HEX('Vrald') AND npc_match_list = '443155'
       AND HEX(description_override) = HEX('Deliver 1 Wegar''s Last Words to Vrald'))
           THEN 1 ELSE 0 END) = 21
          FROM (SELECT * FROM task_activities WHERE taskid = 302000 LIMIT 22) snapshot_rows);

-- VERIFY (read-only): missing and altered steps as well as surplus steps.
SELECT 'F115 task 302000 last step' AS `check`, taskid, activityid, activitytype, npc_match_list
  FROM task_activities
 WHERE taskid = 302000 AND (activityid >= 20 OR
       (activityid = 19 AND COALESCE((req_activity_id = -1 AND step = activityid + 1 AND goalmethod = 0 AND goalcount = 1
       AND item_id_list = '36636' AND item_list = 'Wegar''s Last Words' AND zones = '443'
       AND skill_list = '-1' AND spell_list = '0' AND dz_switch_id = 0 AND min_x = 0 AND min_y = 0 AND min_z = 0
       AND max_x = 0 AND max_y = 0 AND max_z = 0 AND zone_version = -1
       AND optional = 0 AND list_group = 0 AND activitytype = 1 AND HEX(target_name) = HEX('Vrald') AND npc_match_list = '443155'
       AND HEX(description_override) = HEX('Deliver 1 Wegar''s Last Words to Vrald')),0) = 0))
UNION ALL
SELECT 'F115 missing activity', 302000, expected.id, NULL, NULL FROM (SELECT 0 AS id UNION ALL SELECT 1 UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4
        UNION ALL SELECT 5 UNION ALL SELECT 6 UNION ALL SELECT 7 UNION ALL SELECT 8 UNION ALL SELECT 9
        UNION ALL SELECT 10 UNION ALL SELECT 11 UNION ALL SELECT 12 UNION ALL SELECT 13 UNION ALL SELECT 14
        UNION ALL SELECT 15 UNION ALL SELECT 16 UNION ALL SELECT 17 UNION ALL SELECT 18 UNION ALL SELECT 19) expected
 LEFT JOIN task_activities a ON a.taskid=302000 AND a.activityid=expected.id WHERE a.taskid IS NULL;
)RF619";
