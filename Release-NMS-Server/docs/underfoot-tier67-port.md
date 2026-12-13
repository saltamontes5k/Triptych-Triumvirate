# Underfoot Tier 6/7 port (upstream 2026-12-12 release)

Status: **database content applied (v559), quest files staged/runtime-synced, server code being ported**. The
upstream commits are server `0778b30d3f6c745067c48d09383e3bf31e3f4777` (source tree) and database
`d56de9ce6ec8abee57941c3af8004b7e43af8937` (release `peq-rof2-2026-12-12-underfoot-t67`).

## What the release adds

Six Underfoot group missions with persistent attendance credit and earned Tier 8 access
(Fungal Forest, Kernagir, Lichen Creep, Brell's Temple; both Fungal return switches lead back to
Pellucid Grotto): tasks 920136 (Scent of a Woman), 920140 (To Serve Sporali), 920148 (Don't Fear
the Destroyer), 920153 (The Search for Saunk), 920157 (The Seeding Frenzy), 920165 (Tasnise
Underbelly), plus the prerequisite task packs.

## Database (v559)

- `underfoot_tier67_attendance` schema from the release.
- Base Sporali mission rows the release assumes stock PEQ already has but this database never
  imported: tasks 920137-920140 + 44 activities, DZ 920140, the 21-row arthicrex spawn band,
  13 NPCs, chest loot; taken verbatim from the release full.sql.
- The release catalog delta: 19 new tasks / 92 activities, the five new mission instance rows,
  their zones (304128000-005), spawns, loot and 42 NPC copies; `Underfoot:EnableTier8Progression`
  set true; the release's three spawn-position repairs and Fungal return-door opentype update.
- Upstream SIGNAL preimage guards replaced by EQS-side availability guards because this
  database's stock rows differ; forward/rollback round-trip verified.
- Rule is applied but already-running zones cache rules until `#rules reload` or the next boot.

## Quest files

63 files from the paired server commit, installed at the exact upstream paths (no collisions
with existing scripts): the six giver scripts, the versioned zone scripts, and the
`rof2_underfoot_tier67*` / `rof2_arthicrex_*` Lua modules.

## Server code still owed

The pinned native source set includes the runtime for the release and is being ported:
`common/shared_task_completion.h` (the attendance witness), the World request-proof and
attendance rebuild in `world/shared_task_manager.*` / `shared_task_world_messaging.*`, the
zone-side proof construction and Tier 8 public-zone checks in `zone/task_client_state.cpp` and
`zone/zoning.cpp`, plus the pinned `underfoot_progression.h`/ruletypes parity. Compile status
and the remaining deployment bounce are tracked below when the port lands.
