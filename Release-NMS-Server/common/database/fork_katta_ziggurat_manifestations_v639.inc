// Generated 2026-12-30 from utils/sql/20261230_katta_ziggurat_manifestations_v639.sql (keep in sync).
// Credit: Russianranger/Triptych-Triumvirate (fork tip d3b4e7162) for the Katta Castrum portal activation work.
inline const std::string kForkKattaZigguratManifestationsV639 =
	std::string(R"KT639(-- v639 (2026-12-30) -- Katta Castrum portal-key source: ziggurat Chaotic
-- Manifestations for Archarcanist Kirstmycl tasks 600221-600223 (fork F73
-- follow-up).
--
-- Credit: Russianranger/Triptych-Triumvirate (fork tip d3b4e7162) for the
-- Katta Castrum portal activation work (F73 scripts and the key table) and
-- for the fork-fix convention this migration follows.
--
-- The release database spawns the ten #Chaotic_Manifestation templates
-- 246106..246371 only in takd, where they are Takish-Hiz named mobs on
-- loottables 90249-90258. Kattacastrum has no ziggurat manifestations, so
-- the existing kattacastrum/#Chaotic_Manifestation.pl key table never runs
-- there and the 29 portal keys required by tasks 600221-600223 cannot be
-- obtained.
--
-- This migration adds:
--   * ten new npc_types copies 416900-416909, named #Chaotic_Manifestation,
--     with the same levels/HP/melee stats as 246106..246371 and
--     loottable_id 0 (no Takish-Hiz loot). The 246xxx templates and their
--     takd spawns are not changed.
--   * spawngroup 416900 'katta_ziggurat_chaotic_manifestation' carrying the
--     ten copies at chance 10 each (100% total, one manifestation per point).
--   * 27 spawn2 points 416900-416926 in kattacastrum version 0 at the 27
--     abs(x)_abs(y) trigger pairs of kattacastrum/#Chaotic_Manifestation.pl,
--     respawn 640s, variance 0, heading 0.
--
-- Signs and z are reconstructed from the Katta Castrum map, Bonzz's Katta
-- Kastrum Portals key locations (signed X,Y; the script stores abs(X)_abs(Y))
-- and the nearest real Katta spawns. The map mesh does not carry collision
-- for the ziggurat platforms; the invisible `_` portal markers (npc 416103)
-- and nearby platform-level spawns sit 26-50u above the seafloor, and the
-- spawn z values below follow those markers/spawns (see each row). Pairs
-- that share a mirrored ziggurat ring are spread over its quadrants so the
-- 27 points do not stack; all 27 abs pairs are unique and no point is within
-- 8u of an existing Katta spawn. Preflight counts and evidence are in
-- .tmp-fork-audit/katta-applied.md.
--
-- Wand / task 3 simplification: the existing Kirstmycl script still gives the
-- Wand of Portal Stabilization (32895) and task 600223 opens as before, but
-- this migration adds no wand-click or proximity gate and no Chaotic Portal
-- Energy ambush. The manifestations are the key source; killing one at a
-- ziggurat awards the keys its abs pair lists. This follows the local
-- Kirstmycl script and key script ('defeat the manifestations').
--
-- Guarded/idempotent: every insert is skipped when its target id/row already
-- exists, so a re-run changes nothing and local edits are left alone. IDs
-- 416900-416926 in spawn2 and 416900-416909 in npc_types are reserved for
-- this migration.
--
-- Twin: utils/sql/20261230_katta_ziggurat_manifestations_v639.sql (keep in
--   sync).
-- Compiled copy: common/database/fork_katta_ziggurat_manifestations_v639.inc.
-- Rollback: utils/sql/20261230_katta_ziggurat_manifestations_v639_rollback.sql.
-- Manifest snippet: .tmp-fork-audit/katta-manifest.txt.
--
-- VERIFY at the end is the manifest check: it returns one row while any part
-- is missing (including any of the 27 key pairs) and no rows once applied.
--

-- Ten #Chaotic_Manifestation copies: same templates as 246106..246371, loottable_id 0.
INSERT INTO npc_types
	(id, name, lastname, level, race, class, bodytype, hp, mana, gender, texture, helmtexture, size, hp_regen_rate, mana_regen_rate, loottable_id, npc_faction_id, mindmg, maxdmg, attack_count, special_abilities, aggroradius, assistradius, see_invis, see_invis_undead, qglobal, AC, npc_aggro, attack_delay, attack_speed, findable, STR, STA, DEX, AGI, _INT, WIS, CHA, trackable, exclude, version, scalerate, isquest, show_name, unique_spawn_by_name, exp_mod, runspeed, flymode, model, npc_spells_id, npc_spells_effects_id)
VALUES
	(416900,'#Chaotic_Manifestation','',73,372,1,7,910,0,2,1,0,6,1,1,0,79,14,49,-1,'',40,0,0,1,0,110,1,30,0,0,90,90,90,90,90,90,90,1,1,2,300,0,1,0,100,1.25,-1,0,0,0),
	(416901,'#Chaotic_Manifestation','',74,372,1,7,1352,0,2,1,0,6,3,1,0,79,18,62,-1,'',40,0,0,1,0,135,1,30,0,0,108,108,108,108,108,108,108,1,1,3,300,0,1,0,100,1.25,-1,0,0,0),
	(416902,'#Chaotic_Manifestation','',75,372,1,7,1872,0,2,1,0,6,3,1,0,79,23,76,-1,'',40,0,0,1,0,160,1,30,0,0,127,127,127,127,127,127,127,1,1,4,300,0,1,0,100,1.25,-1,0,0,0),
	(416903,'#Chaotic_Manifestation','',76,372,1,7,2470,0,2,1,0,6,3,1,0,79,27,90,-1,'',40,0,0,1,0,184,1,30,0,0,145,145,145,145,145,145,145,1,1,5,300,0,1,0,100,1.25,-1,0,0,0),
	(416904,'#Chaotic_Manifestation','',77,372,1,7,4576,0,2,1,0,6,5,1,0,79,46,150,-1,'',40,0,0,1,0,209,1,30,0,0,164,164,164,164,164,164,164,1,1,6,300,0,1,0,100,1.25,-1,0,0,0),
	(416905,'#Chaotic_Manifestation','',78,372,1,7,10000,0,2,1,0,6,5,1,0,79,52,170,-1,'',40,0,0,1,0,233,1,30,0,0,182,182,182,182,182,182,182,1,1,7,300,0,1,0,100,1.25,-1,0,0,0),
	(416906,'#Chaotic_Manifestation','',73,372,1,7,16000,0,2,1,0,6,4,1,0,79,59,237,-1,'1,1^13,1^14,1^21,1',40,0,0,1,0,258,1,30,0,0,201,201,201,201,201,201,201,1,1,8,300,0,1,0,100,1.25,-1,0,0,0),
	(416907,'#Chaotic_Manifestation','',74,372,1,7,420,0,2,1,0,6,1,1,0,79,8,28,-1,'',40,0,0,1,0,70,1,30,0,0,72,72,72,72,72,72,72,1,1,1,300,0,1,0,100,1.25,-1,0,0,0),
	(416908,'#Chaotic_Manifestation','',75,372,1,7,22500,0,2,1,0,6,4,1,0,79,144,543,-1,'1,1^13,1^14,1^21,1',40,0,0,1,0,295,1,30,0,0,228,228,228,228,228,228,228,1,1,9,300,0,1,0,100,1.25,-1,0,0,0),
	(416909,'#Chaotic_Manifestation','',76,372,1,7,28000,0,2,1,0,6,5,1,0,79,198,806,-1,'1,1^13,1^14,1^21,1',55,0,0,1,0,307,1,30,0,0,238,238,238,238,238,238,238,1,1,10,300,0,1,0,100,1.25,-1,0,0,0)
ON DUPLICATE KEY UPDATE id = id;

-- One spawn group; the ten copies are chosen at chance 10 each (100% total).
INSERT INTO spawngroup (id, name)
SELECT 416900, 'katta_ziggurat_chaotic_manifestation'
  FROM DUAL
 WHERE NOT EXISTS (SELECT 1 FROM spawngroup WHERE id = 416900 OR name = 'katta_ziggurat_chaotic_manifestation');

INSERT INTO spawnentry (spawngroupID, npcID, chance)
SELECT 416900, n.id, 10
  FROM npc_types AS n
 WHERE n.id BETWEEN 416900 AND 416909
   AND n.name = '#Chaotic_Manifestation'
   AND EXISTS (SELECT 1 FROM spawngroup AS g WHERE g.id = 416900 AND g.name = 'katta_ziggurat_chaotic_manifestation')
   AND NOT EXISTS (SELECT 1 FROM spawnentry AS e WHERE e.spawngroupID = 416900 AND e.npcID = n.id);

-- 27 ziggurat points at the abs(x)_abs(y) key-table pairs in kattacastrum version 0.
INSERT INTO spawn2 (id, spawngroupID, zone, version, x, y, z, heading, respawntime, variance, pathgrid)
SELECT t.id, 416900, 'kattacastrum', 0, t.x, t.y, t.z, 0, 640, 0, 0
  FROM (
	SELECT 416900 AS id, -1096.000000 AS x, -2416.000000 AS y, -235.000 AS z -- 1096_2416: --; nearest a_Vestigia_sentinel 58u z-235 / inner ring
	UNION ALL
	SELECT 416901 AS id, -1050.000000 AS x, -2411.000000 AS y, -226.300 AS z -- 1050_2411: --; nearest a_Vestigia_sentinel 34u z-226.25 / inner ring
	UNION ALL
	SELECT 416902 AS id, 2046.000000 AS x, 2027.000000 AS y, -313.500 AS z -- 2046_2027: ++; `_` marker 15u z-313.5 / inner ring
	UNION ALL
	SELECT 416903 AS id, -4503.000000 AS x, 1857.000000 AS y, -501.125 AS z -- 4503_1857: -+; `_` marker 69u z-501.125
	UNION ALL
	SELECT 416904 AS id, -4604.000000 AS x, 1495.000000 AS y, -506.000 AS z -- 4604_1495: -+; unmarked outer ziggurat, z from outer-ring markers (-501..-506)
	UNION ALL
	SELECT 416905 AS id, -4142.000000 AS x, 2539.000000 AS y, -506.625 AS z -- 4142_2539: -+; `_` marker 80u z-506.625
	UNION ALL
	SELECT 416906 AS id, -4129.000000 AS x, -2522.000000 AS y, -506.625 AS z -- 4129_2522: --; `_` marker 100u z-506.625
	UNION ALL
	SELECT 416907 AS id, -4505.000000 AS x, -1866.000000 AS y, -501.125 AS z -- 4505_1866: --; `_` marker 63u z-501.125
	UNION ALL
	SELECT 416908 AS id, 3756.000000 AS x, 3139.000000 AS y, -499.500 AS z -- 3756_3139: ++; Shissar platform spawn 194u z-499.5 (unmarked platform)
	UNION ALL
	SELECT 416909 AS id, 1966.000000 AS x, 1968.000000 AS y, -313.500 AS z -- 1966_1968: ++; `_` marker 90u z-313.5 / inner ring
	UNION ALL
	SELECT 416910 AS id, 2137.000000 AS x, 1827.000000 AS y, -313.500 AS z -- 2137_1827: ++; `_` marker 229u z-313.5 / inner ring
	UNION ALL
	SELECT 416911 AS id, 4496.000000 AS x, -1858.000000 AS y, -506.625 AS z -- 4496_1858: +-; `_` marker 73u z-506.625
	UNION ALL
	SELECT 416912 AS id, 4148.000000 AS x, 2544.000000 AS y, -506.000 AS z -- 4148_2544: ++; unmarked outer ziggurat, z from outer-ring markers (-501..-506)
	UNION ALL
	SELECT 416913 AS id, 4727.000000 AS x, -1140.000000 AS y, -501.125 AS z -- 4727_1140: +-; `_` marker 76u z-501.125
	UNION ALL
	SELECT 416914 AS id, -1862.000000 AS x, 4453.000000 AS y, -501.125 AS z -- 1862_4453: -+; `_` marker 114u z-501.125
	UNION ALL
	SELECT 416915 AS id, 1132.000000 AS x, 4732.000000 AS y, -506.625 AS z -- 1132_4732: ++; `_` marker 74u z-506.625
	UNION ALL
	SELECT 416916 AS id, -2540.000000 AS x, 4414.000000 AS y, -506.625 AS z -- 2540_4414: -+; `_` marker 207u z-506.625
	UNION ALL
	SELECT 416917 AS id, -1858.000000 AS x, -4457.000000 AS y, -506.000 AS z -- 1858_4457: --; unmarked outer ziggurat, z from outer-ring markers (-501..-506)
	UNION ALL
	SELECT 416918 AS id, -1122.000000 AS x, -4671.000000 AS y, -506.000 AS z -- 1122_4671: --; unmarked outer ziggurat, z from outer-ring markers (-501..-506)
	UNION ALL
	SELECT 416919 AS id, -380.000000 AS x, 4846.000000 AS y, -506.000 AS z -- 380_4846: -+; unmarked outer ziggurat, z from outer-ring markers (-501..-506)
	UNION ALL
	SELECT 416920 AS id, -1135.000000 AS x, 4733.000000 AS y, -506.375 AS z -- 1135_4733: -+; `_` marker 71u z-506.375
	UNION ALL
	SELECT 416921 AS id, -1864.000000 AS x, 4500.000000 AS y, -501.125 AS z -- 1864_4500: -+; `_` marker 68u z-501.125
	UNION ALL
	SELECT 416922 AS id, 1136.000000 AS x, -4724.000000 AS y, -506.000 AS z -- 1136_4724: +-; unmarked outer ziggurat, z from outer-ring markers (-501..-506)
	UNION ALL
	SELECT 416923 AS id, 1856.000000 AS x, 4485.000000 AS y, -501.125 AS z -- 1856_4485: ++; `_` marker 85u z-501.125
	UNION ALL
	SELECT 416924 AS id, 382.000000 AS x, -4858.000000 AS y, -506.000 AS z -- 382_4858: +-; unmarked outer ziggurat, z from outer-ring markers (-501..-506)
	UNION ALL
	SELECT 416925 AS id, 4466.000000 AS x, 1846.000000 AS y, -506.625 AS z -- 4466_1846: ++; `_` marker 106u z-506.625
	UNION ALL
	SELECT 416926 AS id, 4650.000000 AS x, 1117.000000 AS y, -501.125 AS z -- 4650_1117: ++; `_` marker 155u z-501.125
	) AS t
 WHERE EXISTS (SELECT 1 FROM spawngroup AS g WHERE g.id = 416900 AND g.name = 'katta_ziggurat_chaotic_manifestation')
   AND NOT EXISTS (SELECT 1 FROM spawn2 AS s WHERE s.id = t.id)
   AND NOT EXISTS (SELECT 1 FROM spawn2 AS s WHERE s.spawngroupID = 416900 AND s.zone = 'kattacastrum' AND s.version = 0 AND s.x = t.x AND s.y = t.y);

-- VERIFY / manifest check (read-only): one row while pending (any missing part or key pair), no rows after applying.
SELECT 1 AS pending
  FROM DUAL
 WHERE NOT (
)KT639")
	+ std::string(R"KT639(       (SELECT COUNT(*) FROM npc_types WHERE id BETWEEN 416900 AND 416909 AND name = '#Chaotic_Manifestation' AND loottable_id = 0) = 10
   AND (SELECT COUNT(*) FROM spawngroup WHERE id = 416900 AND name = 'katta_ziggurat_chaotic_manifestation') = 1
   AND (SELECT COUNT(*) FROM spawnentry e JOIN npc_types n ON n.id = e.npcID WHERE e.spawngroupID = 416900 AND e.chance = 10 AND n.id BETWEEN 416900 AND 416909 AND n.name = '#Chaotic_Manifestation') = 10
   AND (SELECT COUNT(*) FROM spawn2 s WHERE s.spawngroupID = 416900 AND s.zone = 'kattacastrum' AND s.version = 0 AND s.respawntime = 640) = 27
   AND (SELECT COUNT(DISTINCT CONCAT(ABS(ROUND(s.x)), '_', ABS(ROUND(s.y)))) FROM spawn2 s WHERE s.spawngroupID = 416900 AND s.zone = 'kattacastrum' AND s.version = 0 AND CONCAT(ABS(ROUND(s.x)), '_', ABS(ROUND(s.y))) IN ('1096_2416','1050_2411','2046_2027','4503_1857','4604_1495','4142_2539','4129_2522','4505_1866','3756_3139','1966_1968','2137_1827','4496_1858','4148_2544','4727_1140','1862_4453','1132_4732','2540_4414','1858_4457','1122_4671','380_4846','1135_4733','1864_4500','1136_4724','1856_4485','382_4858','4466_1846','4650_1117')) = 27
 );
)KT639");
