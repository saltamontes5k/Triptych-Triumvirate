# Latent content flip checklist (upstream port)

Everything in this file is **currently dormant on the live server**. Nothing here is applied; this is the
"if we move past level 85" procedure. Read docs/upstream-content-port-plan.md, the deployment runbook and
docs/upstream-runtime-conflicts.md first.

## 0. Prerequisites (all batches)

1. Decide the cap move and apply it as its own project: `Character:MaxLevel`, skill caps (`skill_caps`),
   AA ranks and spend rules, spell scroll tiers, mercenary level cap, and the era/expansion rule if the
   server should stop being classic-locked. None of the latent batches changes any of these.
2. Rebuild `dbstr_us.txt`/client string assets if new titles/spell names are involved (none in the DB
   batches themselves).
3. Re-run shared memory (`shared_memory items spells`) after any item/spell content change and restart zones.
4. The latent registry (`nms_latent_content`) records batch states. Its `state` enum currently allows
   'latent','staged_disabled','superseded'; flipping a batch to active needs a one-line `ALTER TABLE` in the
   same migration that enables it (or change the row to 'superseded' and rely on the content itself).

## 1. v547 — post-85 RoF2 mission packs (latent)

**Dormant shape:** 11 zone rows at versions 21/22/23, 11 DZ templates (920400-920410), 60 NPCs,
59 spawn groups at instance versions only, 30 tasks and 3 reward sets all `enabled=0`, no version-0 spawn.

**Enable (after cap move + quest scripts deployed):**
```sql
UPDATE tasks SET enabled = 1 WHERE id IN (3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,3040528,3040529,3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541);
UPDATE reward_sets    SET enabled = 1 WHERE reward_set_id IN (3040492,3040520,3040523);
UPDATE reward_sources SET enabled = 1 WHERE reward_set_id IN (3040492,3040520,3040523);
UPDATE reward_options SET enabled = 1 WHERE reward_set_id IN (3040492,3040520,3040523);
UPDATE rewards        SET enabled = 1 WHERE reward_id IN (304049202,304049203,304052001,304052002,304052301,304052302);
UPDATE nms_latent_content SET state = 'superseded' WHERE area = 'rof2_post85_missions';
```

**Still owed at flip time:** the paired quest scripts from upstream's EQEmu tree (the DB package has
none); the base-zone requester spawns deliberately excluded from EVANTIL (spawn2 304102441 /
spawngroup 304102430 / npc 728985); the 27 achievement criteria and 5 achievement-enable flips that the
latent batch stripped. Also retune the mission cache gear (99/105 loot items have `reqlevel > 85`,
max 98) or accept it as cap-level loot.

## 2. v554 — RoF2 Tier 1-3 raids, Corrupted ToV, mercenary 86-100, Xorbb partisan (latent)

**Dormant shape:** 13 zone rows at versions 31/32, 13 DZ templates (921100-921141, 921195-921197),
125 NPCs, 27 spawn groups at instance versions only, 28 loot tables, 7 empty raid receipt tables,
3 Xorbb tasks + reward catalog `enabled=0`, and the mercenary 86-100 cohort (600 stats / 188 spells /
40 inventory rows) which becomes usable when the merc cap moves.

**Enable:**
```sql
UPDATE tasks SET enabled = 1 WHERE id IN (3040474,3040475,3040476);  -- Xorbb partisan (level 85, could be released on its own)
UPDATE reward_sets    SET enabled = 1 WHERE reward_set_id IN (3040474,3040475,3040476);
UPDATE reward_sources SET enabled = 1 WHERE reward_set_id IN (3040474,3040475,3040476);
UPDATE reward_options SET enabled = 1 WHERE reward_set_id IN (3040474,3040475,3040476);
UPDATE rewards        SET enabled = 1 WHERE reward_id IN (304047401,304047402,304047403,304047501,304047502,304047503,304047601,304047602,304047603);
UPDATE nms_latent_content SET state = 'superseded' WHERE area = 'rof2_raids_merc_xorbb';
```

**Still owed at flip time:** raid request/entry NPCs and doorway rows (the two base-world doors were
excluded: tier1 eastwastesshard 304121430, corrupted-tov westwastes 304125450); zones 763/764
(Chelsith Reborn / Plane of Shadow) if Tier 3 should be reachable; the three `record_rof_*` stored
procedures and their C++ receipt consumers; the 23 achievement criteria + 7 achievement flips;
the 50 mercenary legacy-range cap UPDATEs (non-additive, listed in the phase4b manifest); and the
paired quest scripts. The Xorbb partisan tasks are level-85 content and can be released separately as an
ordinary content batch (they also need their three quest scripts).

## 3. v548 — SoD Void F/G: do NOT bulk-enable

The 12 imported mission/raid task copies are deliberately `enabled=0` because EQS titles 303040-303051
already exist and are enabled. Enabling them would create a second quest line. Either leave them dormant
or delete them in a cleanup batch; the real Void F/G runtime is the Phase 2 design decision
(`SodProgression` evidence model vs v542 gates).

## 4. v550 — PoR: do NOT enable the staged shells

The four PoR task shells are do-not-enable until the live Lua PoR flows are reconciled; the six custody
tables are intentionally empty and their consumers are not ported. This batch is schema staging only.

## 5. Verification after any flip

```sql
-- nothing should be enabled in the latent batches before the flip
SELECT COUNT(*) FROM tasks WHERE id IN (3040488,3040489,3040490,3040491,3040492,3040493,3040494,3040495,3040520,3040521,3040522,3040523,3040524,3040525,3040526,3040527,3040528,3040529,3040530,3040531,3040532,3040533,3040534,3040535,3040536,3040537,3040538,3040539,3040540,3040541) AND enabled = 1;      -- 0 before
SELECT COUNT(*) FROM tasks WHERE id BETWEEN 304126001 AND 304126030 AND enabled = 1;             -- 0 (v548 copies)
SELECT COUNT(*) FROM tasks WHERE id IN (3040474,3040475,3040476) AND enabled = 1;                -- 0 before
SELECT COUNT(*) FROM zone WHERE version = 0 AND id BETWEEN 304102361 AND 304104151;              -- 0
SELECT COUNT(*) FROM nms_latent_content WHERE state = 'latent';                                  -- batch count before
```

After enabling, run the server health check, rebuild shared memory, restart zones, and verify each batch's
in-game route with the paired quest scripts. Keep a database backup before the flip; the flip itself is
one-way for player progress.

## 5b. v555 — House of Thule quests/missions + Hunter/Slayer (latent)

**Dormant shape:** 10 zone rows at version 20, 10 DZ templates (920390-920399), 54 NPCs
(50 mission actors + 4 Pillars of Alra peacekeepers), 77 spawn groups at version 20 only, 45 tasks
and 6 rewards all `enabled=0`, 222 achievement criteria `enabled=0` (204 hunter kill objectives,
10 mission criteria, 7 peacekeeper criteria, 1 slayer criterion), and the registry row
`hot_hunter_slayer`.

**Enable (after cap move, cache-gear retune, and the paired Lua/C++ quest port):**
```sql
UPDATE tasks SET enabled = 1 WHERE id BETWEEN 920380 AND 920435 AND enabled = 0;
UPDATE achievement_criteria SET enabled = 1 WHERE id IN (<the 222 owned criteria ids>);
UPDATE rewards SET enabled = 1 WHERE reward_id IN (<the six owned reward ids>);
UPDATE reward_source_entries SET enabled = 1 WHERE reward_id IN (<the six owned reward ids>);
UPDATE nms_latent_content SET state = 'superseded' WHERE area = 'hot_hunter_slayer';
```
The 222 criteria ids and six reward ids are listed in
`reference/phase4c_hot_hunter_manifest.json` (`id_ledger`), and the flip's non-additive pieces are
recorded there too: the 549 hunter actor NPCs + 336 loot tables + 1,001 lootdrop entries + 473
spawnentry UPDATEs, 356 criteria retargets, 16 hunter titles/rewards, the Sarith/Rubak door and
public-zone `min_status`/gate UPDATEs, task 920131, and the Banestrike AA/spell work (excluded
per the no-AA-change rule). Task title 920407 "What a Mess" was skipped as a duplicate of v547's
3040521 and stays out of this batch.

## 6. What is NOT latent-imported yet

- The v555 House of Thule / Hunter / Slayer pack is imported and documented in section 5b.
- The 33-item and other achievements excluded from v547/v554.
- Any client-side assets, quest scripts, opcodes, or C++ runtime consumers.
