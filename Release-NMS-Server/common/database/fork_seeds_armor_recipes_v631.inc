// Generated 2026-12-30 from utils/sql/20261230_fork_seeds_armor_recipes_v631.sql (keep in sync).
// Ported from Russianranger/Triptych-Triumvirate fork fix F142 (rr/main tip d3b4e7162).
inline const std::string kForkSeedsArmorRecipesV631 = [] {
  std::string s;
  s += R"LVL85V631_0(-- v631 (2026-12-30) -- Seeds of Destruction class armor recipes (fork F142).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F142:
--   Release-NMS-Server/utils/sql/fork/2026_12_22_seeds_armor_recipes.sql
--   (rr/main tip d3b4e7162). Original fork notes follow.
--
-- Twin: utils/sql/20261230_fork_seeds_armor_recipes_v631.sql (keep in sync).
-- Compiled include: common/database/fork_seeds_armor_recipes_v631.inc.
-- Rollback: utils/sql/20261230_fork_seeds_armor_recipes_v631_rollback.sql.
-- The fork's read-only VERIFY query is the manifest check (kept out of
-- this write body).
--
-- F142. Seeds of Destruction class armor recipes (levels 80 to 85). The December 1
-- release has the items, and Zebuxoruk sells the containers and tineas in the Void,
-- but no recipe uses them. Each piece starts as class cocoon + tinea + essence, then
-- takes an essence twice more in a Temporal Molting Cell:
--   Luminessence     Concordant, then Vested or Balanced, then Ordained, Tarnished or Tainted
--   Incandessence    Discordant, then Balanced or Chaotic, then Tarnished, Tainted or Inflicted
-- The group pieces use Seminal, Medial and Eternal essences, the raid pieces Primeval,
-- Coeval and Eternal. A Culling Vortex takes the last essence out again, or turns an
-- essence and a Chronobine into the theme below. A Temporal Polymorphic Cell swaps
-- Luminessence and Incandessence, a Deviation Chamber the first tier's two wrist
-- effects. Every container is used up and nothing fails.
--
-- One layout holds for both versions: 9 sets of 16 classes by 7 slots (wrist, hands,
-- feet, head, arms, legs, chest), and 4 more wrists per set further on.
-- Set numbers: 0 Concordant, 1 Discordant, 2 Vested, 3 Balanced, 4 Chaotic,
-- 5 Ordained, 6 Tarnished, 7 Tainted, 8 Inflicted.
--
-- Recipe id = 1710000000 + 1000000 * variant + item id. Variants: 0 the piece or the
-- swapped essence, 1 the second way to the same piece, 2 the wrist swap, 3 and 4 the
-- vortex on a piece made by variant 0 or 1 (keyed by the piece put in), 5 the essence
-- one theme down. Entry id = 1720000000 + 10 * (recipe id - 1710000000) + row.
-- To turn a recipe off set enabled = 0. A deleted one returns. If a later upstream
-- recipe makes the same product from the same ingredients in a container, the last
-- two statements retire ours.

INSERT INTO tradeskill_recipe (id, name, tradeskill, trivial, nofail, replace_container, notes, enabled, min_expansion)
SELECT 1710000000 + i.id, i.Name, 75, 0, 1, 1, 'Fork F142', 1, 15
  FROM (SELECT 103328 AS low, 103551 AS high UNION ALL SELECT 104428, 104651 UNION ALL SELECT 103001, 103040) AS s
  JOIN items AS i ON i.id BETWEEN s.low AND s.high
 WHERE NOT EXISTS (SELECT 1 FROM tradeskill_recipe AS r WHERE r.id = 1710000000 + i.id);

INSERT INTO tradeskill_recipe (id, name, tradeskill, trivial, nofail, replace_container, notes, enabled, min_expansion)
SELECT 1710000000 + 1000000 * (t.variant + d.k) + i.id,
       SUBSTR(CASE WHEN d.k = 3 THEN CONCAT(low.Name, ' (from ', t.made, ')') WHEN t.made IN ('Balanced', 'Tarnished', 'Tainted') THEN CONCAT(i.Name, ' (from ', t.source, ')') ELSE i.Name END, 1, 64),
       75, 0, 1, 1, 'Fork F142', 1, 15
  FROM (SELECT 103328 AS first, 112 AS size UNION ALL SELECT 104428, 112 UNION ALL SELECT 104342, 4 UNION ALL SELECT 105442, 4) AS b
  JOIN (SELECT 0 AS variant, 2 AS made_set, 0 AS source_set, 'Vested' AS made, 'Concordant' AS source UNION ALL SELECT 0, 3, 0, 'Balanced', 'Concordant'
        UNION ALL SELECT 0, 4, 1, 'Chaotic', 'Discordant' UNION ALL SELECT 0, 5, 2, 'Ordained', 'Vested' UNION ALL SELECT 0, 6, 2, 'Tarnished', 'Vested'
        UNION ALL SELECT 0, 7, 3, 'Tainted', 'Balanced' UNION ALL SELECT 0, 8, 4, 'Inflicted', 'Chaotic' UNION ALL SELECT 1, 3, 1, 'Balanced', 'Discordant'
        UNION ALL SELECT 1, 6, 3, 'Tarnished', 'Balanced' UNION ALL SELECT 1, 7, 4, 'Tainted', 'Chaotic') AS t ON 1 = 1
  JOIN (SELECT 0 AS k UNION ALL SELECT 3) AS d ON 1 = 1
  JOIN items AS i ON i.id BETWEEN b.first + b.size * t.made_set AND b.first + b.size * t.made_set + b.size - 1
  JOIN items AS low ON low.id = i.id - b.size * (t.made_set - t.source_set)
 WHERE NOT EXISTS (SELECT 1 FROM tradeskill_recipe AS r WHERE r.id = 1710000000 + 1000000 * (t.variant + d.k) + i.id);

INSERT INTO tradeskill_recipe (id, name, tradeskill, trivial, nofail, replace_container, notes, enabled, min_expansion)
SELECT 1710000000 + 1000000 * s.variant + i.id, i.Name, 75, 0, 1, 1, 'Fork F142', 1, 15
  FROM (SELECT 2 AS variant, 103356 AS id UNION ALL SELECT 2, 103391 UNION ALL SELECT 2, 103398 UNION ALL SELECT 2, 103426
        UNION ALL SELECT 2, 103468 UNION ALL SELECT 2, 103503 UNION ALL SELECT 2, 103510 UNION ALL SELECT 2, 103538
        UNION ALL SELECT 2, 104342 UNION ALL SELECT 2, 104343 UNION ALL SELECT 2, 104344 UNION ALL SELECT 2, 104345
        UNION ALL SELECT 2, 104346 UNION ALL SELECT 2, 104347 UNION ALL SELECT 2, 104348 UNION ALL SELECT 2, 104349) AS s
  JOIN (SELECT 0 AS shift UNION ALL SELECT 1100) AS v ON 1 = 1
  JOIN items AS i ON i.id = s.id + v.shift
 WHERE NOT EXISTS (SELECT 1 FROM tradeskill_recipe AS r WHERE r.id = 1710000000 + 1000000 * s.variant + i.id);

INSERT INTO tradeskill_recipe (id, name, tradeskill, trivial, nofail, replace_container, notes, enabled, min_expansion)
SELECT 1715000000 + i.id, SUBSTR(CONCAT(i.Name, ' (from a higher theme)'), 1, 64), 75, 0, 1, 1, 'Fork F142', 1, 15
  FROM items AS i
 WHERE (i.id BETWEEN 103001 AND 103016 OR i.id BETWEEN 103025 AND 103032)
   AND NOT EXISTS (SELECT 1 FROM tradeskill_recipe AS r WHERE r.id = 1715000000 + i.id);

-- First tier. Rows: 1 the piece, 2 the tinea of its slot, 3 the essence, 4 the class
-- cocoon. Fractured essences make wrists and hands, Warped feet and heads, Distorted
-- arms and legs, Phased chests.
INSERT INTO tradeskill_recipe_entries (id, recipe_id, item_id, successcount, componentcount, iscontainer)
SELECT 1720000000 + 10 * i.id + n.k, 1710000000 + i.id,
       CASE n.k WHEN 1 THEN i.id WHEN 2 THEN 103049 + (i.id - b.first) % 7
                WHEN 3 THEN b.essence + CASE WHEN i.slots IN (1536, 4096) THEN 0 WHEN i.slots IN (4, 524288) THEN 1 WHEN i.slots IN (128, 262144) THEN 2 ELSE 3 END
                ELSE 103062 + (i.id - b.first - (i.id - b.first) % 7) / 7 END,
       CASE n.k WHEN 1 THEN 1 ELSE 0 END, CASE WHEN n.k IN (2, 3) THEN 1 ELSE 0 END, CASE n.k WHEN 4 THEN 1 ELSE 0 END
  FROM (SELECT 103328 AS first, 103001 AS essence UNION ALL SELECT 103440, 103005 UNION ALL SELECT 104428, 103025 UNION ALL SELECT 104540, 103029) AS b
  JOIN items AS i ON i.id BETWEEN b.first AND b.first + 111
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4) AS n ON 1 = 1
 WHERE NOT EXISTS (SELECT 1 FROM tradeskill_recipe_entries AS e WHERE e.recipe_id = 1710000000 + i.id);

-- Later tiers and the vortexes that undo them. Making (d.k 0): 1 the piece out, 2 the
-- lower piece in, 3 the essence in, 4 the Molting Cell. Undoing (d.k 3): the piece in,
-- the lower piece and the essence out, and the vortex named after the other essence.
INSERT INTO tradeskill_recipe_entries (id, recipe_id, item_id, successcount, componentcount, iscontainer)
SELECT 1720000000 + 10 * (1000000 * (t.variant + d.k) + i.id) + n.k, 1710000000 + 1000000 * (t.variant + d.k) + i.id,
       CASE n.k WHEN 1 THEN i.id WHEN 2 THEN i.id - b.size * (t.made_set - t.source_set)
                WHEN 3 THEN CASE WHEN t.made_set > 4 THEN 103017 ELSE b.essence END + t.inc
                          + CASE WHEN i.slots IN (1536, 4096) THEN 0 WHEN i.slots IN (4, 524288) THEN 1 WHEN i.slots IN (128, 262144) THEN 2 ELSE 3 END
                ELSE CASE WHEN d.k = 0 THEN 103056 WHEN t.inc = 4 THEN 103057 ELSE 103058 END END,
       CASE WHEN (d.k = 0 AND n.k = 1) OR (d.k = 3 AND n.k IN (2, 3)) THEN 1 ELSE 0 END,
       CASE WHEN (d.k = 3 AND n.k = 1) OR (d.k = 0 AND n.k IN (2, 3)) THEN 1 ELSE 0 END, CASE n.k WHEN 4 THEN 1 ELSE 0 END
  FROM (SELECT 103328 AS first, 112 AS size, 103009 AS essence UNION ALL SELECT 104428, 112, 103033 UNION ALL SELECT 104342, 4, 103009 UNION ALL SELECT 105442, 4, 103033) AS b
  JOIN (SELECT 0 AS variant, 2 AS made_set, 0 AS source_set, 0 AS inc UNION ALL SELECT 0, 3, 0, 4 UNION ALL SELECT 0, 4, 1, 4 UNION ALL SELECT 0, 5, 2, 0
        UNION ALL SELECT 0, 6, 2, 4 UNION ALL SELECT 0, 7, 3, 4 UNION ALL SELECT 0, 8, 4, 4 UNION ALL SELECT 1, 3, 1, 0
        UNION ALL SELECT 1, 6, 3, 0 UNION ALL SELECT 1, 7, 4, 0) AS t ON 1 = 1
  JOIN (SELECT 0 AS k UNION ALL SELECT 3) AS d ON 1 = 1
  JOIN items AS i ON i.id BETWEEN b.first + b.size * t.made_set AND b.first + b.size * t.made_set + b.size - 1
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4) AS n ON 1 = 1
 WHERE NOT EXISTS (SELECT 1 FROM tradeskill_recipe_entries AS e WHERE e.recipe_id = 1710000000 + 1000000 * (t.variant + d.k) + i.id);

-- First-tier wrist swaps: 1 the wrist out, 2 the other wrist in, 3 the Deviation Chamber.
INSERT INTO tradeskill_recipe_entries (id, recipe_id, item_id, successcount, componentcount, iscontainer)
SELECT 1740000000 + 10 * (w.product + v.shift) + n.k, 1712000000 + w.product + v.shift,
       CASE n.k WHEN 1 THEN w.product + v.shift WHEN 2 THEN w.source + v.shift ELSE 103078 END,
       CASE n.k WHEN 1 THEN 1 ELSE 0 END, CASE n.k WHEN 2 THEN 1 ELSE 0 END, CASE n.k WHEN 3 THEN 1 ELSE 0 END
  FROM (SELECT 103356 AS product, 104342 AS source UNION ALL SELECT 103391, 104343 UNION ALL SELECT 103398, 104344 UNION ALL SELECT 103426, 104345
        UNION ALL SELECT 103468, 104346 UNION ALL SELECT 103503, 104347 UNION ALL SELECT 103510, 104348 UNION ALL SELECT 103538, 104349
        UNION ALL SELECT 104342, 103356 UNION ALL SELECT 104343, 103391 UNION ALL SELECT 104344, 103398 UNION ALL SELECT 104345, 103426
        UNION ALL SELECT 104346, 103468 UNION ALL SELECT 104347, 103503 UNION ALL SELECT 104348, 103510 UNION ALL SELECT 104349, 103538) AS w
  JOIN (SELECT 0 AS shift UNION ALL SELECT 1100) AS v ON 1 = 1
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3) AS n ON 1 = 1
  JOIN tradeskill_recipe AS r ON r.id = 1712000000 + w.product + v.shift
 WHERE NOT EXISTS (SELECT 1 FROM tradeskill_recipe_entries AS e WHERE e.recipe_id = r.id);

-- Essences: Luminessence and Incandessence trade places in a Polymorphic Cell, and a
-- Chronobine in the vortex of the same kind takes an essence down one theme.
INSERT INTO tradeskill_recipe_entries (id, recipe_id, item_id, successcount, componentcount, iscontainer)
SELECT 1720000000 + 10 * i.id + n.k, 1710000000 + i.id,
       CASE n.k WHEN 1 THEN i.id WHEN 2 THEN CASE WHEN (i.id - 103001) % 8 < 4 THEN i.id + 4 ELSE i.id - 4 END ELSE 42961 END,
       CASE n.k WHEN 1 THEN 1 ELSE 0 END, CASE n.k WHEN 2 THEN 1 ELSE 0 END, CASE n.k WHEN 3 THEN 1 ELSE 0 END
  FROM items AS i
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3) AS n ON 1 = 1
 WHERE i.id BETWEEN 103001 AND 103040
)LVL85V631_0";
  s += R"LVL85V631_1(   AND NOT EXISTS (SELECT 1 FROM tradeskill_recipe_entries AS e WHERE e.recipe_id = 1710000000 + i.id);

INSERT INTO tradeskill_recipe_entries (id, recipe_id, item_id, successcount, componentcount, iscontainer)
SELECT 1770000000 + 10 * i.id + n.k, 1715000000 + i.id,
       CASE n.k WHEN 1 THEN i.id WHEN 2 THEN i.id + 8 WHEN 3 THEN 103000 ELSE CASE WHEN (i.id - 103001) % 8 < 4 THEN 103057 ELSE 103058 END END,
       CASE n.k WHEN 1 THEN 1 ELSE 0 END, CASE WHEN n.k IN (2, 3) THEN 1 ELSE 0 END, CASE n.k WHEN 4 THEN 1 ELSE 0 END
  FROM items AS i
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4) AS n ON 1 = 1
 WHERE (i.id BETWEEN 103001 AND 103016 OR i.id BETWEEN 103025 AND 103032)
   AND NOT EXISTS (SELECT 1 FROM tradeskill_recipe_entries AS e WHERE e.recipe_id = 1715000000 + i.id);

DELETE FROM tradeskill_recipe WHERE id IN (SELECT d.id FROM (
  SELECT DISTINCT r.id FROM tradeskill_recipe AS r
    JOIN tradeskill_recipe_entries AS p ON p.recipe_id = r.id AND p.successcount > 0
    JOIN tradeskill_recipe_entries AS q ON q.item_id = p.item_id AND q.successcount > 0 AND q.recipe_id NOT BETWEEN 1710000000 AND 1715103032
    JOIN tradeskill_recipe AS o ON o.id = q.recipe_id AND o.enabled = 1
    JOIN tradeskill_recipe_entries AS c ON c.recipe_id = o.id AND c.iscontainer = 1
   WHERE r.id BETWEEN 1710000000 AND 1715103032 AND r.id % 1000000 BETWEEN 103001 AND 105477
     AND (SELECT SUM(x.item_id * x.componentcount) FROM tradeskill_recipe_entries AS x WHERE x.recipe_id = r.id)
       = (SELECT SUM(y.item_id * y.componentcount) FROM tradeskill_recipe_entries AS y WHERE y.recipe_id = o.id)
) AS d);

DELETE FROM tradeskill_recipe_entries
 WHERE recipe_id BETWEEN 1710000000 AND 1715103032 AND recipe_id % 1000000 BETWEEN 103001 AND 105477
   AND NOT EXISTS (SELECT 1 FROM tradeskill_recipe AS r WHERE r.id = tradeskill_recipe_entries.recipe_id);
)LVL85V631_1";
  return s;
}();
