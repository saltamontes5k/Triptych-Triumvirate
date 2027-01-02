// Generated 2026-12-31 from utils/sql/20261231_petition_zone_normalize_v649.sql (keep in sync).
// v649 petition queue cleanup: pulls the two legacy joke petitions (tester accounts;
// name guard hashed) per maintainer ruling, then normalizes remaining legacy short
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
  AND SHA2(LOWER(charname), 256) IN ('7f7e22dbd801bc211fe19717b614ed438cc3978f5c2e19952d65e6deffe1b873', '47f32be25346c6a1fb748b212845001a590e09617c7f02587aeb52e3f6ae8894');

UPDATE petitions p
JOIN (
    SELECT z.short_name AS sn, MIN(z.zoneidnumber) AS zid
    FROM zone z
    GROUP BY z.short_name
) zz ON zz.sn = p.zone
SET p.zone = CAST(zz.zid AS CHAR)
WHERE p.zone NOT REGEXP '^[0-9]+$';
)PETITIONZONEV649";
