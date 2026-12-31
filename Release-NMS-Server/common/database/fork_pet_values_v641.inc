// Generated 2026-12-30 from utils/sql/20261230_fork_pet_values_v641.sql (keep in sync).
// v641 pet row values; the manifest check is kept in database_update_manifest_custom.cpp.
inline const std::string kForkPetValuesV641 =
	std::string(R"PETVALUES641(-- v641 (2026-12-30) -- Align bstSwarm equipment and wizard-sword pet control
-- with the fork F138 pet rows, while keeping the higher-rank wizard swords
-- temporary.
--
-- Source values: Russianranger/Triptych-Triumvirate F138
-- (utils/sql/fork/2026_12_21_pet_definitions.sql). The fork seed has
-- equipmentset = 0 on bstSwarm1..7 and petcontrol = 5 on the 16 high-rank
-- wizard-sword rows. Locally those rows carried equipmentset = -1 and
-- petcontrol = 0. The local temp = 1 on the 16 wizard-sword rows is kept;
-- the fork seed had temp = 0. wizard_sword_67_ already has petcontrol = 5
-- and temp = 0 and is deliberately left alone.
--
-- Guarded on the old values so local edits survive. The manifest check
-- requires all 7 bstSwarm rows at equipmentset = 0 and all 16 wizard-sword
-- rows at temp = 1, petcontrol = 5.
--
-- Twin: common/database/fork_pet_values_v641.inc (compiled copy; keep in sync).
-- Rollback: utils/sql/20261230_fork_pet_values_v641_rollback.sql.

UPDATE `pets`
   SET `equipmentset` = 0
 WHERE `type` IN ('bstSwarm1','bstSwarm2','bstSwarm3','bstSwarm4',
                  'bstSwarm5','bstSwarm6','bstSwarm7')
   AND `equipmentset` = -1;

UPDATE `pets`
   SET `petcontrol` = 5
 WHERE `type` IN ('wizard_sword_74_','wizard_sword_79_Rk1','wizard_sword_79_Rk2',
                  'wizard_sword_79_Rk3','wizard_sword_84_Rk1','wizard_sword_84_Rk2',
                  'wizard_sword_84_Rk3','WizSwarmSword89Rk1','WizSwarmSword89Rk2',
                  'WizSwarmSword89Rk3','WizSwarmSword94Rk1','WizSwarmSword94Rk2',
                  'WizSwarmSword94Rk3','WizSwarmSword99Rk1','WizSwarmSword99Rk2',
                  'WizSwarmSword99Rk3')
   AND `temp` = 1
   AND `petcontrol` = 0;)PETVALUES641");
