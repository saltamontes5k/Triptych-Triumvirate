// Generated 2026-12-27 from utils/sql/20261227_tutorial_class_tab_v621.sql (keep in sync).
inline const std::string kTutorialClassTabV621 = R"NMS621(-- v621 (2026-12-27) -- New-player journey + Class-tab follow-up.
--
--   * task 3 ("The journey of a thousand miles...") now names the live NPC
--     A Little Bird and the live item A Shimmering Writ, and points players at
--     the Inventory Class tab instead of guildmasters for extra classes;
--   * task 4 ("... begins with the first steps.") now speaks of rumors of
--     Lord Nagafen / Lady Vox instead of memories;
--   * Custom:HeroClassChangeCost defaults to 0 so the Class tab is genuinely
--     free, matching Big Bird's now-free class changes.
--
-- Gameplay side: Client::AddExtraClass credits task 3 activity 2 for every
-- class add (Class tab, guildmaster, #hero/#multiclass, Big Bird), and
-- bazaar/A_Big_Bird.pl no longer charges Triune of Fate to remove a class.
--
-- Idempotent: plain UPDATEs. The manifest check matches any old wording.
-- Twin of the v621 manifest entry (database_update_manifest_custom.cpp).
-- Rollback: utils/sql/20261227_tutorial_class_tab_v621_rollback.sql.

UPDATE `tasks`
SET `description` = 'Welcome to <font color=''#FF8000''>The Triptych Triumvirate</font>, let''s get started!<BR>[1,<br />You have a note in your pocket. You should read it. <br /><br />You have gained the Alternate Advancement ability ''<font color=''#FFFF00''>Bazaar and Back</font>'' for free. Use it to travel to the Bazaar.<br />][2,<br /><font color=''#FFFF00''>A Little Bird</font> is looking for the note to remind it of times long past. Find it near one of the Banks.<br />][3,<br />Open the <font color=''#FFFF00''>Class</font> tab of your Inventory window to gain up to two additional classes. You do not need to choose extra classes now, and you can add or remove classes from that tab at any time.<br />][4,<br />You should return to <font color=''#FFFF00''>A Little Bird</font>, which may have additional rewards for you, especially if you have gained new classes. You can return to it at any time for additional rewards from new classes, even after completing this Quest.<br />][5,<br /><font color=''#FFFF00''>Bazaar and Back</font> will transport you back to where ever you last used it.<br />][6,<br />Reach level 5 in order to embark on the next phase of your Journey<br />]'
WHERE `id` = 3;

UPDATE `task_activities`
SET `target_name` = 'A Little Bird', `item_list` = 'A Shimmering Writ', `description_override` = 'Deliver a Shimmering Writ to A Little Bird'
WHERE `taskid` = 3 AND `activityid` = 1;

UPDATE `task_activities`
SET `description_override` = 'Gain additional Classes from your Class tab'
WHERE `taskid` = 3 AND `activityid` = 2;

UPDATE `task_activities`
SET `target_name` = 'A Little Bird', `description_override` = 'Speak with A Little Bird'
WHERE `taskid` = 3 AND `activityid` = 3;

UPDATE `tasks`
SET `description` = 'Your journey continues!<br>[1,<br />Wear your <font color=''#00FF00''>Simple Ring of the Hero</font> in any equipment slot. Then open the <font color=''#FFFF00''>Evolution</font> tab of your Inventory window and activate the ring there so that it can grow.<br />][2,<br />Keep the ring worn and active: as you gain experience it will eventually upgrade into a <font color=''#007BFF''>Simple Ring of the Hero (Enchanted)</font>.<br />][3,<br />The upgraded ring arrives inactive. Wear it and activate it in the <font color=''#FFFF00''>Evolution</font> tab again, and it will eventually upgrade into a <font color=''#FF8000''>Simple Ring of the Hero (Legendary)</font>.<br />][4,<br />The Iron Law of adventuring is that you must grow in power to succeed. Reach at least Level 51, your apex of power until you are ready to progress.<br>][5,<br />Throughout Norrath and beyond you will meet <font color=''#FFFF00''>A Little Bird</font>. These small birds keep the way open to a private pocket dimension of the storied place they are bound to. A private dimension can be shared with up to five comrades, and it is the only place where the rumors you need to progress can be found.<br />][6,<br />Challenge <font color=''#FFFF00''>Lord Nagafen</font> in his lair, found in Lavastorm. You must do so inside a private instance opened by <font color=''#FFFF00''>A Little Bird</font>. When he falls, hail the little bird that rises from his remains so that it spreads the rumor of your victory.<br />][7,<br />Challenge <font color=''#FFFF00''>Lady Vox</font> in her lair, found in Everfrost. You must do so inside a private instance opened by <font color=''#FFFF00''>A Little Bird</font>. When she falls, hail the little bird that rises from her remains so that it spreads the rumor of your victory.<br />]'
WHERE `id` = 4;

UPDATE `task_activities`
SET `description_override` = 'Defeat Lord Nagafen and spread the rumor'
WHERE `taskid` = 4 AND `activityid` = 5;

UPDATE `task_activities`
SET `description_override` = 'Defeat Lady Vox and spread the rumor'
WHERE `taskid` = 4 AND `activityid` = 6;

UPDATE `rule_values`
SET `rule_value` = '0',
    `notes` = 'Platinum charged to a player for one class add or remove through the client Class tab (OP_HeroRequest 0x1401). Default 0 = free, matching the guildmasters and Big Bird''s free class changes. Staff (GM flag or GMAdmin+) are exempt from the fee and from MaxPlayerClasses. Quest/guildmaster/Big Bird paths are unaffected.'
WHERE `ruleset_id` = 1 AND `rule_name` = 'Custom:HeroClassChangeCost';

SELECT 'v621_tutorial_class_tab' AS k,
  (SELECT COUNT(*) FROM `tasks` WHERE `id` = 3 AND `description` LIKE '%A Little Bird%' AND `description` NOT LIKE '%First Ripple%' AND `description` LIKE '%Class%tab%' AND `description` NOT LIKE '%Guildmasters%') AS task3_text,
  (SELECT COUNT(*) FROM `task_activities` WHERE `taskid` = 3 AND `activityid` = 1 AND `target_name` = 'A Little Bird' AND `item_list` = 'A Shimmering Writ' AND `description_override` = 'Deliver a Shimmering Writ to A Little Bird') AS task3_delivery,
  (SELECT COUNT(*) FROM `task_activities` WHERE `taskid` = 3 AND `activityid` = 2 AND `description_override` = 'Gain additional Classes from your Class tab') AS task3_classes,
  (SELECT COUNT(*) FROM `task_activities` WHERE `taskid` = 3 AND `activityid` = 3 AND `target_name` = 'A Little Bird' AND `description_override` = 'Speak with A Little Bird') AS task3_return,
  (SELECT COUNT(*) FROM `tasks` WHERE `id` = 4 AND `description` LIKE '%rumors you need to progress%' AND `description` NOT LIKE '%memories%' AND `description` LIKE '%spreads the rumor of your victory%') AS task4_text,
  (SELECT COUNT(*) FROM `task_activities` WHERE `taskid` = 4 AND `activityid` IN (5,6) AND `description_override` LIKE '%spread the rumor%') AS task4_capstones,
  (SELECT COUNT(*) FROM `rule_values` WHERE `ruleset_id` = 1 AND `rule_name` = 'Custom:HeroClassChangeCost' AND `rule_value` = '0') AS free_class_tab;
)NMS621";
