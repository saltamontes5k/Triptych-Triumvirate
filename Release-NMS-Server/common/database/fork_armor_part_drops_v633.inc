// Generated 2026-12-30 from utils/sql/20261230_fork_armor_part_drops_v633.sql (keep in sync).
// Ported from Russianranger/Triptych-Triumvirate fork fix F143 (rr/main tip d3b4e7162).
inline const std::string kForkArmorPartDropsV633 = [] {
  std::string s;
  s += R"LVL85V633_0(-- v633 (2026-12-30) -- Seeds essence and Underfoot clay drops (fork F143).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F143:
--   Release-NMS-Server/utils/sql/fork/2026_12_22_armor_part_drops.sql
--   (rr/main tip d3b4e7162). Original fork notes follow.
--
-- Twin: utils/sql/20261230_fork_armor_part_drops_v633.sql (keep in sync).
-- Compiled include: common/database/fork_armor_part_drops_v633.inc.
-- Rollback: utils/sql/20261230_fork_armor_part_drops_v633_rollback.sql.
-- The fork's read-only VERIFY query is the manifest check (kept out of
-- this write body).
--
-- Local fork-range note: the fork-range predicate used by the retire DELETE
-- and VERIFY now means 1710000000..1710002901 plus 1711003000..1711003901.
-- That keeps v634 (F145) lootdrops out of the "upstream" set while not
-- treating local v627 lootdrop 1710003001 as a fork row.
-- Preflight (custom 629): 96 named-monster entries; 63 match id+name+loottable
-- and lack an essence drop, mapping to 63 distinct loottables. The migration
-- links those 63 tables, creates 25 essence
-- lootdrops + 4 clay lootdrops, 108 lootdrop entries, 4 clay loottables and
-- 4 global_loot rows. The fork VERIFY returns 135 rows before and 0 after.
--
-- F143. Where the parts for the Seeds and Underfoot class armor come from. Of the 40
-- essences only 10 drop in the December 1 release (five named monsters), and of the 49
-- clays 22, so most of the armor could not be started.
--   Seeds essences  33 percent, one essence, on the 96 named monsters the drop lists
--                   name and this database spawns without one. Each keeps its own prefix.
--   Underfoot clay  2 percent, one clay of the zone's material, from anything of level 82
--                   and up. Most Underfoot named monsters do not exist here yet, so the
--                   zones carry the drops instead.
-- The rate is the probability column of loottable_entries, in the rows whose lootdrop_id
-- is 1710000011 to 1710000035 (essences) and 1710000101 to 1710000104 (clay). A changed
-- rate stays. Raid essences and raid clay are in the raid chest file (F144).
--
-- Essence lootdrops: 1710000000 + 10 * theme + prefix. Themes 1 Seminal, 2 Medial,
-- 3 Eternal, 4 Primeval, 5 Coeval. Prefixes 1 Fractured (wrists, hands), 2 Warped (feet,
-- head), 3 Distorted (arms, legs), 4 Phased (chest), 5 any. If upstream later gives a
-- monster an essence of its own, ours goes.

INSERT INTO lootdrop (id, name)
SELECT 1710000000 + 10 * t.k + p.k, CONCAT('Fork ', t.name, ' ', p.name, ' essence')
  FROM (SELECT 1 AS k, 'Seminal' AS name UNION ALL SELECT 2, 'Medial' UNION ALL SELECT 3, 'Eternal' UNION ALL SELECT 4, 'Primeval' UNION ALL SELECT 5, 'Coeval') AS t
  JOIN (SELECT 1 AS k, 'Fractured' AS name UNION ALL SELECT 2, 'Warped' UNION ALL SELECT 3, 'Distorted' UNION ALL SELECT 4, 'Phased' UNION ALL SELECT 5, 'any') AS p ON 1 = 1
 WHERE NOT EXISTS (SELECT 1 FROM lootdrop AS d WHERE d.id = 1710000000 + 10 * t.k + p.k);

INSERT INTO lootdrop_entries (lootdrop_id, item_id, item_charges, equip_item, chance, multiplier)
SELECT 1710000000 + 10 * t.k + p.k, i.id, 1, 0, CASE p.k WHEN 5 THEN CASE (i.id - 103001) % 4 WHEN 0 THEN 18.75 WHEN 3 THEN 6.25 ELSE 12.5 END ELSE 50 END, 1
  FROM (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4 UNION ALL SELECT 5) AS t
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4 UNION ALL SELECT 5) AS p ON 1 = 1
  JOIN items AS i ON i.id BETWEEN 103001 + 8 * (t.k - 1) AND 103008 + 8 * (t.k - 1) AND (p.k = 5 OR (i.id - 103001) % 4 = p.k - 1)
 WHERE NOT EXISTS (SELECT 1 FROM lootdrop_entries AS e WHERE e.lootdrop_id = 1710000000 + 10 * t.k + p.k);

INSERT INTO loottable_entries (loottable_id, lootdrop_id, multiplier, droplimit, mindrop, probability)
SELECT DISTINCT n.loottable_id, 1710000000 + m.part, 1, 1, 1, 33
  FROM (SELECT 1120002073 AS npc, 'an_ancient_bonegrinder' AS name, 13 AS part UNION ALL SELECT 1120002074, 'Battleguard_Gauntas', 11
        UNION ALL SELECT 1120002075, 'Blackblade_Lorkis', 11 UNION ALL SELECT 1120002076, 'Darkcoil_the_Constrictor', 12
        UNION ALL SELECT 1120002077, 'Festersting_the_Diminutive', 13 UNION ALL SELECT 1120002078, 'Fluttershade', 11
        UNION ALL SELECT 1120002079, 'Jracsza_the_Feral', 13 UNION ALL SELECT 1120002080, 'Naskado_the_Demented', 12
        UNION ALL SELECT 1120002081, 'Oracle_Vro`Zok', 12
        UNION ALL SELECT 1120002082, 'Aquadominus_Selestian', 13 UNION ALL SELECT 1120002083, 'Assistant_Librarian_Krekn', 12
        UNION ALL SELECT 1120002084, 'Chief_Groundskeeper_Dralnit', 11 UNION ALL SELECT 1120002085, 'Corrupted_Sentinel', 15
        UNION ALL SELECT 1120002086, 'Grellik_Master_of_Torments', 14 UNION ALL SELECT 1120002087, 'Hesila_Preceptor_of_Kaesora', 14
        UNION ALL SELECT 1120002088, 'Library_Director_Eslisar', 14 UNION ALL SELECT 1120002089, 'Skeleton_Keymaster', 11
        UNION ALL SELECT 1120002091, 'Teacher''s_Pet', 12 UNION ALL SELECT 1120002092, 'Thisla_Twinskull_Matron', 11
        UNION ALL SELECT 1120002093, 'Blademaster_Kraszen', 14 UNION ALL SELECT 1120002094, 'Eazack_the_Cruel', 14
        UNION ALL SELECT 1120002096, 'Imperial_Enforcer', 12 UNION ALL SELECT 1120002097, 'Lich_Guardian_Ssicroz', 13
        UNION ALL SELECT 1120002098, 'Numbing_Construct', 15 UNION ALL SELECT 1120002099, 'Toriss_the_Protector', 15
        UNION ALL SELECT 1120002100, 'Bite', 15 UNION ALL SELECT 1120002101, 'Consersa', 13 UNION ALL SELECT 1120002102, 'Cosensal', 12
        UNION ALL SELECT 1120002103, 'Estar', 12 UNION ALL SELECT 1120002104, 'Isinente', 11 UNION ALL SELECT 1120002105, 'Lieutenant_Tenante', 14
        UNION ALL SELECT 1120002106, 'Louko', 11 UNION ALL SELECT 1120002107, 'Mordid', 11 UNION ALL SELECT 1120002108, 'Oracao', 13
        UNION ALL SELECT 1120002109, 'Protector_Hilith', 15
        UNION ALL SELECT 1120002110, 'Borskar', 25 UNION ALL SELECT 1120002111, 'Brusk_of_Oggok', 22 UNION ALL SELECT 1120002112, 'Captain_Tregenek', 22
        UNION ALL SELECT 1120002113, 'Frundil', 23 UNION ALL SELECT 1120002114, 'Graknar_the_Bull', 25 UNION ALL SELECT 1120002115, 'Griddunk', 21
        UNION ALL SELECT 1120002116, 'Kuris_the_Garbage_Eater', 21 UNION ALL SELECT 1120002118, 'Tonkk_the_Axestopper', 22
        UNION ALL SELECT 1120002119, 'Treblor_the_Slasher', 25 UNION ALL SELECT 1120002120, 'Ulgren_Vith', 23
        UNION ALL SELECT 1120002121, 'Vessa_the_Oracle', 21 UNION ALL SELECT 1120002122, 'Vruten_the_Intendant', 23
        UNION ALL SELECT 1120002123, 'Auliggis', 22 UNION ALL SELECT 1120002124, 'Crystalline_Auridont', 24
        UNION ALL SELECT 1120002125, 'Crystalline_Pyrodont', 24 UNION ALL SELECT 1120002126, 'Crystalline_Thaumadont', 24
        UNION ALL SELECT 1120002127, 'Ezal', 23 UNION ALL SELECT 1120002128, 'Felsa_Kabbek', 22 UNION ALL SELECT 1120002129, 'Fracture', 25
        UNION ALL SELECT 1120002130, 'General_Grusix', 21 UNION ALL SELECT 1120002131, 'Gradd_the_Mutineer', 23
        UNION ALL SELECT 1120002132, 'Mauk_Peskysnout', 23 UNION ALL SELECT 1120002133, 'Perd_Kraknakk', 22
        UNION ALL SELECT 1120002134, 'Provost_Vokk_Raskk', 21 UNION ALL SELECT 1120002135, 'Reuk_the_Portal_Tender', 21
        UNION ALL SELECT 1120002136, 'Shem_Saldon', 21 UNION ALL SELECT 1120002137, 'Slaukk_the_Messcook', 22 UNION ALL SELECT 1120002138, 'Uk', 23
        UNION ALL SELECT 1120002139, 'Glithos', 22 UNION ALL SELECT 1120002140, 'Glutch_the_Heap', 23 UNION ALL SELECT 1120002141, 'The_Rathe_Librarian', 23
        UNION ALL SELECT 1120002142, 'Yoz`an_the_Ritualist', 24
        UNION ALL SELECT 1120002143, 'Chaxyl', 35 UNION ALL SELECT 1120002144, 'Emlyxi', 31 UNION ALL SELECT 1120002145, 'Klygg', 33
        UNION ALL SELECT 1120002146, 'Kyris', 32 UNION ALL SELECT 1120002147, 'Naddik', 31 UNION ALL SELECT 1120002148, 'Noddri', 32
        UNION ALL SELECT 1120002149, 'Pherin_the_Traitor', 31 UNION ALL SELECT 1120002150, 'Taath', 33 UNION ALL SELECT 1120002151, 'Thangrel', 31
        UNION ALL SELECT 1120002153, 'Cythkes', 32 UNION ALL SELECT 1120002154, 'Maxantxora', 33 UNION ALL SELECT 1120002155, 'Txenn', 31
        UNION ALL SELECT 1120002156, 'Ulkat', 31 UNION ALL SELECT 1120002157, 'Xangef', 32 UNION ALL SELECT 1120002158, 'Xoneua', 33
        UNION ALL SELECT 1120002159, 'Attendant_Xixkt', 35 UNION ALL SELECT 1120002160, 'Bazu_Warsmasher', 34 UNION ALL SELECT 1120002161, 'Chainrender', 35
        UNION ALL SELECT 1120002162, 'Deathstalker', 35 UNION ALL SELECT 1120002163, 'Dire_Feran_Mindrender', 34
        UNION ALL SELECT 1120002164, 'Hexxt_Shadowslayer', 33 UNION ALL SELECT 1120002165, 'Hexxt_Soulhunter', 34
        UNION ALL SELECT 1120002166, 'Noc_Bloodswarmer', 32 UNION ALL SELECT 1120002167, 'Overlord_Gevalark_the_Dread', 33
        UNION ALL SELECT 1120002168, 'Pixxt_Darkhammer', 32 UNION ALL SELECT 1120002169, 'Pixxt_Deathbinder', 32
        UNION ALL SELECT 1120002170, 'Spikemangler', 35 UNION ALL SELECT 1120002171, 'Veltarik', 34
        UNION ALL SELECT 1120002152, 'Beguiler_Chandra', 35) AS m
  JOIN npc_types AS n ON n.id = m.npc AND n.name = m.name AND n.loottable_id > 0
 WHERE NOT EXISTS (SELECT 1 FROM loottable_entries AS t JOIN lootdrop_entries AS e ON e.lootdrop_id = t.lootdrop_id
                    WHERE t.loottable_id = n.loottable_id AND e.item_id BETWEEN 103001 AND 103040)
   AND NOT EXISTS (SELECT 1 FROM loottable_entries AS x WHERE x.loottable_id = n.loottable_id AND x.lootdrop_id = 1710000000 + m.part);

DELETE FROM loottable_entries
 WHERE lootdrop_id BETWEEN 1710000011 AND 1710000035
   AND loottable_id IN (SELECT d.id FROM (SELECT DISTINCT t.loottable_id AS id FROM loottable_entries AS t JOIN lootdrop_entries AS e ON e.lootdrop_id = t.lootdrop_id
                                           WHERE e.item_id BETWEEN 103001 AND 103040 AND t.lootdrop_id NOT BETWEEN 1710000000 AND 1710002901 AND t.lootdrop_id NOT BETWEEN 1711003000 AND 1711003901) AS d);

-- Clay. The four materials that drop outside raids: 1 Stellite, 2 Celestrium,
-- 3 Vitallium, 4 Damascite. Zones by number: 480 Brell's Rest, 481 Fungal Forest,
-- 482 Underquarry, 483 Cooling Chamber, 484 Shining City, 485 Arthicrex, 486 Foundation,
-- 487 Lichen Creep, 488 Pellucid Grotto, 489 Volska's Husk, 490 Brell's Temple,
-- 491 Convorteum.
INSERT INTO lootdrop (id, name)
SELECT 1710000100 + m.k, CONCAT('Fork ', m.name, ' clay')
  FROM (SELECT 1 AS k, 'Stellite' AS name UNION ALL SELECT 2, 'Celestrium' UNION ALL SELECT 3, 'Vitallium' UNION ALL SELECT 4, 'Damascite') AS m
 WHERE NOT EXISTS (SELECT 1 FROM lootdrop AS d WHERE d.id = 1710000100 + m.k);

INSERT INTO lootdrop_entries (lootdrop_id, item_id, item_charges, equip_item, chance, multiplier)
SELECT 1710000100 + m.k, i.id, 1, 0, 10, 1
  FROM (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4) AS m
  JOIN items AS i ON i.id BETWEEN 47566 + 7 * m.k AND 47572 + 7 * m.k
)LVL85V633_0";
  s += R"LVL85V633_1( WHERE NOT EXISTS (SELECT 1 FROM lootdrop_entries AS e WHERE e.lootdrop_id = 1710000100 + m.k);

INSERT INTO loottable (id, name)
SELECT 1710000100 + m.k, CONCAT('Fork ', m.name, ' clay')
  FROM (SELECT 1 AS k, 'Stellite' AS name UNION ALL SELECT 2, 'Celestrium' UNION ALL SELECT 3, 'Vitallium' UNION ALL SELECT 4, 'Damascite') AS m
 WHERE NOT EXISTS (SELECT 1 FROM loottable AS t WHERE t.id = 1710000100 + m.k);

INSERT INTO loottable_entries (loottable_id, lootdrop_id, multiplier, droplimit, mindrop, probability)
SELECT d.id, d.id, 1, 1, 1, 2
  FROM lootdrop AS d
 WHERE d.id BETWEEN 1710000101 AND 1710000104
   AND NOT EXISTS (SELECT 1 FROM loottable_entries AS t WHERE t.loottable_id = d.id);

INSERT INTO global_loot (id, description, loottable_id, enabled, min_level, max_level, zone)
SELECT 1710000100 + m.k, CONCAT('Fork ', m.name, ' clay'), 1710000100 + m.k, 1, 82, 0, m.zones
  FROM (SELECT 1 AS k, 'Stellite' AS name, '480|483|488' AS zones UNION ALL SELECT 2, 'Celestrium', '482|485|486'
        UNION ALL SELECT 3, 'Vitallium', '481|484|487|490' UNION ALL SELECT 4, 'Damascite', '489|491') AS m
 WHERE NOT EXISTS (SELECT 1 FROM global_loot AS g WHERE g.id = 1710000100 + m.k);
)LVL85V633_1";
  return s;
}();
