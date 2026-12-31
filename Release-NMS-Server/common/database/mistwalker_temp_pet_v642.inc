// Generated 2026-12-31 from utils/sql/20261231_mistwalker_temp_pet_v642.sql (keep in sync).
// v642 Mistwalker temporary-pet fix; the manifest check is kept in database_update_manifest_custom.cpp.
inline const std::string kMistwalkerTempPetV642 =
	std::string(R"MISTWALKER642(-- v642 (2026-12-31) -- Scimitar of the Mistwalker (56111) proc: restore the
-- Mistwalker pet as a temporary swarm wolf.
--
-- Spell 12857 ("Mistwalker") is the combat proc on item 56111 and its
-- Enchanted/Legendary copies (1056111/2056111). It used effect 33
-- (SE_SummonPet) with teleport_zone CLMMistwalker, but no pets row existed
-- for that name, so every proc failed with "Unable to find data for pet
-- CLMMistwalker". Because the spell had no class levels, the permanent-pet
-- path would also have allowed repeated procs to stack to
-- Custom:AbsolutePetLimit (15).
--
-- The item is a swarm-pet proc: the older Scimitar (11604) procs spell 759,
-- which already uses effect 152 (SE_TemporaryPets) for 10 seconds and the
-- pets row 'Mistwalker' -> NPC 635. This migration:
--   1. Gives spell 12857 the same temporary-pet behavior: effectid1 = 152,
--      max1 = 10 seconds, targettype = 5 (ST_Target), goodEffect = 0 and
--      range = 150, so the weapon proc targets the victim and summons a wolf
--      that attacks it and then depops. All class levels stay 255 (item proc
--      spell).
--   2. Defines 'CLMMistwalker' in pets as a temporary swarm pet using the
--      modern Mistwalker wolf template a_mistwalker_wolf (NPC 1520001692),
--      the same wolf used by the Pack/Pact of the Mistwalker swarm line.
--
-- Guarded on the pre-v642 values; the manifest check returns one pending row
-- until both changes hold.
-- Twin: common/database/mistwalker_temp_pet_v642.inc (keep in sync).
-- Rollback: utils/sql/20261231_mistwalker_temp_pet_v642_rollback.sql.

INSERT INTO `pets` (`type`, `petpower`, `npcID`, `temp`, `petcontrol`, `petnaming`, `monsterflag`, `equipmentset`)
SELECT 'CLMMistwalker', -1, 1520001692, 1, 0, 0, 0, -1
  FROM DUAL
 WHERE NOT EXISTS (
       SELECT 1 FROM `pets` WHERE `type` = 'CLMMistwalker'
 );

UPDATE `spells_new`
   SET `effectid1` = 152,
       `effect_base_value1` = 1,
       `effect_limit_value1` = 0,
       `max1` = 10,
       `targettype` = 5,
       `goodEffect` = 0,
       `range` = 150
 WHERE `id` = 12857
   AND `teleport_zone` = 'CLMMistwalker'
   AND `effectid1` = 33
   AND `targettype` = 6
   AND `goodEffect` = 1
   AND `range` = 0
   AND `max1` = 0;
)MISTWALKER642");
