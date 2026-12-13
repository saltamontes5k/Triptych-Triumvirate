// Generated 2026-12-12 from utils/sql/20261212_underfoot_solo_v560.sql (keep in sync).
inline const std::string kUnderfootSoloV560 = [] {
  std::string s;
  s += R"UF560_0(-- v560 (2026-12-12) -- allow the six Underfoot Tier 6/7 missions (and their one
-- 3-player prerequisite task) to be requested by a solo player on this
-- low-population server. Content and zone templates follow the same 1-6 range.
--
-- Twin: utils/sql/20261212_underfoot_solo_v560.sql.

SET NAMES utf8mb4;

DROP TEMPORARY TABLE IF EXISTS `_v560_pre`;
CREATE TEMPORARY TABLE `_v560_pre` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v560_pre` VALUES ((
  (SELECT COUNT(*) FROM tasks WHERE id IN (920136,920140,920148,920153,920157,920165) AND min_players=3 AND max_players=6 AND type=1) = 6
  AND (SELECT COUNT(*) FROM tasks WHERE id=920139 AND min_players=3 AND max_players=6) = 1
  AND (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id IN (920136,920140,920148,920153,920157,920165) AND min_players=3 AND max_players=6) = 6
));
DROP TEMPORARY TABLE `_v560_pre`;

UPDATE tasks SET min_players=1 WHERE id IN (920136,920140,920148,920153,920157,920165,920139);
UPDATE dynamic_zone_templates SET min_players=1 WHERE id IN (920136,920140,920148,920153,920157,920165);

DROP TEMPORARY TABLE IF EXISTS `_v560_post`;
CREATE TEMPORARY TABLE `_v560_post` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v560_post` VALUES ((
  (SELECT COUNT(*) FROM tasks WHERE id IN (920136,920140,920148,920153,920157,920165,920139) AND min_players=1 AND max_players=6) = 7
  AND (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id IN (920136,920140,920148,920153,920157,920165) AND min_players=1 AND max_players=6) = 6
));
DROP TEMPORARY TABLE `_v560_post`;
)UF560_0";
  return s;
}();
