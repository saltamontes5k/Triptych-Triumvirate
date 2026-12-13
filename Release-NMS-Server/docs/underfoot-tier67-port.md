# Underfoot Tier 6/7 port (upstream 2026-12-12 release)

Status: **deployed 2026-12-12** (v559 database content, 63 quest files, runtime port; boot stamped 559). The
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

## Deployment (2026-12-12)

Bounce executed: stop, rebuild (world 21:47:04, zone 21:47:07), boot. DB stamped **559**, 35 zones up,
world log 0 error lines, `Underfoot:EnableTier8Progression = true` loaded, attendance table empty.

Live smoke results:
- Mission giver in Brell's Rest (`#Algera_Chindlebolt`) answers with the new expedition dialogue
  (`investigate` to request, `ready` to enter); an unqualified character is correctly told to
  finish the preceding assignments first.
- Tier 8 access check works: a non-GM `#zone fungalforest` (481) is refused (no zone change);
  a GM can enter.
- Attendance rows stay empty until a real 3-6 player mission completes.

Still owed: a multi-player mission completion to confirm one `underfoot_tier67_attendance` row per
member and a rising mask. The fork archive has no retry hook for a failed Underfoot archive.


## Solo-requestable missions (2026-12-12, v560)

Per the maintainer's low-population requirement, the six Underfoot Tier 6/7 missions are
requestable by a single player.

- v560: mission task rows and mission instance templates use min_players 1 (max 6); the one
  3-player prerequisite task 920139 (A Desperate Deed) is 1-6.
- world/shared_task_manager.cpp: the Underfoot request gate accepts Solo/Group with 1-6 members
  (stock required Group 3-6), and the shared-task minimum-player check does not re-block the
  Underfoot missions.

Verified live after the bounce: a **non-GM** level-100 character requested *Tasnise Underbelly*
from Rodrick Cleanheart in Cooling Chamber with no group; the world created shared task 45 with
that character as the sole leader/member and a mission dynamic zone (483/version 1/instance 32),
and the same non-GM character entered the instance with "willing". GM path also worked. Test
rows were removed afterwards.
