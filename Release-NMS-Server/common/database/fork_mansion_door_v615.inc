// Generated 2026-12-26 from utils/sql/20261226_fork_mansion_door_v615.sql (keep in sync).
inline const std::string kForkMansionDoorV615 = R"RF615(-- v615 (2026-12-26) -- Majestic Mansion door id (fork F26).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F26 (fork commit
-- 27597c547; guards hardened in 28666f04a). The Mansion entrance door row
-- (doors 152422, zone mechanotus v0, OBJ_MANSION_DOOR) has doorid 300, but
-- the server keeps the door id in 8 bits so it became 44, already
-- OBJ_HANDLE_B in that zone; clicks resolved to the handle and never reached
-- mechanotus/player.lua. Move it to id 120, unused in mechanotus versions 0
-- and 100. Skip if another door in those versions already uses 120. Zones
-- read doors at boot.

UPDATE `doors`
   SET `doorid` = 120
 WHERE `zone` = 'mechanotus' AND `id` = 152422
   AND `version` = 0
   AND `name` = 'OBJ_MANSION_DOOR'
   AND `doorid` = 300
   AND NOT EXISTS (
         SELECT 1 FROM (
           SELECT `id` FROM `doors`
            WHERE `zone` = 'mechanotus' AND `version` IN (0,100) AND MOD(`doorid`,256) = 120
         ) AS `taken`
       );

-- VERIFY (read-only): detect missing, moved and colliding IDs.
SELECT 'F26 Mansion door missing or conflicting' AS `check`, e.id, d.doorid, d.version, d.name
  FROM (SELECT 152422 AS id) e LEFT JOIN doors d ON d.id=e.id
 WHERE d.id IS NULL OR d.zone <> 'mechanotus' OR d.version <> 0
    OR d.name <> 'OBJ_MANSION_DOOR' OR d.doorid <> 120
    OR EXISTS (SELECT 1 FROM doors o WHERE o.id <> e.id AND o.zone='mechanotus'
               AND o.version IN (0,100) AND MOD(o.doorid,256)=120);
)RF615";
