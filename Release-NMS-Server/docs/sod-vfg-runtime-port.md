# SoD progression runtime port (upstream, 2026-12-12)

Status: **ported and deployed with every rule off** (rules defaults are false). The server boots and
runs; A Little Bird was verified live after the port. Nothing in the live game changes until the
activation steps below are completed.

## What was ported

From upstream `nightstalker6669/EQEmu` tag `rof2-ci-r65-a1-4734ca6f70b7`:

- Headers: `common/sod_progression.h`, `common/sod_void_f.h`, `common/sod_void_g.h`,
  `common/sod_task_activation.h`, `common/kithicor_mission.h`, `common/underfoot_progression.h`,
  `zone/sod_progression.h`, `zone/rof_tier_one_raid.h`.
- Rules: new `Underfoot` and `SodProgression` categories, all defaults false
  (`EnableOceangreenSlice`, `EnableKithicorSlice`, `EnableFieldOfScaleSlice`, `EnableRatheSlice`,
  `EnableVoidFSlice`, `EnableVoidGSlice`, `Underfoot:EnableTier8Progression`).
- Client runtime: `GetSodTaskCompletionState`, `ReadSodProgression`, `GetSodVoidZone`,
  `GetSodGroupThemeState`, `GetSodJourneymanTierState`, `CanAttendSodVoidGRaid`,
  `CanRequestSodVoidGRaid`, `CanEnterSodProgressionZone`, `CanRequestSodTask`,
  `GetUnderfootTier67Mask`, `CanRequestUnderfootMission`, plus the Lua bindings.
- Raid receipts: `ClaimRofTierOne/Two/ThreeRaidVictory`, `ClaimCorruptedTovRaidVictory` and the
  atomic currency-claim helper, using this tree's strict transactions and the account/character
  alternate-currency split (`Custom:EnableAccountAltCurrency`).
- Gates: doors default-Void return, task request/admission (zone and world), shared-task creation /
  membership, and task selectors — all fail closed while the matching rule is off.
- Quest modules (new files only, staged and synced to the runtime tree):
  `rof2_sod_void_f(_data).lua`, `rof2_sod_void_g(_data).lua`, the `rof_tier_one/two_raid*` and
  `rof_corrupted_tov_*` module set.

Omitted: zoning zone-change access gates (would block public Zone 465 / Discord v38 even with rules
off), RoF cache-open/receipt-writer paths that need headers absent from this tree
(`sod_reward_quote.h`, `sod_admission.h`, `sod_solo_loot.h`), and Kithicor two-phase DZ journaling
(target `DynamicZone` API lacks `SendCreationToZones`; `kithicor_mission_phases` table absent).

## Not yet done / activation prerequisites

0. ~~Add the four `record_*_raid_event` stored procedures~~ — done: v556 creates
   `record_sod_void_g_raid_event`, `record_rof_tier_two_raid_event`,
   `record_rof_tier_three_raid_event` and `record_rof_corrupted_tov_raid_event` (schema only,
   no callers while the rules are off; probes called with an invalid template fail closed with
   SQLSTATE 45000 and write nothing).
1. Enable all six `SodProgression:*` slices only together (Void F requires every group slice to read
   Complete; Void G needs Void F completion and `EnableVoidGSlice`). `Underfoot:EnableTier8Progression`
   only for Underfoot testing.
2. Enable tasks `304126001-304126011` and `304126030` (v548 imported them disabled) and apply the
   `record_sod_void_g_raid_event` / `record_rof_tier_two_raid_event` /
   `record_rof_tier_three_raid_event` / `record_rof_corrupted_tov_raid_event` stored procedures —
   without them the raid Lua modules cannot write receipts and claims see nothing.
3. Add the upstream versioned zone scripts (discord `v0/v35/v36/v37/v38/v41`, discordtower `v41`,
   oldbloodfield, olddranik, oldkithicor, oldfieldofbone, oldcommons) — list and conflicts in
   `docs/upstream-runtime-conflicts.md`.
4. Add the missing tables for the non-Void slices if they are ever enabled:
   `kithicor_mission_phases`, `underfoot_tier67_attendance`, `sod_task_scene_runs/actions/ward_uses`,
   `character_task_reward_instances`.

## A Little Bird (required to keep working)

The memory-hail NPC 26000 and its scripts are untouched:

| File | SHA-256 |
|---|---|
| `bazaar/26000.pl` | `C64908A498A627F7D6698815EAC534A4E989B7010CD61314F533A3DFC1660166` |
| `global/26000.pl` | `C64908A498A627F7D6698815EAC534A4E989B7010CD61314F533A3DFC1660166` |
| `global/A_Little_Bird.pl` | `73DD497092B49022B708911FDE54B6BB604451F907C6CD22A8024069E8080461` |
| `plugins/NMS_progression_utils.pl` | `97DB42A0A94C151799E5088AAD7617CD17EF5B25B4BC6BAC2651FC905956B27B` |

Live probe after the port: `#npctypespawn 26000` in nexus spawned the memory mob, its
`MemorySpawn` emote fired, and hailing it produced no quest errors (probe ALL PASS).

## Probe acceptance results (2026-12-12)

- **A Little Bird**: PASS (spawn + script emote + hail, no errors).
- **Collections ground/corpse path**: not fully verifiable with the current probe — Shard's
  Landing ground items never reach the probe's client stream (0 known ground items), and corpse
  loot is routed through the NMS personal-loot offer window (`nms_loot_offers.cpp`), which the
  probe does not drive; 25 donor kills produced no standard loot-window items and no achievement
  rows. This is a harness limitation, not a content failure; verify in the real client.
- **Banner plant/portal**: not probed (needs 12 guild members).


## Gate scoping for the live v528-v532 SoD content (2026-12-12)

The upstream task gates fail closed when a slice rule is off. That is correct for the upstream
database (the content is absent until enabled) but wrong for this tree, which already ships the
original Oceangreen, Kithicor, Field of Scale and Rathe group tasks enabled (v528->v532). A
`SodProgression::RequiresActivationGate` predicate now decides whether a task is subject to the
new gate: the four group slices only gate while their own rule is on, so a disabled slice leaves
the legacy live task flow untouched; Void F and Void G/Stardouser remain fail-closed because that
content is dormant here. `MayStartOrJoinTask` returns the legacy answer when the matching group
slice is off, and every selector/acceptance call site uses the predicate.


## Dormant-regression audit (2026-12-12)

Every entry point the port added was checked against the live database and the live call graph:

- `RequiresActivationGate` / `MayStartOrJoinTask`: group slices (Oceangreen, Kithicor, Field of
  Scale, Rathe) preserve the legacy task flow while disabled; only Void F and Void G/Stardouser
  fail closed. All five task-selector/acceptance call sites use the predicate.
- `zone/doors.cpp`: the Void-return door redirect only runs inside
  `RuleB(EnableOceangreenSlice) || RuleB(EnableKithicorSlice)`, both false — inert.
- `world/shared_task_manager.cpp`: creation, request and membership calls route through
  `MayStartOrJoinTask`; the extra Void raid rejection matches only dormant task ids.
- `task_client_state.cpp` Underfoot gates are inside `RuleB(Underfoot, EnableTier8Progression)`.
- The only non-implementation caller of any new Client method is the rule-gated doors path; all
  other refs are definitions, Lua bindings, or the gate predicates above.
- `Custom:LootSystem=1` offer claims now credit collections; ground-spawn and direct-corpse paths
  are unchanged, and bank/vault/craft delivery credit through the same helper.
- New rule categories were inserted before `Custom`; rule values are stored by name, so existing
  rows and lookups are unaffected (`rule_values` has no numeric rule id).

No further dormant-path live regressions were found in the audit.


## Activated slices (2026-12-12, v557)

The maintainer directed enabling what this tree can support of Void F/G. v557 flips only the
reviewed rules:

- `SodProgression:EnableKithicorSlice` = true — the original Kithicor content is already shipped
  live. Its upstream 920191-920196 requester scripts are not present in this tree, so the slice
  arms task gates, the earned Void-return door routing and the progression reads without touching
  the custom EQS Kithicor mission scenes (`lua_modules/sod_missions.lua`, task 3041xx).
- `SodProgression:EnableVoidFSlice` / `EnableVoidGSlice` = true — armed, but still closed:
  Void F requires every group slice to read Complete, and Void G additionally needs Void F
  credit. This is intentional; the remaining group slices stay off until their requesters and
  phase machines are ported.

Left off: `EnableOceangreenSlice`, `EnableFieldOfScaleSlice`, `EnableRatheSlice` (their
requester/phase content is not ported). Rollback is the v557 twin (sets all three back to false).


## Opening the EQS Void F/G chain (2026-12-12, v558)

The EQS quest tree drives SoD progression through the custom `303xxx` task bands
(`NMS_sod_utils.pl`), not the upstream `920xxx` imports. Phase 0 dedupe had disabled the
custom Kithicor group tasks `303010-303012` in favour of the unused upstream twins, so the
Kithicor theme could never be completed and Void F/G stayed closed. v558 restores those three
tasks, retires the twins, and follows the canonical ids in the criteria and task sets. With
that, the four theme chains, the Korafax chain and the Citadel raids are all obtainable through
the existing EQS SoD content; the upstream `SodProgression` runtime remains armed but is not
required for that path.
