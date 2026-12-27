// Generated 2026-12-27 from utils/sql/20261227_mage_summon_weapon_v624.sql (keep in sync).
inline const std::string kMageSummonWeaponV624 = R"NMS624(-- v624 (2026-12-27) -- Magician pet-weapon summons under Create Item -> Summon Weapon.
-- Twin of the manifest v624 entry (common/database/database_update_manifest_custom.cpp).
--
-- The level 61-67 Magician weapon summons sat under effectdescnum 64 (Create
-- Item -> Misc) / spell_category 61 (Summon Common Item), so the spell gem
-- right-click menu's "Create Item -> Summon Weapon" list stopped at the classic
-- line (Pouch of Quellious, 55) for Magicians. Reclassify the six pet-weapon
-- spells to Summon Weapon (typedescnum 18, effectdescnum 110, spell_category
-- 217), matching the classic Summon Weapon line and the level 73+ Armaments.
-- Blade of Walnan (61), Fist of Ixiblat (62), Blade of The Kedge (63),
-- Summon Fireblade (66), Summon Staff of the North Wind (67), Summon Dagger of
-- the Deep (67). Idempotent: plain UPDATE guarded on the old values.
-- Rollback: utils/sql/20261227_mage_summon_weapon_v624_rollback.sql
UPDATE `spells_new`
SET `effectdescnum` = 110,
    `spell_category` = 217
WHERE `id` IN (3041, 3042, 3043, 5465, 5467, 5477)
  AND (`effectdescnum` <> 110 OR `spell_category` <> 217);
)NMS624";
