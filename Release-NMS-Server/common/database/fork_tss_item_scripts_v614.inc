// Generated 2026-12-26 from utils/sql/20261226_fork_tss_item_scripts_v614.sql (keep in sync).
inline const std::string kForkTssItemScriptsV614 = R"RF614(-- v614 (2026-12-26) -- Item script ids that pointed at missing scripts (fork F133).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F133 (fork commits
-- 720f13c22, a3760422f; guards hardened in 28666f04a). The server names an
-- item's script script_<scriptfileid> when scriptfileid is not 0, else its
-- charm file, else <item id>. Seven items carried a scriptfileid whose
-- script_<id> file does not exist, so the item-id scripts written for them
-- in Release-NMS-Quests/global/items never loaded. Set scriptfileid to 0 only
-- for the release (id, scriptfileid) pairs below while charmfile is empty, so
-- a local mapping is kept. Items are in shared memory: regenerate the item
-- cache after this migration.

UPDATE `items`
   SET `scriptfileid` = 0
 WHERE (`charmfile` IS NULL OR `charmfile` = '')
   AND ((`id` IN (37950, 37951, 37952, 37953) AND `scriptfileid` = 6782)
     OR (`id` = 87185 AND `scriptfileid` = 14939)
     OR (`id` = 87292 AND `scriptfileid` = 32767)
     OR (`id` = 88283 AND `scriptfileid` = 23544));

-- VERIFY (read-only): include absent targets.
SELECT 'F133 missing item or local mapping' AS `check`, e.id, i.Name, i.scriptfileid, i.charmfile
  FROM (SELECT 37950 AS id UNION ALL SELECT 37951 UNION ALL SELECT 37952 UNION ALL SELECT 37953
        UNION ALL SELECT 87185 UNION ALL SELECT 87292 UNION ALL SELECT 88283) e
  LEFT JOIN items i ON i.id=e.id
 WHERE i.id IS NULL OR i.scriptfileid <> 0 OR COALESCE(i.charmfile,'') <> '';
)RF614";
