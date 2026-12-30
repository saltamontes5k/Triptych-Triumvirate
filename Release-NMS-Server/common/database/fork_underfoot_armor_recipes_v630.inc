// Generated 2026-12-30 from utils/sql/20261230_fork_underfoot_armor_recipes_v630.sql (keep in sync).
// Ported from Russianranger/Triptych-Triumvirate fork fix F141 (rr/main tip d3b4e7162).
inline const std::string kForkUnderfootArmorRecipesV630 = [] {
  std::string s;
  s += R"LVL85V630_0(-- v630 (2026-12-30) -- Underfoot class armor recipes (fork F141).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F141:
--   Release-NMS-Server/utils/sql/fork/2026_12_22_underfoot_armor_recipes.sql
--   (rr/main tip d3b4e7162). Original fork notes follow.
--
-- Twin: utils/sql/20261230_fork_underfoot_armor_recipes_v630.sql (keep in sync).
-- Compiled include: common/database/fork_underfoot_armor_recipes_v630.inc.
-- Rollback: utils/sql/20261230_fork_underfoot_armor_recipes_v630_rollback.sql.
-- The fork's read-only VERIFY query is the manifest check (kept out of
-- this write body).
--
-- F141. Underfoot armor recipes (levels 80 to 85). The December 1 release has the
-- items and sells the bonding agents, but no recipe makes a piece or a template.
--   49 templates  Vanadium at a forge, Immaculate leather and silk in a sewing kit
--   784 pieces    clay + template + bonding agent in a kiln, cannot fail
--   56 wrist swaps  Box of Latent Energies, which is kept
-- Formulas: the in-game book Bonding of Cosgrove Clay and Armor. Template amounts
-- and trivials follow the same slots of the release's Palladium and Exotic templates.
-- The 7 sets share one layout: 16 classes of 7 slots, then 4 more wrists.
--
-- Recipe id = 1710000000 + product item id (wrist swaps 1711000000 + product).
-- Entry id = 1720000000 + 10 * (recipe id - 1710000000) + row. Upstream numbers its
-- own rows elsewhere. To turn a recipe off set enabled = 0. A deleted one returns.
-- If a later upstream recipe makes the same product from the same ingredients in a
-- container, the last two statements retire ours.

INSERT INTO tradeskill_recipe (id, name, tradeskill, trivial, nofail, replace_container, notes, enabled, min_expansion)
SELECT 1710000000 + i.id, i.Name, CASE WHEN i.id < 49871 THEN 61 ELSE 63 END, s.trivial + CASE i.id WHEN 49850 THEN 5 ELSE 0 END, 0, 0, 'Fork F141', 1, 16
  FROM items AS i
  JOIN (SELECT 0 AS k, 492 AS trivial UNION ALL SELECT 1, 488 UNION ALL SELECT 2, 488 UNION ALL SELECT 3, 510
        UNION ALL SELECT 4, 492 UNION ALL SELECT 5, 498 UNION ALL SELECT 6, 492 UNION ALL SELECT 7, 494
        UNION ALL SELECT 8, 488 UNION ALL SELECT 9, 490 UNION ALL SELECT 10, 498 UNION ALL SELECT 11, 496) AS s
    ON s.k = CASE WHEN i.id < 49850 THEN i.id - 49846 WHEN i.id < 49859 THEN i.id - 49847 WHEN i.id < 49871 THEN i.id - 49859 WHEN i.id < 49883 THEN i.id - 49871 ELSE i.id - 49883 END
 WHERE i.id BETWEEN 49846 AND 49894
   AND NOT EXISTS (SELECT 1 FROM tradeskill_recipe AS r WHERE r.id = 1710000000 + i.id);

INSERT INTO tradeskill_recipe (id, name, tradeskill, trivial, nofail, replace_container, notes, enabled, min_expansion)
SELECT 1710000000 + i.id, i.Name, 75, 0, 1, 0, 'Fork F141', 1, 16
  FROM (SELECT 109080 AS base UNION ALL SELECT 109580 UNION ALL SELECT 110080 UNION ALL SELECT 110580
        UNION ALL SELECT 111080 UNION ALL SELECT 111380 UNION ALL SELECT 111680) AS s
  JOIN items AS i ON i.id BETWEEN s.base AND s.base + 111
 WHERE NOT EXISTS (SELECT 1 FROM tradeskill_recipe AS r WHERE r.id = 1710000000 + i.id);

INSERT INTO tradeskill_recipe (id, name, tradeskill, trivial, nofail, replace_container, notes, enabled, min_expansion)
SELECT 1711000000 + i.id, i.Name, 75, 0, 1, 0, 'Fork F141', 1, 16
  FROM (SELECT 109080 AS base UNION ALL SELECT 109580 UNION ALL SELECT 110080 UNION ALL SELECT 110580
        UNION ALL SELECT 111080 UNION ALL SELECT 111380 UNION ALL SELECT 111680) AS s
  JOIN (SELECT 28 AS o UNION ALL SELECT 63 UNION ALL SELECT 70 UNION ALL SELECT 98
        UNION ALL SELECT 112 UNION ALL SELECT 113 UNION ALL SELECT 114 UNION ALL SELECT 115) AS w ON 1 = 1
  JOIN items AS i ON i.id = s.base + w.o
 WHERE NOT EXISTS (SELECT 1 FROM tradeskill_recipe AS r WHERE r.id = 1711000000 + i.id);

-- Templates. Rows: 1 the template, 2 its pattern or mold (item id - 15349), 3 silk,
-- pelt or ore, 4 chemicals, 5 filament or coal, 6 the tool, returned either way, 7 the container.
INSERT INTO tradeskill_recipe_entries (id, recipe_id, item_id, successcount, failcount, componentcount, iscontainer)
SELECT 1720000000 + 10 * i.id + n.k, 1710000000 + i.id,
       CASE n.k WHEN 1 THEN i.id WHEN 2 THEN i.id - 15349
                WHEN 3 THEN CASE WHEN i.id < 49859 THEN 48892 WHEN i.id < 49871 THEN 48163 ELSE 48162 END
                WHEN 4 THEN CASE WHEN i.id < 49859 THEN 34548 WHEN i.id < 49871 THEN 34547 ELSE 34546 END
                WHEN 5 THEN CASE WHEN i.id < 49871 THEN 34495 ELSE 34480 END
                WHEN 6 THEN CASE WHEN i.id < 49871 THEN 34914 ELSE 10489 END
                ELSE CASE WHEN i.id < 49871 THEN 16 ELSE 17 END END,
       CASE WHEN n.k IN (1, 6) THEN 1 ELSE 0 END, CASE n.k WHEN 6 THEN 1 ELSE 0 END,
       CASE WHEN n.k IN (1, 7) THEN 0 WHEN n.k = 3 THEN s.amount * CASE WHEN i.id < 49859 THEN 2 ELSE 1 END ELSE 1 END,
       CASE n.k WHEN 7 THEN 1 ELSE 0 END
  FROM items AS i
  JOIN (SELECT 0 AS k, 2 AS amount UNION ALL SELECT 1, 1 UNION ALL SELECT 2, 1 UNION ALL SELECT 3, 3
        UNION ALL SELECT 4, 2 UNION ALL SELECT 5, 3 UNION ALL SELECT 6, 2 UNION ALL SELECT 7, 2
        UNION ALL SELECT 8, 1 UNION ALL SELECT 9, 1 UNION ALL SELECT 10, 3 UNION ALL SELECT 11, 2) AS s
    ON s.k = CASE WHEN i.id < 49850 THEN i.id - 49846 WHEN i.id < 49859 THEN i.id - 49847 WHEN i.id < 49871 THEN i.id - 49859 WHEN i.id < 49883 THEN i.id - 49871 ELSE i.id - 49883 END
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4 UNION ALL SELECT 5 UNION ALL SELECT 6 UNION ALL SELECT 7) AS n ON 1 = 1
 WHERE i.id BETWEEN 49846 AND 49894
   AND NOT EXISTS (SELECT 1 FROM tradeskill_recipe_entries AS e WHERE e.recipe_id = 1710000000 + i.id);

-- Pieces. Clay runs hands, wrist, arms, feet, legs, chest, head. A silk template
-- after the cap sits one id later, because the tunic is skipped for the robe.
INSERT INTO tradeskill_recipe_entries (id, recipe_id, item_id, successcount, componentcount, iscontainer)
SELECT 1720000000 + 10 * i.id + n.k, 1710000000 + i.id,
       CASE n.k WHEN 1 THEN i.id WHEN 2 THEN s.clay + p.clay
                WHEN 3 THEN c.template + p.template + CASE WHEN c.template = 49846 AND p.template > 0 THEN 1 ELSE 0 END
                WHEN 4 THEN c.agent ELSE 22 END,
       CASE n.k WHEN 1 THEN 1 ELSE 0 END, CASE WHEN n.k IN (2, 3, 4) THEN 1 ELSE 0 END, CASE n.k WHEN 5 THEN 1 ELSE 0 END
  FROM (SELECT 109080 AS base, 47573 AS clay UNION ALL SELECT 109580, 47580 UNION ALL SELECT 110080, 47587 UNION ALL SELECT 110580, 47594
        UNION ALL SELECT 111080, 47601 UNION ALL SELECT 111380, 47608 UNION ALL SELECT 111680, 47615) AS s
  JOIN items AS i ON i.id BETWEEN s.base AND s.base + 111
  JOIN (SELECT 1 AS class, 49883 AS template, 47622 AS agent UNION ALL SELECT 2, 49883, 47628 UNION ALL SELECT 4, 49883, 47624
        UNION ALL SELECT 8, 49871, 47629 UNION ALL SELECT 16, 49883, 47626 UNION ALL SELECT 32, 49859, 47629
        UNION ALL SELECT 64, 49859, 47624 UNION ALL SELECT 128, 49883, 47625 UNION ALL SELECT 256, 49871, 47622
        UNION ALL SELECT 512, 49871, 47628 UNION ALL SELECT 1024, 49846, 47626 UNION ALL SELECT 2048, 49846, 47623
        UNION ALL SELECT 4096, 49846, 47627 UNION ALL SELECT 8192, 49846, 47625 UNION ALL SELECT 16384, 49859, 47627
        UNION ALL SELECT 32768, 49871, 47623) AS c ON c.class = i.classes
  JOIN (SELECT 4 AS slot, 6 AS clay, 0 AS template UNION ALL SELECT 131072, 5, 3 UNION ALL SELECT 128, 2, 7 UNION ALL SELECT 1536, 1, 8
        UNION ALL SELECT 4096, 0, 9 UNION ALL SELECT 262144, 4, 10 UNION ALL SELECT 524288, 3, 11) AS p ON p.slot = i.slots
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4 UNION ALL SELECT 5) AS n ON 1 = 1
 WHERE NOT EXISTS (SELECT 1 FROM tradeskill_recipe_entries AS e WHERE e.recipe_id = 1710000000 + i.id);

-- Wrist swaps for Shadow Knights, Shamans, Necromancers and Beastlords.
INSERT INTO tradeskill_recipe_entries (id, recipe_id, item_id, successcount, componentcount, iscontainer)
SELECT 1730000000 + 10 * (s.base + w.product) + n.k, 1711000000 + s.base + w.product,
       CASE n.k WHEN 1 THEN s.base + w.product WHEN 2 THEN s.base + w.source ELSE 47630 END,
       CASE n.k WHEN 1 THEN 1 ELSE 0 END, CASE n.k WHEN 2 THEN 1 ELSE 0 END, CASE n.k WHEN 3 THEN 1 ELSE 0 END
  FROM (SELECT 109080 AS base UNION ALL SELECT 109580 UNION ALL SELECT 110080 UNION ALL SELECT 110580
        UNION ALL SELECT 111080 UNION ALL SELECT 111380 UNION ALL SELECT 111680) AS s
  JOIN (SELECT 28 AS product, 112 AS source UNION ALL SELECT 63, 113 UNION ALL SELECT 70, 114 UNION ALL SELECT 98, 115
        UNION ALL SELECT 112, 28 UNION ALL SELECT 113, 63 UNION ALL SELECT 114, 70 UNION ALL SELECT 115, 98) AS w ON 1 = 1
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3) AS n ON 1 = 1
  JOIN tradeskill_recipe AS r ON r.id = 1711000000 + s.base + w.product
 WHERE NOT EXISTS (SELECT 1 FROM tradeskill_recipe_entries AS e WHERE e.recipe_id = r.id);

DELETE FROM tradeskill_recipe WHERE id IN (SELECT d.id FROM (
  SELECT DISTINCT r.id FROM tradeskill_recipe AS r
    JOIN tradeskill_recipe_entries AS p ON p.recipe_id = r.id AND p.successcount > 0 AND p.componentcount = 0
    JOIN tradeskill_recipe_entries AS q ON q.item_id = p.item_id AND q.successcount > 0 AND q.recipe_id NOT BETWEEN 1710000000 AND 1715103032
    JOIN tradeskill_recipe AS o ON o.id = q.recipe_id AND o.enabled = 1
    JOIN tradeskill_recipe_entries AS c ON c.recipe_id = o.id AND c.iscontainer = 1
   WHERE (r.id BETWEEN 1710049846 AND 1710049894 OR r.id BETWEEN 1710109080 AND 1710111795 OR r.id BETWEEN 1711109080 AND 1711111795)
     AND (SELECT SUM(x.item_id * x.componentcount) FROM tradeskill_recipe_entries AS x WHERE x.recipe_id = r.id)
       = (SELECT SUM(y.item_id * y.componentcount) FROM tradeskill_recipe_entries AS y WHERE y.recipe_id = o.id)
) AS d);

DELETE FROM tradeskill_recipe_entries
 WHERE (recipe_id BETWEEN 1710049846 AND 1710049894 OR recipe_id BETWEEN 1710109080 AND 1710111795 OR recipe_id BETWEEN 1711109080 AND 1711111795)
   AND NOT EXISTS (SELECT 1 FROM tradeskill_recipe AS r WHERE r.id = tradeskill_recipe_entries.recipe_id);
)LVL85V630_0";
  return s;
}();
