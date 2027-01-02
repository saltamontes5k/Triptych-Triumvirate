// Generated 2027-01-01 from utils/sql/20270101_barindu_chiaka_spawn_v653.sql (keep in sync).
// v653 removes the three stale #Chiaka_Lerato spawn entries from Barindu's
// laborer spawngroup 38305; Chiaka's only spawn is the dedicated 100% group
// 287831 (barindu_287831). The manifest check lives in
// database_update_manifest_custom.cpp.

inline const std::string kBarinduChiakaSpawnV653 =
R"BARINDUCHIAKA653(-- v653 (2027-01-01) -- Barindu: remove the three stale #Chiaka_Lerato
-- spawn entries from spawngroup 38305 (barindu2830133). Chiaka now lives in
-- her own 100%-spawn group 287831 (barindu_287831, spawn2 264334 at
-- -602,259,-118); leaving the 38305 entries let up to three extra copies
-- spawn at the house's three laborer points. Upstream group 38305 holds only
-- the six a_yunjo_laborer entries (50% each), so 38305 keeps spawning
-- laborers only after this delete.
DELETE FROM spawnentry
WHERE spawngroupID = 38305
  AND npcID IN (283078, 283122, 283134);
)BARINDUCHIAKA653";
