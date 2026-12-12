// Generated 2026-12-12 from utils/sql/20261212_collections_rewards_v551.sql (keep in sync).
inline const std::string kCollectionsRewardsV551 = [] {
  std::string s;
  s += R"CR551_0(-- v551 (2026-12-12) -- Phase 1 follow-up: achievement XP for the 26 enabled
-- RoF2 collection sets.
--
-- v546 enabled 26 collection sets but deliberately imported none of the upstream
-- reward bindings, so completing them paid nothing. This batch wires the upstream
-- automatic achievement rewards for the 24 enabled sets that carry one (2000752
-- and 2020752 have no upstream reward at all).
--
-- Source: nightstalker6669/EQEmu-Database migrations/rof2-may-collections/
-- 30-MAY-COLLECTIONS-PROGRESSION-AND-REWARDS.sql (titles/rewards/
-- reward_source_entries). Values are copied exactly; ids stay traceable.
-- Achievements with has_reward=1 auto-grant reward_source_entries (source_type=1)
-- on completion via the zone reward catalog automatic lane, so no reward_sets or
-- claim window is needed.
--
-- Guard: the 24 achievements must be enabled with has_reward=1, the 24 reward ids
-- must be absent, and no automatic source entry may exist for those achievements.
-- Idempotent: the owned rows are deleted by exact id before insert.
-- Twin: utils/sql/20261212_collections_rewards_v551.sql (keep in sync).
-- Rollback: 20261212_collections_rewards_v551_rollback.sql

-- Guard: fail closed on a preimage this batch was not written against.
DROP TEMPORARY TABLE IF EXISTS `_col551_guard`;
CREATE TEMPORARY TABLE `_col551_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_col551_guard` VALUES ((
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE()
     AND table_name IN ('achievements','rewards','reward_source_entries')) = 3
  AND (SELECT COUNT(*) FROM achievements WHERE id IN (2000753,2000757,2000758,2020754,2020755,2020756,2020758,2020759,2020760,2040753,2040754,2040755,2040756,2040757,2040759,2040760,2060753,2060754,2060755,2060756,2060757,2060758,2060759,2060760) AND enabled = 1 AND has_reward = 1) = 24
  AND (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304098553,304098557,304098558,304098562,304098563,304098564,304098566,304098567,304098568,304098569,304098570,304098571,304098572,304098573,304098575,304098576,304098577,304098578,304098579,304098580,304098581,304098582,304098583,304098584)) = 0
  AND (SELECT COUNT(*) FROM reward_source_entries WHERE source_type = 1
         AND source_id IN (2000753,2000757,2000758,2020754,2020755,2020756,2020758,2020759,2020760,2040753,2040754,2040755,2040756,2040757,2040759,2040760,2060753,2060754,2060755,2060756,2060757,2060758,2060759,2060760)) = 0
));
DROP TEMPORARY TABLE `_col551_guard`;

-- Upstream collections experience rewards (reward_type 1 = experience).
DELETE FROM `reward_source_entries` WHERE `source_type` = 1
  AND `source_id` IN (2000753,2000757,2000758,2020754,2020755,2020756,2020758,2020759,2020760,2040753,2040754,2040755,2040756,2040757,2040759,2040760,2060753,2060754,2060755,2060756,2060757,2060758,2060759,2060760);
DELETE FROM `rewards` WHERE `reward_id` IN (304098553,304098557,304098558,304098562,304098563,304098564,304098566,304098567,304098568,304098569,304098570,304098571,304098572,304098573,304098575,304098576,304098577,304098578,304098579,304098580,304098581,304098582,304098583,304098584);

INSERT INTO `rewards` (`reward_id`,`reward_type`,`reward_data_id`,`amount`,`description`,`enabled`) VALUES
  (304098553,1,1,18414643,'May Collections normal experience',1),
  (304098557,1,1,18414643,'May Collections normal experience',1),
  (304098558,1,1,18414643,'May Collections normal experience',1),
  (304098562,1,1,16610406,'May Collections normal experience',1),
  (304098563,1,1,16610406,'May Collections normal experience',1),
  (304098564,1,1,16610406,'May Collections normal experience',1),
  (304098566,1,1,18414643,'May Collections normal experience',1),
  (304098567,1,1,18414643,'May Collections normal experience',1),
  (304098568,1,1,18414643,'May Collections normal experience',1),
  (304098569,1,1,18414643,'May Collections normal experience',1),
  (304098570,1,1,16610406,'May Collections normal experience',1),
  (304098571,1,1,16610406,'May Collections normal experience',1),
  (304098572,1,1,16610406,'May Collections normal experience',1),
  (304098573,1,1,18414643,'May Collections normal experience',1),
  (304098575,1,1,18414643,'May Collections normal experience',1),
  (304098576,1,1,18414643,'May Collections normal experience',1),
  (304098577,1,1,18414643,'May Collections normal experience',1),
  (304098578,1,1,16610406,'May Collections normal experience',1),
  (304098579,1,1,16610406,'May Collections normal experience',1),
  (304098580,1,1,16610406,'May Collections normal experience',1),
  (304098581,1,1,18414643,'May Collections normal experience',1),
  (304098582,1,1,18414643,'May Collections normal experience',1),
  (304098583,1,1,18414643,'May Collections normal experience',1),
  (304098584,1,1,18414643,'May Collections normal experience',1);

INSERT INTO `reward_source_entries` (`source_type`,`source_id`,`sequence`,`reward_id`) VALUES
  (1,2000753,0,304098553),
  (1,2000757,0,304098557),
  (1,2000758,0,304098558),
  (1,2020754,0,304098562),
  (1,2020755,0,304098563),
  (1,2020756,0,304098564),
  (1,2020758,0,304098566),
  (1,2020759,0,304098567),
  (1,2020760,0,304098568),
  (1,2040753,0,304098569),
  (1,2040754,0,304098570),
  (1,2040755,0,304098571),
  (1,2040756,0,304098572),
  (1,2040757,0,304098573),
  (1,2040759,0,304098575),
  (1,2040760,0,304098576),
  (1,2060753,0,304098577),
  (1,2060754,0,304098578),
  (1,2060755,0,304098579),
  (1,2060756,0,304098580),
  (1,2060757,0,304098581),
  (1,2060758,0,304098582),
  (1,2060759,0,304098583),
  (1,2060760,0,304098584);

-- Postconditions: fail closed unless every row landed exactly.
DROP TEMPORARY TABLE IF EXISTS `_col551_post`;
CREATE TEMPORARY TABLE `_col551_post`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_col551_post` VALUES ((
  (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304098553,304098557,304098558,304098562,304098563,304098564,304098566,304098567,304098568,304098569,304098570,304098571,304098572,304098573,304098575,304098576,304098577,304098578,304098579,304098580,304098581,304098582,304098583,304098584)) = 24
  AND (SELECT COUNT(*) FROM reward_source_entries WHERE source_type = 1
         AND source_id IN (2000753,2000757,2000758,2020754,2020755,2020756,2020758,2020759,2020760,2040753,2040754,2040755,2040756,2040757,2040759,2040760,2060753,2060754,2060755,2060756,2060757,2060758,2060759,2060760)) = 24
  AND (SELECT COUNT(*) FROM rewards r JOIN reward_source_entries e ON e.reward_id = r.reward_id
        WHERE e.source_type = 1 AND e.source_id IN (2000753,2000757,2000758,2020754,2020755,2020756,2020758,2020759,2020760,2040753,2040754,2040755,2040756,2040757,2040759,2040760,2060753,2060754,2060755,2060756,2060757,2060758,2060759,2060760) AND r.enabled = 1) = 24
));
DROP TEMPORARY TABLE `_col551_post`;

)CR551_0";
  return s;
}();
