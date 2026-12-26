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
  template 871 used by Zexxus's `mercs` row).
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
- Live RoF2 probe on the offline tester character `Wildpath` (level 6, account
  status 250, `#gm on` -> `#gm off`): anchored `Guardian_Norerd` (merchant
  entity 239, template 811 = Master Healer - Tier II), sent OP_MercenaryDataRequest
  then OP_MercenaryHire. Server log: `CheckCanHireMerc True for Wildpath`,
  `LoadMerc Successful for Bomico000 (Wildpath)`, `Spawn Mercenary Bomico000`,
  `SpawnMerc Success for Wildpath`. DB: `mercs` row 13, owner 64, slot 0,
  template 811, HP 526 / Mana 457 / Endurance 121. That is a Master
  (proficiency 3) hire succeeding on a GM flag through the existing `GetGM()`
  SoD-tier bypass. Template 903/904 (the 20:39 Judy failures) now have level-85
  stats as well.
- Test cleaned up: deleted `mercs` row 13 and its `merc_buffs` row, restored
  Wildpath's original zone/position (qeynos2 -142,-161,4) and gm=0. No test merc
  or state remains.
- Judy: there was no owned-merc row to restore. The 12-22 and 12-23 backups both
  have only mercs 5/10/11 (owners 28/29); logs show `No merc info in database for
  Judy` since 12-19. Her one successful 20:35:47 hire (template 393, 'Kedrazzov000')
  was dismissed four seconds later at 20:35:51; the 20:39 903/904 attempts are the
  ones that hit the missing-stats LoadMercenary failure. After the restart she
  re-logged at 21:29 but had not opened a liaison window; 903/904 are now hireable.
