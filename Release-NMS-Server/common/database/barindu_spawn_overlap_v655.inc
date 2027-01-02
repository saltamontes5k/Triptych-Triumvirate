// Generated 2027-01-01 from utils/sql/20270101_barindu_spawn_overlap_v655.sql (keep in sync).
// v655 separates two Barindu spawn points that shared identical x/y with
// newer batch rows: spawn2 50484 (group 38305) and 50489 (group 38310).
// The manifest check lives in database_update_manifest_custom.cpp.

inline const std::string kBarinduSpawnOverlapV655 =
R"BARINDUSPAWN655(-- v655 (2027-01-01) -- Barindu: move two spawn points off their duplicates.
-- spawn2 50484 (spawngroup 38305, barindu2830133) shared (-616.875,249,
-- -117.375) with 264332; spawn2 50489 (spawngroup 38310, barindu2830138)
-- shared (55,303) with 264336. Move 50484 to (-627.737854,264.736145,
-- -118.122948) and 50489 to (67.915466,303.780762,-116.872940), the
-- distinct positions upstream PEQ uses, so each group's laborer points
-- are separate and two a_yunjo_laborer NPCs no longer stack on one spot.
-- Headings, respawn and variance are unchanged.
UPDATE spawn2 SET x=-627.737854, y=264.736145, z=-118.122948
WHERE id=50484 AND spawngroupID=38305 AND zone='barindu';
UPDATE spawn2 SET x=67.915466, y=303.780762, z=-116.872940
WHERE id=50489 AND spawngroupID=38310 AND zone='barindu';
)BARINDUSPAWN655";
