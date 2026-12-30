// Generated 2026-12-30 from utils/sql/20261230_bazaar_merc_liaison_v640.sql (keep in sync).
// Fork F159 from Russianranger/Triptych-Triumvirate (credit and port notes in the twin header below).
inline const std::string kForkBazaarMercLiaisonV640 =
	std::string(R"F159MERC640(-- v640 (2026-12-30) -- Bazaar mercenary liaison limited to Apprentice and
-- Journeyman mercenaries (fork F159).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F159:
-- Release-NMS-Server/utils/sql/fork/2026_12_26_bazaar_merc_liaison.sql
-- (fork commits 2cdc99589 and a5f61e9b2, fork tip d3b4e7162). Credit:
-- Russianranger/Triptych-Triumvirate.
--
-- The release has liaisons only in the Plane of Knowledge and Crescent Reach.
-- The progression keeps those shut until the five Luclin bosses and
-- Deathknell are down, so the first mercenary came at about level 60. The
-- Bazaar is open from the start, and mercenaries have stats from level 1.
--
-- Mercenary Captain Merrick stands outside the south wall of the east bank,
-- on the way in from the Nexus, near A Little Bird. He has a list of his own:
-- the Apprentice and Journeyman mercenaries (proficiency 1 and 2) of the
-- human liaisons in the Plane of Knowledge (list 1). Master and Legendary
-- ones would be too strong from level 1 and stay with those liaisons.
-- Tiers, prices and contract slots work as they do there.
--
-- Nothing is added while another liaison already stands in the Bazaar. A row
-- that is there stays as it is, so he can be moved or given another list. A
-- liaison with more than MAX_MERC (100) mercenaries shows none at all, so
-- give him one list, not two.
--
-- Ids: 1700000100 for the NPC, his list, the spawn group and the spawn point.
--
-- Twin: utils/sql/20261230_bazaar_merc_liaison_v640.sql (keep in sync).
-- Compiled copy: common/database/fork_bazaar_merc_liaison_v640.inc
--   (generated from the twin, manifest entry v640).
-- Rollback: utils/sql/20261230_bazaar_merc_liaison_v640_rollback.sql (manual,
--   removes only the rows this migration added).
--
-- The manifest check (condition "not_empty") is the VERIFY query at the end:
-- it returns one row while no working liaison stands in the Bazaar, and no
-- rows once Merrick offers 1 to 100 mercenaries. Every INSERT is guarded, so
-- a second run changes no rows and local changes to him stay.
--
-- Live-DB preflight (2026-12-30, read-only):
--   * no class-71 liaison in bazaar (any version)
--   * id 1700000100 free in npc_types, spawngroup, spawnentry, spawn2,
--     merc_merchant_templates, merc_merchant_entries and
--     merc_merchant_template_entries (all counts 0)
--   * template 1 exists: 56 entries, 40 of them proficiency 1-2 (20 + 20),
--     all 40 with merc_npc_types rows
--   * (100, -816, 3.13) is not occupied: same z as A_Little_Bird at (75,
--     -816, 3.13), 25u from it, and 13.2u from Banker_Layla and 14.8u from
--     Banker_Lane (those two at z 4.85), so no spawn2 row is within 13u
--   * Mercs:AllowMercs = true in rule_values
--
-- Statements below are the fork tip SQL verbatim from its first INSERT to the
-- end of the VERIFY query.
-- ============================================================================

INSERT INTO npc_types (id, name, lastname, level, race, class, bodytype, hp, gender, texture, size, face, luclin_hairstyle, luclin_haircolor,
                       luclin_eyecolor, luclin_eyecolor2, luclin_beardcolor, luclin_beard, findable, special_abilities)
SELECT 1700000100, 'Mercenary_Captain_Merrick', 'Human Mercenary Liaison', 99, 1, 71, 1, 10791, 0, 3, 6, 0, 0, 0, 0, 0, 0, 255, 1,
       '12,1^13,1^14,1^15,1^16,1^17,1^18,1^19,1^20,1^21,1^22,1^23,1^24,1^25,1^28,1^31,1^35,1^39,1^46,1'
  FROM merc_merchant_templates AS t
 WHERE t.merc_merchant_template_id = 1
   AND EXISTS (SELECT 1 FROM merc_merchant_template_entries AS e JOIN merc_templates AS m ON m.merc_template_id = e.merc_template_id
                 JOIN merc_types AS g ON g.merc_type_id = m.merc_type_id WHERE e.merc_merchant_template_id = 1 AND g.proficiency_id IN (1, 2))
   AND NOT EXISTS (SELECT 1 FROM npc_types AS n WHERE n.id = 1700000100)
   AND NOT EXISTS (SELECT 1 FROM spawn2 AS s JOIN spawnentry AS e ON e.spawngroupID = s.spawngroupID JOIN npc_types AS n ON n.id = e.npcID
                    WHERE s.zone = 'bazaar' AND s.version = 0 AND n.class = 71);

INSERT INTO merc_merchant_templates (merc_merchant_template_id, name, qglobal)
SELECT 1700000100, 'Bazaar Mercenaries - Captain Merrick', ''
  FROM npc_types AS n
 WHERE n.id = 1700000100 AND n.class = 71
   AND NOT EXISTS (SELECT 1 FROM merc_merchant_entries AS m WHERE m.merchant_id = 1700000100)
   AND NOT EXISTS (SELECT 1 FROM merc_merchant_templates AS t WHERE t.merc_merchant_template_id = 1700000100);

INSERT INTO merc_merchant_entries (merc_merchant_template_id, merchant_id)
SELECT t.merc_merchant_template_id, n.id
  FROM merc_merchant_templates AS t JOIN npc_types AS n ON n.id = 1700000100 AND n.class = 71
 WHERE t.merc_merchant_template_id = 1700000100 AND t.name = 'Bazaar Mercenaries - Captain Merrick'
   AND NOT EXISTS (SELECT 1 FROM merc_merchant_entries AS m WHERE m.merchant_id = 1700000100);

INSERT INTO merc_merchant_template_entries (merc_merchant_template_id, merc_template_id)
SELECT o.merc_merchant_template_id, e.merc_template_id
  FROM merc_merchant_entries AS o
  JOIN merc_merchant_template_entries AS e ON e.merc_merchant_template_id = 1
  JOIN merc_templates AS m ON m.merc_template_id = e.merc_template_id
  JOIN merc_types AS g ON g.merc_type_id = m.merc_type_id AND g.proficiency_id IN (1, 2)
 WHERE o.merchant_id = 1700000100 AND o.merc_merchant_template_id = 1700000100
   AND NOT EXISTS (SELECT 1 FROM merc_merchant_template_entries AS x WHERE x.merc_merchant_template_id = 1700000100)
 ORDER BY e.merc_merchant_template_entry_id;

INSERT INTO spawngroup (id, name)
SELECT 1700000100, 'bazaar_merc_liaison'
  FROM npc_types AS n
 WHERE n.id = 1700000100 AND n.class = 71
   AND NOT EXISTS (SELECT 1 FROM spawngroup AS g WHERE g.id = 1700000100 OR g.name = 'bazaar_merc_liaison');

INSERT INTO spawnentry (spawngroupID, npcID, chance)
SELECT g.id, 1700000100, 100
  FROM spawngroup AS g
 WHERE g.id = 1700000100 AND g.name = 'bazaar_merc_liaison'
   AND NOT EXISTS (SELECT 1 FROM spawnentry AS e WHERE e.spawngroupID = 1700000100);

INSERT INTO spawn2 (id, spawngroupID, zone, version, x, y, z, heading, respawntime, variance, pathgrid)
SELECT 1700000100, e.spawngroupID, 'bazaar', 0, 100, -816, 3.13, 256, 640, 0, 0
  FROM spawnentry AS e
 WHERE e.spawngroupID = 1700000100 AND e.npcID = 1700000100
   AND NOT EXISTS (SELECT 1 FROM spawn2 AS s WHERE s.id = 1700000100 OR s.spawngroupID = 1700000100);

-- VERIFY (read-only): lists the parts there are while no liaison in the Bazaar has 1 to 100 mercenaries to offer
SELECT 'F159 no working mercenary liaison in the Bazaar' AS `check`,
       (SELECT COUNT(*) FROM npc_types AS n WHERE n.id = 1700000100 AND n.class = 71) AS liaison,
       (SELECT COUNT(*) FROM merc_merchant_entries AS m JOIN merc_merchant_template_entries AS l ON l.merc_merchant_template_id = m.merc_merchant_template_id
         WHERE m.merchant_id = 1700000100) AS mercenaries,
       (SELECT COUNT(*) FROM spawn2 AS s JOIN spawnentry AS e ON e.spawngroupID = s.spawngroupID WHERE e.npcID = 1700000100) AS spawns
  FROM DUAL
 WHERE NOT EXISTS (SELECT 1 FROM spawn2 AS s JOIN spawnentry AS e ON e.spawngroupID = s.spawngroupID JOIN npc_types AS n ON n.id = e.npcID
                    WHERE s.zone = 'bazaar' AND s.version = 0 AND n.class = 71
                      AND (SELECT COUNT(*) FROM merc_merchant_entries AS m JOIN merc_merchant_template_entries AS l ON l.merc_merchant_template_id = m.merc_merchant_template_id
                            WHERE m.merchant_id = n.id) BETWEEN 1 AND 100);
)F159MERC640");
