// v613 (2026-12-26) -- Blessings of the Gods: fix the Rank II creature models.
// All 23 animal/injured targets (npc 344230-344242, 344250-344259) plus
// Innoruuks_Flame (344280) and a_forlorn_spirit (344306) were inserted with
// gender 0 (male) and bodytype 1 (Humanoid). For these creature races the
// client has no male model -- the same failure v572 fixed for the ten
// spectres of evil -- so the RoF2 client fell back to the human model
// ('doug') and the hosts looked like people. Stock rows of every one of
// these races use gender 2 (neuter) exclusively, so the fix matches the
// stock template per race. The sinewy tiger (344240) also sat on the Wolf
// (42) model; it is moved to the Tiger (63) race the client's TIG model.
// Generated from utils/sql/20261226_blessing_doug_models_v613.sql (keep in sync).
inline const std::string kBlessingDougModelsV613 = R"NMS613_A(
-- v613 (2026-12-26) -- Blessings of the Gods Rank II: fix the 'doug' hosts.
--
-- The animal targets of the deity favors were inserted (v115) with
--   gender 0 (male), bodytype 1 (Humanoid)
-- for every row. The RoF2 client has no male model for these creature
-- races and falls back to the human model, so e.g. 'a wiry coyote' and
-- 'an Injured Coyote' render as a human male ('doug') instead of the
-- wolf model. This is the same failure v572 fixed for the ten spectres of
-- evil (race 85, gender 0 -> gender 2). Every stock row of these races
-- uses gender 2 (neuter), so we match the stock template per race.
--
-- Changes:
--   gender     0 -> 2 (neuter)       all 25 rows
--   bodytype   1 -> stock template   per race (Animal 21 / Insect 22 /
--                                    Monster 23 / Magical 7 / Humanoid 1
--                                    for the classic drake / Undead 3 for
--                                    the two spectre-model NPCs)
--   race       344240 'a sinewy tiger' 42 (Wolf) -> 63 (Tiger); the client
--                                    ships the TIG model globally.
--
-- Task progress keys by npc id / name only, so race/gender/bodytype do not
-- affect the favor tasks. Guarded to the current wrong values; one-shot.
--
-- Twin of common/database/database_update_manifest_custom.cpp v613.

UPDATE `npc_types`
   SET `gender` = 2,
       `bodytype` = CASE `id`
           WHEN 344233 THEN 22   -- a raging fire beetle        (Insect)
           WHEN 344242 THEN 7    -- Damaex the Unicorn          (Magical)
           WHEN 344252 THEN 23   -- an Injured Drixie           (Monster)
           WHEN 344253 THEN 1    -- an Injured Drake            (classic drake)
           WHEN 344259 THEN 22   -- an Injured Scorpion         (Insect)
           WHEN 344280 THEN 3    -- Innoruuks Flame             (Undead, spectre template)
           WHEN 344306 THEN 3    -- a forlorn spirit            (Undead, spectre template)
           ELSE 21               -- quadrupeds and reptiles     (Animal)
       END
 WHERE `id` IN (
     344230,344231,344232,344233,344234,344235,344236,344237,344238,344239,
     344240,344241,344242,344250,344251,344252,344253,344254,344255,344256,
     344257,344258,344259,344280,344306
 )
   AND `gender` = 0;

UPDATE `npc_types`
   SET `race` = 63
 WHERE `id` = 344240 AND `race` = 42;   -- sinewy tiger: Wolf -> Tiger model

-- Verification (expected: fixed_rows=25, tiger_race=63).
SELECT 'v613_blessing_doug_models' AS k,
  (SELECT COUNT(*) FROM `npc_types`
     WHERE `id` IN (
         344230,344231,344232,344233,344234,344235,344236,344237,344238,344239,
         344240,344241,344242,344250,344251,344252,344253,344254,344255,344256,
         344257,344258,344259,344280,344306
     )
       AND `gender` = 2) AS fixed_rows,
  (SELECT `race` FROM `npc_types` WHERE `id` = 344240) AS tiger_race;
)NMS613_A";