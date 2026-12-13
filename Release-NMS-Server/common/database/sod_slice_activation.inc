// Generated 2026-12-12 from utils/sql/20261212_sod_slice_activation_v557.sql (keep in sync).
inline const std::string kSodSliceActivationV557 = [] {
  std::string s;
  s += R"P557_0(-- v557 (2026-12-12) -- enable the SoD progression slices this tree can support:
-- Kithicor (its original content is already shipped live) and the two Void F/G
-- slices (dormant gates; they cannot unlock until every group slice reads
-- complete). Oceangreen, Field of Scale and Rathe stay off: their requesters
-- and phase machines are not ported into this tree yet.
--
-- Rule rows were seeded with compiled defaults (false) by the first boot of the
-- ported runtime; this migration flips only the three reviewed slices.
--
-- Twin: utils/sql/20261212_sod_slice_activation_v557.sql.

SET NAMES utf8mb4;

DROP TEMPORARY TABLE IF EXISTS `_v557_slice_check`;
CREATE TEMPORARY TABLE `_v557_slice_check` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v557_slice_check` VALUES ((
  (SELECT COUNT(*) FROM rule_values WHERE ruleset_id = 1 AND rule_name IN
     ('SodProgression:EnableKithicorSlice','SodProgression:EnableVoidFSlice','SodProgression:EnableVoidGSlice')
     AND rule_value IN ('false','true')) = 3
));
DROP TEMPORARY TABLE `_v557_slice_check`;

UPDATE rule_values SET rule_value = 'true'
WHERE ruleset_id = 1 AND rule_name IN
  ('SodProgression:EnableKithicorSlice','SodProgression:EnableVoidFSlice','SodProgression:EnableVoidGSlice');

DROP TEMPORARY TABLE IF EXISTS `_v557_slice_post`;
CREATE TEMPORARY TABLE `_v557_slice_post` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v557_slice_post` VALUES ((
  (SELECT COUNT(*) FROM rule_values WHERE ruleset_id = 1 AND rule_name IN
     ('SodProgression:EnableKithicorSlice','SodProgression:EnableVoidFSlice','SodProgression:EnableVoidGSlice')
     AND rule_value = 'true') = 3
));
DROP TEMPORARY TABLE `_v557_slice_post`;
)P557_0";
  return s;
}();
