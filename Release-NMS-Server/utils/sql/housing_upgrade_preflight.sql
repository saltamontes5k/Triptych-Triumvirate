-- Housing upgrade preflight (read-only): run BEFORE upgrading to the upstream housing stack.
-- Legacy NMS housing state is NOT migrated. If any of these counts are non-zero,
-- upgrading abandons that housing (start from scratch) or the operator must stay on
-- the previous NMS-capable release. See Release-NMS-Server/docs/housing-upgrade.md.
SELECT
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='nms_plot') AS has_nms_plot_table,
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='nms_house_item') AS has_nms_house_item_table,
  (SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='house') AS has_house_table;

-- Run the following only when the tables exist (the upgrade dump has them if you were on NMS housing):
-- SELECT 'nms_plot owned' AS legacy, COUNT(*) AS rows_ FROM nms_plot WHERE owner_char_id<>0 OR owner_guild_id<>0;
-- SELECT 'nms_house_item' AS legacy, COUNT(*) AS rows_ FROM nms_house_item;
-- SELECT 'nms_housing_realtor' AS legacy, COUNT(*) AS rows_ FROM nms_housing_realtor;
-- SELECT 'house' AS legacy, COUNT(*) AS rows_ FROM house;
-- SELECT 'nms_house_service' AS legacy, COUNT(*) AS rows_ FROM nms_house_service;
-- SELECT 'nms_house_template' AS legacy, COUNT(*) AS rows_ FROM nms_house_template;
-- SELECT 'nms_housing_placeable' AS legacy, COUNT(*) AS rows_ FROM nms_housing_placeable;
-- SELECT 'nms_guild_trophy_catalogue' AS legacy, COUNT(*) AS rows_ FROM nms_guild_trophy_catalogue;
--
-- Any non-zero count above => DO NOT silently upgrade. Back up, tell players, and
-- accept that the legacy housing starts from scratch; or stay on the old release.
