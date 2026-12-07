#pragma once
// Generated 2026-12-07 from Release-NMS-Server/utils/sql/. Do not hand-edit.
// Chunked raw string: the reassembled text is byte-identical to the twin in utils/sql/.
//
// v539 RoF2 Collections, first two sets -- twin:
//   utils/sql/20261207_collections_shardslanding_v539.sql

inline const std::string kCollectionsShardslandingV539 = [] {
  std::string s;
  s += R"COLL539_0(-- v539 (2026-12-07) -- RoF2 Collections, first two sets: Fear in Pieces and
-- Alaran in Chains (Shard's Landing).
--
-- The catalogue already existed in the database: achievements 2040752/2060752 with
-- their eight components each, a Collections category association, and has_reward
-- set. What was missing was everything that makes them tick -- sixteen item rows
-- were plain itemtype 11, no criteria existed, and both achievements were disabled.
--
-- Source: nightstalker6669/EQEmu-Database migrations/rof2-collections
--   (00-ROF2-COLLECTIONS-CATALOG-AND-ARENA.sql, 10-ROF2-COLLECTIONS-GROUND.sql),
-- regenerated here rather than copied. Criteria ids, target ids and ground-spawn
-- coordinates are theirs; the guards are ours.
--
-- Criteria use event_type 14 (Collect), which the zone now raises when a ground
-- spawn is clicked (v539 code half). progress_mode 2 is Set, so re-collecting a
-- piece cannot push progress past its cap.
--
-- Not imported here: the arena NPC loottable for the Alaran set (its drops need the
-- arena spawns from their batch) and the 2060752 ground spawns. Those items are
-- retyped below but stay unreachable until their source lands.
--
-- Idempotent: criteria/rewards/ground-spawn ids are deleted before insert; the item
-- retype and the enable are no-ops when already applied.
-- Rollback: 20261207_collections_shardslanding_v539_rollback.sql

-- Guard: fail closed if the preimage is not the one this batch was written against.
DROP TEMPORARY TABLE IF EXISTS `_collections539_guard`;
CREATE TEMPORARY TABLE `_collections539_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_collections539_guard` VALUES ((
  (SELECT COUNT(*) FROM achievements WHERE id IN (2040752,2060752)) = 2
  AND (SELECT COUNT(*) FROM achievement_components
         WHERE achievement_id IN (2040752,2060752) AND component_type = 1) = 16
  AND (SELECT COUNT(*) FROM achievement_criteria
         WHERE achievement_id IN (2040752,2060752) OR id BETWEEN 304098000 AND 304098015) = 0
  AND (SELECT COUNT(*) FROM items WHERE itemtype = 11
         AND (id BETWEEN 77389 AND 77396 OR id BETWEEN 77424 AND 77431)) = 16
));

-- 1. The pieces become collectibles (server item type 66).
UPDATE `items` SET `itemtype` = 66 WHERE `itemtype` = 11
  AND (id BETWEEN 77389 AND 77396 OR id BETWEEN 77424 AND 77431);

-- 2. Criteria: one per component, event_type 14 (Collect), progress_mode 2 (Set).
DELETE FROM `achievement_criteria` WHERE id BETWEEN 304098000 AND 304098015;
INSERT INTO `achievement_criteria`
  (id, achievement_id, component_type, component_sequence, component_id,
   event_type, progress_mode, behavior, target_id, target_id2, target_value,
   required_count, enabled)
SELECT 304097999 + c.sequence + CASE c.achievement_id WHEN 2060752 THEN 8 ELSE 0 END,
       c.achievement_id, c.component_type, c.sequence, c.component_id,
       14, 2, 0,
       (CASE c.achievement_id WHEN 2040752 THEN 77388 ELSE 77423 END) + c.sequence,
       0, 1, 1, 1
FROM `achievement_components` c
WHERE c.achievement_id IN (2040752,2060752) AND c.component_type = 1;

-- 3. Completion pays experience, as the upstream batch intends.
DELETE FROM `reward_source_entries` WHERE source_type = 1 AND source_id IN (2040752,2060752);
DELETE FROM `rewards` WHERE reward_id IN (304098300,304098301);
INSERT INTO `rewards` (reward_id, reward_type, reward_data_id, amount, description, enabled) VALUES
  (304098300, 1, 1, 16610406, 'Fear in Pieces experience', 1),
  (304098301, 1, 1, 16610406, 'Alaran in Chains experience', 1);
INSERT INTO `reward_source_entries` (source_type, source_id, sequence, reward_id) VALUES
  (1, 2040752, 0, 304098300),
  (1, 2060752, 0, 304098301);

-- 4. Fear in Pieces: the eight pieces sit at fixed Shard's Landing positions.
DELETE FROM `ground_spawns` WHERE id BETWEEN 304098200 AND 304098207;
INSERT INTO `ground_spawns`
  (id, zoneid, version, max_x, max_y, max_z, min_x, min_y, heading, name, item,
   max_allowed, comment, respawn_timer, fix_z)
VALUES
  (304098200,752,0,-151.2000,788.2654,0.100,-151.2000,788.2654,0,'IT11503_ACTORDEF',77389,1,'Fear in Pieces map marker 33',300,1),
  (304098201,752,0,-12.0005,184.6669,6.453,-12.0005,184.6669,0,'IT11503_ACTORDEF',77390,1,'Fear in Pieces map marker 25',300,1),
  (304098202,752,0,232.3456,550.3259,0.100,232.3456,550.3259,0,'IT11503_ACTORDEF',77391,1,'Fear in Pieces map marker 26',300,1),
  (304098203,752,0,-383.7434,1228.0767,64.519,-383.7434,1228.0767,0,'IT11503_ACTORDEF',77392,1,'Fear in Pieces map marker 27',300,1),
  (304098204,752,0,298.0752,1635.9336,0.100,298.0752,1635.9336,0,'IT11503_ACTORDEF',77393,1,'Fear in Pieces map marker 29',300,1),
  (304098205,752,0,-1458.3744,975.2220,12.269,-1458.3744,975.2220,0,'IT11503_ACTORDEF',77394,1,'Fear in Pieces map marker 30',300,1),
  (304098206,752,0,-603.7533,-410.1208,48.279,-603.7533,-410.1208,0,'IT11503_ACTORDEF',77395,1,'Fear in Pieces map marker 31',300,1),
  (304098207,752,0,63.7855,883.2502,0.100,63.7855,883.2502,0,'IT11503_ACTORDEF',77396,1,'Fear in Pieces map marker 38',300,1);

-- 5. Both sets go live in the achievement window.
UPDATE `achievements` SET `enabled` = 1 WHERE id IN (2040752,2060752);

-- Verification
SELECT 'v539_collections' AS k,
  (SELECT COUNT(*) FROM achievement_criteria WHERE id BETWEEN 304098000 AND 304098015) AS criteria,
  (SELECT COUNT(*) FROM items WHERE itemtype = 66
     AND (id BETWEEN 77389 AND 77396 OR id BETWEEN 77424 AND 77431)) AS collectibles,
  (SELECT COUNT(*) FROM ground_spawns WHERE id BETWEEN 304098200 AND 304098207) AS ground_spawns,
  (SELECT COUNT(*) FROM achievements WHERE id IN (2040752,2060752) AND enabled = 1) AS enabled_achievements,
  (SELECT COUNT(*) FROM reward_source_entries WHERE source_type = 1 AND source_id IN (2040752,2060752)) AS rewards;
)COLL539_0";
  return s;
}();
