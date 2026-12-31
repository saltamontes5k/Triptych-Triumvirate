# Kithicor / DoDH server pieces — port record (2026-12-31)

> **Status: deployed 2026-12-31.** Backup taken, v644 applied live (custom version 644), binaries relinked,
> runtime quests/plugins synced and the server restarted (world + 35 zones, no startup quest/SQL errors).
> Live in-game probe acceptance has not been run (needs an explicit go-ahead). Pre-change backup:
> `.tmp_research/backup-pre-v644-20261231/` (`peq_pre_v644.sql`, old `zone.exe`/`world.exe`, old `NMS_sod_utils.pl`).

Source pin: **nightstalker6669/EQEmu `b827c9ac3d`** (2026-11-21; after Kithicor `5a9d8a0b3c` and DoDH `b4c9fe3474`).
Plan: [kithicor-dodh-missing-server-port-plan.md](kithicor-dodh-missing-server-port-plan.md).
Trigger: FORK_FIXES.md "DoDH scene modules" note (rof2_dodh_* query `kithicor_poison_custody`; `Zone:RequestDodhDesertingEnd` absent).

## Decisions applied

1. **Scope:** Phases 0–3 and Phase 4 DoDH server parity were implemented (see remaining accepted gaps below).
2. **Kithicor task identity:** native **920191–920196** is canonical. The 18 native quest files and Kithicor Lua modules are installed;
   the six tasks are re-enabled (v644); tasksets 3/4/5 now point at 920191/920192/920193; achievement criteria 6327/7002552/7002553
   point at the native ids. The old custom 303010–303012 rows stay enabled for legacy history but are no longer offered (givers are
   shadowed by the native `.lua` scripts) and are removed from the selector sets. `NMS_sod_utils.pl` recognizes native 920191–920193
   (and legacy 303010–303012 as fallback) for the `kithicor-group` flag, theme count, Korafax access and mercenary tier backfill.
3. **Journeyman III:** the existing `Custom:SoDMercTiers` bucket cap stays; upstream `FilterSodMercenaryOffers` was not ported.
   Native Kithicor completions now feed the same `kithicor-group` flag/theme as the legacy chain, so J3 unlocks either way.
4. **Source/pin and trims:** server code is pinned to `b827c9ac3d`; later PoR/TSS/Deathknell/Tunare/Ashengate routes in the develop-tip
   trade writer were not taken. The Field-of-Scale-only food/transform/message-admission runtime is disabled by `zone/kithicor_trade_stubs.cpp`
   (the writer is copied intact). The local EQS Fall of Illsalin implementation (`fall_escrow.inc`, `fall_selector.inc`,
   `client_spirit_shroud.cpp`) is retained; b827 `fall_shroud.inc`/`client_spirit_shroud_native.cpp` and their Fall hooks were skipped.
   **Follow-up (2026-12-31):** the Field-of-Scale/Oceangreen/Rathe slice port in
   [sod-slices-parity-port-2026-12.md](sod-slices-parity-port-2026-12.md) deletes `zone/kithicor_trade_stubs.cpp` and wires the real food/transform/message-admission runtime.

## Database (custom migration v644)

- `utils/sql/20261231_kithicor_runtime_v644.sql` + `_rollback.sql`; compiled copy `common/database/kithicor_runtime_v644.inc`;
  manifest entry after v643; `common/version.h` `CUSTOM_BINARY_DATABASE_VERSION` 643 → 644 (live DB still at 643; migration pending).
- Creates 11 InnoDB tables: `kithicor_poison_custody` (24 base + `recipe_kind`/`recipe_context`/`abort_only`, key `recipe_outbox`;
  scratch-verified column-for-column against `OriginalTradeCustody::Installed()`), `kithicor_mission_phases`, `kithicor_mission_actions`,
  `kithicor_personal_burns`, `sod_scene_actor_bindings` (+11 Kithicor rows), `sod_task_scene_runs`, `sod_task_scene_actions`,
  `sod_task_ward_uses`, `sod_task_reward_quotes`, `sod_task_popularity_events`, `dodh_hard_notebook_chests`.
- Reconciles content: enables 920191–920196, repoints the three Kithicor criteria, moves tasksets 3/4/5 to native ids; leaves 303010–303012
  enabled. Live tasks/activities/rewards/reward sets/DZ templates/spawns already matched the b827 pack and were not duplicated.
- Scratch tests (schema agent): pre-check pending → apply → post-check clean → idempotent re-apply → partial state pending → rollback restores
  pre-v644 state and drops all 11 tables → re-apply. No live DB writes.

## Server code

- **New files (from b827, include paths adapted to local convention):** `zone/kithicor_poison_trade.h/.inc`, `zone/kithicor_trade_stubs.cpp`;
  `common/kithicor_poison_custody.h` replaced with the alias to `shared_core/original_trade_custody.h`; SoD helpers (`sod_content_bindings.h`,
  `sod_reward_quote.h`, `sod_faction_reward.h`, `sod_admission.h`, `sod_message_admission.h`, `sod_original_transform_native.h`,
  `sod_weighted_delivery_*`, `sod_shared_activity.h`, `sod_food_binding.h`); `zone/original_trade_*`, `original_message_admission.h`,
  `sod_food_delivery.h`, `sod_admission.h`, `death_experience.h`; the 20 DoDH files (`zone/dodh_*` headers/incs, `world/dodh_longshadow_outbox.h`,
  `common/shared_task_average.h`); `common/reward_selection.h` gains `RewardType::Faction`.
- **Hooks ported:** `zone/trading.cpp` (Kithicor + DoDH exchange accept/refuse), `client_packet.cpp` (trade accept, DoDH arrival/movement),
  `client.cpp` (DoDH targeted say/LDoN gates/keyring, `GrantSodFaction`/`PersistSodFaction`), `task_client_state.cpp` (Kithicor history/920191 kill filter/
  920193 poison ack, SoD request proof, DoDH custody/pending/periodic checks, reward Faction/common-only auto-claim, personal `SodRewardQuote::Freeze`),
  `task_manager.cpp` (bound-task save, Sod selector gates, reward completion record), `attack.cpp` (death XP helper, DoDH death/draygun),
  `world/shared_task_manager.h/.cpp` (Kithicor two-phase DZ, 920193 count, SodAdmission proof validation + transaction + shared Freeze, Brovil/
  longshadow/bellfast/hard-variant gates, average policy), `world/dynamic_zone.*` (`SendCreationToZones`), `zone/lua_client.*` (8 Kithicor/scene
  methods), `zone/lua_zone.*` (`KithicorEscortDeath`, `FailSodScene`, `RequestDodhDesertingEnd`), `zone/inventory_session_owner.cpp` (already had
  complete-delete loop; now backed by the real engine via the alias), `common/inventory_profile.h` (Writer friend), `zone/mob.h` (`IsCastingFromItem`),
  DoDH hooks in `doors.cpp/.h`, `zoning.cpp`, `corpse.cpp`, `inventory.cpp`, `object.cpp/.h`, `spells.cpp`, `tradeskills.cpp`, `zone.cpp`,
  `zone_save_state.cpp`, `client_achievements.cpp`, `lua_parser_events.cpp`, `shared_task_zone_messaging.cpp`, `world/shared_task_world_messaging.cpp`,
  `common/shared_tasks.*`, `common/shareddb.cpp`, `common/eq_packet_structs.h`; `reward_selection*.cpp` Faction support.
- `zone/CMakeLists.txt` adds `kithicor_trade_stubs.cpp`.

## Quests and plugin

- Installed 30 files from the b827 overlay tree: 18 Kithicor (`oldkithicor/*.lua`, `oldcommons/player.lua`, `rof2_sod_kithicor*` modules,
  `global/encounters/rof2_sod_kithicor.lua`) and 12 missing DoDH files (`drachnidhivea/v2/*`, `illsalin/v0/player.lua`, `illsalinc/v1/*`,
  `westkorlach/v0/358020.lua`, `358031.lua`). Hashes match b827/develop; existing newer local DoDH files were not overwritten.
- Shadowing reconciliations: `westkorlach/v0/358020.lua` keeps requester + legacy 500300 Kelliad hand-in; `358031.lua` keeps travel + legacy 500300
  Meldrek dialogue/travel; `illsalin/v0/player.lua` keeps door handler + 500302 enter-zone credit. Old `.pl` files remain on disk.
- `Release-NMS-Plugins/NMS_sod_utils.pl`: native 920191–920193 map to `kithicor-group`; `_sod_kithicor_group_done` (native OR legacy OR flag)
  drives `SodOnTaskComplete`, `_sod_theme_done`, `SodKorafaxAccess`, and `SodMercTierBackfill`; legacy 303xxx behavior preserved.

## Verification run (2026-12-31, server left running)

- `common.vcxproj` built (`common.lib`). `zone.vcxproj` and `world.vcxproj` ClCompile passed for all changed files.
- `zone.exe` and `world.exe` linked successfully to `.tmp_research/linktest/` (`OutDir` override; running exes untouched).
- `tests.exe` rebuilt and run: **134 tests, 100% correct**.
- Lua: 30/30 changed/new files pass LuaJIT `loadfile`. Plugin: bundled `perl -c` syntax OK; agent mock selftests passed (21/21 plugin,
  53/53 shadowing scripts). `git diff --check` clean apart from CRLF trailing-whitespace noise on pre-existing CRLF files.
- Schema scratch apply/rollback/idempotence passed; migration check tested against a scratch copy.
- **Not run:** live `world.exe database:updates`, runtime binary replacement, runtime quest/plugin sync, `#reload quests`, and live probe acceptance.

## Deployment performed (2026-12-31)

1. Backed up `peq` to `.tmp_research/backup-pre-v644-20261231/peq_pre_v644.sql` (513 MB) plus the old `zone.exe`, `world.exe` and runtime `NMS_sod_utils.pl`.
2. Stopped the servers (`stop-servers.bat`, housing audit clean), ran `rebuild_server.bat` (full Release build/link green), then applied v644 with
   `world.exe database:updates`. Live `db_version` is now `9332 / 9054 / 644`; the four `kithicor_*` tables exist, `sod_scene_actor_bindings` has the
   11 Kithicor rows, tasks 920191–920196 are enabled, criteria 6327/7002552/7002553 target 920191–920193, and tasksets 3–7 hold the native ids.
3. Synced `Release-NMS-Quests/` → runtime `quests/` (excluding `plugins/`) and `Release-NMS-Plugins/` → runtime `quests/plugins/` with robocopy;
   runtime has `rof2_sod_kithicor.lua`, `oldkithicor/456171.lua` and the updated `NMS_sod_utils.pl`.
4. Started the server (`start-servers.bat`): world, eqlaunch and 35 zones up; recent logs contain no `[QuestErrors]`, script or SQL errors.

**Still open:** live in-game acceptance (native Kithicor requests/prereqs/faction, Safe Passage two-phase DZ, 920193 poison hand-ins, 920191 spawn
filter, DoDH public-key/blocker/Deserting hand-ins, Dreadspire door, longshadow/bellfast/rakban, rewards, Void C and J3). Per AGENTS.md the probe
login needs an explicit go-ahead in chat; it was not run.

## Accepted residual gaps

- **Chronobines/XP quote fidelity — closed by the following slice port:** at Kithicor/DoDH time the full reward-quote runtime was absent. The
  2026-12-31 [SoD slice parity port](sod-slices-parity-port-2026-12.md) adds `ApplySodFrozenQuote`, `SodFrozenExperience`, `GrantSodChronobines`,
  popularity-scaled alt-currency (currency 15) payout and `sod_task_recipient_reward_inputs`; this is not yet live-verified. Faction rewards
  (type 6) remain delivered atomically via `GrantSodFaction`.
- **Shared popularity events — closed by the following slice port:** shared-task archive now calls `SodRewardQuote::RecordCompletion`, so shared
  completions record popularity events and frozen quotes use the recorded count (static review only; not yet live-verified).
- **Fall of Illsalin:** local EQS Fall implementation is retained; b827 `fall_shroud.inc`/`client_spirit_shroud_native.cpp` and their hooks were not ported.
- **Field of Scale / Oceangreen / Rathe slices — closed by the following slice port:** the 2026-12-31 [SoD slice parity port](sod-slices-parity-port-2026-12.md)
  installs the native quests/scripts, the FoS food/transform/message-admission runtime, `ObserveSodRunestone` (Oceangreen 920180), the FoS/Rathe
  Lua bindings and v645 (code complete; not live-applied). Void F/G runtime is unchanged by that port (local Void F flow retained; native Void F tasks stay disabled).
- **Legacy custom Kithicor tasks 303010–303012** stay enabled with no giver (their `.pl` wrappers are shadowed by the native `.lua` scripts);
  existing characters with that history keep it, and the plugin still counts it as a fallback.
- **Oldkithicor scouts 456002/456003:** the native `.lua` scripts grant the pendant/medallion on the "will"/"need" phrase and only while
  `SodProgression:EnableKithicorSlice` is true (live true), replacing the old plain-hail grant.
- **Non-SoD Faction rewards:** reward type 6 validates, but delivery is owned by the task adapter; non-SoD/achievement type-6 rewards remain fail-closed.

## Credit

The Kithicor progression and DoDH server work is nightstalker6669's EQEmu work (b827c9ac3d); the runtime tables and hooks follow that source.
Per-file adaptations preserve EQS customizations (inventory 18-column layout, local Fall implementation, EQS reward/task flows, multiclass/quest fixes).
