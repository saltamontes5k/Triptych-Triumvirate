// Generated 2027-01-01 from utils/sql/20270101_kodtaz_ground_spawn_dedupe_v654.sql (keep in sync).
// v654 removes the duplicate Kod'taz GoD quest ground-spawn set (rows 2464-2477)
// left at version -1 by v493, which doubled the four Frayed Flesh Scraps and
// the rest of the BiC ground spawns in every instance version.

inline const std::string kKodtazGroundSpawnDedupeV654 =
R"KODTAZDEDUPEV654(-- v654 (2027-01-01) -- Kod'taz ground spawn dedupe.
-- v493 forced every Kod'taz ground spawn to version -1 so they load in every
-- instance version, but the table already held a second copy of the 14 GoD
-- quest ground spawns (rows 2464-2477, the old version-100 set, identical to
-- rows 717-730). With both sets at version -1 every Kod'taz instance spawns
-- each piece twice: 28 rows instead of 14, so the four Frayed Flesh Scraps
-- (60162-60165), the Martyrs Passage relics (60141-60144) and the trial-temple
-- clues (60167-60169) all doubled up on the ground.
-- Keep the canonical 717-730 set at version -1 and drop the duplicate set.
SELECT 'duplicate_rows' AS k, COUNT(*) AS c FROM `ground_spawns` WHERE `id` BETWEEN 2464 AND 2477;
DELETE FROM `ground_spawns`
WHERE `id` BETWEEN 2464 AND 2477
  AND `zoneid` = 293
  AND `version` = -1;
SELECT 'duplicate_rows' AS k, COUNT(*) AS c FROM `ground_spawns` WHERE `id` BETWEEN 2464 AND 2477
UNION ALL
SELECT 'remaining_copies' AS k, COUNT(*) AS c FROM `ground_spawns`
 WHERE `zoneid` = 293 AND `version` = -1
   AND `item` IN (60141,60142,60143,60144,60162,60163,60164,60165,60167,60168,60169);
)KODTAZDEDUPEV654";
