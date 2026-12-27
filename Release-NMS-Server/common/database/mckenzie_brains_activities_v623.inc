// Generated 2026-12-27 from utils/sql/20261227_mckenzie_brains_activities_v623.sql (keep in sync).
inline const std::string kMckenzieBrainsActivitiesV623 = R"NMS623(-- v623 (2026-12-27) -- Old Man McKenzie's Brains! task 800009 activity fix.
-- Twin of the manifest v623 entry (common/database/database_update_manifest_custom.cpp).
-- The v622 task led with an explore objective inside the Kithicor-gate zone-in
-- box. Because every Brains activity shares step 0, the task system runs in
-- sequential mode: only activity 0 is Active until it completes, and the
-- seven kill counters (activities 1-7) stayed Hidden. Any player who was moved
-- into the instance (or teleported past the zone-in) could finish the whole
-- gauntlet and never receive task credit.
--
-- v623 replaces the eight activities with seven sequential kill activities in
-- district order: citizens 20, deputies 20, chemists 20, patrons 17, champion 1,
-- mayor 1, sheriff 1. As each district's counter completes the next unlocks;
-- the task completes when Sheriff Roglio falls. The controller's own census is
-- still the win authority and the Brew/AA reward is still granted by the
-- controller. Idempotent: delete-and-reinsert of task_activities only.
-- Rollback: utils/sql/20261227_mckenzie_brains_activities_v623_rollback.sql

DELETE FROM task_activities WHERE taskid = 800009;
INSERT INTO task_activities
	(taskid,activityid,req_activity_id,step,activitytype,target_name,goalmethod,goalcount,description_override,npc_match_list,item_id_list,item_list,dz_switch_id,min_x,min_y,min_z,max_x,max_y,max_z,skill_list,spell_list,zones,zone_version,optional,list_group)
VALUES
	(800009, 0, -1, 0, 2, 'the brainwashed citizens', 1, 20, 'Infect 20 Rivervale citizens.', '1520002021', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 1, -1, 0, 2, 'the militia watch', 1, 20, 'Infect 20 militia deputies.', '1520002022', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 2, -1, 0, 2, 'the militia chemists', 1, 20, 'Infect 20 militia chemists.', '1520002023', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 3, -1, 0, 2, 'the Fool''s Gold patrons', 1, 17, 'Infect 17 Fool''s Gold patrons.', '1520002024', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 4, -1, 0, 2, 'the Fedora Champion', 1, 1, 'Put down the Fedora Champion.', '1520002025', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 5, -1, 0, 2, 'Mayor Gubbin', 1, 1, 'Infect Mayor Gubbin.', '1520002026', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 6, -1, 0, 2, 'Sheriff Roglio', 1, 1, 'Put down Sheriff Roglio.', '1520002027', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0);

-- verification
SELECT 'activities' k, COUNT(*) c FROM task_activities WHERE taskid = 800009
UNION ALL SELECT 'kills', COUNT(*) FROM task_activities WHERE taskid = 800009 AND activitytype = 2
UNION ALL SELECT 'goal_total', SUM(goalcount) FROM task_activities WHERE taskid = 800009;
)NMS623";
