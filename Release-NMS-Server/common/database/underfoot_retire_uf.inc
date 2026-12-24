// Generated 2026-12-23 from utils/sql/20261223_retire_uf_custom_raid_chain_v602.sql (keep in sync).
inline const std::string kUnderfootRetireUfV602 = [] {
  std::string s;
  s += R"UF602_0(-- v602 (2026-12-23) -- Retire the local custom Underfoot (uf_progression) raid chain.
-- EQS-tailored replacement: the upstream r68-r72 Brell raid chain (Coin, Emblem,
-- Amulet, Audience, Convorteum) is the progression; remove the old custom
-- missions, instance actors, givers, and key-dropping chests so no old source
-- can grant or accept Coin/Emblem/Amulet of Brell.
--
-- Live state before this migration: zero completions of tasks 304000-304004,
-- zero in-progress tasks, zero uf.* buckets, zero held key items (88391-88393).
-- Safe to retire without a player-state migration.
--
-- Scope:
--  * disable the five old group missions (tasks 304000-304004);
--  * delete their five dynamic_zone_templates (6200-6204);
--  * delete the 28 custom spawn2 rows for old givers / instance actors (the
--    stock brellstemple v0 spawn of 490041, id 149707, is preserved);
--  * delete Coin/Emblem/Amulet entries (19 rows) from the old UF_ chest loot
--    drops; the old scripts that spawned those chests are removed in the same
--    cutover commit, so the remaining old named-gear drops stay unreachable.
-- Rollback twin: utils/sql/20261223_retire_uf_custom_raid_chain_v602_rollback.sql.
SET NAMES utf8mb4;

START TRANSACTION;

UPDATE tasks SET enabled = 0 WHERE id IN (304000, 304001, 304002, 304003, 304004);

DELETE FROM dynamic_zone_templates WHERE id IN (6200, 6201, 6202, 6203, 6204);

DELETE s2 FROM spawn2 s2
JOIN spawnentry se ON se.spawngroupID = s2.spawngroupID
WHERE se.npcID IN (480200,480210,480250,480260,481200,481220,481260,482400,482420,482460,483110,483150,485210,485230,485260,485261,485290,486200,486230,486260,487100,487120,487160,488210,488250,490041,490100,490120,490130,490160,490161,490162,491200,491210,491220,491230,491240,491250,491251,491252,491260,491270,491271,491272,491273,491274,491275,491276,491290) AND s2.id <> 149707;

DELETE lde FROM lootdrop_entries lde
JOIN lootdrop ld ON ld.id = lde.lootdrop_id
WHERE LEFT(ld.name, 3) = 'UF_' AND lde.item_id IN (88391, 88392, 88393);

COMMIT;

)UF602_0";
  return s;
}();
