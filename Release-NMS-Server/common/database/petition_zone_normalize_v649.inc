// Generated 2026-12-31 from utils/sql/20261231_petition_zone_normalize_v649.sql (keep in sync).
// v649 petition queue zone normalization (legacy short names to numeric zone
// ids for the native guide-tool packets); the manifest check is kept in
// database_update_manifest_custom.cpp.

inline const std::string kPetitionZoneNormalizeV649 =
R"PETITIONZONEV649(-- v649 (2026-12-31) -- Petition queue zone normalization: legacy rows store
-- zone short names where the native guide-tool packets carry numeric zone
-- ids; rewrite only non-numeric values that match a known zone.short_name
-- (MIN(zoneidnumber) per name). Numeric values and unknown names are left
-- untouched (a remaining unknown keeps this migration pending, by design).
UPDATE petitions p
JOIN (
    SELECT z.short_name AS sn, MIN(z.zoneidnumber) AS zid
    FROM zone z
    GROUP BY z.short_name
) zz ON zz.sn = p.zone
SET p.zone = CAST(zz.zid AS CHAR)
WHERE p.zone NOT REGEXP '^[0-9]+$';
)PETITIONZONEV649";
