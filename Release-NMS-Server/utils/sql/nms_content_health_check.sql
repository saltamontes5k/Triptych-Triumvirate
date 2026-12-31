-- ============================================================================
-- Triptych content health check - verifies the DATA each custom-manifest
-- version is supposed to deliver, without trusting db_version. Coverage is
-- full for v18-v42 plus targeted checks for v50 (the alternate-currency
-- self-heal), v62-v63 (the Fabled season schema), v71 (blessing renames)
-- and v93-v96 (the Nautilus Vault).
--
-- Why this exists: we have now twice found servers whose custom_version was
-- stamped PAST an entry whose content never landed (a half-apply healed by a
-- later resync; a wholesale-skip healed by the v23-25 repairs). The version
-- number is a claim; this file is the audit. Every line prints its own
-- expectation - anything that misses its expected value identifies exactly
-- which payload is absent.
--
-- Expected custom_version on a fully-booted server: 96. A fresh import only
-- reaches that once the first `world` boot applies the outstanding custom
-- migrations (v35-v96). So "96" is correct only after first boot.
--
-- Run (Windows / MariaDB):
--   "C:\Program Files\MariaDB 12.3\bin\mariadb.exe" -u <user> -p <dbname> < nms_content_health_check.sql
-- Or from any mysql/mariadb client: source nms_content_health_check.sql
--
-- Single-DB assumption: this fork runs with `content_database` unset, so all
-- player-schema and content-schema objects live in the one database. If a
-- split deployment ever runs this file, player-schema rows (account, trader,
-- character_illusions, ...) will not exist in the content DB.
--
-- READ-ONLY: SELECT/SHOW only. Safe on any server, any number of times.
-- ============================================================================

-- The literal tracks CUSTOM_BINARY_DATABASE_VERSION in common/version.h: bump BOTH together.
SELECT 'db_version.custom_version (expect 627)' AS what, custom_version AS value FROM db_version LIMIT 1;

-- ---- v18 / v23: Beastlord spell merchant + scrolls -------------------------
SELECT 'v23 bl merchant npc (expect 1)' AS what, COUNT(*) AS value FROM npc_types WHERE id = 1120001300;
SELECT 'v23 bl scrolls (expect 38)' AS what, COUNT(*) AS value FROM merchantlist WHERE merchantid = 1120001300;

-- ---- v18 / v24: merchant spawns --------------------------------------------
SELECT 'v24 spawngroups (expect 2)' AS what, COUNT(*) AS value FROM spawngroup WHERE name IN ('fv_Beastlord_Spell_Merchant','ot_Beastlord_Spell_Merchant');
SELECT 'v24 spawn2 rows (expect 2)' AS what, COUNT(*) AS value FROM spawn2 WHERE spawngroupID IN (SELECT id FROM spawngroup WHERE name IN ('fv_Beastlord_Spell_Merchant','ot_Beastlord_Spell_Merchant'));

-- ---- v18 / v25: data payload ------------------------------------------------
SELECT 'v25 whitelist has aa516 (expect 1)' AS what, COUNT(*) AS value FROM rule_values WHERE rule_name = 'Custom:AA339Whitelist' AND rule_value LIKE '%aa516%';
SELECT 'v25 bl GMs class (expect 34,34)' AS what, GROUP_CONCAT(class) AS value FROM npc_types WHERE id IN (93152, 84202);

-- ---- v19 / v22: factions + rules --------------------------------------------
SELECT 'v19 factions (expect 929,929,929,929)' AS what, GROUP_CONCAT(npc_faction_id) AS value FROM npc_types WHERE id IN (46016,46017,46061,46089);
SELECT 'v19 faction 2000507 (expect 79)' AS what, npc_faction_id AS value FROM npc_types WHERE id = 2000507;
SELECT 'v19 buy cost mod (expect 1.0)' AS what, rule_value AS value FROM rule_values WHERE rule_name = 'Merchant:BuyCostMod';
SELECT 'v19 db_str 15594 fixed (expect 1)' AS what, COUNT(*) AS value FROM db_str WHERE id = 15594 AND type = 4 AND value LIKE '%additional damage%';

-- ---- v20: Sateal in the Bazaar -----------------------------------------------
-- v20 runs a blanket UPDATE on name='Sateal_Deirosap'; the dump carries two such
-- NPCs (151001 and 151200), so the correct count is 2.
SELECT 'v20 sateal titled (expect 2)' AS what, COUNT(*) AS value FROM npc_types WHERE name = 'Sateal_Deirosap' AND lastname = 'Smithing Supplies';

-- ---- v21 / v22: data payload --------------------------------------------------
SELECT 'v22 bazaar cancombat (expect 0,0)' AS what, GROUP_CONCAT(cancombat) AS value FROM zone WHERE short_name = 'bazaar';
SELECT 'v22 bazaar safe_x (expect -134.13 x2)' AS what, GROUP_CONCAT(safe_x) AS value FROM zone WHERE short_name = 'bazaar';
SELECT 'v22 hastened AA (expect 1600,2000)' AS what, GROUP_CONCAT(base1) AS value FROM aa_rank_effects WHERE rank_id IN (12899,12900) AND slot = 1 AND base2 = 57;
SELECT 'v22 aa next_id (expect -1)' AS what, next_id AS value FROM aa_ranks WHERE id = 12900;
SELECT 'v22 quegmor moved (expect -76.12)' AS what, ROUND(z,2) AS value FROM spawn2 WHERE id = 14745;

-- ---- v26: Bazaar armour-glamour NPC -------------------------------------------
SELECT 'v26 glamour npc (expect 1)' AS what, COUNT(*) AS value FROM npc_types WHERE id = 1120001110 AND name = 'Purveyor_of_Armour_Glamour';
SELECT 'v26 glamour spawngroup (expect 1)' AS what, COUNT(*) AS value FROM spawngroup WHERE id = 5003550;
SELECT 'v26 glamour spawn2 (expect 1)' AS what, COUNT(*) AS value FROM spawn2 WHERE id = 2141650;

-- ---- v27: account offline flag -------------------------------------------------
SELECT 'v27 account.offline col (expect 1)' AS what, COUNT(*) AS value FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'account' AND COLUMN_NAME = 'offline';

-- ---- v28: trader offline schema -------------------------------------------------
SELECT 'v28 trader.character_id col (expect 1)' AS what, COUNT(*) AS value FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'trader' AND COLUMN_NAME = 'character_id';
SELECT 'v28 trader.item_unique_id col (expect 1)' AS what, COUNT(*) AS value FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'trader' AND COLUMN_NAME = 'item_unique_id';

-- ---- v29: item_unique_id on inventory / sharedbank -------------------------------
SELECT 'v29 inventory.item_unique_id col (expect 1)' AS what, COUNT(*) AS value FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'inventory' AND COLUMN_NAME = 'item_unique_id';
SELECT 'v29 sharedbank.item_unique_id col (expect 1)' AS what, COUNT(*) AS value FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'sharedbank' AND COLUMN_NAME = 'item_unique_id';

-- ---- v30: parcels item_unique_id + evolve_amount --------------------------------
SELECT 'v30 character_parcels cols (expect 2)' AS what, COUNT(*) AS value FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_parcels' AND COLUMN_NAME IN ('item_unique_id','evolve_amount');

-- ---- v31: inventory_snapshots item_unique_id ------------------------------------
SELECT 'v31 inventory_snapshots.item_unique_id col (expect 1)' AS what, COUNT(*) AS value FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'inventory_snapshots' AND COLUMN_NAME = 'item_unique_id';

-- ---- v32: offline-bazaar tables ---------------------------------------------------
SELECT 'v32 item_unique_id_reservations tbl (expect 1)' AS what, COUNT(*) AS value FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'item_unique_id_reservations';
SELECT 'v32 offline_character_sessions tbl (expect 1)' AS what, COUNT(*) AS value FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'offline_character_sessions';
SELECT 'v32 character_offline_transactions tbl (expect 1)' AS what, COUNT(*) AS value FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_offline_transactions';

-- ---- v33: character_illusions -------------------------------------------------------
SELECT 'v33 character_illusions tbl (expect 1)' AS what, COUNT(*) AS value FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_illusions';

-- ---- v34: npc_types summon_timer_override --------------------------------------------
SELECT 'v34 npc_types.summon_timer_override col (expect 1)' AS what, COUNT(*) AS value FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'npc_types' AND COLUMN_NAME = 'summon_timer_override';

-- ---- v39: #Echo_of_Chardok (Veeshan's Peak key / Cipher essence branch) ---------------
SELECT 'v39 chardok echo npc (expect 1)' AS what, COUNT(*) AS value FROM npc_types WHERE id = 103161;
SELECT 'v39 chardok echo spawn2 (expect 3)' AS what, COUNT(*) AS value FROM spawn2 s JOIN spawnentry e ON e.spawngroupID = s.spawngroupID WHERE e.npcID = 103161 AND s.zone = 'chardok';

-- ---- v40: era zones unlocked through Secrets of Faydwer (per-account gates govern) ----
SELECT 'v40 OoW zones open (expect 24)' AS what, COUNT(DISTINCT short_name) AS value FROM zone WHERE expansion = 8 AND min_status = 0;
SELECT 'v40 eras<=14 still locked at 255 (expect 0)' AS what, COUNT(*) AS value FROM zone WHERE expansion <= 14 AND min_status = 255;

-- ---- v41: Echo of Memory -> Triune of Fate rename --------------------------------------
SELECT 'v41 triune currency (expect Triune of Fate)' AS what, `value` AS value FROM db_str WHERE id = 6 AND type = 17 LIMIT 1;
SELECT 'v41 triune drop rule (expect 150)' AS what, rule_value AS value FROM rule_values WHERE rule_name = 'Custom:TriuneOfFateDropChance' LIMIT 1;

-- ---- v42: Drakkin breath weapons (and similar slot-3 resist damage spells) always stack -
-- The rule is one comma string. Assert every breath-family id 11112-11201 is listed plus
-- the four spore/oil spells v42 scoped -- a truncated or rewritten value fails here.
--
-- The old form of this assertion also demanded id 50011, one of the custom rank-14/15
-- breath clones v42's comment mentions (50009-50014, "from tss_crescent_reach_quests.sql").
-- Those spells do not exist in this tree or in peq.spells_new (0 rows in 50000-50100, and
-- no such SQL file in HEAD), so the assertion was testing a comment rather than the data.
-- v42 itself never ran here either: its check is "rule_value missing 11112", and the base
-- PEQ rule already carried the whole family, so it was skipped by design.
SELECT 'v42 breath family in always-stack (expect 90)' AS what,
       (SELECT COUNT(*) FROM spells_new s
         WHERE s.id BETWEEN 11112 AND 11201
           AND CONCAT(',', (SELECT rule_value FROM rule_values WHERE rule_name = 'Spells:AlwaysStackSpells'), ',')
               LIKE CONCAT('%,', s.id, ',%')) AS value;
SELECT 'v42 spore and oil spells in always-stack (expect 4)' AS what,
       (SELECT COUNT(*) FROM spells_new s
         WHERE s.id IN (7176,7708,8260,11495)
           AND CONCAT(',', (SELECT rule_value FROM rule_values WHERE rule_name = 'Spells:AlwaysStackSpells'), ',')
               LIKE CONCAT('%,', s.id, ',%')) AS value;

-- ---- v50: alternate-currency rows + client strings self-heal -----------------------------
-- The base release-peq.sql import ships only alternate_currency ids 1 and 6 and no db_str
-- names for ids 4/5 or 30-39; v50 restores the upstream PEQ rows. Both halves are asserted
-- so a half-applied migration (rows without names, or names without rows) is caught. The
-- names are what the client's Alt. Currency tab reads; without them Radiant/Ebon crystals
-- render as "db unknown". Regenerate client files with export_client_files after this lands.
SELECT 'v50 alternate_currency 4/5/10-39 (expect 29)' AS what, COUNT(*) AS value FROM alternate_currency WHERE id IN (4,5,10,11,12,13,14,16,17,18,20,21,22,23,24,25,27,28,29,30,31,32,33,34,35,36,37,38,39);
SELECT 'v50 alt-currency strings 4,5,30-39 x17/18 (expect 24)' AS what, COUNT(*) AS value FROM db_str WHERE type IN (17,18) AND id IN (4,5,30,31,32,33,34,35,36,37,38,39);
SELECT 'v50 radiant crystal name (expect Radiant Crystal)' AS what, `value` AS value FROM db_str WHERE id = 4 AND type = 17 LIMIT 1;
SELECT 'v50 ebon crystal name (expect Ebon Crystal)' AS what, `value` AS value FROM db_str WHERE id = 5 AND type = 17 LIMIT 1;

-- ---- v62/v63: Fabled season ----------------------------------------------------------
-- v62 creates fabled_npcs (content schema); the 472-row roster is seeded by hand from
-- utils/sql/fabled_roster_seed.sql (NOT part of the migration), so the row count is only
-- correct after that seed is applied. v63 creates fabled_season and its single id=1 row.
SELECT 'v62 fabled_npcs tbl (expect 1)' AS what, COUNT(*) AS value FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'fabled_npcs';
SELECT 'v62 fabled roster seeded (expect 472)' AS what, COUNT(*) AS value FROM fabled_npcs;
SELECT 'v62 fabled roster enabled (expect 472)' AS what, COUNT(*) AS value FROM fabled_npcs WHERE enabled = 1;
SELECT 'v63 fabled_season tbl (expect 1)' AS what, COUNT(*) AS value FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'fabled_season';
SELECT 'v63 fabled_season row 1 (expect 1)' AS what, COUNT(*) AS value FROM fabled_season WHERE id = 1;
SELECT 'v63 fabled_season inactive (expect 0)' AS what, active AS value FROM fabled_season WHERE id = 1;

-- ---- v71: bazaar "Echo of X" blessings renamed to "Triune of X" --------------------------
SELECT 'v71 triune blessings renamed (expect 9)' AS what, COUNT(*) AS value FROM spells_new WHERE id IN (17779,36856,43002,43003,43004,43005,43006,43007,43008) AND `name` LIKE 'Triune of %';

-- ---- v93: Nautilus Vault player table ------------------------------------------------
SELECT 'v93 character_nms_vault (expect 1)' AS what, COUNT(*) AS value
  FROM information_schema.tables WHERE table_schema = DATABASE() AND table_name = 'character_nms_vault';
SELECT 'v93 vault primary key named cols (expect 3)' AS what, COUNT(*) AS value
  FROM information_schema.statistics
  WHERE table_schema = DATABASE() AND table_name = 'character_nms_vault'
    AND index_name = 'PRIMARY'
    AND column_name IN ('character_id', 'slot', 'bag_slot');
SELECT 'v93 vault primary key total cols (expect 3)' AS what, COUNT(*) AS value
  FROM information_schema.statistics
  WHERE table_schema = DATABASE() AND table_name = 'character_nms_vault'
    AND index_name = 'PRIMARY';
SELECT 'v93 vault unique indexes (expect 1)' AS what, COUNT(DISTINCT index_name) AS value
  FROM information_schema.statistics
  WHERE table_schema = DATABASE() AND table_name = 'character_nms_vault'
    AND non_unique = 0;

-- ---- v94: vault per-instance item state -----------------------------------------------
-- Without these six columns a vault round trip silently returned a different item than the
-- one deposited (attunement, ornamentation and custom_data were dropped), and every vault
-- SELECT/REPLACE references them - EnsureTables keeps the vault disabled until they exist.
SELECT 'v94 vault instance columns (expect 6)' AS what, COUNT(*) AS value
  FROM information_schema.columns
  WHERE table_schema = DATABASE() AND table_name = 'character_nms_vault'
    AND column_name IN ('instnodrop', 'custom_data', 'ornament_icon',
                        'ornament_idfile', 'ornament_hero_model', 'guid');

-- ---- v95: Nautilus Vault inventory key ----------------------------------------------------
-- Identity is items.id 9011009. Runtime matching is id >= 9011009 AND id % 1000000 = 11009,
-- so stock 11013 (Boots of Quickness) is never the vault key. norent must be nonzero (1):
-- NoRent == 0 is deleted after a long camp.
SELECT 'v95 vault item (expect 1)' AS what, COUNT(*) AS value
  FROM items WHERE id = 9011009 AND Name = 'Nautilus Vault';
SELECT 'v95 vault norent (expect 1)' AS what, norent AS value
  FROM items WHERE id = 9011009;
SELECT 'v95 vault nodrop (expect 0)' AS what, nodrop AS value
  FROM items WHERE id = 9011009;
SELECT 'v95 vault key contract (expect 1)' AS what, COUNT(*) AS value
  FROM items WHERE id = 9011009 AND itemclass = 0 AND itemtype = 33 AND bagslots = 0
    AND bagtype = 0 AND book = 0 AND slots = 0 AND nodrop = 0 AND norent = 1
    AND notransfer = 1 AND fvnodrop = 1 AND attuneable = 0 AND loregroup = -1
    AND clicktype = 1 AND clickeffect = 1 AND clickname = 'Open Nautilus Vault'
    AND casttime = 0 AND maxcharges = -1;

-- ---- v96: NautilusVault rule on ----------------------------------------------------------
SELECT 'v96 Custom:NautilusVault rule (expect 1)' AS what, COUNT(*) AS value
  FROM rule_values WHERE rule_name = 'Custom:NautilusVault' AND rule_value IN ('true', '1');

-- ---- v402: dedicated Vault Merchant template -----------------------------------------------
-- The vault merchant clone (zone/nms_vault.cpp) picks this row by name; it must exist,
-- be merchant-stocked from Dorinan's list, parcel-capable, and born protected
-- (8-ability immunity string + untargetable). The real Loremaster_Dorinan (115015)
-- must stay untouched: the live Thurgadina spell banker keeps no immunities.
SELECT 'v402 vault merchant template (expect 1)' AS what, COUNT(*) AS value
  FROM npc_types WHERE id = 1120002610 AND name = 'Vault Merchant'
    AND merchant_id = 115015 AND is_parcel_merchant = 1 AND untargetable = 1;
SELECT 'v402 vault merchant immunity string (expect 1)' AS what, COUNT(*) AS value
  FROM npc_types WHERE id = 1120002610
    AND special_abilities = '19,1^20,1^24,1^25,1^35,1^47,1^48,1^57,1';
SELECT 'v402 Dorinan still unprotected (expect 1)' AS what, COUNT(*) AS value
  FROM npc_types WHERE id = 115015 AND name = 'Loremaster_Dorinan'
    AND merchant_id = 115015 AND untargetable = 0
    AND (special_abilities = '' OR special_abilities IS NULL);

-- ---- v422: AA rank tail (nine missing terminal ranks) ---------------------------------
SELECT 'v422 aa ranks present (expect 9)' AS what,
       COUNT(*) AS value FROM aa_ranks
 WHERE id IN (13298,13303,8441,13314,13282,8431,10771,14263,13319);
SELECT 'v422 aa rank effects (expect 23)' AS what,
       COUNT(*) AS value FROM aa_rank_effects
 WHERE rank_id IN (13298,13303,8441,13314,13282,8431,10771,14263,13319);
SELECT 'v422 ranks at our cap (expect 9)' AS what,
       COUNT(*) AS value FROM aa_ranks
 WHERE id IN (13298,13303,8441,13314,13282,8431,10771,14263,13319)
   AND level_req = 85 AND expansion = 16;

-- ---- v423: spell id columns widened past the smallint ceiling -------------------------
SELECT 'v423 character_buffs.spell_id (expect int(11))' AS what,
       COLUMN_TYPE AS value FROM information_schema.COLUMNS
 WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'character_buffs' AND COLUMN_NAME = 'spell_id';
SELECT 'v423 narrow spell id columns left (expect 0)' AS what,
       COUNT(*) AS value FROM information_schema.COLUMNS
 WHERE TABLE_SCHEMA = DATABASE()
   AND ((TABLE_NAME='blocked_spells' AND COLUMN_NAME='spellid')
     OR (TABLE_NAME='character_memmed_spells' AND COLUMN_NAME='spell_id')
     OR (TABLE_NAME='character_spells' AND COLUMN_NAME='spell_id')
     OR (TABLE_NAME='ldon_trap_templates' AND COLUMN_NAME='spell_id')
     OR (TABLE_NAME='npc_spells_entries' AND COLUMN_NAME='spellid'))
   AND DATA_TYPE IN ('smallint','mediumint','tinyint');

-- ---- v424: tutorial zone unlocked (last v40 straggler) --------------------------------
SELECT 'v424 tutoriala unlocked (expect 0)' AS what,
       COUNT(*) AS value FROM zone WHERE zoneidnumber = 188 AND min_status = 255;

-- ---- v425: baking rock salt correction (16 rows off Clockwork Observer Boots) ---------
SELECT 'v425 rock salt entries (expect 16)' AS what,
       COUNT(*) AS value FROM tradeskill_recipe_entries
 WHERE item_id = 75856 AND id IN (12394,12437,13396,13422,13431,13456,13464,13487,13503,13521,13530,13578,13701,13732,15147,15164);
SELECT 'v425 boot entries left (expect 0)' AS what,
       COUNT(*) AS value FROM tradeskill_recipe_entries
 WHERE item_id = 65445 AND id IN (12394,12437,13396,13422,13431,13456,13464,13487,13503,13521,13530,13578,13701,13732,15147,15164);

-- ---- v426/v427: spirit shroud catalogue (Imp Wizard + captured forms) ----------------
SELECT 'v426 imp wizard template (expect 1)' AS what,
       COUNT(*) AS value FROM spirit_shroud_templates WHERE id = 20105;
SELECT 'v426 imp wizard links (expect 7)' AS what,
       COUNT(*) AS value FROM spirit_shroud_abilities WHERE template_id = 20105 AND rank_id BETWEEN 48000 AND 48006;
SELECT 'v426 imp wizard aa ranks (expect 7)' AS what,
       COUNT(*) AS value FROM aa_ranks WHERE id BETWEEN 48000 AND 48006;
-- Counts track the latest catalogue migration: v437 (hallucination forms), v439 (ladder
-- backport) and v440 (ladder stats) each grow the catalogue, so 476 / 164 -- the v427-era
-- numbers -- began failing the moment v437 landed. These are bumped to the current state and
-- any migration that adds forms or links must bump them again.
-- The enabled/disabled split is the sharper check: an import that lands entirely disabled
-- passes a total-count test while being invisible to players.
SELECT 'v440 shroud templates total (expect 496)' AS what,
       COUNT(*) AS value FROM spirit_shroud_templates;
SELECT 'v440 shroud templates enabled,disabled (expect 468,28)' AS what,
       CONCAT(SUM(`enabled` = 1), ',', SUM(`enabled` = 0)) AS value FROM spirit_shroud_templates;
SELECT 'v427 catalogue aa ranks (expect 59)' AS what,
       COUNT(*) AS value FROM aa_ranks WHERE id BETWEEN 48100 AND 48158;
SELECT 'v440 catalogue links (expect 35130)' AS what,
       COUNT(*) AS value FROM spirit_shroud_abilities WHERE template_id <> 20105;
SELECT 'v440 catalogue forms with links (expect 468)' AS what,
       COUNT(DISTINCT template_id) AS value FROM spirit_shroud_abilities;

-- ---- v429: four reconstruction tradeskill packages (220 recipes) ---------------------
SELECT 'v429 imported recipes (expect 220)' AS what,
       COUNT(*) AS value FROM tradeskill_recipe WHERE id BETWEEN 9000001 AND 9000220;
SELECT 'v429 imported entries (expect 1056)' AS what,
       COUNT(*) AS value FROM tradeskill_recipe_entries WHERE recipe_id BETWEEN 9000001 AND 9000220;

-- ---- v445: AA rows attached to ranks that do not exist (orphan cleanup) ---------------
-- Both tables are loaded whole at boot, so an orphan row is inert debris that also hides a
-- pruned-rank gap. v445 removed 60 prereq rows and 1 effect row; these keep them gone.
SELECT 'v445 AA orphan prereq rows (expect 0)' AS what,
       COUNT(*) AS value FROM aa_rank_prereqs p LEFT JOIN aa_ranks r ON r.id = p.rank_id WHERE r.id IS NULL;
SELECT 'v445 AA orphan effect rows (expect 0)' AS what,
       COUNT(*) AS value FROM aa_rank_effects e LEFT JOIN aa_ranks r ON r.id = e.rank_id WHERE r.id IS NULL;

-- ---- v448: blind immunity for raid targets and the curated list ----------------------
-- Token 58,1 (SpecialAbility::BlindImmunity) on every raid_target = 1 row at level >= 45
-- outside the SoD band 478700-478749 plus the 78 raid_target = 0 curated-list rows;
-- 14,1 / 17,1 fill the list's charm/fear gaps. Manifest sentinels: 73057, 214083, 39159.
SELECT 'v448 blind-immune raid population (expect 3108)' AS what,
       COUNT(*) AS value
  FROM npc_types
 WHERE level >= 45 AND id NOT BETWEEN 478700 AND 478749
   AND (raid_target = 1 OR id IN (124010,208074,209026,162177,162244,212023,113457,113562,71072,200055,223142,126160,126373,72003,223166,702065,124071,216048,216094,124011,129003,39159,113118,754259,218058,218127,158014,158010,158015,158012,176088,124037,72090,72000,108040,108512,1500000501,406150,162065,162227,71065,96073,96089,217054,217076,218042,218130,128045,128132,128143,491260,72004,86014,86170,452121,1120002003,71021,124105,163057,163075,163097,163156,163231,205091,293214,108043,108517,1500000502,128093,128293,1520000004,300066,216043,76007,151255,186107,223167,227331,2000552,179141,179158,179180,179037,179152,179154,87151,212014,124072,158013,71075,117073,114583,128089,128095,446090,446214,154138,154145,154161,128041,128241,446211,113215,754229,120084,216041,124077,124076,73057,1120002001,124020,124008,159690,159691,124103,124074,220006,220015,32040,1120001072,124017,114106,114586,114618,76011,186111,1120000800,1120000801,206046,206074,308010,309061,306019,304017,307007,128054,128120,128145,251901,305004,351118,421098,218050,218053,128090,128259,1520000001,108047,108513,1500000503,71057,103056,284067,218096,108048,108510,452150,1500000506,64001,293113,293212,291111,291115,291117,291102,103080,103218,212061,71059,300043,300103,223201,103055,214052,214109,223168,725041,214113,212026,212063,176002,211074,207001,223076,124075,201074,201500,94009,94142,452108,1120002004,179032,179157,108050,108509,1500000504,71076,284074,284097,212025,421097,725038,120005,294343,294577,71012,218019,91093,452133,1120002005,214026,214108,223077,1520001313,218038,124104,204065,221008,223075,72002,711088,158008,158016,158125,158011,164078,128043,128243,446210,89154,89181,89196,452079,1120002002,218045,218131,128092,128292,1520000003,127001,127098,202377,298014,298055,158009,214083,214110,214111,214116,214117,214118,214129,223078,223164,1520001314,112025,102112,102126,102134,105182,1120001070,1120001071,128091,128291,1520000002,343094,292068,292069,294595,124155,128042,128242,446213,273736,284092,119112,206067,206068,215056,162190,212055,108053,108511,1500000505,755060,128044,128244,446212,123115,124073,284080))
   AND CONCAT('^', COALESCE(special_abilities,''), '^') REGEXP '(^|\\^)58,1\\^';
SELECT 'v448 in-scope rows still blindable (expect 0)' AS what,
       COUNT(*) AS value
  FROM npc_types
 WHERE level >= 45 AND id NOT BETWEEN 478700 AND 478749
   AND (raid_target = 1 OR id IN (124010,208074,209026,162177,162244,212023,113457,113562,71072,200055,223142,126160,126373,72003,223166,702065,124071,216048,216094,124011,129003,39159,113118,754259,218058,218127,158014,158010,158015,158012,176088,124037,72090,72000,108040,108512,1500000501,406150,162065,162227,71065,96073,96089,217054,217076,218042,218130,128045,128132,128143,491260,72004,86014,86170,452121,1120002003,71021,124105,163057,163075,163097,163156,163231,205091,293214,108043,108517,1500000502,128093,128293,1520000004,300066,216043,76007,151255,186107,223167,227331,2000552,179141,179158,179180,179037,179152,179154,87151,212014,124072,158013,71075,117073,114583,128089,128095,446090,446214,154138,154145,154161,128041,128241,446211,113215,754229,120084,216041,124077,124076,73057,1120002001,124020,124008,159690,159691,124103,124074,220006,220015,32040,1120001072,124017,114106,114586,114618,76011,186111,1120000800,1120000801,206046,206074,308010,309061,306019,304017,307007,128054,128120,128145,251901,305004,351118,421098,218050,218053,128090,128259,1520000001,108047,108513,1500000503,71057,103056,284067,218096,108048,108510,452150,1500000506,64001,293113,293212,291111,291115,291117,291102,103080,103218,212061,71059,300043,300103,223201,103055,214052,214109,223168,725041,214113,212026,212063,176002,211074,207001,223076,124075,201074,201500,94009,94142,452108,1120002004,179032,179157,108050,108509,1500000504,71076,284074,284097,212025,421097,725038,120005,294343,294577,71012,218019,91093,452133,1120002005,214026,214108,223077,1520001313,218038,124104,204065,221008,223075,72002,711088,158008,158016,158125,158011,164078,128043,128243,446210,89154,89181,89196,452079,1120002002,218045,218131,128092,128292,1520000003,127001,127098,202377,298014,298055,158009,214083,214110,214111,214116,214117,214118,214129,223078,223164,1520001314,112025,102112,102126,102134,105182,1120001070,1120001071,128091,128291,1520000002,343094,292068,292069,294595,124155,128042,128242,446213,273736,284092,119112,206067,206068,215056,162190,212055,108053,108511,1500000505,755060,128044,128244,446212,123115,124073,284080))
   AND CONCAT('^', COALESCE(special_abilities,''), '^') NOT REGEXP '(^|\\^)58,1\\^';
SELECT 'v448 list blind-immune (expect 291)' AS what,
       COUNT(*) AS value
  FROM npc_types
 WHERE id IN (124010,208074,209026,162177,162244,212023,113457,113562,71072,200055,223142,126160,126373,72003,223166,702065,124071,216048,216094,124011,129003,39159,113118,754259,218058,218127,158014,158010,158015,158012,176088,124037,72090,72000,108040,108512,1500000501,406150,162065,162227,71065,96073,96089,217054,217076,218042,218130,128045,128132,128143,491260,72004,86014,86170,452121,1120002003,71021,124105,163057,163075,163097,163156,163231,205091,293214,108043,108517,1500000502,128093,128293,1520000004,300066,216043,76007,151255,186107,223167,227331,2000552,179141,179158,179180,179037,179152,179154,87151,212014,124072,158013,71075,117073,114583,128089,128095,446090,446214,154138,154145,154161,128041,128241,446211,113215,754229,120084,216041,124077,124076,73057,1120002001,124020,124008,159690,159691,124103,124074,220006,220015,32040,1120001072,124017,114106,114586,114618,76011,186111,1120000800,1120000801,206046,206074,308010,309061,306019,304017,307007,128054,128120,128145,251901,305004,351118,421098,218050,218053,128090,128259,1520000001,108047,108513,1500000503,71057,103056,284067,218096,108048,108510,452150,1500000506,64001,293113,293212,291111,291115,291117,291102,103080,103218,212061,71059,300043,300103,223201,103055,214052,214109,223168,725041,214113,212026,212063,176002,211074,207001,223076,124075,201074,201500,94009,94142,452108,1120002004,179032,179157,108050,108509,1500000504,71076,284074,284097,212025,421097,725038,120005,294343,294577,71012,218019,91093,452133,1120002005,214026,214108,223077,1520001313,218038,124104,204065,221008,223075,72002,711088,158008,158016,158125,158011,164078,128043,128243,446210,89154,89181,89196,452079,1120002002,218045,218131,128092,128292,1520000003,127001,127098,202377,298014,298055,158009,214083,214110,214111,214116,214117,214118,214129,223078,223164,1520001314,112025,102112,102126,102134,105182,1120001070,1120001071,128091,128291,1520000002,343094,292068,292069,294595,124155,128042,128242,446213,273736,284092,119112,206067,206068,215056,162190,212055,108053,108511,1500000505,755060,128044,128244,446212,123115,124073,284080)
   AND CONCAT('^', COALESCE(special_abilities,''), '^') REGEXP '(^|\\^)58,1\\^';
SELECT 'v448 list charm-immune (expect 291)' AS what,
       COUNT(*) AS value
  FROM npc_types
 WHERE id IN (124010,208074,209026,162177,162244,212023,113457,113562,71072,200055,223142,126160,126373,72003,223166,702065,124071,216048,216094,124011,129003,39159,113118,754259,218058,218127,158014,158010,158015,158012,176088,124037,72090,72000,108040,108512,1500000501,406150,162065,162227,71065,96073,96089,217054,217076,218042,218130,128045,128132,128143,491260,72004,86014,86170,452121,1120002003,71021,124105,163057,163075,163097,163156,163231,205091,293214,108043,108517,1500000502,128093,128293,1520000004,300066,216043,76007,151255,186107,223167,227331,2000552,179141,179158,179180,179037,179152,179154,87151,212014,124072,158013,71075,117073,114583,128089,128095,446090,446214,154138,154145,154161,128041,128241,446211,113215,754229,120084,216041,124077,124076,73057,1120002001,124020,124008,159690,159691,124103,124074,220006,220015,32040,1120001072,124017,114106,114586,114618,76011,186111,1120000800,1120000801,206046,206074,308010,309061,306019,304017,307007,128054,128120,128145,251901,305004,351118,421098,218050,218053,128090,128259,1520000001,108047,108513,1500000503,71057,103056,284067,218096,108048,108510,452150,1500000506,64001,293113,293212,291111,291115,291117,291102,103080,103218,212061,71059,300043,300103,223201,103055,214052,214109,223168,725041,214113,212026,212063,176002,211074,207001,223076,124075,201074,201500,94009,94142,452108,1120002004,179032,179157,108050,108509,1500000504,71076,284074,284097,212025,421097,725038,120005,294343,294577,71012,218019,91093,452133,1120002005,214026,214108,223077,1520001313,218038,124104,204065,221008,223075,72002,711088,158008,158016,158125,158011,164078,128043,128243,446210,89154,89181,89196,452079,1120002002,218045,218131,128092,128292,1520000003,127001,127098,202377,298014,298055,158009,214083,214110,214111,214116,214117,214118,214129,223078,223164,1520001314,112025,102112,102126,102134,105182,1120001070,1120001071,128091,128291,1520000002,343094,292068,292069,294595,124155,128042,128242,446213,273736,284092,119112,206067,206068,215056,162190,212055,108053,108511,1500000505,755060,128044,128244,446212,123115,124073,284080)
   AND CONCAT('^', COALESCE(special_abilities,''), '^') REGEXP '(^|\\^)14,1\\^';
SELECT 'v448 list fear-immune (expect 291)' AS what,
       COUNT(*) AS value
  FROM npc_types
 WHERE id IN (124010,208074,209026,162177,162244,212023,113457,113562,71072,200055,223142,126160,126373,72003,223166,702065,124071,216048,216094,124011,129003,39159,113118,754259,218058,218127,158014,158010,158015,158012,176088,124037,72090,72000,108040,108512,1500000501,406150,162065,162227,71065,96073,96089,217054,217076,218042,218130,128045,128132,128143,491260,72004,86014,86170,452121,1120002003,71021,124105,163057,163075,163097,163156,163231,205091,293214,108043,108517,1500000502,128093,128293,1520000004,300066,216043,76007,151255,186107,223167,227331,2000552,179141,179158,179180,179037,179152,179154,87151,212014,124072,158013,71075,117073,114583,128089,128095,446090,446214,154138,154145,154161,128041,128241,446211,113215,754229,120084,216041,124077,124076,73057,1120002001,124020,124008,159690,159691,124103,124074,220006,220015,32040,1120001072,124017,114106,114586,114618,76011,186111,1120000800,1120000801,206046,206074,308010,309061,306019,304017,307007,128054,128120,128145,251901,305004,351118,421098,218050,218053,128090,128259,1520000001,108047,108513,1500000503,71057,103056,284067,218096,108048,108510,452150,1500000506,64001,293113,293212,291111,291115,291117,291102,103080,103218,212061,71059,300043,300103,223201,103055,214052,214109,223168,725041,214113,212026,212063,176002,211074,207001,223076,124075,201074,201500,94009,94142,452108,1120002004,179032,179157,108050,108509,1500000504,71076,284074,284097,212025,421097,725038,120005,294343,294577,71012,218019,91093,452133,1120002005,214026,214108,223077,1520001313,218038,124104,204065,221008,223075,72002,711088,158008,158016,158125,158011,164078,128043,128243,446210,89154,89181,89196,452079,1120002002,218045,218131,128092,128292,1520000003,127001,127098,202377,298014,298055,158009,214083,214110,214111,214116,214117,214118,214129,223078,223164,1520001314,112025,102112,102126,102134,105182,1120001070,1120001071,128091,128291,1520000002,343094,292068,292069,294595,124155,128042,128242,446213,273736,284092,119112,206067,206068,215056,162190,212055,108053,108511,1500000505,755060,128044,128244,446212,123115,124073,284080)
   AND CONCAT('^', COALESCE(special_abilities,''), '^') REGEXP '(^|\\^)17,1\\^';

-- v476 dual-charm pets: absolute cap, both bag items, all six merchantlist rows,
-- and the two world-boot-injected rule rows
SELECT 'v476 AbsolutePetLimit (expect 15)' AS what, rule_value AS value FROM rule_values WHERE rule_name = 'Custom:AbsolutePetLimit' AND ruleset_id = 1;
SELECT 'v476 dual satchels present (expect 2)' AS what, COUNT(*) AS value FROM items WHERE id IN (899989, 899990) AND name LIKE '%Dual Syncrosatchel%';
SELECT 'v476+479 dual satchel merchant rows (expect 12)' AS what, COUNT(*) AS value FROM merchantlist WHERE item IN (899989, 899990);
SELECT 'v476 dual-charm rules injected (expect 2)' AS what, COUNT(*) AS value FROM rule_values WHERE rule_name IN ('Custom:BardDualCharmPets', 'Custom:EnchanterTwoPets');
SELECT 'v479 dual satchel slots (expect 2)' AS what, COUNT(*) AS value FROM items WHERE id IN (899989, 899990) AND bagslots = 8;


-- v484-v488 GoD fixes (2026-11-22). Run after a world boot applies the migrations.
SELECT 'v484 Bury/Strike stun, not FD (expect 2)' AS what, COUNT(*) AS value
  FROM spells_new WHERE id IN (5001, 5010) AND effectid2 = 21 AND effect_base_value2 = 1000;
SELECT 'v484 Bazu/Murk 350pct (expect 2)' AS what, COUNT(*) AS value
  FROM spells_new WHERE id IN (6457, 6458) AND effect_base_value1 = 350;
SELECT 'v484 Spiritual Possession counters (expect 6)' AS what, COUNT(*) AS value
  FROM spells_new WHERE id = 891 AND effect_base_value7 = 1 AND effect_base_value12 = 1;
SELECT 'v485 task text fixes (expect 4)' AS what,
  (SELECT COUNT(*) FROM tasks WHERE id=15 AND description LIKE '%restored power to the Depleted Clockwork Power Pack%') +
  (SELECT COUNT(*) FROM tasks WHERE id=27 AND description LIKE '%[2,Enter the Purifying Plant and locate Ansharu within.]%') +
  (SELECT COUNT(*) FROM tasks WHERE id=32 AND description LIKE '%Stonespiritist Ekikoa%') +
  (SELECT COUNT(*) FROM tasks WHERE id=33 AND completion_emote LIKE '%made your way through Tipt%') AS value;
SELECT 'v486 Destructive Protection unequippable (expect 12)' AS what, COUNT(*) AS value
  FROM items WHERE id IN (67736,67737,67738,67739,1067736,1067737,1067738,1067739,2067736,2067737,2067738,2067739) AND slots = 0;
SELECT 'v486 Kod''taz see-all NPCs (expect 6)' AS what, COUNT(*) AS value
  FROM npc_types WHERE id IN (293114,293115,293116,293117,293118,293119) AND see_invis = 100 AND see_improved_hide = 1;
SELECT 'v487/v488 task variant turn-ins (expect >120)' AS what, COUNT(*) AS value
  FROM task_activities WHERE item_id_list REGEXP '(^|,)1[0-9]{6}' AND item_id_list REGEXP '(^|,)2[0-9]{6}';


SELECT 'v490 Wrath of the Ikaav no FD (expect 1)' AS what, COUNT(*) AS value
  FROM spells_new WHERE id = 888 AND effectid3 = 254;


SELECT 'v491 GoD base+enchanted heroics (expect 128)' AS what, COUNT(*) AS value
  FROM items i JOIN (SELECT 68810 id UNION ALL SELECT 1068810 UNION ALL SELECT 68811 UNION ALL SELECT 1068811) x
    ON i.id = x.id
 WHERE i.heroic_str > 0 OR i.heroic_sta > 0 OR i.heroic_agi > 0;


SELECT 'v492 GoD guide clicky (expect 1)' AS what, COUNT(*) AS value
  FROM items WHERE id = 9015301 AND clickeffect = 7652;
SELECT 'v493 Kod''taz 16h events (expect 3)' AS what, COUNT(*) AS value
  FROM spawn2 WHERE id IN (264345,45000632,137085) AND respawntime = 57600;
SELECT 'v493 Kod''taz ground spawns all versions (expect 14)' AS what, COUNT(*) AS value
  FROM ground_spawns WHERE zoneid = 293 AND version = -1;
SELECT 'v493 Forlorn Relic Devotees (expect 8 new spawns)' AS what, COUNT(*) AS value
  FROM spawn2 WHERE spawngroupID BETWEEN 39040 AND 39047;


SELECT 'v504 craft hoard table (expect 1)' AS what, COUNT(*) AS value
  FROM information_schema.tables WHERE table_schema = DATABASE() AND table_name = 'character_nms_craft_hoard';
SELECT 'v504 craft hoard primary key named cols (expect 2)' AS what, COUNT(*) AS value
  FROM information_schema.statistics
  WHERE table_schema = DATABASE() AND table_name = 'character_nms_craft_hoard'
    AND index_name = 'PRIMARY'
    AND column_name IN ('character_id', 'item_id');
SELECT 'v504 craft hoard primary key total cols (expect 2)' AS what, COUNT(*) AS value
  FROM information_schema.statistics
  WHERE table_schema = DATABASE() AND table_name = 'character_nms_craft_hoard'
    AND index_name = 'PRIMARY';

SELECT 'v536 tome hoard table (expect 1)' AS what, COUNT(*) AS value
  FROM information_schema.tables WHERE table_schema = DATABASE() AND table_name = 'character_nms_tome_hoard';
SELECT 'v536 tome hoard primary key named cols (expect 2)' AS what, COUNT(*) AS value
  FROM information_schema.statistics
  WHERE table_schema = DATABASE() AND table_name = 'character_nms_tome_hoard'
    AND index_name = 'PRIMARY'
    AND column_name IN ('character_id', 'item_id');
SELECT 'v536 tome hoard primary key total cols (expect 2)' AS what, COUNT(*) AS value
  FROM information_schema.statistics
  WHERE table_schema = DATABASE() AND table_name = 'character_nms_tome_hoard'
    AND index_name = 'PRIMARY';
-- The tier rule is the tunable copy of the compiled default; the eligible id
-- count itself is logged by zone.exe at first tome-hoard use.
SELECT 'v536 TomeHoardTiers (expect Greater,Exalted,Ascendant)' AS what, rule_value AS value
  FROM rule_values
 WHERE rule_name = 'Custom:TomeHoardTiers' AND ruleset_id = 1;
SELECT 'v536 droppable tome items (expect 48)' AS what, COUNT(*) AS value
  FROM items WHERE Name LIKE 'Illegible Tome of % Advancement';

-- v525 NPC appearance-weapon procs (2026-11-28). Compiled default is true;
-- the row is the tunable copy.
SELECT 'v525 NPCWeaponModelProcs (expect true)' AS what, rule_value AS value
  FROM rule_values
 WHERE rule_name = 'Custom:NPCWeaponModelProcs' AND ruleset_id = 1;

SELECT 'v507 Abu-Kar container slots 50/75/100 (expect 9)' AS what, COUNT(*) AS value
  FROM items WHERE (id IN (11703, 40900, 40901) AND bagslots = 50)
             OR (id IN (1011703, 1040900, 1040901) AND bagslots = 75)
             OR (id IN (2011703, 2040900, 2040901) AND bagslots = 100);

-- ---------------------------------------------------------------------------
-- Upstream content port batches (2026-12-12, v545-v551)
-- Twin batches: utils/sql/20261212_*; receipts in utils/sql/receipts/.
-- ---------------------------------------------------------------------------
SELECT 'v545 dedupe marker, 625055 disabled (expect 1)' AS what, COUNT(*) AS value
  FROM tasks WHERE id = 625055 AND enabled = 0;
SELECT 'v545 dedupe disabled rows (expect 285; v558 restored 303010-303012)' AS what, COUNT(*) AS value
  FROM tasks WHERE enabled = 0 AND id IN (
    4812,4813,4814,4824,4825,4826,4848,4849,4850,4855,4856,4867,
    4868,4885,4886,4891,4892,4904,4905,4927,4928,4932,4933,4934,
    4967,4968,4969,4971,4972,4973,4974,4975,4976,4977,4978,4979,
    4987,4988,4990,4992,5004,5005,5006,5007,5020,5021,5022,5023,
    5028,5029,5030,5031,5035,5036,5037,5038,5039,5040,5041,5042,
    5043,5077,5078,5079,5097,5501,5503,5505,5510,5511,5512,5513,
    5518,5519,5520,5521,5522,5523,5524,5525,5529,5530,5531,5535,
    5536,5537,5541,5542,5543,5547,5548,5549,5570,5571,5572,5573,
    5574,5575,5576,5577,5588,5589,5604,5605,5606,5607,5725,8624,
    301001,303200,303203,303204,303205,303209,303210,303211,303212,
    303213,303217,303218,304100,304101,304102,304103,304104,304105,304106,304107,304108,
    304109,304110,304111,304115,304116,304117,500002,500241,500242,500243,500244,500245,
    500246,500247,500248,500249,500250,500251,500252,500253,500254,500255,500256,500257,
    500258,500260,500261,500262,500263,500264,500265,500266,500267,500268,505743,505755,
    505760,505762,505793,600041,600435,600560,600561,600602,625055,625058,920209,920210,
    920279,920362,920363,920368,920373,920374,3003679,3003690,3039802,3039803,3039804,3039807,
    3039808,3039812,3039814,3039908,3039909,3039910,3039911,3039912,3040007,3040101,3040102,3040103,
    3040104,3040105,3040106,3040107,3040108,3040201,3040203,3040207,3040208,3040309,3040310,3040311,
    3040312,3040317,3040318,3040319,3040320,3040402,3040403,3040404,3040405,3040406,3040416,3040417,
    3040419,3040420,3040429,3040430,3040431,3040432,3040433,3040435,3040436,3040437,3040438,3040468,
    3040501,3040503,3040504,3040506,3040507,3040508,3040510,3040511,3040512,3040513,3040515,3040601,
    3040602,3040604,3040702,3040703,3040704,3040705,3040706,3040707,3040708,3040710,3040711,3040712,
    3040714,3040715,3040801,3040802,3040803,3040805,3040808,3040809,3040810,3040811,3040812,3040813,
    3040814,3040815,3040816,3041004,3041005,3041006,3041007,3041008,3041011,3041013,3041014,3041015);

-- v546/v551 RoF2 collections (nine playable zones; 16 v539 pieces + 373 new).
SELECT 'v546 collectible items (expect 389)' AS what, COUNT(*) AS value
  FROM items WHERE itemtype = 66;
SELECT 'v546 collection criteria (expect 334)' AS what, COUNT(*) AS value
  FROM achievement_criteria WHERE id BETWEEN 304099400 AND 304099733;
SELECT 'v546 collection sets enabled (expect 26)' AS what, COUNT(*) AS value
  FROM achievements WHERE enabled = 1 AND id IN (
    2000752,2000753,2000757,2000758,2020752,2020754,2020755,2020756,2020758,2020759,2020760,
    2040753,2040754,2040755,2040756,2040757,2040759,2040760,2060753,2060754,2060755,2060756,
    2060757,2060758,2060759,2060760);
SELECT 'v546 inserted ground sites (expect 4)' AS what, COUNT(*) AS value
  FROM ground_spawns WHERE id BETWEEN 304099750 AND 304099753;
SELECT 'v551+v552 collection XP rewards (expect 41)' AS what, COUNT(*) AS value
  FROM rewards WHERE reward_id BETWEEN 304098553 AND 304098616 AND reward_type = 1;
SELECT 'v551+v552 automatic collection sources (expect 51)' AS what, COUNT(*) AS value
  FROM reward_source_entries WHERE source_type = 1 AND source_id BETWEEN 2000000 AND 2100000;

-- v547 latent post-85 RoF2 mission packs: zone versions 21-23 only, nothing live.
SELECT 'v547 latent zone rows (expect 11)' AS what, COUNT(*) AS value
  FROM zone WHERE id IN (
    304102371,304102383,304102395,304102416,304102417,304102442,304102443,
    304104000,304104001,304104100,304104101);
SELECT 'v547 latent version-0 spawns (expect 0)' AS what, COUNT(*) AS value
  FROM spawn2 WHERE version = 0 AND spawngroupID BETWEEN 304102361 AND 304104121;
SELECT 'v547 latent tasks enabled (expect 0)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (
    3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,
    3040523,3040524,3040525,3040526,3040527,3040528,3040529,3040530,3040531,3040532,3040533,
    3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541) AND enabled <> 0;

-- v548 SoD Void F/G static content.
SELECT 'v548 void instance zones (expect 8)' AS what, COUNT(*) AS value
  FROM zone WHERE id BETWEEN 304126400 AND 304126407;
SELECT 'v548 void DZ templates (expect 8)' AS what, COUNT(*) AS value
  FROM dynamic_zone_templates WHERE id BETWEEN 921190 AND 921197;
SELECT 'v548 void NPCs (expect 74)' AS what, COUNT(*) AS value
  FROM npc_types WHERE id BETWEEN 304126100 AND 304126199;
SELECT 'v548 void tasks disabled (expect 12)' AS what, COUNT(*) AS value
  FROM tasks WHERE id BETWEEN 304126001 AND 304126030 AND enabled = 0;
SELECT 'v548 void receipt tables (expect 2)' AS what, COUNT(*) AS value
  FROM information_schema.tables WHERE table_schema = DATABASE()
   AND table_name IN ('sod_void_g_raid_events','sod_void_g_raid_victories');

-- v549 guild banners storage contract (runtime owed).
SELECT 'v549 guild_banners table (expect 1)' AS what, COUNT(*) AS value
  FROM information_schema.tables WHERE table_schema = DATABASE() AND table_name = 'guild_banners';

-- v550 PoR custody/scene schema (empty) and staged disabled shells.
SELECT 'v550 PoR custody tables (expect 6)' AS what, COUNT(*) AS value
  FROM information_schema.tables WHERE table_schema = DATABASE() AND table_name IN (
    'por_group_scene_state','por_deathknell_raid_credit','por_tunare_chalice_sources',
    'por_tunare_exchange_receipts','por_tunare_orgaf','por_tunare_reward_chests');
SELECT 'v550 PoR staged tasks disabled (expect 4)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (920335,920336,920337,920345) AND enabled = 0;

-- v552 corpse-loot collection sources (Phase 1 follow-up).
SELECT 'v552 collection loot tables (expect 8)' AS what, COUNT(*) AS value
  FROM loottable WHERE id BETWEEN 304098981 AND 304098988;
SELECT 'v552 collection lootdrop entries (expect 67)' AS what, COUNT(*) AS value
  FROM lootdrop_entries WHERE lootdrop_id IN (
    304099452,304099454,304099456,304099458,304099460,304099462,304099464,304099466);
SELECT 'v552 NPCs with collection loot (expect 116)' AS what, COUNT(*) AS value
  FROM npc_types WHERE loottable_id BETWEEN 304098981 AND 304098988;
SELECT 'v552 chapterhouse donor NPC (expect 1)' AS what, COUNT(*) AS value
  FROM npc_types WHERE id = 304098940 AND loottable_id = 304098988;
SELECT 'v552 chapterhouse donor spawns (expect 6)' AS what, COUNT(*) AS value
  FROM spawn2 WHERE (id=152501 AND spawngroupID=304098950) OR (id=152518 AND spawngroupID=304098951)
    OR (id=152539 AND spawngroupID=304098952) OR (id=152560 AND spawngroupID=304098953)
    OR (id=152583 AND spawngroupID=304098954) OR (id=152588 AND spawngroupID=304098955);
SELECT 'v552 loot-only sets enabled (expect 8)' AS what, COUNT(*) AS value
  FROM achievements WHERE enabled = 1 AND id IN (2000754,2000755,2000756,2000759,2000760,2020753,2020757,2040758);
SELECT 'v552 zone metas enabled (expect 9)' AS what, COUNT(*) AS value
  FROM achievements WHERE enabled = 1 AND id IN (2080752,2080753,2080754,2080755,2080756,2080757,2080758,2080759,2080760);
SELECT 'v552 collection rewards range (expect 49)' AS what, COUNT(*) AS value
  FROM rewards WHERE reward_id BETWEEN 304098553 AND 304098616;

-- v553 latent-content registry (Phase 4 follow-up).
SELECT 'v553 latent registry rows (expect 5)' AS what, COUNT(*) AS value
  FROM nms_latent_content;
SELECT 'v553 latent missions row (expect 1)' AS what, COUNT(*) AS value
  FROM nms_latent_content WHERE area = 'rof2_post85_missions' AND manifest_version = 547 AND state = 'latent';

-- v554 latent post-85 raids + mercenary 86-100 + Xorbb partisan.
SELECT 'v554 latent raid zones (expect 13)' AS what, COUNT(*) AS value
  FROM zone WHERE id IN (304121400,304121401,304121402,304121403,304122400,304122401,304122402,
    304122403,304122404,304122405,304123400,304123401,304125400) AND version IN (31,32);
SELECT 'v554 latent version-0 spawns (expect 0)' AS what, COUNT(*) AS value
  FROM spawn2 WHERE id IN (304121302,304121322,304121342,304121362,304122302,304122314,304122326,
    304122338,304122350,304122362,304122374,304122386,304123302,304123322,304125302,304125307,
    304125312,304125317,304125322,304125327,304125332,304125337,304125342,304125347,304125352,
    304125357,304125362) AND version = 0;
SELECT 'v554 latent tasks disabled (expect 3)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (3040474,3040475,3040476) AND enabled = 0;
SELECT 'v554 merc 86-100 stats (expect 600)' AS what, COUNT(*) AS value
  FROM merc_stats WHERE merc_npc_type_id BETWEEN 1 AND 40 AND clientlevel BETWEEN 86 AND 100;
SELECT 'v554 raid receipt tables (expect 7, all empty)' AS what, COUNT(*) AS value
  FROM information_schema.tables WHERE table_schema = DATABASE() AND table_name IN (
    'rof_tier_one_raid_victories','rof_tier_two_raid_events','rof_tier_two_raid_victories',
    'rof_tier_three_raid_events','rof_tier_three_raid_victories','rof_corrupted_tov_raid_events',
    'rof_corrupted_tov_raid_victories');
SELECT 'v554 latent registry row (expect 1)' AS what, COUNT(*) AS value
  FROM nms_latent_content WHERE area = 'rof2_raids_merc_xorbb' AND state = 'latent';

-- v555 latent House of Thule quests/missions + Hunter/Slayer objectives.
SELECT 'v555 latent HoT zone rows (expect 10)' AS what, COUNT(*) AS value
  FROM zone WHERE id BETWEEN 304101795 AND 304101804 AND version = 20;
SELECT 'v555 latent HoT version-0 spawns (expect 0)' AS what, COUNT(*) AS value
  FROM spawn2 WHERE id BETWEEN 304101838 AND 304102240 AND version = 0;
SELECT 'v555 latent HoT tasks disabled (expect 45)' AS what, COUNT(*) AS value
  FROM tasks WHERE id BETWEEN 920380 AND 920435 AND enabled = 0;
SELECT 'v555 hunter criteria disabled (expect 222)' AS what, COUNT(*) AS value
  FROM achievement_criteria WHERE id IN (SELECT id FROM achievement_criteria WHERE achievement_id IN
    (1800000,1800010,1800175,1870060,1870160,1870260,1900190,1900200,1972560,1972860,1973060,1973160,1973360,2075381,2076080,2076375,2076455,11000084)) AND enabled = 0;
SELECT 'v555 latent registry row (expect 1)' AS what, COUNT(*) AS value
  FROM nms_latent_content WHERE area = 'hot_hunter_slayer' AND manifest_version = 555;

-- v556 SoD runtime prerequisite procedures (schema only, dormant).
SELECT 'v556 raid receipt procedures (expect 4)' AS what, COUNT(*) AS value
  FROM information_schema.routines WHERE routine_schema = DATABASE() AND routine_type = 'PROCEDURE'
   AND routine_name IN ('record_sod_void_g_raid_event','record_rof_tier_two_raid_event',
                        'record_rof_tier_three_raid_event','record_rof_corrupted_tov_raid_event');
SELECT 'v556 receipt rows written (expect 0)' AS what,
  (SELECT COUNT(*) FROM sod_void_g_raid_events) + (SELECT COUNT(*) FROM sod_void_g_raid_victories)
  + (SELECT COUNT(*) FROM rof_tier_two_raid_events) + (SELECT COUNT(*) FROM rof_tier_two_raid_victories)
  + (SELECT COUNT(*) FROM rof_tier_three_raid_events) + (SELECT COUNT(*) FROM rof_tier_three_raid_victories)
  + (SELECT COUNT(*) FROM rof_corrupted_tov_raid_events) + (SELECT COUNT(*) FROM rof_corrupted_tov_raid_victories) AS value;

-- v550 PoR custody/scene schema parity audit: all six tables exist with the upstream
-- column sets and constraints, and every one is still empty (schema staging only).
SELECT 'v550 PoR custody rows (expect 0)' AS what,
  (SELECT COUNT(*) FROM por_group_scene_state)
  + (SELECT COUNT(*) FROM por_deathknell_raid_credit)
  + (SELECT COUNT(*) FROM por_tunare_chalice_sources)
  + (SELECT COUNT(*) FROM por_tunare_exchange_receipts)
  + (SELECT COUNT(*) FROM por_tunare_orgaf)
  + (SELECT COUNT(*) FROM por_tunare_reward_chests) AS value;

-- v557 enabled SoD slices (Kithicor + Void F/G; the other group slices stay off).
SELECT 'v557 enabled SoD slices (expect 3)' AS what, COUNT(*) AS value
  FROM rule_values WHERE ruleset_id = 1 AND rule_value = 'true' AND rule_name IN
    ('SodProgression:EnableKithicorSlice','SodProgression:EnableVoidFSlice','SodProgression:EnableVoidGSlice');
SELECT 'v557 group slices still off (expect 3)' AS what, COUNT(*) AS value
  FROM rule_values WHERE ruleset_id = 1 AND rule_value = 'false' AND rule_name IN
    ('SodProgression:EnableOceangreenSlice','SodProgression:EnableFieldOfScaleSlice','SodProgression:EnableRatheSlice');

-- v558 restored the EQS Kithicor group chain (the V/F last blocker) and retired the
-- unused upstream twins, so the Kithicor theme can now be completed.
SELECT 'v558 Kithicor chain custom tasks enabled (expect 3)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (303010,303011,303012) AND enabled = 1;
SELECT 'v558 upstream Kithicor twins disabled (expect 3)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (920191,920192,920193) AND enabled = 0;
SELECT 'v558 Kithicor criteria on canonical ids (expect 3)' AS what, COUNT(*) AS value
  FROM achievement_criteria WHERE id IN (6327,7002552,7002553) AND target_id IN (303010,303011,303012);
SELECT 'v558 Kithicor task sets on canonical ids (expect 3)' AS what, COUNT(*) AS value
  FROM tasksets WHERE id IN (3,4,5) AND taskid IN (303010,303011,303012);

-- v559 Underfoot Tier 6/7 content (upstream release peq-rof2-2026-12-12-underfoot-t67).
SELECT 'v559 Underfoot missions enabled (expect 6)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (920136,920140,920148,920153,920157,920165) AND enabled = 1;
SELECT 'v559 Underfoot mission instances (expect 6)' AS what, COUNT(*) AS value
  FROM dynamic_zone_templates WHERE id IN (920136,920140,920148,920153,920157,920165);
SELECT 'v559 Underfoot task activities (expect 136)' AS what, COUNT(*) AS value
  FROM task_activities WHERE taskid IN (920132,920133,920134,920135,920136,920137,920138,920139,920140,920145,920146,920147,920148,920150,920151,920152,920153,920154,920155,920156,920157,920163,920164,920165);
SELECT 'v559 Underfoot attendance table empty (expect 0)' AS what, COUNT(*) AS value
  FROM underfoot_tier67_attendance;
SELECT 'v559 EnableTier8Progression true (expect 1)' AS what, COUNT(*) AS value
  FROM rule_values WHERE ruleset_id = 1 AND rule_name='Underfoot:EnableTier8Progression' AND rule_value='true';
SELECT 'v559 Fungal return gun opentype 57 (expect 1)' AS what, COUNT(*) AS value
  FROM doors WHERE id=35662 AND opentype=57;

-- v560 solo-requestable Underfoot Tier 6/7 missions.
SELECT 'v560 Underfoot missions solo-requestable (expect 6)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (920136,920140,920148,920153,920157,920165) AND min_players=1 AND max_players=6;
SELECT 'v560 Underfoot mission instances solo-requestable (expect 6)' AS what, COUNT(*) AS value
  FROM dynamic_zone_templates WHERE id IN (920136,920140,920148,920153,920157,920165) AND min_players=1 AND max_players=6;

-- v628 task reward startup errors: unused type-6 copies off; v559 mission rewards restored.
SELECT 'v628 unused type-6 task copies off (expect 0)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (920175,920176,920177,920181,920182,920190,920191,920194,
                          920195,920196,920198,920199,920204,920205,920206,920207,
                          920208,920216,920217,920218,920219,920220,920221)
    AND enabled <> 0
    AND NOT EXISTS (SELECT 1 FROM character_tasks c WHERE c.taskid = tasks.id)
    AND EXISTS (SELECT 1 FROM reward_sources s
                  JOIN reward_option_entries e ON e.reward_set_id = s.reward_set_id
                  JOIN rewards r ON r.reward_id = e.reward_id
                 WHERE s.source_type = 2 AND s.source_id = tasks.id AND r.reward_type = 6);
SELECT 'v628 v559 Underfoot reward sets (expect 3)' AS what, COUNT(*) AS value
  FROM reward_sets WHERE reward_set_id IN (920137,920139,920140) AND enabled = 1;
SELECT 'v628 v559 Underfoot reward options (expect 9)' AS what, COUNT(*) AS value
  FROM reward_options WHERE reward_set_id IN (920137,920139,920140) AND enabled = 1;
SELECT 'v628 v559 Underfoot reward sources (expect 3)' AS what, COUNT(*) AS value
  FROM reward_sources WHERE source_type = 2 AND source_id IN (920137,920139,920140)
    AND reward_set_id = source_id AND enabled = 1;
SELECT 'v628 v559 Underfoot reward rows (expect 9)' AS what, COUNT(*) AS value
  FROM rewards WHERE reward_id IN (3839201371,3839201391,3839201401,3839201402,
                                  3839201403,3839201404,3839201405,3839201406,
                                  3839201407) AND enabled = 1;

-- v646 DoDH level 68/69/70 claim tables and the five re-enabled TSS wing tasks.
SELECT 'v646 DoDH claim tables (expect 3)' AS what, COUNT(*) AS value
  FROM information_schema.tables WHERE table_schema = DATABASE() AND engine = 'InnoDB'
    AND table_name IN ('dodh_level68_claims','dodh_level69_claims','dodh_level70_claims');
SELECT 'v646 DoDH claim columns (expect 18)' AS what, COUNT(*) AS value
  FROM information_schema.columns WHERE table_schema = DATABASE()
    AND table_name IN ('dodh_level68_claims','dodh_level69_claims','dodh_level70_claims');
SELECT 'v646 DoDH claim checks (expect 3)' AS what, COUNT(*) AS value
  FROM information_schema.check_constraints WHERE constraint_schema = DATABASE()
    AND constraint_name IN ('dodh_level68_claim_values','dodh_level69_claim_values','dodh_level70_claim_values');
SELECT 'v646 TSS wing tasks enabled (expect 5)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (920362,920363,920368,920373,920374) AND enabled = 1;

-- v647 PoR Tunare chain: owned shrine instances, tasks, catalog and retirement of the legacy chain.
SELECT 'v647 Tunare DZ templates (expect 3)' AS what, COUNT(*) AS value
  FROM dynamic_zone_templates WHERE id IN (920350,920351,920352) AND zone_id = 379;
SELECT 'v647 Tunare tasks enabled (expect 4)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (920346,920347,920348,920349) AND enabled = 1;
SELECT 'v647 Tunare task activities (expect 24)' AS what, COUNT(*) AS value
  FROM task_activities WHERE taskid IN (920346,920347,920348,920349);
SELECT 'v647 Tunare shrine zone rows (expect 3)' AS what, COUNT(*) AS value
  FROM zone WHERE id IN (6311,6312,6313) AND zoneidnumber = 379;
SELECT 'v647 Tunare shrine NPCs (expect 12)' AS what, COUNT(*) AS value
  FROM npc_types WHERE id BETWEEN 379940 AND 379951;
SELECT 'v647 Tunare shrine spawns (expect 153)' AS what, COUNT(*) AS value
  FROM spawn2 WHERE zone = 'elddara' AND version IN (20,21,22) AND id BETWEEN 304090010 AND 304090213;
SELECT 'v647 Tunare achievement criteria (expect 5)' AS what, COUNT(*) AS value
  FROM achievement_criteria WHERE achievement_id = 500990210;
SELECT 'v647 Tunare Takish door bound (expect 1)' AS what, COUNT(*) AS value
  FROM doors WHERE id = 16846 AND dest_zone = 'elddara' AND dest_x = -174;
SELECT 'v647 legacy Tunare tasks disabled (expect 4)' AS what, COUNT(*) AS value
  FROM tasks WHERE id IN (3025,3026,3027,3398) AND enabled = 0;
