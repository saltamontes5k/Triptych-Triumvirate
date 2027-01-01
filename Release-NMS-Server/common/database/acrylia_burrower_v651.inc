// Generated 2026-12-31 from utils/sql/20261231_acrylia_burrower_v651.sql (keep in sync).
// v651 acrylia burrower cycle: adds stage-6 NPC #a_restless_burrower 154559
// (chassis cloned from the evolved burrower 154142) and retires the evolved's
// 36h static rare spawn (spawn2 36747 / spawngroup 17406) so it can serve as
// the cycle's final Escaped-stage boss; the manifest check is kept in
// database_update_manifest_custom.cpp.

inline const std::string kAcryliaBurrowerV651 =
R"BURROWERV651(-- v651 (2026-12-31) -- Acrylia burrower cycle: adds the missing sixth stage
-- NPC (#a_restless_burrower 154559, chassis cloned from the evolved burrower
-- 154142) and retires the evolved burrower's 36h static rare spawn
-- (spawn2 36747 / spawngroup 17406) so it can become the cycle's final
-- Escaped-stage boss, driven by acrylia/encounters/burrower.lua (wired in
-- the same change set). EQMacEmu's stage ids 154011-154017 are live
-- grimling/skeleton NPCs in this database and stay untouched; the five
-- summoned stage NPCs (154143 larva, 154086 pupa, 154113 worm, 154089
-- crawler, 154100 burrower) are spawned by the encounter script, not by
-- spawn rows, so they need no spawn catalog changes.
--
-- Row counts added by v651: 1 npc_types (154559).
-- Mutations: none to existing rows; 1 spawngroup (17406), 1 spawn2 (36747)
-- and 1 spawnentry (17406/154142) deleted.
SET NAMES utf8mb4;

START TRANSACTION;

-- =====================================================================
-- 0. Pre-flight guard: donor chassis, free target id, the full v651
--    spawn-row preimage and the encounter's stage NPCs all present.
--    Aborts before any write if the DB is not the expected pre-v651 shape.
-- =====================================================================
DROP TEMPORARY TABLE IF EXISTS `_v651_burrower_guard`;
CREATE TEMPORARY TABLE `_v651_burrower_guard` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v651_burrower_guard` VALUES ((
  (SELECT COUNT(*) FROM npc_types WHERE id=154142 AND name='#an_evolved_burrower' AND level=63 AND race=199 AND class=1 AND hp=300750 AND loottable_id=14434 AND npc_faction_id=623) = 1
  AND (SELECT COUNT(*) FROM npc_types WHERE id=154559) = 0
  AND (SELECT COUNT(*) FROM spawn2 WHERE id=36747 AND zone='acrylia' AND spawngroupID=17406 AND version=0 AND respawntime=129600 AND variance=25920 AND x BETWEEN -684.1 AND -683.9 AND y BETWEEN -299.1 AND -298.9 AND z BETWEEN -82.5 AND -82.3 AND heading BETWEEN 227.9 AND 228.1) = 1
  AND (SELECT COUNT(*) FROM spawngroup WHERE id=17406 AND name='#a_summoned_pupa_1432243' AND mindelay=15000 AND despawn_timer=100 AND wp_spawns=0) = 1
  AND (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID=17406 AND npcID=154142 AND chance=50 AND condition_value_filter=1) = 1
  AND (SELECT COUNT(*) FROM npc_types WHERE id IN (154097,154143,154086,154113,154089,154100)) = 6
  AND (SELECT COUNT(*) FROM spawnentry WHERE npcID=154559) = 0
));
DROP TEMPORARY TABLE `_v651_burrower_guard`;

-- =====================================================================
-- 1. Add the stage-6 NPC: full-row clone of the evolved burrower chassis
--    (race 199 burrower-beast model, faction 623) at level 62, no loot
--    table (the loot belongs to the stage-7 boss).
-- =====================================================================
CREATE TEMPORARY TABLE `_v651_restless_clone` AS SELECT * FROM npc_types WHERE id = 154142;
UPDATE `_v651_restless_clone`
SET id = 154559, name = '#a_restless_burrower', level = 62, hp = 150000, loottable_id = 0;
INSERT INTO npc_types SELECT * FROM `_v651_restless_clone`;
DROP TEMPORARY TABLE `_v651_restless_clone`;

-- =====================================================================
-- 2. Retire the evolved burrower's 36h static rare spawn: while that
--    spawn is live, the encounter's unique_spawn(154142) silently no-ops
--    and the cycle jams, so the static row must go before burrower.lua
--    is wired. The 22-26h EscapedSpawn cadence replaces it in-game.
-- =====================================================================
DELETE FROM spawnentry WHERE spawngroupID = 17406 AND npcID = 154142;
DELETE FROM spawn2 WHERE id = 36747 AND spawngroupID = 17406;
DELETE FROM spawngroup WHERE id = 17406;

-- =====================================================================
-- 3. Post-flight guard: the new NPC landed with the expected overrides,
--    the retired spawn rows are gone and the donor chassis is untouched.
--    A failure aborts before COMMIT.
-- =====================================================================
DROP TEMPORARY TABLE IF EXISTS `_v651_burrower_check`;
CREATE TEMPORARY TABLE `_v651_burrower_check` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v651_burrower_check` VALUES ((
  (SELECT COUNT(*) FROM npc_types WHERE id=154559 AND name='#a_restless_burrower' AND level=62 AND hp=150000 AND loottable_id=0 AND race=199 AND class=1 AND npc_faction_id=623) = 1
  AND (SELECT COUNT(*) FROM spawn2 WHERE id=36747) = 0
  AND (SELECT COUNT(*) FROM spawngroup WHERE id=17406) = 0
  AND (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID=17406 OR npcID=154559) = 0
  AND (SELECT COUNT(*) FROM npc_types WHERE id=154142 AND name='#an_evolved_burrower' AND loottable_id=14434 AND npc_faction_id=623) = 1
  AND (SELECT COUNT(*) FROM npc_types WHERE id IN (154097,154143,154086,154113,154089,154100)) = 6
));
DROP TEMPORARY TABLE `_v651_burrower_check`;

COMMIT;
)BURROWERV651";
