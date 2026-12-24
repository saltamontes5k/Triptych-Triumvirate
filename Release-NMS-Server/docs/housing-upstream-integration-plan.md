# Upstream housing integration plan

Status: **plan only — draft for review** (2026-12-23). Recommended direction: upstream housing replaces NMS housing at a staged cutover. No code, schema, or live housing data was changed by this pass. Measured against live `peq` custom version 602 / gate 602; re-grep gate, manifest max and `db_version` immediately before allocating the next version.

## 0. Recommendation in one paragraph

Adopt the upstream r70 housing stack as the **canonical** housing system and retire EQS's NMS housing after a staged, rehearsed cutover. Do **not** port upstream features into `nms_*` tables and do not run two live housing stacks. Keep NMS on `main` until upstream is accepted; do the work on a dedicated integration branch and a `peq_housing_test_*` clone, then cut over once. The first slice is the upstream shared inventory/custody foundation because it also unblocks Fire170/T8/T9; the full housing overlay follows behind it.

Upstream housing is a co-installed subsystem, not a feature patch: 313 `common/housing` files, 52 housing zone files, 30 `common/shared_core` files, 89 ordered migrations creating 127 tables, generated geometry/content, and 61 cross-cutting source files. EQS cannot merge it 'smoothly' by applying the overlay patch or running `install_housing.py`.

## 1. What exists today

### EQS NMS housing (current live system)

- 11 code files, ~6,771-line `zone/nms_housing.cpp` plus services/pets/portals/trophies/guild-trophies headers; ~15-19 housing tables prefixed `nms_*` (plus `house` and instance rows).
- 24 connected RealEstate/GuildTrophy opcode handlers (20 RealEstate + 4 GuildTrophy), all core handlers unconditional (no Housing rule gate). Opcodes are already mapped in both `utils/patches/patch_RoF2.conf` and the runtime copy.
- NMS state at measurement: **one owned plot** — plot 19, door 19, `101 Brimming Way`, `house_id` 3, `house_zone` `phinterior3a1`, house item 61874, interior instance 36; **12 placed-item rows** (10 placed, 2 stowed; 2 evolving mounts; 3 maxcharges=-1); 5 service bindings; 1 realtor ledger row; no ACL, portal, personal-trophy or guild-trophy state. Other `nms_*` rows are seed/config.
- NMS-specific outside consumers: 19 Lua scripts (the `neighborhood/Christine.lua` realtor flow, 18 interior `zone.lua` files using `eq.house_*`), `#housing` GM command, key/deed items 9015300/9015400, guild-banner portal routing (splinter 88737).
- Existing gaps to record before cutover: `housing_inventory_sessions`/`_history` tables came from v500 but **v500 is absent from the custom migration manifest**; `nms_plot_address`, the bulk `nms_housing_placeable` catalog, guild plots 199–202 and some live-added doors are also not reproducible from the manifest. A manifest-only rebuild would lose or fail these.
- Two characters have old active lease rows (29, 41) from the local v500 lease; they will collide with upstream's ownership semantics. Instances 33/34 are orphaned and 36 has a stale guest (instance_list_player 39).

### Upstream housing (target)

- Source snapshot: r70 (`rof2-ci-r70-a1-7ad7d428ba3e`, 2026-12-15); housing/common-housing/shared-core/SQL are **unchanged at r74**, so use r70 as the housing baseline and ignore r74's unrelated House-of-Thule edits.
- 449-file overlay: 312 common, 52 zone, 1 world, 84 utils (89 SQL). Root r70 has 313 `common/housing` files; the overlay differs from root on 38 files and moved one (`inventory_session_service.cpp` → `common/shared_core/`), so port from r70 root, not only the overlay copy.
- 89 migrations in explicit `installer-migrations.json` order (40 'core' + 44 'optional' + 5 common/housing seed files) create **127 `housing_*` tables**, alter `items` (+2 columns) and `guild_members` (+1), and carry content DML (items, doors, zone, npc_types, spawns, merchants, tributes). The dependency closure of the 40 core files is 87 of 89; there is no supported core-only schema subset.
- 29 upstream opcode entry points: 21 collide by name with NMS's handlers (17 RealEstate + 4 GuildTrophy); upstream has 8 handlers NMS lacks; NMS has 3 local-only handlers (`Exit`, `ItemMenu`, `ItemQuery`) to map or retire. Four `client.h` member names also collide.
- Housing rules (new category, compiled default false): `EnablePlayerHousing`, `EnableNativeHouseSwap`, `EnableNativeFurniturePlacement`, `EnableNativeEscrowTransfers`, plus `ReviewedPersonalTransferLimit` (0 disables transfer). There is no existing `Housing` category in EQS. `Mercs:AllowMercs` is already true; that matters for inventory sessions.
- Content prerequisites: exact May-2013 RoF2 client/resources and collision maps. EQS has all 12 interior maps, but only 5 match upstream's expected hashes (7 differ); `neighborhood.map` matches; `furniture06.eqg` and the private `housing-original-meshes/` are absent from this checkout. Upstream refuses mismatches rather than re-hashing.
- Runtime activation gate: content/catalog services require database name `peq_housing_test*`, or a `housing_runtime_activation` row matching the actual DB, client build 20130510, policy revision 1 and `allow_reconstructed_content=1`.
- Upstream installer is not an integration tool for us: it deploys its own eight binaries/opcode map, requires a pinned clean source and SHA ledger, and refuses custom schemas. Use its migration order, docs and content recipe as inputs to EQS-owned migrations.

## 2. Why a long-lived bridge is a bad target

- The opcode contract is a complete replacement. Registering both handler sets means 21 duplicate member functions and 31 shared opcodes; some hooks bypass the dispatch table (e.g. direct `Handle_OP_RealEstateInspect` plot-marker call, `HousingDoorClick`, item serialization, merchant/popup/trade hooks). A dispatcher is possible only after renaming one side and gating every hook; it doubles code paths and test surface.
- `Housing:EnablePlayerHousing` is **not a dispatch switch**. It changes all-item serialization (96-byte head + housing tail vs NMS's 171-byte/exception path), inventory admission, world-boot requirements, character deletion and guild paths. Turning it on while NMS handlers are still registered is unsafe; flipping it mid-session is unsafe.
- The two inventory-session implementations write the same tables but have incompatible protocols: local v500 claims unconditionally, uses deterministic keys, and takes over an active foreign row; upstream uses random candidates, dedicated connections, and returns `Busy` with no takeover. Both cannot run together: upstream's claim fails with `Busy` against the local row and the client disconnects.
- NMS is not rule-gated. A dark upstream merge still leaves NMS active only if we explicitly gate NMS; conversely, several upstream diffs are not Housing-rule-gated at all (guild deletion via `Housing::GuildDissolution`, guild favor/tribute persistence, roster wire fields `guild_id`/`trophy_enable`, shutdown handling, startup registrations, pets/services ticks). Those must be gated or reviewed as their own batch.

**Therefore: branch-based replacement with snapshot rollback is the recommended mode.** Runtime dispatch is optional only if a canary must run on the same DB; it should be treated as a temporary switch, not the design.

## 3. Phased plan

### H0 — Freeze, decide, record

- Confirm upstream becomes canonical; NMS is retired, not extended. Confirm scope is full upstream (all 89 migrations, 75 plots, geometry) rather than only the inventory-session layer.
- Freeze NMS housing edits (including catalogues/addresses/plots/placeables). Let the concurrent Underfoot work settle; branch from current `main` (currently at v602) and do not let two long-lived branches both edit `zone/client*`, `zone/inventory.cpp`, `common/patches/rof2.cpp` and item serialization.
- Snapshot: full DB dump; export all NMS housing state/config plus the unmanaged data above to JSON/SQL; record hashes and row counts; take a copy DB for rehearsal (`peq_housing_test_*`).
- Re-grep gate/manifest/`db_version`; decide the next custom version only then (now 602).

### H1 — Shared inventory, session and custody foundation (also unblocks Fire/T8/T9)

Port the upstream inventory core before housing itself:

- r70 `common/shared_core` inventory core (the 13-file/44.6 KB set named in the research: `inventory_session_service.*`, `inventory_row*`, `custody_codec.h`, `inventory_projection.h`, `inventory_snapshot.cpp`, `evolving_item_custody.h`, `legacy_scaling_state.h`, `actor.h`, `coin_pending_guard.h`, `pending_operations.h`, `process_registry.h`), plus any further shared_core headers the full housing build turns out to need.
- `zone/inventory_session_owner.{h,cpp}` (`ZoneReservation` + `InventorySessionReleaseTicket`, `HeldFor`, `SnapshotFor`, `ReleaseAfterCompleteDelete`), `RejectInventorySessionAdmission`, the `m_inventory_session_rejected` guards, and `NativeInventoryFence`/`UnknownInventory` call sites (~134 across `item_instance.*`, `inventory_profile.*`, `shareddb.cpp`, `zone/inventory.cpp`, `tradeskills.cpp`, etc.).
- Replace the local v500 `InventorySessionLease` claim with upstream `Service`/`ZoneReservation`; do not leave both. Add a manifest entry for the two session tables (fix the v500 gap). Reconcile the two stale active lease rows. Note upstream `ZoneReservation` depends on the housing bridge's zone-thread registration and on Kithicor/trade/fungal after-delete hooks; port a minimal registry/wrappers or the required subset deliberately, not a blind copy of the 147 KB bridge.
- Add the `Housing` rule category with defaults false; keep `EnablePlayerHousing` false while NMS remains live. Because `Mercs:AllowMercs=true`, the new session service becomes the owner of the session tables on every login. Test login, logout, relog, zone change, double-login/Busy, crash-left active rows and inventory save/load before calling this done.
- After H1, Fire170 native (49 files + hooks) and T8/T9 can be finished without importing the housing content stack.

### H2 — Port the housing runtime on the integration branch

- Copy the 447 new overlay files; reconcile the two existing path collisions (`common/housing/guild_portal_db.h`, `guild_portal_service.h`; local copies differ from upstream). Use r70 root sources where overlay and root differ.
- Merge the 61-file generic patch from the pinned 8175ae6 base, not as `git apply`. A dry three-way merge against current EQS gave **12 clean / 49 conflicted** files; the heaviest are `common/patches/rof2.cpp` (16 conflicts), `zone/spell_effects.cpp` (15), `zone/main.cpp` (9), `zone/zoning.cpp` (7), CMake (6 each), `world/client.cpp` (6), `common/item_instance.cpp` (5). Also bring r70-only shared_core/hooks that the standalone overlay patch lacks (Fire/fungal, session guards, DodH/evolving hooks in the same files).
- Add CMake, opcode dispatch, rules, world/zone messaging, startup/shutdown hooks; preserve EQS customizations (multiclass, evolving items, collections, custom opcodes). Decide handler ownership at merge time: on the integration branch, remove/retire NMS registrations and make upstream the only RealEstate/GuildTrophy handler set. Do not compile both sets against the same names.
- Review the non-Housing-gated diffs as their own batch: guild bank/favor/tribute and guild deletion paths, guild roster wire (`guild_id`, `trophy_enable`), zone startup registration and shutdown signal handling. Either put EQS rule gates around them or accept/test them explicitly before the branch is deployable.
- Build gate: world, zone, shared_memory and housing helpers build with MSVC; housing rules false; with the four rules true world refuses to boot unless the full schema is present (expected fail-closed).

### H3 — Schema, seed content and runtime activation (clone DB only)

- Port all 89 migrations into EQS's custom manifest in `installer-migrations.json` order (never filename sort), not upstream's SHA-ledger installer. Expect 127 `housing_*` tables, `items` +2 columns, `guild_members` +1, 15 seed migrations and content DML. Run twice; verify schema/counts, rollback, and no change to the two pre-existing session tables.
- Use a `peq_housing_test_*` clone name so the runtime-activation gate is satisfied naturally; for production `peq`, add the exact `housing_runtime_activation` row as part of the cutover migration.
- Build content from exact client/map inputs: 12 interior maps (7 currently mismatch upstream hashes), `neighborhood.map`, `furniture06.eqg`, original meshes, generated house-variant registries and 75-plot neighborhood (71 personal + 4 guild). The supplied RoF2 client folder is an **adaptation** source: its `furniture06.eqg` matches upstream's expected SHA-256, but its `eqgame.exe` hash does **not** match upstream's pinned May-2013 client hash, and 7 of 12 EQS interior maps still mismatch. We can use the client as a source, but must either obtain the exact pinned build or formally regenerate profiles and record the accepted differences. Do not weaken hash checks silently.
- Reconcile EQS content: NMS has 80 plots vs upstream's 75 (NMS-only 30, 70, 155–157; upstream-only 73; the one owned plot 19 exists in both and matches the address; house 61874 → def 12 / zone 714 / IT20025 matches upstream). Review NMS's 1590-item placeable allowlist, 633 pet/mount profiles, 164 templates/capacity, 10 personal trophies, 90 guild trophy rows and 5 service bindings against the upstream catalog/content; choose per group: carry over, re-author under upstream, or retire. NMS addresses, bulk placeables and guild doors are not manifest-reproducible, so the live dump is the source of truth.
- Rehearse upstream representative flows on the clone with the four rules true: neighborhood/plot search/inspect/purchase; enter/exit interior; furniture place/pickup/store-all; storage/vault/crate/layout; upkeep/escrow/return; personal/guild trophies; services/pets/portal/ACL; guild hall. Then re-run with rules false to ensure the dark path leaves NMS or no-housing behavior intact.

### H4 — NMS state mapping, Lua/quest cutover, rehearsal

- Export and map the one live estate: plot 19 / 101 Brimming Way, house 61874 (definition 12, zone 714), interior instance 36, 12 placed items (ids 9,11–17,22,26–28), 5 service bindings, realtor row on account 3. There is no general NMS→upstream converter; use a hand-mapped one-estate script plus upstream services rather than direct-inserting custody rows.
- Item fidelity: NMS stored only `(item_id, charges, pose, stowed, container)`. Two of the 12 rows are evolving mounts (57367, 50851) and have already lost their full item-instance state; 3 rows have maxcharges=-1; 2 are stowed. Do not promise byte-identical migration. Either re-grant clean template instances (and accept the declared loss) or explicitly restore chosen state from a pre-placement inventory snapshot/backup. Return/verify all 12 items before retiring NMS; keep a before/after audit.
- Rewrite or retire NMS-only flows before enabling upstream: `neighborhood/Christine.lua` (one-free-home-only realtor; directly creates NMS/`house`/instance rows), 18 interior `zone.lua` files using `eq.house_*`, key/deed scripts 9015300/9015400, `#housing` GM commands and Lua bindings, `nms_housing_realtor`/`house`/instance 36 ownership, guild-banner portal routing (88737), and the upstream `guildhall/player.lua` overlay. Handle orphan instances 33/34 and stale guest 39; decide whether to keep the realtor/key/deed path or replace it with upstream native purchase.
- Archive all NMS housing tables, `house`, the three instance rows, service/realtor rows and session history; **do not drop them before acceptance**. Keep NMS code on main until cutover.
- Rehearse the whole thing on the clone: full backup → cutover → smoke → rollback from snapshot and restore baseline counts/hashes. Verify NMS mode can still serve if the cutover is aborted before any upstream player writes.

### H5 — Cutover, acceptance, cleanup

- One maintenance window: stop world and every zone; final dump; apply the tested schema/content migration (include `housing_runtime_activation` for `peq`); deploy the new binaries; set all four `Housing:*` bools true and legacy NMS off/removed; start fresh zones. World must have all schema present before the rules are enabled.
- Post-cutover smoke: owner login, plot search/inspect, interior entry, pickup/place, plus representative upstream flows above. Keep old binary and pre-cutover snapshot as the rollback path. Once upstream players write, snapshot restore + old binary is the only sound rollback; do not try to merge new upstream custody back into NMS.
- After observation: remove NMS source/CMake/commands, archive or drop `nms_*` housing tables (retain receipt), update docs (the Nov parity plan's 'out of scope' line is superseded), and record the final version/stamp.

## 4. Hard gates / decisions to settle before coding

1. **Canonical system:** confirm upstream replaces NMS. (Recommended; feature-porting into NMS is a dead end.)
2. **Delivery mode:** branch + clone rehearsal + one cutover, or a short temporary rule-dispatched mode? (Recommended: branch/cutover; a permanent dual stack is not safe.)
3. **Assets:** can we supply the exact May-2013 RoF2 client, `furniture06.eqg`, matching renderer and maps? If not, accept regenerated/rebased content profiles explicitly. This gates H3.
4. **NMS data policy:** one-estate hand migration vs fresh housing with item re-grant; evolving-mount state loss is already baked into NMS. (Recommended: audited hand migration; re-grant clean templates and record the loss.)
5. **Scope:** all 89 migrations / 75 plots / full catalog (recommended for 'more complete'), or only H1 inventory/session foundation for Underfoot first? The shared foundation is separable in value even though the full housing schema is not.
6. **Other-session coordination:** Underfoot content is still touching the same client/inventory files. Freeze or land that work before H1/H2 merges; do not run two large client/inventory branches concurrently.

## 5. Main risks to keep visible

- Size/merge surface: 449 overlay files + 61 generic files; 49 dry-merge conflicts, plus r70-only hooks that the overlay patch lacks. This is a multi-session port, not a drop-in.
- Asset hash mismatch / missing assets can block content install well before code is ready.
- NMS lease vs upstream session service on the same tables (plus stale active rows); this is the first thing to resolve and test, because it affects every login.
- Upstream identity/custody model assumes `Housing` rules and may change item serialization, world boot requirements, character deletion, guild bank/tribute and roster wire; test those separately.
- NMS-unmanaged state (addresses, bulk placeables, guild plots, v500 sessions) is not reproducible from the manifest; the live snapshot is essential.
- NMS-only realtor/key/deed/instance and Lua flows must be replaced, not left pointing at archived data.
- Upstream's Windows installer path is not fully accepted on a real Windows host; our own MSVC build and test matrix must carry that burden (and keep upstream's LF-sensitive files intact).

## 6. Public repo users with existing housing

Triptych-Triumvirate is public, so the cutover will reach other servers; our own one-estate migration must not be turned into an automatic assumption for them. Treat the housing cutover as a **breaking upgrade**.

- **Hard warning/gate, not just a notes line.** Add a startup/migration preflight that detects legacy NMS housing state — at minimum owned `nms_plot` rows, `nms_house_item`, `nms_house_service`, `nms_housing_realtor`, `house` or housing instance ownership. If any exists and the operator has not explicitly acknowledged the upgrade, do not silently run with housing vanished and do not drop/rewrite `nms_*` tables: fail closed with counts and a pointer to `docs/housing-upgrade.md`. Fresh installs and databases with no legacy housing state pass normally.
- **Tag the last NMS-compatible release** (e.g. `nms-housing-final`) and document it. Users with housing who are not ready can stay on that tag a release cycle. Under the chosen branch/cutover model, do not ship both handler stacks in `main`; the old tag is the compatibility path.
- **Warning surfaces.** Put an explicit BREAKING section in the release notes and changelog, in README/upgrade docs, and in a new `docs/housing-upgrade.md`. Add a prep/warning release or preflight report before cutover. Give server owners a short player notice to halt housing activity and return/pick up placed items before upgrading.
- **Upgrade choices for an existing server:** (1) stay on the legacy tag; (2) upgrade to a clean upstream housing start after backing up, exporting legacy state, and returning/re-granting placed items; or (3) optionally a later best-effort assisted migration for simple estates only. Do not promise generic automatic conversion: NMS has no upstream custody/reservation rows, no full item-instance state, and its realtor/key/deed, addresses, some template/capacity data and services have no 1:1 upstream equivalents.
- **H1 warning too.** The inventory-session replacement can make old active v500 lease rows look `Busy` after upgrade. Any public release containing H1 should clear/reconcile stale session rows after a clean shutdown or print a preflight warning, and release notes should tell admins to stop all zones before upgrading.

## 7. Suggested next action

Approve the replacement direction and asset/data choices, then implement **H1 only** first: shared inventory/session/projection/fence foundation, replacing the local v500 lease, with NMS housing untouched. That is the smallest slice that both unblocks Fire170/T8/T9 and is required by the complete housing stack. Rehearse H2/H3 on the branch and clone before any live housing rule is enabled.

## 8. H1 implementation checkpoint (2026-12-24)

On branch `housing-integration` (from main at v603), the first H1 slice is implemented but not deployed or live-tested:

- Added the upstream shared_core inventory/session/projection core (13 files) plus the H1 housing wrapper headers, `ZoneReservation`/zone-thread registration, `Client` claim/Has/ticket APIs, zone-entry admission and claim, custody/load rechecks, Save/OnDisconnect guards, and post-delete ticket release in EntityList.
- World admission now queues `EnterWorld` while an old zone still holds the session (`WaitForInventoryRelease`/`PollInventoryRelease` in `world/client.cpp`), enabled for `Housing || Mercs` so zone changes do not get a Busy claim on Mercs-only servers.
- Added the `Housing` rule category with the five upstream defaults (all off), removed the local v500 `InventorySessionLease`, and added v604: create the two session tables in the manifest and clear stale v500 active/unreleased rows on the maintenance boot (gate 604).
- The v604 SQL was first exercised on the scratch `peq_test` database (create, stale-row cleanup, check query; scratch tables dropped afterwards). The code compiled and linked. On 2026-12-24 the server was started on this build; v604 applied live (603 → 604), clearing the old v500 lease rows. Live smoke with the GM and non-GM tester accounts passed: login claimed a nonce-keyed epoch, logout released it, a bazaar→Plane of Knowledge zone change waited for the old writer and completed, and the non-GM login released cleanly. No inventory-session admission errors appeared in the logs. The server is left running.
- Deliberate interim adapters: a fail-closed Kithicor pending adapter instead of the full upstream `original_trade_custody` engine; the original-trade complete-delete hooks are omitted; `SetEvolvingDetails` was added without the NativeInventoryFence guard. The full upstream shared_core/original-trade port should replace these in H2.
- H1 fence complete: commit `6e6b6048` adds the upstream `NativeInventoryFence` and wires 85 guards into item/profile mutation, save, cursor, inventory, task-load and shroud paths (33 upstream sites skipped because their feature systems are not present locally). Build linked, and a Betty login/logout smoke on the fence build passed with no active lease left behind.
- Next wave: Fire170 native port first (r70 root, 37 non-fence Fire files plus hooks; no new Fire DB migration needed), then T8/T9 (source r66/r67; their DB catalogs and quest sets are separate and currently absent). The later `fire-native-inventory-lifecycle` extension is not required.
- The public upgrade warning/gate is scheduled for the cutover release, not this slice.

## 9. Fire170 native port checkpoint (2026-12-24, commit `5f345f78`)

- Ported the 37 r70 non-fence Fire170 files (35 `zone/fire_*`, `common/fire_shared_correlation.h`, `common/fire_shared_activity_origin.h`), plus `zone/task_shared_reward_identity.h` and the minimal housing item identity surface Fire reads (`ItemData::HousingDefinitionID`, `ItemInstance` housing estate/house/crate ids + accessors, copy-constructor preimages, `ItemTimer` friend, `ItemInstQueue::Swap`). The later `fire-native-inventory-lifecycle` extension batches are not required or used.
- Fire hooks are wired across the world/zone task, NPC, corpse, door, movement, attack, trading, spell, inventory and zone paths from r70 root while preserving EQS custom code and the H1/fence changes. Fire quests are in: `lua_modules/rof2_underfoot_tier8.lua` + `_data.lua`, `brellstemple/v0/490061.lua`, `brellstemple/v1/490912.lua`, `brellstemple/v0/player.lua`; the old `brellstemple/490061.lua` placeholder and its `tier89` entry are removed. No new DB migration: v595 already has the Fire content and receipt tables.
- Build is green (full Release build, exit 0). Live smoke on the Fire build: zoned the GM tester to `brellstemple` v0, targeted `#Gotonur` and hailed; the giver and its spawn (149749) resolve and respond. Saying `prove` initially did **not** assign task 920167: temporary diagnostics showed the native path reached `InitialAdmissionNative::Request` with all conditions matching except `has_reward_selection=0`. The local reward-selection catalog (older than r70) rejected Task sets whose options are all `common_to_all`, while upstream r70 exempts `RewardSelectionSource::Task` from that check. Carrying upstream's two-line Task exemption (commit `191c8ff4`; loaded selectable sets 18 -> 21) makes `prove` assign 920167 in a clean-build live smoke. Only the first Fire step (task acceptance) has been live-smoked; the rest of the Fire run was not exercised.
- T8/T9 are still absent: fungal native files, `UnderfootProgression` Tier 8 victory/attendance/request definitions, `EnableTier9Progression`, attendance tables, and the T8/T9 quests/gates. Fire completion currently archives normally but does not record a Tier 8 attendance victory.
- **ItemData layout change requires rebuilding the item shared-memory cache.** Adding `HousingDefinitionID` changes `sizeof(EQ::ItemData)`; an existing `shared/items` file was written with the old layout and made the server send malformed `OP_CharInventory` packets (probe: malformed gameplay packet 0x5ca6). The old `shared_memory/items.cpp` reserved 0xFFFFFFF elements, whose sizing now overflows uint32 and crashes. `shared_memory/items.cpp` was aligned with upstream r70 (size from the real `GetItemsCount` items/max item) and the local cache was regenerated: 393 MB instead of the stale 3.2 GB file. Upgrade step: stop zones/world, delete `shared/items` and run `shared_memory.exe items` (or `shared-memory.bat`) after deploying this build.

## 10. T8 checkpoint (2026-12-24, commit `98ca3a56`)

- Ported the r66 T8 server slice on top of the r67 shared C++: Underfoot progression Tier 8 request/victory/mask state, roster/attendance archive for Tier 8, world task proof routing, zone gates, Lua bindings; Bonfire rescue spell; hand-in remainder custody (`94e5f727` adaptation); `Lua_ItemInst::GetItemType`; the `IsProofMission` solo allowance for T8/Hatchlings/Fire, and the 920166 multiclass reward filter. The 10 fungal native files and hooks were also ported (they were left out of the Fire port).
- Quests: 49 r66 T8 paths synced to staging and runtime (48 at r67 state, `stonesnake/v0/player.lua` at r66 because r67 needs the T9 hatchlings module); tier67 module/data at r67; obsolete wrappers and `rof2_underfoot_tier89.lua` removed.
- v605 applied at boot: 14 T8 tasks, 109 activities, 3 DZ templates (920162/920144/920174, min_players=1), zone 484 v1, 34 NPCs, 16 spawns, 6 loot families, `underfoot_tier8_attendance`; `Underfoot:EnableTier9Progression=true`. Existing 481/487/490 v1 rows and v1 ambient spawns were kept (EQS safe points); only new zone/spawn rows inserted. `underfoot_hatchlings_attendance` is created as a prerequisite for the r67 shared C++.
- Verified after boot: db_version 605, 35 zones, no quest/script errors; Betty login/logout smoke passed with no active session. Full T8 gameplay clear was not run.
- Note: upstream r67 `CanEnterUnderfootPublicZone(492)` returns false for brellsarena (a private shared assignment). EQS has only 60 stock spawns there and no access path/quest; the upstream gate is kept for parity. If EQS later wants public access there, that needs an explicit exemption.

## 11. T9 checkpoint (2026-12-24, commit `78b3002c`)

- Added the r67 T9 quest set (24 new files + final `stonesnake/v0/player.lua`, hatchlings module/data) and v606: 6 tasks (5 access + Kill the Hatchlings 920166, 51 activities), zone 489 v1, DZ 920166, 13 NPCs, 23 spawn groups/spawns, 1 loot family (14 entries), 12 ground spawns, 1 object, 2 tradeskill recipes and 10 entries. `920166` task and DZ set to min_players=1/max_players=6.
- The 230 upstream SIGNAL guards were mechanically converted to the EQS `_v606_pre` / `_v606_post` temp-table CHECK pattern; `underfoot_hatchlings_attendance` already exists from v605 (IF NOT EXISTS). The migration was verified pre/post and by apply on a cloned v605 scratch subset before boot.
- v606 applied at boot: db_version 606, 35 zones, no quest/script errors; login/logout smoke passed with no active session. T8/T9/Underfoot and the Fire170 chain are now all landed on the branch. This completes the pre-housing Underfoot work; the next step is the H2/H3 housing wave (H2 runtime port, H3 schema/content on a clone).

## 12. H2 wave started (2026-12-24, branch `housing-h2` off main `130ca220`)

- Local `main` was fast-forwarded to `housing-integration` (`130ca220`) first; H2 work is on `housing-h2` from there so main stays buildable.
- Imported the r70 housing source: all 313 `common/housing` files (286 source/support files copied), the 54 zone housing/`client_housing*` sources (overwriting the H1 `housing_inventory_bridge.*` and `inventory_session_owner.*` stubs with upstream), `world/wguild_trophies.cpp`, and the remaining `common/shared_core` files (30 total, overwriting the H1 subset where upstream is newer).
- Added the first dependency deps: full upstream `ItemData` Housing fields block (Placeable, HousingHousepetFilename, HousingPlaceable/Furniture metadata, etc. — this also changes `sizeof(ItemData)` again, so the item shared-memory cache must be rebuilt after H2 builds), `InventoryRepository::LoadRow`/`LoadSnapshot` API, `ItemInstance::CloneWithNewSerial`, and CMake entries (26 common housing cpps, 25 zone housing cpps, wguild_trophies).
- Build state at this checkpoint: `common` compiles past the ItemData/repository errors; zone/world fail with ~547 errors from the not-yet-ported cross-cutting hooks (clients, packet serialization, world guild/servertalk, client housing member state, etc.). The next H2 step is the generic-file merge from r70 (client.h/cpp, client_packet, rof2 item tail, world wguild_mgr/servertalk, zone wiring, startup hooks). Server was stopped for the build.

## 13. H2 runtime port complete (2026-12-24, branch `housing-h2`)

- Full housing runtime is imported: 313 `common/housing` files, the 54 zone `client_housing*`/`housing_*` sources, `world/wguild_trophies.cpp` and the complete `common/shared_core`; r70 generic hook hunks were merged across 62 files (3-way from 8175ae6 base, 43 conflicts hand-resolved) and the build is **green**: full `rebuild_server.bat` exit 0, `common`, `world`, `zone`, and the four `common/housing/install` CLIs all link.
- **NMS housing retired as a handler set on this branch** (per plan H2): the 7 NMS housing cpp files are no longer compiled; the 24 NMS opcode registrations and all NMS direct hooks were removed (`HousingClientProcess`, `HousingDoorClick`, portal popup, `AllowsMerchant`, `TryStoneHandIn`, `SendRealEstateIdentity`, NMS personal-trophy loop, `#housing`/`#leaverealestate`). NMS sources stay on disk unbuilt for the H4 state map. Upstream RealEstate/GuildTrophy/portal paths are now the only handlers.
- Integration decisions: EQS inventory is 18 columns (`item_unique_id`=16, `guid`=17) so the r70 17-column `InventoryRepository::LoadRow`/`LoadSnapshot` was adapted (house preload + original-trade custody + house inventory swap updated); `CustodyCodec` does not carry EQS `item_unique_id` (known gap); the EvolvingItemCustody branch only applies when `Housing:EnablePlayerHousing` is on; the r70 Kithicor `OriginalTradeTransforms::AfterCompleteDelete` calls were dropped from `inventory_session_owner.cpp` (Kithicor poison-trade stack not ported; H1 fungal `AfterCompleteDelete` kept); the RoF2 metadata tail merge keeps the EQS NMS trophy tail gated on `EnablePlayerHousing`; H1 admission/fence checks and Fire hooks are preserved.
- Known H2 gaps to carry into H4: r70 `object.*` extras beyond the minimal recipe301 pieces (`TrophyCertificate55`, ground-spawn collectibles, DodhLongshadowSource, `m_click_only`) were not ported; upstream r67 `Kithicor` trade transform hooks absent; upstream housing startup code is compiled but not yet exercised because the DB is still at v606 (H3 schema/content not applied).
- Build artifacts now carry the H2 binaries. H2 was booted on the unchanged v606 DB with housing rules off: 35 zones came up and the **Betty login/logout smoke passed** (0 active sessions) after regenerating `shared/items` for the grown `ItemData` (432,029,364 bytes; old cache kept as `shared/items.before-h2`). shared_memory logs the expected pre-H3 warnings that native housing item metadata columns are unavailable. This is a smoke only — the housing runtime itself is not enabled yet.

## 14. H3 next (not started)

- Apply the housing schema/content family (v607+): the 89 upstream housing migrations / 127 tables, catalog/content install (housing_install / housing_capacity CLIs), plus the install-order preflight against v606. Validate on a clone first; keep H2/rules off until the schema and content checks pass.
- Then a first H2+H3 boot smoke (world start, zone boot, `Housing:EnablePlayerHousing` gate) and cutover decisions from plan §4–§6.
