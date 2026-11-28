# TSS Vergalid + Ashengate DB port - staged migrations (v512-v520)

**Status: STAGED ONLY - not wired into the update manifest, never applied.**
No manifest entry and no version.h bump was added by this pass (task-1 scope).
No DB writes were performed: every check below is a read-only query against the
live peq database (MariaDB 12.3.2, db_version.custom_version = 511).

**Source pin:** <dev-tree>\tmp\db-fork @ 16bc415 (2026-11-27 09:25:31 -0500,
"Publish the fresh-install PEQ seed for RoF2 Guild Banners"), paths
migrations/tss-vergalid/*.sql and migrations/tss-ashengate-wings/*.sql.
Forward bodies are the pinned payloads byte-for-byte except the adaptations in
section 4; each adaptation was applied with an exact-once substitution assertion.

**Version reservation:** the manifest max and the live custom_version were both
**511** at staging time, so versions **512-520** are claimed here (the brief's
"next free 512"). Re-grep
Release-NMS-Server/common/database/database_update_manifest_custom.cpp for its
numeric max **immediately before wiring** - on 2026-11-17 and 2026-11-21 concurrent
sessions renumbered each other mid-flight.

## 1. Apply order

Apply top to bottom (each file is one logical batch; it carries
START TRANSACTION / COMMIT where it has data inserts). Files ending
_rollback.sql are not applied here.

| ver | forward file | contents | hard deps | expected rows |
|---|---|---|---|---|
| 512 | 20261127_tss_ashengate_progression_schema_v512.sql | 4 tss_ashengate_* state tables (event credit, marks, mark loot, public actions) | none (CREATE TABLE IF NOT EXISTS) | 4 tables |
| 513 | 20261127_tss_vergalid_raid_tasks_v513.sql | DZ templates 920364/920365, tasks 920360/920361, 2 avg-level policies, 7 activities | live zone base row 425 (404/0) | dz=2, tasks=2, policies=2, activities=7 |
| 514 | 20261127_tss_vergalid_catalog_v514.sql | Vergalid v20/v21 zones, doors, spawn clones, 23 NPCs, loot chain, Kellak spawn; pins 41 stock mine activities to version 0 | live zone 425 (404/0), 42 stock doors 17361-17402, stock NPC sources | zone=2, doors=84, spawn2=743, npc_types=23, npc_spells=1, spawngroup=1, spawnentry=1, loottable=4, lootdrop=8, lootdrop_entries=26, loottable_entries=10, restricted activities=41 |
| 515 | 20261127_tss_ashengate_side_tasks_v515.sql | quest tasks 920362/920363 + 8 activities (wired to Vergalid's End) | NPCs 404942/404950/404958/404959 from v514 | tasks=2, activities=8 |
| 516 | 20261127_tss_ashengate_faction_tasks_v516.sql | quest tasks 920367-920374 + 27 activities (East/West faction lines) | stock NPCs/items only | tasks=8, activities=27 |
| 517 | 20261127_tss_ashengate_catalog_v517.sql | Ashengate v20/v21 zones, doors, spawn clones, DZ templates 920375/920376, factions, 44 NPCs, loot chain, tradeskill recipe; 4 stock-row updates | live zone id 12 (406/0), 11 stock doors 17330-17340, stock NPC sources | zone=2, doors=22, spawn2=250, dzt=2, npc_faction=4, entries=3, npc_types=44, loottable=7, lootdrop=11, lootdrop_entries=39, loottable_entries=29, recipe=1, recipe_entries=5, faction updates=2, ground item=1, respawn rows=5 |
| 518 | 20261127_tss_vergalid_public_entrance_v518.sql | binds stock doors 17358 (sunderock) and 17361 (vergalid) into each other | v514 (clones must copy the unbound doors first) | 2 doors bound |
| 519 | 20261127_tss_vergalid_public_lift_v519.sql | disable_timer=1 on the 3 stock public lift leaves 17396/17397/17398 | none (keep fork 30/40 order) | 3 doors |
| 520 | 20261127_tss_vergalid_rune_bounds_v520.sql | 2 rune-pool loottable_entries multiplier 2 -> 1 (one rune roll per corpse) | v514 (rows 304092051/304092053 + lootdrop 304092062) | 2 rows |

**Rollback order (reverse):** 520 -> 519 -> 518 -> 517 -> 516 -> 515 -> 514 -> 513 -> 512.
(520's rollback must precede 514's rollback, which drops the rows 520 modified.)

Notes:
* Tasks (513/515/516) reference NPCs that v514/v517 create. There are no FKs and
  all nine files are one batch, so ordering is only a content-consistency rule -
  do not stop between 513 and 514 inside a live content window.
* 518 runs after 514 on purpose: 514 clones the stock doors while they still carry
  dest_zone='NONE', so the instance clones are not warp links.
* 512's tables are storage only. The Ashengate per-event lockout / mark logic is
  **Lua**, not SQL (see the task brief) - no lockout logic is staged here.

## 2. ID reservations and collision checks (live peq, 2026-11-27)

Every band below returned **0 existing rows** before staging:

| object | reserved IDs | existing rows found |
|---|---|---|
| zone.id (versioned copies) | 6314, 6315 (404/20, 404/21), 6316, 6317 (406/20, 406/21) | 0 (zone max id = 9164; no zone row with version 20 or 21 for zoneidnumber 404/406) |
| dynamic_zone_templates.id | 920364, 920365, 920375, 920376 | 0 (existing max 920278) |
| tasks.id | 920360, 920361, 920362, 920363, 920367-920374 | 0 |
| task_activities.taskid | same task ids | 0 |
| shared_task_average_level_policies.task_id | 920360, 920361 | 0 |
| npc_spells.id | 920366 | 0 |
| npc_types.id | 404940-404962 (23), 406936-406979 (44) | 0 in both bands (nearest stock rows at 405158 / 407111) |
| npc_faction.id + npc_faction_entries | 304097500-304097503 | 0 |
| doors.id | 304092000-304092041, 304095500-304095541, 304097400-304097421 | 0 (existing max 304070120) |
| spawn2.id | 304091000-304091933 (vergalid), 304096000-304096728 (ashengate) | 0 |
| spawngroup / spawnentry | 304092570 (+ unique name 'Vergalid v20 Kellak') | 0 |
| loottable.id | 304092050-304092053, 304097440-304097446 | 0 |
| lootdrop.id | 304092058-304092065, 304097448-304097458 | 0 |
| tradeskill_recipe / _entries | 304097510 / 304097511-304097515 | 0 |
| ground_spawns | update target id 380 (zoneid 406) - exists, preimage verified | 1 |

All INSERT targets use explicit IDs or explicit ID bands, so there are no
auto-increment races: the tables' current counters (zone 9165, doors 304070121,
npc_types 1520002020, spawn2 1520029321, dz templates 920279) are all above or
outside the new bands; inserting below a table's counter does not move it.

## 3. INSERT..SELECT source verification (live peq, 2026-11-27)

| source | requirement | result |
|---|---|---|
| zone id 425 | zoneidnumber=404 AND version=0 | 1 row (vergalid, 'Vergalid Mines') |
| zone id 12 | zoneidnumber=406 AND version=0 | 1 row (ashengate) |
| doors vergalid v0 | ids 17361-17402, all CASE-mapped | 42/42 rows, 42 CASE pairs, 42 distinct targets |
| doors ashengate v0 | ids 17330-17340 | 11/11 rows, 11 CASE pairs, 11 distinct targets |
| spawn2 vergalid v0 | ordinal base for clones | 454 rows -> v20 ids 304091001-304091452 (374 rows), v21 304091481-304091932 (368 rows after excluding stock ids 114835/114850/114864/114878/114880/114886, all six present) |
| spawn2 ashengate v0 | ordinal base for clones | 329 rows -> v20 ids 304096000-304096327 (145 rows), v21 ids 304096400-304096728 (105 rows) |
| npc_types clone sources | 30 distinct stock ids | 30/30 present: 279198, 341108, 341148, 342116, 361022, 361087, 365001, 373004, 395186, 401004, 404041, 404062, 404069, 404134, 404179, 406005, 406006, 406007, 406013, 406019, 406044, 406053, 406065, 406068, 406069, 406073, 406085, 406088, 406090, 414136 |
| items | every loot/recipe/quest item id referenced (76 distinct) | 76/76 present |
| spells_new | npc_spells 920366 attack_proc = 9261 | 1 row, 'Serpent's Venom' |
| faction_list | 1134, 1135, 1176 (rewards + faction entries) | 3/3 present |

Schema compatibility was checked column-by-column against
information_schema.columns for all 20 touched tables: **every column named by an
INSERT exists**. Omitted columns are benign:
* zone omits npc_update_range / max_movement_update_range - both default 600,
  exactly the base rows' values (id 425 and id 12 were verified at 600).
* npc_types omits summon_timer_override / rare_creature - DB default 0 and all 30
  source NPCs carry 0.
* dynamic_zone_templates omits dz_switch_id (default 0; existing templates 0).
* tasks / task_activities omissions take DB defaults (lock_activity_id=-1,
  dz_template_id=0, timers 0, target_name='', item_id_list=NULL, coordinate boxes
  0) which reproduce the fork's intent.
* spawn2 (manual Kellak row), spawnentry, spawngroup, loottable, lootdrop_entries
  omissions take DB defaults (cond_value=1 with _condition=0, min/max_expansion=-1,
  spawn_limit=0, coin 0, charges 1, equip_item=0, multiplier=1) - normal stock
  semantics.

## 4. Adaptations vs the pinned fork payload (and why)

1. **Low-pop player counts** - dynamic_zone_templates 920364/920365/920375/920376
   min_players 6 -> 1; tasks 920360/920361 min_players 6 -> 1. max_players kept at
   24 (920360/920364) and 54 (920361/920365/920375/920376).
2. **Vergalid replay timer** - task 920360 replay_timer_seconds 129600 -> 64800 (18 h).
3. **shared_task_average_level_policies kept at 75** on purpose (fork value; the
   task brief says keep it).
4. **Ashengate v21 spawn2 clone base rebased 304096315 -> 304096400.**
   The fork numbers collide against EQS stock data: the v20 clone inserts
   304096000+ordinal-1 (max ordinal 328 -> 304096327) while the fork's v21
   304096315+ordinal-1 covers 304096315-304096643. Four rows would collide
   (304096315, 304096316, 304096321, 304096323) -> duplicate-primary-key abort of
   the whole v517 transaction. 304096400-304096728 is empty in live peq.
   (Vergalid needs no rebase: v20 max 304091452 vs v21 base 304091480, and the
   manual Kellak spawn2 304091470 sits in the gap.)
5. **DDL cosmetics** - backticked identifiers + DEFAULT CHARSET=utf8mb4 in v512 to
   match 20261122_dodh_port_schema_v494.sql.
6. **Guard-procedure recovery** - every CREATE PROCEDURE is preceded by
   DROP PROCEDURE IF EXISTS <name>; so a previously aborted run cannot wedge the
   retry on 'procedure already exists'.
7. **No data value changes** otherwise: forward bodies were diffed against the fork
   files; 514/515/516 are byte-identical and 513/517/518/519/520 differ only by the
   adaptations above.

## 5. Stock-row UPDATE inventory (forward files contain no DELETE)

The brief asked for every UPDATE/DELETE to be checked. Seven UPDATE groups exist;
three operate on brand-new ID bands and four intentionally touch stock rows with a
fail-closed or idempotent predicate. Every preimage below was read from live peq.

| file | table | rows | predicate / effect | preimage verified | guard |
|---|---|---|---|---|---|
| 514 | task_activities | 41 | stock tasks 3040705 + 3040801-817, zones='404' AND zone_version=-1 -> 0 | 41/41 rows at -1, 0 already at 0 | idempotent WHERE (rollback restores -1) |
| 517 | npc_types | 2 | 405092/405153 npc_faction_id=0 -> 304097500/304097501 | both at 0 | predicate-scoped (idempotent) |
| 517 | ground_spawns | 1 | id=380 zoneid=406 v0 item 1001 -> 87197 | item=1001, name IT11068_ACTORDEF, min/max_x=-719, min/max_y=960, max_z=-37, fix_z=1 | predicate-scoped (idempotent) |
| 517 | spawn2 | 5 | stock ids 113096/113099/113107/113112/113137 respawntime 640 -> 30 | all 5 at 640, variance 0, version 0 | predicate-scoped (idempotent) |
| 518 | doors | 2 | id 17358 (sunderock) and 17361 (vergalid) dest_zone bind; geometry re-checked to 0.01 | dest_zone='NONE', dest_instance/x/y/z/heading=0, opentype=58, doorid=1, names match, pos values match | ROW_COUNT()<>1 THEN SIGNAL |
| 519 | doors | 3 | ids 17396/17397/17398 disable_timer 0 -> 1 | zone=vergalid v0, opentype=59, disable_timer=0, triggerdoor=0, triggertype=0, doorid 38/39/40, names match | ROW_COUNT()<>3 THEN SIGNAL |
| 520 | loottable_entries | 2 | new-band rows (304092051/304092053 + 304092062) multiplier 2 -> 1 | created by 514 with multiplier=2, droplimit=2, mindrop=1, probability=100 | ROW_COUNT()<>2 THEN SIGNAL |

**Verdicts:** the 514/517 UPDATEs are *not* new-ID-band scoped - deliberate stock
data adaptations, flagged in each file header and reversible in the rollback twin.
518/519/520 are fail-closed (SIGNAL on preimage drift) and NOT idempotent on re-run;
the supported retry path is rollback + reapply. All rollback DELETEs are scoped to
explicit new-ID bands; rollback UPDATEs restore only verified post-images.

## 6. Risk list

1. **Fork payload latent bug (fixed):** the Ashengate v21 spawn2 base collided with
   its own v20 band on EQS data (4.4). Any other direct reuse of the fork payload
   must re-run the ordinal check, not trust the numbers.
2. **Stock-row preimages are live-data assumptions.** v518/519/520 abort loudly if a
   future patch moves those doors. Re-run the section 7 preimage queries immediately
   before applying 518-520. The 514/517 stock UPDATEs are predicate-scoped and
   silently no-op if already applied, but their row counts (41/2/1/5) should match
   section 5.
3. **v514's 41-row task_activities pin is content-sensitive.** If the Vergalid mine
   quest lines are rebalanced between staging and apply, the zone_version=-1
   preimage may no longer be exactly 41 rows; the UPDATE stays correct for whatever
   rows still match, but the README count and rollback expectations drift.
4. **Zone-version semantics depend on the v511-style versioned spawn loading**
   (spawn2/doors.version = 20/21, instances only). EQS already ships that mechanism
   (thevoida v24, v511), so public zones will not double-load the clones.
5. **min_players=1 on 24/54-player raid DZs** is intentional for low pop, but it
   means a solo player can create the instance; lockouts/credit rules are Lua and
   outside this SQL.
6. **Explicit zone.id inserts** (6314-6317) into an AUTO_INCREMENT table are safe
   (counter 9165 > max 9164), but a future zone dump that reuses those ids must be
   reconciled; the row id is not the zone identity (zoneidnumber 404/406 is).
7. **Not wired:** no manifest entry was added by design. While unwired nothing
   applies; while wiring, keep fail-closed check/condition semantics and re-grep the
   max version first.
8. **No dry run was performed** (no DB writes allowed). Static review covered:
   quote/paren/backtick balance, INSERT column arity vs SELECT expressions (29+50
   statements), column existence against information_schema, every literal ID band,
   every INSERT..SELECT source row, and body diffs vs the fork.

## 7. Pre-apply / readback queries

Per-file readbacks are embedded as the final SELECT of each forward file and each
rollback twin (expected values are in the comments above them). Cross-cutting checks:

```sql
-- version gate: expect custom_version = 511 and file max = 511 before wiring
SELECT version, custom_version FROM db_version;

-- every reserved band must be empty (all zeros)
SELECT 'zone' k, COUNT(*) n FROM zone WHERE id BETWEEN 6314 AND 6317
UNION ALL SELECT 'dzt', COUNT(*) FROM dynamic_zone_templates WHERE id IN (920364,920365,920375,920376)
UNION ALL SELECT 'tasks', COUNT(*) FROM tasks WHERE id BETWEEN 920360 AND 920374
UNION ALL SELECT 'npc_types A', COUNT(*) FROM npc_types WHERE id BETWEEN 404940 AND 404962
UNION ALL SELECT 'npc_types B', COUNT(*) FROM npc_types WHERE id BETWEEN 406936 AND 406979
UNION ALL SELECT 'doors A', COUNT(*) FROM doors WHERE id BETWEEN 304092000 AND 304092041
UNION ALL SELECT 'doors B', COUNT(*) FROM doors WHERE id BETWEEN 304095500 AND 304095541
UNION ALL SELECT 'doors C', COUNT(*) FROM doors WHERE id BETWEEN 304097400 AND 304097421
UNION ALL SELECT 'spawn2 A', COUNT(*) FROM spawn2 WHERE id BETWEEN 304091000 AND 304091933
UNION ALL SELECT 'spawn2 B', COUNT(*) FROM spawn2 WHERE id BETWEEN 304096000 AND 304096728;

-- clone source rows (expect 1 / 1 / 42 / 11)
SELECT (SELECT COUNT(*) FROM zone WHERE id=425 AND zoneidnumber=404 AND version=0) zone404,
       (SELECT COUNT(*) FROM zone WHERE id=12  AND zoneidnumber=406 AND version=0) zone406,
       (SELECT COUNT(*) FROM doors WHERE zone='vergalid'  AND version=0 AND id BETWEEN 17361 AND 17402) doors_v,
       (SELECT COUNT(*) FROM doors WHERE zone='ashengate' AND version=0
          AND id IN (17330,17332,17331,17333,17334,17335,17336,17337,17338,17339,17340)) doors_a;

-- ordinal bases (expect 454 vergalid / 329 ashengate spawn2 rows at version 0)
SELECT zone, COUNT(*) FROM spawn2 WHERE zone IN ('vergalid','ashengate') AND version=0 GROUP BY zone;

-- stock preimages for 518/519/520 (expect 1 row each / 3 rows / 2 rows after 514)
SELECT id, zone, dest_zone, opentype, doorid, name FROM doors WHERE id IN (17358,17361,17396,17397,17398);
SELECT id, zoneid, version, item, name FROM ground_spawns WHERE id=380 AND zoneid=406;
SELECT id, respawntime, variance FROM spawn2 WHERE id IN (113096,113099,113107,113112,113137);
SELECT id, npc_faction_id FROM npc_types WHERE id IN (405092,405153);
```

## 8. Files staged (18)

| file | lines |
|---|---|
| `20261127_tss_ashengate_catalog_v517.sql` | 462 |
| `20261127_tss_ashengate_catalog_v517_rollback.sql` | 57 |
| `20261127_tss_ashengate_faction_tasks_v516.sql` | 66 |
| `20261127_tss_ashengate_faction_tasks_v516_rollback.sql` | 12 |
| `20261127_tss_ashengate_progression_schema_v512.sql` | 72 |
| `20261127_tss_ashengate_progression_schema_v512_rollback.sql` | 18 |
| `20261127_tss_ashengate_side_tasks_v515.sql` | 46 |
| `20261127_tss_ashengate_side_tasks_v515_rollback.sql` | 12 |
| `20261127_tss_vergalid_catalog_v514.sql` | 316 |
| `20261127_tss_vergalid_catalog_v514_rollback.sql` | 45 |
| `20261127_tss_vergalid_public_entrance_v518.sql` | 65 |
| `20261127_tss_vergalid_public_entrance_v518_rollback.sql` | 18 |
| `20261127_tss_vergalid_public_lift_v519.sql` | 50 |
| `20261127_tss_vergalid_public_lift_v519_rollback.sql` | 17 |
| `20261127_tss_vergalid_raid_tasks_v513.sql` | 63 |
| `20261127_tss_vergalid_raid_tasks_v513_rollback.sql` | 16 |
| `20261127_tss_vergalid_rune_bounds_v520.sql` | 44 |
| `20261127_tss_vergalid_rune_bounds_v520_rollback.sql` | 14 |

No file outside Release-NMS-Server/utils/sql/ was created or modified, and
common/database/database_update_manifest_custom.cpp is untouched (still max v511).
