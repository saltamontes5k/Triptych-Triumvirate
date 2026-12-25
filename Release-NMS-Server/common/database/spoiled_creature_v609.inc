// v609 (2026-12-25) -- The Bazaar's Spoiled Creature Classic -> Luclin guide
// (npc 12000214) and the move of Blessed_Creature to (29,-653,25).
// Generated from utils/sql/20261225_bazaar_spoiled_creature_v609.sql (keep in sync).
inline const std::string kSpoiledCreatureV609 = R"NMS609_A(
-- v609 (2026-12-25) -- The Bazaar's Spoiled Creature (an Aviak Classic -> Luclin
-- progression guide, npc 12000214) and the move of Blessed_Creature to (29,-653,25).
-- Quest: Release-NMS-Quests/bazaar/Spoiled_Creature.pl (name-keyed script).
--
-- Placement (server X,Y,Z; client /loc order is Y,X,Z):
--   Blessed_Creature  1520030963  spawngroup 5004507  moved (20,-642,25) -> (29,-653,25)
--   Spoiled_Creature  12000214    spawngroup 5004508  new (10,-679,25), respawn 640
-- Both are on the Bazaar upper terrace: collision floor z=22, ceiling z=40;
-- spawn z=25. No NPC spawn is within 8u of either point. No zone_state_spawns
-- rows exist for these spawns (missing-spawn2 self-heals on next zone boot).
--
-- Idempotent: fixed ids are deleted before re-insertion; the move updates the
-- existing row. Compare common/database/database_update_manifest_custom.cpp v609.
-- Rollback: 20261225_bazaar_spoiled_creature_v609_rollback.sql
--
-- Twin of Release-NMS-Server/utils/sql/20261225_bazaar_spoiled_creature_v609.sql.

UPDATE spawn2 SET x=29, y=-653, z=25
WHERE id=1520030963 AND spawngroupID=5004507 AND zone='bazaar' AND version=0;
DELETE FROM zone_state_spawns WHERE spawn2_id=1520030963 AND (x<>29 OR y<>-653 OR z<>25);

DELETE FROM spawn2 WHERE spawngroupID = 5004508;
DELETE FROM spawnentry WHERE spawngroupID = 5004508;
DELETE FROM spawngroup WHERE id = 5004508;
DELETE FROM npc_types WHERE id = 12000214;

INSERT INTO npc_types
	(id,Name,lastname,level,race,class,bodytype,hp,gender,texture,helmtexture,size,runspeed,mindmg,maxdmg,attack_delay,AC,npc_aggro,aggroradius,npc_faction_id,npc_spells_id,merchant_id,loottable_id,see_invis_undead,see_invis,findable,show_name)
VALUES
	(12000214,'Spoiled_Creature','Keeper of the Lost Ages',70,13,1,1,1000000,2,1,0,7,0,0,0,30,0,0,0,0,0,0,0,0,1,1,1);

INSERT INTO spawngroup (id,name) VALUES (5004508,'spoiled_creature_bazaar');
INSERT INTO spawnentry (spawngroupID,npcID,chance) VALUES (5004508,12000214,100);
INSERT INTO spawn2
	(spawngroupID,zone,version,x,y,z,heading,respawntime,variance)
VALUES
	(5004508,'bazaar',0,10,-679,25,256,640,0);

SELECT 'spoiled_npc' AS k, COUNT(*) AS c FROM npc_types WHERE id = 12000214
UNION ALL SELECT 'spoiled_group', COUNT(*) FROM spawngroup WHERE id = 5004508
UNION ALL SELECT 'spoiled_entry', COUNT(*) FROM spawnentry WHERE spawngroupID = 5004508 AND npcID = 12000214
UNION ALL SELECT 'spoiled_spawn', COUNT(*) FROM spawn2 WHERE spawngroupID = 5004508 AND zone = 'bazaar' AND version = 0 AND x = 10 AND y = -679 AND z = 25
UNION ALL SELECT 'blessed_moved', COUNT(*) FROM spawn2 WHERE id = 1520030963 AND spawngroupID = 5004507 AND zone = 'bazaar' AND version = 0 AND x = 29 AND y = -653 AND z = 25;
)NMS609_A";
