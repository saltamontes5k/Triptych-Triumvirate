// Generated 2026-12-12 from utils/sql/20261212_sod_kithicor_chain_v558.sql (keep in sync).
inline const std::string kSodKithicorChainV558 = [] {
  std::string s;
  s += R"P558_0(-- v558 (2026-12-12) -- restore the EQS Kithicor group chain, the last blocker to
-- opening Void F/G. Phase 0 dedupe (v545) chose the unused upstream 920191-920193
-- twins as canonical for the three Kithicor group tasks and disabled the custom
-- 303010-303012 rows -- but the EQS quest tree (NMS_sod_utils.pl SOD_OFFERS) and
-- the SoD chain flags assign 303010-303012, so the Kithicor theme could never be
-- completed and Void F/G stayed unreachable. This migration makes the custom ids
-- canonical for this tree and retires the unused upstream twins instead.
--
-- Source of truth: NMS_sod_utils.pl (SOD_TASK_FLAG / SOD_CHAIN_TASKS
-- kithicor-group = 303010,303011,303012) and docs/upstream-content-port-plan.md
-- Phase 0 dedupe worklist ("repoint quest scripts to the canonical id").
--
-- Twin: utils/sql/20261212_sod_kithicor_chain_v558.sql.

SET NAMES utf8mb4;

DROP TEMPORARY TABLE IF EXISTS `_v558_kithicor_pre`;
CREATE TEMPORARY TABLE `_v558_kithicor_pre` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v558_kithicor_pre` VALUES ((
  (SELECT COUNT(*) FROM tasks WHERE id IN (303010,303011,303012)) = 3
  AND (SELECT COUNT(*) FROM tasks WHERE id IN (920191,920192,920193)) = 3
  AND (SELECT COUNT(*) FROM achievement_criteria WHERE id IN (6327,7002552,7002553)) = 3
  AND (SELECT COUNT(*) FROM tasksets WHERE id IN (3,4,5) AND taskid IN (920191,920192,920193)) = 3
  AND (SELECT COUNT(*) FROM tasks WHERE id IN (303010,303011,303012) AND enabled = 0) = 3
));
DROP TEMPORARY TABLE `_v558_kithicor_pre`;

-- Canonical: the ids the EQS quest tree and chain flags actually use.
UPDATE tasks SET enabled = 1 WHERE id IN (303010,303011,303012);
-- Retire the unused upstream twins so no duplicate group stays enabled.
UPDATE tasks SET enabled = 0 WHERE id IN (920191,920192,920193);
-- Reverse the v545 criterion repoint (TaskComplete criteria follow the canonical id).
UPDATE achievement_criteria SET target_id = 303010 WHERE id = 6327  AND target_id = 920191;
UPDATE achievement_criteria SET target_id = 303011 WHERE id = 7002552 AND target_id = 920192;
UPDATE achievement_criteria SET target_id = 303012 WHERE id = 7002553 AND target_id = 920193;
-- Task sets 3/4/5 are the Kithicor selector sets; point them at the canonical ids.
DELETE FROM tasksets WHERE id IN (3,4,5) AND taskid IN (920191,920192,920193);
INSERT INTO tasksets (id, taskid) VALUES (3,303010),(4,303011),(5,303012);

DROP TEMPORARY TABLE IF EXISTS `_v558_kithicor_post`;
CREATE TEMPORARY TABLE `_v558_kithicor_post` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v558_kithicor_post` VALUES ((
  (SELECT COUNT(*) FROM tasks WHERE id IN (303010,303011,303012) AND enabled = 1) = 3
  AND (SELECT COUNT(*) FROM tasks WHERE id IN (920191,920192,920193) AND enabled = 0) = 3
  AND (SELECT COUNT(*) FROM achievement_criteria WHERE id IN (6327,7002552,7002553) AND target_id IN (303010,303011,303012)) = 3
  AND (SELECT COUNT(*) FROM tasksets WHERE id IN (3,4,5) AND taskid IN (303010,303011,303012)) = 3
));
DROP TEMPORARY TABLE `_v558_kithicor_post`;
)P558_0";
  return s;
}();
