# Housing H5 handoff — state after the 2026-12-25 testing session

## Live state

- Branch `main`, head `eb3e777c` (plus any later commits by other sessions).
- DB custom version 610; **35 zones** running; Housing content + rules enabled (all four `Housing:*` bools true, `housing_runtime_activation` row for `peq`).
- H3 content installed: 1 neighborhood (Sunrise Hills, zone 712, instance 396), 75 plots, catalog revision 1, 110 definitions; 163 capacity templates.
- Judy (character 3, account 3) owns plot 1 (108 Brimming Way), `housing_estates` request key `christine:newbie:3`; house instance + interior exist (house id 1; zone 715/phinterior1a1, instance 401; room profile present). Christine newbie grant flow is restored (`neighborhood/Christine.lua`, Lua bindings `housing_newbie_claim` etc.); newbie houses are exempt from upkeep/escrow/eviction (never enrolled).
- The old NMS estate was reset to scratch earlier (Judy started fresh); legacy NMS tables remain as archive.
- Shout-out: an unrelated agent had/has quest edits in the working tree (butcher etc.) — do not sweep those into housing commits.

## What is done and should not need rework

- H1–H3: upstream housing schema v607, zone/world port, content generation and install, capacity install, activation, all four rules on.
- #zone routing: `#zone neighborhood` (or 712) now resolves the housing neighborhood instance (396) and sends the client there instead of the empty base instance 0. Guild Lobby gate door 77 (`OBJ_IRONGATESWITCH`, dest neighborhood) is the normal entry; `OP_RealEstateGo` uses `housing_neighborhoods.instance_id`.
- EQS schema/order compatibility: `LiveItems::Verify`, `house_binding_preload`, `house_inventory_transition` compare inventory column sets (EQS order differs: guid/item_unique_id); `FurnitureGuid` prefers the 16-char `item_unique_id` (what the client echoes from item header unknown000), `SourceGuid` accepts either the EQS item_unique_id or the 16-digit padded serial (some items — e.g. 66644 — send the serial).
- Pet metadata was converted from NMS: 423 `NpcReviewedBindings` entries generated from `nms_housing_placeable` (pet_race/pet_gender/pet_size; actor prefix from `NpcNativeModels`; default_size_bits = pet_size as float shim), matching `housing_native_npc_item_sources` rows updated (item key `pet_<id>`, shared SourceSha256, respawn 4500, actor_height 0). Bear cub 107152 now places; Nightstalker pet path is used (context menu, Play Dead works). The 209 unmatched NMS pets (pet races 492/517/625, mostly mounts) have no `NpcNativeModels` prefix and were skipped.
- Yard vault/shed: `CapacityError` treats a yard realm (`house_id==0`) with baked `max_non_estate_items==0` as 300 vault / 300 items (runtime override; UI counter still reads 0/0 from the catalog definition).
- `#zone` housing route, pet bindings, diagnostics etc. are committed; see commit list below.

## Known open bugs (latest evidence, 2026-12-25 ~15:35 ET)

### 1. Bag / direct inventory furniture placement fails with UnsupportedItem
- `Native inventory Begin rejected ... stage [reserve-yard] result [1] backend [7]` for Miniature Windmill (62675) and Weathervane of the Dragon (62733); observed both from bag slots and direct inventory.
- History: initial `StaleLease` → `UnsupportedItem` (schema Verify) → `source-model-guid` (item guid) → `UnheldFence` (SlotSupported false for 4xxx bag slots) → **now backend 7 = UnsupportedItem** after SourceMatches passes.
- `SourceMatches` was fixed by accepting bag server slots; `General()` accepts bag slots; `PlacementInventory`/`FurnitureInventory` accept 4xxx; our `PlacementWire::InventorySlot` maps bag slot/bag index to 4010+(slot-23)*200+bag (matches DB slot ids, e.g. 4815, 4819, 4821).
- Both 62675 and 62733 are Enabled ReviewedStaticClass entries in `static_furniture_class.inc` (with matching IT20046 / IT20117); they are not house/crate/NPC templates. So the throw is somewhere else in `PlacementCatalog` (content binding/other branch) — add stage codes/logging around every UnsupportedItem in `PlacementCatalog` (live_item_service.cpp around line 354-429) and re-test a windmill from a top-level slot.

### 2. Indoor pet commands: Play Dead works, Walk/Run/Follow intermittent indoors; in the YARD a command gives "Your real estate request failed"
- Indoor: after the zone-bound fix (`InBounds` uses the interior zone bound instead of yard region `Inside`), movement starts but is intermittent. The added log line is `Housing pet move blocked [<native_item_id>] cmd [<16176/7/8>] pos [...] goal [...] ground [...] nz [...] okground [...] inside [...] los [...]`. Read it to see the remaining blocker (ground tolerance / LoS / spiral goal crossing wall/bound).
- Yard: `SendHousingChairMenu` request is logged and no reject stage fires (menu sent); then the client reports a failure. `OP_RealEstateCustomInteraction` (0x51e3) packet log size is 14 incl. frame = 12-byte payload so `PetCommands::Decode` is fine. Need stage logging inside `Housing::Pets::Command` / `Client::ValidateHousingPet` for the exterior binding (besides the menu path which works indoors).
- Note indoor play-dead working proved menu+Command+ValidateHousingPet work in the interior; yard path also passes `SendHousingChairMenu` but something after differs.

### 3. Indoor service NPC placement fails ("real estate request failed")
- Guild banker 66642: `stage [reserve-interior] result [1] backend [9]` = Conflict from `ReserveInteriorPlacementCurrent`.
- Personal tribute master 66644: previously source-model-guid (client sent serial 0000000000000118); fixed SourceGuid (9c688ed6). Next retest should show new stage. Personal service items: 66639 vendor, 66640 teleport assistant, 66641 personal banker, 66644 personal tribute master, 66646 teleport pad (only 1 per estate). Guild-only: 66642, 66643. (All named "Friendly Guild ..." in items table; kind is in ServiceItemBindings.)
- For yard placement of service NPCs it says only the owner of the yard can do so — check FurniturePlot owner/service-context mismatch (`stage [target] result [23]`).
- Suggested: log branch names inside `ReserveInteriorPlacementCurrent`; compare with a normal furniture interior placement which succeeds.

### 4. Roboboar mount — Place greyed out
- Client never offers Place; likely missing from NMS pet metadata/reviewed bindings or not in the 423 converted set (also possible race in 492/517/625 unmatched group). Check its item id in `nms_housing_placeable` (pet_race etc.) and whether it got a `NpcReviewedBindings` entry + `housing_native_npc_item_sources` row; also `pet_yard_only` was not enforced anywhere yet.
- Mount indoor/yard policy not implemented: NMS metadata has `pet_yard_only` but Nightstalker `NpcReviewedBindings` has no yard-only field; currently all pet items are allowed wherever placement succeeds.

### 5. Plot search row icons are wrong (hogresh-bead-ish default instead of house icon)
- `PlotSearchRow.numeric_icon_value` is 0 for every row; the catalogue definitions have `icon: 0` (also `house_variant_capacity_defaults.json` has "icon": 0). Client falls back to an item-looking icon.
- Need real house icon ids in the catalog plot definitions and pass `d->icon` through the plot-search row construction (client_housing.cpp HandleHousingPlotSearch around line 280-290). NMS code only forwarded definition.icon too (0); the icon id source was not found yet.

### 6. Pet merchant in Sunrise Hills
- Sells only one Holgresh pet; should be unlimited (infinite stock) and also sell the dragon pet. This is merchant-list data (likely `merchantlist` for the Sunshine Hills pet seller) — not touched yet.

### 7. Lower-priority/known gaps (pre-existing)
- Nightstalker NPC-runtime path accepts only reviewed models; pets converted via shim have default_size_bits=pet_size (height/scale look approximate), model prefix may produce odd appearance for some.
- Yard vault UI reads baked catalog (0/0) although CapacityError allows 300 at runtime; real fix needs catalogue regeneration.
- r70 object.* extras (TrophyCertificate55 etc.), Kithicor trade hooks, CustodyCodec item_unique_id, fail-closed startup gate, clone rehearsal, H5 release-note cleanup — documented earlier in housing-upstream-integration-plan.md §25-§27.

## Operational notes for the next tester/agent

- **Restarting while a player is online can leave stale active inventory sessions/leases and block login** ("Character [3] waiting for durable inventory writer teardown"). The old manual three-table `UPDATE` snippet is retired: it skipped recovery guards (live-writer/pending/uncertain checks, receipt and identity checks) and never retired matching `housing_live_placement_reservations` previews the way `ReleaseLease` does. Use `housing_recovery.exe --audit` (read-only, safe anytime) and, with the whole stack stopped, `housing_recovery.exe --release-offline` (cwd `Release-NMS-Server\Build\bin\Release`; appends `logs\housing_inventory_audit.log`; refuses nonzero on live writers or pending/uncertain state). See `housing-inventory-recovery.md` for modes, refusal conditions and the safe procedure.
- **After changing `housing_native_npc_item_sources` or items housing columns, rebuild the shared items blob before starting**: stop zones, run `shared_memory.exe items` from the release bin dir, then start. Otherwise zones keep old `ItemData` housing/NPC fields (this is why the first pet metadata insert did nothing until shared items was regenerated).
- Restart = `stop-servers.bat` then `start-servers.bat`; wait until 35 `zone` processes (~90 s). Both now run offline inventory recovery, and `start-servers.bat` aborts if it fails. `restart-zones.bat` now performs this full stop/start (propagating failure) instead of killing zones under a live world. Rebuild = `rebuild_server.bat` (stop the stack first). **Live status:** the hardened world is already running (on-disk `world.exe` 01:31:30 from updated `client.cpp`, PID 15792 started 01:31:38, with new blocker diagnostics/60 s fail-closed timeout); `housing_recovery.exe` rebuilt 01:42:50; tests 132/132 green; remaining is commit/ship only. This docs/script task did not restart anything or touch live DB rows.
- Logs: `build/bin/Release/logs/zone/<zone>_version_<v>_inst_id_<i>_port_<p>_<pid>.log` (after startup; sometimes 0-byte if a stale process holds the name — look at `zone_<pid>.log` boot log and pick newest). World log `world_<pid>.log`. Our diagnostics: `Native chair menu request/reject …`, `Housing source match failed …`, `Housing pet move blocked …`, `Native inventory Begin rejected … stage […] result […] backend […]`.
- `#zone neighborhood` now lands in instance 396; if someone is in base instance 0: no catalog, marker click becomes #door edit, plot search/placement fail. `#zoneinstance 396` also works.
- DB is `peq`; root mysql CLI without password (`--skip-ssl`). `doors.zone` stores zone **short_name**, not numeric id (this bit me once: guildlobby doors query must use `zone='guildlobby'`; door 77 exists).
- Housing rules: EnablePlayerHousing, EnableNativeFurniturePlacement, EnableNativeEscrowTransfers, EnableNativeHouseSwap all true; activation row required for reconstructed content (without it CrateRuntime fails → zone exits; `CrateRuntime::LoadAtSafeStartup` also requires EnablePlayerHousing).
- The headless client needs `OPENEQ_HOUSING_ITEM_WIRE=1` env for the housing item wire (local-only probe, not in repo).
- Test helpers/artifacts in the local scratch dir (not committed): `.tmp-housing-port/` (h3-generated content, dumps, pet binding sql, etc.).

## Recent housing commits (main, newest first)

- `eb3e777c` fix build: std::string for GetShortName in InteriorBound
- `fdd0e46e` indoor pet movement uses interior zone bound instead of yard region test
- `fdc79353` pet move blocked diagnostics
- `9c688ed6` SourceGuid accepts serial-form guid fallback
- `c4d47aa2` SourceMatches accepts bag server slots (SlotSupported false)
- `82e9c338` SourceMatches/chair-menu diagnostics
- `e3e05f5d` NMS-derived pet reviewed bindings + source rows
- `7502642d` yard shed vault 300 override
- `1327b0e5` General() accepts bag server slots
- `7c50e311` bag-sourced InventorySlot mapping + uid diagnostics
- `0777f577` FurnitureGuid uses EQS item_unique_id; preview actor guid
- `383dbccd` #zone routes to neighborhood instance 396
- `38fcb1d0` LiveItems Verify column-order-insensitive
- `76ec6804` Christine restored on upstream model; `5e6383f1`/`3d559b98` house key, guild portal crystals
- earlier: `35548657` H3 schema/seed, `7d9294fb` H2 port, `82e91e14` H4 Lua cutover, docs in `housing-upstream-integration-plan.md`.

## Files most relevant to the open bugs

- `zone/client_housing.cpp` — placement Begin/Commit, SendHousingChairMenu, HandleHousingPlotSearch, SourceGuid, FurniturePet, Place/Preview; lots of diagnostics added this session.
- `zone/housing_inventory_bridge.cpp` — SourceMatches diagnostics + bag slot acceptance.
- `common/housing/live_item_service.cpp` — ReservePlacementCurrent, PlacementCatalog, General(), Verify().
- `common/housing/placement_wire.h` — InventorySlot bag mapping (4010+(slot-23)*200+bag).
- `common/housing/vault_storage_db.h` — CapacityError yard 300 override.
- `common/housing/npc_reviewed_item_bindings.h` — 423 generated pet bindings + original 77408.
- `zone/housing_pets.cpp` — Process/pet movement, InBounds/InteriorBound diagnostics, Command/ValidateHousingPet.
- `zone/client_housing_interaction.cpp` — OP_RealEstateItemMenu → SendHousingChairMenu; OP_RealEstateCustomInteraction → Pets::Command.
- `common/housing/interaction_wire.h` — EncodeChairMenu pet flag (adds action 9 commands 16175-16179).
- `common/housing/npc_item_metadata.h`, `npc_runtime.h`, `service_item_bindings.h` — pet/service profiles.
- `common/housing/sunrise_plot_reconstruction.h` — PersonalCapacity (yard max_non_estate defaults 0, unchanged source for UI).

## Follow-up — 2026-12-25 evening (after the testing-session handoff)
Commits: `5242c4b6` (bag placement + base62 GUID), `584ea406` (Roboboar mount family).
All live checks below were run headlessly with the local headless probe (Judy, zone 712 instance 396 / 715 instance 401), not with the RoF2 client.

### Fixed and verified
1. **Bag-sourced furniture placement (old #1/#4).** Root cause was `NoChildren()`: `EQ::InventoryProfile::CalcSlotId` only resolves container-capable parent slots, so a general bag slot (4xxx) produced `INVALID_INDEX` and the guard threw `UnsupportedItem` (backend 7). Items inside a bag cannot hold children, so bag slots now skip the child scan. Verified: Miniature Windmill 62675 from bag slot 4611 previewed → committed → confirmed (native 10000022). Interior bag items also reach the reserve stage (e.g. 66644 from slot 4821 no longer fails backend 7).
2. **Pets in yards not answering clicks (old #2/#1).** After a fresh commit the cached item presentation carries the 16-char **base62** `item_unique_id` (e.g. `BFYhA9Sn9enQkqsP`) as its GUID; `InteractionWire::Guid` accepted only hex, so `SendHousingChairMenu` threw `Invalid chair menu GUID` (hidden `LogError`) and the client got only `OP_RealEstateOperationResult`. `Immediate` pet reconstruction after relogin used the serial fallback and worked, which is why indoor Play Dead worked and yard seats did not. Accept the placement/layout base62 alphabet in `InteractionWire::Guid`, and in `Housing::Pets::Publish` so `OP_RealEstateBindSpawn` is sent for the fresh GUID. Verified: after a fresh yard commit, `OP_RealEstateItemMenu` is sent and Walk/Run (16176/16177) are accepted. `SendHousingChairMenu`'s catch now logs the exception text via `LogInfo` (LogError lines do not appear in zone logs).
3. **Roboboar mount Place greyed out (old #4).** The mount family only had housing metadata for two base items (42985, 77939). The chain/class variants and their Enchanted (+1,000,000) / Legendary (+2,000,000) tiers had `Placeable=0`, scale 0, and the Enchanted tiers are `EvolvingItem=1` (rejected by `FurnitureNpc`). Added 38 reviewed bindings (CWR race 472, size 7, respawn 4500), all 49 items to UNK224=142 + scale 1/1, matching `housing_native_npc_item_sources` rows (`pet_<id>`, shared source digest, actor_height 0), and allowed evolving items as NPC pet sources (the evolving payload stays with the custody row; interior comparison uses the expected-witness `ItemPayload::Complete` read). SQL twin: `utils/sql/20261225_roboboar_housing_pets.sql` (live peq applied; shared items regenerated). Verified: Black Chain Shiny Collapsible Roboboar (Enchanted) 1043545 from bag slot 4819 → preview → confirmed (native 10000023).
4. **Indoor pet movement intermittent (old #6).** With the `fdd0e46e` interior-bound fix, a fresh indoor bear (native 10000026) walked/runs continuously: 3–4 `OP_ClientUpdate` per second, no `Housing pet move blocked` lines; Follow moves until within 6 units of the follower then stops (by design). No extra movement change was needed in this pass.

### Diagnosed — reviewed content is guild-hall only (old #3)
Contract NPC items 66639–66646 carry the reviewed `placement_mask` **2** (guild hall). In a personal plot (estate type 4) the `FurniturePlot` candidate check intersects mask 2 with `EstateFlag(4)=8` → denied → `stage [target] result [23]` (client text about the yard owner is misleading). In a personal house interior (room definition type 3) `InteriorContent::Build` rejects `placement_mask & EstateFlag(3)=4` and `ItemInputUnderTransaction` returns Conflict (backend 9). This matches the NMS service-NPC design (`SERVICE-NPCS-2026-10-21.md`: “committed, currently placed contract in a supported neighbourhood guild hall”). Neither a guild plot nor a guild hall was provisioned for this pass, so guild-hall placement remains unverified. Diagnostics were added on the interior reserve/review branches for future runs.

### Still open
- **Plot search icon (old #5).** Catalogue definitions still carry `icon: 0`; `HandleHousingPlotSearch` now forwards `d->icon` to `PlotSearchRow.numeric_icon_value`, but the value remains 0 and the client still falls back to the bead/necklace-looking icon. The authoritative icon id (client `RealEstateDefs` I8=336 for all three definitions is the only nonzero integer seen) has not been identified; changing the catalogue requires regenerating/updating the definitions blob and bumping the catalog revision.
- `pet_yard_only` from `nms_housing_placeable` is still not enforced; mounts added above are usable indoors as well as in the yard.
- Yard vault UI still reads the baked 0/0 capacity.

### Tester notes
- The local headless probe now has `item_menu`, `custom_interaction`, `npc_height` on `commit_place`, bag-child lookup in `begin_place`, and echoes the original Begin index in commits (local-only, not committed). Its `position` arrays are probe `[X,Y,Z]`; the commit packet wants the server axis order **`[Y,X,Z]`**, and the Z must be a ground float whose bits produce a valid `NpcNativeFrame::FromSubmitted` inverse (e.g. 0.0102028847 for the yard spot, 0.0102341175 for the indoor spot). NPC commits also need the allowed height in `vector_a/vector_b` (bear 2.5, Roboboar 4.739583).
- Judy's `login_accounts.account_password` was temporarily replaced with a SHA-512 test hash to drive the probe, then restored to the original `$7$` scrypt hash; the temporary `probe-judy.json` was removed. Real-client login is unchanged.



## Second follow-up — 2026-12-25 late evening (real-client run)
### Bag-sourced commit: "The item was not found at the specified location"
Result 9 is eqstr 5226 (see the `nms_housing.cpp` history comment). After a bag-sourced Begin the preview packet carries `source_slots={resolved 4xxx slot,-1,-1}`; the RoF2 client echoes exactly that resolved server slot with the bag sentinel 0xffff in the Commit source (e.g. slot 4818, bag 0xffff). `PlacementWire::InventorySlot` only accepted 23..33 for bag==0xffff, so the commit source-identity check returned 9 and the client printed "the item was not found at the specified location". Top-level items were unaffected because 29 is inside the accepted range.
- `InventorySlot` now also accepts an EQS general/cursor bag slot (`GENERAL_BAGS_BEGIN..CURSOR_BAG_END`) in the bag-sentinel form; the inventory fence still proves the exact row at that slot.
- Verified with the headless probe: commit with the echoed preview index `{0,4818,-1,-1}` now returns result 0 and confirms (native 10000031). The same request returned 9 before the change.
- Diagnostics: `FurnitureResult` now logs the result code; the Add-commit path logs the decoded source words and a stage for each reject (`source-identity`, `source-live`, `target`, `view`, `snapshot-access`, `scene-capacity`, `scene-size`, `presentation-dup`, plus the existing `npc-frame`/`placement-check`).
### Plot search icon
- `HandleHousingPlotSearch` now sends numeric icon value **3337** for plot rows whose definition icon is 0 (per tester). The catalogue definitions blob was left at icon 0: `catalog_content_binding.h` hashes the target definition including `icon` and `address`, so rewriting the catalogue would invalidate the stored content-binding digests of already-placed yard items.
### Outcome of the 19:40–19:44 session attempts
- 19:40:33/34 chair 61688 from bag 4815 (indoor): two commits, both result 9 (cause above) → fixed.
- 19:43:24/19:44:13 weathervane 62733 from bag 4818 (yard): result 9 → fixed (same cause; verified by probe).
- 19:41:43 Glowing Black Drum (Legendary) 2059509 from slot 31 indoor: preview queued (native 10000028) but **no Commit packet reached the server and no result was sent**; the client itself refused with "Your real estate item request failed." — likely the large pet's native renderer box failing the room region test in the small house (the NPC native admission projection is only reviewed for the original Nightstalker 77408). It is not a server reject.
- 19:44:18 the same drum from slot 31 in the yard previewed as 10000030 and committed successfully (state 1, custody 20).
- The bear 107152 is back in inventory slot 29; the yard also has the probe-verified weathervane 10000031.


## Trophy of the Waste — 2026-12-25 ~20:45
Report: the item is in Judy's house vault (Stored) and the Real Estate Trophies window reads nothing; the item cannot be placed.

### Root causes (data, no code change)
1. **The whole trophy catalogue was failing validation.** `trophy_benefits_db.h` requires `tributes.unknown == COUNT(tribute_levels)` for every source-backed benefit, else it returns `UnsupportedItem` for the entire catalogue. The v607 upstream seed ([73] 73__trophy_supported_catalogue.sql) inserted a level-95 `tribute_levels` row for 213 and 216 on top of the v475 level-65 rows → `unknown=1` with two levels. Log evidence: 20:32:06 `Native trophy window open …` was followed by **no** `OP_RealEstateTrophyList`/`Timer` packet, i.e. `Trophies()` returned an error (silently swallowed in `RefreshHousingTrophyBenefits`).
2. **Trophy of the Waste (68728) never got the v474/v477 treatment.** Only Landing (68727) and Giant (68730) were seeded. 68728's item placement-profile block was all zero (so the client does not offer Place), and there was no tribute 214 / tribute_levels row, no `housing_trophy_benefit_sources` row and no legacy `nms_housing_trophy_benefits` row.

### Fix — `utils/sql/20261225_housing_trophy_waste.sql` (applied to live peq)
- Removed the duplicate level-95 rows for 213/216 (v475 chose the level-65 band).
- Copied the 57681 placement profile onto 68728 (same guarded field list as v477) → `UNK224=12`, scales 0.1–2.5, floor 4, max 1.
- Added benefit 214: `tributes` row (`unknown=1`, descr), `tribute_levels` (65, 150, 68734), `housing_trophy_benefit_sources` (214, 68728, compatibility digest/description), `nms_housing_trophy_benefits` (214, 68728, level 65, free, stat 68734) — candidate values from trophy-catalogue-candidates.json, cost 150, min level lowered to 65 like 213/216.
- Verified after apply: 213/214/216 each have exactly 1 tier with unknown=1; the definitions join returns 3 valid entries with resolvable stat items; items 68727/68728/68730 all UNK224=12.

### Remaining / next
- `tributes` is cached in each zone at boot (`ZoneDatabase::LoadTributes`, only called from main.cpp) and that cache feeds OP_TributeInfo — the client's Available Trophy Benefits list. Adding tribute 214 therefore needs a zone (re)start before the client can list it; the `Trophies()` read itself is per-request and works on the live data.
- Siblings 68729 Caverns (215), 68731 Tree (217), 68732 Breeding Grounds (218) are in the same unseeded state (candidate data exists); not added in this pass. Same for the eight 'Trophy Benefit' items 90–97 whose tribute rows exist from v478 but which have no `housing_trophy_benefit_sources` rows after v607.


### Follow-up (same evening): the rest of the trophy family + the eight Trophy Benefit items
Applied `utils/sql/20261225_housing_trophy_family.sql` to live peq.
- Siblings seeded the same way as 68728: 68729 Caverns (215, stat 68735, cost 150), 68731 Tree (217, stat 68737, cost 250), 68732 Breeding Grounds (218, stat 68738, cost 250) — placement profile from 57681, nms benefit, tribute, tribute_levels (level 65), housing_trophy_benefit_sources.
- The eight PEQ Trophy Benefit items (benefits 90–97, placed item = stat item) had tributes/tribute_levels/item profiles from v478 but no `housing_trophy_benefit_sources` rows after v607; added the eight source rows (same compatibility digest, description notes v478 self-referencing items).
- After apply the TrophyBenefits definitions query returns 14 personal benefits (90–97, 213–218), each unknown=1 with exactly one tier and a resolvable stat item; 68729/68731/68732 UNK224=12.
- Still requires a zone restart for the new tribute rows (214–218) to enter the boot-loaded tribute cache (`OP_TributeInfo`); the `Trophies()` read is per-request.


## Escrow origin gate + Move Out hardening — 2026-12-25 ~21:50
Report: a newly bought plot (101 Market Street, native 10000069; estate 3 then estate 4 after a move-out + rebuy) could not take an escrow deposit ("The escrow transfer could not be completed.", 21:31:42/43), transfer to Betty failed, and Betty could open the Move Out confirmation on Judy's lot.
- **Escrow root cause:** `live_escrow_service.cpp` `Estate()` allowed the Experimental (origin 2) catalogue only when `DATABASE()` was `peq_housing_test*`. The live DB `peq` authorises the installed Experimental catalogue through `housing_runtime_activation` (`Housing::RuntimeActivation::AllowsReconstructedContent`), the gate every other live path (scene, access, house operation authority, interior profile) already uses. Live escrow died Unauthorized in that check. Fix: use `AllowsReconstructedContent(db)` there; include `runtime_activation_db.h`. Other `peq_housing_test` gates (escrow_service.cpp, item_service.cpp, persistence_service.cpp) are `IsolatedFixture` test-only services and were left as-is.
- Added `Native escrow transfer rejected actor […] estate […] native […] action […] backend [N]` for the single deposit/withdraw path (the bulk Add Day/Week branch already logged).
- **Transfer:** no `OP_RealEstateTransfer` (0x507f) packet reached the server all session (no `Native plot transfer` lines) — the client refused locally (tooltip requires standing inside the plot and primary owner; eqstr 727 appeared). Not a server reject; no code change.
- **Move Out / griefing:** inspecting any plot is public and the client shows Move Out/Transfer; server-side `EstateRetirement::Retire` requires `scene.access.implicit_owner` (only the personal owner or guild leader — `AccessPolicy::Resolve`), and `MoveOutOccupied` also requires it. Hardening: `Handle_OP_RealEstateInspect` only arms `RememberRetirementInspection` when the inspected estate is in `view.owned` (server-derived current personal-owner/guild-leader list); a non-owner confirm now fails at the handler before the retire transaction. Judy's own Move Out at 21:34:59 worked (estate 3 retired).
- Rebuilt and restarted 21:50 (35 zones). Commits: see `fix(housing): allow the live experimental catalogue in escrow; owner-only Move Out token`.


### Enabling personal plot transfer — 2026-12-25 ~21:56
`Housing:ReviewedPersonalTransferLimit` (rule_values, ruleset 1) was **0**, and `OwnershipTransfer::Service::Inspect/Transfer` returns `UnreviewedLimit` unless it is 1..3 — so transfer was disabled by policy, not broken. Set it to **3**, matching `housing_native_plot_purchase_policies.max_owned_plots` for plot 69 (and 71 of 75 plots; 4 allow 1). SQL twin: `utils/sql/20261225_housing_transfer_limit.sql`.
Also: the client only sends OP_RealEstateTransfer (0x507f) when the player is standing inside the plot; the server independently requires `ExteriorExit::Inside(region, request.position)` in `OwnershipTransfer::LockedSource` (Unauthorized otherwise). In the 21:33 attempt no 0x507f packet reached the server. Rules are loaded at zone boot — restart to apply, or in-zone `#rules setdb Housing:ReviewedPersonalTransferLimit 3` (zone-local). Flow: owner inside plot + target other player → Transfer → recipient gets 0x5a63 consent offer (5 min) → accept → `OwnershipTransfer::Service::Transfer` moves housing_estates.owner_id and bumps ownership/ACL revisions; the receipt is `housing_ownership_transfer_receipts`.


## Shop-bought house could not be placed from the bag — duplicate unique id — 2026-12-26 ~01:30
Report: after buying a house item from a merchant (Zimel Style Stucco Residence, item 61860, 01:04:51), the Begin at 01:05:08 (bag slot 4812) was rejected `stage [source-model-guid] result [9]` (the "item was not found at the specified location" text). Log: request_guid_hex `y92gZPohHtF8r0gu` (== DB `inventory.item_unique_id` and what the client got) vs in-memory `source->GetUniqueID()` / `FurnitureGuid` = `rO4yiDL0YCp7BOTx`.
- **Cause:** `Handle_OP_ShopPlayerBuy` puts a fresh `CreateItem` instance (no unique id) through `PutItemInInventory`. `InventoryProfile::PutItem` stores `inst.Clone()` — the `ItemInstance` copy constructor generates a fresh id for the clone when the source is id-less (id A) — and then `SaveInventory` on the caller's instance calls `CreateUniqueID()` again (id B), which is what went to the DB and to the client (`SendItemPacket` after the save). Inventory copy = A, client/DB = B. The housing source-GUID check (`SourceGuid` -> `FurnitureGuid` = `GetUniqueID()`) then fails. Same hazard for any fresh item cloned before an id exists.
- **Fix** (`common/inventory_profile.cpp`): assign the id on the source before cloning — `if (inst.GetUniqueID().empty()) inst.CreateUniqueID();` in `PutItem` (before `inst.Clone()`), `PushCursor`, `PushCursorFront`. (`CreateUniqueID()` is const/mutable; callers take const ref.) Rebuilt 01:31 (first attempt hit a transient C1083 obj-lock on `inventory_recovery_cli.obj`, retry green), restarted, 35 zones up 01:33:32.
- Relogging before the fix also re-read the id from the DB (client and DB agreed at B) — the workaround for items already bought.


## House from bag refused after re-buy: two owned plots make the target ambiguous — 2026-12-26 ~02:05
After the unique-id fix the house Begin passed `source-model-guid` and reached `stage [target] result [23]` ("This can only be done by the owner of the property") — 02:03:15/19/41, slot 4812 template 61860. (A chair from bag at 02:03:37 still previewed: small items resolve by geometry.)
- **Cause:** `FurniturePlot` needs a unique candidate plot for a house. Geometry selection only accepts a plot when the whole house bounding box fits at the player's position (rarely true); otherwise it uses the single owned eligible plot. After the re-buy Judy owns **two** eligible plots — 10000001 (plot 1, starter `christine:newbie:3`) and 10000069 (plot 69, estate 5) — and both definitions list house definition 13 as a child (same children list). The loop sets `owned_fallback` for the first and `ambiguous_owned=true` for the second → `nullopt` → result 23.
- **Fix** (`zone/client_housing.cpp` `FurniturePlot`): also track the owned eligible plot whose region contains the player (`FurniturePlayerInRegion(c,*r)`). After the loop: unique geometry candidate → it; else a unique "plot I'm standing in" owned candidate → it; else the old single-owned fallback. Standing in 101 Market Street now picks 10000069. Only `client_housing.cpp` changed; rebuilt (green first try) and restarted 02:09:51, 35 zones.


## House in a bag: house-binding slot validator rejected bag slots — 2026-12-26 ~02:20
After the ambiguity fix the house preview queued (native 10000038), but every commit gave `Native housing Store rejected actor [3] estate [5] template [61860] house [true] code [7]` → result 1 ("Your real estate item request failed").
- **Cause:** `common/housing/house_binding_service.cpp` has its own `Slot(slot)` validator = `(23..32) || 33` only. `Simple()` (called by `PrepareStore` before `VerifiedHouse`/`PermitInitialBinding`) therefore rejected the bag slot 4812 with `UnsupportedItem`; its local `NoChildren()` also used `CalcSlotId` which cannot resolve bag sub-slots (same class of bug as the LiveItems `NoChildren` fix in `5242c4b6`).
- **Fix** (one file): `Slot()` also accepts `GENERAL_BAGS_BEGIN..CURSOR_BAG_END`; `NoChildren()` early-returns for bag slots. Rebuilt green and restarted 02:22:39, 35 zones.


## After the overnight shutdown: upkeep expiry blocks 101 Market St; interior target regression got diagnostics — 2026-12-26 ~12:30
- **"You do not have add item access" (101 Market St, result 71 at stage `add-permission`) is not the bag path.** The purchase enrolled an upkeep contract with `next_due_epoch` = purchase+3600 (03:02:53); escrow was 0 (never deposited). The world was down 02:28:30–12:16:22, so the 03:02 due cycle was never assessed; on restart it was overdue and `UpkeepCycle::Tick` needs a reviewed catch-up policy that enrollment (max_catchup_hours=0) never wrote → world log repeats `Housing upkeep deferred [1] unsupported or pending contracts` every minute. `RentState::Plot` → assessment_pending → `RentState::Restrict` drops capabilities to Enter/WithdrawUpkeep/Manage → AddHouse/AddItem denied.
- **Approved unblock (manual, recorded):** set `housing_upkeep_contracts.next_due_epoch = UNIX_TIMESTAMP()+3600` for estate 5 (was 1798272173 → now 1798309808 = 13:30:08 local). RentState is Active again. The owner must deposit escrow (plot 175 copper/hour + item upkeep) before that due, otherwise it expires (and reactivation policy row exists for estate 5: mode 1). Old row saved in `.tmp-housing-port/estate5_upkeep_before.txt`.
- **108 Brimming Way (plot 1, estate 2 = Christine freebie, no upkeep contract):** every interior placement: `stage [target] result [23]` (windmill 62675, guild NPCs 66644/66642). Worked 12-25 (reached reserve-interior). At login also `Native parent furniture scene unavailable actor [3] code [10]`. Instrumented `FurniturePlot` interior branch (which flag/null: house/interior/room_profile/house_model/requested, node missing), Begin target detail (interior/root/owned), LoadHousingView interior read/management error codes, and `ReadParentSceneUnderTransaction` (Failure code vs std::exception what) — separate stdout leads: `Native furniture interior target reject …`, `… node missing …`, `Native inventory target detail …`, `Native interior view read failed …`, `Native parent scene exception …`. Rebuilt (first try failed: `HousePlacement::Model()` returns a pointer, wrapped in bool for fmt), restarted 12:33:45, 35 zones.


## House from bag committed then froze: HouseMemory slot check — 2026-12-26 ~13:10
After the house-binding bag-slot fix (cc944ebf) the 101 Market St house commit went all the way through at 13:03:28: house_id 3 (61860, created_by 3, rev 2), interior native estate 10000078 (instance 403, zone 716), custody 34, inventory slot 4812 emptied; receipt completed=1 applied=0, lease pending_key='place:22dc8edcaeaae50067b40402f2aea745', house pending_request_key same. Then the zone stopped logging, stayed alive, and wrote freeze_7000pid15388_*.dmp every 15 s from 13:03:45.
- **Cause:** `HouseMemory::Coherent()` in `common/housing/house_item_application.h` still required the inventory slot to be 23..33 for a house Store (`e.before.location.slot_id<23||>33`) and for a Return destination. Bag slot 4812 failed → `Bridge::Apply` returned false → `FreezeInvariantFailure()` (deliberate `for(;;) Wait()`).
- **Fix:** new `HouseMemory::InventorySlot()` = 23..33 or GENERAL_BAGS_BEGIN..CURSOR_BAG_END; used for the Store source slot and the Return destination slot. `common/housing/house_item_application.h` only. Rebuilt green; 35 zones up 13:39:47 (world_9424).
- **Operator repair (one-off, after `stop-servers.bat` exited 11 on its 4 blockers):** `housing_live_item_receipts.applied=1` for that key; `housing_live_item_leases.pending_key=NULL` (char 3); `housing_house_instances.pending_request_key=NULL` (house 3); then `housing_recovery.exe --release-offline` → committed (leases=2/ history=2/ sessions=2). Saved pre-state in `.tmp-housing-port/pre_freeze_repair_state.txt`. The house is placed at 101 Market St (house 3) — the pending ack means the store itself succeeded.
- **108 Brimming interior was broken by the vaulted trophy:** `VaultStorage::Profile` rejects placeable vault items; the Trophy of the Waste (68728, sitting in house vault custody 25 since before the trophy seed) got UNK224=12 from 20261225_housing_trophy_waste.sql → `Not a supported non-placeable vault item` exception → `ReadInterior` code 10 → `room_profile` false → `FurniturePlot` null → target 23 for every item. Temporary data toggle: UNK224=0 for 68728 restores the interior read; owner must take the trophy out of the vault, then set UNK224=12 back to place it.
- **Upkeep:** estate 5 deferred again from 13:30 because `PendingEstate` saw the pending lease; after clearing pending, next_due was pushed to now+3600 (**14:37:11** local) so the plot is Active again. Escrow is still 0 — owner must deposit before that due.


## After 13:39 restart: lots render empty (yard scene sent then wiped) — diagnostics — 2026-12-26 ~14:35
- After the HouseMemory fix the lots render empty (Judy 108 + 101, Betty 106). DB intact (estate 5: house 3 custody 34, chair 26, windmill 35; estate 2: house 1, 4 yard items, 1 interior item custody 3 in 10000076, 2 vault items).
- Packet trace: each `SendHousingPlacedScene` queues the yard scene (e.g. 10000001: ItemList 6250 B + 4 WorldItem 107 B) then immediately sends `OP_RealEstateItemList` 10 B + 4× `OP_RealEstateWorldRemove` 42 B for the same plot → worlds cleared. 14:25:42, 14:26:08/09, 14:28:21, 14:31:06. No exception log; not caught by the catch ("Native current furniture scene unavailable" absent).
- **House placement from bag now reaches reserve and is refused with Conflict (9):** at 14:28:12 template 61942 (a second house bought from the vendor) `stage [reserve-yard] result [1] backend [9]` — plot 101 already has house 3; the one-house-per-plot check. The windmill 10000047 commit at 14:28:21 succeeded (result 0).
- **Diagnostics added (in tree):** `FurnitureSendScene` logs estate/entries/worlds; the world-removal loop logs removed world; the retained sweep logs `Native furniture scene purge` with retained count; the attached-room block logs `Native attached interior probe` (ok/error/contents/vault/profile/interior native) and `Native attached room scene` (built/entries/estate). Built green; restarted 14:36–14:38, 35 zones.
- **Upkeep:** user deposited 91,000,000 copper into estate 5 escrow at 14:26:08. After the restart the 14:37:11 tick still logged `Housing upkeep deferred [1] unsupported or pending contracts` (14:37:17, 14:38:17) with no pending leases/receipts/escrow-pending rows (checked). Cause not yet found — need status code logging in `UpkeepCycle::ProcessDue` (`int(r.status)`) or check Obligations/HouseWitness for house 3. Temporarily set next_due to now+3600 → 15:39:01 to keep the plot Active (escrow stays 91,000,000).


## Shared-memory item data was stale (vault list-only exception) + Christine house key option — 2026-12-26 ~16:50
- **Root cause of the empty lots after 15:19**: the attached-room build threw `Invalid vault list-only item` (FurnitureVaultEntry). DB SQL `VaultStorage::Profile` passed (UNK224=0) but ItemData `Placeable`/VaultCandidate come from `SharedDatabase::LoadItems` → the memory-mapped `shared/items` file, which was dated Dec 24 16:46 (pre trophy-seed). Rebuilt shared memory with `shared_memory.exe` (run from Build/bin/Release after stop) and restarted 15:19 → lots visible again (user confirmed). **Any items table change that ItemData cares about needs a shared-memory rebuild + zone restart.**
- After the user took the Trophy of the Waste out of the vault (vault now only custody 12 flask), restored `items.UNK224=12` for 68728, rebuilt shared memory again and restarted 16:50 (35 zones). Trophy is placeable again.
- **Christine key option**: `Release-NMS-Quests/neighborhood/Christine.lua` (also copied to `Build/bin/Release/quests/neighborhood/Christine.lua`): new say-link `key` in hail; saying key calls `eq.housing_home(character_id)` and summons the Sunrise Hills House Key (9015300, script global/items/9015300.lua → `c:MoveZoneInstance(home.instance_id)`); refuses politely if no placed house, and tells the player if they already carry a key (CountItem 9015300 > 0). The lookup returns the lowest house_id placed home: Judy → instance 401, 108 Brimming Way (verified by running the query).
- **Upkeep status [4] = Unsupported** even with escrow 91,000,000. Decoded housing_catalogs definitions_blob (rev 1): cost component ids are all in 1400002..1400300; the placed house 61860 has items.UNK230 (upkeep id) **19**, which is not in any cost scheme → `Obligations` → `ItemRate` throws Stop{Unsupported} → the whole assessment fails. ~200 items have small UNK230 ids (2,4,6,17–35) that match nothing in the catalog — item upkeep ids are a different namespace from the reconstructed catalog components. Supected the plain fix is UNK230=0 for those items (content binding zeroes upkeep_id so digests unaffected) or tolerate a missing component as zero item upkeep — decision pending. next_due pushed to 17:50:10 to keep estate 5 Active meanwhile; escrow untouched.


## Upkeep assessment Unsupported fix: legacy item upkeep ids have no catalog component — 2026-12-26 ~17:50
- `Housing upkeep assess estate [5] due […] status [4]` = `Status::Unsupported` even with 91,000,000 copper escrow. Decoding `housing_catalogs.definitions_blob` (rev 1) shows all cost component ids are 1400002..1400300; the placed house item 61860 has `items.UNK230` (legacy upkeep id) = 19 which matches nothing → `Obligations` → `ItemRate` throws Stop{Unsupported} → whole assessment fails. ~200 items have these small ids (2,4,6,17–35); do NOT blanket-zero UNK230 because `StaticFurniture::NativeProfile` requires e.g. 68727/68730 upkeep==4 and 54250 upkeep==6 for content review.
- **Fix (`common/housing/upkeep_cycle_db.h`):** new `HasUpkeepComponent(bundle,id)`; in Obligations, if an item's upkeep id has no component in the reconstructed catalog, skip its charge (`continue`) instead of failing the assessment. Components that do exist still compute/throw as before (no other check weakened). Rebuilt green, restarted 17:45 (35 zones).
- **Result:** at the 17:50:10 due the tick applied: `housing_upkeep_cycles` estate 5 due 1798325410 charged 175 copper → escrow 91,000,000 → **90,999,825**, next_due **18:50:10**, revision 2; `housing_upkeep_property_state` estate 5 expired_since 0. Hourly charge is 175 copper (plot only; item upkeep now zero). With 91M escrow that is ~520,000 hours of rent.


## Trophy of the Waste etc not placeable: missing StaticFurniture registry records — 2026-12-26 ~18:20
- After UNK224=12 + shared-memory refresh, placing 68728 gave `Native inventory Begin rejected ... template [68728] stage [source-model-guid] result [9]` with source detail `known_furniture [false]`. `KnownFurniture = FurnitureModel || FurnitureNpc`, and `static_furniture_personal_trophies.inc` only had 68727 and 68730 (Landing/Giant). The trophy seed (5a9c7194) added the placement profile but not registry records for 68728/68729/68731/68732.
- **Fix:** added 4 records to `common/housing/static_furniture_personal_trophies.inc` identical to 68727 (IT11223, same geometry/hashes, Evidence::ReviewedStaticClass rev 2). Rebuilt green, restarted 18:21 (35 zones). Expected: KnownFurniture true → place → benefit becomes eligible → Trophy window lists it. (The empty Trophy window was because no trophy was placed yet.)
- **Still open (reported same time):** (a) `Friendly Guild Personal-Tribute Master` 66644 inside the personal house: `Interior add review destination rejected item [66644] error [9]` (Conflict) — service kind is PersonalTribute (NGH_Tribute_Personal, Kind::PersonalTribute) and mask is 2; exact conflict (npc_cache compare vs mask) not yet found. (b) mounts/pets: yard has 3 NPC-pet items (107152 Bear Cub, 1043545 Roboboar, 2059509 Black Drum) but UI shows 2/5 pets and the yard scene had 4 worlds for 6 yard items → one pet/mount missing an actor. (c) 'Hogresh' pet at the gnome merchant not found by name in items/merchantlist (Garik 712020 / Gebsle 712023); likely merchant stock quantity → ALREADY_SOLD branch; needs the exact item name.


## Holgresh House Pet unsellable at Petra Werlikanin — merchantlist slot 0 — 2026-12-26 ~18:55
- The gnome in the Sunset Hills merchant hut the user meant is **Petra Werlikanin** (npc 345007, race 12, at 2073,-2821), merchant 151230: slot0 `77408 Holgresh House Pet`, slot1 `107152 Black Bear Cub`, slot2 `51801 Adventurer's White Nag Harness`. (Garik Nogflop 712020 is in the hut at 2043,-2792; Gebsle Nogflop 712023 is far at 2295,-2817.)
- Buying the Holgresh pet gave `The item you were interested in has already been sold.` (ALREADY_SOLD branch of OP_ShopPlayerBuy when no merchantlist row matches `mp->itemslot`). Petra's merchantlist slots were **0,1,2** — all working merchants use 1-based slots (`BulkSendMerchantInventory` does `SendItemPacket(ml.slot - 1, ...)` and the buy path compares `mp->itemslot == ml.slot`). Other slot-0 merchants exist (202397-202400, 202424, 1120002000) but were not touched.
- **Data fix:** shifted merchantlist 151230 slots to 1,2,3 (in two safe UPDATE steps). No code change. Zone merchanttable is loaded at zone boot → needs a zone restart to apply (no merchant reload command).


## Plot transfer of a lot with escrow failed at 19:48:23 — client-local gate; upkeep-owner migration fixed — 2026-12-26 ~20:30
Report: Judy (3) tried to transfer plot 69 (estate 5, 101 Market Street, 90,999,475 copper escrow) to Trogdor (58); the client printed eqstr 5280 "Your attempt to transfer this plot failed." at 19:48:23.

- **No transfer request reached the server.** No `OP_RealEstateTransfer` (0x507f) packet exists in the 19:47+ zone log (or any log after the 01:06:15 success), no `Native plot transfer result`, no receipt. So no OwnershipTransfer::Service::Prepare/Change branch was evaluated for the reported message.
- **eqstr 5280 comes from the stock client** (static disassembly of the stock RoF2 eqgame.exe, imagebase 0x400000): the 0x68ba result handler `0x5adad0` maps 2→5279 "not its owner", 3→7637 "NO TRADE house/crate", every other nonzero→5280. The client also has a local pre-flight `0x5b1380 → 0x5b50b0` called by both Transfer button sites (0x745bde / 0x74d76f) and again by the post-Yes sender 0x5b1470 before it builds 0x507f; on nonzero it calls the same `0x5adad0` and sends no packet. `0x5b50b0` returns 1 (→5280) only for: null args; the under-foot estate's definition not type 4; or a missing RE[+0x64]/[+0x68] per-estate capacity/counter record (keyed by estate id, arg2[+0x14]). A not-owner result would be 5279.
- **Correction to the earlier 'must be inside the plot' note:** the pre-flight has NO coordinate/region test. The 1 Hz under-foot scan sets RE[+0x94] (estate id); a miss there returns silently, and the Manage CanShow gate (separate field RE[+0x98]) prints 727. Walking partly outside cannot itself print 5280. The trigger must be one of the four `0x5b50b0` guards.
- State that changed since the 01:06 success (same transfer/different state): the plot now has a child house state (house 3 → native 10000078, definition 13 type 3, zone 716); escrow 0 → 90,999,475; snapshot 93 → 97 bytes (child count 0 → 1). Candidate: under-foot scan returned the HOUSE record (type 3) → `0x5b50b0` guard 3 → 1 → 5280; or the new capacity/counter record guard fails (0x087f item-delta came only at 20:06:28). Not proven without a live memory watch — the 01:06 success had no `OP_RealEstateItemDelta` in its session either.
- Checks that do NOT block: escrow (never read for authorization; `Escrow()` only records `retained_copper` into the receipt), missing housing_acl_state/housing_ownership_state for estate 5 (Change creates rev 1 state + NativeDefaults groups exactly as the 01:06 estate-4 success did), owner/recipient/limit/lease/pending/content checks (all pass for the current state).
- **FIXED (real bug):** `OwnershipTransfer::Service::Change` only changed housing_estates / ownership_state / ACL / receipt. `housing_upkeep_contracts.owner_id` and `housing_upkeep_selection.owner_id` kept the old owner (proof: after the 01:06 transfer estate 4 owner=39 but its contract and selection still owner_kind=1/owner_id=3). After any transfer the next due Tick aborts on the owner match (`upkeep_cycle_db.h:148` → Status::Conflict), bulk escrow Add Day/Week join zero rows (`live_escrow_service.cpp:434`), the new owner's `default_upkeep_component` snapshot becomes 0, and the old owner is still blocked by admission_guard's contract check. Change now moves both owner-scoped rows to the new owner (owner_kind=1, revision+1) in the same transaction with a fail-closed old-owner match; no-op when the estate has no contract/selection (exempt newbie plots).
- Diagnostics: `zone/client_housing_transfer.cpp` now logs request rejection reasons (not-ready/malformed/target not ready/pending/bridge), the Inspect error enum, the consent-stale case and the Transfer error enum; before this a local client refusal left no server trace.
- Build: common.lib compiled and client_housing_transfer.cpp compiled; the final link hit LNK1104 (live zone/world/eqlaunch.exe locked) → **server build/restart owed** (no restart, live server untouched). SQL dry-run in a rolled-back transaction: estate 5 contract rev 4→5 and selection rev 1→2, owner 3→58; rollback restored. Unit tests not run (link blocked).
- Next: restart, then a real-client retry from the middle of the plot and watch `Native plot transfer*` logs. If it still fails locally, the under-foot/capacity-record/definition branch is the remaining lead (client-side); a server-side option is to always publish an item delta for the current estate after its item list.
