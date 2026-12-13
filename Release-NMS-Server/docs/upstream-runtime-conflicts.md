# Upstream runtime port — conflict analysis (2026-12-12)

The database side of the upstream content port is complete (v545–v553). This note records
why Phases 2 and 3 cannot simply take upstream's C++/quest runtime, and what a maintainer
decision would need to authorise.

## Phase 2 — SoD Void F/G: two progression systems

Upstream implements Void stages with a dedicated subsystem:

- `common/sod_progression.h`, `common/sod_void_f.h`, `common/sod_void_g.h`,
  `zone/sod_progression.h` (evidence arithmetic, task binding tables, Void stage mapping)
- `zone/zoning.cpp` `Client::GetSodTaskCompletionState / GetSodVoidZone /
  CanAttendSodVoidGRaid / CanRequestSodVoidGRaid / CanEnterSodProgressionZone /
  CanRequestSodTask`, plus hooks in `doors.cpp`, `task_client_state.cpp`, `loot.cpp`,
  `client.cpp`, `world/shared_task_manager.cpp`
- new rule category `SodProgression:*` (the quest modules call
  `eq.get_rule("SodProgression:EnableVoidGSlice")`; EQS has no such rule category)
- scripts: `lua_modules/rof2_sod_void_f*.lua`, `rof2_sod_void_g*.lua`,
  `rof_tier_two_raid.lua`, and `discord*`/`thevoid*` zone scripts that also require
  `sod_void_g_raid_*` receipt writes from C++.

EQS already ships a different SoD progression: v542 (Lord Brekt, fourth Korafax raid,
Underfoot/PostUF gates) is implemented through quest scripts and qglobals ("lord brekt",
"the first creation"), with the Chronobine economy from v462. There is no SodProgression
rule category, no `sod_progression.h`, and v548's imported tasks are deliberately
`enabled=0` because EQS's live 303040–303051 chain already exists.

Porting upstream's subsystem would install a **second, parallel gating system** that
disagrees with v542 about what earns Void F/G. That is a design change, not a mechanical
port. Either decision is large: replace v542's gating with upstream's evidence model
(player-visible progression change), or keep v542 and rewrite the upstream quest scripts
against EQS's gates (no C++ port, but every script needs adaptation and live testing).

## Phase 3 — PoR: upstream owned scenes vs EQS public-zone port

Upstream's `por_group_scene_state`, `por_deathknell_raid_credit` and `por_tunare_*`
custody tables are consumed by their owned-scene step machine, raid-credit ledger and
chalice custody C++. EQS does not have those consumers; v550 landed the six tables empty
so a later port has its schema staged, and the four imported task shells are flagged
do-not-enable.

The upstream por-* batch is the **source of EQS's already-live public-zone PoR port**
(evidence: theatre of blood v0 carries the Watchers 381010–381015 and 20 spawns; live raid
NPCs 380018–380059 already drop through loottables 92185–92191; 1500000522/23 are the
Tunare actors). Re-importing its scenes/doors/spawns would recreate the duplicate-content
problem Phase 0 cleaned up, and the runtime only makes sense together with those rows.

## What is already done and safe

- Phases 0, 1 and 4 and the database halves of 2, 3 and 5 are applied, verified and
  committed (v545–v553; forward/rollback round-trips recorded in
  `reference/upstream_port_verification_20261212.json`).
- Guild banners (Phase 5) have no such conflict: the runtime is independent of the housing
  divergence and is being ported on its own.
- Phase 4 latent content stays dormant by construction; the registry (v553) records it.

## Recommended next step

Decide the SoD progression direction before any C++ is merged: (a) adopt upstream's
SodProgression evidence model and retire/rework v542's script gates, or (b) keep v542 and
port only adapted quest scripts. Until that decision, the remaining runtime work on
Phases 2–3 is blocked on design, not on missing source.


## Resolution (2026-12-12)

The maintainer approved bringing in the upstream runtime **where it can be brought in**. The full
SoD progression runtime is now ported and deployed with all `SodProgression:*` / `Underfoot:*`
rules off (compiled defaults), so nothing about the current live progression changes. See
`docs/sod-vfg-runtime-port.md` for the ported surface, the omitted pieces, and the exact activation
prerequisites (enable the six slices together, enable the v548 tasks, add the `record_*` procedures,
and add the upstream versioned zone scripts). A Little Bird was verified live after the port.
