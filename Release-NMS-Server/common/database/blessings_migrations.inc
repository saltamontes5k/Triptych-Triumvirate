// Blessing favor-chain migrations (EQS deity blessings).
// Included by database_update_manifest_custom.cpp; each entry is wired below.
#ifndef EQS_BLESSINGS_MIGRATIONS_INC
#define EQS_BLESSINGS_MIGRATIONS_INC

inline const std::string kBlessingsMigrationV522 = [] {
  std::string s;
  s += R"BLESSV522(
-- v522: blessing favor chains — explore-element repair and Commonlands zone fix.
--
-- 1) The Karana/Solusek/Tunare explore activities were authored with a single
--    space in npc_match_list. ClientTaskState::CanUpdate treats any non-empty
--    match list as an NPC requirement, so every explore element silently failed
--    that filter and HasExploreTask() stayed false (the proximity path was
--    disabled entirely). Blank the field where it is exactly one space.
-- 2) The Solusek "bonfire of the Commonlands" and Cazic-Thule's "Agar Treebs"
--    are East Commonlands content; they were authored against zone 408, which
--    is not enterable on this server (the zone hands players to ecommons
--    immediately). Point both activity rows at ecommons (22) and move Agar's
--    spawn point with them.
-- Idempotent: every statement is a guarded UPDATE.
UPDATE task_activities SET npc_match_list = ''
  WHERE taskid IN (700154, 700208, 700226) AND HEX(npc_match_list) = '20';
UPDATE task_activities SET zones = '22'
  WHERE (taskid = 700208 AND activityid = 4) OR (taskid = 700118 AND activityid = 4);
UPDATE spawn2 SET zone = 'ecommons'
  WHERE spawngroupID = 5004270 AND zone = 'commonlands';
)BLESSV522";
  return s;
}();

#endif // EQS_BLESSINGS_MIGRATIONS_INC
