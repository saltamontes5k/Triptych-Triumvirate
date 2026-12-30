// Generated 2026-12-30 from utils/sql/20261230_fork_crafting_ingredients_v636.sql (keep in sync).
// Ported from Russianranger/Triptych-Triumvirate fork fix F151 (rr/main tip d3b4e7162).
inline const std::string kForkCraftingIngredientsV636 = [] {
  std::string s;
  s += R"LVL85V636_0(-- v636 (2026-12-30) -- Crafting ingredient sources (fork F151).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F151:
--   Release-NMS-Server/utils/sql/fork/2026_12_22_crafting_ingredients.sql
--   (rr/main tip d3b4e7162). Original fork notes follow.
--
-- Twin: utils/sql/20261230_fork_crafting_ingredients_v636.sql (keep in sync).
-- Compiled include: common/database/fork_crafting_ingredients_v636.inc.
-- Rollback: utils/sql/20261230_fork_crafting_ingredients_v636_rollback.sql.
-- The fork's read-only VERIFY query is the manifest check (kept out of
-- this write body).
--
-- Local live preflight (custom 629): all 52 merchant slots are free; lootdrop
-- 1710000201/1710000202, loottable 1710000201/1710000202 and global_loot
-- 1710000201/1710000202 are unused. The migration adds 52 merchantlist rows,
-- 2 lootdrops, 30 lootdrop entries, 2 loottables, 2 loottable entries and
-- 2 global_loot rows. The fork VERIFY returns 82 rows before and 0 after.
--
-- F151. Crafting ingredients with no source in the December 1 release: 82 items that
-- stop some 5,600 otherwise complete recipes.
--   49 cultural symbol patterns    a_cultural_smithing_historian, Plane of Knowledge, who
--                                  already sells the books on these symbols
--   Seal Pattern, Instruction Parchment, Recurve Bow Inlay
--                                  a_cultural_tinkering_historian beside him, who sells the
--                                  books on armor seals and the bow symbols
--   23 worn research papers        2 percent from any monster of the right level
--   7 raw hides                    5 percent from animals of the right level
-- A paper is for spells of one level, and drops from monsters 4 levels below it to 10
-- above, as upstream's spell tablets do (global loot 14). The clean papers are made from
-- these. Merchant slots 250 and up. Rates: probability in loottable_entries, for loot
-- tables 1710000201 (papers) and 1710000202 (hides).

INSERT INTO merchantlist (merchantid, slot, item, faction_required, classes_required, probability)
SELECT s.merchant, s.slot, i.id, -100, 65535, 100
  FROM (SELECT 202427 AS merchant, 250 AS slot, 92232 AS item UNION ALL SELECT 202427, 251, 92236 UNION ALL SELECT 202427, 252, 92240
        UNION ALL SELECT 202427, 253, 92244 UNION ALL SELECT 202427, 254, 92248 UNION ALL SELECT 202427, 255, 92252
        UNION ALL SELECT 202427, 256, 92256 UNION ALL SELECT 202427, 257, 92233 UNION ALL SELECT 202427, 258, 92237
        UNION ALL SELECT 202427, 259, 92241 UNION ALL SELECT 202427, 260, 92245 UNION ALL SELECT 202427, 261, 92249
        UNION ALL SELECT 202427, 262, 92253 UNION ALL SELECT 202427, 263, 92257 UNION ALL SELECT 202427, 264, 92234
        UNION ALL SELECT 202427, 265, 92238 UNION ALL SELECT 202427, 266, 92242 UNION ALL SELECT 202427, 267, 92246
        UNION ALL SELECT 202427, 268, 92250 UNION ALL SELECT 202427, 269, 92254 UNION ALL SELECT 202427, 270, 92258
        UNION ALL SELECT 202427, 271, 92235 UNION ALL SELECT 202427, 272, 92239 UNION ALL SELECT 202427, 273, 92243
        UNION ALL SELECT 202427, 274, 92247 UNION ALL SELECT 202427, 275, 92251 UNION ALL SELECT 202427, 276, 92255
        UNION ALL SELECT 202427, 277, 92259 UNION ALL SELECT 202427, 278, 35069 UNION ALL SELECT 202427, 279, 35070
        UNION ALL SELECT 202427, 280, 35071 UNION ALL SELECT 202427, 281, 35072 UNION ALL SELECT 202427, 282, 35073
        UNION ALL SELECT 202427, 283, 35074 UNION ALL SELECT 202427, 284, 35075 UNION ALL SELECT 202427, 285, 35076
        UNION ALL SELECT 202427, 286, 35077 UNION ALL SELECT 202427, 287, 35078 UNION ALL SELECT 202427, 288, 35079
        UNION ALL SELECT 202427, 289, 35080 UNION ALL SELECT 202427, 290, 35081 UNION ALL SELECT 202427, 291, 35082
        UNION ALL SELECT 202427, 292, 49974 UNION ALL SELECT 202427, 293, 49975 UNION ALL SELECT 202427, 294, 49976
        UNION ALL SELECT 202427, 295, 49977 UNION ALL SELECT 202427, 296, 49978 UNION ALL SELECT 202427, 297, 49979
        UNION ALL SELECT 202427, 298, 49980 UNION ALL SELECT 202430, 250, 33439 UNION ALL SELECT 202430, 251, 33299
        UNION ALL SELECT 202430, 252, 45183) AS s
  JOIN items AS i ON i.id = s.item
 WHERE NOT EXISTS (SELECT 1 FROM merchantlist AS m WHERE m.merchantid = s.merchant AND (m.item = s.item OR m.slot = s.slot));

INSERT INTO lootdrop (id, name)
SELECT s.id, s.name
  FROM (SELECT 1710000201 AS id, 'Fork research papers' AS name UNION ALL SELECT 1710000202, 'Fork raw hides') AS s
 WHERE NOT EXISTS (SELECT 1 FROM lootdrop AS d WHERE d.id = s.id);

INSERT INTO lootdrop_entries (lootdrop_id, item_id, item_charges, equip_item, chance, multiplier, npc_min_level, npc_max_level)
SELECT s.id, i.id, 1, 0, 10, 1, s.low, s.high
  FROM (SELECT 1710000201 AS id, 97867 AS item, 46 AS low, 60 AS high UNION ALL SELECT 1710000201, 97868, 47, 61
        UNION ALL SELECT 1710000201, 97869, 48, 62 UNION ALL SELECT 1710000201, 97870, 49, 63 UNION ALL SELECT 1710000201, 97871, 50, 64
        UNION ALL SELECT 1710000201, 97872, 51, 65 UNION ALL SELECT 1710000201, 97873, 52, 66 UNION ALL SELECT 1710000201, 97874, 53, 67
        UNION ALL SELECT 1710000201, 97875, 54, 68 UNION ALL SELECT 1710000201, 97876, 55, 69 UNION ALL SELECT 1710000201, 97877, 56, 70
        UNION ALL SELECT 1710000201, 93493, 57, 71 UNION ALL SELECT 1710000201, 93494, 58, 72 UNION ALL SELECT 1710000201, 93495, 59, 73
        UNION ALL SELECT 1710000201, 93496, 60, 74 UNION ALL SELECT 1710000201, 93497, 61, 75 UNION ALL SELECT 1710000201, 97878, 62, 76
        UNION ALL SELECT 1710000201, 97879, 63, 77 UNION ALL SELECT 1710000201, 97880, 64, 78 UNION ALL SELECT 1710000201, 97881, 65, 79
        UNION ALL SELECT 1710000201, 97882, 66, 80 UNION ALL SELECT 1710000201, 97883, 67, 81 UNION ALL SELECT 1710000201, 97886, 70, 84
        UNION ALL SELECT 1710000202, 97860, 11, 25 UNION ALL SELECT 1710000202, 97861, 16, 30 UNION ALL SELECT 1710000202, 97862, 21, 35
        UNION ALL SELECT 1710000202, 97863, 26, 40 UNION ALL SELECT 1710000202, 97864, 31, 45 UNION ALL SELECT 1710000202, 97865, 36, 50
        UNION ALL SELECT 1710000202, 97866, 41, 55) AS s
  JOIN items AS i ON i.id = s.item
 WHERE NOT EXISTS (SELECT 1 FROM lootdrop_entries AS e WHERE e.lootdrop_id = s.id);

INSERT INTO loottable (id, name)
SELECT d.id, d.name
  FROM lootdrop AS d
 WHERE d.id IN (1710000201, 1710000202)
   AND NOT EXISTS (SELECT 1 FROM loottable AS t WHERE t.id = d.id);

INSERT INTO loottable_entries (loottable_id, lootdrop_id, multiplier, droplimit, mindrop, probability)
SELECT d.id, d.id, 1, 1, 1, CASE d.id WHEN 1710000201 THEN 2 ELSE 5 END
  FROM lootdrop AS d
 WHERE d.id IN (1710000201, 1710000202)
   AND NOT EXISTS (SELECT 1 FROM loottable_entries AS t WHERE t.loottable_id = d.id);

-- Body type 21 is an animal.
INSERT INTO global_loot (id, description, loottable_id, enabled, min_level, max_level, bodytype)
SELECT t.id, t.name, t.id, 1, CASE t.id WHEN 1710000201 THEN 46 ELSE 11 END, CASE t.id WHEN 1710000201 THEN 84 ELSE 55 END, CASE t.id WHEN 1710000202 THEN '21' ELSE NULL END
  FROM loottable AS t
 WHERE t.id IN (1710000201, 1710000202)
   AND NOT EXISTS (SELECT 1 FROM global_loot AS g WHERE g.id = t.id);
)LVL85V636_0";
  return s;
}();
