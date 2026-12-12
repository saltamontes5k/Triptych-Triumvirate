// Generated 2026-12-12 from utils/sql/20261212_latent_rof2_raids_merc_v554.sql (keep in sync).
inline const std::string kLatentRof2RaidsMercV554 = [] {
  std::string s;
  s += R"L554_0(-- v554 (2026-12-12) -- Phase 4b: latent (dormant) import of the post-85 RoF2 raid content,
-- the mercenary 86-100 cohort and the three Xorbb partisan tasks. Nothing here is enabled.
--
-- Source of truth: docs/upstream-content-port-plan.md Phase 4 (latent import) + docs/upstream-runtime-conflicts.md,
-- upstream nightstalker6669/EQEmu-Database releases/migrations:
--   peq-rof2-2026-12-04-rof-tier1-raids(-corrected) -> migrations/rof2-may-tier1-raids/*
--   peq-rof2-2026-12-05-rof-tier2-raids            -> migrations/rof2-may-tier2-raids/*
--   peq-rof2-2026-12-05-rof-tier3-raids            -> migrations/rof2-may-tier3-raids/*
--   peq-rof2-2026-12-05-corrupted-tov              -> migrations/rof2-corrupted-tov/*
--   peq-rof2-2026-11-07-mercenary86-100            -> MERCENARY86-100-CONTENT.json (via 2026-11-15 releases)
--   peq-rof2-2026-11-28-xorbb-partisan             -> migrations/achievements/xorbb9345/2026_11_04_xorbb_mercenary_required.sql
--                                                     + XORBB-PARTISAN-CHAIN-FRESH-MATCHED.sql + partisan-loader-journal/apply.sql
--
-- WHAT THIS IS: DB/static content only, imported INERT.
--   * Every zone row is an instance version (31/32); a normal version-0 boot never loads them.
--   * Every spawn2 row is version 31/32; zero version-0 spawns and zero base-world NPC/spawn rows.
--   * The seven raid receipt tables are created EMPTY, schema only (no stored procedures).
--   * The three Xorbb partisan tasks, their activities and their reward catalog are inserted enabled=0.
--   * The merc 86-100 cohort is additive level data for merc_stats / merc_spell_list_entries /
--     merc_inventory; no level cap, merc rule or table default is changed, so it cannot be reached at 85.
--   * No rule_values, content_flags, zone min_status/min_expansion, level/AA/merc-cap change exists here.
--
-- EXCLUDED FROM THE UPSTREAM CATALOGS (see reference/phase4b_latent_import_manifest.json):
--   * every achievement_criteria INSERT (23 rows across the four catalogs) and every achievements
--     UPDATE (7 flips) -- achievements are neither inserted nor enabled.
--   * the two base-world doors (tier1 eastwastesshard version 0; corrupted-tov westwastes version 0).
--   * all four upstream stored procedures and their guarded procedure wrappers.
--   * the 50 non-additive merc legacy-range cap UPDATEs (would edit existing rows; listed for the flip task).
--   * everything else in xorbb9345 (11 mercenary tasks 3040477-3040487 and their rewards/achievements).
--
-- MATERIALISED VALUES (all traceable, none invented):
--   * zone rows for tier1/tier2/corrupted-tov are the upstream INSERT..SELECT transformed to literals
--     against the exact live version-0 donor rows (pinned by MD5 in the guard).
--   * tier3 zone rows come from the upstream April public-access donor rows 6400/6401 (zones 763/764 are
--     absent on EQS) with the tier3 catalog overrides applied; those two base-world zone rows are NOT imported.
--   * tier1/tier2/corrupted-tov NPC rows are materialised from live donor npc_types rows (pinned by MD5).
--   * tier3 NPCs are materialised through the upstream FINAL-MAY donor chain: FINAL-MAY.sql 3041051xx
--     -> 304098941/2/3 (60-MAY-COLLECTIONS-LIVING-ACQUISITION.sql) / 764979 (190-MAY-APRIL-HUNTER-CLOSURE.sql)
--     -> live npc 69115/752133/758989. 757968 (tier2) comes from 160-MAY-ROF-VETERAN-EXPERT-MASTER-HUNTER.sql.
--   * corrupted-tov NPC rows use the tier3 NPC rows this same batch inserts, plus live templeveeshan actors.
--
-- COLLISION RESOLUTION: every owned id block was measured FREE in live peq before authoring (0 occupied rows
-- in all 10 owned tables) and there is no live task-title collision for the three partisan titles. No
-- renumbering was needed; published ids are kept. Re-running is idempotent: the delete block removes exactly
-- the owned ids, then exact-column INSERTs run, then a fail-closed post-check.
--
-- Rollback: 20261212_latent_rof2_raids_merc_v554_rollback.sql
-- Authored read-only against live peq (db_version.custom_version 544, Character:MaxLevel 85).
-- NOT APPLIED by the authoring session.

SET NAMES utf8mb4;
SET SESSION group_concat_max_len = 4000000;

-- ============================================================================
-- Guard: fail closed unless the schema and the exact live preimage are what this
-- batch was written against (schema + free owned ids + pinned donor preimages).
-- ============================================================================
DROP TEMPORARY TABLE IF EXISTS `_phase4b_latent_v554_guard`;
CREATE TEMPORARY TABLE `_phase4b_latent_v554_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_phase4b_latent_v554_guard` VALUES (((SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name IN ('zone','dynamic_zone_templates','npc_types','spawngroup','spawn2','spawnentry','loottable','lootdrop','loottable_entries','lootdrop_entries','tasks','task_activities','reward_sets','reward_sources','reward_options','rewards','reward_option_entries','items','spells_new','merc_stats','merc_spell_list_entries','merc_inventory','merc_spell_lists','merc_npc_types')) = 24
  AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND ((table_name='zone' AND column_name='version') OR (table_name='zone' AND column_name='short_name') OR (table_name='zone' AND column_name='min_status') OR (table_name='zone' AND column_name='min_expansion') OR (table_name='zone' AND column_name='content_flags') OR (table_name='spawn2' AND column_name='version') OR (table_name='dynamic_zone_templates' AND column_name='zone_version') OR (table_name='npc_types' AND column_name='name') OR (table_name='npc_types' AND column_name='loottable_id') OR (table_name='tasks' AND column_name='enabled') OR (table_name='tasks' AND column_name='reward_method') OR (table_name='task_activities' AND column_name='zone_version') OR (table_name='task_activities' AND column_name='activitytype') OR (table_name='reward_sets' AND column_name='enabled') OR (table_name='reward_sources' AND column_name='enabled') OR (table_name='reward_options' AND column_name='enabled') OR (table_name='rewards' AND column_name='enabled') OR (table_name='reward_option_entries' AND column_name='reward_id') OR (table_name='merc_stats' AND column_name='clientlevel') OR (table_name='merc_spell_list_entries' AND column_name='maxlevel') OR (table_name='merc_inventory' AND column_name='max_level'))) = 21
  AND ((SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='rof_tier_one_raid_victories') = 0 OR ((SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_tier_one_raid_victories') = 7 AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_tier_one_raid_victories' AND column_name IN ('dz_uuid','template_id','instance_id','character_id','won_at','granted_at','cache_opened')) = 7))
  AND ((SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='rof_tier_two_raid_events') = 0 OR ((SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_tier_two_raid_events') = 6 AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_tier_two_raid_events' AND column_name IN ('dz_uuid','template_id','event_id','instance_id','won_at','cache_opened')) = 6))
  AND ((SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='rof_tier_two_raid_victories') = 0 OR ((SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_tier_two_raid_victories') = 6 AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_tier_two_raid_victories' AND column_name IN ('dz_uuid','template_id','event_id','instance_id','character_id','granted_at')) = 6))
  AND ((SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='rof_tier_three_raid_events') = 0 OR ((SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_tier_three_raid_events') = 7 AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_tier_three_raid_events' AND column_name IN ('dz_uuid','template_id','event_id','instance_id','won_at','cache_opened','shawl_cache_opened')) = 7))
  AND ((SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='rof_tier_three_raid_victories') = 0 OR ((SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_tier_three_raid_victories') = 6 AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_tier_three_raid_victories' AND column_name IN ('dz_uuid','template_id','event_id','instance_id','character_id','granted_at')) = 6))
  AND ((SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='rof_corrupted_tov_raid_events') = 0 OR ((SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_corrupted_tov_raid_events') = 6 AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_corrupted_tov_raid_events' AND column_name IN ('dz_uuid','template_id','event_id','instance_id','won_at','cache_opened')) = 6))
  AND ((SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='rof_corrupted_tov_raid_victories') = 0 OR ((SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_corrupted_tov_raid_victories') = 6 AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='rof_corrupted_tov_raid_victories' AND column_name IN ('dz_uuid','template_id','event_id','instance_id','character_id','granted_at')) = 6))
)L554_0";
  s += R"L554_1(  AND (SELECT MD5(GROUP_CONCAT(MD5(CONCAT_WS(CHAR(31),IFNULL(CAST(`id` AS CHAR),'<NULL>'),IFNULL(CAST(`zoneidnumber` AS CHAR),'<NULL>'),IFNULL(CAST(`version` AS CHAR),'<NULL>'),IFNULL(CAST(`short_name` AS CHAR),'<NULL>'),IFNULL(CAST(`long_name` AS CHAR),'<NULL>'),IFNULL(CAST(`min_status` AS CHAR),'<NULL>'),IFNULL(CAST(`map_file_name` AS CHAR),'<NULL>'),IFNULL(CAST(`note` AS CHAR),'<NULL>'),IFNULL(CAST(`min_expansion` AS CHAR),'<NULL>'),IFNULL(CAST(`max_expansion` AS CHAR),'<NULL>'),IFNULL(CAST(`content_flags` AS CHAR),'<NULL>'),IFNULL(CAST(`content_flags_disabled` AS CHAR),'<NULL>'),IFNULL(CAST(`expansion` AS CHAR),'<NULL>'),IFNULL(CAST(`file_name` AS CHAR),'<NULL>'),IFNULL(CAST(`safe_x` AS CHAR),'<NULL>'),IFNULL(CAST(`safe_y` AS CHAR),'<NULL>'),IFNULL(CAST(`safe_z` AS CHAR),'<NULL>'),IFNULL(CAST(`safe_heading` AS CHAR),'<NULL>'),IFNULL(CAST(`graveyard_id` AS CHAR),'<NULL>'),IFNULL(CAST(`min_level` AS CHAR),'<NULL>'),IFNULL(CAST(`max_level` AS CHAR),'<NULL>'),IFNULL(CAST(`timezone` AS CHAR),'<NULL>'),IFNULL(CAST(`maxclients` AS CHAR),'<NULL>'),IFNULL(CAST(`ruleset` AS CHAR),'<NULL>'),IFNULL(CAST(`underworld` AS CHAR),'<NULL>'),IFNULL(CAST(`minclip` AS CHAR),'<NULL>'),IFNULL(CAST(`maxclip` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_minclip` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_maxclip` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_blue` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_red` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_green` AS CHAR),'<NULL>'),IFNULL(CAST(`sky` AS CHAR),'<NULL>'),IFNULL(CAST(`ztype` AS CHAR),'<NULL>'),IFNULL(CAST(`zone_exp_multiplier` AS CHAR),'<NULL>'),IFNULL(CAST(`walkspeed` AS CHAR),'<NULL>'),IFNULL(CAST(`time_type` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_red1` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_green1` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_blue1` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_minclip1` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_maxclip1` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_red2` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_green2` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_blue2` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_minclip2` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_maxclip2` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_red3` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_green3` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_blue3` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_minclip3` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_maxclip3` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_red4` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_green4` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_blue4` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_minclip4` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_maxclip4` AS CHAR),'<NULL>'),IFNULL(CAST(`fog_density` AS CHAR),'<NULL>'),IFNULL(CAST(`flag_needed` AS CHAR),'<NULL>'),IFNULL(CAST(`canbind` AS CHAR),'<NULL>'),IFNULL(CAST(`cancombat` AS CHAR),'<NULL>'),IFNULL(CAST(`canlevitate` AS CHAR),'<NULL>'),IFNULL(CAST(`castoutdoor` AS CHAR),'<NULL>'),IFNULL(CAST(`hotzone` AS CHAR),'<NULL>'),IFNULL(CAST(`insttype` AS CHAR),'<NULL>'),IFNULL(CAST(`shutdowndelay` AS CHAR),'<NULL>'),IFNULL(CAST(`peqzone` AS CHAR),'<NULL>'),IFNULL(CAST(`bypass_expansion_check` AS CHAR),'<NULL>'),IFNULL(CAST(`suspendbuffs` AS CHAR),'<NULL>'),IFNULL(CAST(`rain_chance1` AS CHAR),'<NULL>'),IFNULL(CAST(`rain_chance2` AS CHAR),'<NULL>'),IFNULL(CAST(`rain_chance3` AS CHAR),'<NULL>'),IFNULL(CAST(`rain_chance4` AS CHAR),'<NULL>'),IFNULL(CAST(`rain_duration1` AS CHAR),'<NULL>'),IFNULL(CAST(`rain_duration2` AS CHAR),'<NULL>'),IFNULL(CAST(`rain_duration3` AS CHAR),'<NULL>'),IFNULL(CAST(`rain_duration4` AS CHAR),'<NULL>'),IFNULL(CAST(`snow_chance1` AS CHAR),'<NULL>'),IFNULL(CAST(`snow_chance2` AS CHAR),'<NULL>'),IFNULL(CAST(`snow_chance3` AS CHAR),'<NULL>'),IFNULL(CAST(`snow_chance4` AS CHAR),'<NULL>'),IFNULL(CAST(`snow_duration1` AS CHAR),'<NULL>'),IFNULL(CAST(`snow_duration2` AS CHAR),'<NULL>'),IFNULL(CAST(`snow_duration3` AS CHAR),'<NULL>'),IFNULL(CAST(`snow_duration4` AS CHAR),'<NULL>'),IFNULL(CAST(`gravity` AS CHAR),'<NULL>'),IFNULL(CAST(`type` AS CHAR),'<NULL>'),IFNULL(CAST(`skylock` AS CHAR),'<NULL>'),IFNULL(CAST(`fast_regen_hp` AS CHAR),'<NULL>'),IFNULL(CAST(`fast_regen_mana` AS CHAR),'<NULL>'),IFNULL(CAST(`fast_regen_endurance` AS CHAR),'<NULL>'),IFNULL(CAST(`npc_max_aggro_dist` AS CHAR),'<NULL>'),IFNULL(CAST(`client_update_range` AS CHAR),'<NULL>'),IFNULL(CAST(`underworld_teleport_index` AS CHAR),'<NULL>'),IFNULL(CAST(`lava_damage` AS CHAR),'<NULL>'),IFNULL(CAST(`min_lava_damage` AS CHAR),'<NULL>'),IFNULL(CAST(`idle_when_empty` AS CHAR),'<NULL>'),IFNULL(CAST(`seconds_before_idle` AS CHAR),'<NULL>'),IFNULL(CAST(`shard_at_player_count` AS CHAR),'<NULL>'),IFNULL(CAST(`allow_mercs` AS CHAR),'<NULL>'))) ORDER BY id SEPARATOR '')) FROM zone WHERE id IN (388,5886,5887,5888,5889,5890,5891,5892,5893,5894)) = '914895359dd44d963acd746cfd2ce5ad'
  AND (SELECT MD5(GROUP_CONCAT(MD5(CONCAT_WS(CHAR(31),IFNULL(CAST(`id` AS CHAR),'<NULL>'),IFNULL(CAST(`name` AS CHAR),'<NULL>'),IFNULL(CAST(`lastname` AS CHAR),'<NULL>'),IFNULL(CAST(`level` AS CHAR),'<NULL>'),IFNULL(CAST(`race` AS CHAR),'<NULL>'),IFNULL(CAST(`class` AS CHAR),'<NULL>'),IFNULL(CAST(`bodytype` AS CHAR),'<NULL>'),IFNULL(CAST(`hp` AS CHAR),'<NULL>'),IFNULL(CAST(`mana` AS CHAR),'<NULL>'),IFNULL(CAST(`gender` AS CHAR),'<NULL>'),IFNULL(CAST(`texture` AS CHAR),'<NULL>'),IFNULL(CAST(`helmtexture` AS CHAR),'<NULL>'),IFNULL(CAST(`herosforgemodel` AS CHAR),'<NULL>'),IFNULL(CAST(`size` AS CHAR),'<NULL>'),IFNULL(CAST(`hp_regen_rate` AS CHAR),'<NULL>'),IFNULL(CAST(`hp_regen_per_second` AS CHAR),'<NULL>'),IFNULL(CAST(`mana_regen_rate` AS CHAR),'<NULL>'),IFNULL(CAST(`loottable_id` AS CHAR),'<NULL>'),IFNULL(CAST(`merchant_id` AS CHAR),'<NULL>'),IFNULL(CAST(`greed` AS CHAR),'<NULL>'),IFNULL(CAST(`alt_currency_id` AS CHAR),'<NULL>'),IFNULL(CAST(`npc_spells_id` AS CHAR),'<NULL>'),IFNULL(CAST(`npc_spells_effects_id` AS CHAR),'<NULL>'),IFNULL(CAST(`npc_faction_id` AS CHAR),'<NULL>'),IFNULL(CAST(`adventure_template_id` AS CHAR),'<NULL>'),IFNULL(CAST(`trap_template` AS CHAR),'<NULL>'),IFNULL(CAST(`mindmg` AS CHAR),'<NULL>'),IFNULL(CAST(`maxdmg` AS CHAR),'<NULL>'),IFNULL(CAST(`attack_count` AS CHAR),'<NULL>'),IFNULL(CAST(`npcspecialattks` AS CHAR),'<NULL>'),IFNULL(CAST(`special_abilities` AS CHAR),'<NULL>'),IFNULL(CAST(`aggroradius` AS CHAR),'<NULL>'),IFNULL(CAST(`assistradius` AS CHAR),'<NULL>'),IFNULL(CAST(`face` AS CHAR),'<NULL>'),IFNULL(CAST(`luclin_hairstyle` AS CHAR),'<NULL>'),IFNULL(CAST(`luclin_haircolor` AS CHAR),'<NULL>'),IFNULL(CAST(`luclin_eyecolor` AS CHAR),'<NULL>'),IFNULL(CAST(`luclin_eyecolor2` AS CHAR),'<NULL>'),IFNULL(CAST(`luclin_beardcolor` AS CHAR),'<NULL>'),IFNULL(CAST(`luclin_beard` AS CHAR),'<NULL>'),IFNULL(CAST(`drakkin_heritage` AS CHAR),'<NULL>'),IFNULL(CAST(`drakkin_tattoo` AS CHAR),'<NULL>'),IFNULL(CAST(`drakkin_details` AS CHAR),'<NULL>'),IFNULL(CAST(`armortint_id` AS CHAR),'<NULL>'),IFNULL(CAST(`armortint_red` AS CHAR),'<NULL>'),IFNULL(CAST(`armortint_green` AS CHAR),'<NULL>'),IFNULL(CAST(`armortint_blue` AS CHAR),'<NULL>'),IFNULL(CAST(`d_melee_texture1` AS CHAR),'<NULL>'),IFNULL(CAST(`d_melee_texture2` AS CHAR),'<NULL>'),IFNULL(CAST(`ammo_idfile` AS CHAR),'<NULL>'),IFNULL(CAST(`prim_melee_type` AS CHAR),'<NULL>'),IFNULL(CAST(`sec_melee_type` AS CHAR),'<NULL>'),IFNULL(CAST(`ranged_type` AS CHAR),'<NULL>'),IFNULL(CAST(`runspeed` AS CHAR),'<NULL>'),IFNULL(CAST(`MR` AS CHAR),'<NULL>'),IFNULL(CAST(`CR` AS CHAR),'<NULL>'),IFNULL(CAST(`DR` AS CHAR),'<NULL>'),IFNULL(CAST(`FR` AS CHAR),'<NULL>'),IFNULL(CAST(`PR` AS CHAR),'<NULL>'),IFNULL(CAST(`Corrup` AS CHAR),'<NULL>'),IFNULL(CAST(`PhR` AS CHAR),'<NULL>'),IFNULL(CAST(`see_invis` AS CHAR),'<NULL>'),IFNULL(CAST(`see_invis_undead` AS CHAR),'<NULL>'),IFNULL(CAST(`qglobal` AS CHAR),'<NULL>'),IFNULL(CAST(`AC` AS CHAR),'<NULL>'),IFNULL(CAST(`npc_aggro` AS CHAR),'<NULL>'),IFNULL(CAST(`spawn_limit` AS CHAR),'<NULL>'),IFNULL(CAST(`attack_speed` AS CHAR),'<NULL>'),IFNULL(CAST(`attack_delay` AS CHAR),'<NULL>'),IFNULL(CAST(`findable` AS CHAR),'<NULL>'),IFNULL(CAST(`STR` AS CHAR),'<NULL>'),IFNULL(CAST(`STA` AS CHAR),'<NULL>'),IFNULL(CAST(`DEX` AS CHAR),'<NULL>'),IFNULL(CAST(`AGI` AS CHAR),'<NULL>'),IFNULL(CAST(`_INT` AS CHAR),'<NULL>'),IFNULL(CAST(`WIS` AS CHAR),'<NULL>'),IFNULL(CAST(`CHA` AS CHAR),'<NULL>'),IFNULL(CAST(`see_hide` AS CHAR),'<NULL>'),IFNULL(CAST(`see_improved_hide` AS CHAR),'<NULL>'),IFNULL(CAST(`trackable` AS CHAR),'<NULL>'),IFNULL(CAST(`isbot` AS CHAR),'<NULL>'),IFNULL(CAST(`exclude` AS CHAR),'<NULL>'),IFNULL(CAST(`ATK` AS CHAR),'<NULL>'),IFNULL(CAST(`Accuracy` AS CHAR),'<NULL>'),IFNULL(CAST(`Avoidance` AS CHAR),'<NULL>'),IFNULL(CAST(`slow_mitigation` AS CHAR),'<NULL>'),IFNULL(CAST(`version` AS CHAR),'<NULL>'),IFNULL(CAST(`maxlevel` AS CHAR),'<NULL>'),IFNULL(CAST(`scalerate` AS CHAR),'<NULL>'),IFNULL(CAST(`private_corpse` AS CHAR),'<NULL>'),IFNULL(CAST(`unique_spawn_by_name` AS CHAR),'<NULL>'),IFNULL(CAST(`underwater` AS CHAR),'<NULL>'),IFNULL(CAST(`isquest` AS CHAR),'<NULL>'),IFNULL(CAST(`emoteid` AS CHAR),'<NULL>'),IFNULL(CAST(`spellscale` AS CHAR),'<NULL>'),IFNULL(CAST(`healscale` AS CHAR),'<NULL>'),IFNULL(CAST(`no_target_hotkey` AS CHAR),'<NULL>'),IFNULL(CAST(`raid_target` AS CHAR),'<NULL>'),IFNULL(CAST(`armtexture` AS CHAR),'<NULL>'),IFNULL(CAST(`bracertexture` AS CHAR),'<NULL>'),IFNULL(CAST(`handtexture` AS CHAR),'<NULL>'),IFNULL(CAST(`legtexture` AS CHAR),'<NULL>'),IFNULL(CAST(`feettexture` AS CHAR),'<NULL>'),IFNULL(CAST(`light` AS CHAR),'<NULL>'),IFNULL(CAST(`walkspeed` AS CHAR),'<NULL>'),IFNULL(CAST(`peqid` AS CHAR),'<NULL>'),IFNULL(CAST(`unique_` AS CHAR),'<NULL>'),IFNULL(CAST(`fixed` AS CHAR),'<NULL>'),IFNULL(CAST(`ignore_despawn` AS CHAR),'<NULL>'),IFNULL(CAST(`show_name` AS CHAR),'<NULL>'),IFNULL(CAST(`untargetable` AS CHAR),'<NULL>'),IFNULL(CAST(`charm_ac` AS CHAR),'<NULL>'),IFNULL(CAST(`charm_min_dmg` AS CHAR),'<NULL>'),IFNULL(CAST(`charm_max_dmg` AS CHAR),'<NULL>'),IFNULL(CAST(`charm_attack_delay` AS CHAR),'<NULL>'),IFNULL(CAST(`charm_accuracy_rating` AS CHAR),'<NULL>'),IFNULL(CAST(`charm_avoidance_rating` AS CHAR),'<NULL>'),IFNULL(CAST(`charm_atk` AS CHAR),'<NULL>'),IFNULL(CAST(`skip_global_loot` AS CHAR),'<NULL>'),IFNULL(CAST(`rare_spawn` AS CHAR),'<NULL>'),IFNULL(CAST(`stuck_behavior` AS CHAR),'<NULL>'),IFNULL(CAST(`model` AS CHAR),'<NULL>'),IFNULL(CAST(`flymode` AS CHAR),'<NULL>'),IFNULL(CAST(`always_aggro` AS CHAR),'<NULL>'),IFNULL(CAST(`exp_mod` AS CHAR),'<NULL>'),IFNULL(CAST(`heroic_strikethrough` AS CHAR),'<NULL>'),IFNULL(CAST(`faction_amount` AS CHAR),'<NULL>'),IFNULL(CAST(`keeps_sold_items` AS CHAR),'<NULL>'),IFNULL(CAST(`is_parcel_merchant` AS CHAR),'<NULL>'),IFNULL(CAST(`multiquest_enabled` AS CHAR),'<NULL>'),IFNULL(CAST(`npc_tint_id` AS CHAR),'<NULL>'))) ORDER BY id SEPARATOR '')) FROM npc_types WHERE id IN (69115,124002,124008,124010,124011,124017,124025,124071,124072,124073,124074,124075,124076,124077,124103,124155,728985,752095,752103,752109,752133,752234,753036,753991,753993,754090,754156,754177,755006,755060,755070,756000,756022,756070,757047,757065,757071,757985,757988,758989,758991,758993,759007,759987,759990,760003,760987,760990)) = 'd820d45f3dc6c4b58e9e3e93188edeeb'
)L554_1";
  s += R"L554_2(  AND (SELECT COUNT(*) FROM items WHERE id IN (72225,72226,72227,72228,72229,72230,72231,72232,72233,72234,72235,72236,72237,72238,72239,72240,72241,72242,72243,72244,72245,75858,75859,75860,75861,75862,75863,75864,75865,75866,75867,75868,75869,75870,75871,75872,75873,75874,75875,75876,75877,75878,75879,75880,75881,75882,75883,75884,75885,75886,75887,75888,75889,75890,75891,75892,75893,75894,75895,75896,75897,75898,75899,75900,75901,75902,75903,75904,75905,75906,75907,75908,75909,75910,75911,75912,75913,75914,75915,75916,75917,75918,75919,75920,75921,75922,75923,75924,75925,75926,75927,75928,75929,75930,75931,75932,75933,75934,75935,75936,75937,75938,75939,75940,75941,75942,75943,75944,75945,75946,75947,75948,75949,75950,75951,75952,75953,75954,75955,75956,75957,75958,75959,75960,75961,76555,76556,76557,76558,76559,81105,133200,133201,133202,133203,133204,133205,133206,133207,133208,133209,133210,133211,133212,133213,133214,133215,133216,133217,133218,133219,133220,133221,133222,133223,133224,133225,133226,133227,133228,133229,133230,133231,133232,133233,133234,133235,133236,133237,133238,133239,133240,133241,133242,133243,133244,133245,133246,133247,133248,133249,133250,133251,133252,133253,133255,133256,133260,133261,133262,133263,133264,133265,133266,133267,133268,133269,133270,133271,133272,133273,133274,133275,133276,133277,133278,133279,133280,133281,133282,133500,133501,133502,133503,133504,133505,133506,133507,133508,133509,133510,133511,133512,133513,133514,133515,133516,133517,133518,133519,133520,133521,133522,133523,133524,133525,133526,133527,133528,133529,133530,133531,133532,133533,133534,133535,133536,133537,133538,133539,133540,133541,133542,133543,133544,133545,133546,133547,133548,133549,133550,133551,133552,133553,133555,133556,133560,133561,133562,133563,133564,133565,133566,133567,133568,133569,133570,133571,133572,133573,133574,133575,133576,133577,133578,133579,133580,133581,133582,133706,133707,133708,135619,135620,135621,135622,135623,135624,135625,135626,135627,135628,135629,135630,135631,135632,135633,135634,135635,135636,135637,135638,135639,135640,138224,139400,139401,139402,139403,139404,139405,139406,139407,139408,139409,139410,139411,139412,139413,139414,139415,139416,139417,139418,139419,139420,139421,139422,139423,139424,139425,139426,139427,139428,139429,139430,139431,139432,139433,139434,139435,139436,139437,139438,139439,139440,139441,139442,139443,139444,139445,139446,139447,139448,139449,139450,139451,139452,139453,139454,139455,139456,139457,139458,139459,139460,139461,139462,139463,139464,139465,139466,139467,139468,139469,139470,139471,139472,139473,139474,139475,139476,139477,139480,139481,139482,139483,139484,139485,139486,139487,139488,139489,139490,139491,139492,139493,139494,139495,139496,139497,139498,139641)) = 413
  AND (SELECT COUNT(*) FROM spells_new WHERE id IN (18246,18247,18252,18253,18258,18259,18261,18262,18306,18307,18364,18365,18389,18390,19531,19532,19561,19562,19599,19600,19614,19615,19629,19630,19653,19654,19696,19697,25018,25019,25045,25046,25051,25052,25068,25069,25071,25072,25077,25078,25083,25084,25086,25087,25089,25090,25122,25123,25128,25129,25143,25144,25159,25160,25225,25226,25249,25250,26097,26098,26124,26125,26142,26143,26523,26524,26543,26544,26546,26547,26586,26587,26589,26590,26644,26645,26656,26657,26665,26666,26671,26672,28021,28022,28060,28061,28066,28067,28085,28086,28088,28089,28103,28104,28109,28110,28118,28119,28121,28122,28148,28149,28154,28155,28169,28170,28191,28192,28272,28273,29195,29196,29225,29226,29243,29244,29648,29649,29666,29667,29669,29670,29713,29714,29716,29717,29769,29770,29781,29782,29790,29791,29796,29797,34015,34016,34027,34028,34042,34043,34079,34080,34082,34083,34097,34098,34103,34104,34106,34107,34121,34122,34139,34140,34145,34146,34163,34164,34178,34179,34241,34242,34265,34266,35251,35252,35281,35282,35299,35300,35738,35739,35752,35753,35755,35756,35791,35792,35797,35798,35821,35822,35833,35834,35842,35843,35848,35849)) = 188
  AND (SELECT COUNT(*) FROM merc_spell_lists WHERE merc_spell_list_id IN (1,2,3,4,5,6,7,8)) = 8
  AND (SELECT COUNT(*) FROM merc_npc_types WHERE merc_npc_type_id BETWEEN 1 AND 40) = 40
  AND (SELECT COUNT(*) FROM `zone` WHERE `id` IN (304121400,304121401,304121402,304121403,304122400,304122401,304122402,304122403,304122404,304122405,304123400,304123401,304125400)) IN (0,13) AND (SELECT COUNT(*) FROM `zone` WHERE `id` IN (304121400,304121401,304121402,304121403,304122400,304122401,304122402,304122403,304122404,304122405,304123400,304123401,304125400) AND NOT ((`id`,`version`,`short_name`) IN ((304121400,31,'shardslanding'),(304121401,31,'kaelshard'),(304121402,31,'crystalshard'),(304121403,31,'eastwastesshard'),(304122400,31,'breedinggrounds'),(304122401,32,'breedinggrounds'),(304122402,31,'eviltree'),(304122403,31,'grelleth'),(304122404,31,'chapterhouse'),(304122405,31,'xorbb'),(304123400,31,CONVERT(0x6368656c736974687265626f726e USING utf8mb4)),(304123401,31,CONVERT(0x706f736861646f77 USING utf8mb4)),(304125400,31,'templeveeshan')))) = 0
  AND (SELECT COUNT(*) FROM `dynamic_zone_templates` WHERE `id` IN (921100,921101,921102,921103,921120,921121,921122,921123,921124,921125,921140,921141,921180)) IN (0,13) AND (SELECT COUNT(*) FROM `dynamic_zone_templates` WHERE `id` IN (921100,921101,921102,921103,921120,921121,921122,921123,921124,921125,921140,921141,921180) AND NOT ((`id`,`zone_version`,`name`) IN ((921100,31,'High Priest Syltetzalvek'),(921101,31,'The Madness of King Tormax'),(921102,31,'Danela''s Stand'),(921103,31,'Zeixshi-Kar''s Shard'),(921120,31,'A Feast for Zalikor'),(921121,32,'Velishan''s Revenge'),(921122,31,'Heart of the Oak'),(921123,31,'Grelleth, Her Majesty the Queen'),(921124,31,'A Matter of Life and Death'),(921125,31,'Valley of King Xorbb'),(921140,31,'Champions of the People'),(921141,31,'Dispelling the Shadows'),(921180,31,'Corrupted Temple of Veeshan')))) = 0
)L554_2";
  s += R"L554_3(  AND (SELECT COUNT(*) FROM `npc_types` WHERE `id` IN (304121100,304121101,304121102,304121103,304121120,304121121,304121122,304121123,304121140,304121141,304121142,304121143,304121160,304121161,304121162,304121163,304122100,304122101,304122102,304122103,304122112,304122113,304122114,304122115,304122124,304122125,304122126,304122127,304122136,304122137,304122138,304122139,304122148,304122149,304122150,304122151,304122160,304122161,304122162,304122163,304122172,304122173,304122174,304122175,304122184,304122185,304122186,304122187,304123100,304123101,304123102,304123103,304123104,304123120,304123121,304123122,304123123,304123124,304123125,304125100,304125101,304125102,304125103,304125104,304125105,304125106,304125107,304125108,304125109,304125110,304125111,304125112,304125113,304125114,304125115,304125116,304125117,304125118,304125119,304125120,304125121,304125122,304125123,304125124,304125125,304125126,304125127,304125128,304125129,304125130,304125131,304125132,304125133,304125134,304125135,304125136,304125137,304125138,304125139,304125140,304125141,304125142,304125143,304125144,304125145,304125146,304125147,304125148,304125149,304125150,304125151,304125152,304125153,304125154,304125155,304125156,304125157,304125158,304125159,304125160,304125161,304125162,304125163,304125164,304125170)) IN (0,125) AND (SELECT COUNT(*) FROM `npc_types` WHERE `id` IN (304121100,304121101,304121102,304121103,304121120,304121121,304121122,304121123,304121140,304121141,304121142,304121143,304121160,304121161,304121162,304121163,304122100,304122101,304122102,304122103,304122112,304122113,304122114,304122115,304122124,304122125,304122126,304122127,304122136,304122137,304122138,304122139,304122148,304122149,304122150,304122151,304122160,304122161,304122162,304122163,304122172,304122173,304122174,304122175,304122184,304122185,304122186,304122187,304123100,304123101,304123102,304123103,304123104,304123120,304123121,304123122,304123123,304123124,304123125,304125100,304125101,304125102,304125103,304125104,304125105,304125106,304125107,304125108,304125109,304125110,304125111,304125112,304125113,304125114,304125115,304125116,304125117,304125118,304125119,304125120,304125121,304125122,304125123,304125124,304125125,304125126,304125127,304125128,304125129,304125130,304125131,304125132,304125133,304125134,304125135,304125136,304125137,304125138,304125139,304125140,304125141,304125142,304125143,304125144,304125145,304125146,304125147,304125148,304125149,304125150,304125151,304125152,304125153,304125154,304125155,304125156,304125157,304125158,304125159,304125160,304125161,304125162,304125163,304125164,304125170) AND NOT ((`id`,`name`) IN ((304121100,'High_Priest_Syltetzalvek'),(304121101,'Undercity_Vanguard'),(304121102,'Expedition_Pathfinder'),(304121103,'Raid_Victory_Cache'),(304121120,'King_Tormax'),(304121121,'Royal_Company_Guard'),(304121122,'Expedition_Hall_Marshal'),(304121123,'Raid_Victory_Cache'),(304121140,'Danela_Icewind'),(304121141,'Gallery_Raider'),(304121142,'Expedition_Retreat_Warden'),(304121143,'Raid_Victory_Cache'),(304121160,'Zeixshi_Kar'),(304121161,'Shardside_Reserve'),(304121162,'Expedition_Ridge_Scout'),(304121163,'Raid_Victory_Cache'),(304122100,'Zalikor'),(304122101,'Brood_Ward'),(304122102,'Expedition_Pathfinder'),(304122103,'Raid_Victory_Cache'),(304122112,'Velishan'),(304122113,'Clearing_Sentinel'),(304122114,'Expedition_Pathfinder'),(304122115,'Raid_Victory_Cache'),(304122124,'Guardian_of_the_Heartwood'),(304122125,'Rootwarden'),(304122126,'Expedition_Pathfinder'),(304122127,'Raid_Victory_Cache'),(304122136,'Queen_Grelleth'),(304122137,'Palace_Reserve'),(304122138,'Expedition_Pathfinder'),(304122139,'Raid_Victory_Cache'),(304122148,'Marnek'),(304122149,'Reliquary_Sentry'),(304122150,'Expedition_Pathfinder'),(304122151,'Raid_Victory_Cache'),(304122160,'Guardian_of_the_Gate'),(304122161,'Gate_Watch'),(304122162,'Expedition_Pathfinder'),(304122163,'Raid_Victory_Cache'),(304122172,'Yymp_the_Infernal'),(304122173,'Furnace_Sentry'),(304122174,'Expedition_Pathfinder'),(304122175,'Raid_Victory_Cache'),(304122184,'King_Xorbb'),(304122185,'Royal_Watch'),(304122186,'Expedition_Pathfinder'),(304122187,'Raid_Victory_Cache'),(304123100,'Arena_Oathbreaker'),(304123101,'Banner_Guard'),(304123104,'Court_Reserve'),(304123102,'Expedition_Pathfinder'),(304123103,'Raid_Victory_Cache'),(304123120,'Veil_Custodian'),(304123121,'Lantern_Thief'),(304123124,'Inner_Watch'),(304123122,'Expedition_Pathfinder'),(304123123,'Raid_Victory_Cache'),(304123125,'Shawl_Tribute_Cache'),(304125170,'a_temple_custodian'),(304125100,'a_Aaryonar_echo'),(304125101,'a_corrupted_watch_drake'),(304125102,'a_temple_pathfinder'),(304125103,'a_corrupted_temple_cache'),(304125104,'a_corrupted_reserve'),(304125105,'a_Cekenar_echo'),(304125106,'a_corrupted_watch_drake'),(304125107,'a_temple_pathfinder'),(304125108,'a_corrupted_temple_cache'),(304125109,'a_corrupted_reserve'),(304125110,'a_Dagarn_the_Destroyer_echo'),(304125111,'a_corrupted_watch_drake'),(304125112,'a_temple_pathfinder'),(304125113,'a_corrupted_temple_cache'),(304125114,'a_corrupted_reserve'),(304125115,'a_Jorlleag_echo'),(304125116,'a_corrupted_watch_drake'),(304125117,'a_temple_pathfinder'),(304125118,'a_corrupted_temple_cache'),(304125119,'a_corrupted_reserve'),(304125120,'a_Lady_Mirenilla_echo'),(304125121,'a_corrupted_watch_drake'),(304125122,'a_temple_pathfinder'),(304125123,'a_corrupted_temple_cache'),(304125124,'a_corrupted_reserve'),(304125125,'a_Lady_Nevederia_echo'),(304125126,'a_corrupted_watch_drake'),(304125127,'a_temple_pathfinder'),(304125128,'a_corrupted_temple_cache'),(304125129,'a_corrupted_reserve'),(304125130,'a_Lord_Feshlak_echo'),(304125131,'a_corrupted_watch_drake'),(304125132,'a_temple_pathfinder'),(304125133,'a_corrupted_temple_cache'),(304125134,'a_corrupted_reserve'),(304125135,'a_Lord_Koi_Doken_echo'),(304125136,'a_corrupted_watch_drake'),(304125137,'a_temple_pathfinder'),(304125138,'a_corrupted_temple_cache'),(304125139,'a_corrupted_reserve'),(304125140,'a_Lord_Kreizenn_echo'),(304125141,'a_corrupted_watch_drake'),(304125142,'a_temple_pathfinder'),(304125143,'a_corrupted_temple_cache'),(304125144,'a_corrupted_reserve'),(304125145,'a_Lord_Vyemm_echo'),(304125146,'a_corrupted_watch_drake'),(304125147,'a_temple_pathfinder'),(304125148,'a_corrupted_temple_cache'),(304125149,'a_corrupted_reserve'),(304125150,'a_Sevalak_echo'),(304125151,'a_corrupted_watch_drake'),(304125152,'a_temple_pathfinder'),(304125153,'a_corrupted_temple_cache'),(304125154,'a_corrupted_reserve'),(304125155,'a_Zlexak_echo'),(304125156,'a_corrupted_watch_drake'),(304125157,'a_temple_pathfinder'),(304125158,'a_corrupted_temple_cache'),(304125159,'a_corrupted_reserve'),(304125160,'a_Vulak_Aerr_echo'),(304125161,'a_corrupted_watch_drake'),(304125162,'a_temple_pathfinder'),(304125163,'a_corrupted_temple_cache'),(304125164,'a_corrupted_reserve')))) = 0
  AND (SELECT COUNT(*) FROM `spawngroup` WHERE `id` IN (304121202,304121222,304121242,304121262,304122202,304122214,304122226,304122238,304122250,304122262,304122274,304122286,304123202,304123222,304125202,304125207,304125212,304125217,304125222,304125227,304125232,304125237,304125242,304125247,304125252,304125257,304125262)) IN (0,27) AND (SELECT COUNT(*) FROM `spawngroup` WHERE `id` IN (304121202,304121222,304121242,304121262,304122202,304122214,304122226,304122238,304122250,304122262,304122274,304122286,304123202,304123222,304125202,304125207,304125212,304125217,304125222,304125227,304125232,304125237,304125242,304125247,304125252,304125257,304125262) AND NOT ((`id`,`name`) IN ((304121202,'RoF Tier One Expedition_Pathfinder'),(304121222,'RoF Tier One Expedition_Hall_Marshal'),(304121242,'RoF Tier One Expedition_Retreat_Warden'),(304121262,'RoF Tier One Expedition_Ridge_Scout'),(304122202,'RoF Tier 2 Guide 304122001'),(304122214,'RoF Tier 2 Guide 304122002'),(304122226,'RoF Tier 2 Guide 304122003'),(304122238,'RoF Tier 2 Guide 304122004'),(304122250,'RoF Tier 2 Guide 304122005'),(304122262,'RoF Tier 2 Guide 304122006'),(304122274,'RoF Tier 2 Guide 304122007'),(304122286,'RoF Tier 2 Guide 304122008'),(304123202,'RoF Tier 3 Guide 304123001'),(304123222,'RoF Tier 3 Guide 304123002'),(304125202,'Corrupted Temple guide 1'),(304125207,'Corrupted Temple guide 2'),(304125212,'Corrupted Temple guide 3'),(304125217,'Corrupted Temple guide 4'),(304125222,'Corrupted Temple guide 5'),(304125227,'Corrupted Temple guide 6'),(304125232,'Corrupted Temple guide 7'),(304125237,'Corrupted Temple guide 8'),(304125242,'Corrupted Temple guide 9'),(304125247,'Corrupted Temple guide 10'),(304125252,'Corrupted Temple guide 11'),(304125257,'Corrupted Temple guide 12'),(304125262,'Corrupted Temple guide 13')))) = 0
  AND (SELECT COUNT(*) FROM `spawn2` WHERE `id` IN (304121302,304121322,304121342,304121362,304122302,304122314,304122326,304122338,304122350,304122362,304122374,304122386,304123302,304123322,304125302,304125307,304125312,304125317,304125322,304125327,304125332,304125337,304125342,304125347,304125352,304125357,304125362)) IN (0,27) AND (SELECT COUNT(*) FROM `spawn2` WHERE `id` IN (304121302,304121322,304121342,304121362,304122302,304122314,304122326,304122338,304122350,304122362,304122374,304122386,304123302,304123322,304125302,304125307,304125312,304125317,304125322,304125327,304125332,304125337,304125342,304125347,304125352,304125357,304125362) AND NOT ((`id`,`zone`,`version`) IN ((304121302,'shardslanding',31),(304121322,'kaelshard',31),(304121342,'crystalshard',31),(304121362,'eastwastesshard',31),(304122302,'breedinggrounds',31),(304122314,'breedinggrounds',32),(304122326,'eviltree',31),(304122338,'grelleth',31),(304122350,'chapterhouse',31),(304122362,'xorbb',31),(304122374,'xorbb',31),(304122386,'xorbb',31),(304123302,'chelsithreborn',31),(304123322,'poshadow',31),(304125302,'templeveeshan',31),(304125307,'templeveeshan',31),(304125312,'templeveeshan',31),(304125317,'templeveeshan',31),(304125322,'templeveeshan',31),(304125327,'templeveeshan',31),(304125332,'templeveeshan',31),(304125337,'templeveeshan',31),(304125342,'templeveeshan',31),(304125347,'templeveeshan',31),(304125352,'templeveeshan',31),(304125357,'templeveeshan',31),(304125362,'templeveeshan',31)))) = 0
)L554_3";
  s += R"L554_4(  AND (SELECT COUNT(*) FROM `loottable` WHERE `id` IN (304121500,304121510,304121520,304121530,304122500,304122501,304122502,304122503,304122504,304122505,304122506,304122507,304123500,304123501,304123502,304125500,304125501,304125502,304125503,304125504,304125505,304125506,304125507,304125508,304125509,304125510,304125511,304125512)) IN (0,28) AND (SELECT COUNT(*) FROM `loottable` WHERE `id` IN (304121500,304121510,304121520,304121530,304122500,304122501,304122502,304122503,304122504,304122505,304122506,304122507,304123500,304123501,304123502,304125500,304125501,304125502,304125503,304125504,304125505,304125506,304125507,304125508,304125509,304125510,304125511,304125512) AND NOT ((`id`,`name`) IN ((304121500,'High Priest Syltetzalvek raid cache'),(304121510,'The Madness of King Tormax raid cache'),(304121520,'Danela''s Stand raid cache'),(304121530,'Zeixshi-Kar''s Shard raid cache'),(304122500,'A Feast for Zalikor raid cache'),(304122501,'Velishan''s Revenge raid cache'),(304122502,'Heart of the Oak raid cache'),(304122503,'Grelleth, Her Majesty the Queen raid cache'),(304122504,'A Matter of Life and Death raid cache'),(304122505,'Guardian of the Gate raid cache'),(304122506,'Yymp the Infernal raid cache'),(304122507,'The Return of King Xorbb raid cache'),(304123500,'Champions of the People raid cache'),(304123501,'Dispelling the Shadows raid cache'),(304123502,'Dispelling the Shadows shawl cache'),(304125500,'Aaryonar cache'),(304125501,'Cekenar cache'),(304125502,'Dagarn the Destroyer cache'),(304125503,'Jorlleag cache'),(304125504,'Lady Mirenilla cache'),(304125505,'Lady Nevederia cache'),(304125506,'Lord Feshlak cache'),(304125507,'Lord Koi`Doken cache'),(304125508,'Lord Kreizenn cache'),(304125509,'Lord Vyemm cache'),(304125510,'Sevalak cache'),(304125511,'Zlexak cache'),(304125512,'Vulak`Aerr cache')))) = 0
  AND (SELECT COUNT(*) FROM `lootdrop` WHERE `id` IN (304121540,304121541,304121542,304121543,304121554,304121555,304121556,304121557,304121568,304121569,304121570,304121571,304121582,304121583,304121584,304121585,304122600,304122601,304122602,304122603,304122605,304122606,304122607,304122608,304122610,304122611,304122612,304122613,304122615,304122616,304122617,304122618,304122620,304122621,304122622,304122623,304122625,304122626,304122627,304122628,304122630,304122631,304122632,304122633,304122635,304122636,304122637,304122638,304122639,304123600,304123601,304123602,304123603,304123604,304123605,304123606,304123607,304123608,304125600,304125601,304125602,304125603,304125604,304125605,304125606,304125607,304125608,304125609,304125610,304125611,304125612,304125613,304125614,304125615,304125616,304125617,304125618,304125619,304125620,304125621,304125622,304125623,304125624,304125625,304125626,304125627,304125628,304125629,304125630,304125631,304125632,304125633,304125634,304125635,304125636,304125637)) IN (0,96) AND (SELECT COUNT(*) FROM `lootdrop` WHERE `id` IN (304121540,304121541,304121542,304121543,304121554,304121555,304121556,304121557,304121568,304121569,304121570,304121571,304121582,304121583,304121584,304121585,304122600,304122601,304122602,304122603,304122605,304122606,304122607,304122608,304122610,304122611,304122612,304122613,304122615,304122616,304122617,304122618,304122620,304122621,304122622,304122623,304122625,304122626,304122627,304122628,304122630,304122631,304122632,304122633,304122635,304122636,304122637,304122638,304122639,304123600,304123601,304123602,304123603,304123604,304123605,304123606,304123607,304123608,304125600,304125601,304125602,304125603,304125604,304125605,304125606,304125607,304125608,304125609,304125610,304125611,304125612,304125613,304125614,304125615,304125616,304125617,304125618,304125619,304125620,304125621,304125622,304125623,304125624,304125625,304125626,304125627,304125628,304125629,304125630,304125631,304125632,304125633,304125634,304125635,304125636,304125637) AND NOT ((`id`,`name`) IN ((304121540,'High Priest Syltetzalvek armor'),(304121541,'High Priest Syltetzalvek gear'),(304121542,'High Priest Syltetzalvek weapons'),(304121543,'High Priest Syltetzalvek spells'),(304121554,'The Madness of King Tormax armor'),(304121555,'The Madness of King Tormax gear'),(304121556,'The Madness of King Tormax weapons'),(304121557,'The Madness of King Tormax spells'),(304121568,'Danela''s Stand armor'),(304121569,'Danela''s Stand gear'),(304121570,'Danela''s Stand weapons'),(304121571,'Danela''s Stand spells'),(304121582,'Zeixshi-Kar''s Shard armor'),(304121583,'Zeixshi-Kar''s Shard gear'),(304121584,'Zeixshi-Kar''s Shard weapons'),(304121585,'Zeixshi-Kar''s Shard spells'),(304122600,'A Feast for Zalikor armor'),(304122601,'A Feast for Zalikor gear'),(304122602,'A Feast for Zalikor weapons'),(304122603,'A Feast for Zalikor spells'),(304122605,'Velishan''s Revenge armor'),(304122606,'Velishan''s Revenge gear'),(304122607,'Velishan''s Revenge weapons'),(304122608,'Velishan''s Revenge spells'),(304122610,'Heart of the Oak armor'),(304122611,'Heart of the Oak gear'),(304122612,'Heart of the Oak weapons'),(304122613,'Heart of the Oak spells'),(304122615,'Grelleth, Her Majesty the Queen armor'),(304122616,'Grelleth, Her Majesty the Queen gear'),(304122617,'Grelleth, Her Majesty the Queen weapons'),(304122618,'Grelleth, Her Majesty the Queen spells'),(304122620,'A Matter of Life and Death armor'),(304122621,'A Matter of Life and Death gear'),(304122622,'A Matter of Life and Death weapons'),(304122623,'A Matter of Life and Death spells'),(304122625,'Guardian of the Gate armor'),(304122626,'Guardian of the Gate gear'),(304122627,'Guardian of the Gate weapons'),(304122628,'Guardian of the Gate spells'),(304122630,'Yymp the Infernal armor'),(304122631,'Yymp the Infernal gear'),(304122632,'Yymp the Infernal weapons'),(304122633,'Yymp the Infernal spells'),(304122635,'The Return of King Xorbb armor'),(304122636,'The Return of King Xorbb gear'),(304122637,'The Return of King Xorbb weapons'),(304122638,'The Return of King Xorbb spells'),(304122639,'The Return of King Xorbb illusion scroll'),(304123600,'Champions of the People armor'),(304123601,'Champions of the People gear'),(304123602,'Champions of the People weapons'),(304123603,'Champions of the People spells'),(304123604,'Dispelling the Shadows armor'),(304123605,'Dispelling the Shadows gear'),(304123606,'Dispelling the Shadows weapons'),(304123607,'Dispelling the Shadows spells'),(304123608,'Dispelling the Shadows shawl'),(304125600,'Aaryonar armor'),(304125601,'Aaryonar gear'),(304125602,'Aaryonar spells'),(304125603,'Cekenar armor'),(304125604,'Cekenar gear'),(304125605,'Cekenar spells'),(304125606,'Dagarn the Destroyer armor'),(304125607,'Dagarn the Destroyer gear'),(304125608,'Dagarn the Destroyer spells'),(304125609,'Jorlleag armor'),(304125610,'Jorlleag gear'),(304125611,'Jorlleag spells'),(304125612,'Lady Mirenilla armor'),(304125613,'Lady Mirenilla gear'),(304125614,'Lady Mirenilla spells'),(304125615,'Lady Nevederia armor'),(304125616,'Lady Nevederia gear'),(304125617,'Lady Nevederia spells'),(304125618,'Lord Feshlak armor'),(304125619,'Lord Feshlak gear'),(304125620,'Lord Feshlak spells'),(304125621,'Lord Koi`Doken armor'),(304125622,'Lord Koi`Doken gear'),(304125623,'Lord Koi`Doken spells'),(304125624,'Lord Kreizenn armor'),(304125625,'Lord Kreizenn gear'),(304125626,'Lord Kreizenn spells'),(304125627,'Lord Vyemm armor'),(304125628,'Lord Vyemm gear'),(304125629,'Lord Vyemm spells'),(304125630,'Sevalak armor'),(304125631,'Sevalak gear'),(304125632,'Sevalak spells'),(304125633,'Zlexak armor'),(304125634,'Zlexak gear'),(304125635,'Zlexak spells'),(304125636,'Vulak`Aerr armor'),(304125637,'Vulak`Aerr gear')))) = 0
  AND (SELECT COUNT(*) FROM `tasks` WHERE `id` IN (3040474,3040475,3040476)) IN (0,3) AND (SELECT COUNT(*) FROM `tasks` WHERE `id` IN (3040474,3040475,3040476) AND NOT ((`id`,`title`) IN ((3040474,'The Halfling Trail'),(3040475,'We Have to Go Deeper'),(3040476,'Escape From the Prison of Xorbb')))) = 0
  AND (SELECT COUNT(*) FROM tasks WHERE title IN ('The Halfling Trail','We Have to Go Deeper','Escape From the Prison of Xorbb') AND id NOT IN (3040474,3040475,3040476)) = 0
  AND (SELECT COUNT(*) FROM `reward_sets` WHERE `reward_set_id` IN (3040474,3040475,3040476)) IN (0,3) AND (SELECT COUNT(*) FROM `reward_sets` WHERE `reward_set_id` IN (3040474,3040475,3040476) AND NOT ((`reward_set_id`,`title`) IN ((3040474,'The Halfling Trail'),(3040475,'We Have to Go Deeper'),(3040476,'Escape From the Prison of Xorbb')))) = 0
  AND (SELECT COUNT(*) FROM `rewards` WHERE `reward_id` IN (304047401,304047402,304047403,304047501,304047502,304047503,304047601,304047602,304047603)) IN (0,9) AND (SELECT COUNT(*) FROM `rewards` WHERE `reward_id` IN (304047401,304047402,304047403,304047501,304047502,304047503,304047601,304047602,304047603) AND NOT ((`reward_id`,`reward_type`) IN ((304047401,1),(304047402,2),(304047403,3),(304047501,1),(304047502,2),(304047503,3),(304047601,1),(304047602,2),(304047603,3)))) = 0
  AND (SELECT COUNT(*) FROM reward_sources WHERE reward_set_id IN (3040474,3040475,3040476)) IN (0,3) AND (SELECT COUNT(*) FROM reward_sources WHERE reward_set_id IN (3040474,3040475,3040476) AND NOT ((`source_type`,`source_id`,`reward_set_id`) IN ((2,3040474,3040474),(2,3040475,3040475),(2,3040476,3040476)))) = 0
  AND (SELECT COUNT(*) FROM reward_options WHERE reward_set_id IN (3040474,3040475,3040476)) IN (0,3) AND (SELECT COUNT(*) FROM reward_options WHERE reward_set_id IN (3040474,3040475,3040476) AND NOT ((`reward_set_id`,`option_id`,`sequence`) IN ((3040474,1,1),(3040475,1,1),(3040476,1,1)))) = 0
  AND (SELECT COUNT(*) FROM reward_option_entries WHERE reward_set_id IN (3040474,3040475,3040476)) IN (0,9) AND (SELECT COUNT(*) FROM reward_option_entries WHERE reward_set_id IN (3040474,3040475,3040476) AND NOT ((`reward_set_id`,`option_id`,`sequence`,`reward_id`) IN ((3040474,1,1,304047401),(3040474,1,2,304047402),(3040474,1,3,304047403),(3040475,1,1,304047501),(3040475,1,2,304047502),(3040475,1,3,304047503),(3040476,1,1,304047601),(3040476,1,2,304047602),(3040476,1,3,304047603)))) = 0
  AND (SELECT COUNT(*) FROM task_activities WHERE taskid IN (3040474,3040475,3040476)) IN (0,47) AND (SELECT COUNT(*) FROM task_activities WHERE taskid IN (3040474,3040475,3040476) AND NOT ((`taskid`,`activityid`) IN ((3040474,0),(3040474,1),(3040474,2),(3040474,3),(3040474,4),(3040474,5),(3040474,6),(3040474,7),(3040474,8),(3040474,9),(3040474,10),(3040474,11),(3040474,12),(3040474,13),(3040474,14),(3040474,15),(3040474,16),(3040474,17),(3040475,0),(3040475,1),(3040475,2),(3040475,3),(3040475,4),(3040475,5),(3040475,6),(3040475,7),(3040475,8),(3040475,9),(3040475,10),(3040475,11),(3040475,12),(3040475,13),(3040476,0),(3040476,1),(3040476,2),(3040476,3),(3040476,4),(3040476,5),(3040476,6),(3040476,7),(3040476,8),(3040476,9),(3040476,10),(3040476,11),(3040476,12),(3040476,13),(3040476,14)))) = 0
  AND (SELECT COUNT(*) FROM merc_stats WHERE `merc_npc_type_id` BETWEEN 1 AND 40 AND `clientlevel` BETWEEN 86 AND 100) IN (0,600)
)L554_4";
  s += R"L554_5(  AND (SELECT COUNT(*) FROM merc_spell_list_entries WHERE `merc_spell_list_entry_id` IN (730,731,732,733,734,735,736,737,738,739,740,741,742,743,744,745,746,747,748,749,750,751,752,753,754,755,756,757,758,759,760,761,762,763,764,765,766,767,768,769,770,771,772,773,774,775,776,777,778,779,780,781,782,783,784,785,786,787,788,789,790,791,792,793,794,795,796,797,798,799,800,801,802,803,804,805,806,807,808,809,810,811,812,813,814,815,816,817,818,819,820,821,822,823,824,825,826,827,828,829,830,831,832,833,834,835,836,837,838,839,840,841,842,843,844,845,846,847,848,849,850,851,852,853,854,855,856,857,858,859,860,861,862,863,864,865,866,867,868,869,870,871,872,873,874,875,876,877,878,879,880,881,882,883,884,885,886,887,888,889,890,891,892,893,894,895,896,897,898,899,900,901,902,903,904,905,906,907,908,909,910,911,912,913,914,915,916,917)) IN (0,188)
  AND (SELECT COUNT(*) FROM merc_spell_list_entries WHERE `merc_spell_list_entry_id` IN (730,731,732,733,734,735,736,737,738,739,740,741,742,743,744,745,746,747,748,749,750,751,752,753,754,755,756,757,758,759,760,761,762,763,764,765,766,767,768,769,770,771,772,773,774,775,776,777,778,779,780,781,782,783,784,785,786,787,788,789,790,791,792,793,794,795,796,797,798,799,800,801,802,803,804,805,806,807,808,809,810,811,812,813,814,815,816,817,818,819,820,821,822,823,824,825,826,827,828,829,830,831,832,833,834,835,836,837,838,839,840,841,842,843,844,845,846,847,848,849,850,851,852,853,854,855,856,857,858,859,860,861,862,863,864,865,866,867,868,869,870,871,872,873,874,875,876,877,878,879,880,881,882,883,884,885,886,887,888,889,890,891,892,893,894,895,896,897,898,899,900,901,902,903,904,905,906,907,908,909,910,911,912,913,914,915,916,917) AND NOT ((`merc_spell_list_entry_id`,`spell_id`,`minlevel`,`maxlevel`) IN ((730,19531,86,89),(731,25045,90,94),(732,28060,95,97),(733,34027,98,100),(734,25018,86,90),(735,28021,91,95),(736,34015,96,100),(737,25051,90,94),(738,28066,95,99),(739,34042,100,100),(740,19532,86,89),(741,25046,90,94),(742,28061,95,97),(743,34028,98,100),(744,25019,86,90),(745,28022,91,95),(746,34016,96,100),(747,25052,90,94),(748,28067,95,99),(749,34043,100,100),(750,25083,86,90),(751,28109,91,95),(752,34103,96,100),(753,18261,86,87),(754,25143,88,92),(755,28169,93,97),(756,34163,98,100),(757,18364,86,89),(758,25225,90,94),(759,28272,95,99),(760,34241,100,100),(761,18252,86,86),(762,25122,87,91),(763,28148,92,96),(764,34139,97,100),(765,18246,86,86),(766,25128,87,91),(767,28154,92,96),(768,34145,97,100),(769,25089,86,90),(770,28118,91,95),(771,34106,96,100),(772,18258,86,87),(773,25159,88,92),(774,28191,93,97),(775,34178,98,100),(776,25077,86,90),(777,28103,91,95),(778,34097,96,100),(779,18389,86,88),(780,25071,89,93),(781,28088,94,98),(782,34082,99,100),(783,18306,86,87),(784,25068,88,92),(785,28085,93,97),(786,34079,98,100),(787,25086,86,89),(788,25249,90,90),(789,28121,91,95),(790,34121,96,99),(791,34265,100,100),(792,25084,86,90),(793,28110,91,95),(794,34104,96,100),(795,18262,86,87),(796,25144,88,92),(797,28170,93,97),(798,34164,98,100),(799,18365,86,89),(800,25226,90,94),(801,28273,95,99),(802,34242,100,100),(803,18253,86,86),(804,25123,87,91),(805,28149,92,96),(806,34140,97,100),(807,18247,86,86),(808,25129,87,91),(809,28155,92,96),(810,34146,97,100),(811,25090,86,90),(812,28119,91,95),(813,34107,96,100),(814,18259,86,87),(815,25160,88,92),(816,28192,93,97),(817,34179,98,100),(818,25078,86,90),(819,28104,91,95),(820,34098,96,100),(821,18390,86,88),(822,25072,89,93),(823,28089,94,98),(824,34083,99,100),(825,18307,86,87),(826,25069,88,92),(827,28086,93,97),(828,34080,98,100),(829,25087,86,89),(830,25250,90,90),(831,28122,91,95),(832,34122,96,99),(833,34266,100,100),(834,26097,86,90),(835,29195,91,95),(836,35251,96,100),(837,26142,90,94),(838,29243,95,99),(839,35299,100,100),(840,26124,88,92),(841,29225,93,97),(842,35281,98,100),(843,26098,86,90),(844,29196,91,95),(845,35252,96,100),(846,26143,90,94),(847,29244,95,99),(848,35300,100,100),(849,26125,88,92),(850,29226,93,97),(851,35282,98,100),(852,26523,86,90),(853,29648,91,95),(854,35738,96,100),(855,26546,86,90),(856,29669,91,95),(857,35755,96,100),(858,19629,86,88),(859,26656,89,93),(860,29781,94,98),(861,35833,99,100),(862,19653,86,89),(863,26671,90,94),(864,29796,95,99),(865,35848,100,100),(866,19561,86,89),(867,26665,90,94),(868,29790,95,99),(869,35842,100,100),(870,19696,86,88),(871,26644,89,93),(872,29769,94,98),(873,35821,99,100),(874,26543,86,90),(875,29666,91,95),(876,35752,96,100),(877,19599,86,87),(878,26586,88,92),(879,29713,93,97),(880,35791,98,100),(881,19614,86,87),(882,26589,88,92),(883,29716,93,97),(884,35797,98,100),(885,26524,86,90),(886,29649,91,95),(887,35739,96,100),(888,26547,86,90),(889,29670,91,95),(890,35756,96,100),(891,19630,86,88),(892,26657,89,93),(893,29782,94,98),(894,35834,99,100),(895,19654,86,89),(896,26672,90,94),(897,29797,95,99),(898,35849,100,100),(899,19562,86,89),(900,26666,90,94),(901,29791,95,99),(902,35843,100,100),(903,19697,86,88),(904,26645,89,93),(905,29770,94,98),(906,35822,99,100),(907,26544,86,90),(908,29667,91,95),(909,35753,96,100),(910,19600,86,87),(911,26587,88,92),(912,29714,93,97),(913,35792,98,100),(914,19615,86,87),(915,26590,88,92),(916,29717,93,97),(917,35798,98,100)))) = 0
  AND (SELECT COUNT(*) FROM merc_inventory WHERE `merc_inventory_id` IN (42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81)) IN (0,40)
  AND (SELECT COUNT(*) FROM merc_inventory WHERE `merc_inventory_id` IN (42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81) AND NOT ((`merc_inventory_id`,`item_id`,`min_level`,`max_level`) IN ((42,51735,86,100),(43,51736,86,100),(44,51737,86,100),(45,51738,86,100),(46,51739,86,100),(47,51740,86,100),(48,51741,86,100),(49,51742,86,100),(50,51743,86,100),(51,51744,86,100),(52,51745,86,100),(53,51746,86,100),(54,51747,86,100),(55,51748,86,100),(56,51749,86,100),(57,51750,86,100),(58,51751,86,100),(59,51752,86,100),(60,51753,86,100),(61,51754,86,100),(62,51735,86,100),(63,51736,86,100),(64,51737,86,100),(65,51738,86,100),(66,51739,86,100),(67,51740,86,100),(68,51741,86,100),(69,51742,86,100),(70,51743,86,100),(71,51744,86,100),(72,51745,86,100),(73,51746,86,100),(74,51747,86,100),(75,51748,86,100),(76,51749,86,100),(77,51750,86,100),(78,51751,86,100),(79,51752,86,100),(80,51753,86,100),(81,51754,86,100)))) = 0
  AND (SELECT COUNT(*) FROM items WHERE id IN (51735,51736,51737,51738,51739,51740,51741,51742,51743,51744,51745,51746,51747,51748,51749,51750,51751,51752,51753,51754)) = 20));
DROP TEMPORARY TABLE `_phase4b_latent_v554_guard`;

-- ============================================================================
-- Delete block: owned ids only (reverse dependency order). Never touches foreign rows.
-- ============================================================================
DELETE FROM `reward_option_entries` WHERE `reward_set_id` IN (3040474,3040475,3040476);
DELETE FROM `rewards` WHERE `reward_id` IN (304047401,304047402,304047403,304047501,304047502,304047503,304047601,304047602,304047603);
DELETE FROM `reward_options` WHERE `reward_set_id` IN (3040474,3040475,3040476);
DELETE FROM `reward_sources` WHERE `reward_set_id` IN (3040474,3040475,3040476);
DELETE FROM `reward_sets` WHERE `reward_set_id` IN (3040474,3040475,3040476);
DELETE FROM `task_activities` WHERE `taskid` IN (3040474,3040475,3040476);
DELETE FROM `tasks` WHERE `id` IN (3040474,3040475,3040476);
DELETE FROM `lootdrop_entries` WHERE `lootdrop_id` IN (304121540,304121541,304121542,304121543,304121554,304121555,304121556,304121557,304121568,304121569,304121570,304121571,304121582,304121583,304121584,304121585,304122600,304122601,304122602,304122603,304122605,304122606,304122607,304122608,304122610,304122611,304122612,304122613,304122615,304122616,304122617,304122618,304122620,304122621,304122622,304122623,304122625,304122626,304122627,304122628,304122630,304122631,304122632,304122633,304122635,304122636,304122637,304122638,304122639,304123600,304123601,304123602,304123603,304123604,304123605,304123606,304123607,304123608,304125600,304125601,304125602,304125603,304125604,304125605,304125606,304125607,304125608,304125609,304125610,304125611,304125612,304125613,304125614,304125615,304125616,304125617,304125618,304125619,304125620,304125621,304125622,304125623,304125624,304125625,304125626,304125627,304125628,304125629,304125630,304125631,304125632,304125633,304125634,304125635,304125636,304125637);
DELETE FROM `loottable_entries` WHERE `loottable_id` IN (304121500,304121510,304121520,304121530,304122500,304122501,304122502,304122503,304122504,304122505,304122506,304122507,304123500,304123501,304123502,304125500,304125501,304125502,304125503,304125504,304125505,304125506,304125507,304125508,304125509,304125510,304125511,304125512);
DELETE FROM `lootdrop` WHERE `id` IN (304121540,304121541,304121542,304121543,304121554,304121555,304121556,304121557,304121568,304121569,304121570,304121571,304121582,304121583,304121584,304121585,304122600,304122601,304122602,304122603,304122605,304122606,304122607,304122608,304122610,304122611,304122612,304122613,304122615,304122616,304122617,304122618,304122620,304122621,304122622,304122623,304122625,304122626,304122627,304122628,304122630,304122631,304122632,304122633,304122635,304122636,304122637,304122638,304122639,304123600,304123601,304123602,304123603,304123604,304123605,304123606,304123607,304123608,304125600,304125601,304125602,304125603,304125604,304125605,304125606,304125607,304125608,304125609,304125610,304125611,304125612,304125613,304125614,304125615,304125616,304125617,304125618,304125619,304125620,304125621,304125622,304125623,304125624,304125625,304125626,304125627,304125628,304125629,304125630,304125631,304125632,304125633,304125634,304125635,304125636,304125637);
DELETE FROM `loottable` WHERE `id` IN (304121500,304121510,304121520,304121530,304122500,304122501,304122502,304122503,304122504,304122505,304122506,304122507,304123500,304123501,304123502,304125500,304125501,304125502,304125503,304125504,304125505,304125506,304125507,304125508,304125509,304125510,304125511,304125512);
DELETE FROM `spawnentry` WHERE `spawngroupID` IN (304121202,304121222,304121242,304121262,304122202,304122214,304122226,304122238,304122250,304122262,304122274,304122286,304123202,304123222,304125202,304125207,304125212,304125217,304125222,304125227,304125232,304125237,304125242,304125247,304125252,304125257,304125262);
DELETE FROM `spawn2` WHERE `id` IN (304121302,304121322,304121342,304121362,304122302,304122314,304122326,304122338,304122350,304122362,304122374,304122386,304123302,304123322,304125302,304125307,304125312,304125317,304125322,304125327,304125332,304125337,304125342,304125347,304125352,304125357,304125362);
)L554_5";
  s += R"L554_6(DELETE FROM `spawngroup` WHERE `id` IN (304121202,304121222,304121242,304121262,304122202,304122214,304122226,304122238,304122250,304122262,304122274,304122286,304123202,304123222,304125202,304125207,304125212,304125217,304125222,304125227,304125232,304125237,304125242,304125247,304125252,304125257,304125262);
DELETE FROM `npc_types` WHERE `id` IN (304121100,304121101,304121102,304121103,304121120,304121121,304121122,304121123,304121140,304121141,304121142,304121143,304121160,304121161,304121162,304121163,304122100,304122101,304122102,304122103,304122112,304122113,304122114,304122115,304122124,304122125,304122126,304122127,304122136,304122137,304122138,304122139,304122148,304122149,304122150,304122151,304122160,304122161,304122162,304122163,304122172,304122173,304122174,304122175,304122184,304122185,304122186,304122187,304123100,304123101,304123102,304123103,304123104,304123120,304123121,304123122,304123123,304123124,304123125,304125100,304125101,304125102,304125103,304125104,304125105,304125106,304125107,304125108,304125109,304125110,304125111,304125112,304125113,304125114,304125115,304125116,304125117,304125118,304125119,304125120,304125121,304125122,304125123,304125124,304125125,304125126,304125127,304125128,304125129,304125130,304125131,304125132,304125133,304125134,304125135,304125136,304125137,304125138,304125139,304125140,304125141,304125142,304125143,304125144,304125145,304125146,304125147,304125148,304125149,304125150,304125151,304125152,304125153,304125154,304125155,304125156,304125157,304125158,304125159,304125160,304125161,304125162,304125163,304125164,304125170);
DELETE FROM `dynamic_zone_templates` WHERE `id` IN (921100,921101,921102,921103,921120,921121,921122,921123,921124,921125,921140,921141,921180);
DELETE FROM `zone` WHERE `id` IN (304121400,304121401,304121402,304121403,304122400,304122401,304122402,304122403,304122404,304122405,304123400,304123401,304125400);
DELETE FROM `merc_stats` WHERE `merc_npc_type_id` BETWEEN 1 AND 40 AND `clientlevel` BETWEEN 86 AND 100;
DELETE FROM `merc_spell_list_entries` WHERE `merc_spell_list_entry_id` BETWEEN 730 AND 917;
DELETE FROM `merc_inventory` WHERE `merc_inventory_id` BETWEEN 42 AND 81;

-- ============================================================================
-- Raid receipt custody tables: schema only, created empty, no stored procedures.
-- ============================================================================
-- source: migrations/rof2-may-tier1-raids/TIER1-RECEIPT-SCHEMA.sql (CREATE TABLE only; stored procedures intentionally omitted)
CREATE TABLE IF NOT EXISTS rof_tier_one_raid_victories (
    dz_uuid CHAR(36) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    template_id INT UNSIGNED NOT NULL,
    instance_id INT UNSIGNED NOT NULL,
    character_id INT UNSIGNED NOT NULL,
    won_at INT UNSIGNED NOT NULL,
    granted_at INT UNSIGNED NOT NULL DEFAULT 0,
    cache_opened TINYINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (dz_uuid, template_id, character_id),
    KEY character_template (character_id, template_id, granted_at),
    CHECK (template_id BETWEEN 921100 AND 921103),
    CHECK (instance_id > 0 AND character_id > 0 AND won_at > 0),
    CHECK (cache_opened IN (0,1))
) ENGINE=InnoDB;

-- source: migrations/rof2-may-tier2-raids/TIER2-RECEIPT-SCHEMA.sql (CREATE TABLE only; stored procedures intentionally omitted)
CREATE TABLE IF NOT EXISTS rof_tier_two_raid_events (
    dz_uuid CHAR(36) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    template_id INT UNSIGNED NOT NULL,
    event_id INT UNSIGNED NOT NULL,
    instance_id INT UNSIGNED NOT NULL,
    won_at INT UNSIGNED NOT NULL,
    cache_opened TINYINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (dz_uuid, template_id, event_id),
    UNIQUE KEY exact_instance (dz_uuid, template_id, event_id, instance_id),
    CONSTRAINT tier_two_event_identity CHECK (
        (template_id=921120 AND event_id=304122001)
        OR (template_id=921121 AND event_id=304122002)
        OR (template_id=921122 AND event_id=304122003)
        OR (template_id=921123 AND event_id=304122004)
        OR (template_id=921124 AND event_id=304122005)
        OR (template_id=921125 AND event_id BETWEEN 304122006 AND 304122008)
    ),
    CONSTRAINT tier_two_cache_state CHECK (cache_opened IN (0,1))
) ENGINE=InnoDB;

-- source: migrations/rof2-may-tier2-raids/TIER2-RECEIPT-SCHEMA.sql (CREATE TABLE only; stored procedures intentionally omitted)
CREATE TABLE IF NOT EXISTS rof_tier_two_raid_victories (
    dz_uuid CHAR(36) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    template_id INT UNSIGNED NOT NULL,
    event_id INT UNSIGNED NOT NULL,
    instance_id INT UNSIGNED NOT NULL,
    character_id INT UNSIGNED NOT NULL,
    granted_at INT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (dz_uuid, template_id, event_id, character_id),
    KEY character_event (character_id,event_id,granted_at),
    KEY character_template (character_id,template_id),
    CONSTRAINT tier_two_member_event FOREIGN KEY (dz_uuid,template_id,event_id,instance_id)
        REFERENCES rof_tier_two_raid_events (dz_uuid,template_id,event_id,instance_id)
) ENGINE=InnoDB;

-- source: migrations/rof2-may-tier3-raids/TIER3-RECEIPT-SCHEMA.sql (CREATE TABLE only; stored procedures intentionally omitted)
CREATE TABLE IF NOT EXISTS rof_tier_three_raid_events (
    dz_uuid CHAR(36) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    template_id INT UNSIGNED NOT NULL,
    event_id INT UNSIGNED NOT NULL,
    instance_id INT UNSIGNED NOT NULL,
    won_at INT UNSIGNED NOT NULL,
    cache_opened TINYINT UNSIGNED NOT NULL DEFAULT 0,
    shawl_cache_opened TINYINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (dz_uuid,template_id,event_id),
    UNIQUE KEY exact_instance (dz_uuid,template_id,event_id,instance_id),
    CONSTRAINT tier_three_event_identity CHECK (
        (template_id=921140 AND event_id=304123001)
        OR (template_id=921141 AND event_id=304123002)
    ),
    CONSTRAINT tier_three_cache_state CHECK (cache_opened IN (0,1)),
    CONSTRAINT tier_three_shawl_cache_state CHECK (shawl_cache_opened=0 OR (event_id=304123002 AND shawl_cache_opened=1))
) ENGINE=InnoDB;

-- source: migrations/rof2-may-tier3-raids/TIER3-RECEIPT-SCHEMA.sql (CREATE TABLE only; stored procedures intentionally omitted)
CREATE TABLE IF NOT EXISTS rof_tier_three_raid_victories (
    dz_uuid CHAR(36) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    template_id INT UNSIGNED NOT NULL,
    event_id INT UNSIGNED NOT NULL,
    instance_id INT UNSIGNED NOT NULL,
    character_id INT UNSIGNED NOT NULL,
    granted_at INT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (dz_uuid,template_id,event_id,character_id),
    KEY character_event (character_id,event_id,granted_at),
    KEY character_template (character_id,template_id),
    CONSTRAINT tier_three_member_event FOREIGN KEY (dz_uuid,template_id,event_id,instance_id)
        REFERENCES rof_tier_three_raid_events (dz_uuid,template_id,event_id,instance_id)
) ENGINE=InnoDB;

-- source: migrations/rof2-corrupted-tov/CORRUPTED-TOV-RECEIPT-SCHEMA.sql (CREATE TABLE only; stored procedures intentionally omitted)
CREATE TABLE IF NOT EXISTS rof_corrupted_tov_raid_events (
    dz_uuid CHAR(36) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    template_id INT UNSIGNED NOT NULL,
    event_id INT UNSIGNED NOT NULL,
    instance_id INT UNSIGNED NOT NULL,
    won_at INT UNSIGNED NOT NULL,
    cache_opened TINYINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (dz_uuid,template_id,event_id),
    UNIQUE KEY exact_instance (dz_uuid,template_id,event_id,instance_id),
    CONSTRAINT corrupted_tov_event_identity CHECK (template_id=921180 AND event_id BETWEEN 304125001 AND 304125013),
    CONSTRAINT corrupted_tov_cache_state CHECK (cache_opened IN (0,1))
) ENGINE=InnoDB;

-- source: migrations/rof2-corrupted-tov/CORRUPTED-TOV-RECEIPT-SCHEMA.sql (CREATE TABLE only; stored procedures intentionally omitted)
CREATE TABLE IF NOT EXISTS rof_corrupted_tov_raid_victories (
    dz_uuid CHAR(36) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    template_id INT UNSIGNED NOT NULL,
    event_id INT UNSIGNED NOT NULL,
    instance_id INT UNSIGNED NOT NULL,
    character_id INT UNSIGNED NOT NULL,
    granted_at INT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (dz_uuid,template_id,event_id,character_id),
    KEY character_event (character_id,event_id,granted_at),
    KEY character_template (character_id,template_id),
    CONSTRAINT corrupted_tov_member_event FOREIGN KEY (dz_uuid,template_id,event_id,instance_id)
        REFERENCES rof_corrupted_tov_raid_events (dz_uuid,template_id,event_id,instance_id),
    CONSTRAINT corrupted_tov_currency_scope CHECK (granted_at=0 OR event_id=304125013)
) ENGINE=InnoDB;

-- ============================================================================
-- Inserts
-- ============================================================================
-- ---------- zone rows (instance versions > 0 only; base-world version-0 rows excluded) ----------
INSERT INTO `zone` (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) VALUES
  (304121400, 752, 31, 'shardslanding', 'Shard''s Landing', 0, NULL, NULL, -1, -1, NULL, NULL, 19, '', 2148.0, -208.0, -298.09221, 0, 0, 0, 255, 0, 54, 1, -1000, 500, 3000, 1750, 3000, 220, 200, 200, 1, 255, 2.00, 0.4, 1, 0, 0, 0, 450, 450, 200, 200, 220, 1750, 3000, 200, 200, 220, 1750, 3000, 200, 200, 220, 1750, 3000, 0.33, '', 0, 1, 1, 1, 0, 0, 600000, 0, 0, 0, 0, 10, 5, 0, 0, 2, 2, 0, 10, 0, 0, 2, 1, 0, 0, 1, 0.4, 0, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0),
)L554_6";
  s += R"L554_7(  (304121401, 754, 31, 'kaelshard', 'Kael Drakkel: The King''s Madness', 0, NULL, NULL, -1, -1, NULL, NULL, 19, '', 1652.0, -930.0, -185.28955, 0, 0, 0, 255, 0, 54, 1, -2000, 500, 2000, 100, 2000, 50, 10, 10, 0, 255, 2.00, 0.4, 0, 0, 0, 0, 450, 450, 10, 10, 50, 100, 800, 10, 10, 50, 100, 800, 10, 10, 50, 100, 800, 0.33, '', 0, 1, 1, 1, 0, 0, 600000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 1, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0),
  (304121402, 756, 31, 'crystalshard', 'The Crystal Caverns: Fragment of Fear', 0, NULL, NULL, -1, -1, NULL, NULL, 19, '', 539.0, 444.0, -375.34375, 0, 0, 0, 255, 0, 54, 1, -1000, 500, 1000, 0, 1000, 0, 0, 0, 0, 0, 2.00, 0.4, 0, 0, 0, 0, 450, 450, 0, 0, 0, 0, 800, 0, 0, 0, 0, 800, 0, 0, 0, 0, 800, 0.33, '', 0, 1, 1, 1, 0, 0, 600000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 1, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0),
  (304121403, 755, 31, 'eastwastesshard', 'East Wastes: Zeixshi-Kar''s Awakening', 0, NULL, NULL, -1, -1, NULL, NULL, 19, '', 117.0, -7226.0, 158.15625, 0, 0, 0, 255, 0, 54, 1, -950, 500, 2400, 100, 2400, 200, 200, 200, 0, 255, 2.00, 0.4, 1, 0, 0, 0, 450, 450, 200, 200, 200, 100, 2400, 200, 200, 200, 100, 2400, 200, 200, 200, 100, 2400, 0.33, '', 1, 1, 1, 1, 0, 0, 600000, 0, 0, 0, 0, 0, 0, 0, 24, 6, 2, 10, 30, 10, 5, 15, 24, 6, 2, 10, 0.4, 1, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0);
INSERT INTO `zone` (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) VALUES
  (304122400, 757, 31, 'breedinggrounds', 'The Breeding Grounds', 0, NULL, NULL, -1, -1, NULL, NULL, 19, '', 493.0, 432.0, 26.8665, 96.0, 0, 0, 255, 0, 54, 1, -1000, 500, 1000, 0, 1000, 0, 0, 0, 0, 0, 2.00, 0.4, 0, 0, 0, 0, 450, 450, 0, 0, 0, 0, 800, 0, 0, 0, 0, 800, 0, 0, 0, 0, 800, 0.33, '', 0, 1, 1, 1, 0, 0, 600000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 1, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0),
  (304122401, 757, 32, 'breedinggrounds', 'The Breeding Grounds', 0, NULL, NULL, -1, -1, NULL, NULL, 19, '', 493.0, 432.0, 26.8665, 96.0, 0, 0, 255, 0, 54, 1, -1000, 500, 1000, 0, 1000, 0, 0, 0, 0, 0, 2.00, 0.4, 0, 0, 0, 0, 450, 450, 0, 0, 0, 0, 800, 0, 0, 0, 0, 800, 0, 0, 0, 0, 800, 0.33, '', 0, 1, 1, 1, 0, 0, 600000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 1, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0),
  (304122402, 758, 31, 'eviltree', 'Evantil, the Vile Oak', 0, NULL, NULL, -1, -1, NULL, NULL, 19, '', 110.0, -690.0, 18.7652, 0.0, 0, 0, 255, 0, 54, 1, -500, 500, 4000, 1000, 4000, 220, 200, 200, 1, 255, 2.00, 0.4, 2, 0, 0, 0, 450, 450, 200, 200, 220, 1000, 4000, 200, 200, 220, 1000, 4000, 200, 200, 220, 1000, 4000, 0.33, '', 0, 1, 1, 1, 0, 0, 600000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 1, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0),
  (304122403, 759, 31, 'grelleth', 'Grelleth''s Palace, the Chateau of Filth', 0, NULL, NULL, -1, -1, NULL, NULL, 19, '', 265.0, 2870.0, 11.2982, 0.0, 0, 0, 255, 0, 54, 1, -500, 500, 4000, 0, 3500, 25, 30, 100, 0, 255, 2.00, 0.4, 1, 0, 0, 0, 450, 450, 30, 100, 25, 0, 3500, 30, 100, 25, 0, 3500, 30, 100, 25, 0, 3500, 0.33, '', 0, 1, 1, 1, 0, 0, 600000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 1, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0);
INSERT INTO `zone` (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) VALUES
  (304122404, 760, 31, 'chapterhouse', 'Chapterhouse of the Fallen', 0, NULL, NULL, -1, -1, NULL, NULL, 19, '', 75.0, 231.0, -2.04607, 0.0, 0, 0, 255, 0, 54, 1, -500, 500, 3000, 100, 3000, 220, 200, 200, 1, 255, 2.00, 0.4, 0, 0, 0, 0, 450, 450, 200, 200, 220, 100, 3000, 200, 200, 220, 100, 3000, 200, 200, 220, 100, 3000, 0.33, '', 0, 1, 1, 1, 0, 0, 600000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 1, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0),
  (304122405, 753, 31, 'xorbb', 'Valley of King Xorbb', 0, NULL, NULL, -1, -1, NULL, NULL, 19, '', -886.0, -1380.0, 104.479, 258.0, 0, 0, 255, 0, 54, 1, -2100, 500, 5000, 500, 5000, 220, 200, 200, 1, 255, 2.00, 0.4, 2, 0, 0, 0, 450, 450, 200, 200, 220, 500, 5000, 200, 200, 220, 500, 5000, 200, 200, 220, 500, 5000, 0.33, '', 0, 1, 1, 1, 0, 0, 600000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 0, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0),
  (304123400, 763, 31, CONVERT(0x6368656c736974687265626f726e USING utf8mb4), CONVERT(0x4368656c73697468205265626f726e USING utf8mb4), 0, CONVERT(0x6368656c736974687265626f726e USING utf8mb4), NULL, -1, -1, NULL, NULL, 19, NULL, -4.0, 424.0, 267.237, 0.0, 0, 0, 255, 0, 54, 1, -1500, 500, 3000, 450, 450, 0, 0, 0, 1, 255, 0, 0.4, 2, 0, 0, 0, 450, 450, 0, 0, 0, 450, 450, 0, 0, 0, 450, 450, 0, 0, 0, 450, 450, 0, '''''', 1, 1, 1, 1, 0, 0, 5000, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 0, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0),
  (304123401, 764, 31, CONVERT(0x706f736861646f77 USING utf8mb4), CONVERT(0x506c616e65206f6620536861646f77 USING utf8mb4), 0, CONVERT(0x706f736861646f77 USING utf8mb4), NULL, -1, -1, NULL, NULL, 19, NULL, 741.0, 1990.0, 159.215, 0.0, 0, 0, 255, 0, 54, 1, -1500, 500, 3000, 450, 450, 0, 0, 0, 1, 255, 0, 0.4, 2, 0, 0, 0, 450, 450, 0, 0, 0, 450, 450, 0, 0, 0, 450, 450, 0, 0, 0, 450, 450, 0, '''''', 1, 1, 1, 1, 0, 0, 5000, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 0, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0);
INSERT INTO `zone` (`id`,`zoneidnumber`,`version`,`short_name`,`long_name`,`min_status`,`map_file_name`,`note`,`min_expansion`,`max_expansion`,`content_flags`,`content_flags_disabled`,`expansion`,`file_name`,`safe_x`,`safe_y`,`safe_z`,`safe_heading`,`graveyard_id`,`min_level`,`max_level`,`timezone`,`maxclients`,`ruleset`,`underworld`,`minclip`,`maxclip`,`fog_minclip`,`fog_maxclip`,`fog_blue`,`fog_red`,`fog_green`,`sky`,`ztype`,`zone_exp_multiplier`,`walkspeed`,`time_type`,`fog_red1`,`fog_green1`,`fog_blue1`,`fog_minclip1`,`fog_maxclip1`,`fog_red2`,`fog_green2`,`fog_blue2`,`fog_minclip2`,`fog_maxclip2`,`fog_red3`,`fog_green3`,`fog_blue3`,`fog_minclip3`,`fog_maxclip3`,`fog_red4`,`fog_green4`,`fog_blue4`,`fog_minclip4`,`fog_maxclip4`,`fog_density`,`flag_needed`,`canbind`,`cancombat`,`canlevitate`,`castoutdoor`,`hotzone`,`insttype`,`shutdowndelay`,`peqzone`,`bypass_expansion_check`,`suspendbuffs`,`rain_chance1`,`rain_chance2`,`rain_chance3`,`rain_chance4`,`rain_duration1`,`rain_duration2`,`rain_duration3`,`rain_duration4`,`snow_chance1`,`snow_chance2`,`snow_chance3`,`snow_chance4`,`snow_duration1`,`snow_duration2`,`snow_duration3`,`snow_duration4`,`gravity`,`type`,`skylock`,`fast_regen_hp`,`fast_regen_mana`,`fast_regen_endurance`,`npc_max_aggro_dist`,`client_update_range`,`underworld_teleport_index`,`lava_damage`,`min_lava_damage`,`idle_when_empty`,`seconds_before_idle`,`shard_at_player_count`,`allow_mercs`) VALUES
  (304125400, 124, 31, 'templeveeshan', 'The Temple of Veeshan', 0, NULL, '', -1, -1, NULL, NULL, 2, '', -734.002, 207.3386, 80.46875, 0, 0, 46, 255, 0, 54, 1, -2500, 50, 1200, 30, 1200, 10, 60, 10, 0, 255, 2.50, 0.4, 0, 60, 10, 10, 30, 300, 60, 10, 10, 30, 1200, 60, 10, 10, 30, 1200, 60, 10, 10, 30, 1200, 0.33, '', 0, 1, 0, 0, 0, 0, 600000, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.4, 0, 0, 180, 180, 180, 600, 600, 0, 50, 10, 1, 60, 0, 0);

-- ---------- dynamic_zone_templates (GM-requestable only; no quest scripts shipped) ----------
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921100, 752, 31, 'High Priest Syltetzalvek', 6, 54, 21600, 752, 65.125, 170.375, 0.5, 0, 1, 2148.0, -208.0, -298.09221, 0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921101, 754, 31, 'The Madness of King Tormax', 6, 54, 21600, 754, 1667.75, -919.75, -179.4375, 0, 1, 1652.0, -930.0, -185.28955, 0);
)L554_7";
  s += R"L554_8(INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921102, 756, 31, 'Danela''s Stand', 6, 54, 21600, 756, 229.0, -255.0, -401.34375, 0, 1, 539.0, 444.0, -375.34375, 0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921103, 755, 31, 'Zeixshi-Kar''s Shard', 6, 54, 21600, 755, -265, -7700, 186.25357, 0, 1, 117.0, -7226.0, 158.15625, 0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921120, 757, 31, 'A Feast for Zalikor', 6, 54, 21600, 757, 493.0, 432.0, 26.8665, 96.0, 1, 493.0, 432.0, 26.8665, 96.0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921121, 757, 32, 'Velishan''s Revenge', 6, 54, 21600, 757, 145.0, 1483.0, -35.875, 101.0, 1, 493.0, 432.0, 26.8665, 96.0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921122, 758, 31, 'Heart of the Oak', 6, 54, 21600, 728, 2765.0, -600.0, 9.7762, 345.0, 1, 110.0, -690.0, 18.7652, 0.0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921123, 759, 31, 'Grelleth, Her Majesty the Queen', 6, 54, 21600, 759, 278.0, 1180.0, -2.9626, 128.0, 1, 265.0, 2870.0, 11.2982, 0.0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921124, 760, 31, 'A Matter of Life and Death', 6, 54, 21600, 760, -75.0, -123.0, -2.04607, 347.0, 1, 75.0, 231.0, -2.04607, 0.0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921125, 753, 31, 'Valley of King Xorbb', 6, 54, 21600, 753, -945.0, -1410.0, 105.626, 215.0, 1, -886.0, -1380.0, 104.479, 258.0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921140, 763, 31, 'Champions of the People', 6, 54, 21600, 763, 5.0, 986.0, 142.91, 0.0, 1, -4.0, 424.0, 267.237, 0.0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921141, 764, 31, 'Dispelling the Shadows', 6, 54, 21600, 764, 134.0, 1180.0, 30.49738, 0.0, 1, 741.0, 1990.0, 159.215, 0.0);
INSERT INTO `dynamic_zone_templates` (`id`,`zone_id`,`zone_version`,`name`,`min_players`,`max_players`,`duration_seconds`,`return_zone_id`,`return_x`,`return_y`,`return_z`,`return_h`,`override_zone_in`,`zone_in_x`,`zone_in_y`,`zone_in_z`,`zone_in_h`) VALUES
  (921180, 124, 31, 'Corrupted Temple of Veeshan', 6, 54, 21600, 120, 657.256, 1390.12, -199.21875, 0, 1, -734.002, 207.3386, 80.46875, 0);

-- ---------- npc_types (instance actors and cache objects; nothing spawns them at version 0) ----------
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304121100, 'High_Priest_Syltetzalvek', '', 103, 695, 1, 1, 18000000, 0, 2, 3, 3, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 11488, 11488, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 172, 0, 0, 0, 482, 0, 0, 0, 25, 0, 382, 382, 382, 382, 382, 382, 382, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304121101, 'Undercity_Vanguard', '', 100, 695, 1, 1, 2500000, 0, 2, 22, 22, 0, 6.7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 11193, 11193, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 176, 0, 0, 0, 486, 0, 0, 0, 25, 0, 385, 385, 385, 385, 385, 385, 385, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304121102, 'Expedition_Pathfinder', '', 100, 128, 1, 32, 1000000, 0, 1, 16, 7, 0, 7.5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 4, 0, 0, 6, 6, 0, 255, 0, 0, 0, 752109, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 184, 0, 0, 0, 495, 0, 0, 0, 25, 1, 391, 391, 391, 391, 391, 391, 391, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304121103, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304121500, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304121120, 'King_Tormax', '', 103, 188, 1, 4, 18000000, 0, 2, 0, 0, 0, 22, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 85, 0, 'IT10', 28, 28, 7, 1.5, 0, 0, 0, 0, 0, 0, 164, 0, 0, 0, 474, 0, 0, 0, 25, 0, 376, 376, 376, 376, 376, 376, 376, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304121121, 'Royal_Company_Guard', '', 100, 188, 1, 4, 2500000, 0, 2, 0, 0, 0, 22, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 190, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 164, 0, 0, 0, 474, 0, 0, 0, 25, 0, 376, 376, 376, 376, 376, 376, 376, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_8";
  s += R"L554_9(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304121122, 'Expedition_Hall_Marshal', '', 100, 189, 1, 4, 1000000, 0, 2, 0, 0, 0, 24, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 172, 0, 0, 0, 482, 0, 0, 0, 25, 1, 382, 382, 382, 382, 382, 382, 382, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304121123, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304121510, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304121140, 'Danela_Icewind', '', 103, 8, 1, 1, 18000000, 0, 0, 2, 0, 0, 4, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 0, 0, 2, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 194, 194, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 490, 0, 0, 0, 25, 1, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304121141, 'Gallery_Raider', '', 100, 458, 1, 1, 2500000, 0, 2, 6, 6, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 43, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 168, 0, 0, 0, 478, 0, 0, 0, 25, 0, 379, 379, 379, 379, 379, 379, 379, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304121142, 'Expedition_Retreat_Warden', '', 100, 645, 1, 1, 1000000, 0, 0, 1, 1, 0, 4, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 176, 0, 0, 0, 486, 0, 0, 0, 25, 1, 385, 385, 385, 385, 385, 385, 385, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304121143, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304121520, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304121160, 'Zeixshi_Kar', '', 103, 184, 1, 26, 18000000, 0, 2, 0, 0, 0, 25, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 188, 0, 0, 0, 499, 0, 0, 0, 25, 0, 394, 394, 394, 394, 394, 394, 394, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304121161, 'Shardside_Reserve', '', 100, 374, 1, 24, 2500000, 0, 2, 1, 1, 0, 4, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 168, 0, 0, 0, 478, 0, 0, 0, 25, 0, 379, 379, 379, 379, 379, 379, 379, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304121162, 'Expedition_Ridge_Scout', '', 100, 645, 1, 1, 1000000, 0, 0, 3, 3, 0, 4, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 168, 0, 0, 0, 478, 0, 0, 0, 25, 1, 379, 379, 379, 379, 379, 379, 379, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_9";
  s += R"L554_10(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304121163, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304121530, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122100, 'Zalikor', '', 103, 530, 1, 26, 20000000, 0, 2, 3, 3, 0, 40, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 26, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 490, 0, 0, 0, 25, 0, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122101, 'Brood_Ward', '', 100, 522, 1, 1, 2750000, 0, 0, 1, 0, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 490, 0, 0, 0, 25, 1, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304122102, 'Expedition_Pathfinder', '', 100, 530, 1, 26, 1000000, 0, 2, 1, 1, 0, 36, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 188, 0, 0, 0, 499, 0, 0, 0, 25, 1, 394, 394, 394, 394, 394, 394, 394, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122103, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304122500, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122112, 'Velishan', '', 103, 432, 1, 26, 20500000, 0, 2, 4, 0, 0, 18, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 188, 0, 0, 0, 495, 0, 0, 0, 25, 0, 394, 394, 394, 394, 394, 394, 394, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304122113, 'Clearing_Sentinel', '', 100, 522, 1, 1, 2750000, 0, 0, 1, 0, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 490, 0, 0, 0, 25, 1, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122114, 'Expedition_Pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 14, 0, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 757071, 0, 0, 0, 155, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 188, 0, 0, 0, 499, 0, 0, 0, 25, 1, 394, 394, 394, 394, 394, 394, 394, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122115, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304122501, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_10";
  s += R"L554_11(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304122124, 'Guardian_of_the_Heartwood', '', 103, 644, 1, 22, 21000000, 0, 2, 3, 3, 0, 4, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 172, 0, 0, 0, 482, 0, 0, 0, 25, 0, 382, 382, 382, 382, 382, 382, 382, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122125, 'Rootwarden', '', 100, 644, 1, 22, 2750000, 0, 2, 3, 3, 0, 3, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 152, 0, 0, 0, 462, 0, 0, 0, 25, 0, 366, 366, 366, 366, 366, 366, 366, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122126, 'Expedition_Pathfinder', '', 100, 695, 1, 1, 1000000, 0, 2, 14, 14, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 255, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 168, 0, 0, 0, 474, 0, 0, 0, 25, 0, 375, 375, 375, 375, 375, 375, 375, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304122127, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304122502, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122136, 'Queen_Grelleth', '', 103, 696, 1, 1, 21500000, 0, 2, 2, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 11458, 10670, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 188, 0, 0, 0, 499, 0, 0, 0, 25, 0, 394, 394, 394, 394, 394, 394, 394, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122137, 'Palace_Reserve', '', 100, 696, 1, 1, 2750000, 0, 2, 2, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 11458, 10670, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 490, 0, 0, 0, 25, 0, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304122138, 'Expedition_Pathfinder', '', 100, 695, 1, 1, 1000000, 0, 2, 19, 19, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 19, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 12173, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 490, 0, 0, 0, 25, 1, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122139, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304122503, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122148, 'Marnek', '', 103, 60, 1, 3, 22000000, 0, 2, 1, 1, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 490, 0, 0, 0, 25, 1, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_11";
  s += R"L554_12(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304122149, 'Reliquary_Sentry', '', 100, 60, 1, 3, 2750000, 0, 2, 1, 1, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 11741, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 176, 0, 0, 0, 486, 0, 0, 0, 25, 0, 385, 385, 385, 385, 385, 385, 385, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122150, 'Expedition_Pathfinder', '', 100, 5, 1, 1, 1000000, 0, 1, 3, 0, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 0, 1, 3, 0, 0, 3, 255, 0, 0, 0, 0, 0, 0, 0, 12148, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 490, 0, 0, 0, 25, 1, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122151, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304122504, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304122160, 'Guardian_of_the_Gate', '', 103, 469, 1, 7, 22500000, 0, 2, 2, 2, 0, 8, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 495, 0, 0, 0, 25, 0, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122161, 'Gate_Watch', '', 100, 433, 1, 1, 2750000, 0, 2, 2, 2, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 11040, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 184, 0, 0, 0, 495, 0, 0, 0, 25, 0, 391, 391, 391, 391, 391, 391, 391, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122162, 'Expedition_Pathfinder', '', 100, 11, 1, 1, 1000000, 0, 0, 4, 0, 0, 3.5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 5, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 156, 0, 0, 0, 466, 0, 0, 0, 25, 1, 370, 370, 370, 370, 370, 370, 370, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304122163, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304122505, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122172, 'Yymp_the_Infernal', '', 103, 469, 1, 7, 23000000, 0, 2, 2, 2, 0, 8, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 495, 0, 0, 0, 25, 0, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122173, 'Furnace_Sentry', '', 100, 433, 1, 1, 2750000, 0, 2, 2, 2, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 11040, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 184, 0, 0, 0, 495, 0, 0, 0, 25, 0, 391, 391, 391, 391, 391, 391, 391, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_12";
  s += R"L554_13(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304122174, 'Expedition_Pathfinder', '', 100, 11, 1, 1, 1000000, 0, 0, 4, 0, 0, 3.5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 5, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 156, 0, 0, 0, 466, 0, 0, 0, 25, 1, 370, 370, 370, 370, 370, 370, 370, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122175, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304122506, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122184, 'King_Xorbb', '', 103, 469, 1, 7, 23500000, 0, 2, 2, 2, 0, 8, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9500, 24000, 2, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 180, 0, 0, 0, 495, 0, 0, 0, 25, 0, 388, 388, 388, 388, 388, 388, 388, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304122185, 'Royal_Watch', '', 100, 433, 1, 1, 2750000, 0, 2, 2, 2, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 8500, 1, '', '', 25, 25, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 11040, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 184, 0, 0, 0, 495, 0, 0, 0, 25, 0, 391, 391, 391, 391, 391, 391, 391, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122186, 'Expedition_Pathfinder', '', 100, 11, 1, 1, 1000000, 0, 0, 4, 0, 0, 3.5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 5, 0, 0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 0, 0, 0, 0, 0, 0, 156, 0, 0, 0, 466, 0, 0, 0, 25, 1, 370, 370, 370, 370, 370, 370, 370, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304122187, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304122507, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304123100, 'Arena_Oathbreaker', '', 104, 217, 1, 1, 26000000, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 12000, 27000, 2, '', '', 20, 15, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '''IT10''', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 482, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304123101, 'Banner_Guard', '', 100, 217, 1, 1, 2900000, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 9000, 1, '', '', 20, 15, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '''IT10''', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 482, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304123104, 'Court_Reserve', '', 100, 217, 1, 1, 3800000, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5200, 11500, 1, '', '', 20, 15, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '''IT10''', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 482, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_13";
  s += R"L554_14(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304123102, 'Expedition_Pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 25, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304123103, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304123500, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304123120, 'Veil_Custodian', '', 104, 230, 1, 1, 28000000, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 12000, 27000, 2, '', '', 20, 15, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '''IT10''', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 482, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304123121, 'Lantern_Thief', '', 100, 85, 1, 3, 2900000, 0, 2, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3500, 9000, 1, '', '', 20, 15, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '''IT10''', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 482, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304123124, 'Inner_Watch', '', 100, 85, 1, 3, 3800000, 0, 2, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5200, 11500, 1, '', '', 20, 15, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '''IT10''', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 482, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304123122, 'Expedition_Pathfinder', '', 100, 230, 1, 1, 1000000, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '''IT10''', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 482, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304123123, 'Raid_Victory_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304123501, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304123125, 'Shawl_Tribute_Cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304123502, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 25, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125170, 'a_temple_custodian', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_14";
  s += R"L554_15(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125100, 'a_Aaryonar_echo', '', 103, 184, 1, 30, 19000000, 0, 2, 2, 2, 0, 30, 0, 0, 89, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9000, 21000, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.75, 225, 190, 170, 190, 185, 200, 44, 1, 1, 0, 560, 0, 0, 0, 24, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 80, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125101, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 2300000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 24, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125102, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125103, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125500, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125104, 'a_corrupted_reserve', '', 100, 163, 1, 26, 3250000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 24, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125105, 'a_Cekenar_echo', '', 103, 49, 1, 29, 19450000, 0, 2, 2, 2, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9260, 21520, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 200, 1000, 130, 105, 105, 200, 44, 1, 1, 0, 560, 0, 0, 0, 25, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125106, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 2385000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 25, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125107, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125108, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125501, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_15";
  s += R"L554_16(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125109, 'a_corrupted_reserve', '', 100, 163, 1, 26, 3340000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 25, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125110, 'a_Dagarn_the_Destroyer_echo', '', 103, 158, 1, 26, 19900000, 0, 2, 0, 0, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9520, 22040, 2, '', '', 150, 100, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 250, 150, 75, 1000, 75, 200, 60, 1, 1, 0, 900, 0, 0, 0, 26, 0, 298, 298, 298, 298, 298, 298, 298, 1, 0, 1, 0, 1, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125111, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 2470000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 26, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125112, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125113, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125502, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125114, 'a_corrupted_reserve', '', 100, 163, 1, 26, 3430000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 26, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125115, 'a_Jorlleag_echo', '', 103, 49, 1, 29, 20350000, 0, 2, 1, 1, 0, 6, 0, 0, 76, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9780, 22560, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 200, 1000, 95, 100, 95, 91, 44, 1, 1, 0, 560, 0, 0, 0, 24, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125116, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 2555000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 24, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125117, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_16";
  s += R"L554_17(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125118, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125503, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125119, 'a_corrupted_reserve', '', 100, 163, 1, 26, 3520000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 24, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125120, 'a_Lady_Mirenilla_echo', '', 103, 49, 1, 30, 20800000, 0, 2, 5, 5, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10040, 23080, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 210, 370, 1000, 160, 1000, 200, 44, 1, 1, 0, 560, 0, 0, 0, 25, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 80, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125121, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 2640000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 25, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125122, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125123, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125504, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125124, 'a_corrupted_reserve', '', 100, 163, 1, 26, 3610000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 25, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125125, 'a_Lady_Nevederia_echo', '', 103, 49, 1, 30, 21250000, 0, 2, 2, 2, 0, 6, 0, 0, 151, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10300, 23600, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 185, 80, 75, 105, 95, 200, 44, 1, 1, 0, 560, 0, 0, 0, 26, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125126, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 2725000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 26, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_17";
  s += R"L554_18(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125127, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125128, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125505, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125129, 'a_corrupted_reserve', '', 100, 163, 1, 26, 3700000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 26, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125130, 'a_Lord_Feshlak_echo', '', 103, 49, 1, 30, 21700000, 0, 2, 7, 3, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10560, 24120, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 200, 150, 135, 150, 135, 200, 44, 1, 1, 0, 550, 0, 0, 0, 24, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 110, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125131, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 2810000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 24, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125132, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125133, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125506, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125134, 'a_corrupted_reserve', '', 100, 163, 1, 26, 3790000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 24, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125135, 'a_Lord_Koi_Doken_echo', '', 103, 165, 1, 30, 22150000, 0, 2, 1, 0, 0, 30, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10820, 24640, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 195, 145, 120, 165, 120, 200, 44, 1, 1, 0, 484, 0, 0, 0, 25, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_18";
  s += R"L554_19(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125136, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 2895000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 25, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125137, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125138, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125507, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125139, 'a_corrupted_reserve', '', 100, 163, 1, 26, 3880000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 25, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125140, 'a_Lord_Kreizenn_echo', '', 103, 49, 1, 30, 22600000, 0, 2, 0, 0, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 11080, 25160, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 60, 1000, 140, 1000, 135, 200, 44, 1, 1, 0, 570, 0, 0, 0, 26, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 80, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125141, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 2980000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 26, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125142, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125143, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125508, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125144, 'a_corrupted_reserve', '', 100, 163, 1, 26, 3970000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 26, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_19";
  s += R"L554_20(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125145, 'a_Lord_Vyemm_echo', '', 103, 184, 1, 30, 23050000, 0, 2, 1, 1, 0, 30, 0, 0, 61, 0, 0, 0, 0, 0, 0, 0, 0, 0, 11340, 25680, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 1000, 1000, 80, 85, 1000, 200, 44, 1, 1, 0, 560, 0, 0, 0, 24, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 80, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125146, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 3065000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 24, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125147, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125148, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125509, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125149, 'a_corrupted_reserve', '', 100, 163, 1, 26, 4060000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 24, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125150, 'a_Sevalak_echo', '', 103, 49, 1, 29, 23500000, 0, 2, 3, 3, 0, 6, 0, 0, 41, 0, 0, 0, 0, 0, 0, 0, 0, 0, 11600, 26200, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 205, 160, 1000, 80, 1000, 200, 44, 1, 1, 0, 520, 0, 0, 0, 25, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125151, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 3150000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 25, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125152, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125153, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125510, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_20";
  s += R"L554_21(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125154, 'a_corrupted_reserve', '', 100, 163, 1, 26, 4150000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 25, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125155, 'a_Zlexak_echo', '', 103, 49, 1, 29, 23950000, 0, 2, 4, 4, 0, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 11860, 26720, 2, '', '', 250, 150, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 180, 90, 100, 90, 100, 200, 44, 1, 1, 0, 560, 0, 0, 0, 26, 0, 281, 281, 281, 281, 281, 281, 281, 1, 0, 1, 0, 1, 115, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125156, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 3235000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 26, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125157, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125158, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125511, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125159, 'a_corrupted_reserve', '', 100, 163, 1, 26, 4240000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 26, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125160, 'a_Vulak_Aerr_echo', '', 105, 184, 1, 30, 34000000, 0, 2, 0, 0, 0, 30, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 14500, 29000, 2, '', '', 250, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 80, 100, 1000, 100, 1000, 200, 60, 1, 1, 0, 950, 0, 1, 0, 24, 0, 298, 298, 298, 298, 298, 298, 298, 1, 0, 1, 0, 1, 110, 110, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 100, 100, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125161, 'a_corrupted_watch_drake', '', 100, 154, 1, 26, 3320000, 0, 2, 0, 0, 0, 8, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3100, 8500, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 1000, 55, 40, 140, 70, 40, 36, 1, 1, 0, 469, 0, 0, 0, 24, 0, 273, 273, 273, 273, 273, 273, 273, 1, 0, 1, 0, 1, 100, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125162, 'a_temple_pathfinder', '', 100, 6, 1, 1, 1000000, 0, 0, 12, 7, 0, 5, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 12, 2, 19, 1, 1, 19, 255, 0, 0, 0, 752133, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 0, 0, 0, 0, 0, 0, 160, 0, 0, 0, 470, 0, 0, 0, 24, 0, 373, 373, 373, 373, 373, 373, 373, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);
)L554_21";
  s += R"L554_22(INSERT INTO `npc_types` (`id`,`name`,`lastname`,`level`,`race`,`class`,`bodytype`,`hp`,`mana`,`gender`,`texture`,`helmtexture`,`herosforgemodel`,`size`,`hp_regen_rate`,`hp_regen_per_second`,`mana_regen_rate`,`loottable_id`,`merchant_id`,`greed`,`alt_currency_id`,`npc_spells_id`,`npc_spells_effects_id`,`npc_faction_id`,`adventure_template_id`,`trap_template`,`mindmg`,`maxdmg`,`attack_count`,`npcspecialattks`,`special_abilities`,`aggroradius`,`assistradius`,`face`,`luclin_hairstyle`,`luclin_haircolor`,`luclin_eyecolor`,`luclin_eyecolor2`,`luclin_beardcolor`,`luclin_beard`,`drakkin_heritage`,`drakkin_tattoo`,`drakkin_details`,`armortint_id`,`armortint_red`,`armortint_green`,`armortint_blue`,`d_melee_texture1`,`d_melee_texture2`,`ammo_idfile`,`prim_melee_type`,`sec_melee_type`,`ranged_type`,`runspeed`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`PhR`,`see_invis`,`see_invis_undead`,`qglobal`,`AC`,`npc_aggro`,`spawn_limit`,`attack_speed`,`attack_delay`,`findable`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`see_hide`,`see_improved_hide`,`trackable`,`isbot`,`exclude`,`ATK`,`Accuracy`,`Avoidance`,`slow_mitigation`,`version`,`maxlevel`,`scalerate`,`private_corpse`,`unique_spawn_by_name`,`underwater`,`isquest`,`emoteid`,`spellscale`,`healscale`,`no_target_hotkey`,`raid_target`,`armtexture`,`bracertexture`,`handtexture`,`legtexture`,`feettexture`,`light`,`walkspeed`,`peqid`,`unique_`,`fixed`,`ignore_despawn`,`show_name`,`untargetable`,`charm_ac`,`charm_min_dmg`,`charm_max_dmg`,`charm_attack_delay`,`charm_accuracy_rating`,`charm_avoidance_rating`,`charm_atk`,`skip_global_loot`,`rare_spawn`,`stuck_behavior`,`model`,`flymode`,`always_aggro`,`exp_mod`,`heroic_strikethrough`,`faction_amount`,`keeps_sold_items`,`is_parcel_merchant`,`multiquest_enabled`,`npc_tint_id`) VALUES
  (304125163, 'a_corrupted_temple_cache', '', 100, 378, 62, 5, 1, 0, 2, 2, 0, 0, 3, 0, 0, 0, 304125512, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, '', '24,1^25,1^35,1', 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 0, 35, 35, 35, 35, 35, 0, 0, 0, 0, 0, 335, 0, 0, 0, 24, 0, 75, 75, 75, 75, 80, 75, 75, 0, 0, 1, 0, 1, 0, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 100, 0, 0, 1, 0, 0, 0),
  (304125164, 'a_corrupted_reserve', '', 100, 163, 1, 26, 4330000, 0, 2, 1, 0, 0, 7, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4800, 11000, 1, '', '', 150, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'IT10', 28, 28, 7, 1.25, 185, 335, 40, 60, 40, 37, 20, 1, 1, 0, 441, 0, 0, 0, 24, 0, 257, 257, 257, 257, 257, 257, 257, 1, 0, 1, 0, 1, 85, 80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, -1, 0, 100, 0, 0, 1, 0, 0, 0);

-- ---------- spawngroup ----------
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304121202, 'RoF Tier One Expedition_Pathfinder');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304121222, 'RoF Tier One Expedition_Hall_Marshal');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304121242, 'RoF Tier One Expedition_Retreat_Warden');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304121262, 'RoF Tier One Expedition_Ridge_Scout');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304122202, 'RoF Tier 2 Guide 304122001');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304122214, 'RoF Tier 2 Guide 304122002');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304122226, 'RoF Tier 2 Guide 304122003');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304122238, 'RoF Tier 2 Guide 304122004');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304122250, 'RoF Tier 2 Guide 304122005');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304122262, 'RoF Tier 2 Guide 304122006');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304122274, 'RoF Tier 2 Guide 304122007');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304122286, 'RoF Tier 2 Guide 304122008');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304123202, 'RoF Tier 3 Guide 304123001');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304123222, 'RoF Tier 3 Guide 304123002');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125202, 'Corrupted Temple guide 1');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125207, 'Corrupted Temple guide 2');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125212, 'Corrupted Temple guide 3');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125217, 'Corrupted Temple guide 4');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125222, 'Corrupted Temple guide 5');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125227, 'Corrupted Temple guide 6');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125232, 'Corrupted Temple guide 7');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125237, 'Corrupted Temple guide 8');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125242, 'Corrupted Temple guide 9');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125247, 'Corrupted Temple guide 10');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125252, 'Corrupted Temple guide 11');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125257, 'Corrupted Temple guide 12');
INSERT INTO `spawngroup` (`id`,`name`) VALUES
  (304125262, 'Corrupted Temple guide 13');

-- ---------- spawn2 (instance versions > 0 only) ----------
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304121302, 304121202, 'shardslanding', 31, 2162.0, -208.0, -298.09211, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304121322, 304121222, 'kaelshard', 31, 1660.0, -920.0, -179.4375, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304121342, 304121242, 'crystalshard', 31, 535.0, 460.0, -375.34375, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304121362, 304121262, 'eastwastesshard', 31, 103.0, -7228.0, 158.15625, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304122302, 304122202, 'breedinggrounds', 31, 516.0, 418.0, 26.4743, 368.0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304122314, 304122214, 'breedinggrounds', 32, 493.0, 432.0, 26.8665, 96.0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304122326, 304122226, 'eviltree', 31, 110.0, -650.0, 11.1067, 128.0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304122338, 304122238, 'grelleth', 31, 265.0, 2900.0, 11.4705, 128.0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304122350, 304122250, 'chapterhouse', 31, 65.0, 205.0, -2.04607, 253.0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304122362, 304122262, 'xorbb', 31, -856.0, -1380.0, 103.884499, 256.0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304122374, 304122274, 'xorbb', 31, -803.0, -1410.0, 104.092796, 128.0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304122386, 304122286, 'xorbb', 31, -780.0, -1460.0, 104.966904, 0.0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304123302, 304123202, 'chelsithreborn', 31, 10.0, 424.0, 267.239868, 0.0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304123322, 304123222, 'poshadow', 31, 727.0, 1988.0, 159.215363, 0.0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125302, 304125202, 'templeveeshan', 31, -766.002, 207.3386, 80.46875, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125307, 304125207, 'templeveeshan', 31, -1241.2927, 1967.108, 160.4375, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125312, 304125212, 'templeveeshan', 31, -1343.6309, 205.6292, 111.74476, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125317, 304125217, 'templeveeshan', 31, -1780.0106, 1606.0189, 170.4375, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125322, 304125222, 'templeveeshan', 31, -133.271, 968.8674, 110.46875, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125327, 304125227, 'templeveeshan', 31, -1640.0674, 1624.4211, 170.4375, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125332, 304125232, 'templeveeshan', 31, -1235.5695, -55.6839, 71.70822, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125337, 304125237, 'templeveeshan', 31, -28.1528, 728.144, 95.46875, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
)L554_22";
  s += R"L554_23(  (304125342, 304125242, 'templeveeshan', 31, -1683.4047, 187.6331, 60.46875, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125347, 304125247, 'templeveeshan', 31, -12.3864, -296.135, 20.5, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125352, 304125252, 'templeveeshan', 31, -1232.0819, 1646.0038, 160.4375, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125357, 304125257, 'templeveeshan', 31, -1415.1306, 1796.5414, 160.4375, 0, 86400, 0, 0, 0, 1);
INSERT INTO `spawn2` (`id`,`spawngroupID`,`zone`,`version`,`x`,`y`,`z`,`heading`,`respawntime`,`variance`,`pathgrid`,`_condition`,`cond_value`) VALUES
  (304125362, 304125262, 'templeveeshan', 31, -718.1428, 509.128, 118.4375, 0, 86400, 0, 0, 0, 1);

-- ---------- spawnentry ----------
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304121202, 304121102, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304121222, 304121122, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304121242, 304121142, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304121262, 304121162, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304122202, 304122102, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304122214, 304122114, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304122226, 304122126, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304122238, 304122138, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304122250, 304122150, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304122262, 304122162, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304122274, 304122174, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304122286, 304122186, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304123202, 304123102, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304123222, 304123122, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125202, 304125102, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125207, 304125107, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125212, 304125112, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125217, 304125117, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125222, 304125122, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125227, 304125127, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125232, 304125132, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125237, 304125137, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125242, 304125142, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125247, 304125147, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125252, 304125152, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125257, 304125157, 100, 1);
INSERT INTO `spawnentry` (`spawngroupID`,`npcID`,`chance`,`condition_value_filter`) VALUES
  (304125262, 304125162, 100, 1);

-- ---------- loottable ----------
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304121500, 'High Priest Syltetzalvek raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304121510, 'The Madness of King Tormax raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304121520, 'Danela''s Stand raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304121530, 'Zeixshi-Kar''s Shard raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304122500, 'A Feast for Zalikor raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304122501, 'Velishan''s Revenge raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304122502, 'Heart of the Oak raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304122503, 'Grelleth, Her Majesty the Queen raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304122504, 'A Matter of Life and Death raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304122505, 'Guardian of the Gate raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304122506, 'Yymp the Infernal raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304122507, 'The Return of King Xorbb raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304123500, 'Champions of the People raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304123501, 'Dispelling the Shadows raid cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304123502, 'Dispelling the Shadows shawl cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125500, 'Aaryonar cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125501, 'Cekenar cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125502, 'Dagarn the Destroyer cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125503, 'Jorlleag cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125504, 'Lady Mirenilla cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125505, 'Lady Nevederia cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125506, 'Lord Feshlak cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125507, 'Lord Koi`Doken cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125508, 'Lord Kreizenn cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125509, 'Lord Vyemm cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125510, 'Sevalak cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125511, 'Zlexak cache');
INSERT INTO `loottable` (`id`,`name`) VALUES
  (304125512, 'Vulak`Aerr cache');

-- ---------- lootdrop ----------
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121540, 'High Priest Syltetzalvek armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121541, 'High Priest Syltetzalvek gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121542, 'High Priest Syltetzalvek weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121543, 'High Priest Syltetzalvek spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121554, 'The Madness of King Tormax armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121555, 'The Madness of King Tormax gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121556, 'The Madness of King Tormax weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121557, 'The Madness of King Tormax spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121568, 'Danela''s Stand armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121569, 'Danela''s Stand gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121570, 'Danela''s Stand weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121571, 'Danela''s Stand spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121582, 'Zeixshi-Kar''s Shard armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121583, 'Zeixshi-Kar''s Shard gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121584, 'Zeixshi-Kar''s Shard weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304121585, 'Zeixshi-Kar''s Shard spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122600, 'A Feast for Zalikor armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122601, 'A Feast for Zalikor gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122602, 'A Feast for Zalikor weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122603, 'A Feast for Zalikor spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122605, 'Velishan''s Revenge armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122606, 'Velishan''s Revenge gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122607, 'Velishan''s Revenge weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122608, 'Velishan''s Revenge spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122610, 'Heart of the Oak armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122611, 'Heart of the Oak gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122612, 'Heart of the Oak weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122613, 'Heart of the Oak spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122615, 'Grelleth, Her Majesty the Queen armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122616, 'Grelleth, Her Majesty the Queen gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122617, 'Grelleth, Her Majesty the Queen weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122618, 'Grelleth, Her Majesty the Queen spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122620, 'A Matter of Life and Death armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122621, 'A Matter of Life and Death gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122622, 'A Matter of Life and Death weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122623, 'A Matter of Life and Death spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122625, 'Guardian of the Gate armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122626, 'Guardian of the Gate gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122627, 'Guardian of the Gate weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122628, 'Guardian of the Gate spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122630, 'Yymp the Infernal armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122631, 'Yymp the Infernal gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122632, 'Yymp the Infernal weapons');
)L554_23";
  s += R"L554_24(INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122633, 'Yymp the Infernal spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122635, 'The Return of King Xorbb armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122636, 'The Return of King Xorbb gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122637, 'The Return of King Xorbb weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122638, 'The Return of King Xorbb spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304122639, 'The Return of King Xorbb illusion scroll');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304123600, 'Champions of the People armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304123601, 'Champions of the People gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304123602, 'Champions of the People weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304123603, 'Champions of the People spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304123604, 'Dispelling the Shadows armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304123605, 'Dispelling the Shadows gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304123606, 'Dispelling the Shadows weapons');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304123607, 'Dispelling the Shadows spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304123608, 'Dispelling the Shadows shawl');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125600, 'Aaryonar armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125601, 'Aaryonar gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125602, 'Aaryonar spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125603, 'Cekenar armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125604, 'Cekenar gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125605, 'Cekenar spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125606, 'Dagarn the Destroyer armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125607, 'Dagarn the Destroyer gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125608, 'Dagarn the Destroyer spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125609, 'Jorlleag armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125610, 'Jorlleag gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125611, 'Jorlleag spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125612, 'Lady Mirenilla armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125613, 'Lady Mirenilla gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125614, 'Lady Mirenilla spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125615, 'Lady Nevederia armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125616, 'Lady Nevederia gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125617, 'Lady Nevederia spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125618, 'Lord Feshlak armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125619, 'Lord Feshlak gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125620, 'Lord Feshlak spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125621, 'Lord Koi`Doken armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125622, 'Lord Koi`Doken gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125623, 'Lord Koi`Doken spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125624, 'Lord Kreizenn armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125625, 'Lord Kreizenn gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125626, 'Lord Kreizenn spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125627, 'Lord Vyemm armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125628, 'Lord Vyemm gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125629, 'Lord Vyemm spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125630, 'Sevalak armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125631, 'Sevalak gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125632, 'Sevalak spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125633, 'Zlexak armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125634, 'Zlexak gear');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125635, 'Zlexak spells');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125636, 'Vulak`Aerr armor');
INSERT INTO `lootdrop` (`id`,`name`) VALUES
  (304125637, 'Vulak`Aerr gear');

-- ---------- loottable_entries ----------
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121500, 304121540, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121500, 304121541, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121500, 304121542, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121500, 304121543, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121510, 304121554, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121510, 304121555, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121510, 304121556, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121510, 304121557, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121520, 304121568, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121520, 304121569, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121520, 304121570, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121520, 304121571, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121530, 304121582, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121530, 304121583, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121530, 304121584, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304121530, 304121585, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122500, 304122600, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122500, 304122601, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122500, 304122602, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122500, 304122603, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122501, 304122605, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122501, 304122606, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122501, 304122607, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122501, 304122608, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122502, 304122610, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122502, 304122611, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122502, 304122612, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122502, 304122613, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122503, 304122615, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122503, 304122616, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122503, 304122617, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122503, 304122618, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122504, 304122620, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122504, 304122621, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122504, 304122622, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122504, 304122623, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122505, 304122625, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122505, 304122626, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122505, 304122627, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122505, 304122628, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122506, 304122630, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122506, 304122631, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122506, 304122632, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122506, 304122633, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122507, 304122635, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122507, 304122636, 1, 2, 2);
)L554_24";
  s += R"L554_25(INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122507, 304122637, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122507, 304122638, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304122507, 304122639, 1, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304123500, 304123600, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304123500, 304123601, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304123500, 304123602, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304123500, 304123603, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304123501, 304123604, 1, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304123501, 304123605, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304123501, 304123606, 1, 3, 3);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304123501, 304123607, 1, 4, 4);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`droplimit`,`mindrop`) VALUES
  (304123502, 304123608, 1, 3, 3);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125500, 304125600, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125500, 304125601, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125500, 304125602, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125501, 304125603, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125501, 304125604, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125501, 304125605, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125502, 304125606, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125502, 304125607, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125502, 304125608, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125503, 304125609, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125503, 304125610, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125503, 304125611, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125504, 304125612, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125504, 304125613, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125504, 304125614, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125505, 304125615, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125505, 304125616, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125505, 304125617, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125506, 304125618, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125506, 304125619, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125506, 304125620, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125507, 304125621, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125507, 304125622, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125507, 304125623, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125508, 304125624, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125508, 304125625, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125508, 304125626, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125509, 304125627, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125509, 304125628, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125509, 304125629, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125510, 304125630, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125510, 304125631, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125510, 304125632, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125511, 304125633, 1, 100, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125511, 304125634, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125511, 304125635, 1, 25, 1, 1);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125512, 304125636, 1, 100, 2, 2);
INSERT INTO `loottable_entries` (`loottable_id`,`lootdrop_id`,`multiplier`,`probability`,`droplimit`,`mindrop`) VALUES
  (304125512, 304125637, 1, 100, 2, 2);

-- ---------- lootdrop_entries ----------
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121540, 72225, 100),
  (304121540, 72226, 100),
  (304121540, 72227, 100),
  (304121540, 72228, 100),
  (304121540, 72229, 100),
  (304121540, 72230, 100),
  (304121540, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121541, 133200, 100),
  (304121541, 133203, 100),
  (304121541, 133210, 100),
  (304121541, 133213, 100),
  (304121541, 133217, 100),
  (304121541, 133221, 100),
  (304121541, 133226, 100),
  (304121541, 133228, 100),
  (304121541, 133231, 100),
  (304121541, 133236, 100),
  (304121541, 133241, 100),
  (304121541, 133247, 100),
  (304121541, 133251, 100),
  (304121541, 133256, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121542, 133260, 100),
  (304121542, 133266, 100),
  (304121542, 133270, 100),
  (304121542, 133273, 100),
  (304121542, 133275, 100),
  (304121542, 133277, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121543, 76555, 100),
  (304121543, 76556, 100),
  (304121543, 76557, 100),
  (304121543, 76558, 100),
  (304121543, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121554, 72225, 100),
  (304121554, 72226, 100),
  (304121554, 72227, 100),
  (304121554, 72228, 100),
  (304121554, 72229, 100),
  (304121554, 72230, 100),
  (304121554, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121555, 133205, 100),
  (304121555, 133207, 100),
  (304121555, 133211, 100),
  (304121555, 133215, 100),
  (304121555, 133218, 100),
  (304121555, 133222, 100),
  (304121555, 133225, 100),
  (304121555, 133232, 100),
  (304121555, 133235, 100),
  (304121555, 133239, 100),
  (304121555, 133242, 100),
  (304121555, 133245, 100),
  (304121555, 133250, 100),
  (304121555, 133253, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121556, 133262, 100),
  (304121556, 133265, 100),
  (304121556, 133267, 100),
  (304121556, 133269, 100),
  (304121556, 133271, 100),
  (304121556, 133278, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121557, 76555, 100),
  (304121557, 76556, 100),
  (304121557, 76557, 100),
  (304121557, 76558, 100),
  (304121557, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121568, 72225, 100),
  (304121568, 72226, 100),
  (304121568, 72227, 100),
  (304121568, 72228, 100),
  (304121568, 72229, 100),
  (304121568, 72230, 100),
  (304121568, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121569, 133202, 100),
  (304121569, 133206, 100),
  (304121569, 133209, 100),
  (304121569, 133214, 100),
  (304121569, 133216, 100),
  (304121569, 133219, 100),
  (304121569, 133224, 100),
  (304121569, 133229, 100),
  (304121569, 133233, 100),
  (304121569, 133238, 100),
  (304121569, 133240, 100),
  (304121569, 133243, 100),
  (304121569, 133249, 100),
  (304121569, 133252, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121570, 133263, 100),
  (304121570, 133272, 100),
  (304121570, 133274, 100),
)L554_25";
  s += R"L554_26(  (304121570, 133279, 100),
  (304121570, 133280, 100),
  (304121570, 133281, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121571, 76555, 100),
  (304121571, 76556, 100),
  (304121571, 76557, 100),
  (304121571, 76558, 100),
  (304121571, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121582, 72225, 100),
  (304121582, 72226, 100),
  (304121582, 72227, 100),
  (304121582, 72228, 100),
  (304121582, 72229, 100),
  (304121582, 72230, 100),
  (304121582, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121583, 133201, 100),
  (304121583, 133204, 100),
  (304121583, 133208, 100),
  (304121583, 133212, 100),
  (304121583, 133220, 100),
  (304121583, 133223, 100),
  (304121583, 133227, 100),
  (304121583, 133230, 100),
  (304121583, 133234, 100),
  (304121583, 133237, 100),
  (304121583, 133244, 100),
  (304121583, 133246, 100),
  (304121583, 133248, 100),
  (304121583, 133255, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121584, 133261, 100),
  (304121584, 133264, 100),
  (304121584, 133268, 100),
  (304121584, 133276, 100),
  (304121584, 133282, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304121585, 76555, 100),
  (304121585, 76556, 100),
  (304121585, 76557, 100),
  (304121585, 76558, 100),
  (304121585, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122600, 72232, 100),
  (304122600, 72233, 100),
  (304122600, 72234, 100),
  (304122600, 72235, 100),
  (304122600, 72236, 100),
  (304122600, 72237, 100),
  (304122600, 72238, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122601, 133505, 100),
  (304122601, 133516, 100),
  (304122601, 133518, 100),
  (304122601, 133527, 100),
  (304122601, 133535, 100),
  (304122601, 133543, 100),
  (304122601, 133546, 100),
  (304122601, 135621, 100),
  (304122601, 135634, 100),
  (304122601, 135637, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122602, 133564, 100),
  (304122602, 133575, 100),
  (304122602, 133578, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122603, 76555, 100),
  (304122603, 76556, 100),
  (304122603, 76557, 100),
  (304122603, 76558, 100),
  (304122603, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122605, 72232, 100),
  (304122605, 72233, 100),
  (304122605, 72234, 100),
  (304122605, 72235, 100),
  (304122605, 72236, 100),
  (304122605, 72237, 100),
  (304122605, 72238, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122606, 133504, 100),
  (304122606, 133510, 100),
  (304122606, 133515, 100),
  (304122606, 133524, 100),
  (304122606, 133532, 100),
  (304122606, 133547, 100),
  (304122606, 133548, 100),
  (304122606, 135619, 100),
  (304122606, 135629, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122607, 133567, 100),
  (304122607, 133570, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122608, 76555, 100),
  (304122608, 76556, 100),
  (304122608, 76557, 100),
  (304122608, 76558, 100),
  (304122608, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122610, 72232, 100),
  (304122610, 72233, 100),
  (304122610, 72234, 100),
  (304122610, 72235, 100),
  (304122610, 72236, 100),
  (304122610, 72237, 100),
  (304122610, 72238, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122611, 133503, 100),
  (304122611, 133508, 100),
  (304122611, 133517, 100),
  (304122611, 133525, 100),
  (304122611, 133534, 100),
  (304122611, 133545, 100),
  (304122611, 133552, 100),
  (304122611, 135626, 100),
  (304122611, 135639, 100),
  (304122611, 133706, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122612, 133566, 100),
  (304122612, 133571, 100),
  (304122612, 133581, 100),
  (304122612, 133582, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122613, 76555, 100),
  (304122613, 76556, 100),
  (304122613, 76557, 100),
  (304122613, 76558, 100),
  (304122613, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122615, 72232, 100),
  (304122615, 72233, 100),
  (304122615, 72234, 100),
  (304122615, 72235, 100),
  (304122615, 72236, 100),
  (304122615, 72237, 100),
  (304122615, 72238, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122616, 133502, 100),
  (304122616, 133509, 100),
  (304122616, 133519, 100),
  (304122616, 133528, 100),
  (304122616, 133533, 100),
  (304122616, 133544, 100),
  (304122616, 135622, 100),
  (304122616, 135632, 100),
  (304122616, 135633, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122617, 133536, 100),
  (304122617, 133569, 100),
  (304122617, 133572, 100),
  (304122617, 133579, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122618, 76555, 100),
  (304122618, 76556, 100),
  (304122618, 76557, 100),
  (304122618, 76558, 100),
  (304122618, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122620, 72232, 100),
  (304122620, 72233, 100),
  (304122620, 72234, 100),
  (304122620, 72235, 100),
  (304122620, 72236, 100),
  (304122620, 72237, 100),
  (304122620, 72238, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122621, 133707, 100),
  (304122621, 133507, 100),
  (304122621, 133513, 100),
  (304122621, 133520, 100),
  (304122621, 133529, 100),
  (304122621, 133540, 100),
  (304122621, 133549, 100),
  (304122621, 135628, 100),
  (304122621, 135630, 100),
  (304122621, 135640, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122622, 133555, 100),
  (304122622, 133560, 100),
  (304122622, 133563, 100),
  (304122622, 133574, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122623, 76555, 100),
  (304122623, 76556, 100),
  (304122623, 76557, 100),
  (304122623, 76558, 100),
  (304122623, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122625, 72232, 100),
  (304122625, 72233, 100),
  (304122625, 72234, 100),
  (304122625, 72235, 100),
  (304122625, 72236, 100),
  (304122625, 72237, 100),
  (304122625, 72238, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122626, 133506, 100),
  (304122626, 133511, 100),
  (304122626, 133521, 100),
  (304122626, 133530, 100),
  (304122626, 133537, 100),
  (304122626, 133551, 100),
  (304122626, 135620, 100),
  (304122626, 135625, 100),
  (304122626, 135627, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122627, 133556, 100),
  (304122627, 133565, 100),
  (304122627, 133576, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122628, 76555, 100),
  (304122628, 76556, 100),
  (304122628, 76557, 100),
  (304122628, 76558, 100),
  (304122628, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122630, 72232, 100),
  (304122630, 72233, 100),
  (304122630, 72234, 100),
  (304122630, 72235, 100),
  (304122630, 72236, 100),
  (304122630, 72237, 100),
  (304122630, 72238, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122631, 133501, 100),
  (304122631, 133514, 100),
  (304122631, 133523, 100),
  (304122631, 133526, 100),
  (304122631, 133539, 100),
  (304122631, 133542, 100),
  (304122631, 133550, 100),
  (304122631, 135624, 100),
  (304122631, 135631, 100),
  (304122631, 135635, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122632, 133562, 100),
  (304122632, 133568, 100),
  (304122632, 133577, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122633, 76555, 100),
  (304122633, 76556, 100),
  (304122633, 76557, 100),
  (304122633, 76558, 100),
  (304122633, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122635, 72232, 100),
  (304122635, 72233, 100),
  (304122635, 72234, 100),
  (304122635, 72235, 100),
  (304122635, 72236, 100),
  (304122635, 72237, 100),
  (304122635, 72238, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122636, 133708, 100),
  (304122636, 133500, 100),
  (304122636, 133512, 100),
  (304122636, 133522, 100),
  (304122636, 133531, 100),
  (304122636, 133538, 100),
  (304122636, 133541, 100),
  (304122636, 133553, 100),
  (304122636, 135623, 100),
  (304122636, 135636, 100),
  (304122636, 135638, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122637, 133561, 100),
  (304122637, 133573, 100),
  (304122637, 133580, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122638, 76555, 100),
  (304122638, 76556, 100),
  (304122638, 76557, 100),
  (304122638, 76558, 100),
  (304122638, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304122639, 138224, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123600, 72239, 100),
  (304123600, 72240, 100),
  (304123600, 72241, 100),
  (304123600, 72242, 100),
  (304123600, 72243, 100),
  (304123600, 72244, 100),
  (304123600, 72245, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123601, 139410, 100),
  (304123601, 139411, 100),
  (304123601, 139412, 100),
  (304123601, 139413, 100),
  (304123601, 139414, 100),
  (304123601, 139415, 100),
  (304123601, 139416, 100),
  (304123601, 139417, 100),
  (304123601, 139418, 100),
  (304123601, 139419, 100),
  (304123601, 139429, 100),
  (304123601, 139430, 100),
  (304123601, 139431, 100),
  (304123601, 139432, 100),
  (304123601, 139433, 100),
  (304123601, 139434, 100),
  (304123601, 139435, 100),
  (304123601, 139436, 100),
  (304123601, 139437, 100),
  (304123601, 139447, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123601, 139448, 100),
  (304123601, 139449, 100),
  (304123601, 139450, 100),
  (304123601, 139451, 100),
  (304123601, 139452, 100),
  (304123601, 139453, 100),
  (304123601, 139454, 100),
  (304123601, 139455, 100),
  (304123601, 139456, 100),
  (304123601, 139457, 100),
  (304123601, 139458, 100),
  (304123601, 139459, 100),
  (304123601, 139460, 100),
  (304123601, 139461, 100),
  (304123601, 139462, 100),
  (304123601, 139463, 100),
  (304123601, 139464, 100),
  (304123601, 139475, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123602, 139476, 100),
  (304123602, 139481, 100),
)L554_26";
  s += R"L554_27(  (304123602, 139483, 100),
  (304123602, 139484, 100),
  (304123602, 139486, 100),
  (304123602, 139488, 100),
  (304123602, 139491, 100),
  (304123602, 139493, 100),
  (304123602, 139495, 100),
  (304123602, 139496, 100),
  (304123602, 139641, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123603, 76555, 100),
  (304123603, 76556, 100),
  (304123603, 76557, 100),
  (304123603, 76558, 100),
  (304123603, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123604, 72239, 100),
  (304123604, 72240, 100),
  (304123604, 72241, 100),
  (304123604, 72242, 100),
  (304123604, 72243, 100),
  (304123604, 72244, 100),
  (304123604, 72245, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123605, 139400, 100),
  (304123605, 139401, 100),
  (304123605, 139402, 100),
  (304123605, 139403, 100),
  (304123605, 139404, 100),
  (304123605, 139405, 100),
  (304123605, 139406, 100),
  (304123605, 139407, 100),
  (304123605, 139408, 100),
  (304123605, 139409, 100),
  (304123605, 139420, 100),
  (304123605, 139421, 100),
  (304123605, 139422, 100),
  (304123605, 139423, 100),
  (304123605, 139424, 100),
  (304123605, 139425, 100),
  (304123605, 139426, 100),
  (304123605, 139427, 100),
  (304123605, 139428, 100),
  (304123605, 139438, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123605, 139439, 100),
  (304123605, 139440, 100),
  (304123605, 139441, 100),
  (304123605, 139442, 100),
  (304123605, 139443, 100),
  (304123605, 139444, 100),
  (304123605, 139445, 100),
  (304123605, 139446, 100),
  (304123605, 139465, 100),
  (304123605, 139466, 100),
  (304123605, 139467, 100),
  (304123605, 139468, 100),
  (304123605, 139469, 100),
  (304123605, 139470, 100),
  (304123605, 139471, 100),
  (304123605, 139472, 100),
  (304123605, 139473, 100),
  (304123605, 139474, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123606, 139477, 100),
  (304123606, 139480, 100),
  (304123606, 139482, 100),
  (304123606, 139485, 100),
  (304123606, 139487, 100),
  (304123606, 139489, 100),
  (304123606, 139490, 100),
  (304123606, 139492, 100),
  (304123606, 139494, 100),
  (304123606, 139497, 100),
  (304123606, 139498, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123607, 76555, 100),
  (304123607, 76556, 100),
  (304123607, 76557, 100),
  (304123607, 76558, 100),
  (304123607, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304123608, 81105, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125600, 72225, 100),
  (304125600, 72226, 100),
  (304125600, 72227, 100),
  (304125600, 72228, 100),
  (304125600, 72229, 100),
  (304125600, 72230, 100),
  (304125600, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125601, 75868, 100),
  (304125601, 75884, 100),
  (304125601, 75896, 100),
  (304125601, 75900, 100),
  (304125601, 75908, 100),
  (304125601, 75910, 100),
  (304125601, 75935, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125602, 76555, 100),
  (304125602, 76556, 100),
  (304125602, 76557, 100),
  (304125602, 76558, 100),
  (304125602, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125603, 72225, 100),
  (304125603, 72226, 100),
  (304125603, 72227, 100),
  (304125603, 72228, 100),
  (304125603, 72229, 100),
  (304125603, 72230, 100),
  (304125603, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125604, 75888, 100),
  (304125604, 75918, 100),
  (304125604, 75921, 100),
  (304125604, 75927, 100),
  (304125604, 75931, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125605, 76555, 100),
  (304125605, 76556, 100),
  (304125605, 76557, 100),
  (304125605, 76558, 100),
  (304125605, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125606, 72225, 100),
  (304125606, 72226, 100),
  (304125606, 72227, 100),
  (304125606, 72228, 100),
  (304125606, 72229, 100),
  (304125606, 72230, 100),
  (304125606, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125607, 75866, 100),
  (304125607, 75877, 100),
  (304125607, 75879, 100),
  (304125607, 75880, 100),
  (304125607, 75881, 100),
  (304125607, 75892, 100),
  (304125607, 75901, 100),
  (304125607, 75911, 100),
  (304125607, 75937, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125608, 76555, 100),
  (304125608, 76556, 100),
  (304125608, 76557, 100),
  (304125608, 76558, 100),
  (304125608, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125609, 72225, 100),
  (304125609, 72226, 100),
  (304125609, 72227, 100),
  (304125609, 72228, 100),
  (304125609, 72229, 100),
  (304125609, 72230, 100),
  (304125609, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125610, 75869, 100),
  (304125610, 75872, 100),
  (304125610, 75883, 100),
  (304125610, 75894, 100),
  (304125610, 75933, 100),
  (304125610, 75934, 100),
  (304125610, 75936, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125611, 76555, 100),
  (304125611, 76556, 100),
  (304125611, 76557, 100),
  (304125611, 76558, 100),
  (304125611, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125612, 72225, 100),
  (304125612, 72226, 100),
  (304125612, 72227, 100),
  (304125612, 72228, 100),
  (304125612, 72229, 100),
  (304125612, 72230, 100),
  (304125612, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125613, 75863, 100),
  (304125613, 75865, 100),
  (304125613, 75870, 100),
  (304125613, 75873, 100),
  (304125613, 75893, 100),
  (304125613, 75899, 100),
  (304125613, 75915, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125614, 76555, 100),
  (304125614, 76556, 100),
  (304125614, 76557, 100),
  (304125614, 76558, 100),
  (304125614, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125615, 72225, 100),
  (304125615, 72226, 100),
  (304125615, 72227, 100),
  (304125615, 72228, 100),
  (304125615, 72229, 100),
  (304125615, 72230, 100),
  (304125615, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125616, 75887, 100),
  (304125616, 75890, 100),
  (304125616, 75895, 100),
  (304125616, 75903, 100),
  (304125616, 75916, 100),
  (304125616, 75926, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125617, 76555, 100),
  (304125617, 76556, 100),
  (304125617, 76557, 100),
  (304125617, 76558, 100),
  (304125617, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125618, 72225, 100),
  (304125618, 72226, 100),
  (304125618, 72227, 100),
  (304125618, 72228, 100),
  (304125618, 72229, 100),
  (304125618, 72230, 100),
  (304125618, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125619, 75864, 100),
  (304125619, 75875, 100),
  (304125619, 75876, 100),
  (304125619, 75882, 100),
  (304125619, 75885, 100),
  (304125619, 75889, 100),
  (304125619, 75897, 100),
  (304125619, 75929, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125620, 76555, 100),
  (304125620, 76556, 100),
  (304125620, 76557, 100),
  (304125620, 76558, 100),
  (304125620, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125621, 72225, 100),
  (304125621, 72226, 100),
  (304125621, 72227, 100),
  (304125621, 72228, 100),
  (304125621, 72229, 100),
  (304125621, 72230, 100),
  (304125621, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125622, 75858, 100),
  (304125622, 75871, 100),
  (304125622, 75878, 100),
  (304125622, 75886, 100),
  (304125622, 75898, 100),
  (304125622, 75904, 100),
  (304125622, 75924, 100),
  (304125622, 75925, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125623, 76555, 100),
  (304125623, 76556, 100),
  (304125623, 76557, 100),
  (304125623, 76558, 100),
  (304125623, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125624, 72225, 100),
  (304125624, 72226, 100),
  (304125624, 72227, 100),
  (304125624, 72228, 100),
  (304125624, 72229, 100),
  (304125624, 72230, 100),
  (304125624, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125625, 75862, 100),
  (304125625, 75874, 100),
  (304125625, 75905, 100),
  (304125625, 75909, 100),
  (304125625, 75912, 100),
  (304125625, 75913, 100),
  (304125625, 75919, 100),
  (304125625, 75922, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125626, 76555, 100),
  (304125626, 76556, 100),
  (304125626, 76557, 100),
  (304125626, 76558, 100),
  (304125626, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125627, 72225, 100),
  (304125627, 72226, 100),
  (304125627, 72227, 100),
  (304125627, 72228, 100),
  (304125627, 72229, 100),
  (304125627, 72230, 100),
  (304125627, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125628, 75859, 100),
  (304125628, 75861, 100),
  (304125628, 75914, 100),
  (304125628, 75920, 100),
  (304125628, 75923, 100),
  (304125628, 75930, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125629, 76555, 100),
  (304125629, 76556, 100),
  (304125629, 76557, 100),
  (304125629, 76558, 100),
  (304125629, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125630, 72225, 100),
  (304125630, 72226, 100),
  (304125630, 72227, 100),
  (304125630, 72228, 100),
  (304125630, 72229, 100),
  (304125630, 72230, 100),
  (304125630, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125631, 75906, 100),
  (304125631, 75907, 100),
  (304125631, 75917, 100),
  (304125631, 75938, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125632, 76555, 100),
  (304125632, 76556, 100),
  (304125632, 76557, 100),
  (304125632, 76558, 100),
  (304125632, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125633, 72225, 100),
  (304125633, 72226, 100),
  (304125633, 72227, 100),
  (304125633, 72228, 100),
  (304125633, 72229, 100),
  (304125633, 72230, 100),
  (304125633, 72231, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125634, 75860, 100),
)L554_27";
  s += R"L554_28(  (304125634, 75867, 100),
  (304125634, 75891, 100),
  (304125634, 75902, 100),
  (304125634, 75928, 100),
  (304125634, 75932, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125635, 76555, 100),
  (304125635, 76556, 100),
  (304125635, 76557, 100),
  (304125635, 76558, 100),
  (304125635, 76559, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125636, 72232, 100),
  (304125636, 72233, 100),
  (304125636, 72234, 100),
  (304125636, 72235, 100),
  (304125636, 72236, 100),
  (304125636, 72237, 100),
  (304125636, 72238, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125637, 75939, 100),
  (304125637, 75940, 100),
  (304125637, 75941, 100),
  (304125637, 75942, 100),
  (304125637, 75943, 100),
  (304125637, 75944, 100),
  (304125637, 75945, 100),
  (304125637, 75946, 100),
  (304125637, 75947, 100),
  (304125637, 75948, 100),
  (304125637, 75949, 100),
  (304125637, 75950, 100),
  (304125637, 75951, 100),
  (304125637, 75952, 100),
  (304125637, 75953, 100),
  (304125637, 75954, 100),
  (304125637, 75955, 100),
  (304125637, 75956, 100),
  (304125637, 75957, 100),
  (304125637, 75958, 100);
INSERT INTO `lootdrop_entries` (`lootdrop_id`,`item_id`,`chance`) VALUES
  (304125637, 75959, 100),
  (304125637, 75960, 100),
  (304125637, 75961, 100);

-- ---------- Xorbb partisan tasks -- imported DISABLED (upstream enables them in a normal content release) ----------
INSERT INTO `tasks` (`id`,`type`,`duration`,`duration_code`,`title`,`description`,`reward_text`,`reward_id_list`,`cash_reward`,`exp_reward`,`reward_method`,`reward_points`,`reward_point_type`,`min_level`,`max_level`,`level_spread`,`min_players`,`max_players`,`repeatable`,`faction_reward`,`completion_emote`,`replay_timer_group`,`replay_timer_seconds`,`request_timer_group`,`request_timer_seconds`,`dz_template_id`,`lock_activity_id`,`faction_amount`,`enabled`) VALUES
  (3040474, 2, 0, 0, CONVERT(0x5468652048616c666c696e6720547261696c USING utf8mb4), CONVERT(0x5265636f6e73747275637420746865207265736561726368656420586f7262622071756573742073657175656e63652e USING utf8mb4), CONVERT(0x3320414120706f696e747320616e642032323520706c6174696e756d USING utf8mb4), '', 0, 0, 3, 0, 0, 85, 0, 0, 1, 1, 1, 0, '', 0, 21600, 0, 0, 0, -1, 0, 0),
  (3040475, 2, 0, 0, CONVERT(0x5765204861766520746f20476f20446565706572 USING utf8mb4), CONVERT(0x5265636f6e73747275637420746865207265736561726368656420586f7262622071756573742073657175656e63652e USING utf8mb4), CONVERT(0x457870657269656e63652c20414120706f696e747320616e6420636f696e USING utf8mb4), '', 0, 0, 3, 0, 0, 85, 0, 0, 1, 1, 1, 0, '', 0, 21600, 0, 0, 0, -1, 0, 0),
  (3040476, 2, 0, 0, CONVERT(0x4573636170652046726f6d2074686520507269736f6e206f6620586f726262 USING utf8mb4), CONVERT(0x5265636f6e73747275637420746865207265736561726368656420586f7262622071756573742073657175656e63652e USING utf8mb4), CONVERT(0x457870657269656e63652c20414120706f696e747320616e6420636f696e USING utf8mb4), '', 0, 0, 3, 0, 0, 85, 0, 0, 1, 1, 1, 0, '', 0, 21600, 0, 0, 0, -1, 0, 0);
INSERT INTO `task_activities` (`taskid`,`activityid`,`req_activity_id`,`step`,`activitytype`,`target_name`,`goalmethod`,`goalcount`,`description_override`,`npc_match_list`,`item_id_list`,`item_list`,`dz_switch_id`,`min_x`,`min_y`,`min_z`,`max_x`,`max_y`,`max_z`,`skill_list`,`spell_list`,`zones`,`zone_version`,`optional`,`list_group`) VALUES
  (3040474, 0, -1, 0, 4, '', 0, 1, CONVERT(0x726579616c6965 USING utf8mb4), CONVERT(0x373533303537 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 1, -1, 1, 5, '', 2, 1, CONVERT(0x63726174657220726f636b USING utf8mb4), '', '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 2, -1, 2, 2, '', 0, 1, CONVERT(0x7363686f6c61726c79206d696e6f74617572 USING utf8mb4), CONVERT(0x373533313632 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 3, -1, 3, 3, '', 0, 1, CONVERT(0x637261746572206e6f7465 USING utf8mb4), '', CONVERT(0x3636353034 USING utf8mb4), '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 4, -1, 4, 5, '', 0, 1, CONVERT(0x666f726573742074726565 USING utf8mb4), '', '', '', 0, -1200, 680, 140, -1160, 720, 170, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 5, -1, 5, 2, '', 0, 3, CONVERT(0x617263686974656374 USING utf8mb4), CONVERT(0x373533323733 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 6, -1, 6, 5, '', 2, 1, CONVERT(0x6c6164646572207069636b7570 USING utf8mb4), '', '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 7, -1, 7, 3, '', 0, 1, CONVERT(0x6c61646465722074726565206e6f7465 USING utf8mb4), '', CONVERT(0x3636353035 USING utf8mb4), '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 8, -1, 8, 2, '', 0, 3, CONVERT(0x6469737475726265642062617473 USING utf8mb4), CONVERT(0x373533393030 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 9, -1, 9, 3, '', 0, 1, CONVERT(0x776174657266616c6c206e6f7465 USING utf8mb4), '', CONVERT(0x3636353036 USING utf8mb4), '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 10, -1, 10, 3, '', 0, 1, CONVERT(0x66696c7468792068616d USING utf8mb4), '', CONVERT(0x3636353039 USING utf8mb4), '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 11, -1, 11, 3, '', 0, 1, CONVERT(0x64697274792068616d USING utf8mb4), '', CONVERT(0x3636353130 USING utf8mb4), '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 12, -1, 12, 3, '', 0, 1, CONVERT(0x64757374792068616d USING utf8mb4), '', CONVERT(0x3636353131 USING utf8mb4), '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 13, -1, 13, 3, '', 0, 1, CONVERT(0x66726573682068616d USING utf8mb4), '', CONVERT(0x3636353132 USING utf8mb4), '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 14, -1, 14, 4, '', 0, 1, CONVERT(0x6765726272696c USING utf8mb4), CONVERT(0x373533313437 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 15, -1, 15, 2, '', 0, 1, CONVERT(0x6765726272696c USING utf8mb4), CONVERT(0x373533313437 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 16, -1, 16, 5, '', 2, 1, CONVERT(0x6b69746368656e2073746577 USING utf8mb4), '', '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040474, 17, -1, 17, 4, '', 0, 1, CONVERT(0x66656c7477696e65 USING utf8mb4), CONVERT(0x373533313032 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 0, -1, 0, 2, '', 0, 7, CONVERT(0x6d696e6f74617572207368656c746572 USING utf8mb4), CONVERT(0x373533303836 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 1, -1, 1, 4, '', 0, 1, CONVERT(0x74686973746c656272757368 USING utf8mb4), CONVERT(0x373533303336 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0);
INSERT INTO `task_activities` (`taskid`,`activityid`,`req_activity_id`,`step`,`activitytype`,`target_name`,`goalmethod`,`goalcount`,`description_override`,`npc_match_list`,`item_id_list`,`item_list`,`dz_switch_id`,`min_x`,`min_y`,`min_z`,`max_x`,`max_y`,`max_z`,`skill_list`,`spell_list`,`zones`,`zone_version`,`optional`,`list_group`) VALUES
  (3040475, 2, -1, 2, 2, '', 0, 1, CONVERT(0x6d696e6f7461757220636f6f6b USING utf8mb4), CONVERT(0x373533313234 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 3, -1, 3, 5, '', 2, 1, CONVERT(0x737069742068616d USING utf8mb4), '', '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 4, -1, 4, 4, '', 0, 1, CONVERT(0x6272616e74756e USING utf8mb4), CONVERT(0x373533303935 USING utf8mb4), '', '', 0, 823.5, -898.125, -433.25, 987.5, -732.0, -313.25, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 5, -1, 5, 1, '', 0, 1, CONVERT(0x6261726c6579627572722068616d USING utf8mb4), CONVERT(0x373533303931 USING utf8mb4), CONVERT(0x3636353134 USING utf8mb4), '', 0, 823.5, -898.125, -433.25, 987.5, -732.0, -313.25, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 6, -1, 6, 1, '', 0, 1, CONVERT(0x6272616e74756e20706f756c74696365 USING utf8mb4), CONVERT(0x373533303935 USING utf8mb4), CONVERT(0x3636353135 USING utf8mb4), '', 0, 823.5, -898.125, -433.25, 987.5, -732.0, -313.25, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 7, -1, 7, 4, '', 0, 1, CONVERT(0x6272616e74756e USING utf8mb4), CONVERT(0x373533303935 USING utf8mb4), '', '', 0, 823.5, -898.125, -433.25, 987.5, -732.0, -313.25, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 8, -1, 8, 4, '', 0, 1, CONVERT(0x74686973746c656272757368 USING utf8mb4), CONVERT(0x373533303336 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 9, -1, 9, 3, '', 0, 4, CONVERT(0x6d756c746970686173696320666163657473 USING utf8mb4), '', CONVERT(0x3636353136 USING utf8mb4), '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 10, -1, 10, 4, '', 0, 1, CONVERT(0x74686973746c656272757368 USING utf8mb4), CONVERT(0x373533303336 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 11, -1, 11, 1, '', 0, 1, CONVERT(0x6272616e74756e2072696e67 USING utf8mb4), CONVERT(0x373533303935 USING utf8mb4), CONVERT(0x3636353137 USING utf8mb4), '', 0, 823.5, -898.125, -433.25, 987.5, -732.0, -313.25, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 12, -1, 12, 1, '', 0, 1, CONVERT(0x6261726c6579627572722072696e67 USING utf8mb4), CONVERT(0x373533303931 USING utf8mb4), CONVERT(0x3636353137 USING utf8mb4), '', 0, 823.5, -898.125, -433.25, 987.5, -732.0, -313.25, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040475, 13, -1, 13, 4, '', 0, 1, CONVERT(0x6272616e74756e USING utf8mb4), CONVERT(0x373533303935 USING utf8mb4), '', '', 0, 823.5, -898.125, -433.25, 987.5, -732.0, -313.25, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 0, -1, 0, 4, '', 0, 1, CONVERT(0x74686f726962616c64 USING utf8mb4), CONVERT(0x373533323034 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
)L554_28";
  s += R"L554_29(  (3040476, 1, -1, 1, 4, '', 0, 1, CONVERT(0x74686f726e646967 USING utf8mb4), CONVERT(0x373533323033 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 2, -1, 2, 4, '', 0, 1, CONVERT(0x746872657368726f636b USING utf8mb4), CONVERT(0x373533323433 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 3, -1, 3, 4, '', 0, 1, CONVERT(0x6c6f7264207376696972 USING utf8mb4), CONVERT(0x373533323436 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 4, -1, 4, 2, '', 0, 1, CONVERT(0x6c6f7264207376696972 USING utf8mb4), CONVERT(0x373533323436 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 5, -1, 5, 5, '', 0, 1, CONVERT(0x6c7570696e6520737069726974206a61696c USING utf8mb4), '', '', '', 0, 116.125, -873.125, -573.75, 328.75, -713.125, -453.75, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 6, -1, 6, 4, '', 0, 1, CONVERT(0x6272616e74756e20707269736f6e USING utf8mb4), CONVERT(0x373533303935 USING utf8mb4), '', '', 0, 116.125, -873.125, -573.75, 328.75, -713.125, -453.75, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 7, -1, 7, 4, '', 0, 1, CONVERT(0x6261726c65796275727220707269736f6e USING utf8mb4), CONVERT(0x373533303931 USING utf8mb4), '', '', 0, 116.125, -873.125, -573.75, 328.75, -713.125, -453.75, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0);
INSERT INTO `task_activities` (`taskid`,`activityid`,`req_activity_id`,`step`,`activitytype`,`target_name`,`goalmethod`,`goalcount`,`description_override`,`npc_match_list`,`item_id_list`,`item_list`,`dz_switch_id`,`min_x`,`min_y`,`min_z`,`max_x`,`max_y`,`max_z`,`skill_list`,`spell_list`,`zones`,`zone_version`,`optional`,`list_group`) VALUES
  (3040476, 8, -1, 8, 3, '', 0, 15, CONVERT(0x76697472656f7573206c656e73 USING utf8mb4), '', CONVERT(0x3636353231 USING utf8mb4), '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 9, -1, 9, 4, '', 0, 1, CONVERT(0x6c6f7264207379726b6c USING utf8mb4), CONVERT(0x373533303531 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 10, -1, 10, 2, '', 0, 1, CONVERT(0x6c6f7264207379726b6c USING utf8mb4), CONVERT(0x373533303531 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 11, -1, 11, 5, '', 0, 1, CONVERT(0x707269736f6e2063656c6c73 USING utf8mb4), '', '', '', 0, 116.125, -873.125, -573.75, 328.75, -713.125, -453.75, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 12, -1, 12, 4, '', 0, 1, CONVERT(0x6261726c65796275727220707269736f6e USING utf8mb4), CONVERT(0x373533303931 USING utf8mb4), '', '', 0, 116.125, -873.125, -573.75, 328.75, -713.125, -453.75, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 13, -1, 13, 4, '', 0, 1, CONVERT(0x6272616e74756e20707269736f6e USING utf8mb4), CONVERT(0x373533303935 USING utf8mb4), '', '', 0, 116.125, -873.125, -573.75, 328.75, -713.125, -453.75, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0),
  (3040476, 14, -1, 14, 4, '', 0, 1, CONVERT(0x74686973746c656272757368 USING utf8mb4), CONVERT(0x373533303336 USING utf8mb4), '', '', 0, 0, 0, 0, 0, 0, 0, '-1', '0', CONVERT(0x373533 USING utf8mb4), -1, 0, 0);
INSERT INTO `reward_sets` (`reward_set_id`,`title`,`enabled`) VALUES
  (3040474, CONVERT(0x5468652048616c666c696e6720547261696c USING utf8mb4), 0),
  (3040475, CONVERT(0x5765204861766520746f20476f20446565706572 USING utf8mb4), 0),
  (3040476, CONVERT(0x4573636170652046726f6d2074686520507269736f6e206f6620586f726262 USING utf8mb4), 0);
INSERT INTO `reward_sources` (`source_type`,`source_id`,`reward_set_id`,`enabled`) VALUES
  (2, 3040474, 3040474, 0),
  (2, 3040475, 3040475, 0),
  (2, 3040476, 3040476, 0);
INSERT INTO `reward_options` (`reward_set_id`,`option_id`,`sequence`,`label`,`common_to_all`,`flags`,`enabled`,`class_mask`) VALUES
  (3040474, 1, 1, CONVERT(0x436f6d706c6574696f6e2072657761726473 USING utf8mb4), 0, 0, 0, 65535),
  (3040475, 1, 1, CONVERT(0x436f6d706c6574696f6e2072657761726473 USING utf8mb4), 0, 0, 0, 65535),
  (3040476, 1, 1, CONVERT(0x436f6d706c6574696f6e2072657761726473 USING utf8mb4), 0, 0, 0, 65535);
INSERT INTO `reward_option_entries` (`reward_set_id`,`option_id`,`sequence`,`reward_id`) VALUES
  (3040474, 1, 1, 304047401),
  (3040474, 1, 2, 304047402),
  (3040474, 1, 3, 304047403),
  (3040475, 1, 1, 304047501),
  (3040475, 1, 2, 304047502),
  (3040475, 1, 3, 304047503),
  (3040476, 1, 1, 304047601),
  (3040476, 1, 2, 304047602),
  (3040476, 1, 3, 304047603);
INSERT INTO `rewards` (`reward_id`,`reward_type`,`reward_data_id`,`amount`,`description`,`enabled`) VALUES
  (304047401, 1, 1, 1000, CONVERT(0x4e6f726d616c2058503a206c6162656c6c6564205045512d7374796c652064656661756c74 USING utf8mb4), 0),
  (304047402, 2, 0, 3, CONVERT(0x414120706f696e74733a2063757272656e742067756964652076616c7565 USING utf8mb4), 0),
  (304047403, 3, 0, 225000, CONVERT(0x436f70706572206571756976616c656e74206f662032323520706c6174696e756d3a2063757272656e742067756964652076616c7565 USING utf8mb4), 0),
  (304047501, 1, 1, 1768176, CONVERT(0x4e6f726d616c2058503a20666c6f6f72206f66203225206f662073746f636b206c6576656c20393820746f203939205850 USING utf8mb4), 0),
  (304047502, 2, 0, 3, CONVERT(0x414120706f696e74733a2063757272656e742067756964652076616c7565 USING utf8mb4), 0),
  (304047503, 3, 0, 225000, CONVERT(0x436f70706572206571756976616c656e74206f662032323520706c6174696e756d3a2063757272656e742067756964652076616c7565 USING utf8mb4), 0),
  (304047601, 1, 1, 1768176, CONVERT(0x4e6f726d616c2058503a20666c6f6f72206f66203225206f662073746f636b206c6576656c20393820746f203939205850 USING utf8mb4), 0),
  (304047602, 2, 0, 3, CONVERT(0x414120706f696e74733a2063757272656e742067756964652076616c7565 USING utf8mb4), 0),
  (304047603, 3, 0, 225000, CONVERT(0x436f70706572206571756976616c656e74206f662032323520706c6174696e756d3a2063757272656e742067756964652076616c7565 USING utf8mb4), 0);

-- ---------- mercenary 86-100 cohort (level data only; no cap/rule change; dormant while Character:MaxLevel=85) ----------
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (1, 86, 86, 12535, 0, 2967, 2408, 615, 615, 615, 615, 460, 460, 615, 206, 206, 206, 206, 206, 206, 102, 518, 4, -34, 24, '', 0, 41, 0, 1.25, 100, 100, 100),
  (1, 87, 87, 12894, 0, 3002, 2436, 629, 629, 629, 629, 468, 468, 629, 208, 208, 208, 208, 208, 208, 105, 534, 4, -34, 24, '', 0, 42, 0, 1.25, 100, 100, 100),
  (1, 88, 88, 13260, 0, 3037, 2464, 642, 642, 642, 642, 476, 476, 642, 210, 210, 210, 210, 210, 210, 108, 551, 4, -34, 24, '', 0, 42, 0, 1.25, 100, 100, 100),
  (1, 89, 89, 13633, 0, 3072, 2492, 656, 656, 656, 656, 484, 484, 656, 212, 212, 212, 212, 212, 212, 111, 567, 4, -34, 24, '', 0, 43, 0, 1.25, 100, 100, 100),
  (1, 90, 90, 14013, 0, 3107, 2520, 670, 670, 670, 670, 492, 492, 670, 214, 214, 214, 214, 214, 214, 114, 584, 4, -34, 24, '', 0, 44, 0, 1.25, 100, 100, 100),
  (1, 91, 91, 14399, 0, 3141, 2548, 683, 683, 683, 683, 500, 500, 683, 215, 215, 215, 215, 215, 215, 116, 600, 4, -34, 24, '', 0, 44, 0, 1.25, 100, 100, 100),
  (1, 92, 92, 14792, 0, 3176, 2576, 697, 697, 697, 697, 508, 508, 697, 217, 217, 217, 217, 217, 217, 119, 616, 4, -34, 24, '', 0, 45, 0, 1.25, 100, 100, 100),
  (1, 93, 93, 15193, 0, 3211, 2604, 710, 710, 710, 710, 516, 516, 710, 219, 219, 219, 219, 219, 219, 122, 633, 4, -34, 24, '', 0, 46, 0, 1.25, 100, 100, 100),
  (1, 94, 94, 15600, 0, 3246, 2632, 724, 724, 724, 724, 524, 524, 724, 221, 221, 221, 221, 221, 221, 125, 649, 4, -34, 24, '', 0, 47, 0, 1.25, 100, 100, 100),
  (1, 95, 95, 16014, 0, 3282, 2660, 738, 738, 738, 738, 532, 532, 738, 223, 223, 223, 223, 223, 223, 128, 666, 4, -34, 24, '', 0, 48, 0, 1.25, 100, 100, 100),
  (1, 96, 96, 16434, 0, 3317, 2688, 751, 751, 751, 751, 540, 540, 751, 224, 224, 224, 224, 224, 224, 130, 682, 4, -34, 24, '', 0, 48, 0, 1.25, 100, 100, 100),
  (1, 97, 97, 16862, 0, 3352, 2716, 765, 765, 765, 765, 548, 548, 765, 226, 226, 226, 226, 226, 226, 133, 698, 4, -34, 24, '', 0, 49, 0, 1.25, 100, 100, 100),
  (1, 98, 98, 17296, 0, 3387, 2744, 778, 778, 778, 778, 556, 556, 778, 227, 227, 227, 227, 227, 227, 135, 715, 4, -34, 24, '', 0, 50, 0, 1.25, 100, 100, 100),
  (1, 99, 99, 17737, 0, 3422, 2772, 792, 792, 792, 792, 564, 564, 792, 229, 229, 229, 229, 229, 229, 138, 731, 4, -34, 24, '', 0, 51, 0, 1.25, 100, 100, 100),
  (1, 100, 100, 18186, 0, 3458, 2800, 806, 806, 806, 806, 572, 572, 806, 231, 231, 231, 231, 231, 231, 141, 748, 4, -34, 24, '', 0, 53, 0, 1.25, 100, 100, 100),
  (2, 86, 86, 12965, 0, 3096, 2451, 624, 624, 624, 624, 462, 462, 624, 230, 230, 230, 230, 230, 230, 102, 521, 4, -35, 23, '', 0, 43, 0, 1.309999942779541, 100, 100, 100),
  (2, 87, 87, 13329, 0, 3132, 2480, 637, 637, 637, 637, 470, 470, 637, 232, 232, 232, 232, 232, 232, 105, 537, 4, -35, 23, '', 0, 44, 0, 1.309999942779541, 100, 100, 100),
  (2, 88, 88, 13700, 0, 3168, 2509, 651, 651, 651, 651, 478, 478, 651, 234, 234, 234, 234, 234, 234, 108, 554, 4, -35, 23, '', 0, 44, 0, 1.309999942779541, 100, 100, 100),
  (2, 89, 89, 14078, 0, 3204, 2538, 664, 664, 664, 664, 486, 486, 664, 236, 236, 236, 236, 236, 236, 111, 570, 4, -35, 23, '', 0, 45, 0, 1.309999942779541, 100, 100, 100),
  (2, 90, 90, 14463, 0, 3240, 2567, 678, 678, 678, 678, 494, 494, 678, 238, 238, 238, 238, 238, 238, 115, 587, 4, -35, 23, '', 0, 46, 0, 1.309999942779541, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (2, 91, 91, 14854, 0, 3276, 2595, 691, 691, 691, 691, 502, 502, 691, 239, 239, 239, 239, 239, 239, 118, 603, 4, -35, 23, '', 0, 46, 0, 1.309999942779541, 100, 100, 100),
  (2, 92, 92, 15252, 0, 3312, 2624, 704, 704, 704, 704, 510, 510, 704, 241, 241, 241, 241, 241, 241, 121, 619, 4, -35, 23, '', 0, 47, 0, 1.309999942779541, 100, 100, 100),
  (2, 93, 93, 15658, 0, 3348, 2653, 717, 717, 717, 717, 518, 518, 717, 243, 243, 243, 243, 243, 243, 124, 636, 4, -35, 23, '', 0, 48, 0, 1.309999942779541, 100, 100, 100),
  (2, 94, 94, 16070, 0, 3384, 2682, 730, 730, 730, 730, 526, 526, 730, 244, 244, 244, 244, 244, 244, 127, 652, 4, -35, 23, '', 0, 49, 0, 1.309999942779541, 100, 100, 100),
)L554_29";
  s += R"L554_30(  (2, 95, 95, 16489, 0, 3420, 2712, 744, 744, 744, 744, 534, 534, 744, 246, 246, 246, 246, 246, 246, 131, 669, 4, -35, 23, '', 0, 50, 0, 1.309999942779541, 100, 100, 100),
  (2, 96, 96, 16914, 0, 3456, 2741, 757, 757, 757, 757, 542, 542, 757, 247, 247, 247, 247, 247, 247, 134, 685, 4, -35, 23, '', 0, 50, 0, 1.309999942779541, 100, 100, 100),
  (2, 97, 97, 17347, 0, 3492, 2770, 770, 770, 770, 770, 550, 550, 770, 248, 248, 248, 248, 248, 248, 137, 701, 4, -35, 23, '', 0, 51, 0, 1.309999942779541, 100, 100, 100),
  (2, 98, 98, 17786, 0, 3528, 2799, 783, 783, 783, 783, 558, 558, 783, 249, 249, 249, 249, 249, 249, 140, 718, 4, -35, 23, '', 0, 52, 0, 1.309999942779541, 100, 100, 100),
  (2, 99, 99, 18232, 0, 3564, 2828, 796, 796, 796, 796, 566, 566, 796, 250, 250, 250, 250, 250, 250, 143, 734, 4, -35, 23, '', 0, 53, 0, 1.309999942779541, 100, 100, 100),
  (2, 100, 100, 18686, 0, 3600, 2858, 809, 809, 809, 809, 574, 574, 809, 252, 252, 252, 252, 252, 252, 147, 751, 4, -35, 23, '', 0, 55, 0, 1.309999942779541, 100, 100, 100),
  (3, 86, 86, 13395, 0, 3225, 2494, 633, 633, 633, 633, 464, 464, 633, 254, 254, 254, 254, 254, 254, 103, 524, 4, -36, 23, '', 0, 45, 0, 1.3700000047683716, 100, 100, 100),
  (3, 87, 87, 13764, 0, 3263, 2523, 646, 646, 646, 646, 472, 472, 646, 256, 256, 256, 256, 256, 256, 106, 540, 4, -36, 23, '', 0, 46, 0, 1.3700000047683716, 100, 100, 100),
  (3, 88, 88, 14140, 0, 3301, 2552, 659, 659, 659, 659, 480, 480, 659, 258, 258, 258, 258, 258, 258, 109, 557, 4, -36, 23, '', 0, 46, 0, 1.3700000047683716, 100, 100, 100),
  (3, 89, 89, 14523, 0, 3339, 2581, 672, 672, 672, 672, 488, 488, 672, 260, 260, 260, 260, 260, 260, 112, 573, 4, -36, 23, '', 0, 47, 0, 1.3700000047683716, 100, 100, 100),
  (3, 90, 90, 14913, 0, 3377, 2610, 686, 686, 686, 686, 496, 496, 686, 262, 262, 262, 262, 262, 262, 115, 590, 4, -36, 23, '', 0, 48, 0, 1.3700000047683716, 100, 100, 100),
  (3, 91, 91, 15309, 0, 3414, 2639, 698, 698, 698, 698, 504, 504, 698, 263, 263, 263, 263, 263, 263, 118, 606, 4, -36, 23, '', 0, 48, 0, 1.3700000047683716, 100, 100, 100),
  (3, 92, 92, 15712, 0, 3452, 2668, 711, 711, 711, 711, 512, 512, 711, 265, 265, 265, 265, 265, 265, 121, 622, 4, -36, 23, '', 0, 49, 0, 1.3700000047683716, 100, 100, 100),
  (3, 93, 93, 16123, 0, 3490, 2697, 724, 724, 724, 724, 520, 520, 724, 266, 266, 266, 266, 266, 266, 124, 639, 4, -36, 23, '', 0, 50, 0, 1.3700000047683716, 100, 100, 100),
  (3, 94, 94, 16540, 0, 3528, 2726, 737, 737, 737, 737, 528, 528, 737, 267, 267, 267, 267, 267, 267, 127, 655, 4, -36, 23, '', 0, 51, 0, 1.3700000047683716, 100, 100, 100),
  (3, 95, 95, 16964, 0, 3567, 2755, 750, 750, 750, 750, 536, 536, 750, 269, 269, 269, 269, 269, 269, 131, 672, 4, -36, 23, '', 0, 52, 0, 1.3700000047683716, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (3, 96, 96, 17394, 0, 3605, 2784, 762, 762, 762, 762, 544, 544, 762, 270, 270, 270, 270, 270, 270, 134, 688, 4, -36, 23, '', 0, 52, 0, 1.3700000047683716, 100, 100, 100),
  (3, 97, 97, 17832, 0, 3643, 2813, 775, 775, 775, 775, 552, 552, 775, 270, 270, 270, 270, 270, 270, 137, 704, 4, -36, 23, '', 0, 53, 0, 1.3700000047683716, 100, 100, 100),
  (3, 98, 98, 18276, 0, 3681, 2842, 787, 787, 787, 787, 560, 560, 787, 271, 271, 271, 271, 271, 271, 140, 721, 4, -36, 23, '', 0, 54, 0, 1.3700000047683716, 100, 100, 100),
  (3, 99, 99, 18727, 0, 3719, 2871, 799, 799, 799, 799, 568, 568, 799, 272, 272, 272, 272, 272, 272, 143, 737, 4, -36, 23, '', 0, 55, 0, 1.3700000047683716, 100, 100, 100),
  (3, 100, 100, 19186, 0, 3758, 2900, 812, 812, 812, 812, 576, 576, 812, 273, 273, 273, 273, 273, 273, 147, 754, 4, -36, 23, '', 0, 57, 0, 1.3700000047683716, 100, 100, 100),
  (4, 86, 86, 13825, 0, 3354, 2537, 642, 642, 642, 642, 466, 466, 642, 278, 278, 278, 278, 278, 278, 103, 527, 4, -37, 23, '', 0, 47, 0, 1.4299999475479126, 100, 100, 100),
  (4, 87, 87, 14199, 0, 3393, 2567, 655, 655, 655, 655, 474, 474, 655, 280, 280, 280, 280, 280, 280, 106, 543, 4, -37, 23, '', 0, 48, 0, 1.4299999475479126, 100, 100, 100),
  (4, 88, 88, 14580, 0, 3432, 2597, 668, 668, 668, 668, 482, 482, 668, 282, 282, 282, 282, 282, 282, 109, 560, 4, -37, 23, '', 0, 48, 0, 1.4299999475479126, 100, 100, 100),
  (4, 89, 89, 14968, 0, 3471, 2627, 681, 681, 681, 681, 490, 490, 681, 284, 284, 284, 284, 284, 284, 112, 576, 4, -37, 23, '', 0, 49, 0, 1.4299999475479126, 100, 100, 100),
  (4, 90, 90, 15363, 0, 3510, 2657, 694, 694, 694, 694, 498, 498, 694, 286, 286, 286, 286, 286, 286, 116, 593, 4, -37, 23, '', 0, 50, 0, 1.4299999475479126, 100, 100, 100),
  (4, 91, 91, 15764, 0, 3549, 2686, 706, 706, 706, 706, 506, 506, 706, 287, 287, 287, 287, 287, 287, 119, 609, 4, -37, 23, '', 0, 50, 0, 1.4299999475479126, 100, 100, 100),
  (4, 92, 92, 16172, 0, 3588, 2716, 719, 719, 719, 719, 514, 514, 719, 288, 288, 288, 288, 288, 288, 122, 625, 4, -37, 23, '', 0, 51, 0, 1.4299999475479126, 100, 100, 100),
  (4, 93, 93, 16588, 0, 3627, 2746, 731, 731, 731, 731, 522, 522, 731, 290, 290, 290, 290, 290, 290, 125, 642, 4, -37, 23, '', 0, 52, 0, 1.4299999475479126, 100, 100, 100),
  (4, 94, 94, 17010, 0, 3666, 2776, 743, 743, 743, 743, 530, 530, 743, 291, 291, 291, 291, 291, 291, 128, 658, 4, -37, 23, '', 0, 53, 0, 1.4299999475479126, 100, 100, 100),
  (4, 95, 95, 17439, 0, 3705, 2807, 756, 756, 756, 756, 538, 538, 756, 292, 292, 292, 292, 292, 292, 132, 675, 4, -37, 23, '', 0, 54, 0, 1.4299999475479126, 100, 100, 100),
  (4, 96, 96, 17874, 0, 3744, 2837, 768, 768, 768, 768, 546, 546, 768, 292, 292, 292, 292, 292, 292, 135, 691, 4, -37, 23, '', 0, 54, 0, 1.4299999475479126, 100, 100, 100),
  (4, 97, 97, 18317, 0, 3783, 2867, 779, 779, 779, 779, 554, 554, 779, 293, 293, 293, 293, 293, 293, 138, 707, 4, -37, 23, '', 0, 55, 0, 1.4299999475479126, 100, 100, 100),
  (4, 98, 98, 18766, 0, 3822, 2897, 791, 791, 791, 791, 562, 562, 791, 293, 293, 293, 293, 293, 293, 141, 724, 4, -37, 23, '', 0, 56, 0, 1.4299999475479126, 100, 100, 100),
  (4, 99, 99, 19222, 0, 3861, 2927, 803, 803, 803, 803, 570, 570, 803, 293, 293, 293, 293, 293, 293, 144, 740, 4, -37, 23, '', 0, 57, 0, 1.4299999475479126, 100, 100, 100),
  (4, 100, 100, 19686, 0, 3900, 2958, 815, 815, 815, 815, 578, 578, 815, 294, 294, 294, 294, 294, 294, 148, 757, 4, -37, 23, '', 0, 59, 0, 1.4299999475479126, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (5, 86, 86, 14255, 0, 3483, 2580, 651, 651, 651, 651, 468, 468, 651, 302, 302, 302, 302, 302, 302, 104, 529, 4, -38, 22, '', 0, 49, 0, 1.4900000095367432, 100, 100, 100),
  (5, 87, 87, 14634, 0, 3524, 2610, 664, 664, 664, 664, 476, 476, 664, 304, 304, 304, 304, 304, 304, 107, 545, 4, -38, 22, '', 0, 50, 0, 1.4900000095367432, 100, 100, 100),
  (5, 88, 88, 15020, 0, 3565, 2640, 676, 676, 676, 676, 484, 484, 676, 306, 306, 306, 306, 306, 306, 110, 562, 4, -38, 22, '', 0, 50, 0, 1.4900000095367432, 100, 100, 100),
  (5, 89, 89, 15413, 0, 3606, 2670, 689, 689, 689, 689, 492, 492, 689, 308, 308, 308, 308, 308, 308, 113, 578, 4, -38, 22, '', 0, 51, 0, 1.4900000095367432, 100, 100, 100),
  (5, 90, 90, 15813, 0, 3647, 2700, 702, 702, 702, 702, 500, 500, 702, 310, 310, 310, 310, 310, 310, 116, 595, 4, -38, 22, '', 0, 52, 0, 1.4900000095367432, 100, 100, 100),
  (5, 91, 91, 16219, 0, 3687, 2730, 714, 714, 714, 714, 508, 508, 714, 311, 311, 311, 311, 311, 311, 119, 611, 4, -38, 22, '', 0, 52, 0, 1.4900000095367432, 100, 100, 100),
  (5, 92, 92, 16632, 0, 3728, 2760, 726, 726, 726, 726, 516, 516, 726, 312, 312, 312, 312, 312, 312, 122, 627, 4, -38, 22, '', 0, 53, 0, 1.4900000095367432, 100, 100, 100),
  (5, 93, 93, 17053, 0, 3769, 2790, 738, 738, 738, 738, 524, 524, 738, 313, 313, 313, 313, 313, 313, 125, 644, 4, -38, 22, '', 0, 54, 0, 1.4900000095367432, 100, 100, 100),
  (5, 94, 94, 17480, 0, 3810, 2820, 750, 750, 750, 750, 532, 532, 750, 314, 314, 314, 314, 314, 314, 128, 660, 4, -38, 22, '', 0, 55, 0, 1.4900000095367432, 100, 100, 100),
  (5, 95, 95, 17914, 0, 3852, 2850, 762, 762, 762, 762, 540, 540, 762, 315, 315, 315, 315, 315, 315, 132, 677, 4, -38, 22, '', 0, 56, 0, 1.4900000095367432, 100, 100, 100),
  (5, 96, 96, 18354, 0, 3893, 2880, 773, 773, 773, 773, 548, 548, 773, 315, 315, 315, 315, 315, 315, 135, 693, 4, -38, 22, '', 0, 56, 0, 1.4900000095367432, 100, 100, 100),
  (5, 97, 97, 18802, 0, 3934, 2910, 784, 784, 784, 784, 556, 556, 784, 315, 315, 315, 315, 315, 315, 138, 709, 4, -38, 22, '', 0, 57, 0, 1.4900000095367432, 100, 100, 100),
  (5, 98, 98, 19256, 0, 3975, 2940, 796, 796, 796, 796, 564, 564, 796, 315, 315, 315, 315, 315, 315, 141, 726, 4, -38, 22, '', 0, 58, 0, 1.4900000095367432, 100, 100, 100),
  (5, 99, 99, 19717, 0, 4016, 2970, 807, 807, 807, 807, 572, 572, 807, 315, 315, 315, 315, 315, 315, 144, 742, 4, -38, 22, '', 0, 59, 0, 1.4900000095367432, 100, 100, 100),
  (5, 100, 100, 20186, 0, 4058, 3000, 818, 818, 818, 818, 580, 580, 818, 315, 315, 315, 315, 315, 315, 148, 759, 4, -38, 22, '', 0, 61, 0, 1.4900000095367432, 100, 100, 100),
  (6, 86, 86, 15545, 0, 3655, 2622, 662, 662, 662, 662, 480, 480, 662, 278, 278, 278, 278, 278, 278, 103, 525, 4, -39, 22, '', 0, 51, 0, 1.5499999523162842, 100, 100, 100),
  (6, 87, 87, 15939, 0, 3698, 2652, 676, 676, 676, 676, 488, 488, 676, 280, 280, 280, 280, 280, 280, 106, 541, 4, -39, 22, '', 0, 52, 0, 1.5499999523162842, 100, 100, 100),
  (6, 88, 88, 16340, 0, 3741, 2682, 690, 690, 690, 690, 496, 496, 690, 282, 282, 282, 282, 282, 282, 109, 558, 4, -39, 22, '', 0, 52, 0, 1.5499999523162842, 100, 100, 100),
  (6, 89, 89, 16748, 0, 3784, 2712, 704, 704, 704, 704, 504, 504, 704, 284, 284, 284, 284, 284, 284, 112, 574, 4, -39, 22, '', 0, 53, 0, 1.5499999523162842, 100, 100, 100),
  (6, 90, 90, 17163, 0, 3827, 2743, 718, 718, 718, 718, 512, 512, 718, 286, 286, 286, 286, 286, 286, 116, 591, 4, -39, 22, '', 0, 54, 0, 1.5499999523162842, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (6, 91, 91, 17584, 0, 3869, 2773, 731, 731, 731, 731, 520, 520, 731, 287, 287, 287, 287, 287, 287, 119, 607, 4, -39, 22, '', 0, 54, 0, 1.5499999523162842, 100, 100, 100),
)L554_30";
  s += R"L554_31(  (6, 92, 92, 18012, 0, 3912, 2803, 745, 745, 745, 745, 528, 528, 745, 289, 289, 289, 289, 289, 289, 122, 623, 4, -39, 22, '', 0, 55, 0, 1.5499999523162842, 100, 100, 100),
  (6, 93, 93, 18448, 0, 3955, 2833, 758, 758, 758, 758, 536, 536, 758, 290, 290, 290, 290, 290, 290, 125, 640, 4, -39, 22, '', 0, 56, 0, 1.5499999523162842, 100, 100, 100),
  (6, 94, 94, 18890, 0, 3998, 2863, 772, 772, 772, 772, 544, 544, 772, 291, 291, 291, 291, 291, 291, 128, 656, 4, -39, 22, '', 0, 57, 0, 1.5499999523162842, 100, 100, 100),
  (6, 95, 95, 19339, 0, 4042, 2893, 786, 786, 786, 786, 552, 552, 786, 293, 293, 293, 293, 293, 293, 132, 673, 4, -39, 22, '', 0, 58, 0, 1.5499999523162842, 100, 100, 100),
  (6, 96, 96, 19794, 0, 4085, 2922, 799, 799, 799, 799, 560, 560, 799, 294, 294, 294, 294, 294, 294, 135, 689, 4, -39, 22, '', 0, 58, 0, 1.5499999523162842, 100, 100, 100),
  (6, 97, 97, 20257, 0, 4128, 2952, 812, 812, 812, 812, 568, 568, 812, 294, 294, 294, 294, 294, 294, 138, 705, 4, -39, 22, '', 0, 59, 0, 1.5499999523162842, 100, 100, 100),
  (6, 98, 98, 20726, 0, 4171, 2982, 826, 826, 826, 826, 576, 576, 826, 295, 295, 295, 295, 295, 295, 141, 722, 4, -39, 22, '', 0, 60, 0, 1.5499999523162842, 100, 100, 100),
  (6, 99, 99, 21202, 0, 4214, 3012, 839, 839, 839, 839, 584, 584, 839, 296, 296, 296, 296, 296, 296, 144, 738, 4, -39, 22, '', 0, 61, 0, 1.5499999523162842, 100, 100, 100),
  (6, 100, 100, 21686, 0, 4258, 3042, 853, 853, 853, 853, 592, 592, 853, 297, 297, 297, 297, 297, 297, 148, 755, 4, -39, 22, '', 0, 63, 0, 1.5499999523162842, 100, 100, 100),
  (7, 86, 86, 15975, 0, 3784, 2666, 671, 671, 671, 671, 482, 482, 671, 302, 302, 302, 302, 302, 302, 104, 528, 4, -40, 22, '', 0, 53, 0, 1.6100000143051147, 100, 100, 100),
  (7, 87, 87, 16374, 0, 3828, 2697, 685, 685, 685, 685, 490, 490, 685, 304, 304, 304, 304, 304, 304, 108, 544, 4, -40, 22, '', 0, 54, 0, 1.6100000143051147, 100, 100, 100),
  (7, 88, 88, 16780, 0, 3872, 2728, 699, 699, 699, 699, 498, 498, 699, 306, 306, 306, 306, 306, 306, 111, 561, 4, -40, 22, '', 0, 54, 0, 1.6100000143051147, 100, 100, 100),
  (7, 89, 89, 17193, 0, 3916, 2759, 712, 712, 712, 712, 506, 506, 712, 308, 308, 308, 308, 308, 308, 115, 577, 4, -40, 22, '', 0, 55, 0, 1.6100000143051147, 100, 100, 100),
  (7, 90, 90, 17613, 0, 3960, 2790, 726, 726, 726, 726, 514, 514, 726, 310, 310, 310, 310, 310, 310, 119, 594, 4, -40, 22, '', 0, 56, 0, 1.6100000143051147, 100, 100, 100),
  (7, 91, 91, 18039, 0, 4004, 2821, 739, 739, 739, 739, 522, 522, 739, 311, 311, 311, 311, 311, 311, 122, 610, 4, -40, 22, '', 0, 56, 0, 1.6100000143051147, 100, 100, 100),
  (7, 92, 92, 18472, 0, 4048, 2852, 752, 752, 752, 752, 530, 530, 752, 312, 312, 312, 312, 312, 312, 126, 626, 4, -40, 22, '', 0, 57, 0, 1.6100000143051147, 100, 100, 100),
  (7, 93, 93, 18913, 0, 4092, 2883, 765, 765, 765, 765, 538, 538, 765, 314, 314, 314, 314, 314, 314, 130, 643, 4, -40, 22, '', 0, 58, 0, 1.6100000143051147, 100, 100, 100),
  (7, 94, 94, 19360, 0, 4136, 2914, 778, 778, 778, 778, 546, 546, 778, 315, 315, 315, 315, 315, 315, 134, 659, 4, -40, 22, '', 0, 59, 0, 1.6100000143051147, 100, 100, 100),
  (7, 95, 95, 19814, 0, 4180, 2945, 792, 792, 792, 792, 554, 554, 792, 316, 316, 316, 316, 316, 316, 138, 676, 4, -40, 22, '', 0, 60, 0, 1.6100000143051147, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (7, 96, 96, 20274, 0, 4224, 2976, 804, 804, 804, 804, 562, 562, 804, 316, 316, 316, 316, 316, 316, 141, 692, 4, -40, 22, '', 0, 60, 0, 1.6100000143051147, 100, 100, 100),
  (7, 97, 97, 20742, 0, 4268, 3007, 817, 817, 817, 817, 570, 570, 817, 317, 317, 317, 317, 317, 317, 145, 708, 4, -40, 22, '', 0, 61, 0, 1.6100000143051147, 100, 100, 100),
  (7, 98, 98, 21216, 0, 4312, 3038, 830, 830, 830, 830, 578, 578, 830, 317, 317, 317, 317, 317, 317, 149, 725, 4, -40, 22, '', 0, 62, 0, 1.6100000143051147, 100, 100, 100),
  (7, 99, 99, 21697, 0, 4356, 3069, 843, 843, 843, 843, 586, 586, 843, 317, 317, 317, 317, 317, 317, 153, 741, 4, -40, 22, '', 0, 63, 0, 1.6100000143051147, 100, 100, 100),
  (7, 100, 100, 22186, 0, 4400, 3100, 856, 856, 856, 856, 594, 594, 856, 318, 318, 318, 318, 318, 318, 158, 758, 4, -40, 22, '', 0, 65, 0, 1.6100000143051147, 100, 100, 100),
  (8, 86, 86, 17572, 0, 4162, 2932, 738, 738, 738, 738, 530, 530, 738, 332, 332, 332, 332, 332, 332, 114, 580, 4, -40, 22, '', 0, 58, 0, 1.6100000143051147, 100, 110, 110),
  (8, 87, 87, 18011, 0, 4210, 2966, 753, 753, 753, 753, 539, 539, 753, 334, 334, 334, 334, 334, 334, 118, 598, 4, -40, 22, '', 0, 59, 0, 1.6100000143051147, 100, 110, 110),
  (8, 88, 88, 18458, 0, 4259, 3000, 768, 768, 768, 768, 547, 547, 768, 336, 336, 336, 336, 336, 336, 122, 617, 4, -40, 22, '', 0, 59, 0, 1.6100000143051147, 100, 110, 110),
  (8, 89, 89, 18912, 0, 4307, 3034, 783, 783, 783, 783, 556, 556, 783, 338, 338, 338, 338, 338, 338, 126, 634, 4, -40, 22, '', 0, 60, 0, 1.6100000143051147, 100, 110, 110),
  (8, 90, 90, 19374, 0, 4356, 3069, 798, 798, 798, 798, 565, 565, 798, 341, 341, 341, 341, 341, 341, 130, 653, 4, -40, 22, '', 0, 61, 0, 1.6100000143051147, 100, 110, 110),
  (8, 91, 91, 19842, 0, 4404, 3103, 812, 812, 812, 812, 574, 574, 812, 342, 342, 342, 342, 342, 342, 134, 671, 4, -40, 22, '', 0, 61, 0, 1.6100000143051147, 100, 110, 110),
  (8, 92, 92, 20319, 0, 4452, 3137, 827, 827, 827, 827, 583, 583, 827, 343, 343, 343, 343, 343, 343, 138, 688, 4, -40, 22, '', 0, 62, 0, 1.6100000143051147, 100, 110, 110),
  (8, 93, 93, 20804, 0, 4501, 3171, 841, 841, 841, 841, 591, 591, 841, 345, 345, 345, 345, 345, 345, 143, 707, 4, -40, 22, '', 0, 63, 0, 1.6100000143051147, 100, 110, 110),
  (8, 94, 94, 21296, 0, 4549, 3205, 855, 855, 855, 855, 600, 600, 855, 346, 346, 346, 346, 346, 346, 147, 724, 4, -40, 22, '', 0, 64, 0, 1.6100000143051147, 100, 110, 110),
  (8, 95, 95, 21795, 0, 4598, 3239, 871, 871, 871, 871, 609, 609, 871, 347, 347, 347, 347, 347, 347, 151, 743, 4, -40, 22, '', 0, 66, 0, 1.6100000143051147, 100, 110, 110),
  (8, 96, 96, 22301, 0, 4646, 3273, 884, 884, 884, 884, 618, 618, 884, 347, 347, 347, 347, 347, 347, 155, 761, 4, -40, 22, '', 0, 66, 0, 1.6100000143051147, 100, 110, 110),
  (8, 97, 97, 22816, 0, 4694, 3307, 898, 898, 898, 898, 627, 627, 898, 348, 348, 348, 348, 348, 348, 159, 778, 4, -40, 22, '', 0, 67, 0, 1.6100000143051147, 100, 110, 110),
  (8, 98, 98, 23337, 0, 4743, 3341, 913, 913, 913, 913, 635, 635, 913, 348, 348, 348, 348, 348, 348, 163, 797, 4, -40, 22, '', 0, 68, 0, 1.6100000143051147, 100, 110, 110),
  (8, 99, 99, 23866, 0, 4791, 3375, 927, 927, 927, 927, 644, 644, 927, 348, 348, 348, 348, 348, 348, 168, 815, 4, -40, 22, '', 0, 69, 0, 1.6100000143051147, 100, 110, 110),
  (8, 100, 100, 24404, 0, 4840, 3410, 941, 941, 941, 941, 653, 653, 941, 349, 349, 349, 349, 349, 349, 173, 833, 4, -40, 22, '', 0, 71, 0, 1.6100000143051147, 100, 110, 110);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (9, 86, 86, 19170, 0, 4540, 3199, 805, 805, 805, 805, 578, 578, 805, 362, 362, 362, 362, 362, 362, 124, 633, 4, -40, 22, '', 0, 63, 0, 1.6100000143051147, 100, 120, 120),
  (9, 87, 87, 19648, 0, 4593, 3236, 822, 822, 822, 822, 588, 588, 822, 364, 364, 364, 364, 364, 364, 129, 652, 4, -40, 22, '', 0, 64, 0, 1.6100000143051147, 100, 120, 120),
  (9, 88, 88, 20136, 0, 4646, 3273, 838, 838, 838, 838, 597, 597, 838, 367, 367, 367, 367, 367, 367, 133, 673, 4, -40, 22, '', 0, 64, 0, 1.6100000143051147, 100, 120, 120),
  (9, 89, 89, 20631, 0, 4699, 3310, 854, 854, 854, 854, 607, 607, 854, 369, 369, 369, 369, 369, 369, 138, 692, 4, -40, 22, '', 0, 66, 0, 1.6100000143051147, 100, 120, 120),
  (9, 90, 90, 21135, 0, 4752, 3348, 871, 871, 871, 871, 616, 616, 871, 372, 372, 372, 372, 372, 372, 142, 712, 4, -40, 22, '', 0, 67, 0, 1.6100000143051147, 100, 120, 120),
  (9, 91, 91, 21646, 0, 4804, 3385, 886, 886, 886, 886, 626, 626, 886, 373, 373, 373, 373, 373, 373, 146, 732, 4, -40, 22, '', 0, 67, 0, 1.6100000143051147, 100, 120, 120),
  (9, 92, 92, 22166, 0, 4857, 3422, 902, 902, 902, 902, 636, 636, 902, 374, 374, 374, 374, 374, 374, 151, 751, 4, -40, 22, '', 0, 68, 0, 1.6100000143051147, 100, 120, 120),
  (9, 93, 93, 22695, 0, 4910, 3459, 918, 918, 918, 918, 645, 645, 918, 376, 376, 376, 376, 376, 376, 156, 771, 4, -40, 22, '', 0, 69, 0, 1.6100000143051147, 100, 120, 120),
  (9, 94, 94, 23232, 0, 4963, 3496, 933, 933, 933, 933, 655, 655, 933, 378, 378, 378, 378, 378, 378, 160, 790, 4, -40, 22, '', 0, 70, 0, 1.6100000143051147, 100, 120, 120),
  (9, 95, 95, 23776, 0, 5016, 3534, 950, 950, 950, 950, 664, 664, 950, 379, 379, 379, 379, 379, 379, 165, 811, 4, -40, 22, '', 0, 72, 0, 1.6100000143051147, 100, 120, 120),
  (9, 96, 96, 24328, 0, 5068, 3571, 964, 964, 964, 964, 674, 674, 964, 379, 379, 379, 379, 379, 379, 169, 830, 4, -40, 22, '', 0, 72, 0, 1.6100000143051147, 100, 120, 120),
  (9, 97, 97, 24890, 0, 5121, 3608, 980, 980, 980, 980, 684, 684, 980, 380, 380, 380, 380, 380, 380, 174, 849, 4, -40, 22, '', 0, 73, 0, 1.6100000143051147, 100, 120, 120),
  (9, 98, 98, 25459, 0, 5174, 3645, 996, 996, 996, 996, 693, 693, 996, 380, 380, 380, 380, 380, 380, 178, 870, 4, -40, 22, '', 0, 74, 0, 1.6100000143051147, 100, 120, 120),
  (9, 99, 99, 26036, 0, 5227, 3682, 1011, 1011, 1011, 1011, 703, 703, 1011, 380, 380, 380, 380, 380, 380, 183, 889, 4, -40, 22, '', 0, 75, 0, 1.6100000143051147, 100, 120, 120),
  (9, 100, 100, 26623, 0, 5280, 3720, 1027, 1027, 1027, 1027, 712, 712, 1027, 381, 381, 381, 381, 381, 381, 189, 909, 4, -40, 22, '', 0, 78, 0, 1.6100000143051147, 100, 120, 120),
  (10, 86, 86, 20767, 0, 4919, 3465, 872, 872, 872, 872, 626, 626, 872, 392, 392, 392, 392, 392, 392, 135, 686, 4, -40, 22, '', 0, 68, 0, 1.6100000143051147, 100, 130, 130),
  (10, 87, 87, 21286, 0, 4976, 3506, 890, 890, 890, 890, 637, 637, 890, 395, 395, 395, 395, 395, 395, 140, 707, 4, -40, 22, '', 0, 70, 0, 1.6100000143051147, 100, 130, 130),
  (10, 88, 88, 21814, 0, 5033, 3546, 908, 908, 908, 908, 647, 647, 908, 397, 397, 397, 397, 397, 397, 144, 729, 4, -40, 22, '', 0, 70, 0, 1.6100000143051147, 100, 130, 130),
  (10, 89, 89, 22350, 0, 5090, 3586, 925, 925, 925, 925, 657, 657, 925, 400, 400, 400, 400, 400, 400, 149, 750, 4, -40, 22, '', 0, 71, 0, 1.6100000143051147, 100, 130, 130),
  (10, 90, 90, 22896, 0, 5148, 3627, 943, 943, 943, 943, 668, 668, 943, 403, 403, 403, 403, 403, 403, 154, 772, 4, -40, 22, '', 0, 72, 0, 1.6100000143051147, 100, 130, 130);
)L554_31";
  s += R"L554_32(INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (10, 91, 91, 23450, 0, 5205, 3667, 960, 960, 960, 960, 678, 678, 960, 404, 404, 404, 404, 404, 404, 158, 793, 4, -40, 22, '', 0, 72, 0, 1.6100000143051147, 100, 130, 130),
  (10, 92, 92, 24013, 0, 5262, 3707, 977, 977, 977, 977, 689, 689, 977, 405, 405, 405, 405, 405, 405, 163, 813, 4, -40, 22, '', 0, 74, 0, 1.6100000143051147, 100, 130, 130),
  (10, 93, 93, 24586, 0, 5319, 3747, 994, 994, 994, 994, 699, 699, 994, 408, 408, 408, 408, 408, 408, 169, 835, 4, -40, 22, '', 0, 75, 0, 1.6100000143051147, 100, 130, 130),
  (10, 94, 94, 25168, 0, 5376, 3788, 1011, 1011, 1011, 1011, 709, 709, 1011, 409, 409, 409, 409, 409, 409, 174, 856, 4, -40, 22, '', 0, 76, 0, 1.6100000143051147, 100, 130, 130),
  (10, 95, 95, 25758, 0, 5434, 3828, 1029, 1029, 1029, 1029, 720, 720, 1029, 410, 410, 410, 410, 410, 410, 179, 878, 4, -40, 22, '', 0, 78, 0, 1.6100000143051147, 100, 130, 130),
  (10, 96, 96, 26356, 0, 5491, 3868, 1045, 1045, 1045, 1045, 730, 730, 1045, 410, 410, 410, 410, 410, 410, 183, 899, 4, -40, 22, '', 0, 78, 0, 1.6100000143051147, 100, 130, 130),
  (10, 97, 97, 26964, 0, 5548, 3909, 1062, 1062, 1062, 1062, 741, 741, 1062, 412, 412, 412, 412, 412, 412, 188, 920, 4, -40, 22, '', 0, 79, 0, 1.6100000143051147, 100, 130, 130),
  (10, 98, 98, 27580, 0, 5605, 3949, 1079, 1079, 1079, 1079, 751, 751, 1079, 412, 412, 412, 412, 412, 412, 193, 942, 4, -40, 22, '', 0, 80, 0, 1.6100000143051147, 100, 130, 130),
  (10, 99, 99, 28206, 0, 5662, 3989, 1095, 1095, 1095, 1095, 761, 761, 1095, 412, 412, 412, 412, 412, 412, 198, 963, 4, -40, 22, '', 0, 81, 0, 1.6100000143051147, 100, 130, 130),
  (10, 100, 100, 28841, 0, 5720, 4030, 1112, 1112, 1112, 1112, 772, 772, 1112, 413, 413, 413, 413, 413, 413, 205, 985, 4, -40, 22, '', 0, 84, 0, 1.6100000143051147, 100, 130, 130),
  (11, 86, 86, 10330, 8324, 2322, 1448, 572, 572, 572, 572, 533, 533, 572, 206, 206, 206, 206, 206, 206, 22, 127, 1, -18, 30, '', 0, 29, 22, 1.25, 100, 100, 100),
  (11, 87, 87, 10626, 8491, 2349, 1465, 585, 585, 585, 585, 541, 541, 585, 208, 208, 208, 208, 208, 208, 22, 128, 1, -18, 30, '', 0, 29, 22, 1.25, 100, 100, 100),
  (11, 88, 88, 10928, 8659, 2376, 1482, 598, 598, 598, 598, 549, 549, 598, 210, 210, 210, 210, 210, 210, 22, 130, 1, -18, 30, '', 0, 29, 22, 1.25, 100, 100, 100),
  (11, 89, 89, 11235, 8828, 2403, 1500, 611, 611, 611, 611, 557, 557, 611, 212, 212, 212, 212, 212, 212, 22, 131, 1, -18, 30, '', 0, 29, 22, 1.25, 100, 100, 100),
  (11, 90, 90, 11549, 9000, 2430, 1518, 625, 625, 625, 625, 566, 566, 625, 214, 214, 214, 214, 214, 214, 23, 133, 1, -18, 30, '', 0, 29, 23, 1.25, 100, 100, 100),
  (11, 91, 91, 11867, 9172, 2457, 1535, 638, 638, 638, 638, 574, 574, 638, 215, 215, 215, 215, 215, 215, 23, 134, 1, -18, 30, '', 0, 29, 23, 1.25, 100, 100, 100),
  (11, 92, 92, 12192, 9347, 2484, 1553, 651, 651, 651, 651, 582, 582, 651, 217, 217, 217, 217, 217, 217, 23, 135, 1, -18, 30, '', 0, 29, 23, 1.25, 100, 100, 100),
  (11, 93, 93, 12522, 9523, 2511, 1571, 665, 665, 665, 665, 590, 590, 665, 219, 219, 219, 219, 219, 219, 23, 137, 1, -18, 30, '', 0, 29, 23, 1.25, 100, 100, 100),
  (11, 94, 94, 12858, 9700, 2538, 1589, 678, 678, 678, 678, 598, 598, 678, 221, 221, 221, 221, 221, 221, 23, 138, 1, -18, 30, '', 0, 29, 23, 1.25, 100, 100, 100),
  (11, 95, 95, 13200, 9880, 2565, 1607, 692, 692, 692, 692, 606, 606, 692, 223, 223, 223, 223, 223, 223, 24, 140, 1, -18, 30, '', 0, 29, 24, 1.25, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (11, 96, 96, 13547, 10060, 2592, 1625, 705, 705, 705, 705, 613, 613, 705, 224, 224, 224, 224, 224, 224, 24, 141, 1, -18, 30, '', 0, 29, 24, 1.25, 100, 100, 100),
  (11, 97, 97, 13900, 10243, 2619, 1643, 719, 719, 719, 719, 621, 621, 719, 226, 226, 226, 226, 226, 226, 24, 142, 1, -18, 30, '', 0, 29, 24, 1.25, 100, 100, 100),
  (11, 98, 98, 14258, 10427, 2646, 1661, 732, 732, 732, 732, 629, 629, 732, 227, 227, 227, 227, 227, 227, 24, 144, 1, -18, 30, '', 0, 29, 24, 1.25, 100, 100, 100),
  (11, 99, 99, 14623, 10612, 2673, 1679, 746, 746, 746, 746, 637, 637, 746, 229, 229, 229, 229, 229, 229, 24, 145, 1, -18, 30, '', 0, 29, 24, 1.25, 100, 100, 100),
  (11, 100, 100, 14993, 10800, 2700, 1698, 760, 760, 760, 760, 645, 645, 760, 231, 231, 231, 231, 231, 231, 25, 147, 1, -18, 30, '', 0, 29, 25, 1.25, 100, 100, 100),
  (12, 86, 86, 10588, 8582, 2408, 1476, 581, 581, 581, 581, 536, 536, 581, 230, 230, 230, 230, 230, 230, 22, 128, 1, -18, 30, '', 0, 30, 23, 1.309999942779541, 100, 100, 100),
  (12, 87, 87, 10887, 8752, 2436, 1493, 594, 594, 594, 594, 544, 544, 594, 232, 232, 232, 232, 232, 232, 22, 129, 1, -18, 30, '', 0, 30, 23, 1.309999942779541, 100, 100, 100),
  (12, 88, 88, 11192, 8923, 2464, 1511, 607, 607, 607, 607, 552, 552, 607, 234, 234, 234, 234, 234, 234, 22, 131, 1, -18, 30, '', 0, 30, 23, 1.309999942779541, 100, 100, 100),
  (12, 89, 89, 11502, 9095, 2492, 1528, 620, 620, 620, 620, 560, 560, 620, 236, 236, 236, 236, 236, 236, 22, 132, 1, -18, 30, '', 0, 30, 23, 1.309999942779541, 100, 100, 100),
  (12, 90, 90, 11819, 9270, 2520, 1546, 633, 633, 633, 633, 569, 569, 633, 238, 238, 238, 238, 238, 238, 23, 134, 1, -18, 30, '', 0, 30, 24, 1.309999942779541, 100, 100, 100),
  (12, 91, 91, 12140, 9445, 2548, 1563, 646, 646, 646, 646, 577, 577, 646, 239, 239, 239, 239, 239, 239, 23, 135, 1, -18, 30, '', 0, 30, 24, 1.309999942779541, 100, 100, 100),
  (12, 92, 92, 12468, 9623, 2576, 1581, 659, 659, 659, 659, 585, 585, 659, 241, 241, 241, 241, 241, 241, 23, 136, 1, -18, 30, '', 0, 30, 24, 1.309999942779541, 100, 100, 100),
  (12, 93, 93, 12801, 9802, 2604, 1598, 672, 672, 672, 672, 593, 593, 672, 243, 243, 243, 243, 243, 243, 23, 138, 1, -18, 30, '', 0, 30, 24, 1.309999942779541, 100, 100, 100),
  (12, 94, 94, 13140, 9982, 2632, 1616, 685, 685, 685, 685, 601, 601, 685, 244, 244, 244, 244, 244, 244, 23, 139, 1, -18, 30, '', 0, 30, 24, 1.309999942779541, 100, 100, 100),
  (12, 95, 95, 13485, 10165, 2660, 1634, 698, 698, 698, 698, 609, 609, 698, 246, 246, 246, 246, 246, 246, 24, 141, 1, -18, 30, '', 0, 30, 25, 1.309999942779541, 100, 100, 100),
  (12, 96, 96, 13835, 10348, 2688, 1651, 711, 711, 711, 711, 616, 616, 711, 247, 247, 247, 247, 247, 247, 24, 142, 1, -18, 30, '', 0, 30, 25, 1.309999942779541, 100, 100, 100),
  (12, 97, 97, 14191, 10534, 2716, 1669, 724, 724, 724, 724, 624, 624, 724, 248, 248, 248, 248, 248, 248, 24, 143, 1, -18, 30, '', 0, 30, 25, 1.309999942779541, 100, 100, 100),
  (12, 98, 98, 14552, 10721, 2744, 1687, 737, 737, 737, 737, 632, 632, 737, 249, 249, 249, 249, 249, 249, 24, 145, 1, -18, 30, '', 0, 30, 25, 1.309999942779541, 100, 100, 100),
  (12, 99, 99, 14920, 10909, 2772, 1705, 750, 750, 750, 750, 640, 640, 750, 250, 250, 250, 250, 250, 250, 24, 146, 1, -18, 30, '', 0, 30, 25, 1.309999942779541, 100, 100, 100),
  (12, 100, 100, 15293, 11100, 2800, 1723, 763, 763, 763, 763, 648, 648, 763, 252, 252, 252, 252, 252, 252, 25, 148, 1, -18, 30, '', 0, 30, 26, 1.309999942779541, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (13, 86, 86, 10846, 8840, 2494, 1505, 589, 589, 589, 589, 539, 539, 589, 254, 254, 254, 254, 254, 254, 23, 130, 1, -18, 30, '', 0, 31, 24, 1.3700000047683716, 100, 100, 100),
  (13, 87, 87, 11148, 9013, 2523, 1523, 602, 602, 602, 602, 547, 547, 602, 256, 256, 256, 256, 256, 256, 24, 131, 1, -18, 30, '', 0, 31, 24, 1.3700000047683716, 100, 100, 100),
  (13, 88, 88, 11456, 9187, 2552, 1541, 615, 615, 615, 615, 555, 555, 615, 258, 258, 258, 258, 258, 258, 24, 133, 1, -18, 30, '', 0, 31, 24, 1.3700000047683716, 100, 100, 100),
  (13, 89, 89, 11769, 9362, 2581, 1559, 628, 628, 628, 628, 563, 563, 628, 260, 260, 260, 260, 260, 260, 25, 134, 1, -18, 30, '', 0, 31, 24, 1.3700000047683716, 100, 100, 100),
  (13, 90, 90, 12089, 9540, 2610, 1577, 641, 641, 641, 641, 572, 572, 641, 262, 262, 262, 262, 262, 262, 26, 136, 1, -18, 30, '', 0, 31, 25, 1.3700000047683716, 100, 100, 100),
  (13, 91, 91, 12413, 9718, 2639, 1594, 653, 653, 653, 653, 580, 580, 653, 263, 263, 263, 263, 263, 263, 26, 137, 1, -18, 30, '', 0, 31, 25, 1.3700000047683716, 100, 100, 100),
  (13, 92, 92, 12744, 9899, 2668, 1612, 666, 666, 666, 666, 588, 588, 666, 265, 265, 265, 265, 265, 265, 27, 138, 1, -18, 30, '', 0, 31, 25, 1.3700000047683716, 100, 100, 100),
  (13, 93, 93, 13080, 10081, 2697, 1630, 678, 678, 678, 678, 596, 596, 678, 266, 266, 266, 266, 266, 266, 28, 140, 1, -18, 30, '', 0, 31, 25, 1.3700000047683716, 100, 100, 100),
  (13, 94, 94, 13422, 10264, 2726, 1648, 691, 691, 691, 691, 604, 604, 691, 267, 267, 267, 267, 267, 267, 29, 141, 1, -18, 30, '', 0, 31, 25, 1.3700000047683716, 100, 100, 100),
  (13, 95, 95, 13770, 10450, 2755, 1667, 704, 704, 704, 704, 612, 612, 704, 269, 269, 269, 269, 269, 269, 30, 143, 1, -18, 30, '', 0, 31, 26, 1.3700000047683716, 100, 100, 100),
  (13, 96, 96, 14123, 10636, 2784, 1685, 716, 716, 716, 716, 619, 619, 716, 270, 270, 270, 270, 270, 270, 30, 144, 1, -18, 30, '', 0, 31, 26, 1.3700000047683716, 100, 100, 100),
  (13, 97, 97, 14482, 10825, 2813, 1703, 728, 728, 728, 728, 627, 627, 728, 270, 270, 270, 270, 270, 270, 31, 145, 1, -18, 30, '', 0, 31, 26, 1.3700000047683716, 100, 100, 100),
  (13, 98, 98, 14846, 11015, 2842, 1721, 741, 741, 741, 741, 635, 635, 741, 271, 271, 271, 271, 271, 271, 32, 147, 1, -18, 30, '', 0, 31, 26, 1.3700000047683716, 100, 100, 100),
  (13, 99, 99, 15217, 11206, 2871, 1739, 753, 753, 753, 753, 643, 643, 753, 272, 272, 272, 272, 272, 272, 33, 148, 1, -18, 30, '', 0, 31, 26, 1.3700000047683716, 100, 100, 100),
  (13, 100, 100, 15593, 11400, 2900, 1758, 766, 766, 766, 766, 651, 651, 766, 273, 273, 273, 273, 273, 273, 35, 150, 1, -18, 30, '', 0, 31, 27, 1.3700000047683716, 100, 100, 100),
  (14, 86, 86, 11104, 9098, 2580, 1534, 598, 598, 598, 598, 542, 542, 598, 278, 278, 278, 278, 278, 278, 23, 131, 1, -18, 30, '', 0, 32, 25, 1.4299999475479126, 100, 100, 100),
  (14, 87, 87, 11409, 9274, 2610, 1552, 611, 611, 611, 611, 550, 550, 611, 280, 280, 280, 280, 280, 280, 24, 132, 1, -18, 30, '', 0, 32, 25, 1.4299999475479126, 100, 100, 100),
)L554_32";
  s += R"L554_33(  (14, 88, 88, 11720, 9451, 2640, 1570, 624, 624, 624, 624, 558, 558, 624, 282, 282, 282, 282, 282, 282, 24, 134, 1, -18, 30, '', 0, 32, 25, 1.4299999475479126, 100, 100, 100),
  (14, 89, 89, 12036, 9629, 2670, 1589, 636, 636, 636, 636, 566, 566, 636, 284, 284, 284, 284, 284, 284, 25, 135, 1, -18, 30, '', 0, 32, 25, 1.4299999475479126, 100, 100, 100),
  (14, 90, 90, 12359, 9810, 2700, 1608, 649, 649, 649, 649, 575, 575, 649, 286, 286, 286, 286, 286, 286, 26, 137, 1, -18, 30, '', 0, 32, 26, 1.4299999475479126, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (14, 91, 91, 12686, 9991, 2730, 1626, 661, 661, 661, 661, 583, 583, 661, 287, 287, 287, 287, 287, 287, 26, 138, 1, -18, 30, '', 0, 32, 26, 1.4299999475479126, 100, 100, 100),
  (14, 92, 92, 13020, 10175, 2760, 1645, 673, 673, 673, 673, 591, 591, 673, 288, 288, 288, 288, 288, 288, 27, 139, 1, -18, 30, '', 0, 32, 26, 1.4299999475479126, 100, 100, 100),
  (14, 93, 93, 13359, 10360, 2790, 1664, 685, 685, 685, 685, 599, 599, 685, 290, 290, 290, 290, 290, 290, 28, 141, 1, -18, 30, '', 0, 32, 26, 1.4299999475479126, 100, 100, 100),
  (14, 94, 94, 13704, 10546, 2820, 1683, 697, 697, 697, 697, 607, 607, 697, 291, 291, 291, 291, 291, 291, 29, 142, 1, -18, 30, '', 0, 32, 26, 1.4299999475479126, 100, 100, 100),
  (14, 95, 95, 14055, 10735, 2850, 1702, 710, 710, 710, 710, 615, 615, 710, 292, 292, 292, 292, 292, 292, 30, 144, 1, -18, 30, '', 0, 32, 27, 1.4299999475479126, 100, 100, 100),
  (14, 96, 96, 14411, 10924, 2880, 1721, 721, 721, 721, 721, 622, 622, 721, 292, 292, 292, 292, 292, 292, 30, 145, 1, -18, 30, '', 0, 32, 27, 1.4299999475479126, 100, 100, 100),
  (14, 97, 97, 14773, 11116, 2910, 1740, 733, 733, 733, 733, 630, 630, 733, 293, 293, 293, 293, 293, 293, 31, 146, 1, -18, 30, '', 0, 32, 27, 1.4299999475479126, 100, 100, 100),
  (14, 98, 98, 15140, 11309, 2940, 1759, 745, 745, 745, 745, 638, 638, 745, 293, 293, 293, 293, 293, 293, 32, 148, 1, -18, 30, '', 0, 32, 27, 1.4299999475479126, 100, 100, 100),
  (14, 99, 99, 15514, 11503, 2970, 1778, 757, 757, 757, 757, 646, 646, 757, 293, 293, 293, 293, 293, 293, 33, 149, 1, -18, 30, '', 0, 32, 27, 1.4299999475479126, 100, 100, 100),
  (14, 100, 100, 15893, 11700, 3000, 1798, 769, 769, 769, 769, 654, 654, 769, 294, 294, 294, 294, 294, 294, 35, 151, 1, -18, 30, '', 0, 32, 28, 1.4299999475479126, 100, 100, 100),
  (15, 86, 86, 11362, 9356, 2666, 1562, 607, 607, 607, 607, 545, 545, 607, 302, 302, 302, 302, 302, 302, 23, 133, 1, -18, 30, '', 0, 33, 26, 1.4900000095367432, 100, 100, 100),
  (15, 87, 87, 11670, 9535, 2697, 1580, 620, 620, 620, 620, 553, 553, 620, 304, 304, 304, 304, 304, 304, 24, 134, 1, -18, 30, '', 0, 33, 26, 1.4900000095367432, 100, 100, 100),
  (15, 88, 88, 11984, 9715, 2728, 1599, 632, 632, 632, 632, 561, 561, 632, 306, 306, 306, 306, 306, 306, 24, 136, 1, -18, 30, '', 0, 33, 26, 1.4900000095367432, 100, 100, 100),
  (15, 89, 89, 12303, 9896, 2759, 1617, 644, 644, 644, 644, 569, 569, 644, 308, 308, 308, 308, 308, 308, 25, 137, 1, -18, 30, '', 0, 33, 26, 1.4900000095367432, 100, 100, 100),
  (15, 90, 90, 12629, 10080, 2790, 1636, 657, 657, 657, 657, 578, 578, 657, 310, 310, 310, 310, 310, 310, 26, 139, 1, -18, 30, '', 0, 33, 27, 1.4900000095367432, 100, 100, 100),
  (15, 91, 91, 12959, 10264, 2821, 1654, 669, 669, 669, 669, 586, 586, 669, 311, 311, 311, 311, 311, 311, 26, 140, 1, -18, 30, '', 0, 33, 27, 1.4900000095367432, 100, 100, 100),
  (15, 92, 92, 13296, 10451, 2852, 1673, 680, 680, 680, 680, 594, 594, 680, 312, 312, 312, 312, 312, 312, 27, 141, 1, -18, 30, '', 0, 33, 27, 1.4900000095367432, 100, 100, 100),
  (15, 93, 93, 13638, 10639, 2883, 1691, 692, 692, 692, 692, 602, 602, 692, 313, 313, 313, 313, 313, 313, 28, 143, 1, -18, 30, '', 0, 33, 27, 1.4900000095367432, 100, 100, 100),
  (15, 94, 94, 13986, 10828, 2914, 1710, 704, 704, 704, 704, 610, 610, 704, 314, 314, 314, 314, 314, 314, 29, 144, 1, -18, 30, '', 0, 33, 27, 1.4900000095367432, 100, 100, 100),
  (15, 95, 95, 14340, 11020, 2945, 1729, 716, 716, 716, 716, 618, 618, 716, 315, 315, 315, 315, 315, 315, 30, 146, 1, -18, 30, '', 0, 33, 28, 1.4900000095367432, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (15, 96, 96, 14699, 11212, 2976, 1747, 727, 727, 727, 727, 625, 625, 727, 315, 315, 315, 315, 315, 315, 30, 147, 1, -18, 30, '', 0, 33, 28, 1.4900000095367432, 100, 100, 100),
  (15, 97, 97, 15064, 11407, 3007, 1766, 738, 738, 738, 738, 633, 633, 738, 315, 315, 315, 315, 315, 315, 31, 148, 1, -18, 30, '', 0, 33, 28, 1.4900000095367432, 100, 100, 100),
  (15, 98, 98, 15434, 11603, 3038, 1785, 749, 749, 749, 749, 641, 641, 749, 315, 315, 315, 315, 315, 315, 32, 150, 1, -18, 30, '', 0, 33, 28, 1.4900000095367432, 100, 100, 100),
  (15, 99, 99, 15811, 11800, 3069, 1804, 761, 761, 761, 761, 649, 649, 761, 315, 315, 315, 315, 315, 315, 33, 151, 1, -18, 30, '', 0, 33, 28, 1.4900000095367432, 100, 100, 100),
  (15, 100, 100, 16193, 12000, 3100, 1823, 772, 772, 772, 772, 657, 657, 772, 315, 315, 315, 315, 315, 315, 35, 153, 1, -18, 30, '', 0, 33, 29, 1.4900000095367432, 100, 100, 100),
  (16, 86, 86, 12910, 10474, 2838, 1576, 619, 619, 619, 619, 558, 558, 619, 278, 278, 278, 278, 278, 278, 23, 131, 1, -18, 30, '', 0, 35, 25, 1.5499999523162842, 100, 100, 100),
  (16, 87, 87, 13236, 10666, 2871, 1595, 632, 632, 632, 632, 566, 566, 632, 280, 280, 280, 280, 280, 280, 23, 132, 1, -18, 30, '', 0, 35, 25, 1.5499999523162842, 100, 100, 100),
  (16, 88, 88, 13568, 10859, 2904, 1613, 646, 646, 646, 646, 574, 574, 646, 282, 282, 282, 282, 282, 282, 23, 134, 1, -18, 30, '', 0, 35, 25, 1.5499999523162842, 100, 100, 100),
  (16, 89, 89, 13905, 11053, 2937, 1632, 659, 659, 659, 659, 582, 582, 659, 284, 284, 284, 284, 284, 284, 23, 135, 1, -18, 30, '', 0, 35, 25, 1.5499999523162842, 100, 100, 100),
  (16, 90, 90, 14249, 11250, 2970, 1651, 673, 673, 673, 673, 591, 591, 673, 286, 286, 286, 286, 286, 286, 23, 137, 1, -18, 30, '', 0, 35, 26, 1.5499999523162842, 100, 100, 100),
  (16, 91, 91, 14597, 11447, 3003, 1669, 686, 686, 686, 686, 599, 599, 686, 287, 287, 287, 287, 287, 287, 23, 138, 1, -18, 30, '', 0, 35, 26, 1.5499999523162842, 100, 100, 100),
  (16, 92, 92, 14952, 11647, 3036, 1688, 699, 699, 699, 699, 607, 607, 699, 289, 289, 289, 289, 289, 289, 23, 139, 1, -18, 30, '', 0, 35, 26, 1.5499999523162842, 100, 100, 100),
  (16, 93, 93, 15312, 11848, 3069, 1707, 713, 713, 713, 713, 615, 615, 713, 290, 290, 290, 290, 290, 290, 23, 141, 1, -18, 30, '', 0, 35, 26, 1.5499999523162842, 100, 100, 100),
  (16, 94, 94, 15678, 12050, 3102, 1726, 726, 726, 726, 726, 623, 623, 726, 291, 291, 291, 291, 291, 291, 23, 142, 1, -18, 30, '', 0, 35, 26, 1.5499999523162842, 100, 100, 100),
  (16, 95, 95, 16050, 12255, 3135, 1745, 740, 740, 740, 740, 631, 631, 740, 293, 293, 293, 293, 293, 293, 23, 144, 1, -18, 30, '', 0, 35, 27, 1.5499999523162842, 100, 100, 100),
  (16, 96, 96, 16427, 12460, 3168, 1763, 753, 753, 753, 753, 638, 638, 753, 294, 294, 294, 294, 294, 294, 23, 145, 1, -18, 30, '', 0, 35, 27, 1.5499999523162842, 100, 100, 100),
  (16, 97, 97, 16810, 12668, 3201, 1782, 766, 766, 766, 766, 646, 646, 766, 294, 294, 294, 294, 294, 294, 23, 146, 1, -18, 30, '', 0, 35, 27, 1.5499999523162842, 100, 100, 100),
  (16, 98, 98, 17198, 12877, 3234, 1801, 780, 780, 780, 780, 654, 654, 780, 295, 295, 295, 295, 295, 295, 23, 148, 1, -18, 30, '', 0, 35, 27, 1.5499999523162842, 100, 100, 100),
  (16, 99, 99, 17593, 13087, 3267, 1820, 793, 793, 793, 793, 662, 662, 793, 296, 296, 296, 296, 296, 296, 23, 149, 1, -18, 30, '', 0, 35, 27, 1.5499999523162842, 100, 100, 100),
  (16, 100, 100, 17993, 13300, 3300, 1840, 807, 807, 807, 807, 670, 670, 807, 297, 297, 297, 297, 297, 297, 23, 151, 1, -18, 30, '', 0, 35, 28, 1.5499999523162842, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (17, 86, 86, 13168, 10732, 2924, 1604, 628, 628, 628, 628, 561, 561, 628, 302, 302, 302, 302, 302, 302, 23, 133, 1, -18, 30, '', 0, 36, 26, 1.6100000143051147, 100, 100, 100),
  (17, 87, 87, 13497, 10927, 2958, 1623, 641, 641, 641, 641, 569, 569, 641, 304, 304, 304, 304, 304, 304, 23, 134, 1, -18, 30, '', 0, 36, 26, 1.6100000143051147, 100, 100, 100),
  (17, 88, 88, 13832, 11123, 2992, 1641, 654, 654, 654, 654, 577, 577, 654, 306, 306, 306, 306, 306, 306, 23, 136, 1, -18, 30, '', 0, 36, 26, 1.6100000143051147, 100, 100, 100),
  (17, 89, 89, 14172, 11320, 3026, 1660, 667, 667, 667, 667, 585, 585, 667, 308, 308, 308, 308, 308, 308, 23, 137, 1, -18, 30, '', 0, 36, 26, 1.6100000143051147, 100, 100, 100),
  (17, 90, 90, 14519, 11520, 3060, 1679, 681, 681, 681, 681, 594, 594, 681, 310, 310, 310, 310, 310, 310, 24, 139, 1, -18, 30, '', 0, 36, 27, 1.6100000143051147, 100, 100, 100),
  (17, 91, 91, 14870, 11720, 3094, 1697, 694, 694, 694, 694, 602, 602, 694, 311, 311, 311, 311, 311, 311, 24, 140, 1, -18, 30, '', 0, 36, 27, 1.6100000143051147, 100, 100, 100),
  (17, 92, 92, 15228, 11923, 3128, 1716, 707, 707, 707, 707, 610, 610, 707, 312, 312, 312, 312, 312, 312, 24, 141, 1, -18, 30, '', 0, 36, 27, 1.6100000143051147, 100, 100, 100),
  (17, 93, 93, 15591, 12127, 3162, 1734, 720, 720, 720, 720, 618, 618, 720, 314, 314, 314, 314, 314, 314, 24, 143, 1, -18, 30, '', 0, 36, 27, 1.6100000143051147, 100, 100, 100),
  (17, 94, 94, 15960, 12332, 3196, 1753, 733, 733, 733, 733, 626, 626, 733, 315, 315, 315, 315, 315, 315, 24, 144, 1, -18, 30, '', 0, 36, 27, 1.6100000143051147, 100, 100, 100),
  (17, 95, 95, 16335, 12540, 3230, 1772, 746, 746, 746, 746, 634, 634, 746, 316, 316, 316, 316, 316, 316, 25, 146, 1, -18, 30, '', 0, 36, 28, 1.6100000143051147, 100, 100, 100),
  (17, 96, 96, 16715, 12748, 3264, 1790, 758, 758, 758, 758, 641, 641, 758, 316, 316, 316, 316, 316, 316, 25, 147, 1, -18, 30, '', 0, 36, 28, 1.6100000143051147, 100, 100, 100),
  (17, 97, 97, 17101, 12959, 3298, 1809, 771, 771, 771, 771, 649, 649, 771, 317, 317, 317, 317, 317, 317, 25, 148, 1, -18, 30, '', 0, 36, 28, 1.6100000143051147, 100, 100, 100),
)L554_33";
  s += R"L554_34(  (17, 98, 98, 17492, 13171, 3332, 1827, 784, 784, 784, 784, 657, 657, 784, 317, 317, 317, 317, 317, 317, 25, 150, 1, -18, 30, '', 0, 36, 28, 1.6100000143051147, 100, 100, 100),
  (17, 99, 99, 17890, 13384, 3366, 1846, 797, 797, 797, 797, 665, 665, 797, 317, 317, 317, 317, 317, 317, 25, 151, 1, -18, 30, '', 0, 36, 28, 1.6100000143051147, 100, 100, 100),
  (17, 100, 100, 18293, 13600, 3400, 1865, 810, 810, 810, 810, 673, 673, 810, 318, 318, 318, 318, 318, 318, 26, 153, 1, -18, 30, '', 0, 36, 29, 1.6100000143051147, 100, 100, 100),
  (18, 86, 86, 14484, 11805, 3216, 1764, 690, 690, 690, 690, 617, 617, 690, 332, 332, 332, 332, 332, 332, 25, 146, 1, -18, 30, '', 0, 39, 28, 1.6100000143051147, 100, 110, 110),
  (18, 87, 87, 14846, 12019, 3253, 1785, 705, 705, 705, 705, 625, 625, 705, 334, 334, 334, 334, 334, 334, 25, 147, 1, -18, 30, '', 0, 39, 28, 1.6100000143051147, 100, 110, 110),
  (18, 88, 88, 15215, 12235, 3291, 1805, 719, 719, 719, 719, 634, 634, 719, 336, 336, 336, 336, 336, 336, 25, 149, 1, -18, 30, '', 0, 39, 28, 1.6100000143051147, 100, 110, 110),
  (18, 89, 89, 15589, 12452, 3328, 1826, 733, 733, 733, 733, 643, 643, 733, 338, 338, 338, 338, 338, 338, 25, 150, 1, -18, 30, '', 0, 39, 28, 1.6100000143051147, 100, 110, 110),
  (18, 90, 90, 15970, 12672, 3366, 1846, 749, 749, 749, 749, 653, 653, 749, 341, 341, 341, 341, 341, 341, 26, 152, 1, -18, 30, '', 0, 39, 29, 1.6100000143051147, 100, 110, 110);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (18, 91, 91, 16357, 12892, 3403, 1866, 763, 763, 763, 763, 662, 662, 763, 342, 342, 342, 342, 342, 342, 26, 154, 1, -18, 30, '', 0, 39, 29, 1.6100000143051147, 100, 110, 110),
  (18, 92, 92, 16750, 13115, 3440, 1887, 777, 777, 777, 777, 671, 671, 777, 343, 343, 343, 343, 343, 343, 26, 155, 1, -18, 30, '', 0, 39, 29, 1.6100000143051147, 100, 110, 110),
  (18, 93, 93, 17150, 13339, 3478, 1907, 792, 792, 792, 792, 679, 679, 792, 345, 345, 345, 345, 345, 345, 26, 157, 1, -18, 30, '', 0, 39, 29, 1.6100000143051147, 100, 110, 110),
  (18, 94, 94, 17556, 13565, 3515, 1928, 806, 806, 806, 806, 688, 688, 806, 346, 346, 346, 346, 346, 346, 26, 158, 1, -18, 30, '', 0, 39, 29, 1.6100000143051147, 100, 110, 110),
  (18, 95, 95, 17968, 13794, 3553, 1949, 820, 820, 820, 820, 697, 697, 820, 347, 347, 347, 347, 347, 347, 27, 160, 1, -18, 30, '', 0, 39, 30, 1.6100000143051147, 100, 110, 110),
  (18, 96, 96, 18386, 14022, 3590, 1969, 833, 833, 833, 833, 705, 705, 833, 347, 347, 347, 347, 347, 347, 27, 161, 1, -18, 30, '', 0, 39, 30, 1.6100000143051147, 100, 110, 110),
  (18, 97, 97, 18811, 14254, 3627, 1989, 848, 848, 848, 848, 713, 713, 848, 348, 348, 348, 348, 348, 348, 27, 162, 1, -18, 30, '', 0, 39, 30, 1.6100000143051147, 100, 110, 110),
  (18, 98, 98, 19241, 14488, 3665, 2009, 862, 862, 862, 862, 722, 722, 862, 348, 348, 348, 348, 348, 348, 27, 165, 1, -18, 30, '', 0, 39, 30, 1.6100000143051147, 100, 110, 110),
  (18, 99, 99, 19679, 14722, 3702, 2030, 876, 876, 876, 876, 731, 731, 876, 348, 348, 348, 348, 348, 348, 27, 166, 1, -18, 30, '', 0, 39, 30, 1.6100000143051147, 100, 110, 110),
  (18, 100, 100, 20122, 14960, 3740, 2051, 891, 891, 891, 891, 740, 740, 891, 349, 349, 349, 349, 349, 349, 28, 168, 1, -18, 30, '', 0, 39, 31, 1.6100000143051147, 100, 110, 110),
  (19, 86, 86, 15801, 12878, 3508, 1924, 753, 753, 753, 753, 673, 673, 753, 362, 362, 362, 362, 362, 362, 27, 159, 1, -18, 30, '', 0, 43, 31, 1.6100000143051147, 100, 120, 120),
  (19, 87, 87, 16196, 13112, 3549, 1947, 769, 769, 769, 769, 682, 682, 769, 364, 364, 364, 364, 364, 364, 27, 160, 1, -18, 30, '', 0, 43, 31, 1.6100000143051147, 100, 120, 120),
  (19, 88, 88, 16598, 13347, 3590, 1969, 784, 784, 784, 784, 692, 692, 784, 367, 367, 367, 367, 367, 367, 27, 163, 1, -18, 30, '', 0, 43, 31, 1.6100000143051147, 100, 120, 120),
  (19, 89, 89, 17006, 13584, 3631, 1992, 800, 800, 800, 800, 702, 702, 800, 369, 369, 369, 369, 369, 369, 27, 164, 1, -18, 30, '', 0, 43, 31, 1.6100000143051147, 100, 120, 120),
  (19, 90, 90, 17422, 13824, 3672, 2014, 817, 817, 817, 817, 712, 712, 817, 372, 372, 372, 372, 372, 372, 28, 166, 1, -18, 30, '', 0, 43, 32, 1.6100000143051147, 100, 120, 120),
  (19, 91, 91, 17844, 14064, 3712, 2036, 832, 832, 832, 832, 722, 722, 832, 373, 373, 373, 373, 373, 373, 28, 168, 1, -18, 30, '', 0, 43, 32, 1.6100000143051147, 100, 120, 120),
  (19, 92, 92, 18273, 14307, 3753, 2059, 848, 848, 848, 848, 732, 732, 848, 374, 374, 374, 374, 374, 374, 28, 169, 1, -18, 30, '', 0, 43, 32, 1.6100000143051147, 100, 120, 120),
  (19, 93, 93, 18709, 14552, 3794, 2080, 864, 864, 864, 864, 741, 741, 864, 376, 376, 376, 376, 376, 376, 28, 171, 1, -18, 30, '', 0, 43, 32, 1.6100000143051147, 100, 120, 120),
  (19, 94, 94, 19152, 14798, 3835, 2103, 879, 879, 879, 879, 751, 751, 879, 378, 378, 378, 378, 378, 378, 28, 172, 1, -18, 30, '', 0, 43, 32, 1.6100000143051147, 100, 120, 120),
  (19, 95, 95, 19602, 15048, 3876, 2126, 895, 895, 895, 895, 760, 760, 895, 379, 379, 379, 379, 379, 379, 30, 175, 1, -18, 30, '', 0, 43, 33, 1.6100000143051147, 100, 120, 120);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (19, 96, 96, 20058, 15297, 3916, 2148, 909, 909, 909, 909, 769, 769, 909, 379, 379, 379, 379, 379, 379, 30, 176, 1, -18, 30, '', 0, 43, 33, 1.6100000143051147, 100, 120, 120),
  (19, 97, 97, 20521, 15550, 3957, 2170, 925, 925, 925, 925, 778, 778, 925, 380, 380, 380, 380, 380, 380, 30, 177, 1, -18, 30, '', 0, 43, 33, 1.6100000143051147, 100, 120, 120),
  (19, 98, 98, 20990, 15805, 3998, 2192, 940, 940, 940, 940, 788, 788, 940, 380, 380, 380, 380, 380, 380, 30, 180, 1, -18, 30, '', 0, 43, 33, 1.6100000143051147, 100, 120, 120),
  (19, 99, 99, 21468, 16060, 4039, 2215, 956, 956, 956, 956, 798, 798, 956, 380, 380, 380, 380, 380, 380, 30, 181, 1, -18, 30, '', 0, 43, 33, 1.6100000143051147, 100, 120, 120),
  (19, 100, 100, 21951, 16320, 4080, 2238, 972, 972, 972, 972, 807, 807, 972, 381, 381, 381, 381, 381, 381, 31, 183, 1, -18, 30, '', 0, 43, 34, 1.6100000143051147, 100, 120, 120),
  (20, 86, 86, 17118, 13951, 3801, 2085, 816, 816, 816, 816, 729, 729, 816, 392, 392, 392, 392, 392, 392, 29, 172, 1, -18, 30, '', 0, 46, 33, 1.6100000143051147, 100, 130, 130),
  (20, 87, 87, 17546, 14205, 3845, 2109, 833, 833, 833, 833, 739, 739, 833, 395, 395, 395, 395, 395, 395, 29, 174, 1, -18, 30, '', 0, 46, 33, 1.6100000143051147, 100, 130, 130),
  (20, 88, 88, 17981, 14459, 3889, 2133, 850, 850, 850, 850, 750, 750, 850, 397, 397, 397, 397, 397, 397, 29, 176, 1, -18, 30, '', 0, 46, 33, 1.6100000143051147, 100, 130, 130),
  (20, 89, 89, 18423, 14716, 3933, 2158, 867, 867, 867, 867, 760, 760, 867, 400, 400, 400, 400, 400, 400, 29, 178, 1, -18, 30, '', 0, 46, 33, 1.6100000143051147, 100, 130, 130),
  (20, 90, 90, 18874, 14976, 3978, 2182, 885, 885, 885, 885, 772, 772, 885, 403, 403, 403, 403, 403, 403, 31, 180, 1, -18, 30, '', 0, 46, 35, 1.6100000143051147, 100, 130, 130),
  (20, 91, 91, 19331, 15236, 4022, 2206, 902, 902, 902, 902, 782, 782, 902, 404, 404, 404, 404, 404, 404, 31, 182, 1, -18, 30, '', 0, 46, 35, 1.6100000143051147, 100, 130, 130),
  (20, 92, 92, 19796, 15499, 4066, 2230, 919, 919, 919, 919, 793, 793, 919, 405, 405, 405, 405, 405, 405, 31, 183, 1, -18, 30, '', 0, 46, 35, 1.6100000143051147, 100, 130, 130),
  (20, 93, 93, 20268, 15765, 4110, 2254, 936, 936, 936, 936, 803, 803, 936, 408, 408, 408, 408, 408, 408, 31, 185, 1, -18, 30, '', 0, 46, 35, 1.6100000143051147, 100, 130, 130),
  (20, 94, 94, 20748, 16031, 4154, 2278, 952, 952, 952, 952, 813, 813, 952, 409, 409, 409, 409, 409, 409, 31, 187, 1, -18, 30, '', 0, 46, 35, 1.6100000143051147, 100, 130, 130),
  (20, 95, 95, 21235, 16302, 4199, 2303, 969, 969, 969, 969, 824, 824, 969, 410, 410, 410, 410, 410, 410, 32, 189, 1, -18, 30, '', 0, 46, 36, 1.6100000143051147, 100, 130, 130),
  (20, 96, 96, 21729, 16572, 4243, 2327, 985, 985, 985, 985, 833, 833, 985, 410, 410, 410, 410, 410, 410, 32, 191, 1, -18, 30, '', 0, 46, 36, 1.6100000143051147, 100, 130, 130),
  (20, 97, 97, 22231, 16846, 4287, 2351, 1002, 1002, 1002, 1002, 843, 843, 1002, 412, 412, 412, 412, 412, 412, 32, 192, 1, -18, 30, '', 0, 46, 36, 1.6100000143051147, 100, 130, 130),
  (20, 98, 98, 22739, 17122, 4331, 2375, 1019, 1019, 1019, 1019, 854, 854, 1019, 412, 412, 412, 412, 412, 412, 32, 195, 1, -18, 30, '', 0, 46, 36, 1.6100000143051147, 100, 130, 130),
  (20, 99, 99, 23257, 17399, 4375, 2399, 1036, 1036, 1036, 1036, 864, 864, 1036, 412, 412, 412, 412, 412, 412, 32, 196, 1, -18, 30, '', 0, 46, 36, 1.6100000143051147, 100, 130, 130),
  (20, 100, 100, 23780, 17680, 4420, 2424, 1053, 1053, 1053, 1053, 874, 874, 1053, 413, 413, 413, 413, 413, 413, 33, 198, 1, -18, 30, '', 0, 46, 37, 1.6100000143051147, 100, 130, 130);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (21, 86, 86, 10883, 0, 1762, 2450, 615, 615, 615, 615, 460, 460, 615, 206, 206, 206, 206, 206, 206, 102, 509, 4, -34, 24, '', 0, 39, 0, 1.25, 100, 100, 100),
  (21, 87, 87, 11196, 0, 1782, 2478, 629, 629, 629, 629, 468, 468, 629, 208, 208, 208, 208, 208, 208, 105, 526, 4, -34, 24, '', 0, 40, 0, 1.25, 100, 100, 100),
  (21, 88, 88, 11515, 0, 1802, 2506, 642, 642, 642, 642, 476, 476, 642, 210, 210, 210, 210, 210, 210, 108, 542, 4, -34, 24, '', 0, 40, 0, 1.25, 100, 100, 100),
  (21, 89, 89, 11840, 0, 1822, 2534, 656, 656, 656, 656, 484, 484, 656, 212, 212, 212, 212, 212, 212, 111, 559, 4, -34, 24, '', 0, 41, 0, 1.25, 100, 100, 100),
  (21, 90, 90, 12171, 0, 1843, 2563, 670, 670, 670, 670, 492, 492, 670, 214, 214, 214, 214, 214, 214, 114, 576, 4, -34, 24, '', 0, 42, 0, 1.25, 100, 100, 100),
  (21, 91, 91, 12507, 0, 1863, 2591, 683, 683, 683, 683, 500, 500, 683, 215, 215, 215, 215, 215, 215, 116, 592, 4, -34, 24, '', 0, 42, 0, 1.25, 100, 100, 100),
  (21, 92, 92, 12850, 0, 1883, 2619, 697, 697, 697, 697, 508, 508, 697, 217, 217, 217, 217, 217, 217, 119, 609, 4, -34, 24, '', 0, 43, 0, 1.25, 100, 100, 100),
  (21, 93, 93, 13199, 0, 1903, 2647, 710, 710, 710, 710, 516, 516, 710, 219, 219, 219, 219, 219, 219, 122, 626, 4, -34, 24, '', 0, 44, 0, 1.25, 100, 100, 100),
)L554_34";
  s += R"L554_35(  (21, 94, 94, 13554, 0, 1923, 2675, 724, 724, 724, 724, 524, 524, 724, 221, 221, 221, 221, 221, 221, 125, 643, 4, -34, 24, '', 0, 45, 0, 1.25, 100, 100, 100),
  (21, 95, 95, 13915, 0, 1943, 2703, 738, 738, 738, 738, 532, 532, 738, 223, 223, 223, 223, 223, 223, 128, 660, 4, -34, 24, '', 0, 46, 0, 1.25, 100, 100, 100),
  (21, 96, 96, 14281, 0, 1962, 2730, 751, 751, 751, 751, 540, 540, 751, 224, 224, 224, 224, 224, 224, 130, 676, 4, -34, 24, '', 0, 46, 0, 1.25, 100, 100, 100),
  (21, 97, 97, 14654, 0, 1982, 2758, 765, 765, 765, 765, 548, 548, 765, 226, 226, 226, 226, 226, 226, 133, 693, 4, -34, 24, '', 0, 47, 0, 1.25, 100, 100, 100),
  (21, 98, 98, 15032, 0, 2002, 2786, 778, 778, 778, 778, 556, 556, 778, 227, 227, 227, 227, 227, 227, 135, 710, 4, -34, 24, '', 0, 48, 0, 1.25, 100, 100, 100),
  (21, 99, 99, 15417, 0, 2022, 2814, 792, 792, 792, 792, 564, 564, 792, 229, 229, 229, 229, 229, 229, 138, 727, 4, -34, 24, '', 0, 49, 0, 1.25, 100, 100, 100),
  (21, 100, 100, 15808, 0, 2042, 2842, 806, 806, 806, 806, 572, 572, 806, 231, 231, 231, 231, 231, 231, 141, 745, 4, -34, 24, '', 0, 51, 0, 1.25, 100, 100, 100),
  (22, 86, 86, 11227, 0, 1806, 2494, 624, 624, 624, 624, 462, 462, 624, 230, 230, 230, 230, 230, 230, 102, 512, 4, -35, 23, '', 0, 41, 0, 1.309999942779541, 100, 100, 100),
  (22, 87, 87, 11544, 0, 1827, 2523, 637, 637, 637, 637, 470, 470, 637, 232, 232, 232, 232, 232, 232, 105, 529, 4, -35, 23, '', 0, 42, 0, 1.309999942779541, 100, 100, 100),
  (22, 88, 88, 11867, 0, 1848, 2552, 651, 651, 651, 651, 478, 478, 651, 234, 234, 234, 234, 234, 234, 108, 545, 4, -35, 23, '', 0, 42, 0, 1.309999942779541, 100, 100, 100),
  (22, 89, 89, 12196, 0, 1869, 2581, 664, 664, 664, 664, 486, 486, 664, 236, 236, 236, 236, 236, 236, 111, 562, 4, -35, 23, '', 0, 43, 0, 1.309999942779541, 100, 100, 100),
  (22, 90, 90, 12531, 0, 1890, 2610, 678, 678, 678, 678, 494, 494, 678, 238, 238, 238, 238, 238, 238, 115, 579, 4, -35, 23, '', 0, 44, 0, 1.309999942779541, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (22, 91, 91, 12871, 0, 1911, 2639, 691, 691, 691, 691, 502, 502, 691, 239, 239, 239, 239, 239, 239, 118, 595, 4, -35, 23, '', 0, 44, 0, 1.309999942779541, 100, 100, 100),
  (22, 92, 92, 13218, 0, 1932, 2668, 704, 704, 704, 704, 510, 510, 704, 241, 241, 241, 241, 241, 241, 121, 612, 4, -35, 23, '', 0, 45, 0, 1.309999942779541, 100, 100, 100),
  (22, 93, 93, 13571, 0, 1953, 2697, 717, 717, 717, 717, 518, 518, 717, 243, 243, 243, 243, 243, 243, 124, 629, 4, -35, 23, '', 0, 46, 0, 1.309999942779541, 100, 100, 100),
  (22, 94, 94, 13930, 0, 1974, 2726, 730, 730, 730, 730, 526, 526, 730, 244, 244, 244, 244, 244, 244, 127, 646, 4, -35, 23, '', 0, 47, 0, 1.309999942779541, 100, 100, 100),
  (22, 95, 95, 14295, 0, 1995, 2755, 744, 744, 744, 744, 534, 534, 744, 246, 246, 246, 246, 246, 246, 131, 663, 4, -35, 23, '', 0, 48, 0, 1.309999942779541, 100, 100, 100),
  (22, 96, 96, 14665, 0, 2016, 2784, 757, 757, 757, 757, 542, 542, 757, 247, 247, 247, 247, 247, 247, 134, 679, 4, -35, 23, '', 0, 48, 0, 1.309999942779541, 100, 100, 100),
  (22, 97, 97, 15042, 0, 2037, 2813, 770, 770, 770, 770, 550, 550, 770, 248, 248, 248, 248, 248, 248, 137, 696, 4, -35, 23, '', 0, 49, 0, 1.309999942779541, 100, 100, 100),
  (22, 98, 98, 15424, 0, 2058, 2842, 783, 783, 783, 783, 558, 558, 783, 249, 249, 249, 249, 249, 249, 140, 713, 4, -35, 23, '', 0, 50, 0, 1.309999942779541, 100, 100, 100),
  (22, 99, 99, 15813, 0, 2079, 2871, 796, 796, 796, 796, 566, 566, 796, 250, 250, 250, 250, 250, 250, 143, 730, 4, -35, 23, '', 0, 51, 0, 1.309999942779541, 100, 100, 100),
  (22, 100, 100, 16208, 0, 2100, 2900, 809, 809, 809, 809, 574, 574, 809, 252, 252, 252, 252, 252, 252, 147, 748, 4, -35, 23, '', 0, 53, 0, 1.309999942779541, 100, 100, 100),
  (23, 86, 86, 11571, 0, 1848, 2536, 633, 633, 633, 633, 464, 464, 633, 254, 254, 254, 254, 254, 254, 103, 514, 4, -36, 23, '', 0, 43, 0, 1.3700000047683716, 100, 100, 100),
  (23, 87, 87, 11892, 0, 1869, 2565, 646, 646, 646, 646, 472, 472, 646, 256, 256, 256, 256, 256, 256, 106, 530, 4, -36, 23, '', 0, 44, 0, 1.3700000047683716, 100, 100, 100),
  (23, 88, 88, 12219, 0, 1890, 2594, 659, 659, 659, 659, 480, 480, 659, 258, 258, 258, 258, 258, 258, 109, 546, 4, -36, 23, '', 0, 44, 0, 1.3700000047683716, 100, 100, 100),
  (23, 89, 89, 12552, 0, 1911, 2623, 672, 672, 672, 672, 488, 488, 672, 260, 260, 260, 260, 260, 260, 112, 562, 4, -36, 23, '', 0, 45, 0, 1.3700000047683716, 100, 100, 100),
  (23, 90, 90, 12891, 0, 1933, 2653, 686, 686, 686, 686, 496, 496, 686, 262, 262, 262, 262, 262, 262, 115, 579, 4, -36, 23, '', 0, 46, 0, 1.3700000047683716, 100, 100, 100),
  (23, 91, 91, 13235, 0, 1954, 2682, 698, 698, 698, 698, 504, 504, 698, 263, 263, 263, 263, 263, 263, 118, 595, 4, -36, 23, '', 0, 46, 0, 1.3700000047683716, 100, 100, 100),
  (23, 92, 92, 13586, 0, 1975, 2711, 711, 711, 711, 711, 512, 512, 711, 265, 265, 265, 265, 265, 265, 121, 612, 4, -36, 23, '', 0, 47, 0, 1.3700000047683716, 100, 100, 100),
  (23, 93, 93, 13943, 0, 1996, 2740, 724, 724, 724, 724, 520, 520, 724, 266, 266, 266, 266, 266, 266, 124, 629, 4, -36, 23, '', 0, 48, 0, 1.3700000047683716, 100, 100, 100),
  (23, 94, 94, 14306, 0, 2017, 2769, 737, 737, 737, 737, 528, 528, 737, 267, 267, 267, 267, 267, 267, 127, 646, 4, -36, 23, '', 0, 49, 0, 1.3700000047683716, 100, 100, 100),
  (23, 95, 95, 14675, 0, 2038, 2798, 750, 750, 750, 750, 536, 536, 750, 269, 269, 269, 269, 269, 269, 131, 663, 4, -36, 23, '', 0, 50, 0, 1.3700000047683716, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (23, 96, 96, 15049, 0, 2058, 2826, 762, 762, 762, 762, 544, 544, 762, 270, 270, 270, 270, 270, 270, 134, 679, 4, -36, 23, '', 0, 50, 0, 1.3700000047683716, 100, 100, 100),
  (23, 97, 97, 15430, 0, 2079, 2855, 775, 775, 775, 775, 552, 552, 775, 270, 270, 270, 270, 270, 270, 137, 696, 4, -36, 23, '', 0, 51, 0, 1.3700000047683716, 100, 100, 100),
  (23, 98, 98, 15816, 0, 2100, 2884, 787, 787, 787, 787, 560, 560, 787, 271, 271, 271, 271, 271, 271, 140, 713, 4, -36, 23, '', 0, 52, 0, 1.3700000047683716, 100, 100, 100),
  (23, 99, 99, 16209, 0, 2121, 2913, 799, 799, 799, 799, 568, 568, 799, 272, 272, 272, 272, 272, 272, 143, 730, 4, -36, 23, '', 0, 53, 0, 1.3700000047683716, 100, 100, 100),
  (23, 100, 100, 16608, 0, 2142, 2942, 812, 812, 812, 812, 576, 576, 812, 273, 273, 273, 273, 273, 273, 147, 748, 4, -36, 23, '', 0, 55, 0, 1.3700000047683716, 100, 100, 100),
  (24, 86, 86, 11915, 0, 1892, 2580, 642, 642, 642, 642, 466, 466, 642, 278, 278, 278, 278, 278, 278, 103, 517, 4, -37, 23, '', 0, 45, 0, 1.4299999475479126, 100, 100, 100),
  (24, 87, 87, 12240, 0, 1914, 2610, 655, 655, 655, 655, 474, 474, 655, 280, 280, 280, 280, 280, 280, 106, 534, 4, -37, 23, '', 0, 46, 0, 1.4299999475479126, 100, 100, 100),
  (24, 88, 88, 12571, 0, 1936, 2640, 668, 668, 668, 668, 482, 482, 668, 282, 282, 282, 282, 282, 282, 109, 550, 4, -37, 23, '', 0, 46, 0, 1.4299999475479126, 100, 100, 100),
  (24, 89, 89, 12908, 0, 1958, 2670, 681, 681, 681, 681, 490, 490, 681, 284, 284, 284, 284, 284, 284, 112, 567, 4, -37, 23, '', 0, 47, 0, 1.4299999475479126, 100, 100, 100),
  (24, 90, 90, 13251, 0, 1980, 2700, 694, 694, 694, 694, 498, 498, 694, 286, 286, 286, 286, 286, 286, 116, 584, 4, -37, 23, '', 0, 48, 0, 1.4299999475479126, 100, 100, 100),
  (24, 91, 91, 13599, 0, 2002, 2730, 706, 706, 706, 706, 506, 506, 706, 287, 287, 287, 287, 287, 287, 119, 600, 4, -37, 23, '', 0, 48, 0, 1.4299999475479126, 100, 100, 100),
  (24, 92, 92, 13954, 0, 2024, 2760, 719, 719, 719, 719, 514, 514, 719, 288, 288, 288, 288, 288, 288, 122, 617, 4, -37, 23, '', 0, 49, 0, 1.4299999475479126, 100, 100, 100),
  (24, 93, 93, 14315, 0, 2046, 2790, 731, 731, 731, 731, 522, 522, 731, 290, 290, 290, 290, 290, 290, 125, 634, 4, -37, 23, '', 0, 50, 0, 1.4299999475479126, 100, 100, 100),
  (24, 94, 94, 14682, 0, 2068, 2820, 743, 743, 743, 743, 530, 530, 743, 291, 291, 291, 291, 291, 291, 128, 651, 4, -37, 23, '', 0, 51, 0, 1.4299999475479126, 100, 100, 100),
  (24, 95, 95, 15055, 0, 2090, 2850, 756, 756, 756, 756, 538, 538, 756, 292, 292, 292, 292, 292, 292, 132, 668, 4, -37, 23, '', 0, 52, 0, 1.4299999475479126, 100, 100, 100),
  (24, 96, 96, 15433, 0, 2112, 2880, 768, 768, 768, 768, 546, 546, 768, 292, 292, 292, 292, 292, 292, 135, 684, 4, -37, 23, '', 0, 52, 0, 1.4299999475479126, 100, 100, 100),
  (24, 97, 97, 15818, 0, 2134, 2910, 779, 779, 779, 779, 554, 554, 779, 293, 293, 293, 293, 293, 293, 138, 701, 4, -37, 23, '', 0, 53, 0, 1.4299999475479126, 100, 100, 100),
  (24, 98, 98, 16208, 0, 2156, 2940, 791, 791, 791, 791, 562, 562, 791, 293, 293, 293, 293, 293, 293, 141, 718, 4, -37, 23, '', 0, 54, 0, 1.4299999475479126, 100, 100, 100),
  (24, 99, 99, 16605, 0, 2178, 2970, 803, 803, 803, 803, 570, 570, 803, 293, 293, 293, 293, 293, 293, 144, 735, 4, -37, 23, '', 0, 55, 0, 1.4299999475479126, 100, 100, 100),
  (24, 100, 100, 17008, 0, 2200, 3000, 815, 815, 815, 815, 578, 578, 815, 294, 294, 294, 294, 294, 294, 148, 753, 4, -37, 23, '', 0, 57, 0, 1.4299999475479126, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (25, 86, 86, 12259, 0, 1934, 2622, 651, 651, 651, 651, 468, 468, 651, 302, 302, 302, 302, 302, 302, 104, 519, 4, -38, 22, '', 0, 47, 0, 1.4900000095367432, 100, 100, 100),
  (25, 87, 87, 12588, 0, 1956, 2652, 664, 664, 664, 664, 476, 476, 664, 304, 304, 304, 304, 304, 304, 107, 535, 4, -38, 22, '', 0, 48, 0, 1.4900000095367432, 100, 100, 100),
  (25, 88, 88, 12923, 0, 1978, 2682, 676, 676, 676, 676, 484, 484, 676, 306, 306, 306, 306, 306, 306, 110, 551, 4, -38, 22, '', 0, 48, 0, 1.4900000095367432, 100, 100, 100),
  (25, 89, 89, 13264, 0, 2000, 2712, 689, 689, 689, 689, 492, 492, 689, 308, 308, 308, 308, 308, 308, 113, 567, 4, -38, 22, '', 0, 49, 0, 1.4900000095367432, 100, 100, 100),
  (25, 90, 90, 13611, 0, 2023, 2743, 702, 702, 702, 702, 500, 500, 702, 310, 310, 310, 310, 310, 310, 116, 584, 4, -38, 22, '', 0, 50, 0, 1.4900000095367432, 100, 100, 100),
)L554_35";
  s += R"L554_36(  (25, 91, 91, 13963, 0, 2045, 2773, 714, 714, 714, 714, 508, 508, 714, 311, 311, 311, 311, 311, 311, 119, 600, 4, -38, 22, '', 0, 50, 0, 1.4900000095367432, 100, 100, 100),
  (25, 92, 92, 14322, 0, 2067, 2803, 726, 726, 726, 726, 516, 516, 726, 312, 312, 312, 312, 312, 312, 122, 617, 4, -38, 22, '', 0, 51, 0, 1.4900000095367432, 100, 100, 100),
  (25, 93, 93, 14687, 0, 2089, 2833, 738, 738, 738, 738, 524, 524, 738, 313, 313, 313, 313, 313, 313, 125, 634, 4, -38, 22, '', 0, 52, 0, 1.4900000095367432, 100, 100, 100),
  (25, 94, 94, 15058, 0, 2111, 2863, 750, 750, 750, 750, 532, 532, 750, 314, 314, 314, 314, 314, 314, 128, 651, 4, -38, 22, '', 0, 53, 0, 1.4900000095367432, 100, 100, 100),
  (25, 95, 95, 15435, 0, 2133, 2893, 762, 762, 762, 762, 540, 540, 762, 315, 315, 315, 315, 315, 315, 132, 668, 4, -38, 22, '', 0, 54, 0, 1.4900000095367432, 100, 100, 100),
  (25, 96, 96, 15817, 0, 2154, 2922, 773, 773, 773, 773, 548, 548, 773, 315, 315, 315, 315, 315, 315, 135, 684, 4, -38, 22, '', 0, 54, 0, 1.4900000095367432, 100, 100, 100),
  (25, 97, 97, 16206, 0, 2176, 2952, 784, 784, 784, 784, 556, 556, 784, 315, 315, 315, 315, 315, 315, 138, 701, 4, -38, 22, '', 0, 55, 0, 1.4900000095367432, 100, 100, 100),
  (25, 98, 98, 16600, 0, 2198, 2982, 796, 796, 796, 796, 564, 564, 796, 315, 315, 315, 315, 315, 315, 141, 718, 4, -38, 22, '', 0, 56, 0, 1.4900000095367432, 100, 100, 100),
  (25, 99, 99, 17001, 0, 2220, 3012, 807, 807, 807, 807, 572, 572, 807, 315, 315, 315, 315, 315, 315, 144, 735, 4, -38, 22, '', 0, 57, 0, 1.4900000095367432, 100, 100, 100),
  (25, 100, 100, 17408, 0, 2242, 3042, 818, 818, 818, 818, 580, 580, 818, 315, 315, 315, 315, 315, 315, 148, 753, 4, -38, 22, '', 0, 59, 0, 1.4900000095367432, 100, 100, 100),
  (26, 86, 86, 13463, 0, 2192, 2708, 662, 662, 662, 662, 480, 480, 662, 278, 278, 278, 278, 278, 278, 103, 515, 4, -39, 22, '', 0, 47, 0, 1.5499999523162842, 100, 100, 100),
  (26, 87, 87, 13806, 0, 2217, 2739, 676, 676, 676, 676, 488, 488, 676, 280, 280, 280, 280, 280, 280, 106, 531, 4, -39, 22, '', 0, 48, 0, 1.5499999523162842, 100, 100, 100),
  (26, 88, 88, 14155, 0, 2242, 2770, 690, 690, 690, 690, 496, 496, 690, 282, 282, 282, 282, 282, 282, 109, 547, 4, -39, 22, '', 0, 48, 0, 1.5499999523162842, 100, 100, 100),
  (26, 89, 89, 14510, 0, 2267, 2801, 704, 704, 704, 704, 504, 504, 704, 284, 284, 284, 284, 284, 284, 112, 563, 4, -39, 22, '', 0, 49, 0, 1.5499999523162842, 100, 100, 100),
  (26, 90, 90, 14871, 0, 2293, 2833, 718, 718, 718, 718, 512, 512, 718, 286, 286, 286, 286, 286, 286, 116, 579, 4, -39, 22, '', 0, 50, 0, 1.5499999523162842, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (26, 91, 91, 15237, 0, 2318, 2864, 731, 731, 731, 731, 520, 520, 731, 287, 287, 287, 287, 287, 287, 119, 594, 4, -39, 22, '', 0, 50, 0, 1.5499999523162842, 100, 100, 100),
  (26, 92, 92, 15610, 0, 2343, 2895, 745, 745, 745, 745, 528, 528, 745, 289, 289, 289, 289, 289, 289, 122, 610, 4, -39, 22, '', 0, 51, 0, 1.5499999523162842, 100, 100, 100),
  (26, 93, 93, 15989, 0, 2368, 2926, 758, 758, 758, 758, 536, 536, 758, 290, 290, 290, 290, 290, 290, 125, 626, 4, -39, 22, '', 0, 52, 0, 1.5499999523162842, 100, 100, 100),
  (26, 94, 94, 16374, 0, 2393, 2957, 772, 772, 772, 772, 544, 544, 772, 291, 291, 291, 291, 291, 291, 128, 642, 4, -39, 22, '', 0, 53, 0, 1.5499999523162842, 100, 100, 100),
  (26, 95, 95, 16765, 0, 2418, 2988, 786, 786, 786, 786, 552, 552, 786, 293, 293, 293, 293, 293, 293, 132, 658, 4, -39, 22, '', 0, 54, 0, 1.5499999523162842, 100, 100, 100),
  (26, 96, 96, 17161, 0, 2442, 3018, 799, 799, 799, 799, 560, 560, 799, 294, 294, 294, 294, 294, 294, 135, 673, 4, -39, 22, '', 0, 54, 0, 1.5499999523162842, 100, 100, 100),
  (26, 97, 97, 17564, 0, 2467, 3049, 812, 812, 812, 812, 568, 568, 812, 294, 294, 294, 294, 294, 294, 138, 689, 4, -39, 22, '', 0, 55, 0, 1.5499999523162842, 100, 100, 100),
  (26, 98, 98, 17972, 0, 2492, 3080, 826, 826, 826, 826, 576, 576, 826, 295, 295, 295, 295, 295, 295, 141, 704, 4, -39, 22, '', 0, 56, 0, 1.5499999523162842, 100, 100, 100),
  (26, 99, 99, 18387, 0, 2517, 3111, 839, 839, 839, 839, 584, 584, 839, 296, 296, 296, 296, 296, 296, 144, 720, 4, -39, 22, '', 0, 57, 0, 1.5499999523162842, 100, 100, 100),
  (26, 100, 100, 18808, 0, 2542, 3142, 853, 853, 853, 853, 592, 592, 853, 297, 297, 297, 297, 297, 297, 148, 736, 4, -39, 22, '', 0, 59, 0, 1.5499999523162842, 100, 100, 100),
  (27, 86, 86, 13807, 0, 2236, 2752, 671, 671, 671, 671, 482, 482, 671, 302, 302, 302, 302, 302, 302, 104, 518, 4, -40, 22, '', 0, 49, 0, 1.6100000143051147, 100, 100, 100),
  (27, 87, 87, 14154, 0, 2262, 2784, 685, 685, 685, 685, 490, 490, 685, 304, 304, 304, 304, 304, 304, 108, 534, 4, -40, 22, '', 0, 50, 0, 1.6100000143051147, 100, 100, 100),
  (27, 88, 88, 14507, 0, 2288, 2816, 699, 699, 699, 699, 498, 498, 699, 306, 306, 306, 306, 306, 306, 111, 550, 4, -40, 22, '', 0, 50, 0, 1.6100000143051147, 100, 100, 100),
  (27, 89, 89, 14866, 0, 2314, 2848, 712, 712, 712, 712, 506, 506, 712, 308, 308, 308, 308, 308, 308, 115, 566, 4, -40, 22, '', 0, 51, 0, 1.6100000143051147, 100, 100, 100),
  (27, 90, 90, 15231, 0, 2340, 2880, 726, 726, 726, 726, 514, 514, 726, 310, 310, 310, 310, 310, 310, 119, 582, 4, -40, 22, '', 0, 52, 0, 1.6100000143051147, 100, 100, 100),
  (27, 91, 91, 15601, 0, 2366, 2912, 739, 739, 739, 739, 522, 522, 739, 311, 311, 311, 311, 311, 311, 122, 597, 4, -40, 22, '', 0, 52, 0, 1.6100000143051147, 100, 100, 100),
  (27, 92, 92, 15978, 0, 2392, 2944, 752, 752, 752, 752, 530, 530, 752, 312, 312, 312, 312, 312, 312, 126, 613, 4, -40, 22, '', 0, 53, 0, 1.6100000143051147, 100, 100, 100),
  (27, 93, 93, 16361, 0, 2418, 2976, 765, 765, 765, 765, 538, 538, 765, 314, 314, 314, 314, 314, 314, 130, 629, 4, -40, 22, '', 0, 54, 0, 1.6100000143051147, 100, 100, 100),
  (27, 94, 94, 16750, 0, 2444, 3008, 778, 778, 778, 778, 546, 546, 778, 315, 315, 315, 315, 315, 315, 134, 645, 4, -40, 22, '', 0, 55, 0, 1.6100000143051147, 100, 100, 100),
  (27, 95, 95, 17145, 0, 2470, 3040, 792, 792, 792, 792, 554, 554, 792, 316, 316, 316, 316, 316, 316, 138, 661, 4, -40, 22, '', 0, 56, 0, 1.6100000143051147, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (27, 96, 96, 17545, 0, 2496, 3072, 804, 804, 804, 804, 562, 562, 804, 316, 316, 316, 316, 316, 316, 141, 676, 4, -40, 22, '', 0, 56, 0, 1.6100000143051147, 100, 100, 100),
  (27, 97, 97, 17952, 0, 2522, 3104, 817, 817, 817, 817, 570, 570, 817, 317, 317, 317, 317, 317, 317, 145, 692, 4, -40, 22, '', 0, 57, 0, 1.6100000143051147, 100, 100, 100),
  (27, 98, 98, 18364, 0, 2548, 3136, 830, 830, 830, 830, 578, 578, 830, 317, 317, 317, 317, 317, 317, 149, 707, 4, -40, 22, '', 0, 58, 0, 1.6100000143051147, 100, 100, 100),
  (27, 99, 99, 18783, 0, 2574, 3168, 843, 843, 843, 843, 586, 586, 843, 317, 317, 317, 317, 317, 317, 153, 723, 4, -40, 22, '', 0, 59, 0, 1.6100000143051147, 100, 100, 100),
  (27, 100, 100, 19208, 0, 2600, 3200, 856, 856, 856, 856, 594, 594, 856, 318, 318, 318, 318, 318, 318, 158, 739, 4, -40, 22, '', 0, 61, 0, 1.6100000143051147, 100, 100, 100),
  (28, 86, 86, 15187, 0, 2459, 3027, 738, 738, 738, 738, 530, 530, 738, 332, 332, 332, 332, 332, 332, 114, 569, 4, -40, 22, '', 0, 53, 0, 1.6100000143051147, 100, 110, 110),
  (28, 87, 87, 15569, 0, 2488, 3062, 753, 753, 753, 753, 539, 539, 753, 334, 334, 334, 334, 334, 334, 118, 587, 4, -40, 22, '', 0, 55, 0, 1.6100000143051147, 100, 110, 110),
  (28, 88, 88, 15957, 0, 2516, 3097, 768, 768, 768, 768, 547, 547, 768, 336, 336, 336, 336, 336, 336, 122, 605, 4, -40, 22, '', 0, 55, 0, 1.6100000143051147, 100, 110, 110),
  (28, 89, 89, 16352, 0, 2545, 3132, 783, 783, 783, 783, 556, 556, 783, 338, 338, 338, 338, 338, 338, 126, 622, 4, -40, 22, '', 0, 56, 0, 1.6100000143051147, 100, 110, 110),
  (28, 90, 90, 16754, 0, 2574, 3168, 798, 798, 798, 798, 565, 565, 798, 341, 341, 341, 341, 341, 341, 130, 640, 4, -40, 22, '', 0, 57, 0, 1.6100000143051147, 100, 110, 110),
  (28, 91, 91, 17161, 0, 2602, 3203, 812, 812, 812, 812, 574, 574, 812, 342, 342, 342, 342, 342, 342, 134, 656, 4, -40, 22, '', 0, 57, 0, 1.6100000143051147, 100, 110, 110),
  (28, 92, 92, 17575, 0, 2631, 3238, 827, 827, 827, 827, 583, 583, 827, 343, 343, 343, 343, 343, 343, 138, 674, 4, -40, 22, '', 0, 58, 0, 1.6100000143051147, 100, 110, 110),
  (28, 93, 93, 17997, 0, 2659, 3273, 841, 841, 841, 841, 591, 591, 841, 345, 345, 345, 345, 345, 345, 143, 691, 4, -40, 22, '', 0, 59, 0, 1.6100000143051147, 100, 110, 110),
  (28, 94, 94, 18425, 0, 2688, 3308, 855, 855, 855, 855, 600, 600, 855, 346, 346, 346, 346, 346, 346, 147, 709, 4, -40, 22, '', 0, 60, 0, 1.6100000143051147, 100, 110, 110),
  (28, 95, 95, 18859, 0, 2717, 3344, 871, 871, 871, 871, 609, 609, 871, 347, 347, 347, 347, 347, 347, 151, 727, 4, -40, 22, '', 0, 61, 0, 1.6100000143051147, 100, 110, 110),
  (28, 96, 96, 19299, 0, 2745, 3379, 884, 884, 884, 884, 618, 618, 884, 347, 347, 347, 347, 347, 347, 155, 743, 4, -40, 22, '', 0, 61, 0, 1.6100000143051147, 100, 110, 110),
  (28, 97, 97, 19747, 0, 2774, 3414, 898, 898, 898, 898, 627, 627, 898, 348, 348, 348, 348, 348, 348, 159, 761, 4, -40, 22, '', 0, 62, 0, 1.6100000143051147, 100, 110, 110),
  (28, 98, 98, 20200, 0, 2802, 3449, 913, 913, 913, 913, 635, 635, 913, 348, 348, 348, 348, 348, 348, 163, 777, 4, -40, 22, '', 0, 63, 0, 1.6100000143051147, 100, 110, 110),
  (28, 99, 99, 20661, 0, 2831, 3484, 927, 927, 927, 927, 644, 644, 927, 348, 348, 348, 348, 348, 348, 168, 795, 4, -40, 22, '', 0, 64, 0, 1.6100000143051147, 100, 110, 110),
  (28, 100, 100, 21128, 0, 2860, 3520, 941, 941, 941, 941, 653, 653, 941, 349, 349, 349, 349, 349, 349, 173, 812, 4, -40, 22, '', 0, 67, 0, 1.6100000143051147, 100, 110, 110);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (29, 86, 86, 16568, 0, 2683, 3302, 805, 805, 805, 805, 578, 578, 805, 362, 362, 362, 362, 362, 362, 124, 621, 4, -40, 22, '', 0, 58, 0, 1.6100000143051147, 100, 120, 120),
  (29, 87, 87, 16984, 0, 2714, 3340, 822, 822, 822, 822, 588, 588, 822, 364, 364, 364, 364, 364, 364, 129, 640, 4, -40, 22, '', 0, 60, 0, 1.6100000143051147, 100, 120, 120),
)L554_36";
  s += R"L554_37(  (29, 88, 88, 17408, 0, 2745, 3379, 838, 838, 838, 838, 597, 597, 838, 367, 367, 367, 367, 367, 367, 133, 660, 4, -40, 22, '', 0, 60, 0, 1.6100000143051147, 100, 120, 120),
  (29, 89, 89, 17839, 0, 2776, 3417, 854, 854, 854, 854, 607, 607, 854, 369, 369, 369, 369, 369, 369, 138, 679, 4, -40, 22, '', 0, 61, 0, 1.6100000143051147, 100, 120, 120),
  (29, 90, 90, 18277, 0, 2808, 3456, 871, 871, 871, 871, 616, 616, 871, 372, 372, 372, 372, 372, 372, 142, 698, 4, -40, 22, '', 0, 62, 0, 1.6100000143051147, 100, 120, 120),
  (29, 91, 91, 18721, 0, 2839, 3494, 886, 886, 886, 886, 626, 626, 886, 373, 373, 373, 373, 373, 373, 146, 716, 4, -40, 22, '', 0, 62, 0, 1.6100000143051147, 100, 120, 120),
  (29, 92, 92, 19173, 0, 2870, 3532, 902, 902, 902, 902, 636, 636, 902, 374, 374, 374, 374, 374, 374, 151, 735, 4, -40, 22, '', 0, 63, 0, 1.6100000143051147, 100, 120, 120),
  (29, 93, 93, 19633, 0, 2901, 3571, 918, 918, 918, 918, 645, 645, 918, 376, 376, 376, 376, 376, 376, 156, 754, 4, -40, 22, '', 0, 64, 0, 1.6100000143051147, 100, 120, 120),
  (29, 94, 94, 20100, 0, 2932, 3609, 933, 933, 933, 933, 655, 655, 933, 378, 378, 378, 378, 378, 378, 160, 774, 4, -40, 22, '', 0, 66, 0, 1.6100000143051147, 100, 120, 120),
  (29, 95, 95, 20574, 0, 2964, 3648, 950, 950, 950, 950, 664, 664, 950, 379, 379, 379, 379, 379, 379, 165, 793, 4, -40, 22, '', 0, 67, 0, 1.6100000143051147, 100, 120, 120),
  (29, 96, 96, 21054, 0, 2995, 3686, 964, 964, 964, 964, 674, 674, 964, 379, 379, 379, 379, 379, 379, 169, 811, 4, -40, 22, '', 0, 67, 0, 1.6100000143051147, 100, 120, 120),
  (29, 97, 97, 21542, 0, 3026, 3724, 980, 980, 980, 980, 684, 684, 980, 380, 380, 380, 380, 380, 380, 174, 830, 4, -40, 22, '', 0, 68, 0, 1.6100000143051147, 100, 120, 120),
  (29, 98, 98, 22036, 0, 3057, 3763, 996, 996, 996, 996, 693, 693, 996, 380, 380, 380, 380, 380, 380, 178, 848, 4, -40, 22, '', 0, 69, 0, 1.6100000143051147, 100, 120, 120),
  (29, 99, 99, 22539, 0, 3088, 3801, 1011, 1011, 1011, 1011, 703, 703, 1011, 380, 380, 380, 380, 380, 380, 183, 867, 4, -40, 22, '', 0, 70, 0, 1.6100000143051147, 100, 120, 120),
  (29, 100, 100, 23049, 0, 3120, 3840, 1027, 1027, 1027, 1027, 712, 712, 1027, 381, 381, 381, 381, 381, 381, 189, 886, 4, -40, 22, '', 0, 73, 0, 1.6100000143051147, 100, 120, 120),
  (30, 86, 86, 17949, 0, 2906, 3577, 872, 872, 872, 872, 626, 626, 872, 392, 392, 392, 392, 392, 392, 135, 673, 4, -40, 22, '', 0, 63, 0, 1.6100000143051147, 100, 130, 130),
  (30, 87, 87, 18400, 0, 2940, 3619, 890, 890, 890, 890, 637, 637, 890, 395, 395, 395, 395, 395, 395, 140, 694, 4, -40, 22, '', 0, 65, 0, 1.6100000143051147, 100, 130, 130),
  (30, 88, 88, 18859, 0, 2974, 3660, 908, 908, 908, 908, 647, 647, 908, 397, 397, 397, 397, 397, 397, 144, 715, 4, -40, 22, '', 0, 65, 0, 1.6100000143051147, 100, 130, 130),
  (30, 89, 89, 19325, 0, 3008, 3702, 925, 925, 925, 925, 657, 657, 925, 400, 400, 400, 400, 400, 400, 149, 735, 4, -40, 22, '', 0, 66, 0, 1.6100000143051147, 100, 130, 130),
  (30, 90, 90, 19800, 0, 3042, 3744, 943, 943, 943, 943, 668, 668, 943, 403, 403, 403, 403, 403, 403, 154, 756, 4, -40, 22, '', 0, 67, 0, 1.6100000143051147, 100, 130, 130);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (30, 91, 91, 20281, 0, 3075, 3785, 960, 960, 960, 960, 678, 678, 960, 404, 404, 404, 404, 404, 404, 158, 776, 4, -40, 22, '', 0, 67, 0, 1.6100000143051147, 100, 130, 130),
  (30, 92, 92, 20771, 0, 3109, 3827, 977, 977, 977, 977, 689, 689, 977, 405, 405, 405, 405, 405, 405, 163, 796, 4, -40, 22, '', 0, 68, 0, 1.6100000143051147, 100, 130, 130),
  (30, 93, 93, 21269, 0, 3143, 3868, 994, 994, 994, 994, 699, 699, 994, 408, 408, 408, 408, 408, 408, 169, 817, 4, -40, 22, '', 0, 70, 0, 1.6100000143051147, 100, 130, 130),
  (30, 94, 94, 21775, 0, 3177, 3910, 1011, 1011, 1011, 1011, 709, 709, 1011, 409, 409, 409, 409, 409, 409, 174, 838, 4, -40, 22, '', 0, 71, 0, 1.6100000143051147, 100, 130, 130),
  (30, 95, 95, 22288, 0, 3211, 3952, 1029, 1029, 1029, 1029, 720, 720, 1029, 410, 410, 410, 410, 410, 410, 179, 859, 4, -40, 22, '', 0, 72, 0, 1.6100000143051147, 100, 130, 130),
  (30, 96, 96, 22808, 0, 3244, 3993, 1045, 1045, 1045, 1045, 730, 730, 1045, 410, 410, 410, 410, 410, 410, 183, 878, 4, -40, 22, '', 0, 72, 0, 1.6100000143051147, 100, 130, 130),
  (30, 97, 97, 23337, 0, 3278, 4035, 1062, 1062, 1062, 1062, 741, 741, 1062, 412, 412, 412, 412, 412, 412, 188, 899, 4, -40, 22, '', 0, 74, 0, 1.6100000143051147, 100, 130, 130),
  (30, 98, 98, 23873, 0, 3312, 4076, 1079, 1079, 1079, 1079, 751, 751, 1079, 412, 412, 412, 412, 412, 412, 193, 919, 4, -40, 22, '', 0, 75, 0, 1.6100000143051147, 100, 130, 130),
  (30, 99, 99, 24417, 0, 3346, 4118, 1095, 1095, 1095, 1095, 761, 761, 1095, 412, 412, 412, 412, 412, 412, 198, 939, 4, -40, 22, '', 0, 76, 0, 1.6100000143051147, 100, 130, 130),
  (30, 100, 100, 24970, 0, 3380, 4160, 1112, 1112, 1112, 1112, 772, 772, 1112, 413, 413, 413, 413, 413, 413, 205, 960, 4, -40, 22, '', 0, 79, 0, 1.6100000143051147, 100, 130, 130),
  (31, 86, 86, 9398, 8324, 1146, 709, 557, 557, 557, 557, 533, 533, 557, 206, 206, 206, 206, 206, 206, 22, 127, 1, -18, 30, '', 0, 28, 22, 1.25, 100, 100, 100),
  (31, 87, 87, 9673, 8491, 1160, 717, 570, 570, 570, 570, 541, 541, 570, 208, 208, 208, 208, 208, 208, 22, 128, 1, -18, 30, '', 0, 28, 22, 1.25, 100, 100, 100),
  (31, 88, 88, 9954, 8659, 1173, 725, 582, 582, 582, 582, 549, 549, 582, 210, 210, 210, 210, 210, 210, 22, 130, 1, -18, 30, '', 0, 28, 22, 1.25, 100, 100, 100),
  (31, 89, 89, 10240, 8828, 1187, 733, 595, 595, 595, 595, 557, 557, 595, 212, 212, 212, 212, 212, 212, 22, 131, 1, -18, 30, '', 0, 28, 22, 1.25, 100, 100, 100),
  (31, 90, 90, 10532, 9000, 1201, 741, 608, 608, 608, 608, 566, 566, 608, 214, 214, 214, 214, 214, 214, 23, 133, 1, -18, 30, '', 0, 28, 23, 1.25, 100, 100, 100),
  (31, 91, 91, 10828, 9172, 1214, 748, 620, 620, 620, 620, 574, 574, 620, 215, 215, 215, 215, 215, 215, 23, 134, 1, -18, 30, '', 0, 28, 23, 1.25, 100, 100, 100),
  (31, 92, 92, 11131, 9347, 1228, 756, 633, 633, 633, 633, 582, 582, 633, 217, 217, 217, 217, 217, 217, 23, 135, 1, -18, 30, '', 0, 28, 23, 1.25, 100, 100, 100),
  (31, 93, 93, 11438, 9523, 1242, 764, 645, 645, 645, 645, 590, 590, 645, 219, 219, 219, 219, 219, 219, 23, 137, 1, -18, 30, '', 0, 28, 23, 1.25, 100, 100, 100),
  (31, 94, 94, 11751, 9700, 1256, 772, 658, 658, 658, 658, 598, 598, 658, 221, 221, 221, 221, 221, 221, 23, 138, 1, -18, 30, '', 0, 28, 23, 1.25, 100, 100, 100),
  (31, 95, 95, 12070, 9880, 1270, 780, 671, 671, 671, 671, 606, 606, 671, 223, 223, 223, 223, 223, 223, 24, 140, 1, -18, 30, '', 0, 28, 24, 1.25, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (31, 96, 96, 12393, 10060, 1283, 787, 683, 683, 683, 683, 613, 613, 683, 224, 224, 224, 224, 224, 224, 24, 141, 1, -18, 30, '', 0, 28, 24, 1.25, 100, 100, 100),
  (31, 97, 97, 12722, 10243, 1297, 795, 696, 696, 696, 696, 621, 621, 696, 226, 226, 226, 226, 226, 226, 24, 142, 1, -18, 30, '', 0, 28, 24, 1.25, 100, 100, 100),
  (31, 98, 98, 13057, 10427, 1311, 802, 708, 708, 708, 708, 629, 629, 708, 227, 227, 227, 227, 227, 227, 24, 144, 1, -18, 30, '', 0, 28, 24, 1.25, 100, 100, 100),
  (31, 99, 99, 13396, 10612, 1325, 810, 721, 721, 721, 721, 637, 637, 721, 229, 229, 229, 229, 229, 229, 24, 145, 1, -18, 30, '', 0, 28, 24, 1.25, 100, 100, 100),
  (31, 100, 100, 13742, 10800, 1340, 818, 734, 734, 734, 734, 645, 645, 734, 231, 231, 231, 231, 231, 231, 25, 147, 1, -18, 30, '', 0, 28, 25, 1.25, 100, 100, 100),
  (32, 86, 86, 9570, 8582, 1174, 730, 566, 566, 566, 566, 536, 536, 566, 230, 230, 230, 230, 230, 230, 22, 128, 1, -18, 30, '', 0, 29, 23, 1.309999942779541, 100, 100, 100),
  (32, 87, 87, 9847, 8752, 1188, 738, 578, 578, 578, 578, 544, 544, 578, 232, 232, 232, 232, 232, 232, 22, 129, 1, -18, 30, '', 0, 29, 23, 1.309999942779541, 100, 100, 100),
  (32, 88, 88, 10130, 8923, 1201, 746, 591, 591, 591, 591, 552, 552, 591, 234, 234, 234, 234, 234, 234, 22, 131, 1, -18, 30, '', 0, 29, 23, 1.309999942779541, 100, 100, 100),
  (32, 89, 89, 10418, 9095, 1215, 754, 603, 603, 603, 603, 560, 560, 603, 236, 236, 236, 236, 236, 236, 22, 132, 1, -18, 30, '', 0, 29, 23, 1.309999942779541, 100, 100, 100),
  (32, 90, 90, 10712, 9270, 1229, 763, 616, 616, 616, 616, 569, 569, 616, 238, 238, 238, 238, 238, 238, 23, 134, 1, -18, 30, '', 0, 29, 24, 1.309999942779541, 100, 100, 100),
  (32, 91, 91, 11010, 9445, 1242, 771, 628, 628, 628, 628, 577, 577, 628, 239, 239, 239, 239, 239, 239, 23, 135, 1, -18, 30, '', 0, 29, 24, 1.309999942779541, 100, 100, 100),
  (32, 92, 92, 11315, 9623, 1256, 779, 640, 640, 640, 640, 585, 585, 640, 241, 241, 241, 241, 241, 241, 23, 136, 1, -18, 30, '', 0, 29, 24, 1.309999942779541, 100, 100, 100),
  (32, 93, 93, 11624, 9802, 1269, 787, 652, 652, 652, 652, 593, 593, 652, 243, 243, 243, 243, 243, 243, 23, 138, 1, -18, 30, '', 0, 29, 24, 1.309999942779541, 100, 100, 100),
  (32, 94, 94, 11939, 9982, 1283, 795, 664, 664, 664, 664, 601, 601, 664, 244, 244, 244, 244, 244, 244, 23, 139, 1, -18, 30, '', 0, 29, 24, 1.309999942779541, 100, 100, 100),
  (32, 95, 95, 12260, 10165, 1297, 803, 677, 677, 677, 677, 609, 609, 677, 246, 246, 246, 246, 246, 246, 24, 141, 1, -18, 30, '', 0, 29, 25, 1.309999942779541, 100, 100, 100),
  (32, 96, 96, 12585, 10348, 1310, 810, 689, 689, 689, 689, 616, 616, 689, 247, 247, 247, 247, 247, 247, 24, 142, 1, -18, 30, '', 0, 29, 25, 1.309999942779541, 100, 100, 100),
  (32, 97, 97, 12916, 10534, 1324, 818, 701, 701, 701, 701, 624, 624, 701, 248, 248, 248, 248, 248, 248, 24, 143, 1, -18, 30, '', 0, 29, 25, 1.309999942779541, 100, 100, 100),
  (32, 98, 98, 13253, 10721, 1337, 826, 713, 713, 713, 713, 632, 632, 713, 249, 249, 249, 249, 249, 249, 24, 145, 1, -18, 30, '', 0, 29, 25, 1.309999942779541, 100, 100, 100),
  (32, 99, 99, 13594, 10909, 1351, 834, 725, 725, 725, 725, 640, 640, 725, 250, 250, 250, 250, 250, 250, 24, 146, 1, -18, 30, '', 0, 29, 25, 1.309999942779541, 100, 100, 100),
  (32, 100, 100, 13942, 11100, 1365, 842, 737, 737, 737, 737, 648, 648, 737, 252, 252, 252, 252, 252, 252, 25, 148, 1, -18, 30, '', 0, 29, 26, 1.309999942779541, 100, 100, 100);
)L554_37";
  s += R"L554_38(INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (33, 86, 86, 9742, 8840, 1204, 751, 575, 575, 575, 575, 539, 539, 575, 254, 254, 254, 254, 254, 254, 23, 130, 1, -18, 30, '', 0, 30, 24, 1.3700000047683716, 100, 100, 100),
  (33, 87, 87, 10021, 9013, 1218, 759, 587, 587, 587, 587, 547, 547, 587, 256, 256, 256, 256, 256, 256, 24, 131, 1, -18, 30, '', 0, 30, 24, 1.3700000047683716, 100, 100, 100),
  (33, 88, 88, 10306, 9187, 1232, 768, 599, 599, 599, 599, 555, 555, 599, 258, 258, 258, 258, 258, 258, 24, 133, 1, -18, 30, '', 0, 30, 24, 1.3700000047683716, 100, 100, 100),
  (33, 89, 89, 10596, 9362, 1246, 776, 611, 611, 611, 611, 563, 563, 611, 260, 260, 260, 260, 260, 260, 25, 134, 1, -18, 30, '', 0, 30, 24, 1.3700000047683716, 100, 100, 100),
  (33, 90, 90, 10892, 9540, 1260, 785, 624, 624, 624, 624, 572, 572, 624, 262, 262, 262, 262, 262, 262, 26, 136, 1, -18, 30, '', 0, 30, 25, 1.3700000047683716, 100, 100, 100),
  (33, 91, 91, 11192, 9718, 1274, 793, 635, 635, 635, 635, 580, 580, 635, 263, 263, 263, 263, 263, 263, 26, 137, 1, -18, 30, '', 0, 30, 25, 1.3700000047683716, 100, 100, 100),
  (33, 92, 92, 11499, 9899, 1288, 801, 647, 647, 647, 647, 588, 588, 647, 265, 265, 265, 265, 265, 265, 27, 138, 1, -18, 30, '', 0, 30, 25, 1.3700000047683716, 100, 100, 100),
  (33, 93, 93, 11810, 10081, 1302, 809, 659, 659, 659, 659, 596, 596, 659, 266, 266, 266, 266, 266, 266, 28, 140, 1, -18, 30, '', 0, 30, 25, 1.3700000047683716, 100, 100, 100),
  (33, 94, 94, 12127, 10264, 1316, 817, 671, 671, 671, 671, 604, 604, 671, 267, 267, 267, 267, 267, 267, 29, 141, 1, -18, 30, '', 0, 30, 25, 1.3700000047683716, 100, 100, 100),
  (33, 95, 95, 12450, 10450, 1330, 826, 683, 683, 683, 683, 612, 612, 683, 269, 269, 269, 269, 269, 269, 30, 143, 1, -18, 30, '', 0, 30, 26, 1.3700000047683716, 100, 100, 100),
  (33, 96, 96, 12777, 10636, 1344, 834, 694, 694, 694, 694, 619, 619, 694, 270, 270, 270, 270, 270, 270, 30, 144, 1, -18, 30, '', 0, 30, 26, 1.3700000047683716, 100, 100, 100),
  (33, 97, 97, 13110, 10825, 1358, 842, 706, 706, 706, 706, 627, 627, 706, 270, 270, 270, 270, 270, 270, 31, 145, 1, -18, 30, '', 0, 30, 26, 1.3700000047683716, 100, 100, 100),
  (33, 98, 98, 13449, 11015, 1372, 850, 717, 717, 717, 717, 635, 635, 717, 271, 271, 271, 271, 271, 271, 32, 147, 1, -18, 30, '', 0, 30, 26, 1.3700000047683716, 100, 100, 100),
  (33, 99, 99, 13792, 11206, 1386, 858, 728, 728, 728, 728, 643, 643, 728, 272, 272, 272, 272, 272, 272, 33, 148, 1, -18, 30, '', 0, 30, 26, 1.3700000047683716, 100, 100, 100),
  (33, 100, 100, 14142, 11400, 1400, 866, 740, 740, 740, 740, 651, 651, 740, 273, 273, 273, 273, 273, 273, 35, 150, 1, -18, 30, '', 0, 30, 27, 1.3700000047683716, 100, 100, 100),
  (34, 86, 86, 9914, 9098, 1232, 774, 584, 584, 584, 584, 542, 542, 584, 278, 278, 278, 278, 278, 278, 23, 131, 1, -18, 30, '', 0, 31, 25, 1.4299999475479126, 100, 100, 100),
  (34, 87, 87, 10195, 9274, 1247, 783, 596, 596, 596, 596, 550, 550, 596, 280, 280, 280, 280, 280, 280, 24, 132, 1, -18, 30, '', 0, 31, 25, 1.4299999475479126, 100, 100, 100),
  (34, 88, 88, 10482, 9451, 1261, 792, 608, 608, 608, 608, 558, 558, 608, 282, 282, 282, 282, 282, 282, 24, 134, 1, -18, 30, '', 0, 31, 25, 1.4299999475479126, 100, 100, 100),
  (34, 89, 89, 10774, 9629, 1276, 801, 620, 620, 620, 620, 566, 566, 620, 284, 284, 284, 284, 284, 284, 25, 135, 1, -18, 30, '', 0, 31, 25, 1.4299999475479126, 100, 100, 100),
  (34, 90, 90, 11072, 9810, 1291, 810, 632, 632, 632, 632, 575, 575, 632, 286, 286, 286, 286, 286, 286, 26, 137, 1, -18, 30, '', 0, 31, 26, 1.4299999475479126, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (34, 91, 91, 11374, 9991, 1305, 819, 643, 643, 643, 643, 583, 583, 643, 287, 287, 287, 287, 287, 287, 26, 138, 1, -18, 30, '', 0, 31, 26, 1.4299999475479126, 100, 100, 100),
  (34, 92, 92, 11683, 10175, 1320, 828, 655, 655, 655, 655, 591, 591, 655, 288, 288, 288, 288, 288, 288, 27, 139, 1, -18, 30, '', 0, 31, 26, 1.4299999475479126, 100, 100, 100),
  (34, 93, 93, 11996, 10360, 1335, 837, 666, 666, 666, 666, 599, 599, 666, 290, 290, 290, 290, 290, 290, 28, 141, 1, -18, 30, '', 0, 31, 26, 1.4299999475479126, 100, 100, 100),
  (34, 94, 94, 12315, 10546, 1350, 846, 677, 677, 677, 677, 607, 607, 677, 291, 291, 291, 291, 291, 291, 29, 142, 1, -18, 30, '', 0, 31, 26, 1.4299999475479126, 100, 100, 100),
  (34, 95, 95, 12640, 10735, 1365, 855, 689, 689, 689, 689, 615, 615, 689, 292, 292, 292, 292, 292, 292, 30, 144, 1, -18, 30, '', 0, 31, 27, 1.4299999475479126, 100, 100, 100),
  (34, 96, 96, 12969, 10924, 1379, 864, 700, 700, 700, 700, 622, 622, 700, 292, 292, 292, 292, 292, 292, 30, 145, 1, -18, 30, '', 0, 31, 27, 1.4299999475479126, 100, 100, 100),
  (34, 97, 97, 13304, 11116, 1394, 873, 710, 710, 710, 710, 630, 630, 710, 293, 293, 293, 293, 293, 293, 31, 146, 1, -18, 30, '', 0, 31, 27, 1.4299999475479126, 100, 100, 100),
  (34, 98, 98, 13645, 11309, 1409, 882, 721, 721, 721, 721, 638, 638, 721, 293, 293, 293, 293, 293, 293, 32, 148, 1, -18, 30, '', 0, 31, 27, 1.4299999475479126, 100, 100, 100),
  (34, 99, 99, 13990, 11503, 1424, 891, 732, 732, 732, 732, 646, 646, 732, 293, 293, 293, 293, 293, 293, 33, 149, 1, -18, 30, '', 0, 31, 27, 1.4299999475479126, 100, 100, 100),
  (34, 100, 100, 14342, 11700, 1440, 900, 743, 743, 743, 743, 654, 654, 743, 294, 294, 294, 294, 294, 294, 35, 151, 1, -18, 30, '', 0, 31, 28, 1.4299999475479126, 100, 100, 100),
  (35, 86, 86, 10086, 9356, 1260, 795, 593, 593, 593, 593, 545, 545, 593, 302, 302, 302, 302, 302, 302, 23, 133, 1, -18, 30, '', 0, 32, 26, 1.4900000095367432, 100, 100, 100),
  (35, 87, 87, 10369, 9535, 1275, 804, 605, 605, 605, 605, 553, 553, 605, 304, 304, 304, 304, 304, 304, 24, 134, 1, -18, 30, '', 0, 32, 26, 1.4900000095367432, 100, 100, 100),
  (35, 88, 88, 10658, 9715, 1289, 813, 616, 616, 616, 616, 561, 561, 616, 306, 306, 306, 306, 306, 306, 24, 136, 1, -18, 30, '', 0, 32, 26, 1.4900000095367432, 100, 100, 100),
  (35, 89, 89, 10952, 9896, 1304, 822, 628, 628, 628, 628, 569, 569, 628, 308, 308, 308, 308, 308, 308, 25, 137, 1, -18, 30, '', 0, 32, 26, 1.4900000095367432, 100, 100, 100),
  (35, 90, 90, 11252, 10080, 1319, 831, 640, 640, 640, 640, 578, 578, 640, 310, 310, 310, 310, 310, 310, 26, 139, 1, -18, 30, '', 0, 32, 27, 1.4900000095367432, 100, 100, 100),
  (35, 91, 91, 11556, 10264, 1333, 839, 651, 651, 651, 651, 586, 586, 651, 311, 311, 311, 311, 311, 311, 26, 140, 1, -18, 30, '', 0, 32, 27, 1.4900000095367432, 100, 100, 100),
  (35, 92, 92, 11867, 10451, 1348, 848, 662, 662, 662, 662, 594, 594, 662, 312, 312, 312, 312, 312, 312, 27, 141, 1, -18, 30, '', 0, 32, 27, 1.4900000095367432, 100, 100, 100),
  (35, 93, 93, 12182, 10639, 1362, 857, 673, 673, 673, 673, 602, 602, 673, 313, 313, 313, 313, 313, 313, 28, 143, 1, -18, 30, '', 0, 32, 27, 1.4900000095367432, 100, 100, 100),
  (35, 94, 94, 12503, 10828, 1377, 866, 684, 684, 684, 684, 610, 610, 684, 314, 314, 314, 314, 314, 314, 29, 144, 1, -18, 30, '', 0, 32, 27, 1.4900000095367432, 100, 100, 100),
  (35, 95, 95, 12830, 11020, 1392, 875, 695, 695, 695, 695, 618, 618, 695, 315, 315, 315, 315, 315, 315, 30, 146, 1, -18, 30, '', 0, 32, 28, 1.4900000095367432, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (35, 96, 96, 13161, 11212, 1406, 883, 705, 705, 705, 705, 625, 625, 705, 315, 315, 315, 315, 315, 315, 30, 147, 1, -18, 30, '', 0, 32, 28, 1.4900000095367432, 100, 100, 100),
  (35, 97, 97, 13498, 11407, 1421, 892, 715, 715, 715, 715, 633, 633, 715, 315, 315, 315, 315, 315, 315, 31, 148, 1, -18, 30, '', 0, 32, 28, 1.4900000095367432, 100, 100, 100),
  (35, 98, 98, 13841, 11603, 1435, 900, 726, 726, 726, 726, 641, 641, 726, 315, 315, 315, 315, 315, 315, 32, 150, 1, -18, 30, '', 0, 32, 28, 1.4900000095367432, 100, 100, 100),
  (35, 99, 99, 14188, 11800, 1450, 909, 736, 736, 736, 736, 649, 649, 736, 315, 315, 315, 315, 315, 315, 33, 151, 1, -18, 30, '', 0, 32, 28, 1.4900000095367432, 100, 100, 100),
  (35, 100, 100, 14542, 12000, 1465, 918, 746, 746, 746, 746, 657, 657, 746, 315, 315, 315, 315, 315, 315, 35, 153, 1, -18, 30, '', 0, 32, 29, 1.4900000095367432, 100, 100, 100),
  (36, 86, 86, 11548, 10474, 1404, 795, 604, 604, 604, 604, 558, 558, 604, 278, 278, 278, 278, 278, 278, 23, 131, 1, -18, 30, '', 0, 33, 25, 1.5499999523162842, 100, 100, 100),
  (36, 87, 87, 11848, 10666, 1421, 804, 617, 617, 617, 617, 566, 566, 617, 280, 280, 280, 280, 280, 280, 23, 132, 1, -18, 30, '', 0, 33, 25, 1.5499999523162842, 100, 100, 100),
  (36, 88, 88, 12154, 10859, 1437, 813, 630, 630, 630, 630, 574, 574, 630, 282, 282, 282, 282, 282, 282, 23, 134, 1, -18, 30, '', 0, 33, 25, 1.5499999523162842, 100, 100, 100),
  (36, 89, 89, 12465, 11053, 1454, 822, 643, 643, 643, 643, 582, 582, 643, 284, 284, 284, 284, 284, 284, 23, 135, 1, -18, 30, '', 0, 33, 25, 1.5499999523162842, 100, 100, 100),
  (36, 90, 90, 12782, 11250, 1471, 831, 656, 656, 656, 656, 591, 591, 656, 286, 286, 286, 286, 286, 286, 23, 137, 1, -18, 30, '', 0, 33, 26, 1.5499999523162842, 100, 100, 100),
  (36, 91, 91, 13103, 11447, 1487, 839, 668, 668, 668, 668, 599, 599, 668, 287, 287, 287, 287, 287, 287, 23, 138, 1, -18, 30, '', 0, 33, 26, 1.5499999523162842, 100, 100, 100),
  (36, 92, 92, 13431, 11647, 1504, 848, 681, 681, 681, 681, 607, 607, 681, 289, 289, 289, 289, 289, 289, 23, 139, 1, -18, 30, '', 0, 33, 26, 1.5499999523162842, 100, 100, 100),
  (36, 93, 93, 13763, 11848, 1521, 857, 693, 693, 693, 693, 615, 615, 693, 290, 290, 290, 290, 290, 290, 23, 141, 1, -18, 30, '', 0, 33, 26, 1.5499999523162842, 100, 100, 100),
  (36, 94, 94, 14101, 12050, 1538, 866, 706, 706, 706, 706, 623, 623, 706, 291, 291, 291, 291, 291, 291, 23, 142, 1, -18, 30, '', 0, 33, 26, 1.5499999523162842, 100, 100, 100),
  (36, 95, 95, 14445, 12255, 1555, 875, 719, 719, 719, 719, 631, 631, 719, 293, 293, 293, 293, 293, 293, 23, 144, 1, -18, 30, '', 0, 33, 27, 1.5499999523162842, 100, 100, 100),
  (36, 96, 96, 14793, 12460, 1571, 883, 731, 731, 731, 731, 638, 638, 731, 294, 294, 294, 294, 294, 294, 23, 145, 1, -18, 30, '', 0, 33, 27, 1.5499999523162842, 100, 100, 100),
)L554_38";
  s += R"L554_39(  (36, 97, 97, 15147, 12668, 1588, 892, 743, 743, 743, 743, 646, 646, 743, 294, 294, 294, 294, 294, 294, 23, 146, 1, -18, 30, '', 0, 33, 27, 1.5499999523162842, 100, 100, 100),
  (36, 98, 98, 15507, 12877, 1605, 900, 756, 756, 756, 756, 654, 654, 756, 295, 295, 295, 295, 295, 295, 23, 148, 1, -18, 30, '', 0, 33, 27, 1.5499999523162842, 100, 100, 100),
  (36, 99, 99, 15871, 13087, 1622, 909, 768, 768, 768, 768, 662, 662, 768, 296, 296, 296, 296, 296, 296, 23, 149, 1, -18, 30, '', 0, 33, 27, 1.5499999523162842, 100, 100, 100),
  (36, 100, 100, 16242, 13300, 1640, 918, 781, 781, 781, 781, 670, 670, 781, 297, 297, 297, 297, 297, 297, 23, 151, 1, -18, 30, '', 0, 33, 28, 1.5499999523162842, 100, 100, 100);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (37, 86, 86, 11720, 10732, 1432, 816, 613, 613, 613, 613, 561, 561, 613, 302, 302, 302, 302, 302, 302, 23, 133, 1, -18, 30, '', 0, 34, 26, 1.6100000143051147, 100, 100, 100),
  (37, 87, 87, 12022, 10927, 1449, 825, 626, 626, 626, 626, 569, 569, 626, 304, 304, 304, 304, 304, 304, 23, 134, 1, -18, 30, '', 0, 34, 26, 1.6100000143051147, 100, 100, 100),
  (37, 88, 88, 12330, 11123, 1465, 834, 639, 639, 639, 639, 577, 577, 639, 306, 306, 306, 306, 306, 306, 23, 136, 1, -18, 30, '', 0, 34, 26, 1.6100000143051147, 100, 100, 100),
  (37, 89, 89, 12643, 11320, 1482, 843, 651, 651, 651, 651, 585, 585, 651, 308, 308, 308, 308, 308, 308, 23, 137, 1, -18, 30, '', 0, 34, 26, 1.6100000143051147, 100, 100, 100),
  (37, 90, 90, 12962, 11520, 1499, 853, 664, 664, 664, 664, 594, 594, 664, 310, 310, 310, 310, 310, 310, 24, 139, 1, -18, 30, '', 0, 34, 27, 1.6100000143051147, 100, 100, 100),
  (37, 91, 91, 13285, 11720, 1515, 862, 676, 676, 676, 676, 602, 602, 676, 311, 311, 311, 311, 311, 311, 24, 140, 1, -18, 30, '', 0, 34, 27, 1.6100000143051147, 100, 100, 100),
  (37, 92, 92, 13615, 11923, 1532, 871, 688, 688, 688, 688, 610, 610, 688, 312, 312, 312, 312, 312, 312, 24, 141, 1, -18, 30, '', 0, 34, 27, 1.6100000143051147, 100, 100, 100),
  (37, 93, 93, 13949, 12127, 1548, 880, 700, 700, 700, 700, 618, 618, 700, 314, 314, 314, 314, 314, 314, 24, 143, 1, -18, 30, '', 0, 34, 27, 1.6100000143051147, 100, 100, 100),
  (37, 94, 94, 14289, 12332, 1565, 889, 712, 712, 712, 712, 626, 626, 712, 315, 315, 315, 315, 315, 315, 24, 144, 1, -18, 30, '', 0, 34, 27, 1.6100000143051147, 100, 100, 100),
  (37, 95, 95, 14635, 12540, 1582, 898, 725, 725, 725, 725, 634, 634, 725, 316, 316, 316, 316, 316, 316, 25, 146, 1, -18, 30, '', 0, 34, 28, 1.6100000143051147, 100, 100, 100),
  (37, 96, 96, 14985, 12748, 1598, 906, 736, 736, 736, 736, 641, 641, 736, 316, 316, 316, 316, 316, 316, 25, 147, 1, -18, 30, '', 0, 34, 28, 1.6100000143051147, 100, 100, 100),
  (37, 97, 97, 15341, 12959, 1615, 915, 748, 748, 748, 748, 649, 649, 748, 317, 317, 317, 317, 317, 317, 25, 148, 1, -18, 30, '', 0, 34, 28, 1.6100000143051147, 100, 100, 100),
  (37, 98, 98, 15703, 13171, 1631, 924, 760, 760, 760, 760, 657, 657, 760, 317, 317, 317, 317, 317, 317, 25, 150, 1, -18, 30, '', 0, 34, 28, 1.6100000143051147, 100, 100, 100),
  (37, 99, 99, 16069, 13384, 1648, 933, 772, 772, 772, 772, 665, 665, 772, 317, 317, 317, 317, 317, 317, 25, 151, 1, -18, 30, '', 0, 34, 28, 1.6100000143051147, 100, 100, 100),
  (37, 100, 100, 16442, 13600, 1665, 942, 784, 784, 784, 784, 673, 673, 784, 318, 318, 318, 318, 318, 318, 26, 153, 1, -18, 30, '', 0, 34, 29, 1.6100000143051147, 100, 100, 100),
  (38, 86, 86, 12892, 11805, 1575, 897, 674, 674, 674, 674, 617, 617, 674, 332, 332, 332, 332, 332, 332, 25, 146, 1, -18, 30, '', 0, 37, 28, 1.6100000143051147, 100, 110, 110),
  (38, 87, 87, 13224, 12019, 1593, 907, 688, 688, 688, 688, 625, 625, 688, 334, 334, 334, 334, 334, 334, 25, 147, 1, -18, 30, '', 0, 37, 28, 1.6100000143051147, 100, 110, 110),
  (38, 88, 88, 13563, 12235, 1611, 917, 702, 702, 702, 702, 634, 634, 702, 336, 336, 336, 336, 336, 336, 25, 149, 1, -18, 30, '', 0, 37, 28, 1.6100000143051147, 100, 110, 110),
  (38, 89, 89, 13907, 12452, 1630, 927, 716, 716, 716, 716, 643, 643, 716, 338, 338, 338, 338, 338, 338, 25, 150, 1, -18, 30, '', 0, 37, 28, 1.6100000143051147, 100, 110, 110),
  (38, 90, 90, 14258, 12672, 1648, 938, 730, 730, 730, 730, 653, 653, 730, 341, 341, 341, 341, 341, 341, 26, 152, 1, -18, 30, '', 0, 37, 29, 1.6100000143051147, 100, 110, 110);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (38, 91, 91, 14613, 12892, 1666, 948, 743, 743, 743, 743, 662, 662, 743, 342, 342, 342, 342, 342, 342, 26, 154, 1, -18, 30, '', 0, 37, 29, 1.6100000143051147, 100, 110, 110),
  (38, 92, 92, 14976, 13115, 1685, 958, 756, 756, 756, 756, 671, 671, 756, 343, 343, 343, 343, 343, 343, 26, 155, 1, -18, 30, '', 0, 37, 29, 1.6100000143051147, 100, 110, 110),
  (38, 93, 93, 15343, 13339, 1702, 968, 770, 770, 770, 770, 679, 679, 770, 345, 345, 345, 345, 345, 345, 26, 157, 1, -18, 30, '', 0, 37, 29, 1.6100000143051147, 100, 110, 110),
  (38, 94, 94, 15717, 13565, 1721, 977, 783, 783, 783, 783, 688, 688, 783, 346, 346, 346, 346, 346, 346, 26, 158, 1, -18, 30, '', 0, 37, 29, 1.6100000143051147, 100, 110, 110),
  (38, 95, 95, 16098, 13794, 1740, 987, 797, 797, 797, 797, 697, 697, 797, 347, 347, 347, 347, 347, 347, 27, 160, 1, -18, 30, '', 0, 37, 30, 1.6100000143051147, 100, 110, 110),
  (38, 96, 96, 16483, 14022, 1757, 996, 809, 809, 809, 809, 705, 705, 809, 347, 347, 347, 347, 347, 347, 27, 161, 1, -18, 30, '', 0, 37, 30, 1.6100000143051147, 100, 110, 110),
  (38, 97, 97, 16875, 14254, 1776, 1006, 822, 822, 822, 822, 713, 713, 822, 348, 348, 348, 348, 348, 348, 27, 162, 1, -18, 30, '', 0, 37, 30, 1.6100000143051147, 100, 110, 110),
  (38, 98, 98, 17273, 14488, 1794, 1016, 836, 836, 836, 836, 722, 722, 836, 348, 348, 348, 348, 348, 348, 27, 165, 1, -18, 30, '', 0, 37, 30, 1.6100000143051147, 100, 110, 110),
  (38, 99, 99, 17675, 14722, 1812, 1026, 849, 849, 849, 849, 731, 731, 849, 348, 348, 348, 348, 348, 348, 27, 166, 1, -18, 30, '', 0, 37, 30, 1.6100000143051147, 100, 110, 110),
  (38, 100, 100, 18086, 14960, 1831, 1036, 862, 862, 862, 862, 740, 740, 862, 349, 349, 349, 349, 349, 349, 28, 168, 1, -18, 30, '', 0, 37, 31, 1.6100000143051147, 100, 110, 110),
  (39, 86, 86, 14064, 12878, 1718, 979, 735, 735, 735, 735, 673, 673, 735, 362, 362, 362, 362, 362, 362, 27, 159, 1, -18, 30, '', 0, 40, 31, 1.6100000143051147, 100, 120, 120),
  (39, 87, 87, 14426, 13112, 1738, 990, 751, 751, 751, 751, 682, 682, 751, 364, 364, 364, 364, 364, 364, 27, 160, 1, -18, 30, '', 0, 40, 31, 1.6100000143051147, 100, 120, 120),
  (39, 88, 88, 14796, 13347, 1758, 1000, 766, 766, 766, 766, 692, 692, 766, 367, 367, 367, 367, 367, 367, 27, 163, 1, -18, 30, '', 0, 40, 31, 1.6100000143051147, 100, 120, 120),
  (39, 89, 89, 15171, 13584, 1778, 1011, 781, 781, 781, 781, 702, 702, 781, 369, 369, 369, 369, 369, 369, 27, 164, 1, -18, 30, '', 0, 40, 31, 1.6100000143051147, 100, 120, 120),
  (39, 90, 90, 15554, 13824, 1798, 1023, 796, 796, 796, 796, 712, 712, 796, 372, 372, 372, 372, 372, 372, 28, 166, 1, -18, 30, '', 0, 40, 32, 1.6100000143051147, 100, 120, 120),
  (39, 91, 91, 15942, 14064, 1818, 1034, 811, 811, 811, 811, 722, 722, 811, 373, 373, 373, 373, 373, 373, 28, 168, 1, -18, 30, '', 0, 40, 32, 1.6100000143051147, 100, 120, 120),
  (39, 92, 92, 16338, 14307, 1838, 1045, 825, 825, 825, 825, 732, 732, 825, 374, 374, 374, 374, 374, 374, 28, 169, 1, -18, 30, '', 0, 40, 32, 1.6100000143051147, 100, 120, 120),
  (39, 93, 93, 16738, 14552, 1857, 1056, 840, 840, 840, 840, 741, 741, 840, 376, 376, 376, 376, 376, 376, 28, 171, 1, -18, 30, '', 0, 40, 32, 1.6100000143051147, 100, 120, 120),
  (39, 94, 94, 17146, 14798, 1878, 1066, 854, 854, 854, 854, 751, 751, 854, 378, 378, 378, 378, 378, 378, 28, 172, 1, -18, 30, '', 0, 40, 32, 1.6100000143051147, 100, 120, 120),
  (39, 95, 95, 17562, 15048, 1898, 1077, 870, 870, 870, 870, 760, 760, 870, 379, 379, 379, 379, 379, 379, 30, 175, 1, -18, 30, '', 0, 40, 33, 1.6100000143051147, 100, 120, 120);
INSERT INTO `merc_stats` (`merc_npc_type_id`,`clientlevel`,`level`,`hp`,`mana`,`AC`,`ATK`,`STR`,`STA`,`DEX`,`AGI`,`_INT`,`WIS`,`CHA`,`MR`,`CR`,`DR`,`FR`,`PR`,`Corrup`,`mindmg`,`maxdmg`,`attack_count`,`attack_speed`,`attack_delay`,`special_abilities`,`Accuracy`,`hp_regen_rate`,`mana_regen_rate`,`runspeed`,`statscale`,`spellscale`,`healscale`) VALUES
  (39, 96, 96, 17982, 15297, 1917, 1087, 883, 883, 883, 883, 769, 769, 883, 379, 379, 379, 379, 379, 379, 30, 176, 1, -18, 30, '', 0, 40, 33, 1.6100000143051147, 100, 120, 120),
  (39, 97, 97, 18409, 15550, 1938, 1098, 897, 897, 897, 897, 778, 778, 897, 380, 380, 380, 380, 380, 380, 30, 177, 1, -18, 30, '', 0, 40, 33, 1.6100000143051147, 100, 120, 120),
  (39, 98, 98, 18843, 15805, 1957, 1108, 912, 912, 912, 912, 788, 788, 912, 380, 380, 380, 380, 380, 380, 30, 180, 1, -18, 30, '', 0, 40, 33, 1.6100000143051147, 100, 120, 120),
  (39, 99, 99, 19282, 16060, 1977, 1119, 926, 926, 926, 926, 798, 798, 926, 380, 380, 380, 380, 380, 380, 30, 181, 1, -18, 30, '', 0, 40, 33, 1.6100000143051147, 100, 120, 120),
  (39, 100, 100, 19730, 16320, 1998, 1130, 940, 940, 940, 940, 807, 807, 940, 381, 381, 381, 381, 381, 381, 31, 183, 1, -18, 30, '', 0, 40, 34, 1.6100000143051147, 100, 120, 120),
  (40, 86, 86, 15236, 13951, 1861, 1060, 796, 796, 796, 796, 729, 729, 796, 392, 392, 392, 392, 392, 392, 29, 172, 1, -18, 30, '', 0, 44, 33, 1.6100000143051147, 100, 130, 130),
  (40, 87, 87, 15628, 14205, 1883, 1072, 813, 813, 813, 813, 739, 739, 813, 395, 395, 395, 395, 395, 395, 29, 174, 1, -18, 30, '', 0, 44, 33, 1.6100000143051147, 100, 130, 130),
  (40, 88, 88, 16029, 14459, 1904, 1084, 830, 830, 830, 830, 750, 750, 830, 397, 397, 397, 397, 397, 397, 29, 176, 1, -18, 30, '', 0, 44, 33, 1.6100000143051147, 100, 130, 130),
  (40, 89, 89, 16435, 14716, 1926, 1095, 846, 846, 846, 846, 760, 760, 846, 400, 400, 400, 400, 400, 400, 29, 178, 1, -18, 30, '', 0, 44, 33, 1.6100000143051147, 100, 130, 130),
  (40, 90, 90, 16850, 14976, 1948, 1108, 863, 863, 863, 863, 772, 772, 863, 403, 403, 403, 403, 403, 403, 31, 180, 1, -18, 30, '', 0, 44, 35, 1.6100000143051147, 100, 130, 130),
  (40, 91, 91, 17270, 15236, 1969, 1120, 878, 878, 878, 878, 782, 782, 878, 404, 404, 404, 404, 404, 404, 31, 182, 1, -18, 30, '', 0, 44, 35, 1.6100000143051147, 100, 130, 130),
  (40, 92, 92, 17699, 15499, 1991, 1132, 894, 894, 894, 894, 793, 793, 894, 405, 405, 405, 405, 405, 405, 31, 183, 1, -18, 30, '', 0, 44, 35, 1.6100000143051147, 100, 130, 130),
)L554_39";
  s += R"L554_40(  (40, 93, 93, 18133, 15765, 2012, 1144, 910, 910, 910, 910, 803, 803, 910, 408, 408, 408, 408, 408, 408, 31, 185, 1, -18, 30, '', 0, 44, 35, 1.6100000143051147, 100, 130, 130),
  (40, 94, 94, 18575, 16031, 2034, 1155, 925, 925, 925, 925, 813, 813, 925, 409, 409, 409, 409, 409, 409, 31, 187, 1, -18, 30, '', 0, 44, 35, 1.6100000143051147, 100, 130, 130),
  (40, 95, 95, 19025, 16302, 2056, 1167, 942, 942, 942, 942, 824, 824, 942, 410, 410, 410, 410, 410, 410, 32, 189, 1, -18, 30, '', 0, 44, 36, 1.6100000143051147, 100, 130, 130),
  (40, 96, 96, 19480, 16572, 2077, 1177, 956, 956, 956, 956, 833, 833, 956, 410, 410, 410, 410, 410, 410, 32, 191, 1, -18, 30, '', 0, 44, 36, 1.6100000143051147, 100, 130, 130),
  (40, 97, 97, 19943, 16846, 2099, 1189, 972, 972, 972, 972, 843, 843, 972, 412, 412, 412, 412, 412, 412, 32, 192, 1, -18, 30, '', 0, 44, 36, 1.6100000143051147, 100, 130, 130),
  (40, 98, 98, 20413, 17122, 2120, 1201, 988, 988, 988, 988, 854, 854, 988, 412, 412, 412, 412, 412, 412, 32, 195, 1, -18, 30, '', 0, 44, 36, 1.6100000143051147, 100, 130, 130),
  (40, 99, 99, 20889, 17399, 2142, 1212, 1003, 1003, 1003, 1003, 864, 864, 1003, 412, 412, 412, 412, 412, 412, 32, 196, 1, -18, 30, '', 0, 44, 36, 1.6100000143051147, 100, 130, 130),
  (40, 100, 100, 21374, 17680, 2164, 1224, 1019, 1019, 1019, 1019, 874, 874, 1019, 413, 413, 413, 413, 413, 413, 33, 198, 1, -18, 30, '', 0, 44, 37, 1.6100000143051147, 100, 130, 130);
INSERT INTO `merc_spell_list_entries` (`merc_spell_list_entry_id`,`merc_spell_list_id`,`spell_id`,`spell_type`,`stance_id`,`minlevel`,`maxlevel`,`slot`,`procChance`) VALUES
  (730, 1, 19531, 1, 0, 86, 89, 2, 0),
  (731, 1, 25045, 1, 0, 90, 94, 2, 0),
  (732, 1, 28060, 1, 0, 95, 97, 2, 0),
  (733, 1, 34027, 1, 0, 98, 100, 2, 0),
  (734, 1, 25018, 1, 0, 86, 90, 3, 0),
  (735, 1, 28021, 1, 0, 91, 95, 3, 0),
  (736, 1, 34015, 1, 0, 96, 100, 3, 0),
  (737, 1, 25051, 1024, 0, 90, 94, 2, 0),
  (738, 1, 28066, 1024, 0, 95, 99, 2, 0),
  (739, 1, 34042, 1024, 0, 100, 100, 2, 0),
  (740, 2, 19532, 1, 0, 86, 89, 2, 0),
  (741, 2, 25046, 1, 0, 90, 94, 2, 0),
  (742, 2, 28061, 1, 0, 95, 97, 2, 0),
  (743, 2, 34028, 1, 0, 98, 100, 2, 0),
  (744, 2, 25019, 1, 0, 86, 90, 3, 0),
  (745, 2, 28022, 1, 0, 91, 95, 3, 0),
  (746, 2, 34016, 1, 0, 96, 100, 3, 0),
  (747, 2, 25052, 1024, 0, 90, 94, 2, 0),
  (748, 2, 28067, 1024, 0, 95, 99, 2, 0),
  (749, 2, 34043, 1024, 0, 100, 100, 2, 0),
  (750, 3, 25083, 2, 0, 86, 90, 3, 0),
  (751, 3, 28109, 2, 0, 91, 95, 3, 0),
  (752, 3, 34103, 2, 0, 96, 100, 3, 0),
  (753, 3, 18261, 2, 0, 86, 87, 2, 0),
  (754, 3, 25143, 2, 0, 88, 92, 2, 0),
  (755, 3, 28169, 2, 0, 93, 97, 2, 0),
  (756, 3, 34163, 2, 0, 98, 100, 2, 0),
  (757, 3, 18364, 2, 0, 86, 89, 2, 0),
  (758, 3, 25225, 2, 0, 90, 94, 2, 0),
  (759, 3, 28272, 2, 0, 95, 99, 2, 0);
INSERT INTO `merc_spell_list_entries` (`merc_spell_list_entry_id`,`merc_spell_list_id`,`spell_id`,`spell_type`,`stance_id`,`minlevel`,`maxlevel`,`slot`,`procChance`) VALUES
  (760, 3, 34241, 2, 0, 100, 100, 2, 0),
  (761, 3, 18252, 2, 0, 86, 86, 1, 0),
  (762, 3, 25122, 2, 0, 87, 91, 1, 0),
  (763, 3, 28148, 2, 0, 92, 96, 1, 0),
  (764, 3, 34139, 2, 0, 97, 100, 1, 0),
  (765, 3, 18246, 8, 0, 86, 86, 1, 0),
  (766, 3, 25128, 8, 0, 87, 91, 1, 0),
  (767, 3, 28154, 8, 0, 92, 96, 1, 0),
  (768, 3, 34145, 8, 0, 97, 100, 1, 0),
  (769, 3, 25089, 8, 0, 86, 90, 2, 0),
  (770, 3, 28118, 8, 0, 91, 95, 2, 0),
  (771, 3, 34106, 8, 0, 96, 100, 2, 0),
  (772, 3, 18258, 8, 0, 86, 87, 4, 0),
  (773, 3, 25159, 8, 0, 88, 92, 4, 0),
  (774, 3, 28191, 8, 0, 93, 97, 4, 0),
  (775, 3, 34178, 8, 0, 98, 100, 4, 0),
  (776, 3, 25077, 8, 0, 86, 90, 3, 0),
  (777, 3, 28103, 8, 0, 91, 95, 3, 0),
  (778, 3, 34097, 8, 0, 96, 100, 3, 0),
  (779, 3, 18389, 32768, 0, 86, 88, 2, 0),
  (780, 3, 25071, 32768, 0, 89, 93, 2, 0),
  (781, 3, 28088, 32768, 0, 94, 98, 2, 0),
  (782, 3, 34082, 32768, 0, 99, 100, 2, 0),
  (783, 3, 18306, 32768, 0, 86, 87, 2, 0),
  (784, 3, 25068, 32768, 0, 88, 92, 2, 0),
  (785, 3, 28085, 32768, 0, 93, 97, 2, 0),
  (786, 3, 34079, 32768, 0, 98, 100, 2, 0),
  (787, 3, 25086, 2, 0, 86, 89, 2, 0),
  (788, 3, 25249, 2, 0, 90, 90, 2, 0),
  (789, 3, 28121, 2, 0, 91, 95, 2, 0);
INSERT INTO `merc_spell_list_entries` (`merc_spell_list_entry_id`,`merc_spell_list_id`,`spell_id`,`spell_type`,`stance_id`,`minlevel`,`maxlevel`,`slot`,`procChance`) VALUES
  (790, 3, 34121, 2, 0, 96, 99, 2, 0),
  (791, 3, 34265, 2, 0, 100, 100, 2, 0),
  (792, 4, 25084, 2, 0, 86, 90, 3, 0),
  (793, 4, 28110, 2, 0, 91, 95, 3, 0),
  (794, 4, 34104, 2, 0, 96, 100, 3, 0),
  (795, 4, 18262, 2, 0, 86, 87, 2, 0),
  (796, 4, 25144, 2, 0, 88, 92, 2, 0),
  (797, 4, 28170, 2, 0, 93, 97, 2, 0),
  (798, 4, 34164, 2, 0, 98, 100, 2, 0),
  (799, 4, 18365, 2, 0, 86, 89, 2, 0),
  (800, 4, 25226, 2, 0, 90, 94, 2, 0),
  (801, 4, 28273, 2, 0, 95, 99, 2, 0),
  (802, 4, 34242, 2, 0, 100, 100, 2, 0),
  (803, 4, 18253, 2, 0, 86, 86, 1, 0),
  (804, 4, 25123, 2, 0, 87, 91, 1, 0),
  (805, 4, 28149, 2, 0, 92, 96, 1, 0),
  (806, 4, 34140, 2, 0, 97, 100, 1, 0),
  (807, 4, 18247, 8, 0, 86, 86, 1, 0),
  (808, 4, 25129, 8, 0, 87, 91, 1, 0),
  (809, 4, 28155, 8, 0, 92, 96, 1, 0),
  (810, 4, 34146, 8, 0, 97, 100, 1, 0),
  (811, 4, 25090, 8, 0, 86, 90, 2, 0),
  (812, 4, 28119, 8, 0, 91, 95, 2, 0),
  (813, 4, 34107, 8, 0, 96, 100, 2, 0),
  (814, 4, 18259, 8, 0, 86, 87, 4, 0),
  (815, 4, 25160, 8, 0, 88, 92, 4, 0),
  (816, 4, 28192, 8, 0, 93, 97, 4, 0),
  (817, 4, 34179, 8, 0, 98, 100, 4, 0),
  (818, 4, 25078, 8, 0, 86, 90, 3, 0),
  (819, 4, 28104, 8, 0, 91, 95, 3, 0);
INSERT INTO `merc_spell_list_entries` (`merc_spell_list_entry_id`,`merc_spell_list_id`,`spell_id`,`spell_type`,`stance_id`,`minlevel`,`maxlevel`,`slot`,`procChance`) VALUES
  (820, 4, 34098, 8, 0, 96, 100, 3, 0),
  (821, 4, 18390, 32768, 0, 86, 88, 2, 0),
  (822, 4, 25072, 32768, 0, 89, 93, 2, 0),
  (823, 4, 28089, 32768, 0, 94, 98, 2, 0),
  (824, 4, 34083, 32768, 0, 99, 100, 2, 0),
  (825, 4, 18307, 32768, 0, 86, 87, 2, 0),
  (826, 4, 25069, 32768, 0, 88, 92, 2, 0),
  (827, 4, 28086, 32768, 0, 93, 97, 2, 0),
  (828, 4, 34080, 32768, 0, 98, 100, 2, 0),
  (829, 4, 25087, 2, 0, 86, 89, 2, 0),
  (830, 4, 25250, 2, 0, 90, 90, 2, 0),
  (831, 4, 28122, 2, 0, 91, 95, 2, 0),
  (832, 4, 34122, 2, 0, 96, 99, 2, 0),
  (833, 4, 34266, 2, 0, 100, 100, 2, 0),
  (834, 5, 26097, 1, 0, 86, 90, 1, 0),
  (835, 5, 29195, 1, 0, 91, 95, 1, 0),
  (836, 5, 35251, 1, 0, 96, 100, 1, 0),
  (837, 5, 26142, 1, 0, 90, 94, 3, 0),
  (838, 5, 29243, 1, 0, 95, 99, 3, 0),
  (839, 5, 35299, 1, 0, 100, 100, 3, 0),
  (840, 5, 26124, 1, 0, 88, 92, 3, 0),
  (841, 5, 29225, 1, 0, 93, 97, 3, 0),
  (842, 5, 35281, 1, 0, 98, 100, 3, 0),
  (843, 6, 26098, 1, 0, 86, 90, 1, 0),
  (844, 6, 29196, 1, 0, 91, 95, 1, 0),
  (845, 6, 35252, 1, 0, 96, 100, 1, 0),
  (846, 6, 26143, 1, 0, 90, 94, 3, 0),
  (847, 6, 29244, 1, 0, 95, 99, 3, 0),
  (848, 6, 35300, 1, 0, 100, 100, 3, 0),
  (849, 6, 26125, 1, 0, 88, 92, 3, 0);
INSERT INTO `merc_spell_list_entries` (`merc_spell_list_entry_id`,`merc_spell_list_id`,`spell_id`,`spell_type`,`stance_id`,`minlevel`,`maxlevel`,`slot`,`procChance`) VALUES
  (850, 6, 29226, 1, 0, 93, 97, 3, 0),
  (851, 6, 35282, 1, 0, 98, 100, 3, 0),
  (852, 7, 26523, 1, 0, 86, 90, 1, 0),
  (853, 7, 29648, 1, 0, 91, 95, 1, 0),
  (854, 7, 35738, 1, 0, 96, 100, 1, 0),
  (855, 7, 26546, 1, 0, 86, 90, 2, 0),
  (856, 7, 29669, 1, 0, 91, 95, 2, 0),
  (857, 7, 35755, 1, 0, 96, 100, 2, 0),
  (858, 7, 19629, 1, 0, 86, 88, 1, 0),
  (859, 7, 26656, 1, 0, 89, 93, 1, 0),
  (860, 7, 29781, 1, 0, 94, 98, 1, 0),
  (861, 7, 35833, 1, 0, 99, 100, 1, 0),
  (862, 7, 19653, 1, 0, 86, 89, 2, 0),
  (863, 7, 26671, 1, 0, 90, 94, 2, 0),
  (864, 7, 29796, 1, 0, 95, 99, 2, 0),
  (865, 7, 35848, 1, 0, 100, 100, 2, 0),
  (866, 7, 19561, 1, 0, 86, 89, 3, 0),
  (867, 7, 26665, 1, 0, 90, 94, 3, 0),
  (868, 7, 29790, 1, 0, 95, 99, 3, 0),
  (869, 7, 35842, 1, 0, 100, 100, 3, 0),
  (870, 7, 19696, 1, 0, 86, 88, 3, 0),
  (871, 7, 26644, 1, 0, 89, 93, 3, 0),
  (872, 7, 29769, 1, 0, 94, 98, 3, 0),
  (873, 7, 35821, 1, 0, 99, 100, 3, 0),
  (874, 7, 26543, 1, 0, 86, 90, 1, 0),
  (875, 7, 29666, 1, 0, 91, 95, 1, 0),
  (876, 7, 35752, 1, 0, 96, 100, 1, 0),
  (877, 7, 19599, 1, 0, 86, 87, 1, 0),
  (878, 7, 26586, 1, 0, 88, 92, 1, 0),
  (879, 7, 29713, 1, 0, 93, 97, 1, 0);
INSERT INTO `merc_spell_list_entries` (`merc_spell_list_entry_id`,`merc_spell_list_id`,`spell_id`,`spell_type`,`stance_id`,`minlevel`,`maxlevel`,`slot`,`procChance`) VALUES
  (880, 7, 35791, 1, 0, 98, 100, 1, 0),
  (881, 7, 19614, 1, 0, 86, 87, 1, 0),
  (882, 7, 26589, 1, 0, 88, 92, 1, 0),
  (883, 7, 29716, 1, 0, 93, 97, 1, 0),
  (884, 7, 35797, 1, 0, 98, 100, 1, 0),
  (885, 8, 26524, 1, 0, 86, 90, 1, 0),
  (886, 8, 29649, 1, 0, 91, 95, 1, 0),
  (887, 8, 35739, 1, 0, 96, 100, 1, 0),
  (888, 8, 26547, 1, 0, 86, 90, 2, 0),
  (889, 8, 29670, 1, 0, 91, 95, 2, 0),
  (890, 8, 35756, 1, 0, 96, 100, 2, 0),
  (891, 8, 19630, 1, 0, 86, 88, 1, 0),
  (892, 8, 26657, 1, 0, 89, 93, 1, 0),
  (893, 8, 29782, 1, 0, 94, 98, 1, 0),
  (894, 8, 35834, 1, 0, 99, 100, 1, 0),
  (895, 8, 19654, 1, 0, 86, 89, 2, 0),
  (896, 8, 26672, 1, 0, 90, 94, 2, 0),
  (897, 8, 29797, 1, 0, 95, 99, 2, 0),
  (898, 8, 35849, 1, 0, 100, 100, 2, 0),
  (899, 8, 19562, 1, 0, 86, 89, 3, 0),
  (900, 8, 26666, 1, 0, 90, 94, 3, 0),
  (901, 8, 29791, 1, 0, 95, 99, 3, 0),
  (902, 8, 35843, 1, 0, 100, 100, 3, 0),
  (903, 8, 19697, 1, 0, 86, 88, 3, 0),
  (904, 8, 26645, 1, 0, 89, 93, 3, 0),
  (905, 8, 29770, 1, 0, 94, 98, 3, 0),
  (906, 8, 35822, 1, 0, 99, 100, 3, 0),
  (907, 8, 26544, 1, 0, 86, 90, 1, 0),
  (908, 8, 29667, 1, 0, 91, 95, 1, 0),
  (909, 8, 35753, 1, 0, 96, 100, 1, 0);
INSERT INTO `merc_spell_list_entries` (`merc_spell_list_entry_id`,`merc_spell_list_id`,`spell_id`,`spell_type`,`stance_id`,`minlevel`,`maxlevel`,`slot`,`procChance`) VALUES
  (910, 8, 19600, 1, 0, 86, 87, 1, 0),
  (911, 8, 26587, 1, 0, 88, 92, 1, 0),
  (912, 8, 29714, 1, 0, 93, 97, 1, 0),
  (913, 8, 35792, 1, 0, 98, 100, 1, 0),
  (914, 8, 19615, 1, 0, 86, 87, 1, 0),
  (915, 8, 26590, 1, 0, 88, 92, 1, 0),
  (916, 8, 29717, 1, 0, 93, 97, 1, 0),
  (917, 8, 35798, 1, 0, 98, 100, 1, 0);
INSERT INTO `merc_inventory` (`merc_inventory_id`,`merc_subtype_id`,`item_id`,`min_level`,`max_level`) VALUES
  (42, 6, 51735, 86, 100),
  (43, 7, 51736, 86, 100),
  (44, 8, 51737, 86, 100),
  (45, 9, 51738, 86, 100),
  (46, 10, 51739, 86, 100),
  (47, 6, 51740, 86, 100),
  (48, 7, 51741, 86, 100),
  (49, 8, 51742, 86, 100),
  (50, 9, 51743, 86, 100),
  (51, 10, 51744, 86, 100),
  (52, 6, 51745, 86, 100),
  (53, 7, 51746, 86, 100),
  (54, 8, 51747, 86, 100),
  (55, 9, 51748, 86, 100),
  (56, 10, 51749, 86, 100),
  (57, 6, 51750, 86, 100),
  (58, 7, 51751, 86, 100),
  (59, 8, 51752, 86, 100),
  (60, 9, 51753, 86, 100),
  (61, 10, 51754, 86, 100);
INSERT INTO `merc_inventory` (`merc_inventory_id`,`merc_subtype_id`,`item_id`,`min_level`,`max_level`) VALUES
  (62, 16, 51735, 86, 100),
  (63, 17, 51736, 86, 100),
  (64, 18, 51737, 86, 100),
)L554_40";
  s += R"L554_41(  (65, 19, 51738, 86, 100),
  (66, 20, 51739, 86, 100),
  (67, 16, 51740, 86, 100),
  (68, 17, 51741, 86, 100),
  (69, 18, 51742, 86, 100),
  (70, 19, 51743, 86, 100),
  (71, 20, 51744, 86, 100),
  (72, 16, 51745, 86, 100),
  (73, 17, 51746, 86, 100),
  (74, 18, 51747, 86, 100),
  (75, 19, 51748, 86, 100),
  (76, 20, 51749, 86, 100),
  (77, 16, 51750, 86, 100),
  (78, 17, 51751, 86, 100),
  (79, 18, 51752, 86, 100),
  (80, 19, 51753, 86, 100),
  (81, 20, 51754, 86, 100);

-- ============================================================================
-- Post-check: fail closed unless the batch landed exactly as authored.
-- ============================================================================
DROP TEMPORARY TABLE IF EXISTS `_phase4b_latent_v554_verify`;
CREATE TEMPORARY TABLE `_phase4b_latent_v554_verify`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_phase4b_latent_v554_verify` VALUES (((SELECT COUNT(*) FROM zone WHERE id IN (304121400,304121401,304121402,304121403,304122400,304122401,304122402,304122403,304122404,304122405,304123400,304123401,304125400)) = 13
  AND (SELECT COUNT(*) FROM zone WHERE id IN (304121400,304121401,304121402,304121403,304122400,304122401,304122402,304122403,304122404,304122405,304123400,304123401,304125400) AND version IN (31,32)) = 13
  AND (SELECT COUNT(*) FROM zone WHERE id IN (304121400,304121401,304121402,304121403,304122400,304122401,304122402,304122403,304122404,304122405,304123400,304123401,304125400) AND version = 0) = 0
  AND (SELECT COUNT(*) FROM dynamic_zone_templates WHERE id IN (921100,921101,921102,921103,921120,921121,921122,921123,921124,921125,921140,921141,921180)) = 13
  AND (SELECT COUNT(*) FROM npc_types WHERE id IN (304121100,304121101,304121102,304121103,304121120,304121121,304121122,304121123,304121140,304121141,304121142,304121143,304121160,304121161,304121162,304121163,304122100,304122101,304122102,304122103,304122112,304122113,304122114,304122115,304122124,304122125,304122126,304122127,304122136,304122137,304122138,304122139,304122148,304122149,304122150,304122151,304122160,304122161,304122162,304122163,304122172,304122173,304122174,304122175,304122184,304122185,304122186,304122187,304123100,304123101,304123102,304123103,304123104,304123120,304123121,304123122,304123123,304123124,304123125,304125100,304125101,304125102,304125103,304125104,304125105,304125106,304125107,304125108,304125109,304125110,304125111,304125112,304125113,304125114,304125115,304125116,304125117,304125118,304125119,304125120,304125121,304125122,304125123,304125124,304125125,304125126,304125127,304125128,304125129,304125130,304125131,304125132,304125133,304125134,304125135,304125136,304125137,304125138,304125139,304125140,304125141,304125142,304125143,304125144,304125145,304125146,304125147,304125148,304125149,304125150,304125151,304125152,304125153,304125154,304125155,304125156,304125157,304125158,304125159,304125160,304125161,304125162,304125163,304125164,304125170)) = 125
  AND (SELECT COUNT(*) FROM spawngroup WHERE id IN (304121202,304121222,304121242,304121262,304122202,304122214,304122226,304122238,304122250,304122262,304122274,304122286,304123202,304123222,304125202,304125207,304125212,304125217,304125222,304125227,304125232,304125237,304125242,304125247,304125252,304125257,304125262)) = 27
  AND (SELECT COUNT(*) FROM spawn2 WHERE id IN (304121302,304121322,304121342,304121362,304122302,304122314,304122326,304122338,304122350,304122362,304122374,304122386,304123302,304123322,304125302,304125307,304125312,304125317,304125322,304125327,304125332,304125337,304125342,304125347,304125352,304125357,304125362)) = 27
  AND (SELECT COUNT(*) FROM spawn2 WHERE id IN (304121302,304121322,304121342,304121362,304122302,304122314,304122326,304122338,304122350,304122362,304122374,304122386,304123302,304123322,304125302,304125307,304125312,304125317,304125322,304125327,304125332,304125337,304125342,304125347,304125352,304125357,304125362) AND version > 0) = 27
  AND (SELECT COUNT(*) FROM spawn2 WHERE id IN (304121302,304121322,304121342,304121362,304122302,304122314,304122326,304122338,304122350,304122362,304122374,304122386,304123302,304123322,304125302,304125307,304125312,304125317,304125322,304125327,304125332,304125337,304125342,304125347,304125352,304125357,304125362) AND version = 0) = 0
  AND (SELECT COUNT(*) FROM spawnentry WHERE spawngroupID IN (304121202,304121222,304121242,304121262,304122202,304122214,304122226,304122238,304122250,304122262,304122274,304122286,304123202,304123222,304125202,304125207,304125212,304125217,304125222,304125227,304125232,304125237,304125242,304125247,304125252,304125257,304125262)) = 27
  AND (SELECT COUNT(*) FROM loottable WHERE id IN (304121500,304121510,304121520,304121530,304122500,304122501,304122502,304122503,304122504,304122505,304122506,304122507,304123500,304123501,304123502,304125500,304125501,304125502,304125503,304125504,304125505,304125506,304125507,304125508,304125509,304125510,304125511,304125512)) = 28
  AND (SELECT COUNT(*) FROM lootdrop WHERE id IN (304121540,304121541,304121542,304121543,304121554,304121555,304121556,304121557,304121568,304121569,304121570,304121571,304121582,304121583,304121584,304121585,304122600,304122601,304122602,304122603,304122605,304122606,304122607,304122608,304122610,304122611,304122612,304122613,304122615,304122616,304122617,304122618,304122620,304122621,304122622,304122623,304122625,304122626,304122627,304122628,304122630,304122631,304122632,304122633,304122635,304122636,304122637,304122638,304122639,304123600,304123601,304123602,304123603,304123604,304123605,304123606,304123607,304123608,304125600,304125601,304125602,304125603,304125604,304125605,304125606,304125607,304125608,304125609,304125610,304125611,304125612,304125613,304125614,304125615,304125616,304125617,304125618,304125619,304125620,304125621,304125622,304125623,304125624,304125625,304125626,304125627,304125628,304125629,304125630,304125631,304125632,304125633,304125634,304125635,304125636,304125637)) = 96
  AND (SELECT COUNT(*) FROM loottable_entries WHERE loottable_id IN (304121500,304121510,304121520,304121530,304122500,304122501,304122502,304122503,304122504,304122505,304122506,304122507,304123500,304123501,304123502,304125500,304125501,304125502,304125503,304125504,304125505,304125506,304125507,304125508,304125509,304125510,304125511,304125512)) = 96
  AND (SELECT COUNT(*) FROM lootdrop_entries WHERE lootdrop_id IN (304121540,304121541,304121542,304121543,304121554,304121555,304121556,304121557,304121568,304121569,304121570,304121571,304121582,304121583,304121584,304121585,304122600,304122601,304122602,304122603,304122605,304122606,304122607,304122608,304122610,304122611,304122612,304122613,304122615,304122616,304122617,304122618,304122620,304122621,304122622,304122623,304122625,304122626,304122627,304122628,304122630,304122631,304122632,304122633,304122635,304122636,304122637,304122638,304122639,304123600,304123601,304123602,304123603,304123604,304123605,304123606,304123607,304123608,304125600,304125601,304125602,304125603,304125604,304125605,304125606,304125607,304125608,304125609,304125610,304125611,304125612,304125613,304125614,304125615,304125616,304125617,304125618,304125619,304125620,304125621,304125622,304125623,304125624,304125625,304125626,304125627,304125628,304125629,304125630,304125631,304125632,304125633,304125634,304125635,304125636,304125637)) = 706
  AND (SELECT COUNT(*) FROM tasks WHERE id IN (3040474,3040475,3040476)) = 3
  AND (SELECT COUNT(*) FROM tasks WHERE id IN (3040474,3040475,3040476) AND enabled <> 0) = 0
  AND (SELECT COUNT(*) FROM task_activities WHERE taskid IN (3040474,3040475,3040476)) = 47
  AND (SELECT COUNT(*) FROM reward_sets WHERE reward_set_id IN (3040474,3040475,3040476)) = 3
  AND (SELECT COUNT(*) FROM reward_sets WHERE reward_set_id IN (3040474,3040475,3040476) AND enabled <> 0) = 0
  AND (SELECT COUNT(*) FROM reward_sources WHERE reward_set_id IN (3040474,3040475,3040476)) = 3
  AND (SELECT COUNT(*) FROM reward_sources WHERE reward_set_id IN (3040474,3040475,3040476) AND enabled <> 0) = 0
  AND (SELECT COUNT(*) FROM reward_options WHERE reward_set_id IN (3040474,3040475,3040476)) = 3
  AND (SELECT COUNT(*) FROM reward_options WHERE reward_set_id IN (3040474,3040475,3040476) AND enabled <> 0) = 0
  AND (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304047401,304047402,304047403,304047501,304047502,304047503,304047601,304047602,304047603)) = 9
  AND (SELECT COUNT(*) FROM rewards WHERE reward_id IN (304047401,304047402,304047403,304047501,304047502,304047503,304047601,304047602,304047603) AND enabled <> 0) = 0
  AND (SELECT COUNT(*) FROM reward_option_entries WHERE reward_set_id IN (3040474,3040475,3040476)) = 9
  AND (SELECT COUNT(*) FROM merc_stats WHERE `merc_npc_type_id` BETWEEN 1 AND 40 AND `clientlevel` BETWEEN 86 AND 100) = 600
  AND (SELECT COUNT(*) FROM merc_spell_list_entries WHERE `merc_spell_list_entry_id` IN (730,731,732,733,734,735,736,737,738,739,740,741,742,743,744,745,746,747,748,749,750,751,752,753,754,755,756,757,758,759,760,761,762,763,764,765,766,767,768,769,770,771,772,773,774,775,776,777,778,779,780,781,782,783,784,785,786,787,788,789,790,791,792,793,794,795,796,797,798,799,800,801,802,803,804,805,806,807,808,809,810,811,812,813,814,815,816,817,818,819,820,821,822,823,824,825,826,827,828,829,830,831,832,833,834,835,836,837,838,839,840,841,842,843,844,845,846,847,848,849,850,851,852,853,854,855,856,857,858,859,860,861,862,863,864,865,866,867,868,869,870,871,872,873,874,875,876,877,878,879,880,881,882,883,884,885,886,887,888,889,890,891,892,893,894,895,896,897,898,899,900,901,902,903,904,905,906,907,908,909,910,911,912,913,914,915,916,917)) = 188
  AND (SELECT COUNT(*) FROM merc_inventory WHERE `merc_inventory_id` IN (42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81)) = 40
  AND (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name IN ('rof_tier_one_raid_victories','rof_tier_two_raid_events','rof_tier_two_raid_victories','rof_tier_three_raid_events','rof_tier_three_raid_victories','rof_corrupted_tov_raid_events','rof_corrupted_tov_raid_victories')) = 7
  AND (SELECT COUNT(*) FROM `rof_tier_one_raid_victories`) = 0
  AND (SELECT COUNT(*) FROM `rof_tier_two_raid_events`) = 0
  AND (SELECT COUNT(*) FROM `rof_tier_two_raid_victories`) = 0
  AND (SELECT COUNT(*) FROM `rof_tier_three_raid_events`) = 0
  AND (SELECT COUNT(*) FROM `rof_tier_three_raid_victories`) = 0
  AND (SELECT COUNT(*) FROM `rof_corrupted_tov_raid_events`) = 0
  AND (SELECT COUNT(*) FROM `rof_corrupted_tov_raid_victories`) = 0
  AND (SELECT COUNT(*) FROM tasks WHERE title IN ('The Halfling Trail','We Have to Go Deeper','Escape From the Prison of Xorbb')) = 3));
DROP TEMPORARY TABLE `_phase4b_latent_v554_verify`;

-- ---------- latent registry (table created by v553) ----------
INSERT INTO `nms_latent_content`
)L554_41";
  s += R"L554_42(  (`area`,`source_tag`,`manifest_version`,`state`,`imported_at`,`notes`)
VALUES
  ('rof2_raids_merc_xorbb',
   'nightstalker6669/EQEmu-Database peq-rof2-2026-12-04..12-05 raids + mercenary 86-100 + xorbb partisan',
   554,'latent','2026-12-12',
   'Zone versions 31/32 only; tasks/rewards enabled=0; seven raid receipt tables empty; merc 86-100 data inert at cap 85.')
ON DUPLICATE KEY UPDATE
  `source_tag`=VALUES(`source_tag`),
  `manifest_version`=VALUES(`manifest_version`),
  `state`=VALUES(`state`),
  `imported_at`=VALUES(`imported_at`),
  `notes`=VALUES(`notes`);

)L554_42";
  return s;
}();
