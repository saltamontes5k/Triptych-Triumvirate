// Generated 2026-12-26 from utils/sql/20261226_fork_utenka_trial_v617.sql (keep in sync).
inline const std::string kForkUtenkaTrialV617 = R"RF617(-- v617 (2026-12-26) -- Utenka trial task 600272 opens again (fork F23 follow-up).
--
-- Ported from Russianranger/Triptych-Triumvirate fork commit bf89a88ed.
-- The numeric Crescent Reach giver 394015 explicitly offers task 600272, but
-- activity 0 required itself and both activities pointed at zone 55. Open
-- the task only when its two activities still have the preserved shape: the
-- kill step (10 training dummies) and the hail back to 394015 in zone 394.

UPDATE task_activities
   SET req_activity_id = CASE WHEN activityid=0 THEN -1 ELSE 0 END, zones='394'
 WHERE taskid=600272 AND activityid IN (0,1)
   AND (zones='55' OR (activityid=0 AND req_activity_id=0))
   AND (SELECT COUNT(*)=2 AND SUM(CASE WHEN goalmethod=1 AND optional=0
          AND zone_version=0 AND zones IN ('55','394') AND item_id_list=''
          AND ((activityid=0 AND req_activity_id IN (-1,0) AND step=1 AND activitytype=2
                AND npc_match_list='a_training_dummy' AND goalcount=10)
            OR (activityid=1 AND req_activity_id=0 AND step=2 AND activitytype=4
                AND npc_match_list='394015' AND goalcount=1))
          THEN 1 ELSE 0 END)=2
        FROM (SELECT * FROM task_activities WHERE taskid=600272 LIMIT 3) pair_rows);

-- VERIFY (read-only): include missing, unexpected and customized activities.
SELECT 'Utenka missing or changed objective' AS `check`, 600272 AS taskid, i.id AS activityid,
       a.req_activity_id, a.zones, a.npc_match_list, a.goalcount
  FROM (SELECT 0 AS id UNION ALL SELECT 1) i
  LEFT JOIN task_activities a ON a.taskid=600272 AND a.activityid=i.id
 WHERE COALESCE(a.goalmethod=1 AND a.optional=0 AND a.zone_version=0 AND a.zones='394'
       AND a.item_id_list='' AND
       ((i.id=0 AND a.req_activity_id=-1 AND a.step=1 AND a.activitytype=2
           AND a.npc_match_list='a_training_dummy' AND a.goalcount=10)
        OR (i.id=1 AND a.req_activity_id=0 AND a.step=2 AND a.activitytype=4
           AND a.npc_match_list='394015' AND a.goalcount=1)),0)=0
 UNION ALL
SELECT 'Utenka unexpected objective', taskid, activityid, req_activity_id, zones, npc_match_list, goalcount
  FROM task_activities WHERE taskid=600272 AND activityid NOT IN (0,1);
)RF617";
