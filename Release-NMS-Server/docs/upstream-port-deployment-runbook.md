# Upstream content port — maintenance-window deployment runbook

State as of 2026-12-12: all database content for the upstream port is **already applied** to the
live `peq` database out of band, verified, and committed. The checked-in gate is **559** while the
database still reports `custom_version = 544`; the next boot of a rebuilt `world.exe` walks the
new manifest entries, sees every check already satisfied, skips the SQL, and stamps 559.

This runbook is the owed deployment step. It requires a maintenance window and the maintainer's
go-ahead; nothing here may be run while players are online.

## What is pending

- Gate 545–554 content: task dedupe (v545), collections ground + loot + rewards (v546/v551/v552),
  latent RoF2 mission packs (v547), SoD Void F/G static content (v548), guild-banner storage (v549),
  PoR custody schema (v550), latent-content audit registry (v553), and the latent post-85 raid /
  mercenary-86-100 / Xorbb-partisan batch (v554).
- Runtime: guild-banner C++ (basic hall + placed-hall NMS adaptation), two guildhall quest files
  merged and synced to the runtime quest tree, five guild-banner opcodes in
  `Build/bin/Release/patch_RoF2.conf`.
- Code changes verified to **compile**: `common`, `zone` and `world` targets build every
  translation unit with 0 `error C` lines. The only build failure is `LNK1104` on
  `world.exe`/`zone.exe` because the live processes hold them.

## 0. Preflight (before stopping anything)

1. `git status` in the repository root is clean and the working tree matches the committed port.
2. `SELECT version, custom_version FROM db_version;` → engine 9332, custom 544.
3. Health check passes today: run `mariadb peq < Release-NMS-Server/utils/sql/nms_content_health_check.sql`
   and compare the v545–v553 rows with their expected values.
4. Confirm the runtime quest copies match staging (`guildhall/#Porter.lua`,
   `Zeflmin_Werlikanin.lua`, `player.lua`) and that `Build/bin/Release/patch_RoF2.conf` is
   the 28,910-byte source copy.
5. **Take a manual database backup.** The updater only auto-backs-up when it finds missing
   migrations; because every new entry is already satisfied, it will not dump. Use the release
   handbook's sanitized-dump procedure or a plain `mariadb-dump` of `peq`.

## 1. Stop the server

`stop-servers.bat` (zones, eqlaunch, queryserv, ucs, world, loginserver). Confirm no
`world.exe`/`zone.exe` remains in tasklist.

## 2. Rebuild

`rebuild_server.bat` (incremental) or `build_server.bat` (configure + build). This links
`world.exe`/`zone.exe` now that they are unlocked; both scripts delegate to
`Release-NMS-Server\build-windows.bat`, which copies `utils/patches/patch_RoF2.conf` into the
runtime directory after a successful build. The CMake `zone` target also copies the runtime
DLLs and opcode/patch configs on a clean build.
Check: build exits 0; `Build/bin/Release/world.exe` and `zone.exe` timestamps are current.

Optional pre-check without booting zones: `world.exe database:updates` prints the v545–v553
entries as `ok` and applies nothing (the checks are satisfied). It is safe to run before
`start-servers.bat`, but the boot path is the supported flow.

## 3. Boot world and verify the stamp

`start-servers.bat`. In the world log confirm:

- lines for versions 545–553 show the entries as already up to date (no `missing`),
- `db_version.custom_version = 559`.
- no migration error lines.

## 4. Rebuild shared memory

`cd into the server's Build/bin/Release directory` then `shared_memory.exe items spells`
(the standard empty-server cache rebuild). The 373 items retyped to collectible (type 66) and the
new loot era need the rebuilt item cache before zones start.

## 5. Start zones and check quest/runtime health

Zones are launched by `start-servers.bat` via eqlaunch. Check:

- each zone boots without `refusing to start` / achievement-load errors,
- no Lua errors for `guildhall/#Porter.lua`, `guildhall/Zeflmin_Werlikanin.lua`,
  `guildhall/player.lua` (they call the new `CanAlignBasicGuildBannerPortal` /
  `OfferBasicGuildBannerPortal` hooks; a missing hook would log at zone boot or first use),
- `#housing portal list` still works (NMS portal command), and guild banners table is empty.

## 6. Post-deploy SQL verification

```sql
SELECT version, custom_version FROM db_version;                     -- 9332, 559
SELECT COUNT(*) FROM items WHERE itemtype=66;                        -- 389
SELECT COUNT(*) FROM achievement_criteria
 WHERE id BETWEEN 304099400 AND 304099733;                           -- 334
SELECT COUNT(*) FROM nms_latent_content;                              -- 5
SELECT COUNT(*) FROM loottable WHERE id BETWEEN 304098981 AND 304098988;  -- 8
SELECT COUNT(*) FROM tasks WHERE id BETWEEN 304126001 AND 304126030 AND enabled=1; -- 0
SELECT COUNT(*) FROM spawn2 WHERE version=0
 AND spawngroupID BETWEEN 304102361 AND 304104121;                   -- 0
SELECT COUNT(*) FROM guild_banners;                                   -- 0 (runtime writes begin on use)
SELECT rule_value FROM rule_values WHERE rule_name='Guild:BannerMinimumMembers'; -- row present after rules load? compiled default 12
```

## 7. In-game acceptance checklist (GM/probe, after boot)

Collections:
1. Shard's Landing: click one of the reused ground-spawn collectibles → achievement progress rises.
2. Kill a trash NPC in zone 753–759 that previously dropped nothing (e.g. 753052 set) → a collectible piece drops; looting it raises the Collect criterion (this is the v552 corpse-loot path).
3. Chapterhouse: the six rewired donor spawns (152501/152518/152539/152560/152583/152588) now spawn the donor clone and drop collectibles.
4. Enable state: 34 sets + 9 metas enabled; completing a set should pay its XP reward.

Guild banners:
5. Plant: 12 nearby guild members; kit + dye consumed; aura/banner visual spawns.
6. Basic hall: assist the Porter → popup offers travel to the banner; stone alignment via Zeflmin requires `CanAlignBasicGuildBannerPortal`.
7. Placed hall (housing): align a pad with stone 88737 only while a live banner exists; popup travels to the banner; replanting the banner between offer and popup rejects the stale popup.
8. Remove: banner disappears, material not refunded.

Latent content:
9. `SELECT COUNT(*) FROM spawn2 WHERE version IN (21,22,23)` matches the imported sets; no version-0 rows; tasks remain disabled; `nms_latent_content` rows read latent/staged_disabled.

## 8. Rollback matrix

Each batch has a committed rollback twin under `utils/sql/`; apply in reverse version order
(v553 → v545) only if the content itself is rejected, not for a failed boot.

| Version | Rollback |
|---|---|
| 554 | delete latent raid/merc/partisan rows, drop seven receipt tables, remove registry row |
| 553 | drop `nms_latent_content` |
| 552 | remove loot pools/associations/donors/rewards, re-disable 17 achievements |
| 551 | remove 24 rewards + source entries |
| 550 | drop six por_* tables, delete 4 tasks + reward branch |
| 549 | drop `guild_banners` (only while no runtime rows exist) |
| 548 | delete Void F/G static rows |
| 547 | delete latent RoF2 mission rows |
| 546 | revert 373 itemtypes, delete criteria/sites, disable 26 sets |
| 545 | re-enable 288 tasks, restore 115 criteria targets |

Code rollback: restore the previous `Build` binaries (pre-runbook build). Note the DB stamp stays
at 553 after a boot; rolling back SQL does not lower `custom_version` — re-stamp deliberately if
that is the intent.

## 9. Caveats recorded from the port

- The updater will **not** back up automatically on this boot (no missing migrations). The manual
  backup in step 0 is mandatory.
- `guild_banners` runtime SQL expects the exact v549 schema; do not alter it without a migration.
- 759/760 already exceed the stock 50-ground-spawn loader cap; the collection sites there sit on
  the lowest Collector ids, but click one piece per zone during acceptance.
- The placed-hall banner path uses NMS housing, not upstream's housing subsystem; upstream's
  `housing_guild_portal`/`housing_service_npcs` files are intentionally not ported.
- Phase 2/3 runtime remains a design decision (see `docs/upstream-runtime-conflicts.md`); this
  runbook does not enable those scripts.


## 10. Executed maintenance record (2026-12-12)

Performed with the maintainer's go-ahead:

1. Manual logical backup of `peq` taken to the local reference directory (510,516,541 bytes, exit 0).
2. `stop-servers.bat` — all world/zone/service processes stopped (exit 0, 0 remaining).
3. `rebuild_server.bat` — exit 0; `world.exe`/`zone.exe` relinked (18:47/18:48), runtime
   `patch_RoF2.conf` refreshed to 28,910 bytes. A second rebuild after the v555 batch integrated
   also exited 0.
4. Boot 1 (stamp): `start-servers.bat` brought up login/world/ucs/queryserv/eqlaunch and the zone
   pool; world log clean (0 errors), `db_version.custom_version = 555` confirmed, the new
   `Guild:BannerMinimumMembers` rule auto-registered.
5. Shared-memory rebuild: because the existing `shared/items` and `shared/spells` kept their old
   mtimes even after a successful `shared_memory.exe items spells` run, both files were renamed
   aside and regenerated from scratch (exit 0) — new files dated 18:51/18:52 with the expected
   3.2 GiB / 47.9 MB sizes. The stale `.old` copies were removed after boot 2 verified.
6. Boot 2 (live): all services and 35 zones up, world log still clean (0 error/fatal lines),
   `db_version.custom_version` remains 555, and the full content health check passes including
   every v545–v555 assertion.

Owed after this record: in-game acceptance (collections click/loot, banner plant/portal,
latent-dormancy checks) with a real client/probe, the SoD/PoR runtime design decision, and the
v555 House-of-Thule flip-time items listed in the flip checklist.


## 11. Post-deploy live audit (2026-12-12, after boot 2)

- Processes stable: login/world/ucs/queryserv/eqlaunch each 1, **35 zone processes**, still up
  after the boot settled; no online characters in the last ten minutes at audit time.
- `logs/world_134824.log`: 307 lines, **0 error/warning/fatal lines**; no crash directory.
- Listeners confirmed on 9000 (world console), 9001 (world TCP) and the 7xxx zone range.
- Gate/DB agreement: `db_version.custom_version = 555`, checked-in gate 555, all v545–v555
  manifest checks verified to return a row so the boot skipped every migration.
- Runtime artifacts: `zone.exe` contains the `OfferBasicGuildBannerPortal` and
  `CanAlignBasicGuildBannerPortal` bindings and the `OP_GuildBannerPlant` name; the runtime
  `patch_RoF2.conf` carries all five guild-banner opcodes (28,910 bytes).
- `Guild:BannerMinimumMembers` is seeded in `rule_values` (ruleset 1, value 12) by the first boot.
- Quest parity: `guildhall/#Porter.lua`, `Zeflmin_Werlikanin.lua` and `player.lua` in the
  runtime tree are byte-identical to the staging tree.
- Latent dormancy: 0 of the v547/v554/v555 tasks enabled; 0 version-0 latent spawns; registry rows
  present; the content health check's v545–v555 assertions all match.

Remaining acceptance (needs a client/probe and the maintainer's login permission): collection
ground-click and corpse-loot credit, banner plant/portal/remove with a real guild, and a quest-hook
smoke test. The SoD/PoR runtime decision remains the only design-level blocker.


## 12. Second maintenance window (2026-12-12, v557)

With the maintainer's go-ahead: stop, rebuild (world 20:11:10, zone 20:12:17), boot. The boot
stamped **557** and loaded the v557 slice activation. Verified live:

- world log clean (0 error lines), 35 zones up, health check all v545-v557 assertions pass.
- Probe: A Little Bird ALL PASS; an expired NMS offer (Gelatinous Arbelos) delivered into the
  tester's inventory and credited achievement 2020753 component 2026753 - the collections
  offer-credit fix works live; probe items/progress cleaned afterwards.
- SodProgression slices now true: EnableKithicorSlice, EnableVoidFSlice, EnableVoidGSlice.
  Oceangreen/FieldOfScale/Rathe remain false; Void F/G stay closed until all group slices
  complete, by design.


## 13. Void F/G opening (2026-12-12, v558, no bounce)

The last blocker to Void F/G was a Phase 0 dedupe mistake, not missing runtime: v545 disabled the
EQS custom Kithicor group tasks `303010-303012` in favour of the unused upstream `920191-920193`
twins, but the quest tree and SoD chain flags use the custom ids. v558 restored the custom tasks,
retired the twins, and repointed the TaskComplete criteria and Kithicor task sets.

Applied and verified live without a restart:
- `#task reloadall` in the running zones loaded the restored tasks (new zones load them at boot).
- Probe giver chain: Lanys, Commander Barvian and Firiona offered and assigned 303010/303011/303012;
  completing them wrote the SoD `kithicor-group` progression flag.
- With the complete earned chain flags, non-GM zone transitions to thevoidf (464), thevoidg (465),
  discord (470) and -- carrying a Tower Key -- discordtower (471) all succeeded.
- Health check: all v545-v558 assertions pass.

Note: the keyring copy of the Tower Key does not satisfy `SodCitadelAccess`; the key must be in the
carried inventory. Upstream `SodProgression` slices stay armed; the live EQS SoD path is the custom
task chain.


## 14. Underfoot Tier 6/7 (2026-12-12, v559, deployed)

Matched upstream server commit `0778b30d` and database commit `d56de9ce`. The database content,
the attendance schema and 63 paired quest files are applied/staged live; the runtime port compiles
but the new world/zone binaries need one bounce. Until that bounce, already-running zones keep the
old binaries and no mission attendance is written. After the bounce:

1. `#rules reload` or the boot loads `Underfoot:EnableTier8Progression = true`.
2. Request one of the six missions from its giver, complete it inside the mission DZ, verify one
   `underfoot_tier67_attendance` row per member and a rising `GetUnderfootTier67Mask()`.
3. Confirm an unmasked non-GM is refused entry to the Tier 8 public zones (481/484/487/490).
4. Legacy quirk: a mission completed before the bounce archives without attendance and must be
   repeated; the fork has no retry hook for a failed Underfoot archive.


**Executed 2026-12-12 21:47**: stopped, rebuilt (world 21:47:04, zone 21:47:07), booted; DB stamped 559,
35 zones, world log clean, rule true loaded. Smoke: new mission giver dialogue in Brell's Rest works
(and correctly gates on prerequisites), non-GM entry to fungalforest (481) is refused while a GM can
enter. Attendance remains empty until a real multi-player mission completes.
