// Generated 2026-12-31 from utils/sql/20261231_petition_zone_normalize_v649.sql (keep in sync).
// v649 petition queue cleanup: pulls the two legacy joke petitions (Drazhek/Zexxus,
// tester accounts) per maintainer ruling, then normalizes remaining legacy short
// names to numeric zone ids for the native guide-tool packets; the manifest check
// is kept in database_update_manifest_custom.cpp.

inline const std::string kPetitionZoneNormalizeV649 =
R"PETITIONZONEV649(-- v649 (2026-12-31) -- Petition queue cleanup: remove the two legacy joke
-- petitions (maintainer ruling 2026-12-31; full-row restores live in the
-- rollback twin), then normalize remaining legacy rows that store zone short
-- names where the native guide-tool packets carry numeric zone ids. Rewrite
-- only non-numeric values matching a known zone.short_name (MIN(zoneidnumber)
-- per name); numeric values and unknown names are left untouched (a remaining
-- unknown keeps this migration pending, by design).
DELETE FROM petitions
WHERE petid IN (28, 29)
  AND charname IN ('Drazhek', 'Zexxus');

UPDATE petitions p
JOIN (
    SELECT z.short_name AS sn, MIN(z.zoneidnumber) AS zid
    FROM zone z
    GROUP BY z.short_name
) zz ON zz.sn = p.zone
SET p.zone = CAST(zz.zid AS CHAR)
WHERE p.zone NOT REGEXP '^[0-9]+$';
)PETITIONZONEV649";
