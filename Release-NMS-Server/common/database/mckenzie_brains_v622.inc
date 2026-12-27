// Generated 2026-12-27 from utils/sql/20261227_mckenzie_brains_v622.sql (keep in sync).
inline const std::string kMckenzieBrainsV622 = R"NMS622(-- v622 (2026-12-27) -- Old Man McKenzie's Brains! (rivervale v60 monster mission).
-- Twin of the manifest v622 entry (common/database/database_update_manifest_custom.cpp).
-- The sixth McKenzie hallucination: the militia's fedora super-soldier program
-- has turned Rivervale into a contained incident. You wear the outbreak
-- (spirit template 140640, Hallucinations branch 6, race 70), infect six
-- districts (20/20/20/17/1/1 guards plus Sheriff Roglio), and the zombie
-- ability kit is Lesion + Creeping Plague. Win = 18h replay lockout, one
-- McKenzie's Special Brew (41408) each and one AA point (controller grants both).
-- Zone: rivervale (zoneidnumber 19) already runs v0 and v202; this adds v60 with
-- NO spawn cloning -- the town is empty except the invisible controller at the
-- Kithicor gate spawn point; all guards and heralds are controller-spawned.
-- The v0 doors are cloned to v60 so the Fool's Gold and the town hall stay
-- enterable. Idempotent: delete-guarded inserts, re-running changes nothing.
-- Rollback: utils/sql/20261227_mckenzie_brains_v622_rollback.sql

-- Zone version row: clone rivervale v0 as version 60.
DELETE FROM zone WHERE zoneidnumber = 19 AND version = 60;
DROP TEMPORARY TABLE IF EXISTS tmp_zone;
CREATE TEMPORARY TABLE tmp_zone AS SELECT * FROM zone WHERE zoneidnumber = 19 AND version = 0 LIMIT 1;
UPDATE tmp_zone SET id = (SELECT COALESCE(MAX(id), 0) + 1 FROM zone),
                    version = 60, long_name = 'Rivervale: Brains!';
INSERT INTO zone SELECT * FROM tmp_zone;
DROP TEMPORARY TABLE tmp_zone;

-- Doors: clone every rivervale v0 door to v60 (Fool's Gold, guildhall, town hall).
DELETE FROM doors WHERE zone = 'rivervale' AND version = 60;
DROP TEMPORARY TABLE IF EXISTS tmp_doors;
DROP TEMPORARY TABLE IF EXISTS tmp_doors_map;
CREATE TEMPORARY TABLE tmp_doors AS SELECT * FROM doors WHERE zone = 'rivervale' AND version = 0;
CREATE TEMPORARY TABLE tmp_doors_map AS SELECT id AS old_id, ROW_NUMBER() OVER (ORDER BY id) AS rn FROM tmp_doors;
SET @brains_door_base = (SELECT COALESCE(MAX(id), 0) FROM doors);
UPDATE tmp_doors t JOIN tmp_doors_map m ON t.id = m.old_id
   SET t.id = @brains_door_base + m.rn, t.version = 60;
INSERT INTO doors SELECT * FROM tmp_doors;
DROP TEMPORARY TABLE tmp_doors_map;
DROP TEMPORARY TABLE tmp_doors;

-- NPCs: controller, seven enemy types and the visible non-aggro herald.
DELETE FROM npc_types WHERE id BETWEEN 1520002020 AND 1520002028;
INSERT INTO npc_types
	(id,Name,lastname,level,race,class,bodytype,hp,gender,texture,helmtexture,size,runspeed,mindmg,maxdmg,attack_delay,AC,npc_aggro,aggroradius,npc_faction_id,npc_spells_id,merchant_id,loottable_id)
VALUES
	(1520002020,'#Brains_Controller','The Contained Incident',100,587,1,3,32000,0,0,0,6,1.25,0,0,30,300,0,0,0,0,0,0),
	(1520002021,'a_brainwashed_citizen','Rivervale''s finest',20,11,1,1,450,0,0,0,3.5,1.1,8,22,30,80,1,350,0,0,0,0),
	(1520002022,'a_militia_deputy','Rivervale Militia',28,81,1,1,650,0,0,0,3.5,1.15,12,32,29,120,1,350,0,0,0,0),
	(1520002023,'a_militia_chemist','Project FEDORA',30,11,1,1,750,0,0,0,3.5,1.15,14,36,28,130,1,350,0,0,0,0),
	(1520002024,'a_fools_gold_patron','Rivervale Militia',26,11,1,1,600,0,0,0,3.5,1.1,12,30,29,110,1,350,0,0,0,0),
	(1520002025,'a_fedora_champion','the militia''s pride',40,81,1,1,3500,0,0,0,4.5,1.2,35,80,25,220,1,400,0,0,0,0),
	(1520002026,'Mayor_Gubbin','the project''s sponsor',40,11,1,1,4500,0,3,0,3.5,1.2,40,90,25,240,1,400,0,0,0,0),
	(1520002027,'Sheriff_Roglio','the finished product',45,11,1,1,9000,0,3,3,3.5,1.25,55,120,23,280,1,400,0,0,0,0),
	(1520002028,'a_shambling_herald','the horde''s herald',60,70,1,1,500000,0,0,0,5,0,0,0,30,1000,0,0,0,0,0,0);

-- The herald is a harmless, immortal signpost: immune to melee/magic and aggro.
UPDATE npc_types SET special_abilities = '19,1^20,1^24,1' WHERE id = 1520002028;

-- Controller spawn: rivervale v60, parked at the Kithicor gate.
DELETE FROM spawngroup WHERE id = 5004771;
DELETE FROM spawnentry WHERE spawngroupID = 5004771;
DELETE FROM spawn2 WHERE spawngroupID = 5004771;
INSERT INTO spawngroup (id,name) VALUES (5004771,'brains_controller_rivervale_60');
INSERT INTO spawnentry (spawngroupID,npcID,chance) VALUES (5004771,1520002020,100);
INSERT INTO spawn2
	(spawngroupID,zone,version,x,y,z,heading,respawntime,variance)
VALUES
	(5004771,'rivervale',60,-296.12,-364.9,4,390,0,0);

-- Hallucinations progression: branch 6 is free again after v458 removed the
-- four household branches; keep branch_count and the branch rows in sync
-- (SendSpiritShroudProgress throws when they disagree). Template id follows
-- 10000*progression + 100*branch + level = 140640.
UPDATE spirit_shroud_progression_definitions
   SET branch_count = 6
 WHERE progression_id = 14 AND branch_count < 6;

DELETE FROM spirit_shroud_branch_progression
 WHERE progression_id = 14 AND branch_id = 6;
INSERT INTO spirit_shroud_branch_progression
	(progression_id,branch_id,unlock_xp,definition_version,evidence_ref)
VALUES
	(14,6,0,1,'authored for mission:brains (v622)');

DELETE FROM spirit_shroud_templates WHERE id = 140640;
INSERT INTO spirit_shroud_templates
	(id,progression_id,branch_id,level,race,class_id,gender,hp,mana,endurance,
	 base_stat,unlock_xp,name,description,progression_name,branch_name,
	 enabled,content_version,verified,test_only,evidence_ref,monster_points,
	 entitlement_key,stat_str,stat_sta,stat_cha,stat_dex,stat_int,stat_agi,stat_wis,
	 native_hp,native_mana,native_endurance,native_hp_regen,native_mana_regen_sitting,
	 native_mana_regen_standing,native_endurance_regen,native_cold,native_fire,native_magic,
	 native_disease,native_poison,native_additional_resist,native_corruption,native_ac,
	 native_attack,native_unarmed_damage,native_unarmed_delay,resource_maxima,model_size,
	 texture,helmet_texture)
VALUES
	(140640,14,6,40,70,1,2,22500,0,2000,
	 0,0,'Rivervale Invading Zombie','McKenzie''s grand hallucination #6: you are the outbreak in Rivervale. The militia''s super-soldier program made you; now infect the whole town.','Hallucinations','Rivervale Zombie',
	 1,1,1,0,'authored for mission:brains (v622)',15,
	 'mission:brains',200,200,0,100,0,100,0,
	 0,0,0,20,0,0,10,50,25,50,
	 100,100,0,0,300,
	 250,140,30,1,5,
	 0,255);

-- Zombie super-soldier abilities: Lesion (7492) and Creeping Plague (8334).
-- Both are ShroudActive (category 4), single rank, level 1, all classes, cost 1,
-- so they can be bought from the form's 15 monster points at level 40. (The
-- catalog's 48108 Lesion is level_req 60 and would fail template validation.)
DELETE FROM db_str WHERE id BETWEEN 93506 AND 93507;
INSERT INTO db_str (id,type,value) VALUES
	(93506,1,'Lesion'), (93506,2,'Grand Hallucination'), (93506,3,'Lesion'),
	(93506,4,'Your claws leave a wound that keeps working after you have moved on. (All Classes)'),
	(93507,1,'Creeping Plague'), (93507,2,'Grand Hallucination'), (93507,3,'Plague'),
	(93507,4,'A miasma clings to your borrowed flesh. Anything that strikes you catches the plague. (All Classes)');

DELETE FROM aa_ability WHERE id BETWEEN 48206 AND 48207;
INSERT INTO aa_ability
	(id,name,category,classes,races,drakkin_heritage,deities,status,type,charges,grant_only,first_rank_id,enabled,reset_on_death,auto_grant_enabled)
VALUES
	(48206,'Lesion',4,65535,65535,127,131071,0,1,0,0,48216,1,0,0),
	(48207,'Creeping Plague',4,65535,65535,127,131071,0,1,0,0,48217,1,0,0);

DELETE FROM aa_ranks WHERE id BETWEEN 48216 AND 48217;
INSERT INTO aa_ranks
	(id,upper_hotkey_sid,lower_hotkey_sid,title_sid,desc_sid,cost,level_req,spell,spell_type,recast_time,expansion,prev_id,next_id)
VALUES
	(48216,93506,93506,93506,93506,1,1,7492,0,12,0,-1,-1),
	(48217,93507,93507,93507,93507,1,1,8334,0,30,0,-1,-1);

DELETE FROM spirit_shroud_abilities WHERE template_id = 140640;
INSERT INTO spirit_shroud_abilities (template_id,rank_id,free_grant)
VALUES
	(140640,48216,0),
	(140640,48217,0);

-- Task 800009: Quest type, repeatable, level 40, 1-6 players. Kill objectives
-- use activitytype 2 (Kill), not the 1 (Deliver) the older McKenzie tasks used.
DELETE FROM task_activities WHERE taskid = 800009;
DELETE FROM tasks WHERE id = 800009;
INSERT INTO tasks
	(id,type,duration,duration_code,title,description,reward_text,reward_id_list,cash_reward,exp_reward,reward_method,reward_points,reward_point_type,min_level,max_level,level_spread,min_players,max_players,repeatable,faction_reward,completion_emote,replay_timer_group,replay_timer_seconds,request_timer_group,request_timer_seconds,dz_template_id,lock_activity_id,faction_amount,enabled)
VALUES
	(800009, 2, 0, 0, 'Old Man McKenzie''s Brains!',
	'Old Man McKenzie sets the bottle down and looks at you with the terrible earnestness of a man who has had several. "You want to know what really happened in Rivervale? The militia. The little fellows in the fedoras. Super-soldier program. Secret lab under the guildhall, funding from the Fool''s Gold, the whole bit. They called it Project FEDORA. I said that''s just a hat. They said I wasn''t cleared for that conversation. I was THERE. Well -- I was across the street. But I heard the screaming." "Then they drank the prototype. Now half the vale''s chewing on the other half and the militia''s calling it a contained incident. I''ll hand you a dead body to wear. You''re the outbreak now. Infect the streets, the watch, the guildhall, the Fool''s Gold and the town hall. Put down the Mayor and finish it with the Sheriff -- mind the fedora, it''s the only thing holding him together. If the militia puts you down, don''t worry. The hunger picks its soldiers back up." "Say ''ready'' and I''ll drop you at the Kithicor gate. Level 40 and up, one to six. It''s a big lie, kid. Try not to get better."',
	'Old Man McKenzie presses a bottle into your hand. "HA! The militia''s calling it a contained incident. I''m calling it a Tuesday. One McKenzie''s Special Brew and a point of enlightenment -- you''ve earned it. Mind you don''t drink it near the Sheriff."',
	'', 0, 0, 0, 0, 0, 40, 0, 0, 1, 6, 1, 0, '', 0, 0, 0, 0, 0, -1, 0, 1);

INSERT INTO task_activities
	(taskid,activityid,req_activity_id,step,activitytype,target_name,goalmethod,goalcount,description_override,npc_match_list,item_id_list,item_list,dz_switch_id,min_x,min_y,min_z,max_x,max_y,max_z,skill_list,spell_list,zones,zone_version,optional,list_group)
VALUES
	(800009, 0, -1, 0, 5, 'the Kithicor gate', 1, 1, 'Bring the outbreak through the Kithicor gate.', NULL, NULL, '', 0, -330, -395, 0, -260, -340, 100, '-1', '0', '19', 60, 0, 0),
	(800009, 1, -1, 0, 2, 'the brainwashed citizens', 1, 20, 'Infect 20 Rivervale citizens.', '1520002021', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 2, -1, 0, 2, 'the militia watch', 1, 20, 'Infect 20 militia deputies.', '1520002022', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 3, -1, 0, 2, 'the militia chemists', 1, 20, 'Infect 20 militia chemists.', '1520002023', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 4, -1, 0, 2, 'the Fool''s Gold patrons', 1, 17, 'Infect 17 Fool''s Gold patrons.', '1520002024', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 5, -1, 0, 2, 'the Fedora Champion', 1, 1, 'Put down the Fedora Champion.', '1520002025', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 6, -1, 0, 2, 'Mayor Gubbin', 1, 1, 'Infect Mayor Gubbin.', '1520002026', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0),
	(800009, 7, -1, 0, 2, 'Sheriff Roglio', 1, 1, 'Put down Sheriff Roglio.', '1520002027', NULL, '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', '19', 60, 0, 0);

-- verification
SELECT 'zone60' k, COUNT(*) c FROM zone WHERE zoneidnumber = 19 AND version = 60
UNION ALL SELECT 'doors60', COUNT(*) FROM doors WHERE zone = 'rivervale' AND version = 60
UNION ALL SELECT 'npcs', COUNT(*) FROM npc_types WHERE id BETWEEN 1520002020 AND 1520002028
UNION ALL SELECT 'ctrlspawn', COUNT(*) FROM spawn2 WHERE spawngroupID = 5004771
UNION ALL SELECT 'template', COUNT(*) FROM spirit_shroud_templates WHERE id = 140640
UNION ALL SELECT 'branch_rows', COUNT(*) FROM spirit_shroud_branch_progression WHERE progression_id = 14
UNION ALL SELECT 'branch_count', branch_count FROM spirit_shroud_progression_definitions WHERE progression_id = 14
UNION ALL SELECT 'task', COUNT(*) FROM tasks WHERE id = 800009
UNION ALL SELECT 'activities', COUNT(*) FROM task_activities WHERE taskid = 800009
UNION ALL SELECT 'abilities', COUNT(*) FROM aa_ability WHERE id IN (48206,48207)
UNION ALL SELECT 'ranks', COUNT(*) FROM aa_ranks WHERE id IN (48216,48217)
UNION ALL SELECT 'strings', COUNT(*) FROM db_str WHERE id IN (93506,93507)
UNION ALL SELECT 'shroud_links', COUNT(*) FROM spirit_shroud_abilities WHERE template_id = 140640;
)NMS622";
