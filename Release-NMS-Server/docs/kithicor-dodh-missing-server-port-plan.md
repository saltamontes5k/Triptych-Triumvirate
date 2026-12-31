# Missing Kithicor / DoDH server pieces — port plan (2026-12-31)

> **Status: IMPLEMENTED and DEPLOYED 2026-12-31** (v644 applied live, binaries relinked, runtime synced, 35 zones up).
> Implementation record and verification: [kithicor-dodh-port-2026-12.md](kithicor-dodh-port-2026-12.md).
> Decisions applied: all phases 0–4; native 920191–920196 canonical; custom `Custom:SoDMercTiers` kept; pin `b827c9ac3d`;
> FoS food/transform/message-admission stubbed; local Fall retained. This plan text below is kept as the design record.
> **Follow-up 2026-12-31:** the Oceangreen / Field of Scale / Rathe slices and the FoS food/transform/message-admission runtime are now ported
> (v645, code complete, not live-applied) — see [sod-slices-parity-port-2026-12.md](sod-slices-parity-port-2026-12.md).
> Trigger: [Russianranger/Triptych-Triumvirate FORK_FIXES.md](https://github.com/Russianranger/Triptych-Triumvirate/blob/main/FORK_FIXES.md)
> ("Reviewed and left alone" → "DoDH scene modules"): `rof2_dodh_*` query `kithicor_poison_custody`,
> which no migration creates, and call `Zone:RequestDodhDesertingEnd`, which is not in the C++.
> Finishing them means porting the missing server pieces from
> [nightstalker6669/EQEmu develop](https://github.com/nightstalker6669/EQEmu/commits/develop/).

## 1. Verified gap (2026-12-31)

What we checked against this tree and the live `peq` database (read-only):

- **Live schema:** `SHOW TABLES LIKE 'kithicor%'` returns **0 rows**. Audited missing:
  `kithicor_poison_custody`, `kithicor_mission_phases`, `kithicor_mission_actions`,
  `kithicor_personal_burns`, `sod_scene_actor_bindings`, `sod_original_delivery_decisions`,
  `sod_task_scene_runs`, `sod_task_scene_actions`, `sod_task_scene_ward_uses`,
  `sod_weighted_delivery_actions` (only `sod_void_g_raid_events` and `sod_void_g_raid_victories`
  exist under `sod_%`). None of the ten is created by any `CREATE TABLE` in the tree. The 19
  existing `dodh_*` tables are present (from the v502/v503 DoDH port). `db_version` reads
  `9332 / 9054 / 643`; `common/version.h` gate is `643`; manifest max is `643` (614 entries,
  next free **644**).
- **Binding:** `Zone:RequestDodhDesertingEnd` is referenced only in
  `Release-NMS-Quests/lua_modules/rof2_dodh_scene_lifecycle.lua:49`; there is no definition or
  registration in `zone/lua_zone.cpp` / `zone/lua_zone.h` (nor in any other zone source).
- **Custody engine:** `common/shared_core/original_trade_custody.h` is already present from the
  r70/H2 import (430 lines; matches current develop except the deliberate EQS 18-column inventory
  adaptation at line 172: `fields[17]` vs `fields[16]`). `original_trade_transform.h` and
  `original_trade_recipe.h` are identical to develop. But `common/kithicor_poison_custody.h` is
  still the 35-line H1 fail-closed stub ("A later shared-core port replaces this file"), and
  `zone/kithicor_poison_trade.h/.inc` do not exist. Nothing calls `OriginalAccept` /
  `RejectUnissued` / `ConsumeAcknowledgment` / the real `ReconcilePhysicalUnderTransaction`.
- **DoDH Lua modules:** all 52 `Release-NMS-Quests/lua_modules/rof2_dodh_*.lua` files are present
  and include the fork fixes. Systematic check of every method and `eq.*` call they make: the only
  C++ method missing in this tree is `RequestDodhDesertingEnd`; the only table they query that is
  missing is `kithicor_poison_custody` (the `dodh_*` and shared-task tables exist).
- **Kithicor progression content:** the static Kithicor content was imported by v528
  (`utils/sql/20261128_sod_kithicor_oceangreen_v528.sql` from `nightstalker6669/EQEmu-Database`
  package `peq-rof2-2026-11-15-kithicor`): tasks 920191–920196 exist with 68 activities, rewards,
  DZ templates 920191–920193, 554 `oldkithicor` spawn2 rows and the 4569xx NPCs. v528 explicitly
  **did not** import `sod_scene_actor_bindings`, the four `kithicor_*` runtime tables, or the
  quest-script layer. v545/v558 then disabled 920191–920196:
  live `tasks.enabled` = 0 for all six; `tasksets` ids 3/4/5 map to custom EQS tasks
  303010/303011/303012 (id 6 → 920194, id 7 → 920196); `SodProgression:EnableKithicorSlice` is
  `true`; `EnableVoidFSlice`/`EnableVoidGSlice` are `true`; `Custom:SoDMercTiers` is `true`.
- **Fork Kithicor fixes already ported — not the gap:** F01 (`oldkithicor/478731.lua`), F15
  (`quest::moveto`), F70 (`kithicor/A_Silly_Puppet.pl`, `Cathil.pl`), F123 (qglobals SQL), F124
  (`#Void_Defense_Controller.pl`, skinwalker scripts), F132 (`sod_raids.lua` hard HP) are in the
  tree; see `fork-prepop-shroud-fixes-2026-12.md` and `fork-remaining-fixes-2026-12.md`.

**Impact:** DoDH public-key / blocker / Deserting-the-Ranks hand-ins cannot read or record
custody (`kithicor_poison_custody`), so those tasks stall on `npc_types`/receipt gates; `Zone:
RequestDodhDesertingEnd` fails a Lua call; native Kithicor group tasks (920191–920193) cannot be
requested, so the native SoD Kithicor theme never completes. The EQS custom 303010–303012 chain
(`NMS_sod_utils.pl`) still works independently.

## 2. Upstream source map (pin these)

| Nightstalker commit | Date | What it brings | Use here |
|---|---|---|---|
| `5a9d8a0b3c` "Restore matched Kithicor progression, original Void C and Journeyman III acquisition" | 2026-11-16 | 65 files: Kithicor 6-task progression, native `kithicor_*` runtime, `RequestDodhDesertingEnd`, Lua bindings, first `zone/kithicor_poison_trade.*`, world task/DZ phase code, 18 quest files, SQL pack | **Core (Phases 1–3)** |
| `b4c9fe3474` "Release combined Darkhollow Normal progression..." | 2026-11-20 | 230 files: DoDH Normal missions, `kithicor_poison_trade.inc` recipe_kind=4, `dodh_mission_custody.h`, `dodh_spell_reward.h`, `dodh_spell_hail.h`, Fall shroud, cocoon receipt, hooks | **DoDH consumer (Phase 2/4)** |
| `b827c9ac3d` "Release the completed Depths of Darkhollow progression files" | 2026-11-21 | 268 files: DoDH hard variants, bellfast/longshadow/rakban/backflag, world outbox, further `kithicor_poison_trade.inc` (+778/−64) → **1,589 lines, pure Kithicor+DoDH** | **Pin for trade writer; Phase 4 for the rest** |
| Later: `e77c507c9b` (Field of Scale/Void D/J4), `5ae547238d` (PoR), `324c2e4787` (Deathknell), `d63799cc14` (Tunare), `17edda9213` (Ashengate) | Nov 17–23 | Extend `zone/kithicor_poison_trade.inc` to develop tip **2,203 lines**, mixing `por_chime_exchange`, `por_deathknell_custody`, `por_tunare_custody`, `tss_ashengate*` | **Out of scope** — EQS has its own TSS/PoR substitutes (`zone/tss_ashengate.h`, `por_chime_exchange.h`, `por_tunare_exchange.h`); reconcile separately |

- Pin note: `b4c9fe3474` has an 875-line pure Kithicor+DoDH `kithicor_poison_trade.inc`; `b827c9ac3d`
  (recommended) has 1,589 lines, still zero later-expansion terms. Develop tip (2,203 lines) is not
  usable here without porting eight PoR/TSS/Deathknell files that EQS does not have.
- The upstream EQEmu repo does **not** contain the DoDH/Kithicor DB seed (that is in the separate
  `nightstalker6669/EQEmu-Database` repo). Its `utils/sql/sod/kithicor/001_kithicor_required.sql`
  is a `peq_full` @ engine 9338 / custom 0 / rule-absent / task-absent guarded pack: **reference
  DDL/content only, never import as-is** (our live DB is custom 643, has tasks 920191–196 already
  and has `SodProgression:EnableKithicorSlice` set).
- `utils/sql/optional/2026_11_15_kithicor_poison_custody.sql` and
  `2026_11_15_kithicor_progression_journals.sql` are the base DDL reference (see §4.1 for
  extensions EQS needs).
- `utils/sql/sod/kithicor/003_repeatable_victual_class.sql.inc` is a non-standalone NPC field
  correction for 456910–456915 (a_Victuals_*); treat as optional Phase 3 content.

## 3. Already in the tree (do not re-port / overwrite)

- `common/shared_core/original_trade_custody.h` (430 lines) — engine is current; keep the EQS
  18-column inventory adaptation. `original_trade_transform.h`, `original_trade_recipe.h`,
  `original_message_admission_native.h`, `original_transform_native.h`, `dodh_exchange.h`,
  `dodh_longshadow_*.h`, `dodh_sabotage_custody.h`, `por_chime_exchange.h`, `por_tunare_exchange.h`
  are present.
- `common/kithicor_mission.h` (55 lines) — same as develop modulo include paths.
- `common/sod_progression.h`, `zone/sod_progression.h` — same as develop modulo includes;
  `KithicorGroupTasks` = 920191 Rain of Ruin, 920192 Safe Passage, 920193 Bitter Victuals;
  `IsKithicorTask` 920191–920196; `IsSodRequest`/`IsBoundTask`.
- `common/sod_task_activation.h` — EQS variant with `RequiresActivationGate`; keep it.
- `zone/zoning.cpp` — already has the 5a9 `CanRequestSodTask` Kithicor branch (giver, faction
  thresholds, prerequisites 920194/920195), zone 456/457 entry and Void routing.
- `zone/doors.cpp` — Kithicor slice included in the default-Void-return routing condition.
- `zone/lua_client.cpp` — `GetSharedTaskIdentity`, `GetSharedTaskInstanceID`,
  `TaskSelectorFromNPC`, `FallOfIllsalin` bindings, `GetSodJourneymanTierState`, most r65 SoD
  bindings are present.
- `zone/merc.cpp` — EQS custom merc tier cap (`Custom:SoDMercTiers` + `<accountid>-sod-merc-tier`
  bucket set by `NMS_sod_utils.pl`) already gives Journeyman II–V from theme flags; upstream
  `FilterSodMercenaryOffers` is a parallel native mechanism (see Decision 3).
- `common/dodh_*.h`, `common/shared_core/dodh_*.h`, `zone/dodh_brovil_gate.inc`,
  `zone/fall_escrow.inc`, `zone/fall_selector.inc`, `common/rof2_monster_task_selector.h`,
  `common/rof2_monster_task_wire.h`; 19 live `dodh_*` tables; 52 DoDH Lua modules.
- `common/fungal_unknown_inventory.h` already forward-declares `KithicorPoisonTrade::Writer`.
- DoDH Lua sync status vs develop: all 52 names match; 29 byte-identical; 23 differ only by CRLF
  except 3 real local edits (`rof2_dodh_demi_spirits.lua`, `rof2_dodh_public_key_tasks.lua`,
  `rof2_dodh_requesters.lua` — the fork fixes). No DoDH Lua file needs re-importing for this port.
- Scale check: develop has 197 blobs matching kithicor/dodh/sod/fall/custody names; 96 exist at
  mapped local paths, 101 are absent (most are later Field-of-Scale/Rathe/Oceangreen/Void scene
  modules or the 3-commit Kithicor/DoDH additions listed here).
- Kithicor quests present: `oldkithicor/*.pl` (ProjectEQ + EQS `plugin::SodTaskGiver` wrappers),
  `oldcommons/457195.pl`, `457197.pl`; `lua_modules/rof2_sod_kithicor*` absent (see §4.3).

## 4. Gap inventory

### 4.1 Schema

All DDL goes in the next free custom migration (currently **v644**; re-grep the manifest max and
`common/version.h` immediately before picking, per AGENTS.md).

1. **`kithicor_poison_custody`** — live has no table (and the repo defines no CREATE TABLE for it). Must satisfy
   `EQEmu::SharedCore::OriginalTradeCustody::Installed()` exactly (`common/shared_core/
   original_trade_custody.h:74-120`): InnoDB; 24 base columns with the exact types/nullability/
   charsets (request_key char(32) ascii/ascii_bin; character_id/account_id int unsigned;
   inventory_epoch bigint unsigned; inventory_token binary(32); process_key/client_key
   varbinary(96); instance_id int unsigned; shared_task_id bigint unsigned; phase/chest tinyint
   unsigned; npc_type_id/npc_entity_id/npc_spawn_id int unsigned; source_slot int unsigned;
   source_guid bigint unsigned; source_charges smallint unsigned; preimage/return_plan mediumblob
   NOT NULL; postimage mediumblob NULL; physical/settled tinyint unsigned; created_at int
   unsigned; settled_at int unsigned NULL) **plus** the three generalized columns
   (`recipe_kind` tinyint unsigned NOT NULL, `recipe_context` mediumblob NULL, `abort_only`
   tinyint unsigned NOT NULL) and the optional `recipe_outbox` index
   (`recipe_kind,physical,settled,request_key`). Indexes: PRIMARY(request_key),
   actor_pending(character_id,settled), old_session(character_id,inventory_epoch),
   native_action(shared_task_id,phase,chest). The optional upstream base SQL lacks the three
   generalized columns and `recipe_outbox`; create the full shape directly.
2. **`kithicor_mission_phases`**, **`kithicor_mission_actions`**, **`kithicor_personal_burns`** —
   DDL in `utils/sql/optional/2026_11_15_kithicor_progression_journals.sql`; used by
   `world/shared_task_manager.cpp` (`EnsureKithicorPhase`), `zone/task_client_state.cpp`,
   `zone/sod_progression.h` (`KithicorMission`) and the poison writer. The Kithicor client
   implementations also read `kithicor_mission_phases`, `kithicor_mission_actions`,
   `kithicor_personal_burns` and `sod_task_scene_*`; create the scene tables if the scene paths
   are enabled.
3. **`sod_scene_actor_bindings`** (`task_id int unsigned`, `role varchar(64) ascii_bin`,
   `npc_type_id int unsigned`, PK(task_id,role); from Oceangreen `001_oceangreen_required.sql`) —
   needed by `common/sod_content_bindings.h` (`SodContent::Role`) and the victim roles for 920193.
   Insert the 11 Kithicor rows from the Kithicor pack lines 1236–1246 (roles `colonel_0/1`,
   `refugee_0/1` for 920192; `Selkith`, `victual_1..6` for 920193).
4. **`sod_original_delivery_decisions`** — checked by `original_trade_custody.h:136` for transform
   paths and by DoDH delivery; get exact DDL from `nightstalker6669/EQEmu-Database` (it is not in
   the EQEmu repo SQL). If Phase 2 only uses the Kithicor/Dodh exchange paths, confirm which
   tables `ValidateWorldOutboxUnderTransaction` needs before writing DDL.
5. **As built (v644):** the migration creates `kithicor_poison_custody`, the three mission tables,
   `sod_scene_actor_bindings` (+11 rows), `sod_task_scene_runs`, `sod_task_scene_actions`,
   `sod_task_ward_uses` (code-correct name), `sod_task_reward_quotes`, `sod_task_popularity_events`,
   and `dodh_hard_notebook_chests`. `sod_original_delivery_decisions`, `sod_weighted_delivery_actions`,
   `sod_original_message_selectors` and `sod_task_recipient_reward_inputs` were deliberately not created
   (FoS food/transform/message-admission paths were stubbed off at v644; superseded by the 2026-12-31 SoD slice port, which deletes the stub and wires the real files).
6. **Content reconciliation** (v528 already imported static rows):
   - tasks 920191–920196 exist but `enabled=0`; enabling them is a v545/v558 reversal decision
     (see Decision 2).
   - `tasksets` has composite PK `(id, taskid)`: live has `(3,0),(3,303010),(4,0),(4,303011),
     `(5,0),(5,303012),(6,0),(6,920194),(7,0),(7,920196)`. Nightstalker uses `(3,920191),
     `(4,920192),(5,920193),(6,920194),(7,920196)`; adding rows 3/4/5 is non-destructive, but the
     same selector ids would then offer both custom and native tasks — decide whether to repoint
     or add.
   - `reward_sets` 920191–920196 and `rewards` 3839201911–3839201964 already exist (6 sets, 23
     rewards); verify each against the pack as part of Phase 3.
   - `dynamic_zone_templates` 920191–920193 exist; verify 920191/192/193 definitions (zone/version)
     match the pack.
   - `sod_scene_actor_bindings` 11 rows absent (v528 deliberately skipped).

### 4.2 Server code (Kithicor core, pinned `5a9d8a0b3c` / `b827c9ac3d` subset)

**New files**

- `common/kithicor_poison_custody.h` — replace the stub with the 5-line alias to
  `shared_core/original_trade_custody.h` (`namespace KithicorPoisonCustody =
  EQEmu::SharedCore::OriginalTradeCustody;`).
- `zone/kithicor_poison_trade.h`, `zone/kithicor_poison_trade.inc` — take the Kithicor + DoDH
  namespaces from `b827c9ac3d` (not the later PoR/TSS/Tunare/Ashengate tail). Entry points:
  `Role`, `Writer::Execute`, `HasVial`, `OriginalAccept`, `RejectUnissued`,
  `ConsumeAcknowledgment`, `AfterCompleteDelete`, `DodhOriginalExchange`, `OriginalTradeTransforms`,
  `DodhLongshadowSource`/`DodhSpellHail` only if Phase 4 is in scope. Trim includes/namespaces
  for systems EQS does not have.
- `common/sod_content_bindings.h` (queries `sod_scene_actor_bindings`).
- b827 trade-writer compile dependencies also absent locally: `common/original_trade_offer.h`,
  `common/original_trade_transform_hooks.h`, `common/original_message_admission.h`,
  `common/sod_message_admission.h` + `zone/sod_message_admission.h/.cpp`,
  `zone/sod_food_delivery.h/.cpp`, `common/sod_food_binding.h`, `common/sod_shared_activity.h`,
  `common/sod_solo_loot.h`, `zone/sod_orders_loot.h`. Port only the ones reachable from the
  Kithicor+DoDH writer subset.
- `common/sod_reward_quote.h`, `common/sod_faction_reward.h` — needed by `zone/client.cpp`
  `GrantSodFaction` (Kithicor faction 1223: 100 for 920191, 30 otherwise) and native rewards.
- `common/sod_admission.h`, `zone/sod_admission.h`, `zone/death_experience.h`,
  `common/sod_shared_activity.h` — compile dependencies of the 5a9 hooks.

**Existing files with hooks (hand-merge; EQS has local edits in all of them)**

- `zone/client_packet.cpp`: include `kithicor_poison_trade.h`; in `Handle_OP_TradeAcceptClick`,
  before the fungal/fire checks: `if (with && with->IsNPC() && KithicorPoisonTrade::OriginalAccept(*this, *with->CastToNPC())) return;`.
- `zone/trading.cpp`: include; in `FinishTrade` NPC branch call `KithicorPoisonTrade::RejectUnissued(...)`;
  append `#include "kithicor_poison_trade.inc"` at end of file.
- `zone/inventory_session_owner.cpp`: replace the stub call with the upstream complete-delete loop
  (`ReconcilePhysicalUnderTransaction` on a fresh strict connection before `Release`).
- `zone/task_client_state.cpp`: `IsBoundTask` for SoD history; 920191 activity-14 spawn filter;
  920193 six-chest poison hand-in acknowledgment; `SodContent::Role` lookup.
- `zone/task_manager.cpp`: `IsBoundTask` in `SaveClientState`; `IsSodRequest` gating in
  `TaskSetSelector`, `TaskQuestSetSelector`, `SharedTaskSelector` (some already present in local
  r65 port — diff before editing).
- `zone/lua_client.h/.cpp`: add and register `SodKithicorTravel`, `SodKithicorBook`,
  `SodKithicorBurn`, `SodKithicorPoison`, `SodSceneState`, `SodSceneDraw`, `SodSceneTransition`,
  `SodRestoreSceneVictory` (8 client methods; develop defines them around `lua_client.cpp:1538–1949`
  and registers them around `5021–5033`; `SodKithicorBook/Travel` are called by
  `rof2_sod_kithicor.lua`, `SodKithicorBurn` by `oldkithicor/v0/spells/8140.lua`, the scene methods
  by `rof2_sod_kithicor_scene.lua`).
- `zone/lua_zone.h/.cpp`: add and register `KithicorEscortDeath`, `FailSodScene`,
  `RequestDodhDesertingEnd` (3 zone methods, + `#include "zone/lua_npc.h"`; develop defines them
  at `lua_zone.cpp:519/565/586` and binds at `1076–1078`); `RequestDodh` body is
  the exact upstream: zone 350 v1, matching shared task 920224 + DZ + instance, then
  `TaskManager::Instance()->EndSharedTask(dz_id, true)`.
- `zone/attack.cpp` + `zone/death_experience.h`: use `DeathExperience::Remaining` (small refactor;
  part of 5a9).
- `zone/client.cpp`: include `sod_faction_reward.h` and use `SodFactionReward::ExpectedBase` in
  `GrantSodFaction` (EQS may currently have the older inline Oceangreen logic; verify).
- `world/dynamic_zone.h/.cpp`: add `SendCreationToZones()` (publishes an existing World cache
  entry; no creation/roster mutation). EQS docs note DynamicZone lacks it today.
- `world/shared_task_manager.h/.cpp`: add `EnsureKithicorPhase` + `IsKithicorSharedTask` routing in
  `CreateDynamicZone`, and the 920193 activity-10 count query over `kithicor_mission_actions`.
- `zone/merc.cpp`: optional native `FilterSodMercenaryOffers` J2/J3 unlock (Decision 3).
- `zone/doors.cpp` / `zone/zoning.cpp`: already carry the needed Kithicor branches from r65;
  only diff against 5a9 and take anything missing (e.g. extra Kithicor DZ/travel bits).

**DoDH server parity (Phase 4; from `b4c9fe3474` / `b827c9ac3d`, separate milestone)**

These files are absent locally and are what the shipped DoDH Lua modules expect beyond the
custody table/binding: `common/shared_task_average.h`; `world/dodh_longshadow_outbox.h`;
`zone/dodh_backflag_loot.h`, `dodh_bellfast_hive.inc`, `dodh_bellfast_korlach.inc`,
`dodh_bellfast_neran.inc`, `dodh_cocoon_open_receipt.h`, `dodh_draygun_heal.h`, `dodh_exchange.h`,
`dodh_hard_notebook_chest.inc`, `dodh_longshadow_finale.inc`, `dodh_longshadow_scene.inc`,
`dodh_longshadow_source.h`, `dodh_longshadow_travel.inc`, `dodh_mission_custody.h`,
`dodh_rakban_claim.h`, `dodh_rakban_combine.h/.inc`, `dodh_spell_hail.h`, `dodh_spell_reward.h`,
`fall_shroud.inc` (EQS has `fall_escrow.inc`/`fall_selector.inc`), `zone/client_spirit_shroud_native.cpp`,
plus hooks in `zone/client.cpp`,
`client_packet.cpp`, `corpse.cpp`, `doors.cpp`, `inventory.cpp`, `object.cpp/.h`, `spells.cpp`,
`task_client_state.cpp`, `task_manager.cpp`, `tradeskills.cpp`, `attack.cpp`, `zoning.cpp`,
`zone_save_state.cpp`, `zone.cpp`, `world/shared_task_manager.cpp`, `common/shared_core/
original_trade_custody.h` (already current), `common/shareddb.cpp`. Do not blindly port: some
behaviours overlap EQS-native substitutes (`tss_ashengate.h`, `dodh_brovil_gate.inc`,
`fall_escrow.inc`).

### 4.3 Quest layer (Kithicor progression)

18 files absent from `Release-NMS-Quests/`:

- `oldkithicor/`: `456002.lua`, `456003.lua`, `456061.lua`, `456126.lua`, `456163.lua`,
  `456171.lua`, `456172.lua`, `456174.lua`, `456175.lua`, `456178.lua`, `player.lua`,
  `v0/spells/8140.lua`.
- `oldcommons/player.lua`.
- `lua_modules/`: `rof2_sod_kithicor.lua`, `rof2_sod_kithicor_data.lua`,
  `rof2_sod_kithicor_personal.lua`, `rof2_sod_kithicor_scene.lua`.
- `global/encounters/rof2_sod_kithicor.lua`.

**Shadowing warning:** the local `oldkithicor/456171.pl`, `456172.pl`, `456174.pl`, `456175.pl`,
`456178.pl` are two-line `plugin::SodTaskGiver` wrappers for the custom 303010–303012 chain
(`NMS_sod_utils.pl` `%SOD_OFFERS`). Installing the upstream `.lua` twins shadows them and switches
those NPCs to the native 920191–920196 chain (task selectors 3–7). That is Decision 2; do not
install both paths accidentally.

## 5. Phased plan

### Phase 0 — Baseline and pins (~0.5 day)

1. Branch from `main`; re-grep `common/version.h` and the max `ManifestEntry` version in
   `common/database/database_update_manifest_custom.cpp`. Verified 2026-12-31: live
   `db_version` = 9332/9054/643, gate 643, manifest max 643, next free **644**.
2. Pin raw copies at `b827c9ac3d` (and `5a9d8a0b3c` for the Kithicor-only files) into the
   untracked research area; do not commit upstream files wholesale.
3. Confirm the source of every missing table DDL (`sod_original_delivery_decisions` from the DB
   release). Record the selected source commit in the plan/commit message.
4. Baseline build (`rebuild_server.bat` only when no zone holds `zone.exe`; otherwise report
   build as owed), `tests.exe`, and record current live `SHOW TABLES LIKE 'kithicor%'` = 0.

### Phase 1 — Schema migration + custody adapter swap (~0.5–1 day)

1. New migration, e.g. `20261231_kithicor_runtime_scaffolding_v644.sql`, with twin SQL, compiled
   `.inc`, rollback, manifest entry and receipt. Create the tables from §4.1; insert the 11
   `sod_scene_actor_bindings` rows; no task enablement yet (unless bundled with Phase 3).
   Follow the existing custom-migration conventions (see v643 in the manifest): compiled `.inc`
   included at the top of `database_update_manifest_custom.cpp`, `ManifestEntry` appended after
   v643 with `.condition = "not_empty"` and a read-only pending-row `.check`, date-stem
   `.description`, matching `_rollback.sql`, and bump `CUSTOM_BINARY_DATABASE_VERSION` to 644
   in `common/version.h` (no run without the bump; `content_schema_update = false`).
2. Replace `common/kithicor_poison_custody.h` with the alias and rebuild. The engine is already
   in `original_trade_custody.h`; keep the EQS guid adaptation.
3. Validate on a scratch clone: apply/check/idempotence/rollback; confirm `Installed()`,
   `Generalized()`, `TransformSchemaReady()` semantics; confirm `kithicor_poison_custody` empty
   table does not break H1/housing recovery (`Pending()` false; recovery CLI exit 0).
4. Expected build risk: low. Expected runtime behaviour change: none while tables are empty,
   except a pending-lease gate path that now uses the real engine.

### Phase 2 — Kithicor custody writer + Lua bindings + task runtime (~2–4 days)

1. Port `zone/kithicor_poison_trade.h/.inc` from the `b827c9ac3d` Kithicor+DoDH subset; add
   `common/sod_content_bindings.h`, `sod_reward_quote.h`, `sod_faction_reward.h`, `sod_admission.h`,
   `zone/sod_admission.h`, `zone/death_experience.h` as required.
2. Wire hooks in `zone/client_packet.cpp`, `zone/trading.cpp`,
   `zone/inventory_session_owner.cpp`, `zone/task_client_state.cpp`, `zone/task_manager.cpp`,
   `zone/client.cpp`; add `world/dynamic_zone` `SendCreationToZones` and
   `world/shared_task_manager` `EnsureKithicorPhase` + 920193 count.
3. Add the 8 client + 3 zone Lua bindings from §4.2 and their `luabind` registrations.
4. Build; confirm `RequestDodhDesertingEnd` resolves and every `rof2_dodh_*` call now has a
   binding; confirm no duplicate symbol / compile errors from EQS-local `lua_client` customisations.
5. Optional synthetic test (scratch DB): insert a `kithicor_poison_custody` row with
   recipe_kind=4 and exercise the Lua `trade_sql`/blocker SQL shape against it (read-only shape
   check).

**Exit criterion for the FORK_FIXES note:** `SHOW TABLES LIKE 'kithicor%'` is non-empty,
`RequestDodhDesertingEnd` exists in C++, the trade writer writes recipe_kind=4 rows, and the DoDH
public-key/blocker/Deserting Lua modules can read them.

### Phase 3 — Kithicor progression enablement + quests (~1–2 days)

1. Install the 18 quest files (§4.3) into staging and sync to the runtime tree before any test.
2. Decide Decision 2, then add the second migration (or extend Phase 1 if bundled) to enable
   920191–920196, reconcile `tasksets` 3–7, add the `sod_scene_actor_bindings` rows if not in
   Phase 1, and align the Kithicor completeness flag/achievements with whichever task family is
   canonical. Verify rewards/DZ templates/spawns against the pack; optionally apply the 003
   Victuals class correction.
3. Offline checks: SQL guards; `luajit`/`perl -c` syntax; quest-load dry run if available.
4. Live-test (only with explicit go-ahead that turn, per AGENTS.md): probe hails on 456178,
   456174, 456171, 456172, 456175, 456002/456003; 920191–920196 request/prereq/faction;
   920193 six-chest poison hand-ins and 920191 spawn-filtered kill; Safe Passage two-phase DZ;
   reward and faction; Void C access and Journeyman III hire; check the four tables; clean up test
   rows.

### Phase 4 — DoDH server parity (separate milestone, ~4–8 days)

Only if the DoDH content is to be fully playable beyond the custody/binding gap: port the
`b4c9fe3474`/`b827c9ac3d` server files and hooks listed in §4.2 (mission custody/exchange, spell
reward/hail, longshadow outbox/travel, Dreadspire entry, hard variants, bellfast, rakban, backflag,
Fall shroud). Reconcile each with EQS-local substitutes and the existing 19 `dodh_*` tables; split
into per-zone sub-milestones and test with the DoDH Lua modules. The later PoR/TSS/Deathknell/
Tunare/Ashengate additions in latest `kithicor_poison_trade.inc` stay out.

## 6. Decisions (owner)

1. **Scope:** close the FORK_FIXES gap only (Phases 0–2 + DoDH recipe_kind=4), or include the
   native Kithicor progression (Phase 3) and/or full DoDH server parity (Phase 4)? Recommended:
   Phases 0–3 as one release, Phase 4 separately.
2. **Kithicor task identity:** keep EQS custom 303010–303012 as canonical (current v558 state)
   and only add the custody/binding layer, **or** switch to upstream 920191–920196 requester
   scripts/modules and retire/redirect the custom chain. A hybrid (keep 303xxx for players, enable
   920xxx for native slice) makes `KithicorGroupTasks` complete only through 920191–193 while
   old scripts still grant 303xxx; that must be resolved for Void F/G native access. — **Needs a
   product decision before Phase 3.**
3. **Journeyman III:** keep the existing `Custom:SoDMercTiers` bucket-driven cap (already yields
   J3 at Kithicor theme) or add upstream `FilterSodMercenaryOffers`/`GetSodJourneymanTierState`
   J2/J3 gating. Recommended: keep custom; do not port the native filter unless switching task
   identity.
4. **Source pin:** `b827c9ac3d` Kithicor+DoDH subset (recommended) vs latest develop tip
   (pulls PoR/TSS/Tunare/Ashengate/Kithicor later routes).
5. **Live deployment window:** DDL + world/zone rebuild needs a maintenance window; per AGENTS.md
   no bounce/restart/build that releases exes without an explicit in-chat go-ahead that turn.
6. **DoDH Phase 4 scope:** which DoDH zones/arcs (public key tasks 505745–505749, brokers,
   Malus, Brovil, Longshadow, bellfast, hard, Fall) are required for this release.

## 7. Risks and mitigations

- **Schema mismatch throws fail-closed:** `Installed()` throws on any column/type/index difference.
  Mitigate with a scratch-clone apply and a direct `Installed()`/`Generalized()` check before
  touching live; copy the DDL from the engine expectations, not from the base optional SQL.
- **Overwriting EQS adaptations:** do not replace `original_trade_custody.h` wholesale (guid
  index 17), `sod_task_activation.h` (`RequiresActivationGate`), `lua_client.cpp`/`lua_zone.cpp`
  (local bindings), `zoning.cpp`/`doors.cpp` (local gates), `tss_ashengate.h`, `fall_escrow.inc`.
  Hand-merge only the upstream hunks.
- **Task/content collisions:** task rows already exist (v528) and were deliberately disabled;
  v545/v558 dedupe and criteria/taskset pointers must not be silently reversed. Add CAS-guarded
  updates and a checklist that includes `NMS_sod_utils.pl`, achievements/criteria, `tasksets`,
  and any `303xxx` references.
- **Script shadowing:** the new `.lua` Kithicor scripts override existing `.pl` givers. Verify
  each pair and decide before syncing; a `.lua` twin loaded for only one NPC id can silently drop
  the `.pl` logic.
- **DDL is non-transactional:** stop writers and back up first; the migration check must be
  read-only and the apply path fail-closed; keep rollback SQL for the tables created.
- **Build window:** zone.exe/world.exe are locked while running; finish staging/build planning and
  report the restart as owed unless the user gives the go-ahead.
- **Upstream drift:** latest `kithicor_poison_trade.inc` already depends on PoR/TSS/Deathknell/
  Tunare/Ashengate namespaces. Pin `b827c9ac3d` and trim; do not cherry-pick the 2,203-line tip.

## 8. Verification checklist

- [ ] `rebuild_server.bat` green (server stopped or restart approved); `tests.exe` green.
- [ ] `git diff --check`; bundled `luajit`/`perl -c` on changed quests; existing fork fixtures still
      pass where runnable.
- [ ] Scratch clone: migration pending check before → apply → check returns 0 → idempotent rerun →
      rollback; table shapes match `Installed()`/`Generalized()`/`TransformSchemaReady()`.
- [ ] Live `world.exe database:updates` only with go-ahead; custom version matches gate and
      `SHOW TABLES LIKE 'kithicor%'` returns the expected 4 tables; `sod_scene_actor_bindings`
      has 11 Kithicor rows.
- [ ] Probe acceptance (with go-ahead): Kithicor requesters 920191–196 + prerequisites/faction;
      DoDH public-key/blocker hand-ins record `kithicor_poison_custody` rows; `Deserting the Ranks`
      end request; Kithicor 920193 poison chests; Void C; Journeyman III; custom 303010–303012
      chain still passes for a legacy character.
- [ ] Docs updated: `fork-remaining-fixes-2026-12.md` (gap closed), `sod-vfg-runtime-port.md`
      (Kithicor native state), `housing-upstream-integration-plan.md` §25 (Kithicor transform
      hooks now ported), release notes/changelog if shipped.

## 9. Out of scope

- Upstream Kithicor `001/002` seed replay; full `peq_full` lineage; re-importing the DB snapshot.
- Later-expansion trade custody routes in latest `kithicor_poison_trade.inc` (Field of Scale,
  PoR chime, Deathknell, Tunare, Ashengate, Vergalid); EQS substitutes stay.
- Turning on `EnableOceangreenSlice`, `EnableFieldOfScaleSlice`, `EnableRatheSlice`; they remain
  off and their requester/phase layers remain unported.
- Re-porting already-present fork Kithicor fixes (F01/F15/F70/F123/F124/F132) or the DoDH Lua
  content itself.
- Unrelated DoDH hard/bellfast/rakban/Fall work beyond the chosen Phase 4 scope.

## 10. Rough effort

| Phase | Estimate |
|---|---|
| 0 baseline/pins | 0.5 day |
| 1 schema + adapter | 0.5–1 day |
| 2 writer + bindings + runtime | 2–4 days |
| 3 Kithicor enablement + quests + probe | 1–2 days |
| 4 DoDH server parity (optional milestone) | 4–8 days |
