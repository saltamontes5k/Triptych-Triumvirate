#pragma once
// Generated 2026-12-07 from Release-NMS-Server/utils/sql/. Do not hand-edit.
// Chunked raw string, byte-identical to the twin in utils/sql/.
//
// v540 guild trophies -- twin: utils/sql/20261207_guild_trophies_v540.sql

inline const std::string kGuildTrophiesV540 = [] {
  std::string s;
  s += R"GT540_0(-- v540 (2026-12-07) -- guild trophies: catalogue, per-guild selection/state, member opt-in.
--
-- RoF2 guild trophies are the guild-scoped counterpart of the house trophy window: a guild
-- selects up to four benefit/tier pairs, toggles them active, and members opt in. The guild
-- favour pool is the existing guilds.favor column, not a new table.
--
-- Catalogue source: nightstalker6669/EQEmu rof2-integration
--   extensions/rof2/housing/protocol/trophy-catalogue-candidates.json (42 benefits, 90
--   tier rows). Those records are explicitly candidate reconstructions -- costs and minimum
--   levels are published/observed values, not authenticated May 2013 data -- so they are
--   seeded here as emulator policy and may be corrected in place.
--
-- Effects are v2: no stat item is applied to members yet, so favour_cost is informational.
-- Only 31 of the 75 referenced stat items exist in this database, which is its own reason
-- not to wire effects before the catalogue is completed.
--
-- Idempotent: CREATE TABLE IF NOT EXISTS, and catalogue rows are upserted.
-- Rollback: 20261207_guild_trophies_v540_rollback.sql

DROP TEMPORARY TABLE IF EXISTS `_guild_trophy_guard`;
CREATE TEMPORARY TABLE `_guild_trophy_guard`(ok TINYINT NOT NULL CHECK(ok=1)) ENGINE=InnoDB;
INSERT INTO `_guild_trophy_guard` VALUES ((
  (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema=DATABASE()
     AND table_name='guilds' AND column_name IN ('id','leader','favor'))=3
));
DROP TEMPORARY TABLE `_guild_trophy_guard`;

CREATE TABLE IF NOT EXISTS `nms_guild_trophy_catalogue` (
  `benefit_id`   INT UNSIGNED     NOT NULL,
  `tier`         TINYINT UNSIGNED NOT NULL,
  `name`         VARCHAR(96)      NOT NULL DEFAULT '',
  `stat_item_id` INT UNSIGNED     NOT NULL DEFAULT 0,
  `favor_cost`   INT UNSIGNED     NOT NULL DEFAULT 0,
  `min_level`    TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `enabled`      TINYINT UNSIGNED NOT NULL DEFAULT 1,
  PRIMARY KEY (`benefit_id`,`tier`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `nms_guild_trophy_selection` (
  `guild_id`   INT UNSIGNED     NOT NULL,
  `slot`       TINYINT UNSIGNED NOT NULL,
  `benefit_id` INT UNSIGNED     NOT NULL DEFAULT 0,
  `tier`       TINYINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`guild_id`,`slot`),
  CONSTRAINT `chk_guild_trophy_slot` CHECK (`slot` < 4)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `nms_guild_trophy_state` (
  `guild_id`     INT UNSIGNED     NOT NULL,
  `enabled`      TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `activated_at` DATETIME         NULL,
  `duration_ms`  INT UNSIGNED     NOT NULL DEFAULT 0,
  PRIMARY KEY (`guild_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `nms_guild_trophy_optin` (
  `character_id` INT UNSIGNED     NOT NULL,
  `enabled`      TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `updated_at`   DATETIME         NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`character_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DELETE FROM `nms_guild_trophy_catalogue`;
INSERT INTO `nms_guild_trophy_catalogue`
  (benefit_id, tier, name, stat_item_id, favor_cost, min_level, enabled) VALUES
  (201, 1, 'Trophy of the Fearful Forest', 57621, 11, 70, 1),
  (201, 2, 'Trophy of the Fearful Forest', 57622, 0, 0, 1),
  (201, 3, 'Trophy of the Fearful Forest', 57623, 0, 0, 1),
  (201, 4, 'Trophy of the Fearful Forest', 57624, 0, 0, 1),
  (201, 5, 'Trophy of the Fearful Forest', 57625, 0, 0, 1),
  (202, 1, 'Trophy of the House', 57626, 39, 70, 1),
  (202, 2, 'Trophy of the House', 57627, 0, 0, 1),
  (202, 3, 'Trophy of the House', 57628, 0, 0, 1),
  (202, 4, 'Trophy of the House', 57629, 0, 0, 1),
  (202, 5, 'Trophy of the House', 57630, 0, 0, 1),
  (203, 1, 'Trophy of the Rooms', 57631, 39, 70, 1),
  (203, 2, 'Trophy of the Rooms', 57632, 0, 0, 1),
  (203, 3, 'Trophy of the Rooms', 57633, 0, 0, 1),
  (203, 4, 'Trophy of the Rooms', 57634, 0, 0, 1),
  (203, 5, 'Trophy of the Rooms', 57635, 0, 0, 1),
  (204, 1, 'Trophy of the Garden Path', 57636, 31, 70, 1),
  (204, 2, 'Trophy of the Garden Path', 57637, 0, 0, 1),
  (204, 3, 'Trophy of the Garden Path', 57638, 0, 0, 1),
  (204, 4, 'Trophy of the Garden Path', 57639, 0, 0, 1),
  (204, 5, 'Trophy of the Garden Path', 57640, 0, 0, 1),
  (205, 1, 'Trophy of the Bookkeeper', 57641, 101, 70, 1),
  (205, 2, 'Trophy of the Bookkeeper', 57642, 0, 0, 1),
  (205, 3, 'Trophy of the Bookkeeper', 57643, 0, 0, 1),
  (205, 4, 'Trophy of the Bookkeeper', 57644, 0, 0, 1),
  (205, 5, 'Trophy of the Bookkeeper', 57645, 0, 0, 1),
  (206, 1, 'Trophy of Dank Waters', 57646, 16, 70, 1),
  (206, 2, 'Trophy of Dank Waters', 57647, 0, 0, 1),
  (206, 3, 'Trophy of Dank Waters', 57648, 0, 0, 1),
  (206, 4, 'Trophy of Dank Waters', 57649, 0, 0, 1),
  (206, 5, 'Trophy of Dank Waters', 57650, 0, 0, 1),
  (207, 1, 'Trophy of Burning Towers', 57651, 101, 70, 1),
  (207, 2, 'Trophy of Burning Towers', 57652, 0, 0, 1),
  (207, 3, 'Trophy of Burning Towers', 57653, 0, 0, 1),
  (207, 4, 'Trophy of Burning Towers', 57654, 0, 0, 1),
  (207, 5, 'Trophy of Burning Towers', 57655, 0, 0, 1),
  (208, 1, 'Trophy of Dreams', 57656, 40, 70, 1),
  (208, 2, 'Trophy of Dreams', 57657, 0, 0, 1),
  (208, 3, 'Trophy of Dreams', 57658, 0, 0, 1),
  (208, 4, 'Trophy of Dreams', 57659, 0, 0, 1),
  (208, 5, 'Trophy of Dreams', 57660, 0, 0, 1),
  (209, 1, 'Trophy of Sleep', 57661, 13, 70, 1),
  (209, 2, 'Trophy of Sleep', 57662, 0, 0, 1),
  (209, 3, 'Trophy of Sleep', 57663, 0, 0, 1),
  (209, 4, 'Trophy of Sleep', 57664, 0, 0, 1),
  (209, 5, 'Trophy of Sleep', 57665, 0, 0, 1),
  (210, 1, 'Trophy of the Ice Spiral', 57666, 39, 70, 1),
  (210, 2, 'Trophy of the Ice Spiral', 57667, 0, 0, 1),
  (210, 3, 'Trophy of the Ice Spiral', 57668, 0, 0, 1),
  (210, 4, 'Trophy of the Ice Spiral', 57669, 0, 0, 1),
  (210, 5, 'Trophy of the Ice Spiral', 57670, 0, 0, 1),
  (211, 1, 'Trophy of Phylacteries', 57671, 39, 70, 1),
  (211, 2, 'Trophy of Phylacteries', 57672, 0, 0, 1),
  (211, 3, 'Trophy of Phylacteries', 57673, 0, 0, 1),
  (211, 4, 'Trophy of Phylacteries', 57674, 0, 0, 1),
  (211, 5, 'Trophy of Phylacteries', 57675, 0, 0, 1),
  (212, 1, 'Trophy of Fearful Dreams', 57676, 8, 70, 1),
  (212, 2, 'Trophy of Fearful Dreams', 57677, 0, 0, 1),
  (212, 3, 'Trophy of Fearful Dreams', 57678, 0, 0, 1),
  (212, 4, 'Trophy of Fearful Dreams', 57679, 0, 0, 1),
  (212, 5, 'Trophy of Fearful Dreams', 57680, 0, 0, 1),
  (111, 1, 'Empowered Trophy of Hardened Steel', 0, 225, 90, 1),
  (112, 1, 'Empowered Trophy of War and Flame', 0, 185, 90, 1),
  (113, 1, 'Empowered Trophy of Icy Shielding', 0, 0, 0, 1),
  (114, 1, 'Empowered Trophy of the Coral Ophidian', 0, 0, 0, 1),
  (115, 1, 'Empowered Trophy of the Ravenous Beast', 0, 400, 90, 1),
  (116, 1, 'Empowered Trophy of Resplendent Purity', 0, 0, 0, 1),
  (117, 1, 'Empowered Trophy of Devout Worship', 0, 0, 0, 1),
  (118, 1, 'Empowered Trophy of the Flowing Wind', 0, 0, 0, 1),
  (119, 1, 'Empowered Trophy of Order and Law', 0, 200, 90, 1),
  (120, 1, 'Empowered Trophy of Alsa Thel', 0, 350, 0, 1),
  (121, 1, 'Trophy of Expanding Life', 0, 80, 85, 1),
  (122, 1, 'Trophy of the Skirmisher', 0, 50, 85, 1),
  (123, 1, 'Trophy of the Careful Combatant', 0, 50, 85, 1),
  (124, 1, 'Trophy of Foresight', 0, 50, 85, 1),
  (125, 1, 'Trophy of the Retaliator', 0, 50, 85, 1),
  (213, 1, 'Trophy of the Landing', 68733, 250, 95, 1),
  (214, 1, 'Trophy of the Waste', 68734, 150, 95, 1),
  (215, 1, 'Trophy of the Caverns', 68735, 150, 95, 1),
  (216, 1, 'Trophy of the Giant', 68736, 75, 95, 1),
  (217, 1, 'Trophy of the Tree', 68737, 250, 95, 1),
  (218, 1, 'Trophy of the Breeding Grounds', 68738, 250, 95, 1),
  (127, 1, 'Trophy of Filth', 71288, 60, 90, 1),
  (128, 1, 'Trophy of the Fist', 71289, 200, 90, 1),
  (129, 1, 'Trophy of the Eye', 71290, 215, 90, 1),
  (130, 1, 'Trophy of the Unspoken', 71291, 215, 90, 1),
  (131, 1, 'Trophy of Danela', 71292, 0, 0, 1),
  (132, 1, 'Trophy of Tormax', 71293, 375, 90, 1),
  (133, 1, 'Trophy of Evantil', 71294, 180, 90, 1),
  (134, 1, 'Trophy of Grelleth', 71295, 200, 90, 1),
  (135, 1, 'Trophy of Marnek', 71296, 0, 0, 1);

SELECT 'v540_guild_trophies' AS k,
  (SELECT COUNT(*) FROM nms_guild_trophy_catalogue) AS catalogue,
  (SELECT COUNT(DISTINCT benefit_id) FROM nms_guild_trophy_catalogue) AS benefits;
)GT540_0";
  return s;
}();
