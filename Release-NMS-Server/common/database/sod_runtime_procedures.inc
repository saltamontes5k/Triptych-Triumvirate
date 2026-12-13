// Generated 2026-12-12 from utils/sql/20261212_sod_runtime_procedures_v556.sql (keep in sync).
inline const std::string kSodRuntimeProceduresV556 = [] {
  std::string s;
  s += R"P556_0(-- v556 (2026-12-12) -- SoD progression runtime prerequisites: the four raid
-- receipt stored procedures the staged upstream Lua raid modules CALL to write
-- their receipt tables. Schema-only: no rows, no rules, no tasks enabled.
--
-- Source of truth: docs/sod-vfg-runtime-port.md and the upstream migrations
--   migrations/sod-void-g/VOID-G-R63-RECEIPT-SCHEMA.sql
--   migrations/rof2-may-tier2-raids/TIER2-RECEIPT-SCHEMA.sql
--   migrations/rof2-may-tier3-raids/TIER3-RECEIPT-SCHEMA.sql
--   migrations/rof2-corrupted-tov/CORRUPTED-TOV-RECEIPT-SCHEMA.sql
-- The seven receipt tables already exist (v548/v554) and match the upstream
-- column shapes. Re-applying drops and recreates each procedure, which is safe:
-- the procedures have no state and no caller runs while the SoD rules are off.
--
-- Twin: utils/sql/20261212_sod_runtime_procedures_v556.sql.

SET NAMES utf8mb4;

DROP TEMPORARY TABLE IF EXISTS `_v556_proc_check`;
CREATE TEMPORARY TABLE `_v556_proc_check` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v556_proc_check` VALUES ((
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema = DATABASE()
     AND table_name IN ('sod_void_g_raid_events','sod_void_g_raid_victories',
       'rof_tier_one_raid_victories','rof_tier_two_raid_events','rof_tier_two_raid_victories',
       'rof_tier_three_raid_events','rof_tier_three_raid_victories',
       'rof_corrupted_tov_raid_events','rof_corrupted_tov_raid_victories')) = 9
  AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema = DATABASE()
       AND ((table_name='dynamic_zones' AND column_name IN ('id','instance_id','type','uuid','name'))
         OR (table_name='instance_list' AND column_name IN ('id','zone','version','never_expires','expire_at'))
         OR (table_name='dynamic_zone_members' AND column_name IN ('dynamic_zone_id','character_id')))) = 12
  AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema = DATABASE()
       AND table_name='rof_tier_two_raid_victories' AND column_name='granted_at') = 1
  AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema = DATABASE()
       AND table_name='rof_tier_three_raid_victories' AND column_name='granted_at') = 1
  AND (SELECT COUNT(*) FROM information_schema.columns WHERE table_schema = DATABASE()
       AND table_name='rof_corrupted_tov_raid_victories' AND column_name='granted_at') = 1
));
DROP TEMPORARY TABLE `_v556_proc_check`;

DROP PROCEDURE IF EXISTS `record_sod_void_g_raid_event`;
DROP PROCEDURE IF EXISTS `record_rof_tier_two_raid_event`;
DROP PROCEDURE IF EXISTS `record_rof_tier_three_raid_event`;
DROP PROCEDURE IF EXISTS `record_rof_corrupted_tov_raid_event`;

CREATE PROCEDURE record_sod_void_g_raid_event(
    IN p_zone_id INT UNSIGNED, IN p_uuid CHAR(36), IN p_template INT UNSIGNED,
    IN p_event INT UNSIGNED, IN p_instance INT UNSIGNED, IN p_count INT UNSIGNED, IN p_members VARCHAR(600)
)
SQL SECURITY INVOKER
BEGIN
    DECLARE v_locked_zone INT UNSIGNED DEFAULT NULL;
    DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
    IF NOT ((p_template=921196 AND p_event BETWEEN 304127020 AND 304127022)
        OR (p_template=921197 AND p_event BETWEEN 304127023 AND 304127029))
        OR p_instance NOT BETWEEN 1 AND 65535 THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Unknown Discord raid event';
    END IF;
    IF p_count NOT BETWEEN 1 AND 54 OR p_members NOT REGEXP '^[1-9][0-9]*(,[1-9][0-9]*)*$'
        OR LENGTH(p_members)-LENGTH(REPLACE(p_members,',',''))+1 <> p_count THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Invalid Discord raid victory roster';
    END IF;

    START TRANSACTION;
    SELECT z.id INTO v_locked_zone
    FROM dynamic_zones z JOIN instance_list i ON i.id=z.instance_id
    WHERE z.id=p_zone_id AND BINARY z.uuid=BINARY p_uuid AND z.instance_id=p_instance
      AND z.type=1 AND ((p_template=921196 AND i.zone=470 AND BINARY z.name='Korafax, Home of the Riders')
          OR (p_template=921197 AND i.zone=471 AND BINARY z.name='Citadel of the Worldslayer'))
      AND i.version=41 AND (i.never_expires=1 OR i.expire_at>UNIX_TIMESTAMP())
    FOR UPDATE;
    IF v_locked_zone IS NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Discord raid expedition identity or lifetime changed';
    END IF;

    IF p_template=921197 AND p_event>304127023 AND NOT EXISTS (
        SELECT 1 FROM sod_void_g_raid_events
        WHERE dz_uuid=p_uuid AND template_id=p_template AND instance_id=p_instance AND event_id=p_event-1
    ) THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='The preceding Tower event is required in this expedition';
    END IF;

    INSERT INTO sod_void_g_raid_events(dz_uuid,template_id,event_id,instance_id,won_at)
    VALUES(p_uuid,p_template,p_event,p_instance,UNIX_TIMESTAMP());
    INSERT INTO sod_void_g_raid_victories(dz_uuid,template_id,event_id,instance_id,character_id)
    SELECT p_uuid,p_template,p_event,p_instance,m.character_id
    FROM dynamic_zone_members m
    WHERE m.dynamic_zone_id=p_zone_id AND FIND_IN_SET(m.character_id,p_members)>0;
    IF ROW_COUNT()<>p_count THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Discord raid victory roster changed; try again';
    END IF;
    COMMIT;
END;

CREATE PROCEDURE record_rof_tier_two_raid_event(
    IN p_zone_id INT UNSIGNED, IN p_uuid CHAR(36), IN p_template INT UNSIGNED,
    IN p_event INT UNSIGNED, IN p_instance INT UNSIGNED, IN p_count INT UNSIGNED, IN p_members VARCHAR(600)
)
SQL SECURITY INVOKER
BEGIN
    DECLARE v_locked_zone INT UNSIGNED DEFAULT NULL;
    DECLARE v_zone SMALLINT UNSIGNED;
    DECLARE v_version SMALLINT UNSIGNED;
    DECLARE v_name VARCHAR(128);
    DECLARE EXIT HANDLER FOR SQLEXCEPTION
    BEGIN
        ROLLBACK;
        RESIGNAL;
    END;

    CASE p_template
        WHEN 921120 THEN SET v_zone=757, v_version=31, v_name='A Feast for Zalikor';
        WHEN 921121 THEN SET v_zone=757, v_version=32, v_name='Velishan''s Revenge';
        WHEN 921122 THEN SET v_zone=758, v_version=31, v_name='Heart of the Oak';
        WHEN 921123 THEN SET v_zone=759, v_version=31, v_name='Grelleth, Her Majesty the Queen';
        WHEN 921124 THEN SET v_zone=760, v_version=31, v_name='A Matter of Life and Death';
        WHEN 921125 THEN SET v_zone=753, v_version=31, v_name='Valley of King Xorbb';
        ELSE SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Unknown Tier 2 expedition';
    END CASE;

    IF p_count NOT BETWEEN 1 AND 54 OR p_members NOT REGEXP '^[1-9][0-9]*(,[1-9][0-9]*)*$'
        OR LENGTH(p_members)-LENGTH(REPLACE(p_members,',',''))+1 <> p_count THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Invalid Tier 2 victory roster';
    END IF;

    START TRANSACTION;

    SELECT z.id INTO v_locked_zone
    FROM dynamic_zones z
    JOIN instance_list i ON i.id=z.instance_id
    WHERE z.id=p_zone_id AND BINARY z.uuid=BINARY p_uuid AND z.instance_id=p_instance
      AND z.type=1 AND BINARY z.name=BINARY v_name AND i.zone=v_zone AND i.version=v_version
      AND (i.never_expires=1 OR i.expire_at>UNIX_TIMESTAMP())
    FOR UPDATE;
    IF v_locked_zone IS NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Tier 2 expedition identity or lifetime changed';
    END IF;

    IF p_event IN (304122007,304122008) AND NOT EXISTS (
        SELECT 1 FROM rof_tier_two_raid_events
        WHERE dz_uuid=p_uuid AND template_id=p_template AND event_id=p_event-1 AND instance_id=p_instance
    ) THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Earlier Xorbb event is incomplete in this expedition';
    END IF;

    INSERT INTO rof_tier_two_raid_events (dz_uuid,template_id,event_id,instance_id,won_at)
    VALUES (p_uuid,p_template,p_event,p_instance,UNIX_TIMESTAMP());

    INSERT INTO rof_tier_two_raid_victories (dz_uuid,template_id,event_id,instance_id,character_id)
    SELECT p_uuid,p_template,p_event,p_instance,m.character_id
    FROM dynamic_zone_members m
    WHERE m.dynamic_zone_id=p_zone_id AND FIND_IN_SET(m.character_id,p_members)>0
      AND (CASE WHEN p_template=921125 THEN (
          SELECT COUNT(DISTINCT event_id) FROM rof_tier_two_raid_victories
          WHERE character_id=m.character_id AND event_id IN (304122001,304122003,304122004,304122005)
      )=4 ELSE (
          SELECT COUNT(DISTINCT template_id) FROM rof_tier_one_raid_victories
          WHERE character_id=m.character_id AND template_id IN (921100,921101,921102,921103)
      )=4 END);
    IF ROW_COUNT()<>p_count THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Tier 2 victory roster changed; try again';
    END IF;

    COMMIT;
END;

CREATE PROCEDURE record_rof_tier_three_raid_event(
    IN p_zone_id INT UNSIGNED, IN p_uuid CHAR(36), IN p_template INT UNSIGNED,
    IN p_event INT UNSIGNED, IN p_instance INT UNSIGNED, IN p_count INT UNSIGNED, IN p_members VARCHAR(600)
)
SQL SECURITY INVOKER
BEGIN
    DECLARE v_locked_zone INT UNSIGNED DEFAULT NULL;
    DECLARE v_zone SMALLINT UNSIGNED;
    DECLARE v_name VARCHAR(128);
    DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;

    CASE p_template
        WHEN 921140 THEN SET v_zone=763, v_name='Champions of the People';
        WHEN 921141 THEN SET v_zone=764, v_name='Dispelling the Shadows';
        ELSE SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Unknown Tier 3 expedition';
    END CASE;

    IF p_count NOT BETWEEN 1 AND 54 OR p_members NOT REGEXP '^[1-9][0-9]*(,[1-9][0-9]*)*$'
        OR LENGTH(p_members)-LENGTH(REPLACE(p_members,',',''))+1 <> p_count THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Invalid Tier 3 victory roster';
    END IF;

    START TRANSACTION;
    SELECT z.id INTO v_locked_zone
    FROM dynamic_zones z
    JOIN instance_list i ON i.id=z.instance_id
    WHERE z.id=p_zone_id AND BINARY z.uuid=BINARY p_uuid AND z.instance_id=p_instance
      AND z.type=1 AND BINARY z.name=BINARY v_name AND i.zone=v_zone AND i.version=31
      AND (i.never_expires=1 OR i.expire_at>UNIX_TIMESTAMP())
    FOR UPDATE;
    IF v_locked_zone IS NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Tier 3 expedition identity or lifetime changed';
    END IF;

    INSERT INTO rof_tier_three_raid_events (dz_uuid,template_id,event_id,instance_id,won_at)
    VALUES (p_uuid,p_template,p_event,p_instance,UNIX_TIMESTAMP());

    INSERT INTO rof_tier_three_raid_victories (dz_uuid,template_id,event_id,instance_id,character_id)
    SELECT p_uuid,p_template,p_event,p_instance,m.character_id
    FROM dynamic_zone_members m
    WHERE m.dynamic_zone_id=p_zone_id AND FIND_IN_SET(m.character_id,p_members)>0
      AND (SELECT COUNT(DISTINCT event_id) FROM rof_tier_two_raid_victories
           WHERE character_id=m.character_id AND template_id=921125
           AND event_id IN (304122006,304122007,304122008))=3
      AND (p_template=921140 OR EXISTS (
          SELECT 1 FROM rof_tier_three_raid_victories
          WHERE character_id=m.character_id AND template_id=921140 AND event_id=304123001
      ));
    IF ROW_COUNT()<>p_count THEN
)P556_0";
  s += R"P556_1(        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Tier 3 victory roster changed; try again';
    END IF;

    COMMIT;
END;

CREATE PROCEDURE record_rof_corrupted_tov_raid_event(
    IN p_zone_id INT UNSIGNED, IN p_uuid CHAR(36), IN p_template INT UNSIGNED,
    IN p_event INT UNSIGNED, IN p_instance INT UNSIGNED, IN p_count INT UNSIGNED, IN p_members VARCHAR(600)
)
SQL SECURITY INVOKER
BEGIN
    DECLARE v_locked_zone INT UNSIGNED DEFAULT NULL;
    DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
    IF p_template<>921180 OR p_event NOT BETWEEN 304125001 AND 304125013 THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Unknown Corrupted Temple event';
    END IF;
    IF p_count NOT BETWEEN 1 AND 54 OR p_members NOT REGEXP '^[1-9][0-9]*(,[1-9][0-9]*)*$'
        OR LENGTH(p_members)-LENGTH(REPLACE(p_members,',',''))+1 <> p_count THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Invalid Corrupted Temple victory roster';
    END IF;

    START TRANSACTION;
    SELECT z.id INTO v_locked_zone
    FROM dynamic_zones z JOIN instance_list i ON i.id=z.instance_id
    WHERE z.id=p_zone_id AND BINARY z.uuid=BINARY p_uuid AND z.instance_id=p_instance
      AND z.type=1 AND BINARY z.name=BINARY 'Corrupted Temple of Veeshan'
      AND i.zone=124 AND i.version=31 AND (i.never_expires=1 OR i.expire_at>UNIX_TIMESTAMP())
    FOR UPDATE;
    IF v_locked_zone IS NULL THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Corrupted Temple expedition identity or lifetime changed';
    END IF;

    INSERT INTO rof_corrupted_tov_raid_events(dz_uuid,template_id,event_id,instance_id,won_at)
    VALUES(p_uuid,p_template,p_event,p_instance,UNIX_TIMESTAMP());
    INSERT INTO rof_corrupted_tov_raid_victories(dz_uuid,template_id,event_id,instance_id,character_id)
    SELECT p_uuid,p_template,p_event,p_instance,m.character_id
    FROM dynamic_zone_members m
    WHERE m.dynamic_zone_id=p_zone_id AND FIND_IN_SET(m.character_id,p_members)>0;
    IF ROW_COUNT()<>p_count THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Corrupted Temple victory roster changed; try again';
    END IF;
    COMMIT;
END;

DROP TEMPORARY TABLE IF EXISTS `_v556_proc_post`;
CREATE TEMPORARY TABLE `_v556_proc_post` (ok TINYINT CHECK (ok = 1));
INSERT INTO `_v556_proc_post` VALUES ((
  (SELECT COUNT(*) FROM information_schema.routines WHERE routine_schema = DATABASE()
     AND routine_type = 'PROCEDURE' AND routine_name IN
       ('record_sod_void_g_raid_event','record_rof_tier_two_raid_event',
        'record_rof_tier_three_raid_event','record_rof_corrupted_tov_raid_event')) = 4
));
DROP TEMPORARY TABLE `_v556_proc_post`;

)P556_1";
  return s;
}();
