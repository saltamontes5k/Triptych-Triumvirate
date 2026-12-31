# Oceangreen / Field of Scale / Rathe slice parity — port record (2026-12-31)

> **Status: deployed 2026-12-31.** Backup taken (`.tmp_research/backup-pre-v645-20261231/`: `peq_pre_v645.sql` 513 MB,
> old `zone.exe`/`world.exe` and runtime `NMS_sod_utils.pl`), servers stopped, binaries rebuilt/relinked, v645 applied live
> (custom version **645**; world also wrote `backups/peq-2026-12-31.zip`), runtime quests/plugins synced, and world + 35 zones
> restarted with no startup quest/SQL errors. A focused in-game probe passed (native Oceangreen/FoS/Rathe giver offers
> 920175/920204/920216 plus the Ylatra legacy-raid fallback) and its test rows/expedition were cleaned up. Deeper subsystem
> live checks remain listed under "Still not live-probed" below.

Follows the Kithicor / DoDH port in [kithicor-dodh-port-2026-12.md](kithicor-dodh-port-2026-12.md).
Trigger: user request to bring the remaining Oceangreen, Field of Scale and Rathe quests, scripts, faction and
subsystems to near parity and adjust only the mercenary side for the EQS `Custom:SoDMercTiers` design.

## Source pins

- Server: **nightstalker6669/EQEmu `b827c9ac3d`** (same pin as the Kithicor/DoDH port). The 13 new SoD server files are identical to
  that snapshot apart from local quoted-include paths; the 10 missing Lua bindings and the FoS/Rathe arms trimmed last turn were
  restored from it.
- Quests: the **ns-develop** snapshot. 27 of the 51 files are byte-identical between b827 and develop; 24 (Oceangreen scripts/modules,
  Void F contact wrappers, shared scene modules) exist only in develop and were taken from there. The 10 Lua bindings they use all
  exist in b827's server source.
- Content/schema reference: **nightstalker6669/EQEmu-Database `main`** (downloaded 2026-12-31) — Field-of-Scale migrations 001–006,
  Rathe `APPLY.sql`/002/003, SoD Oceangreen 001/002, static-content JSONs and May-HOT 320/325 checks.

## What was missing and what landed

### Quests and plugin (58 new quest files)

- Installed the 51 missing upstream quest files: 13 `lua_modules/rof2_sod_*` modules, 4 `global/encounters/rof2_sod_*` encounters,
  34 zone scripts in `oceangreenhills`, `oceangreenvillage`, `oldblackburrow`, `oldfieldofbone`, `oldbloodfield`, `oldkaesoraa`,
  `oldkaesorab`, `oldkurn` and `korascian`. 43 are byte-identical to upstream; 3 are merged and 5 native dispatchers were extended with the
  legacy-offer fallback below.
- **Merged (not overwritten) shadowing conflicts:**
  - `oldblackburrow/player.lua` keeps the EQS non-GM Blackburrow gate (bounce to zone 466, -996/3414/8 when no allowed task is active;
    legacy allow-list retained) and adds native tasks 920180/920181/920183/920190 plus the upstream 920180/0 touch and `rof2_sod_scene` enter hook.
  - `oldfieldofbone/452150.lua` keeps the EQS Phara Dar "The Grand Illusion" Bone Mask (80061) 17382+17381 hand-in (mask, Tynoc
    faction 1224 +300, 500000 XP, message) and adds the upstream `rof2_sod_fieldofscale.say(e, "Phara", 452150)` dispatcher.
  - `oldbloodfield/v0/472055.lua` keeps General Vurig's legacy `303040` "Holding the Fort" offer (the v0 file shadows top-level
    `472055.pl`, and native 304126001 is disabled) alongside the upstream Void F contact (`stand` → native 304126001).
- **Reverse-shadow fix:** the local ID-named `.pl` stubs in `oceangreenhills` win over upstream name-based scripts in the quest parser,
  so six thin ID-named `.lua` wrappers (466035, 466141, 466154, 466155, 466157, 466160) dispatch `rof2_sod_oceangreen.say(e,<id>)`.
  The `.pl` files remain on disk and are shadowed at runtime; all nine original `.pl` shadow pairs plus the top-level `472055.pl` are retained.
- **Legacy offers preserved (`lua_modules/legacy_sod_offers.lua`):** the native scripts for Trakanon (452079), Jaled`Dar (452147), Ylatra (476110),
  Nedsin (476115) and Sterik (476122) also shadowed `.pl` givers that offered enabled EQS legacy content with no native replacement: the FoS/Rathe
  raids 303062/303063 ("A Council Divided"/"Eriak's Downfall"), the custom missions 304114 and 304119–304123 (Murdunk / FoS mission scenes in
  `sod_missions.lua`), and the legacy group chains. The shared helper reproduces the old `ready` / `request` / `request hard` behaviour in Lua
  (expedition creation/entry via `CreateExpedition`/`GetExpedition`/`MovePCInstance`, task assignment with prereqs) and is called after the native
  dispatcher, so both task families stay reachable; `hail` adds a one-line legacy pointer. 452108/452163 had no legacy offers. The old Perl
  `progress` report is still available at the remaining `SodTaskGiver` contacts; the Lua fallback does not duplicate `SodReport`.
- **Plugin `NMS_sod_utils.pl`:** native group chains now set the same theme flags as the legacy 303xxx chains: Oceangreen 920177–920180,
  Kithicor 920191–920193, Field of Scale (`kunark-group`) 920211–920215, Rathe 920216–920222. New `_sod_group_done`/_sod_*_group_done
  helpers handle native-or-legacy completion (and `$current` for shared tasks not yet in `IsTaskCompleted` at `EVENT_TASK_COMPLETE`);
  `SodOnTaskComplete`, `_sod_theme_done`, `SodKorafaxAccess`, `SodMercTierBackfill`, `SodReport` and `SodThemeCount` use them.
  Legacy chains remain as fallback.

### Server code

- Added the 13 missing SoD files from b827 (local include paths): `common/sod_food_binding.h`, `common/sod_solo_loot.h`,
  `common/task_reward_progression.h`, `common/task_spell_rewards.h`, `world/sod_original_transform_world.h/.inc`,
  `zone/sod_actor_grounding.h`, `zone/sod_fieldofscale_crystal_source.h`, `zone/sod_food_delivery.cpp`,
  `zone/sod_message_admission.cpp/.h`, `zone/sod_orders_loot.h`, `zone/sod_original_transform.cpp`.
  `zone/kithicor_trade_stubs.cpp` is deleted and `zone/CMakeLists.txt` replaced it with the three real translation units; every symbol
  the stub defined is now defined exactly once by the real files (or the unchanged Kithicor/Poison `.inc` namespaces).
- **Lua bindings:** added the 10 missing `Lua_Client` methods (`SodActorGrounding`, `SodChiefKey`, `SodFieldOfScaleCrystalTarget`,
  `SodFieldOfScaleEnterMission`, `SodFieldOfScaleEye`, `SodFieldOfScalePublicExpires`, `SodFieldOfScalePublicRun`, `SodHiranTravel`,
  `SodRatheEnterMission`, `SodRatheThrallRun`) and restored the FoS/Rathe arms in `SodSceneState`, `SodRestoreSceneVictory`,
  `SodSceneTransition`. The local `Lua_Client` method set now matches b827 apart from `GetPassengerBoatID` (unrelated, skipped).
  `Lua_Mob::GetFixedZ` was added for `rof2_sod_fieldofscale_scene.lua`.
- **Field of Scale subsystems:** trade food/transform/message-admission runtime is now live code, not stubs:
  `OriginalTradeTransforms::{Pending,PollPending,ClaimsOffer,SnapshotOriginal,SubmitSharedSameRequest,Acknowledge,AfterCompleteDelete,
  OriginalAccept}`, `OriginalTradeFood::{OriginalAccept,RejectUnissued}`, `OriginalMessageAdmission::{OpenNativeSelector,DeclineUnsubmitted}`,
  `SodMessageAdmission::{NativeChoice,BindNonce}`, `TaskManager::CanOfferOriginalMessage`, `SodOriginalTransformWorld::{Save,ProcessOriginal*}`.
  Hooked in `trading.cpp`, `client_packet.cpp`, `client_process.cpp`, `inventory_session_owner.cpp`, `task_manager.cpp`, `task_client_state.cpp`
  and `world/shared_task_manager.cpp`. FoS Kurn zone-point (200/210) mission selection was added in `zoning.cpp`.
- **Oceangreen:** `Client::ObserveSodRunestone` (920180 runestone), `SodChiefKey`, `SodHiranTravel`, scene actor bindings (920180 Chief,
  920183 Kegrak), `SodOrdersLoot` (920182/920183 loot credit), `SodSoloLoot`/`SodEvilOccurrence` (Oceangreen insignia drops and the
  920182 cohort), reconstructed-caster AI/stat hooks in `npc.cpp`/`mob_ai.cpp`, `NPC::AddSodDeathLoot` hook in `attack.cpp`.
- **Rathe:** `SodRatheEnterMission`, `SodRatheThrallRun`, Rathe thrall/mercenary AI and mission hooks; 920222 shared mission entry.
- **Rewards/faction:** full FoS/Oceangreen/Rathe reward-quote path ported (`ApplySodFrozenQuote`, `SodFrozenExperience`,
  `GrantSodChronobines`, frozen XP inputs in `sod_task_recipient_reward_inputs`, reward progression and spell-exchange policy loaders/filters,
  `SodSharedActivity` trailer, shared completion `RecordCompletion`). Faction reward type 6 and `GrantSodFaction`/`PersistSodFaction`
  remain from the Kithicor port. `Client::CalculateLevelBasedExp` was factored out of `AddLevelBasedExp` for the frozen-XP input.
- **Merchant language requirements** (same b827 pin; FoS spell/scroll vendor gate): added `common/merchant_language.h`, `MerchantList`
  language fields, `MerchantlistRepository::GetWhereWithLanguage`, zone loading, `Client::MeetsMerchantLanguageRequirement`, and
  list/purchase filters in `client_process.cpp`/`client_packet.cpp`; task spell-exchange policies use the same rules.
  Live content has **zero** language-gated merchant rows, so this ships dormant.
- **Deliberately not ported:** `FilterSodMercenaryOffers` and the `GetSodJourneymanTierState`-based offer filter (see mercenary decision),
  Fall-shroud upstream files/roster hooks (local Fall implementation retained), `GetPassengerBoatID`, and later PoR/TSS/Tunare routes.

### Mercenary system decision (the one intentional divergence)

- EQS keeps `Custom:SoDMercTiers`: `Client::GetSoDMercTierCap()` reads the `<accountid>-sod-merc-tier` bucket (1 + completed themes,
  capped at 5) and `CheckCanHireMerc` enforces it. Upstream's `FilterSodMercenaryOffers` was **not** ported, so all grade offers remain
  visible and only hiring above the earned cap is refused.
- `NMS_sod_utils.pl` maps the native group chains into the same `oceangreen-group`/`kithicor-group`/`kunark-group`/`rathe-group` flags, so
  completing native Oceangreen (J2), Kithicor (J3), Field of Scale (J4) or Rathe (J5) chain raises the bucket by one theme exactly as the
  legacy chains did. `SodMercTierBackfill` repairs all four group flags on zone-in; `SodKorafaxAccess` and `SodVoidVersion` (1 + themes,
  then F/G) see native completions through the same helpers.
- Native chain membership matches the server: Oceangreen `920177–920180`, Kithicor `920191–920193`, Field of Scale `920211–920215`,
  Rathe `920216–920222` (from `common/sod_progression.h`; `zone/sod_progression.h` reads acknowledged history).

## Database (custom migration v645)

- `utils/sql/20261231_sod_slices_v645.sql` + `_rollback.sql`; compiled copy `common/database/sod_slices_v645.inc`; manifest entry after
  v644; `common/version.h` `CUSTOM_BINARY_DATABASE_VERSION` 644 → 645. The compiled copy is split into two raw literals because MSVC
  C2026 caps one literal at 16,380 bytes; their concatenation is byte-identical to the SQL twin.
- **5 InnoDB tables (58 columns, 16 CHECKs):** `sod_weighted_delivery_state`, `sod_weighted_delivery_actions`,
  `sod_original_delivery_decisions` (created directly in the final 003 shape: `fos_delivery_foundation_v3`/`fos_delivery_route_v3`/
  `fos_delivery_final_v3` plus the four remaining 002 CHECKs; accepts the 920200–920203 message-admission rows),
  `sod_original_message_selectors`, `sod_task_recipient_reward_inputs`. `kithicor_poison_custody` already has the 27-column
  generalized shape and `recipe_outbox` index from v644, so no ALTER is repeated.
- **Content reconciliation (guarded/idempotent):** adds the 2 missing `sod_scene_actor_bindings` rows (920180 Chief 467914,
  920183 Kegrak 467912); enables the 21 disabled slice tasks (Oceangreen 920175–920177, 920181, 920182, 920190; Field of Scale
  920198, 920199, 920204–920210; Rathe 920216–920221); sets `EnableOceangreenSlice`/`EnableFieldOfScaleSlice`/`EnableRatheSlice` to
  `true`; repoints 14 legacy achievement criteria to native task ids (Oceangreen 6341, 6342, 6346, 7002555, 7002556, 6357, 6358, 6359;
  Rathe 6399–6404); re-asserts the FoS/Rathe tasksets (11–17/18–21) with `INSERT IGNORE`. Legacy 303xxx tasks/rules stay enabled;
  DoDH criteria 6318/6319/6326 and other legacy/Void rows are untouched.
- **Static content audit (live vs upstream packs):** all FoS (662 rows), Rathe (168 rows + 7 pack deltas) and Oceangreen (502 rows across
  23 tables) static content was already imported by v528–v532 and matches; only the 2 bindings and the enable flags were missing.
  No static rows were added beyond the bindings. Intentionally preserved local live tuning: 35 FoS/Rathe NPC walkspeeds, faction/aggro/regen
  on the Sebilisian messengers + 476136, and Rathe zone `safe_heading`/`exp_multiplier`/`shutdowndelay`. Upstream itself ships no
  `spawn2`/`spawnentry` rows for the Rathe NPCs (definitions-only), so none were invented. Oceangreen defines 10 tasks (920184–920189 are
  absent upstream and live; the quest module lists them but no route offers them).
- **Dormant upstream content:** `task_reward_progression_members`, `task_reward_option_gates` and `task_spell_exchange_policies` exist live
  but are empty, and the fetched upstream packs contain no rows for them; the loaders/filters are ported but inert. No v645 rows are added.
- **Scratch verification** (clone of live at 644, separate DB): pre-check pending → apply → clean → idempotent re-apply → rollback → re-apply;
  partial-state recovery; 29/29 CHECK/PK enforcement tests (valid 920200/920203 admission rows accepted; invalid task/activity/hex/root/
  counter/status/time/generation/nonce/proof and duplicate keys rejected). Live stayed at 644 during scratch testing; v645 was applied live later in the deployment step. Scratch DB and dump were removed.

## Verification

- **Build:** CMake reconfigure; `common.vcxproj` Release build clean; all changed `zone` and `world` sources `ClCompile` clean;
  `zone.exe` and `world.exe` linked to `.tmp_research/linktest/` with no unresolved symbols; `tests.exe` rebuilt and passed **134/134**.
- **Quests:** 58 new Lua files pass LuaJIT `loadfile`; `NMS_sod_utils.pl` passes `perl -c`; mocked quest selftest 81/0; legacy-offer helper
  selftest PASS (ready/request/request hard, raid+mission create/enter, prereqs, hail notes); mocked plugin selftest 79/0 (prior plugin
  selftest 21/0). `quests`/`plugins` staging trees were synced to the runtime tree during deployment.
- **Schema:** twin/compiled-body equality re-checked after the literal split (concatenation == twin, 17,535 bytes); scratch evidence above.
- **Static checks:** all new/modified includes resolve; brace/paren checks clean; old stub symbols defined exactly once;
  `git diff --check` reports only CRLF artifacts on files that are already CRLF.

## Accepted differences / residual gaps

1. **Mercenary offers:** EQS uses its custom bucket cap on hire; upstream's native offer filter/Journeyman-tier gating is not ported.
2. **Legacy task offers:** native scripts are canonical and supersede the legacy 303xxx offers at the NPCs they replace (as with Kithicor).
   The legacy rows stay enabled for characters mid-chain; the custom Herald givers still offer their legacy chains, and
   `legacy_sod_offers.lua` keeps the affected FoS/Rathe raids, custom missions and legacy chains requestable at Trakanon/Jaled`Dar/Ylatra/
   Nedsin/Sterik. The six legacy Oceangreen giver offers at 466035/466141/466154/466155/466157/466160 are superseded by the native wrappers
   (Cirtan 466046 still offers 303000–303119). The Perl `SodReport` "progress" output is only available at contacts still using `SodTaskGiver`.
3. **Local Fall implementation retained** (no upstream Fall shroud/roster changes); unrelated to these slices.
4. **Local live tuning preserved** (see static-content audit) and Rathe NPC placement remains definitions-only as upstream ships it.
5. **Dormant content:** merchant language requirements, reward-progression gates and spell-exchange policies are ported but have no
   content rows in this DB. Task spell rewards/filters and the Chronobine/XP quote paths compiled and static-selftested only.
6. **Live verification scope:** the deployed probe covered native giver offers/acceptance for all three slices and the Ylatra legacy-raid fallback. Not yet live-probed: FoS food/transform/message admission trades, Chronobine/frozen-XP/faction reward delivery through completion, shared-task archive/popularity, Oceangreen runestone/scene/ward mechanics, FoS Kurn zone-point entry, and the custom mercenary bucket (J2–J5) end to end.

## Deployment performed (2026-12-31)

1. **Backup:** `.tmp_research/backup-pre-v645-20261231/` — `peq_pre_v645.sql` (~513 MB), old `zone.exe`/`world.exe`, old runtime
   `NMS_sod_utils.pl`. The world CLI additionally wrote `Build/bin/Release/backups/peq-2026-12-31.zip` before applying v645.
2. **Stop + relink:** `stop-servers.bat` (all processes stopped, housing offline recovery clean); `rebuild_server.bat` rebuilt and
   relinked `zone.exe`/`world.exe` with `CUSTOM_BINARY_DATABASE_VERSION 645`.
3. **Apply v645:** `world.exe database:updates` reported `[645] [20261231_sod_slices_v645] [ok]` and set custom version 645.
4. **Live verification:** `db_version = 9332 / 9054 / 645`; five new InnoDB tables (58 columns, 16 CHECKs); 13 actor bindings
   (11 Kithicor + 2 Oceangreen); 36/36 native slice tasks enabled; all three slice rules true; 17 native achievement criteria;
   the v645 manifest `.check` returned no pending rows. Static content/tasksets were already matching and were not duplicated.
5. **Runtime sync:** robocopy `Release-NMS-Quests` → `Build/bin/Release/quests` (`/E /XD plugins`) and `Release-NMS-Plugins` →
   `.../quests/plugins` (`/E`); new modules/helper/wrappers and plugin hashes verified in the runtime tree.
6. **Restart:** `start-servers.bat`; world + eqlaunch + 35 zones up, no `[QuestErrors]`/script/SQL errors in the logs;
   `tests.exe` 134/134 after the relink.
7. **In-game probe:** all steps passed.
   - Oceangreen Hills, Sergeant Bronal Cadran (466141): "useful" offered native **920175 Man the Defenses**; accepted and confirmed.
   - Field of Scale, Trakanon (452079): "useful" offered native **920204 Supplies**; accepted and confirmed.
   - Korascian Warrens, Sterik Gristmaker (476122): "prove" offered native **920216 Retinue of the Frog-God**; accepted and confirmed.
   - Korascian Warrens, Ylatra the Vassal (476110): "request" through `legacy_sod_offers.lua` created the legacy raid expedition
     **303063 Eriak's Downfall** and assigned the task; the expected "Eriak's Downfall is prepared" message appeared.
   - Cleanup probe: `#taskcredit unassign` for 920175/920204/920216/303063, `#dz destroy 1106914`, `#zone poknowledge`,
     restored original coordinates and saved. DB confirmed no test tasks/activities/completions/reward instances/quote rows or
     dynamic-zone membership remain; the tester character is back in Plane of Knowledge at the original position. No script/SQL errors were logged.

### Still not live-probed

FoS food/transform/message-admission trades and carry/receipt state; Chronobine/frozen-XP/faction delivery through task completion and
reward selection; shared-task archive/popularity and shared reward quotes; Oceangreen runestone/scene/ward mechanics; FoS Kurn
zone-point mission entry; Rathe 920222 shared mission; custom mercenary bucket J2–J5 end to end; legacy raid/mission entry beyond
expedition creation. These paths compile, link and pass their static/unit checks (and the scratch schema tests), but need focused
in-game scenarios when desired.
