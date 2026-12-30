// Generated 2026-12-30 from utils/sql/20261230_fork_missing_spell_vendors_v635.sql (keep in sync).
// Ported from Russianranger/Triptych-Triumvirate fork fix F147 (rr/main tip d3b4e7162).
inline const std::string kForkMissingSpellVendorsV635 = [] {
  std::string s;
  s += R"LVL85V635_0(-- v635 (2026-12-30) -- Missing spell and tome vendors (fork F147).
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F147:
--   Release-NMS-Server/utils/sql/fork/2026_12_22_missing_spell_vendors.sql
--   (rr/main tip d3b4e7162). Original fork notes follow.
--
-- Twin: utils/sql/20261230_fork_missing_spell_vendors_v635.sql (keep in sync).
-- Compiled include: common/database/fork_missing_spell_vendors_v635.inc.
-- Rollback: utils/sql/20261230_fork_missing_spell_vendors_v635_rollback.sql.
-- The fork's read-only VERIFY query is the manifest check (kept out of
-- this write body).
--
-- Local live preflight (custom 629): all 74 (merchant, slot, item) pairs are
-- free and insert. They cover 63 distinct items; 62 were unsold before (one
-- item is already sold by another merchant). The fork VERIFY returns 62 rows
-- before and 0 after.
--
-- F147. Rank I spells and tomes that nothing gives out: 57 of the 69 Underfoot ones
-- (levels 83 to 85), three Ranger ones (71 to 73), Summon Cauldron of Endless Goods, and
-- Eradicate Poison and Disease. No merchant, drop, recipe or script has them in the
-- December 1 release. The Plane of Knowledge class merchants now sell them: the spell
-- merchants, and the tome merchants for combat abilities. Price is the item's own.
-- Slots 250 and up: past the lists upstream has here (128 at most), with room left for what
-- players sell, which goes behind the last stocked slot (a merchant shows 500). An item the
-- merchant already sells is left alone.

INSERT INTO merchantlist (merchantid, slot, item, faction_required, classes_required, probability)
SELECT s.merchant, s.slot, i.id, -100, 65535, 100
  FROM (SELECT 202156 AS merchant, 250 AS slot, 119621 AS item UNION ALL SELECT 202156, 251, 119624 UNION ALL SELECT 202156, 252, 119715
        UNION ALL SELECT 202158, 250, 119576 UNION ALL SELECT 202158, 251, 119579 UNION ALL SELECT 202158, 252, 119703
        UNION ALL SELECT 202161, 250, 119709 UNION ALL SELECT 202175, 250, 119676 UNION ALL SELECT 202175, 251, 119679
        UNION ALL SELECT 202175, 252, 119670 UNION ALL SELECT 202175, 253, 119727 UNION ALL SELECT 202180, 250, 17795
        UNION ALL SELECT 202180, 251, 17794 UNION ALL SELECT 202180, 252, 119649 UNION ALL SELECT 202180, 253, 119658
        UNION ALL SELECT 202180, 254, 119661 UNION ALL SELECT 202180, 255, 119721 UNION ALL SELECT 202185, 250, 119733
        UNION ALL SELECT 202185, 251, 119640 UNION ALL SELECT 202185, 252, 119718 UNION ALL SELECT 202190, 250, 78426
        UNION ALL SELECT 202190, 251, 78423 UNION ALL SELECT 202190, 252, 78414 UNION ALL SELECT 202190, 253, 17794
        UNION ALL SELECT 202190, 254, 17795 UNION ALL SELECT 202190, 255, 119612 UNION ALL SELECT 202190, 256, 119609
        UNION ALL SELECT 202190, 257, 119712 UNION ALL SELECT 202195, 250, 17794 UNION ALL SELECT 202195, 251, 17795
        UNION ALL SELECT 202195, 252, 119603 UNION ALL SELECT 202195, 253, 119606 UNION ALL SELECT 202195, 254, 119730
        UNION ALL SELECT 202200, 250, 17795 UNION ALL SELECT 202200, 251, 119594 UNION ALL SELECT 202200, 252, 119597
        UNION ALL SELECT 202200, 253, 119585 UNION ALL SELECT 202200, 254, 119706 UNION ALL SELECT 202205, 250, 118573
        UNION ALL SELECT 202205, 251, 119573 UNION ALL SELECT 202205, 252, 119570 UNION ALL SELECT 202205, 253, 119564
        UNION ALL SELECT 202205, 254, 119700 UNION ALL SELECT 202210, 250, 119561 UNION ALL SELECT 202210, 251, 119555
        UNION ALL SELECT 202210, 252, 119540 UNION ALL SELECT 202210, 253, 119697 UNION ALL SELECT 202215, 250, 17794
        UNION ALL SELECT 202215, 251, 17795 UNION ALL SELECT 202215, 252, 119534 UNION ALL SELECT 202215, 253, 119531
        UNION ALL SELECT 202215, 254, 119537 UNION ALL SELECT 202215, 255, 119694 UNION ALL SELECT 202220, 250, 17794
        UNION ALL SELECT 202220, 251, 17795 UNION ALL SELECT 202220, 252, 119518 UNION ALL SELECT 202220, 253, 119527
        UNION ALL SELECT 202220, 254, 119506 UNION ALL SELECT 202220, 255, 119691 UNION ALL SELECT 202225, 250, 17795
        UNION ALL SELECT 202225, 251, 17794 UNION ALL SELECT 202225, 252, 119485 UNION ALL SELECT 202225, 253, 119476
        UNION ALL SELECT 202225, 254, 119685 UNION ALL SELECT 202230, 250, 119467 UNION ALL SELECT 202230, 251, 119473
        UNION ALL SELECT 202230, 252, 119682 UNION ALL SELECT 202288, 250, 119503 UNION ALL SELECT 202288, 251, 119491
        UNION ALL SELECT 202288, 252, 119688 UNION ALL SELECT 202308, 250, 119633 UNION ALL SELECT 202310, 250, 119664
        UNION ALL SELECT 202310, 251, 119667 UNION ALL SELECT 202310, 252, 119724) AS s
  JOIN items AS i ON i.id = s.item
 WHERE NOT EXISTS (SELECT 1 FROM merchantlist AS m WHERE m.merchantid = s.merchant AND (m.item = s.item OR m.slot = s.slot));
)LVL85V635_0";
  return s;
}();
