// Generated 2026-12-30 from utils/sql/20261230_fork_swarm_pet_definitions_v637.sql (keep in sync).
// Ported from Russianranger/Triptych-Triumvirate fork fix F153 (rr/main tip d3b4e7162).
inline const std::string kForkSwarmPetDefinitionsV637 = [] {
  std::string s;
  s += R"LVL85V637_0(-- v637 (2026-12-30) -- Swarm pet definitions and looks (fork F153).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F153:
--   Release-NMS-Server/utils/sql/fork/2026_12_22_swarm_pet_definitions.sql
--   (rr/main tip d3b4e7162). Original fork notes follow.
--
-- Twin: utils/sql/20261230_fork_swarm_pet_definitions_v637.sql (keep in sync).
-- Compiled include: common/database/fork_swarm_pet_definitions_v637.inc.
-- Rollback: utils/sql/20261230_fork_swarm_pet_definitions_v637_rollback.sql.
-- The fork's read-only VERIFY query is the manifest check (kept out of
-- this write body).
--
-- Local live preflight (custom 629): 225 of the 228 pet keys already exist
-- with the expected rows (temp=1, petcontrol=0, monsterflag=0,
-- equipmentset=-1); only Familiar8, Familiar9 and FamiliarGreaterPrismatic
-- (npc 533/533/538, petpower 0) are missing and inserted here. All 19 look
-- names (104 rows), four wards (21 rows), a_servant_of_ro (12 rows) and
-- the weak-rank rows (7 rows) still carry race=464 / old values, and
-- npc_spells 1700000010..1700000016 are absent. npc_types rows changed: 144.
-- The fork VERIFY returns 4 summary rows before and 0 after.
--
-- F153. The pets F138 could not restore. The last upstream release with a
-- filled pets table is 2026-09-13. Two weeks later upstream gave the swarm
-- pets of the higher AA ranks and the level 75 to 100 spells their own NPCs
-- with utils/sql/20260929_pet_overhaul.sql, run by hand on its server and
-- deleted from the repository in e2f20c7e. Every release since has those NPCs
-- (1520001402 to 1520001762) but an empty pets table, so 17 pet AAs summoned
-- nothing from some rank on, 13 of them after ranks that worked.
-- Source of the first 225 rows: that file at e2f20c7e^. No monster and no quest
-- casts a spell that uses them. The last three are familiars nobody defined.
-- A familiar only shows the look, its bonuses are in the spell.
-- Never overwrite an existing key and require the NPC by id and name.

INSERT INTO pets (type, petpower, npcID, temp, petcontrol, petnaming, monsterflag, equipmentset)
SELECT s.type, s.petpower, s.npcID, s.temp, 0, s.petnaming, 0, -1
  FROM (
    SELECT 'BardSwarmRk1' AS type, -1 AS petpower, 1520001535 AS npcID, 1 AS temp, 0 AS petnaming, 'a_pest_of_the_piper' AS npc
    UNION ALL SELECT 'BardSwarmRk2',-1,1520001536,1,0,'a_pest_of_the_piper'
    UNION ALL SELECT 'BardSwarmRk3',-1,1520001537,1,0,'a_pest_of_the_piper'
    UNION ALL SELECT 'bardSwarmUpgrade1',-1,1520001746,1,0,'a_stonesong_phantom'
    UNION ALL SELECT 'bardSwarmUpgrade2',-1,1520001747,1,0,'a_stonesong_phantom'
    UNION ALL SELECT 'BestialAid2',-1,1520001538,1,0,'a_moon_spirit'
    UNION ALL SELECT 'BestialAid3',-1,1520001539,1,0,'a_moon_spirit'
    UNION ALL SELECT 'BestialAid4',-1,1520001540,1,0,'a_moon_spirit'
    UNION ALL SELECT 'BestialAid5',-1,1520001541,1,0,'a_moon_spirit'
    UNION ALL SELECT 'BestialAid6',-1,1520001542,1,0,'a_moon_spirit'
    UNION ALL SELECT 'BestialAid7',-1,1520001543,1,0,'a_moon_spirit'
    UNION ALL SELECT 'BLMSumSpirit',-1,1520001534,1,0,'a_warder_spirit'
    UNION ALL SELECT 'DALSkelGolin25',-1,1520001533,1,0,'DALSkelGolin25'
    UNION ALL SELECT 'DarkSwarmRaven',-1,1520001544,1,0,'a_dark_swarm_raven'
    UNION ALL SELECT 'DrakeSwarmL80',-1,1520001545,1,0,'a_fire_drake'
    UNION ALL SELECT 'DruidSwarmNature1',-1,1520001555,1,0,'a_spirit_of_nature'
    UNION ALL SELECT 'DruidSwarmNature2',-1,1520001556,1,0,'a_spirit_of_nature'
    UNION ALL SELECT 'DruidSwarmNature3',-1,1520001557,1,0,'a_spirit_of_nature'
    UNION ALL SELECT 'DruidSwarmNature4',-1,1520001558,1,0,'a_spirit_of_nature'
    UNION ALL SELECT 'DruidSwarmNature5',-1,1520001559,1,0,'a_spirit_of_nature'
    UNION ALL SELECT 'DruidSwarmNature6',-1,1520001560,1,0,'a_spirit_of_nature'
    UNION ALL SELECT 'DruidSwarmNature7',-1,1520001561,1,0,'a_spirit_of_nature'
    UNION ALL SELECT 'DruidSwarmNature8',-1,1520001562,1,0,'a_spirit_of_nature'
    UNION ALL SELECT 'DruidSwarmNature9',-1,1520001563,1,0,'a_spirit_of_nature'
    UNION ALL SELECT 'DruSwarmPlant89Rk1',-1,1520001546,1,0,'a_polyporous_horror'
    UNION ALL SELECT 'DruSwarmPlant89Rk2',-1,1520001547,1,0,'a_polyporous_horror'
    UNION ALL SELECT 'DruSwarmPlant89Rk3',-1,1520001548,1,0,'a_polyporous_horror'
    UNION ALL SELECT 'DruSwarmPlant94Rk1',-1,1520001549,1,0,'a_polyporous_horror'
    UNION ALL SELECT 'DruSwarmPlant94Rk2',-1,1520001550,1,0,'a_polyporous_horror'
    UNION ALL SELECT 'DruSwarmPlant94Rk3',-1,1520001551,1,0,'a_polyporous_horror'
    UNION ALL SELECT 'DruSwarmPlant99Rk1',-1,1520001552,1,0,'a_sporali_assaulter'
    UNION ALL SELECT 'DruSwarmPlant99Rk2',-1,1520001553,1,0,'a_sporali_assaulter'
    UNION ALL SELECT 'DruSwarmPlant99Rk3',-1,1520001554,1,0,'a_sporali_assaulter'
    UNION ALL SELECT 'EarthBodyguardRk1',-1,1520001564,1,0,'an_earth_bodyguard'
    UNION ALL SELECT 'EarthBodyguardRk2',-1,1520001565,1,0,'an_earth_bodyguard'
    UNION ALL SELECT 'EarthBodyguardRk3',-1,1520001566,1,0,'an_earth_bodyguard'
    UNION ALL SELECT 'ElementalFrenzy',-1,1520001567,1,0,'an_elemental_frenzy'
    UNION ALL SELECT 'IOCleIssuance93Rk1',-1,1520001568,1,0,'a_divine_issuance'
    UNION ALL SELECT 'IOCleIssuance93Rk2',-1,1520001569,1,0,'a_divine_issuance'
    UNION ALL SELECT 'IOCleIssuance93Rk3',-1,1520001570,1,0,'a_divine_issuance'
    UNION ALL SELECT 'IOCleIssuance98Rk1',-1,1520001571,1,0,'a_divine_issuance'
    UNION ALL SELECT 'IOCleIssuance98Rk2',-1,1520001572,1,0,'a_divine_issuance'
    UNION ALL SELECT 'IOCleIssuance98Rk3',-1,1520001573,1,0,'a_divine_issuance'
    UNION ALL SELECT 'mageSwarm3',-1,1520001756,1,0,'an_elemental_horde'
    UNION ALL SELECT 'mageSwarm4',-1,1520001757,1,0,'an_elemental_horde'
    UNION ALL SELECT 'mageSwarm5',-1,1520001758,1,0,'an_elemental_horde'
    UNION ALL SELECT 'mageSwarm6',-1,1520001759,1,0,'an_elemental_horde'
    UNION ALL SELECT 'mageSwarm7',-1,1520001760,1,0,'an_elemental_horde'
    UNION ALL SELECT 'mageSwarm8',-1,1520001761,1,0,'an_elemental_horde'
    UNION ALL SELECT 'mageSwarm9',-1,1520001762,1,0,'an_elemental_horde'
    UNION ALL SELECT 'mageSwarm10',-1,1520001755,1,0,'an_elemental_horde'
    UNION ALL SELECT 'MagSwarmEx93Rk1',-1,1520001577,1,0,'a_summoned_servant'
    UNION ALL SELECT 'MagSwarmEx93Rk2',-1,1520001578,1,0,'a_summoned_servant'
    UNION ALL SELECT 'MagSwarmEx93Rk3',-1,1520001579,1,0,'a_summoned_servant'
    UNION ALL SELECT 'MagSwarmEx95Rk1',-1,1520001580,1,0,'a_summoned_minion'
    UNION ALL SELECT 'MagSwarmEx95Rk2',-1,1520001581,1,0,'a_summoned_minion'
    UNION ALL SELECT 'MagSwarmEx95Rk3',-1,1520001582,1,0,'a_summoned_minion'
    UNION ALL SELECT 'MagSwarmEx98Rk1',-1,1520001583,1,0,'a_summoned_servant'
    UNION ALL SELECT 'MagSwarmEx98Rk2',-1,1520001584,1,0,'a_summoned_servant'
    UNION ALL SELECT 'MagSwarmEx98Rk3',-1,1520001585,1,0,'a_summoned_servant'
    UNION ALL SELECT 'MagSwarmEx100Rk1',-1,1520001574,1,0,'a_summoned_minion'
    UNION ALL SELECT 'MagSwarmEx100Rk2',-1,1520001575,1,0,'a_summoned_minion'
    UNION ALL SELECT 'MagSwarmEx100Rk3',-1,1520001576,1,0,'a_summoned_minion'
    UNION ALL SELECT 'MagSwarmGuard90Rk1',-1,1520001589,1,0,'a_tellurian_bodyguard'
    UNION ALL SELECT 'MagSwarmGuard90Rk2',-1,1520001590,1,0,'a_tellurian_bodyguard'
    UNION ALL SELECT 'MagSwarmGuard90Rk3',-1,1520001591,1,0,'a_tellurian_bodyguard'
    UNION ALL SELECT 'MagSwarmGuard95Rk1',-1,1520001592,1,0,'a_steelbound_bodyguard'
    UNION ALL SELECT 'MagSwarmGuard95Rk2',-1,1520001593,1,0,'a_steelbound_bodyguard'
    UNION ALL SELECT 'MagSwarmGuard95Rk3',-1,1520001594,1,0,'a_steelbound_bodyguard'
    UNION ALL SELECT 'MagSwarmGuard100Rk1',-1,1520001586,1,0,'an_aegis_bodyguard'
    UNION ALL SELECT 'MagSwarmGuard100Rk2',-1,1520001587,1,0,'an_aegis_bodyguard'
    UNION ALL SELECT 'MagSwarmGuard100Rk3',-1,1520001588,1,0,'an_aegis_bodyguard'
    UNION ALL SELECT 'MnkSwarmFist87Rk1',-1,1520001598,1,0,'a_phantom_partisan'
    UNION ALL SELECT 'MnkSwarmFist87Rk2',-1,1520001599,1,0,'a_phantom_partisan'
    UNION ALL SELECT 'MnkSwarmFist87Rk3',-1,1520001600,1,0,'a_phantom_partisan'
    UNION ALL SELECT 'MnkSwarmFist100Rk1',-1,1520001595,1,0,'a_phantom_partisan'
    UNION ALL SELECT 'MnkSwarmFist100Rk2',-1,1520001596,1,0,'a_phantom_partisan'
    UNION ALL SELECT 'MnkSwarmFist100Rk3',-1,1520001597,1,0,'a_phantom_partisan'
    UNION ALL SELECT 'NecroClickPet',-1,1520001613,1,0,'a_rotting_shade'
    UNION ALL SELECT 'NecSwarmScape89Rk1',-1,1520001601,1,0,'a_scapegoat'
    UNION ALL SELECT 'NecSwarmScape89Rk2',-1,1520001602,1,0,'a_scapegoat'
    UNION ALL SELECT 'NecSwarmScape89Rk3',-1,1520001603,1,0,'a_scapegoat'
    UNION ALL SELECT 'NecSwarmScape94Rk1',-1,1520001604,1,0,'an_unwitting_sacrifice'
    UNION ALL SELECT 'NecSwarmScape94Rk2',-1,1520001605,1,0,'an_unwitting_sacrifice'
    UNION ALL SELECT 'NecSwarmScape94Rk3',-1,1520001606,1,0,'an_unwitting_sacrifice'
    UNION ALL SELECT 'NecSwarmScape99Rk1',-1,1520001607,1,0,'an_unwitting_sacrifice'
    UNION ALL SELECT 'NecSwarmScape99Rk2',-1,1520001608,1,0,'an_unwitting_sacrifice'
    UNION ALL SELECT 'NecSwarmScape99Rk3',-1,1520001609,1,0,'an_unwitting_sacrifice'
    UNION ALL SELECT 'NecSwarmSkel90',-1,1520001611,1,0,'a_swarming_skeleton'
    UNION ALL SELECT 'NecSwarmSkel95',-1,1520001612,1,0,'a_swarming_skeleton'
    UNION ALL SELECT 'NecSwarmSkel100',-1,1520001610,1,0,'a_swarming_skeleton'
    UNION ALL SELECT 'PhantasmalOpponent',-1,1520001614,1,0,'a_phantasmal_opponent'
    UNION ALL SELECT 'RampagingServant',-1,1520001615,1,0,'a_rampaging_servant'
    UNION ALL SELECT 'RancorousServant',-1,1520001616,1,0,'a_rancorous_servant'
    UNION ALL SELECT 'RelentlessServant',-1,1520001617,1,0,'a_relentless_servant'
    UNION ALL SELECT 'RumblingServant',-1,1520001618,1,0,'a_rumbling_servant'
    UNION ALL SELECT 'RuniousServant',-1,1520001619,1,0,'a_ruinous_servant'
    UNION ALL SELECT 'RuthlessServant',-1,1520001620,1,0,'a_ruthless_servant'
    UNION ALL SELECT 'ServantRo5',-1,1520001631,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo6',-1,1520001632,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo7',-1,1520001633,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo8',-1,1520001634,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo9',-1,1520001635,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo10',-1,1520001624,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo11',-1,1520001625,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo12',-1,1520001626,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo13',-1,1520001627,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo14',-1,1520001628,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo15',-1,1520001629,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'ServantRo16',-1,1520001630,1,0,'a_servant_of_ro'
    UNION ALL SELECT 'SKSkeletonSwarm2',-1,1520001621,1,0,'a_chattering_skeleton'
    UNION ALL SELECT 'SKSkeletonSwarm3',-1,1520001622,1,0,'a_chattering_skeleton'
)LVL85V637_0";
  s += R"LVL85V637_1(    UNION ALL SELECT 'SKSkeletonSwarm4',-1,1520001623,1,0,'a_chattering_skeleton'
    UNION ALL SELECT 'SporalizeMushroom',-1,1520001636,1,0,'a_sporali_crawler'
    UNION ALL SELECT 'SumBearSpirit7',-1,1520001650,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit8',-1,1520001651,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit9',-1,1520001652,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit10',-1,1520001637,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit11',-1,1520001638,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit12',-1,1520001639,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit13',-1,1520001640,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit14',-1,1520001641,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit15',-1,1520001642,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit16',-1,1520001643,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit17',-1,1520001644,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit18',-1,1520001645,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit19',-1,1520001646,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit20',-1,1520001647,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit21',-1,1520001648,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumBearSpirit22',-1,1520001649,1,0,'a_guardian_bear'
    UNION ALL SELECT 'SumCelestialHost1',-1,1520001653,1,0,'a_celestial_host'
    UNION ALL SELECT 'SumCelestialHost2',-1,1520001654,1,0,'a_celestial_host'
    UNION ALL SELECT 'SumCelestialSpirit5',-1,1520001666,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit6',-1,1520001667,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit7',-1,1520001668,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit8',-1,1520001669,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit9',-1,1520001670,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit10',-1,1520001655,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit11',-1,1520001656,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit12',-1,1520001657,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit13',-1,1520001658,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit14',-1,1520001659,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit15',-1,1520001660,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit16',-1,1520001661,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit17',-1,1520001662,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit18',-1,1520001663,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit19',-1,1520001664,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumCelestialSpirit20',-1,1520001665,1,0,'a_celestial_hammer'
    UNION ALL SELECT 'SumDireWolf2',-1,1520001676,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf3',-1,1520001677,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf4',-1,1520001678,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf5',-1,1520001679,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf6',-1,1520001680,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf7',-1,1520001681,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf8',-1,1520001682,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf9',-1,1520001683,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf10',-1,1520001671,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf11',-1,1520001672,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf12',-1,1520001673,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf13',-1,1520001674,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumDireWolf14',-1,1520001675,1,0,'a_dire_wolf'
    UNION ALL SELECT 'SumEarthYael',-1,1520001532,1,0,'SumEarthYael'
    UNION ALL SELECT 'SumFireSword2',-1,1520001684,1,0,'a_flaming_sword'
    UNION ALL SELECT 'SumFireSword3',-1,1520001685,1,0,'a_flaming_sword'
    UNION ALL SELECT 'SumFireSword4',-1,1520001686,1,0,'a_flaming_sword'
    UNION ALL SELECT 'SumFireSword5',-1,1520001687,1,0,'a_flaming_sword'
    UNION ALL SELECT 'SumFireSword6',-1,1520001688,1,0,'a_flaming_sword'
    UNION ALL SELECT 'SUMHammer1',-1,1520001528,1,0,'SUMHammer1'
    UNION ALL SELECT 'SUMHammer2',-1,1520001529,1,0,'SUMHammer2'
    UNION ALL SELECT 'SUMHammer3',-1,1520001530,1,0,'SUMHammer3'
    UNION ALL SELECT 'SUMHammer4',-1,1520001531,1,0,'SUMHammer4'
    UNION ALL SELECT 'SummonedEye95',-1,1520001693,1,0,'an_eye_of_power'
    UNION ALL SELECT 'SummonRangerWolf',-1,1520001692,1,0,'a_mistwalker_wolf'
    UNION ALL SELECT 'SumPaladinHost1',-1,1520001689,1,0,'a_seraphic_regiment'
    UNION ALL SELECT 'SumPaladinHost2',-1,1520001690,1,0,'a_seraphic_regiment'
    UNION ALL SELECT 'SumPaladinHost3',-1,1520001691,1,0,'a_seraphic_regiment'
    UNION ALL SELECT 'SwarmPetBardFable09',-1,1520001694,1,0,'a_fabled_swarm'
    UNION ALL SELECT 'SwarmPetBeastlordFable09',-1,1520001695,1,0,'a_fabled_swarm'
    UNION ALL SELECT 'SwarmPetBerserkerFable09',-1,1520001696,1,0,'a_fabled_swarm'
    UNION ALL SELECT 'SwarmPetDGPalProj',-1,1520001697,1,0,'a_projection_of_piety'
    UNION ALL SELECT 'SwarmPetDGPalProj2',-1,1520001698,1,0,'a_projection_of_piety'
    UNION ALL SELECT 'SwarmPetDGSKProj',-1,1520001699,1,0,'a_projection_of_doom'
    UNION ALL SELECT 'SwarmPetDGSKProj2',-1,1520001700,1,0,'a_projection_of_doom'
    UNION ALL SELECT 'SwarmPetMonkFable09',-1,1520001704,1,0,'a_fabled_swarm'
    UNION ALL SELECT 'SwarmPetPaladinFable09',-1,1520001705,1,0,'a_fabled_swarm'
    UNION ALL SELECT 'SwarmPetPlantRk1',-1,1520001706,1,0,'a_swarm_of_thorns'
    UNION ALL SELECT 'SwarmPetPlantRk2',-1,1520001707,1,0,'a_swarm_of_thorns'
    UNION ALL SELECT 'SwarmPetPlantRk3',-1,1520001708,1,0,'a_swarm_of_thorns'
    UNION ALL SELECT 'SwarmPetRangerFable09',-1,1520001709,1,0,'a_fabled_swarm'
    UNION ALL SELECT 'SwarmPetRogueFable09',-1,1520001710,1,0,'a_fabled_swarm'
    UNION ALL SELECT 'SwarmPetShadowknightFable09',-1,1520001711,1,0,'a_fabled_swarm'
    UNION ALL SELECT 'SwarmPetSkeleton',-1,1520001712,1,0,'a_skeletal_swarm'
    UNION ALL SELECT 'SwarmPetSwarmofDecay5',-1,1520001717,1,0,'a_swarm_of_decay'
    UNION ALL SELECT 'SwarmPetSwarmofDecay6',-1,1520001718,1,0,'a_swarm_of_decay'
    UNION ALL SELECT 'SwarmPetSwarmofDecay7',-1,1520001719,1,0,'a_swarm_of_decay'
    UNION ALL SELECT 'SwarmPetSwarmofDecay8',-1,1520001720,1,0,'a_swarm_of_decay'
    UNION ALL SELECT 'SwarmPetSwarmofDecay9',-1,1520001721,1,0,'a_swarm_of_decay'
    UNION ALL SELECT 'SwarmPetSwarmofDecay10',-1,1520001713,1,0,'a_swarm_of_decay'
    UNION ALL SELECT 'SwarmPetSwarmofDecay11',-1,1520001714,1,0,'a_swarm_of_decay'
    UNION ALL SELECT 'SwarmPetSwarmofDecay12',-1,1520001715,1,0,'a_swarm_of_decay'
    UNION ALL SELECT 'SwarmPetSwarmofDecay13',-1,1520001716,1,0,'a_swarm_of_decay'
    UNION ALL SELECT 'SwarmPetWarriorFable09',-1,1520001722,1,0,'a_fabled_swarm'
    UNION ALL SELECT 'SwarmVerminate',-1,1520001723,1,0,'a_verminous_horror'
    UNION ALL SELECT 'ViciousRabbitSwarmPet',-1,1520001724,1,0,'a_vicious_rabbit'
    UNION ALL SELECT 'WARDClericPet15',-1,1520001725,1,0,'a_holy_ward'
    UNION ALL SELECT 'WARDClericPet16',-1,1520001726,1,0,'a_holy_ward'
    UNION ALL SELECT 'WARDClericPet17',-1,1520001727,1,0,'a_holy_ward'
    UNION ALL SELECT 'WARDClericPet18',-1,1520001728,1,0,'a_holy_ward'
    UNION ALL SELECT 'WARDClericPet19',-1,1520001729,1,0,'a_holy_ward'
    UNION ALL SELECT 'WARDClericPet20',-1,1520001730,1,0,'a_holy_ward'
    UNION ALL SELECT 'WARDDruidPet14',-1,1520001731,1,0,'a_nature_ward'
    UNION ALL SELECT 'WARDDruidPet15',-1,1520001732,1,0,'a_nature_ward'
    UNION ALL SELECT 'WARDDruidPet16',-1,1520001733,1,0,'a_nature_ward'
    UNION ALL SELECT 'WARDDruidPet17',-1,1520001734,1,0,'a_nature_ward'
    UNION ALL SELECT 'WARDDruidPet18',-1,1520001735,1,0,'a_nature_ward'
    UNION ALL SELECT 'WARDDruidPet19',-1,1520001736,1,0,'a_nature_ward'
    UNION ALL SELECT 'WARDDruidPet20',-1,1520001737,1,0,'a_nature_ward'
    UNION ALL SELECT 'WARDShamanPet9',-1,1520001740,1,0,'an_ancestor_ward'
    UNION ALL SELECT 'WARDShamanPet10',-1,1520001738,1,0,'an_ancestor_ward'
    UNION ALL SELECT 'WARDShamanPet11',-1,1520001739,1,0,'an_ancestor_ward'
    UNION ALL SELECT 'WARDWizardPet6',-1,1520001742,1,0,'an_arcane_ward'
    UNION ALL SELECT 'WARDWizardPet7',-1,1520001743,1,0,'an_arcane_ward'
    UNION ALL SELECT 'WARDWizardPet8',-1,1520001744,1,0,'an_arcane_ward'
    UNION ALL SELECT 'WARDWizardPet9',-1,1520001745,1,0,'an_arcane_ward'
    UNION ALL SELECT 'WARDWizardPet10',-1,1520001741,1,0,'an_arcane_ward'
    UNION ALL SELECT 'Familiar8',0,533,0,1,'Familiar5'
    UNION ALL SELECT 'Familiar9',0,533,0,1,'Familiar5'
    UNION ALL SELECT 'FamiliarGreaterPrismatic',0,538,0,1,'FamiliarGreaterMagic'
  ) s
  JOIN npc_types n ON n.id=s.npcID AND n.name=s.npc
  LEFT JOIN pets p ON p.type=s.type AND p.petpower<=0
 WHERE p.id IS NULL;

-- Upstream made all of these from one template, a level 85 gargoyle (race
-- 464). Give each the look of the last working rank of its own line, or of a
-- pet that exists already, so that every client has the model. Wolves, swords
-- and skeletons keep their line's proc. A changed race is left alone.

UPDATE npc_types SET race=42, size=6, npc_spells_id=1490
 WHERE name='a_dire_wolf' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=43, texture=1, helmtexture=1, size=4
 WHERE name='a_guardian_bear' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=127, gender=0, size=4, prim_melee_type=0, d_melee_texture1=10400
 WHERE name='a_celestial_hammer' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=127, gender=0, size=6, prim_melee_type=0, d_melee_texture1=10003
 WHERE name='a_celestial_host' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=127, gender=0, size=6, prim_melee_type=3, d_melee_texture1=160
 WHERE name='a_seraphic_regiment' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=127, gender=0, size=6, prim_melee_type=3, d_melee_texture1=160
 WHERE name='a_projection_of_piety' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=127, gender=0, size=6, prim_melee_type=3, d_melee_texture1=145
 WHERE name='a_projection_of_doom' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=127, gender=0, size=5, prim_melee_type=3, d_melee_texture1=62, npc_spells_id=1050
 WHERE name='a_flaming_sword' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=60, texture=4, helmtexture=4, size=2, npc_spells_id=1491
 WHERE name='a_chattering_skeleton' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=60, texture=4, helmtexture=4, size=5
 WHERE name='a_skeletal_swarm' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=60, size=5
)LVL85V637_1";
  s += R"LVL85V637_2( WHERE name='a_swarm_of_decay' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=85, texture=1, size=6
 WHERE name='a_rotting_shade' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=85, size=6
 WHERE name='a_phantasmal_opponent' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=75, texture=2, size=2
 WHERE name='an_elemental_horde' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=75, size=6
 WHERE name='an_earth_bodyguard' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=454, size=2
 WHERE name='a_moon_spirit' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=120, size=3
 WHERE name='a_mistwalker_wolf' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=120, size=3
 WHERE name='a_spirit_of_nature' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=456, texture=2, size=5
 WHERE name='a_swarm_of_thorns' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;

-- Wards stand still and cannot be hurt. Their auras come from the scripts
-- quests/global/a_holy_ward.lua and its three siblings, by NPC name.

UPDATE npc_types SET race=127, gender=0, class=9, bodytype=31, hp=100000, runspeed=0, special_abilities='14,1^16,1^17,1^21,1^24,1^25,1^39,1^42,1'
 WHERE name='a_holy_ward' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=127, gender=0, class=9, bodytype=31, hp=100000, runspeed=0, special_abilities='14,1^16,1^17,1^21,1^24,1^25,1^39,1^42,1'
 WHERE name='a_nature_ward' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=127, gender=0, class=9, bodytype=31, hp=100000, runspeed=0, special_abilities='14,1^16,1^17,1^21,1^24,1^25,1^39,1^42,1'
 WHERE name='an_ancestor_ward' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;
UPDATE npc_types SET race=127, gender=0, class=9, bodytype=31, hp=100000, runspeed=0, special_abilities='14,1^16,1^17,1^21,1^39,1^42,1'
 WHERE name='an_arcane_ward' AND id BETWEEN 1520001402 AND 1520001762 AND race=464;

-- The Servant of Ro hurls the bolt of its rank (spells Servant of Ro Bolt 1
-- to 16). Bolts 5 to 9 are below the 2000 of bolt 4 here, so those ranks keep
-- bolt 4 (list 1250). Ranks 10 to 16 get a list each.

INSERT INTO npc_spells (id, name, parent_list, attack_proc, proc_chance, range_proc, rproc_chance, defensive_proc, dproc_chance)
SELECT s.id, s.name, 0, -1, 3, -1, 0, -1, 0
  FROM (
    SELECT 1700000010 AS id, 'ServantRo10' AS name, 16424 AS spell
    UNION ALL SELECT 1700000011,'ServantRo11',16730
    UNION ALL SELECT 1700000012,'ServantRo12',16731
    UNION ALL SELECT 1700000013,'ServantRo13',16732
    UNION ALL SELECT 1700000014,'ServantRo14',27483
    UNION ALL SELECT 1700000015,'ServantRo15',27484
    UNION ALL SELECT 1700000016,'ServantRo16',27485
  ) s
  JOIN spells_new b ON b.id=s.spell
  LEFT JOIN npc_spells l ON l.id=s.id
 WHERE l.id IS NULL;

INSERT INTO npc_spells_entries (id, npc_spells_id, spellid, type, minlevel, maxlevel, manacost, recast_delay, priority)
SELECT s.id, s.id, s.spell, 1, 1, 255, -1, -1, 0
  FROM (
    SELECT 1700000010 AS id, 'ServantRo10' AS name, 16424 AS spell
    UNION ALL SELECT 1700000011,'ServantRo11',16730
    UNION ALL SELECT 1700000012,'ServantRo12',16731
    UNION ALL SELECT 1700000013,'ServantRo13',16732
    UNION ALL SELECT 1700000014,'ServantRo14',27483
    UNION ALL SELECT 1700000015,'ServantRo15',27484
    UNION ALL SELECT 1700000016,'ServantRo16',27485
  ) s
  JOIN npc_spells l ON l.id=s.id AND l.name=s.name
  JOIN spells_new b ON b.id=s.spell
  LEFT JOIN npc_spells_entries e ON e.id=s.id OR (e.npc_spells_id=s.id AND e.spellid=s.spell)
 WHERE e.id IS NULL;

UPDATE npc_types SET race=89, texture=2, helmtexture=2, size=2, npc_spells_id=1250
 WHERE name='a_servant_of_ro' AND id BETWEEN 1520001631 AND 1520001635 AND race=464;
UPDATE npc_types SET race=89, texture=2, helmtexture=2, size=2, npc_spells_id=1700000010+(id-1520001624)
 WHERE name='a_servant_of_ro' AND id BETWEEN 1520001624 AND 1520001630 AND race=464;

-- No rank may hit less hard than the one before: Song of Stone 4 to 12 after
-- bardSwarm (48 to 190), the level 75 and 80 servants after the level 70
-- RagingServant (160 to 435), and Swarm of Decay 4 to 6, which were level 40
-- skeletons after the level 60 SwarmPetSoF1 of ranks 1 to 3.

UPDATE npc_types SET maxdmg=190
 WHERE name='a_stonesong_phantom' AND id IN (1520001746,1520001747) AND maxdmg IN (95,122);
UPDATE npc_types SET mindmg=160, maxdmg=435
 WHERE name='a_rampaging_servant' AND id=1520001615 AND mindmg=140 AND maxdmg=280;
UPDATE npc_types SET maxdmg=435
 WHERE name='a_rancorous_servant' AND id=1520001616 AND maxdmg=415;
UPDATE npc_types SET level=60, hp=10000, mindmg=126, maxdmg=208
 WHERE name IN ('SwarmPetSwarmofDecay2','SwarmPetSwarmofDecay3','SwarmPetSwarmofDecay4')
   AND id IN (831,832,833) AND level=40 AND hp=2000 AND maxdmg=83;
)LVL85V637_2";
  return s;
}();
