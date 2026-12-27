// Generated 2026-12-26 from utils/sql/20261226_fork_crystallos_raid_chests_v620.sql (keep in sync).
inline const std::string kForkCrystallosRaidChestsV620 = R"RF620(-- v620 (2026-12-26) -- Crystallos raid chest loot (fork F146).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F146 (fork commit
-- 792442e16). Nine of the ten Crystallos raid chests pointed at loot tables
-- belonging to Guardian clockwork monsters; Kerafyrm's chest pointed at a
-- table that did not exist. Give each chest its own table (1710002000-
-- 1710002009) with the official items and a chance at a Prismatic Faycite
-- (1710002901), leaving the clockwork tables untouched. Chests already
-- pointed elsewhere are not changed. The verification query lists
-- unresolved chests and empty drop lists.

INSERT INTO loottable (id, name, mincash, maxcash)
SELECT 1710002000 + n.id - 446260, CONCAT('Fork raid ', n.name), 20000, 40000
  FROM npc_types AS n
 WHERE n.id BETWEEN 446260 AND 446269
   AND NOT EXISTS (SELECT 1 FROM loottable AS t WHERE t.id = 1710002000 + n.id - 446260);

INSERT INTO lootdrop (id, name)
SELECT 1710002000 + 10 * (n.id - 446260) + p.k, CONCAT('Fork raid ', n.name, ' ', p.k)
  FROM npc_types AS n
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3) AS p ON p.k < 3 OR n.id = 446269
 WHERE n.id BETWEEN 446260 AND 446269
   AND NOT EXISTS (SELECT 1 FROM lootdrop AS d WHERE d.id = 1710002000 + 10 * (n.id - 446260) + p.k);

INSERT INTO lootdrop (id, name)
SELECT s.id, 'Fork raid Prismatic Faycite'
  FROM (SELECT 1710002901 AS id) AS s
 WHERE NOT EXISTS (SELECT 1 FROM lootdrop AS d WHERE d.id = s.id);

INSERT INTO lootdrop_entries (lootdrop_id, item_id, item_charges, equip_item, chance, multiplier)
SELECT 1710002000 + m.part, i.id, 1, 0, 10, 1
  FROM (SELECT 1 AS part, 102621 AS item UNION ALL SELECT 2, 102628 UNION ALL SELECT 1, 102640 UNION ALL SELECT 2, 102647 UNION ALL SELECT 1, 102661
        UNION ALL SELECT 11, 102627 UNION ALL SELECT 12, 102637 UNION ALL SELECT 11, 102639 UNION ALL SELECT 12, 102646 UNION ALL SELECT 11, 102659
        UNION ALL SELECT 21, 102636 UNION ALL SELECT 22, 102643 UNION ALL SELECT 21, 102645 UNION ALL SELECT 22, 102656 UNION ALL SELECT 21, 102657
        UNION ALL SELECT 31, 102622 UNION ALL SELECT 32, 102638 UNION ALL SELECT 31, 102644 UNION ALL SELECT 32, 102648 UNION ALL SELECT 31, 102662
        UNION ALL SELECT 41, 102590 UNION ALL SELECT 42, 102591 UNION ALL SELECT 41, 102599 UNION ALL SELECT 42, 102604 UNION ALL SELECT 41, 102611
        UNION ALL SELECT 42, 102625 UNION ALL SELECT 41, 102653 UNION ALL SELECT 42, 102665 UNION ALL SELECT 51, 102592 UNION ALL SELECT 52, 102597
        UNION ALL SELECT 51, 102598 UNION ALL SELECT 52, 102605 UNION ALL SELECT 51, 102612 UNION ALL SELECT 52, 102626 UNION ALL SELECT 51, 102651
        UNION ALL SELECT 52, 102663 UNION ALL SELECT 61, 102594 UNION ALL SELECT 62, 102600 UNION ALL SELECT 61, 102607 UNION ALL SELECT 62, 102608
        UNION ALL SELECT 61, 102613 UNION ALL SELECT 62, 102618 UNION ALL SELECT 61, 102630 UNION ALL SELECT 62, 102660 UNION ALL SELECT 71, 102595
        UNION ALL SELECT 72, 102601 UNION ALL SELECT 71, 102609 UNION ALL SELECT 72, 102614 UNION ALL SELECT 71, 102616 UNION ALL SELECT 72, 102619
        UNION ALL SELECT 71, 102634 UNION ALL SELECT 72, 102649 UNION ALL SELECT 81, 102596 UNION ALL SELECT 82, 102602 UNION ALL SELECT 81, 102610
        UNION ALL SELECT 82, 102617 UNION ALL SELECT 81, 102620 UNION ALL SELECT 82, 102623 UNION ALL SELECT 81, 102632 UNION ALL SELECT 82, 102654
        UNION ALL SELECT 81, 102658 UNION ALL SELECT 91, 102593 UNION ALL SELECT 92, 102603 UNION ALL SELECT 93, 102606 UNION ALL SELECT 91, 102615
        UNION ALL SELECT 92, 102624 UNION ALL SELECT 93, 102629 UNION ALL SELECT 91, 102631 UNION ALL SELECT 92, 102633 UNION ALL SELECT 93, 102635
        UNION ALL SELECT 91, 102641 UNION ALL SELECT 92, 102642 UNION ALL SELECT 93, 102650 UNION ALL SELECT 91, 102652 UNION ALL SELECT 92, 102655
        UNION ALL SELECT 93, 102664 UNION ALL SELECT 91, 102666 UNION ALL SELECT 92, 102667 UNION ALL SELECT 93, 102620) AS m
  JOIN items AS i ON i.id = m.item
 WHERE NOT EXISTS (SELECT 1 FROM lootdrop_entries AS e WHERE e.lootdrop_id = 1710002000 + m.part);

INSERT INTO lootdrop_entries (lootdrop_id, item_id, item_charges, equip_item, chance, multiplier)
SELECT 1710002901, i.id, 1, 0, 10, 1
  FROM items AS i
 WHERE i.id = 37445
   AND NOT EXISTS (SELECT 1 FROM lootdrop_entries AS e WHERE e.lootdrop_id = 1710002901);

INSERT INTO loottable_entries (loottable_id, lootdrop_id, multiplier, droplimit, mindrop, probability)
SELECT t.id, d.id, 1, 1, 1, CASE d.id WHEN 1710002901 THEN 50 ELSE 100 END
  FROM npc_types AS n
  JOIN loottable AS t ON t.id = 1710002000 + n.id - 446260
  JOIN lootdrop AS d ON d.id BETWEEN 1710002001 + 10 * (n.id - 446260) AND 1710002009 + 10 * (n.id - 446260) OR d.id = 1710002901
 WHERE n.id BETWEEN 446260 AND 446269
   AND NOT EXISTS (SELECT 1 FROM loottable_entries AS x WHERE x.loottable_id = t.id);

UPDATE npc_types
   SET loottable_id = 1710002000 + id - 446260
 WHERE id BETWEEN 446260 AND 446269
   AND loottable_id = 1520007901 + id - 446260
   AND name LIKE 'Treasure%';

-- VERIFY (read-only): lists Crystallos chests still on a clockwork's table or on an empty one, and empty drop lists
SELECT n.id, n.name, n.loottable_id
  FROM npc_types AS n
 WHERE n.id BETWEEN 446260 AND 446269
   AND (n.loottable_id = 1520007901 + n.id - 446260
        OR (n.loottable_id BETWEEN 1710002000 AND 1710002009
            AND NOT EXISTS (SELECT 1 FROM loottable_entries AS t JOIN lootdrop_entries AS e ON e.lootdrop_id = t.lootdrop_id WHERE t.loottable_id = n.loottable_id)))
UNION ALL
SELECT d.id, d.name, 0
  FROM lootdrop AS d
 WHERE d.id BETWEEN 1710002000 AND 1710002999
   AND NOT EXISTS (SELECT 1 FROM lootdrop_entries AS e WHERE e.lootdrop_id = d.id);
)RF620";
