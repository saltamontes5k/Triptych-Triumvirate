// Generated 2026-12-30 from utils/sql/20261230_fork_seeds_raid_chests_v634.sql (keep in sync).
// Ported from Russianranger/Triptych-Triumvirate fork fix F145 (rr/main tip d3b4e7162).
inline const std::string kForkSeedsRaidChestsV634 = [] {
  std::string s;
  s += R"LVL85V634_0(-- v634 (2026-12-30) -- Seeds raid chest loot (fork F145), lootdrop block renumbered.
--
-- Ported from Russianranger/Triptych-Triumvirate fork fix F145:
--   Release-NMS-Server/utils/sql/fork/2026_12_22_seeds_raid_chests.sql
--   (rr/main tip d3b4e7162). Original fork notes follow.
--
-- Twin: utils/sql/20261230_fork_seeds_raid_chests_v634.sql (keep in sync).
-- Compiled include: common/database/fork_seeds_raid_chests_v634.inc.
-- Rollback: utils/sql/20261230_fork_seeds_raid_chests_v634_rollback.sql.
-- The fork's read-only VERIFY query is the manifest check (kept out of
-- this write body).
--
-- Local ID adaptation: live peq at custom 629 owns lootdrop 1710003001
-- (tipt_keyroom_cell_c, v627) inside the fork 1710003000..1710003901 block,
-- and loottable 1710003000 (tipt_a_mastruq_decapitator_keyroom). This port
-- moves F145 lootdrops one million higher to 1711003000..1711003901, which
-- was verified empty (no lootdrop or loottable rows in 1711000000..1711999999).
-- The new block is used consistently in inserts, lootdrop entries, loottable
-- links, retire DELETE, VERIFY and the rollback twin. F143 essence lootdrops
-- stay at 1710000000+ and are referenced unchanged.
-- The fork-range predicate is 1710000000..1710002901 plus
-- 1711003000..1711003901. Preflight (custom 629): the 20 chests match their
-- expected 1520011000+/1520011200+ tables and have no official items; the
-- migration adds 26 lootdrops, 267 lootdrop entries and 89 loottable links.
--
-- F145. Official loot for the 20 Seeds of Destruction raid chests (ten raids, normal
-- and hard mode). In the December 1 release each holds its Chronobine and one or two
-- vendor pieces. The raid items (106500 to 106869), the hard-mode items (107001 to
-- 107065) and every raid essence were in the database and dropped nowhere, so the raid
-- armor could not be made at all.
-- What was in a chest stays. Added, never the same item twice:
--   3 raid items from Rottrued, Bahgresh and Malarian, 4 from the Mindblight, 2 elsewhere
--   essences for two pieces of armor: Primeval from the Crystal Core, Eriak and the three
--   Korafax raids, Coeval from the Mindblight. Slots differ by raid, as on the drop lists
--   hard mode adds one hard-mode item and one more essence, Coeval from Korafax on
-- The six Citadel raids this server does not run have no chest, so their items join the
-- Mindblight's, and leftovers of the second and third tier join the Council, Eriak and
-- the Crystal Core.
-- Lootdrops: 1711003000 + 10 * chest + pool, chest 0 to 9 in chest id order, and
-- 1711003901 for hard mode. Essence lists are in the armor part file (F143). A chest
-- that upstream gives official loot is left to upstream.

INSERT INTO lootdrop (id, name)
SELECT 1711003000 + 10 * (n.id - 478740) + p.k, CONCAT('Fork raid ', n.name, ' ', p.k)
  FROM npc_types AS n
  JOIN (SELECT 1 AS k UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4) AS p
    ON p.k < 3 OR (p.k = 3 AND n.id IN (478740, 478741, 478747, 478748)) OR (p.k = 4 AND n.id = 478747)
 WHERE n.id BETWEEN 478740 AND 478749
   AND NOT EXISTS (SELECT 1 FROM lootdrop AS d WHERE d.id = 1711003000 + 10 * (n.id - 478740) + p.k);

INSERT INTO lootdrop (id, name)
SELECT s.id, 'Fork raid Seeds hard mode'
  FROM (SELECT 1711003901 AS id) AS s
 WHERE NOT EXISTS (SELECT 1 FROM lootdrop AS d WHERE d.id = s.id);

INSERT INTO lootdrop_entries (lootdrop_id, item_id, item_charges, equip_item, chance, multiplier)
SELECT 1711003000 + m.part, i.id, 1, 0, 10, 1
  FROM (SELECT 1 AS part, 106501 AS item UNION ALL SELECT 2, 106504 UNION ALL SELECT 3, 106507 UNION ALL SELECT 1, 106511 UNION ALL SELECT 2, 106514
        UNION ALL SELECT 3, 106517 UNION ALL SELECT 1, 106521 UNION ALL SELECT 2, 106524 UNION ALL SELECT 3, 106527 UNION ALL SELECT 1, 106529
        UNION ALL SELECT 2, 106531 UNION ALL SELECT 3, 106533 UNION ALL SELECT 1, 106535 UNION ALL SELECT 2, 106538 UNION ALL SELECT 3, 106539
        UNION ALL SELECT 11, 106502 UNION ALL SELECT 12, 106505 UNION ALL SELECT 13, 106508 UNION ALL SELECT 11, 106509 UNION ALL SELECT 12, 106512
        UNION ALL SELECT 13, 106515 UNION ALL SELECT 11, 106518 UNION ALL SELECT 12, 106519 UNION ALL SELECT 13, 106522 UNION ALL SELECT 11, 106525
        UNION ALL SELECT 12, 106536 UNION ALL SELECT 13, 106541 UNION ALL SELECT 11, 106542 UNION ALL SELECT 12, 106543 UNION ALL SELECT 13, 106544
        UNION ALL SELECT 21, 106600 UNION ALL SELECT 22, 106603 UNION ALL SELECT 21, 106606 UNION ALL SELECT 22, 106611 UNION ALL SELECT 21, 106612
        UNION ALL SELECT 22, 106614 UNION ALL SELECT 21, 106615 UNION ALL SELECT 22, 106601 UNION ALL SELECT 21, 106602 UNION ALL SELECT 22, 106604
        UNION ALL SELECT 21, 106605 UNION ALL SELECT 22, 106607 UNION ALL SELECT 21, 106608 UNION ALL SELECT 22, 106609 UNION ALL SELECT 21, 106610
        UNION ALL SELECT 22, 106613 UNION ALL SELECT 21, 106616 UNION ALL SELECT 31, 106702 UNION ALL SELECT 32, 106708 UNION ALL SELECT 31, 106712
        UNION ALL SELECT 32, 106721 UNION ALL SELECT 31, 106728 UNION ALL SELECT 32, 106737 UNION ALL SELECT 31, 106745 UNION ALL SELECT 32, 106752
        UNION ALL SELECT 31, 106758 UNION ALL SELECT 32, 106759 UNION ALL SELECT 31, 106703 UNION ALL SELECT 32, 106713 UNION ALL SELECT 31, 106723
        UNION ALL SELECT 32, 106730 UNION ALL SELECT 31, 106732 UNION ALL SELECT 32, 106738 UNION ALL SELECT 31, 106741 UNION ALL SELECT 32, 106747
        UNION ALL SELECT 31, 106760 UNION ALL SELECT 32, 106766 UNION ALL SELECT 41, 106705 UNION ALL SELECT 42, 106715 UNION ALL SELECT 41, 106722
        UNION ALL SELECT 42, 106724 UNION ALL SELECT 41, 106740 UNION ALL SELECT 42, 106742 UNION ALL SELECT 41, 106748 UNION ALL SELECT 42, 106755
        UNION ALL SELECT 41, 106764 UNION ALL SELECT 42, 106767 UNION ALL SELECT 51, 106706 UNION ALL SELECT 52, 106716 UNION ALL SELECT 51, 106719
        UNION ALL SELECT 52, 106725 UNION ALL SELECT 51, 106734 UNION ALL SELECT 52, 106743 UNION ALL SELECT 51, 106749 UNION ALL SELECT 52, 106756
        UNION ALL SELECT 51, 106765 UNION ALL SELECT 52, 106768 UNION ALL SELECT 61, 106707 UNION ALL SELECT 62, 106709 UNION ALL SELECT 61, 106711
        UNION ALL SELECT 62, 106717 UNION ALL SELECT 61, 106726 UNION ALL SELECT 62, 106735 UNION ALL SELECT 61, 106750 UNION ALL SELECT 62, 106753
        UNION ALL SELECT 61, 106757 UNION ALL SELECT 62, 106762 UNION ALL SELECT 71, 106800 UNION ALL SELECT 72, 106806 UNION ALL SELECT 73, 106808
        UNION ALL SELECT 74, 106813 UNION ALL SELECT 71, 106821 UNION ALL SELECT 72, 106832 UNION ALL SELECT 73, 106836 UNION ALL SELECT 74, 106860
        UNION ALL SELECT 71, 106861 UNION ALL SELECT 72, 106863 UNION ALL SELECT 73, 106801 UNION ALL SELECT 74, 106807 UNION ALL SELECT 71, 106814
        UNION ALL SELECT 72, 106816 UNION ALL SELECT 73, 106822 UNION ALL SELECT 74, 106827 UNION ALL SELECT 71, 106837 UNION ALL SELECT 72, 106853
        UNION ALL SELECT 73, 106857 UNION ALL SELECT 74, 106864 UNION ALL SELECT 71, 106802 UNION ALL SELECT 72, 106809 UNION ALL SELECT 73, 106817
        UNION ALL SELECT 74, 106823 UNION ALL SELECT 71, 106824 UNION ALL SELECT 72, 106828 UNION ALL SELECT 73, 106838 UNION ALL SELECT 74, 106858
        UNION ALL SELECT 71, 106862 UNION ALL SELECT 72, 106867 UNION ALL SELECT 73, 106803 UNION ALL SELECT 74, 106810 UNION ALL SELECT 71, 106818
        UNION ALL SELECT 72, 106825 UNION ALL SELECT 73, 106826 UNION ALL SELECT 74, 106829 UNION ALL SELECT 71, 106839 UNION ALL SELECT 72, 106849
        UNION ALL SELECT 73, 106855 UNION ALL SELECT 74, 106865 UNION ALL SELECT 71, 106804 UNION ALL SELECT 72, 106811 UNION ALL SELECT 73, 106815
        UNION ALL SELECT 74, 106819 UNION ALL SELECT 71, 106830 UNION ALL SELECT 72, 106834 UNION ALL SELECT 73, 106840 UNION ALL SELECT 74, 106850
        UNION ALL SELECT 71, 106856 UNION ALL SELECT 72, 106866 UNION ALL SELECT 73, 106805 UNION ALL SELECT 74, 106812 UNION ALL SELECT 71, 106820
        UNION ALL SELECT 72, 106831 UNION ALL SELECT 73, 106833 UNION ALL SELECT 74, 106835 UNION ALL SELECT 71, 106846 UNION ALL SELECT 72, 106851
        UNION ALL SELECT 73, 106859 UNION ALL SELECT 74, 106868 UNION ALL SELECT 71, 106841 UNION ALL SELECT 72, 106842 UNION ALL SELECT 73, 106843
        UNION ALL SELECT 74, 106844 UNION ALL SELECT 71, 106845 UNION ALL SELECT 72, 106847 UNION ALL SELECT 73, 106848 UNION ALL SELECT 74, 106852
        UNION ALL SELECT 71, 106854 UNION ALL SELECT 72, 106869 UNION ALL SELECT 81, 106503 UNION ALL SELECT 82, 106523 UNION ALL SELECT 83, 106516
        UNION ALL SELECT 81, 106526 UNION ALL SELECT 82, 106537 UNION ALL SELECT 83, 106520 UNION ALL SELECT 81, 106528 UNION ALL SELECT 82, 106540
        UNION ALL SELECT 83, 106510 UNION ALL SELECT 81, 106530 UNION ALL SELECT 82, 106513 UNION ALL SELECT 83, 106534 UNION ALL SELECT 81, 106500
        UNION ALL SELECT 82, 106506 UNION ALL SELECT 83, 106532 UNION ALL SELECT 91, 106700 UNION ALL SELECT 92, 106701 UNION ALL SELECT 91, 106710
        UNION ALL SELECT 92, 106718 UNION ALL SELECT 91, 106720 UNION ALL SELECT 92, 106727 UNION ALL SELECT 91, 106736 UNION ALL SELECT 92, 106744
        UNION ALL SELECT 91, 106751 UNION ALL SELECT 92, 106763 UNION ALL SELECT 91, 106704 UNION ALL SELECT 92, 106714 UNION ALL SELECT 91, 106729
        UNION ALL SELECT 92, 106731 UNION ALL SELECT 91, 106733 UNION ALL SELECT 92, 106739 UNION ALL SELECT 91, 106746 UNION ALL SELECT 92, 106754
        UNION ALL SELECT 91, 106761 UNION ALL SELECT 92, 106769) AS m
  JOIN items AS i ON i.id = m.item
 WHERE NOT EXISTS (SELECT 1 FROM lootdrop_entries AS e WHERE e.lootdrop_id = 1711003000 + m.part);

INSERT INTO lootdrop_entries (lootdrop_id, item_id, item_charges, equip_item, chance, multiplier)
SELECT 1711003901, i.id, 1, 0, 10, 1
  FROM items AS i
 WHERE i.id BETWEEN 107001 AND 107065
   AND NOT EXISTS (SELECT 1 FROM lootdrop_entries AS e WHERE e.lootdrop_id = 1711003901);

-- Normal chests are 478740 to 478749 (tables 1520011000 on), hard ones 60 ids later (tables 200 later).
INSERT INTO loottable_entries (loottable_id, lootdrop_id, multiplier, droplimit, mindrop, probability)
SELECT n.loottable_id, d.id, 1, 1, 1, 100
  FROM npc_types AS n
  JOIN lootdrop AS d ON d.id BETWEEN 1711003000 + 10 * ((n.id - 478740) % 60) AND 1711003009 + 10 * ((n.id - 478740) % 60)
 WHERE (n.id BETWEEN 478740 AND 478749 AND n.loottable_id = 1520011000 + n.id - 478740 OR n.id BETWEEN 478800 AND 478809 AND n.loottable_id = 1520011200 + n.id - 478800)
   AND NOT EXISTS (SELECT 1 FROM loottable_entries AS t JOIN lootdrop_entries AS e ON e.lootdrop_id = t.lootdrop_id
                    WHERE t.loottable_id = n.loottable_id AND e.item_id BETWEEN 106500 AND 106869)
   AND NOT EXISTS (SELECT 1 FROM loottable_entries AS x WHERE x.loottable_id = n.loottable_id AND x.lootdrop_id = d.id);

INSERT INTO loottable_entries (loottable_id, lootdrop_id, multiplier, droplimit, mindrop, probability)
SELECT n.loottable_id, 1711003901, 1, 1, 1, 100
  FROM npc_types AS n
)LVL85V634_0";
  s += R"LVL85V634_1( WHERE n.id BETWEEN 478800 AND 478809 AND n.loottable_id = 1520011200 + n.id - 478800
   AND NOT EXISTS (SELECT 1 FROM loottable_entries AS t JOIN lootdrop_entries AS e ON e.lootdrop_id = t.lootdrop_id
                    WHERE t.loottable_id = n.loottable_id AND e.item_id BETWEEN 107001 AND 107065)
   AND NOT EXISTS (SELECT 1 FROM loottable_entries AS x WHERE x.loottable_id = n.loottable_id AND x.lootdrop_id = 1711003901);

-- Essences. part is 10 * theme + prefix, as in the armor part file.
INSERT INTO loottable_entries (loottable_id, lootdrop_id, multiplier, droplimit, mindrop, probability)
SELECT n.loottable_id, 1710000000 + s.part, s.amount, 1, 1, 100
  FROM (SELECT 0 AS k, 1 AS hard, 45 AS part, 1 AS amount UNION ALL SELECT 1, 1, 45, 1 UNION ALL SELECT 2, 1, 45, 1 UNION ALL SELECT 8, 1, 45, 1
        UNION ALL SELECT 9, 0, 41, 2 UNION ALL SELECT 9, 1, 41, 2 UNION ALL SELECT 9, 1, 45, 1 UNION ALL SELECT 3, 0, 41, 1
        UNION ALL SELECT 3, 0, 42, 1 UNION ALL SELECT 3, 1, 41, 1 UNION ALL SELECT 3, 1, 42, 1 UNION ALL SELECT 3, 1, 45, 1
        UNION ALL SELECT 4, 0, 43, 1 UNION ALL SELECT 4, 0, 44, 1 UNION ALL SELECT 4, 1, 43, 1 UNION ALL SELECT 4, 1, 44, 1
        UNION ALL SELECT 4, 1, 55, 1 UNION ALL SELECT 5, 0, 43, 1 UNION ALL SELECT 5, 0, 44, 1 UNION ALL SELECT 5, 1, 43, 1
        UNION ALL SELECT 5, 1, 44, 1 UNION ALL SELECT 5, 1, 55, 1 UNION ALL SELECT 6, 0, 43, 1 UNION ALL SELECT 6, 0, 44, 1
        UNION ALL SELECT 6, 1, 43, 1 UNION ALL SELECT 6, 1, 44, 1 UNION ALL SELECT 6, 1, 55, 1 UNION ALL SELECT 7, 0, 55, 2
        UNION ALL SELECT 7, 1, 55, 3) AS s
  JOIN npc_types AS n ON n.id = 478740 + 60 * s.hard + s.k AND n.loottable_id = 1520011000 + 200 * s.hard + s.k
 WHERE NOT EXISTS (SELECT 1 FROM loottable_entries AS t JOIN lootdrop_entries AS e ON e.lootdrop_id = t.lootdrop_id
                    WHERE t.loottable_id = n.loottable_id AND e.item_id BETWEEN 103001 AND 103040)
   AND NOT EXISTS (SELECT 1 FROM loottable_entries AS x WHERE x.loottable_id = n.loottable_id AND x.lootdrop_id = 1710000000 + s.part);

DELETE FROM loottable_entries
 WHERE lootdrop_id BETWEEN 1711003000 AND 1711003901
   AND loottable_id IN (SELECT d.id FROM (SELECT DISTINCT t.loottable_id AS id FROM loottable_entries AS t JOIN lootdrop_entries AS e ON e.lootdrop_id = t.lootdrop_id
                                           WHERE (e.item_id BETWEEN 106500 AND 106869 OR e.item_id BETWEEN 107001 AND 107065) AND t.lootdrop_id NOT BETWEEN 1710000000 AND 1710002901 AND t.lootdrop_id NOT BETWEEN 1711003000 AND 1711003901) AS d);

DELETE FROM loottable_entries
 WHERE lootdrop_id BETWEEN 1710000036 AND 1710000055
   AND loottable_id IN (SELECT d.id FROM (SELECT DISTINCT t.loottable_id AS id FROM loottable_entries AS t JOIN lootdrop_entries AS e ON e.lootdrop_id = t.lootdrop_id
                                           WHERE e.item_id BETWEEN 103001 AND 103040 AND t.lootdrop_id NOT BETWEEN 1710000000 AND 1710002901 AND t.lootdrop_id NOT BETWEEN 1711003000 AND 1711003901) AS d);
)LVL85V634_1";
  return s;
}();
