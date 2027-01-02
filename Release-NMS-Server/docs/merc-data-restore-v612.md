# Mercenary content restore (v612) — 2026-12-25

## Symptom

After the housing rollout, an owned merc vanished from the roster and hiring any
Master/Legendary merc returned the client's "Mercenary failed to spawn!" message.

## What the data shows

Comparing the automatic peq backups fixes the timeline:

| backup | custom_version | merc_stats rows / npc types | merc_templates | merc_spell_list_entries | merchant templates / listings |
|---|---:|---:|---:|---:|---:|
| peq-2026-12-22 23:02 | 593 | 45,565 / 529 | 1,708 | 1,085 | 27 / 1,232 |
| peq-2026-12-23 02:30 | 600 | 30,685 / 409 | 1,222 | 1,025 | 31 / 1,831 |
| peq-2026-12-24 and 12-25 | 604-611 | same as 12-23 | 1,222 | 1,025 | 31 / 1,831 |

Changes in that 593->600 window (12-22 23:02 -> 12-23 02:30):

- `merc_stats`: -14,880 rows, including ALL proficiency 3/4 (Master/Legendary)
  stats and Journeyman III-V stats; 168 of 529 `merc_npc_types` had no stats.
- `merc_templates`: -486 (all ids >= 821, incl. 366 from v419 and the owned
  template 871 used by the tester's `mercs` row).
- `merc_npc_types`: -120 (ids 216-275 and 396-455), 69 of which left orphan
  stats rows behind.
- `merc_spell_list_entries`: -60, `merc_armorinfo`: -1.
- Re-exposed the four invisible contract brokers that v384 had withdrawn
  (merchant templates 28-31; listings rose 56 -> 60 / 99 / 110 / 155 / 160).
  Three of those shops exceed MAX_MERC=100, so `Handle_OP_MercenaryDataRequest`
  returns before sending any list (`if (mercCount > MAX_MERC) return;`).

Not caused by the housing port: the drift is already in the 12-23 backup, one
day before the first housing commit (`814b34a9`, 12-24 11:35). `housing_schema_v607.sql`
contains no `merc%` reference, and `zone/merc.cpp` + `zone/merc.h` are byte-identical
between origin/dev0 and main. The custom bot-brain source (`UseBotBrain`), the
`Custom:MercBotBrain` rule and its 16 spell-list rows are intact; the 60 lost
spell-list rows are higher-level entries the bot-brain profile also uses.

## Repair (v612)

`utils/sql/20261225_merc_restore_v612.sql` (twin; manifest entry 612) restores
the 15 static `merc_*` content tables from the 12-22 23:02 snapshot and re-runs
the v384 broker teardown for npcs 1500200100-103 / spawn2 45020092-95 /
spawngroups 60020085-88. It does NOT touch `mercs`, `merc_buffs` or any
housing/character table.

After: `merc_stats` 45,565; `merc_npc_types` 529; `merc_templates` 1,708;
`merc_spell_list_entries` 1,085; `merc_merchant_template_entries` 1,232;
`merc_merchant_entries` 59; `merc_merchant_templates` 27; `merc_armorinfo` 529;
`merc_weaponinfo` 788; `merc_inventory` 81.

Integrity checks on the restored data: 0 dangling listings, 0 templates with a
missing npc type, 0 npc types without stats, 0 orphan stats, max shop 56 (<= MAX_MERC),
templates 812 / 871 / 902 exist, merc_npc_type 74 has 85 level rows.

GM access is unchanged and still allowed by the code: `CheckCanHireMerc` skips
the `Custom:SoDMercTiers` tier cap when `GetGM()` (the `#gm on` flag) is set;
`Custom:SoDMercTiers` = true. With the stats restored GMs (and eligible players)
can hire all proficiency categories again.

## Applying it

- Live peq: applied manually 2026-12-25 21:0x ET; `db_version.custom_version` = 612.
  Pre-repair copies of the affected merc tables and the 4 broker rows are in
  `.tmp-merc-compare/` (local, not committed).
- Build: `rebuild_server.bat` compiles cleanly after splitting the SQL into
  <16 KB raw-string chunks (MSVC C2026); the earlier link failures were only
  LNK1104 from the running exes. With the maintainer's go-ahead the server was
  stopped, linked and restarted 2026-12-25 21:23 ET; `zone->merc_templates` is
  boot-loaded so the restart was required for the restored templates.

Rollback: restore `.tmp-merc-compare/pre_repair_merc_tables.sql` (plus the four
`pre_repair_broker_*.sql` files) and set `db_version.custom_version` back to 611.

## Post-restart verification (2026-12-25 ~21:40 ET)

- 35 zones up; 612 gate compiled into world/zone; world boot clean.
- Live RoF2 probe on the offline tester character `the tester` (level 6, account
  status 250, `#gm on` -> `#gm off`): anchored `Guardian_Norerd` (merchant
  entity 239, template 811 = Master Healer - Tier II), sent OP_MercenaryDataRequest
  then OP_MercenaryHire. Server log: `CheckCanHireMerc True for the tester`,
  `LoadMerc Successful for Bomico000 (the tester)`, `Spawn Mercenary Bomico000`,
  `SpawnMerc Success for the tester`. DB: `mercs` row 13, owner 64, slot 0,
  template 811, HP 526 / Mana 457 / Endurance 121. That is a Master
  (proficiency 3) hire succeeding on a GM flag through the existing `GetGM()`
  SoD-tier bypass. Template 903/904 (the 20:39 the owner failures) now have level-85
  stats as well.
- Test cleaned up: deleted `mercs` row 13 and its `merc_buffs` row, restored
  the tester's original zone/position (qeynos2 -142,-161,4) and gm=0. No test merc
  or state remains.
- the owner: there was no owned-merc row to restore. The 12-22 and 12-23 backups both
  have only mercs 5/10/11 (owners 28/29); logs show `No merc info in database for
  the owner` since 12-19. Her one successful 20:35:47 hire (template 393, 'Kedrazzov000')
  was dismissed four seconds later at 20:35:51; the 20:39 903/904 attempts are the
  ones that hit the missing-stats LoadMercenary failure. After the restart she
  re-logged at 21:29 but had not opened a liaison window; 903/904 are now hireable.

## Post-restore audit (2026-12-26)

### Spell lists / buffs / bot brain

- Restored content is the full 12-22 list: 16 `merc_spell_lists`, 1,085 entries;
  the only spell-less entries are 88 legacy spell_id=0 placeholders (skipped by
  `LoadMercenarySpells`' `spellid > 0` gate). All other ids exist in spells_new.
- Level 85 coverage after restore - Master/Legendary are equal per role:
  tank 4 nukes; healer 22 entries (8 heal, 9 buff, 1 debuff/stun, 3 cure, 1 rez);
  melee 6 (1 buff, 1 escape, 4 in-combat buff); caster 6 (4 nuke, 1 root, 1 escape).
  At level 85 the healer Master/Legendary entries went 20/21 -> 22/22 after v612;
  wizard stayed 6/6. (The 60 spell-list rows lost on 12-23 were restored by v612.)
- Live probe on the tester: a freshly hired Master Healer (template 811) immediately
  applied Courage (spell 202) to its owner - buff event caster='Anaphetro', proving
  the merc spell loop and buffs work again after the restore.
- Could NOT get an offensive combat-cast observation from the headless probe:
  the `attack` step produced no OP_Damage events against either a GM-spawned dummy
  (level 1, 50k hp) or a real 24,400-hp PoK NPC over 8-25 s.  The merc did join
  the group and buffed; data shows nuke/heal/root/debuff entries exist at level 85.
  A real-client combat check is still the last confirmation for offensive casts.
- Bot brain is intact (not overwritten): `Merc::UseBotBrain()` is
  `RuleB(Custom:MercBotBrain) && GetProficiencyID() >= 3`; the rule is true, the
  calls are present in merc.cpp, and merc.cpp/merc.h are byte-identical to dev0.
  Master/Legendary therefore use bot logic; Apprentice/Journeyman stay stock.
  The bot-brain-only list rows survived (healer Debuff x1; caster Root x1, Escape x1).

### Collateral data stress check (all tables, 4 daily backups)

- Compared every table row count across 12-22 -> 12-23 -> 12-24 -> 12-25.
  In the housing window (12-23 -> 12-24, 12-24 -> 12-25) every drop is player /
  event / instance churn; no content table lost rows except normal content adds.
  The only broad drops were the 12-23 pre-housing drift already handled above.
- Other 12-23 differences checked and NOT bugs:
  * old Blackfeather Roost task ids 3040501-3040515 (11 lost tasks / related
    activities) were superseded by enabled canonical 600040-600045 / 600594-595;
  * the 51 `reward_source_entries` rows (source ids 2000753..2080760) are all
    present in the new `reward_sources` table (43 distinct ids, 640 source_type=1);
  * `philanthropist_item_pool` 173 -> 120 is player-activity churn; no migration
    in history touches it.
- Still open from the same 12-23 drift (not fixed, not housing): 75 `aa_ranks`
  level_req values moved down 15 (24x 85->70, 4x 90->75, 47x 70->60).  It is not
  a row loss; the ranks exist with all effects.  Origin unknown; health check's
  v422 expectation (85) now reports 0 vs 9.  Left as-is pending a decision.
- `nms_content_health_check.sql`: 16 mismatches at 12-22 baseline, 17 now; both
  new ones (AA level above, collection sources) are stale-check artefacts from the
  12-23 drift, not housing. No new housing-caused mismatch.
- Post-restart logs: 0 error/fatal lines (15 `Net error: Unhandled opcode 0x1d`,
  same as 723 hits since 12-19, pre-existing).  35 zones; inventory sessions/leases
  healthy (2 active = the 2 online tester characters).
