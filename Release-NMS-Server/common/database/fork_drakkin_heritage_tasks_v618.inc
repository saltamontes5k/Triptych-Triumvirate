// Generated 2026-12-26 from utils/sql/20261226_fork_drakkin_heritage_tasks_v618.sql (keep in sync).
inline const std::string kForkDrakkinHeritageTasksV618 = R"RF618(-- v618 (2026-12-26) -- Drakkin heritage trophy tasks open (fork F122/F125).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fixes F122/F125 (fork
-- commits 264e4936c, a9fc17804). Tasks 600260-600271 (Breath of <lineage> XIV
-- and XV for the six dragon ancestors) had activity 0 requiring itself and
-- internal zone numbers 425/421/55 instead of the live zones 404 (Vergalid
-- Mines), 401 (Valdeholm) and 394 (Crescent Reach). Each pair is checked as
-- a unit before changing it; local edits or missing rows are left alone and
-- listed by the verification query.

UPDATE task_activities
   SET req_activity_id = CASE WHEN activityid = 0 THEN -1 ELSE 0 END,
       zones = CASE WHEN activityid = 1 THEN '394' WHEN taskid % 2 = 0 THEN '404' ELSE '401' END
 WHERE taskid IN (
    SELECT tid FROM (
        SELECT e.tid FROM (
        SELECT 600260 AS tid, '394075' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600261 AS tid, '394075' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        UNION ALL SELECT 600262 AS tid, '394080' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600263 AS tid, '394080' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        UNION ALL SELECT 600264 AS tid, '394201' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600265 AS tid, '394201' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        UNION ALL SELECT 600266 AS tid, '394118' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600267 AS tid, '394118' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        UNION ALL SELECT 600268 AS tid, '394261' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600269 AS tid, '394261' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        UNION ALL SELECT 600270 AS tid, '394258' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600271 AS tid, '394258' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        ) e
        JOIN task_activities a ON a.taskid = e.tid AND a.activityid = 0
        JOIN task_activities b ON b.taskid = e.tid AND b.activityid = 1
        LEFT JOIN task_activities extra ON extra.taskid = e.tid AND extra.activityid NOT IN (0,1)
        WHERE extra.taskid IS NULL
          AND a.goalmethod = 1 AND a.goalcount = 1 AND a.zone_version = 0 AND a.optional = 0
          AND a.step = 1 AND a.activitytype = 3 AND a.npc_match_list = e.mob AND a.item_id_list = e.item
          AND b.goalmethod = 1 AND b.goalcount = 1 AND b.zone_version = 0 AND b.optional = 0
          AND b.step = 2 AND b.activitytype = 1 AND b.npc_match_list = e.giver AND b.item_id_list = e.item
          AND a.req_activity_id IN (-1,0) AND a.zones IN (e.src, e.dst)
          AND b.req_activity_id = 0 AND b.zones IN ('55','394')
        GROUP BY e.tid
    ) ready
 )
 AND activityid IN (0,1)
 AND (req_activity_id <> CASE WHEN activityid = 0 THEN -1 ELSE 0 END
      OR zones <> CASE WHEN activityid = 1 THEN '394' WHEN taskid % 2 = 0 THEN '404' ELSE '401' END);

-- VERIFY (read-only): include absent prerequisites, local edits and extra rows.
SELECT 'F122 missing or conflicting trophy objective' AS `check`, e.tid AS taskid,
       i.aid AS activityid, a.req_activity_id, a.zones, a.npc_match_list, a.item_id_list
  FROM (
        SELECT 600260 AS tid, '394075' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600261 AS tid, '394075' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        UNION ALL SELECT 600262 AS tid, '394080' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600263 AS tid, '394080' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        UNION ALL SELECT 600264 AS tid, '394201' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600265 AS tid, '394201' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        UNION ALL SELECT 600266 AS tid, '394118' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600267 AS tid, '394118' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        UNION ALL SELECT 600268 AS tid, '394261' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600269 AS tid, '394261' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
        UNION ALL SELECT 600270 AS tid, '394258' AS giver, 'Velosk' AS mob, '64103' AS item, '425' AS src, '404' AS dst
        UNION ALL SELECT 600271 AS tid, '394258' AS giver, 'Kellet' AS mob, '64104' AS item, '421' AS src, '401' AS dst
  ) e
 CROSS JOIN (SELECT 0 AS aid UNION ALL SELECT 1) i
 LEFT JOIN task_activities a ON a.taskid = e.tid AND a.activityid = i.aid
 WHERE COALESCE((i.aid = 0 AND a.req_activity_id = -1 AND a.zones = e.dst
          AND a.goalmethod = 1 AND a.goalcount = 1 AND a.zone_version = 0 AND a.optional = 0
          AND a.step = 1 AND a.activitytype = 3 AND a.npc_match_list = e.mob AND a.item_id_list = e.item)
       OR (i.aid = 1 AND a.req_activity_id = 0 AND a.zones = '394'
          AND a.goalmethod = 1 AND a.goalcount = 1 AND a.zone_version = 0 AND a.optional = 0
          AND a.step = 2 AND a.activitytype = 1 AND a.npc_match_list = e.giver AND a.item_id_list = e.item), 0) = 0
 UNION ALL
SELECT 'F122 unexpected objective', taskid, activityid, req_activity_id, zones, npc_match_list, item_id_list
  FROM task_activities WHERE taskid BETWEEN 600260 AND 600271 AND activityid NOT IN (0,1);
)RF618";
