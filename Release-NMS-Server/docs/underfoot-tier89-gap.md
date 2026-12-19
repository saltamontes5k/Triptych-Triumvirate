# Underfoot Tier 8/9 group progression - gap analysis and port blueprint

Date: 2026-12-19. Status: **open gap; no mission content ported.**

The six Underfoot Tier 6/7 group missions from v559/v560 are live (DB stamp 563 at
the time of writing). The remaining five group missions and their 18 access tasks
do not exist anywhere in this tree. This document records what the guide chain
expects, exactly what the database and quest trees contain today, the one partial
upstream artifact found locally (`fire170`), why it cannot be imported safely, and
the exact integration points for a future port.

This pass made **no database change** and added **no SQL twin**: v565 is unused by
this task and no manifest/version entry should be added for it. See section 5 for
the small, content-backed staging changes that were made.

## 1. The 11-mission guide chain

Sources: Manafire's EverQuest Nexus, Underfoot - Group Progression
(https://everquestnexus.com/eq1/expansions/underfoot/progression/group) and its
five mission pages; Raspers Realm Underfoot group progression
(https://www.raspersrealm.com/Everquest/Underfoot/miscGroupProg.html).

The Gatekeeper stands in Brell's Rest. Say `enter` to him at any time and he names
the next missing zone and its giver. The phases are independent; only *attendance*
at a mission counts (the mission can be requested by someone else in the group).

### 1.1 Tier 6/7 - six missions, present since v559/v560

| Mission | Zone | Task | Giver | Request -> Entry | Prerequisite tasks |
|---|---|---|---|---|---|
| Don't Fear the Destroyer | brellsrest (480) | 920148 | Algera Chindlebolt | investigate -> ready | 920145-920147 |
| Tasnise Underbelly | coolingchamber (483) | 920165 | Rodrick Cleanheart | coldain -> willing | 920163-920164 |
| The Seeding Frenzy | pellucid (488) | 920157 | Tronten the Subnexus | will -> go | 920154-920156 |
| The Search for Saunk | foundation (486) | 920153 | Darott | send -> ready | 920150-920152 |
| Scent of a Woman | underquarry (482) | 920136 | Tenkar Everhot | accept -> go | 920132-920135 |
| To Serve Sporali | arthicrex (485) | 920140 | Grogald Elderhammer | willing -> way | 920137-920139 |

After all six, the gated doors/pads in `rof2_underfoot_tier67_data.lua` (`portals`)
open the four Tier 8 zones (origin 480 -> 484 and 490, 488 -> 481, 485 -> 481/487;
every gated route checks `GetUnderfootTier67Mask() == 63`).

### 1.2 Tier 8 - four missions, all **absent**

| Mission | Zone | Guide giver (PEQ npc id / static spawn2) | Request -> Entry | Required access tasks (all absent) |
|---|---|---|---|---|
| The Silent Schism | shiningcity (484) | Dvalger Quickwrench 484102 / 150931 at 109, 658, 52.5 | change -> go | Is it Contagious?; Where Did It Come From?; Sifting for Clues; The Scrying Game |
| The Fungal Bloom | fungalforest (481) | Adeenas 481071 / 149976 at -841, -899, 93.625 | Rakkirin -> intervene | Gathering of Essentials; Fate of the Telmira; Salvation of Spores |
| Bonfire of the Adherents | lichencreep (487) | Gweddon Tinkertasker 487046 / 150492 at 149.25, -323, -68.75 | sign -> go | The Grand Experiment; The Experiment Begins; What Could Go Wrong? |
| Fire In The Hole | brellstemple (490) | Gotonur 490061 / 149749 at -12, 666, 21.125 | yes -> ready | The Laws of Physics; This Magic Moment; Give My Creation... Life! |

`Salvation of Spores` itself also lists `Seeds for the Waterstalkers` on its task
page; the mission page only lists the three tasks above. Check that chain before
writing `MayRequest` prerequisite lists.

### 1.3 Volska's Husk (Tier 9) - one mission, absent

| Mission | Zone | Guide giver (PEQ npc id / static spawn2) | Request -> Entry | Required access tasks (all absent) |
|---|---|---|---|---|
| Kill the Hatchlings | stonesnake (489) = Volska's Husk | Gihbra Artinguard 489007 / 136120 at -165, -131.75, -51.5 | stop -> ready | Into the Fire; Uncover the Truth; Autochthonous Support; The Arms of Brell; Brell's Will Be Done |

Note: **five** prerequisites. The C++ `UnderfootProgression::Mission` struct currently
has a fixed `std::array<uint32_t, 4> prerequisites` and would have to be widened.
After Kill the Hatchlings the guide says the final zone (The Convorteum, 491) opens;
the Convorteum raid content is a separate system.

### 1.4 Access-task givers (all 18 tasks absent; all giver NPC rows exist)

Every name below is the giver listed on the guide's group progression page. All of
them already exist in `npc_types` and have a static `spawn2` (section 2.3), but none
has a quest script today.

| Access task | Zone | Giver (npc id) | Say |
|---|---|---|---|
| Is it Contagious? | shiningcity 484 | Schelly Starflight (484053) | aid |
| Where Did It Come From? | shiningcity 484 | Schelly Starflight (484053) | note |
| Sifting for Clues | shiningcity 484 | Schelly Starflight (484053) | Lichen Creep |
| The Scrying Game | shiningcity 484 | Schelly Starflight (484053) | Pellucid Grotto |
| Gathering of Essentials | fungalforest 481 | Orgus Shrivstem (481120) | help |
| Fate of the Telmira | fungalforest 481 | Adeenas (481071) | kind |
| Salvation of Spores | fungalforest 481 | Deagus the Fungrotect (481093) | do |
| The Grand Experiment | lichencreep 487 | Inventor Biddlebokk (487053) | help |
| The Experiment Begins | lichencreep 487 | Inventor Biddlebokk (487053) | find |
| What Could Go Wrong? | lichencreep 487 | Inventor Biddlebokk (487053) | harvest |
| The Laws of Physics | brellstemple 490 | Gotonur (490061) | (not on guide page; fire170 has this task) |
| This Magic Moment | brellstemple 490 | Gotonur (490061) | (as above) |
| Give My Creation... Life! | brellstemple 490 | Gotonur (490061) | (as above) |
| Into the Fire | stonesnake 489 | Gihbra Artinguard (489007) | autarchians |
| Uncover the Truth | stonesnake 489 | Gihbra Artinguard (489007) | main |
| Autochthonous Support | stonesnake 489 | Gihbra Artinguard (489007) | kill |
| The Arms of Brell | stonesnake 489 | Gihbra Artinguard (489007) | plans |
| Brell's Will Be Done | stonesnake 489 | Gihbra Artinguard (489007) | (guide task page 404s; name from Requires lists) |

The group progression page lists 18 distinct access-task names across the five
zones (4 + 3 + 3 + 3 + 5); that is the live gap. Three of the Brell's Temple tasks
are also named in the local `fire170` artifact, but none of the 18 exists in the
live DB. (The sweep brief's '15' is an undercount.)

## 2. Live database state (read-only `python dbq.py`, 2026-12-19)

### 2.1 Tasks and activities

* `SELECT COUNT(*) FROM tasks WHERE id BETWEEN 920000 AND 921000` = 163, max 920435.
* Tasks 920166-920174 are free; 920184-920189, 920141-920144, 920158-920162 are the
  other small free holes in the 920xxx block.
* Whole-table title search for the five missions and all access tasks returns no
  Tier 8/9 task: `Schism` - none; `Bloom` - only `303077 The Crystal Bloom`;
  `Adherent` - none; `Hatch` - only `Havoc in the Hatchery` and Bixie trivia;
  `Fire in the Hole` - none; `Laws of Physics` / `Magic Moment` / `Contagious` /
  `Scrying` / `Essentials` / `Telmira` / `Spores` / `Experiment` / `Uncover` /
  `Autochthonous` / `Brell` - none relevant. Title-based identity is exact because
  the guide mission titles ARE the task titles (same as the Tier 6/7 tasks).
* `SELECT COUNT(*) FROM task_activities WHERE zones IN ('484','489')` = 0. The only
  tasks with activities in 481/484/487/490/489 at all are the old Tier 6/7 raid-gate
  missions 304003 `Clearing the Creep` and 304004 `Spore and Loathing` (zones 487, 481).
* 304000-304004 are the older five zone group missions; 304100-304123 are an
  unrelated Ring of Scale duplicate band (not Underfoot).
* No `tasks` row exists with `id=407285` either.

### 2.2 Instance zones and dynamic-zone templates

`zone` rows for the five Tier 8/9 zones:

| zoneidnumber | short_name | versions present |
|---|---|---|
| 481 | fungalforest | 0, 1 |
| 484 | shiningcity | **0 only** |
| 487 | lichencreep | 0, 1 |
| 489 | stonesnake | **0 only** |
| 490 | brellstemple | 0, 1, 2, 3 |

* `shiningcity` and `stonesnake` have no instance zone version at all: a Kernagir or
  Volska's Husk mission DZ needs new `zone` rows (the Tier 6/7 port created six such
  rows, 304128000-304128005, for zones that lacked a version 1).
* `dynamic_zone_templates` rows for these zone ids: only 6203 (zone 487, `Clearing
  the Creep`) and 6204 (zone 481, `Spore and Loathing`) - the old Tier 6/7 raid-gate
  missions, **not** the Tier 8 group chain. There is no template for 484, 489 or 490,
  and none for any Tier 8/9 mission. The six Tier 6/7 templates are
  920136/920140/920148/920153/920157/920165 (zone_version 1 each).
* The only 920xxx-band DZ templates above the Tier 6/7 six are unrelated SoD/RoS/TBS
  content (920178-920197 etc.); 921100-921197 likewise. 921300-921999 is free in
  both `tasks` and `dynamic_zone_templates` (and has no task_activities rows), and is
  a clean place for an eventual task id block.
* `underfoot_tier67_attendance` exists, 0 rows, CHECK
  `task_id in (920136,920140,920148,920153,920157,920165)` - it cannot accept a
  Tier 8 task id until that constraint is altered (or a new table is added).
* `rule_values` ruleset 1: `Underfoot:EnableTier8Progression = true`.

### 2.3 Giver NPC rows (all exist) and spawns

| npc id | name | level | v0 spawn2 | static x,y,z | other spawn2 (instance copies) |
|---|---|---|---|---|---|
| 480002 | #The_Gatekeeper | 90 | 131031 | 42, 524.25, 152 | - |
| 484102 | #Dvalger_Quickwrench | 88 | 150931 | 109, 658, 52.5 | - |
| 484053 | #Schelly_Starflight | 89 | 150879 | 49.75, 419.375, -50.625 | - |
| 481071 | #Adeenas | 86 | 149976 | -841, -899, 93.625 | 1520019650 (v1) |
| 481120 | #Orgus_Shrivstem | 86 | 150231 | 2661, 264, 341.25 | 1520019905 (v1) |
| 481093 | #Deagus_the_Fungrotect | 85 | 150084 | 672, 1320, 251.875 | 1520019758 (v1) |
| 487046 | #Gweddon_Tinkertasker | 85 | 150492 | 149.25, -323, -68.75 | 1520018661 (v1) |
| 487053 | #Inventor_Biddlebokk | 83 | 150679 | 922.25, -404.5, -18.75 | 1520018848 (v1) |
| 490061 | #Gotonur | 85 | 149749 | -12, 666, 21.125 | 1520020033 (v1), 1520020160 (v2), 1520020287 (v3) |
| 489007 | #Gihbra_Artinguard | 87 | 136120 | -165, -131.75, -51.5 | - |

All nine Tier 8/9 giver NPCs (Sections 1.2-1.4) are present in `npc_types` (the
level column matches) and have a static v0 `spawn2`/`spawngroup`/`spawnentry`.
Instance copies (15200xxxxx) are stock PEQ spawn copies and are NOT extra NPC rows.

`npc_types`/`tasks` id **407285** is absent (0 rows in both). 407285 is the guide
site's live-DB NPC numbering for the Gatekeeper, not a PEQ id. The PEQ equivalent
is `#The_Gatekeeper` 480002 (existing, `spawn2` 131031 in brellsrest), which is
already scripted at `brellsrest/v0/480002.lua` -> `rof2_underfoot_tier67.gatekeeper`.
No new Gatekeeper NPC is needed.

### 2.4 Quest scripts and Lua state

* Before this pass no staging script existed for any of the nine giver ids above
  (`Get-ChildItem` by filename: none); none exists now either except the
  acknowledgement wrappers added in section 5. `Release-NMS-Quests/shiningcity/`
  and `.../stonesnake/` did not exist before this pass.
* Tier 6/7 runtime = 63 files: `lua_modules/rof2_underfoot_tier67.lua`,
  `..._data.lua`, six per-mission giver wrappers (e.g. `<zone>/v0/<id>.lua`; plus
  `brellsrest/v0/480002.lua` for the gatekeeper and `<zone>/v0/player.lua` for
  doors), and the per-instance guide scripts.
* `GetUnderfootTier67Mask()` is a 6-bit mask (`UnderfootProgression::Mask`). The
  only Tier 8 surfaces today are `UnderfootProgression::Tier8(zone)` (481, 484, 487,
  490 gated on mask 63) and the gatekeeper/door text. There is no Tier 8 mission
  mask, no Tier 9 zone gate (489/491 are not gated by the Underfoot mask), and
  `Mission` has a 4-slot prerequisites array (section 1.3).

## 3. Where an 11-mission extension must attach (exact files/lines)

### 3.1 C++

* `common/underfoot_progression.h` - `Missions` (line 23, six entries), `Complete`
  (31), `Tier8` (66-69), `SharedPrerequisite` (85-88), `MayRequest` (90-100),
  `Mask` (102-127). Needed for Tier 8/9: 11 entries, widen prerequisites to 5,
  keep a distinct Tier67-complete (bits 0-5 = 63) vs Tier8-complete mask, a 489
 / 491 gate, `Mask` over all 11, shared-vs-personal classification for the new
  access tasks, and `MayRequest` from the new prerequisite lists.
* `common/shared_task_completion.h` lines 147-175 - the attendance witness INSERT
  (same table for any mission in the array; the CHECK blocks new task ids until
  altered).
* `world/shared_task_manager.cpp` 66-85 (leader must be in `mission->zone` static;
  `task.dz_template_id == mission->task`; `mission->version`; 1-6 members; request
  proof; `MayRequest`), 1480-1481 (solo bypass for any `Find` mission), 1700-1757
  (attendance archive: DZ name must equal `mission->title` exactly, zone and
  version must match, member must be in the DZ).
* `world/shared_task_world_messaging.cpp` 31-47 (native `RequestProof`).
* `zone/zoning.cpp` 64-80 (`GetUnderfootTier67Mask`, `CanRequestUnderfootMission`),
  729-737 and 1890-1897 (`Tier8` public-zone gate).
* `zone/task_client_state.cpp` 3092-3096, 3165-3180, 3750-3751 (proof / request).
* `zone/lua_client.cpp` 1727-1730 and 4774, `zone/lua_client.h` 398, `zone/client.h`
  1955 (`GetUnderfootTier67Mask` binding). A second getter or a widened mask
  getter is needed before Lua can gate anything on Tier 8 completion.

### 3.2 Lua

* `lua_modules/rof2_underfoot_tier67_data.lua` - `contacts` (npc id -> zone/short/
  spawn list), `guidance` (six mission titles/givers/zones), `missions` (task,
  npc, spawn, request/entry, requires, title, zone/short/guide/cache/pads/waves),
  `prerequisites` (access-task goals), `portals` (doors, all gated on 63).
* `lua_modules/rof2_underfoot_tier67.lua` - `contact` (manual talk goals), `request`
  (entry/request/hail; `all_prior` does `IsTaskCompleted`), `guide`/`timer`
  (wave mission controller), `gatekeeper`, `door`.
* Per-NPC wrappers and per-instance guide scripts (63 files). A Tier 8/9 port would
  add a second data block + wrappers and extend `gatekeeper` to the 11-bit mask;
  the current `==63` tests in `gatekeeper` and `door` must move to the Tier 6/7
  mask or they would invert meaning.

### 3.3 SQL (not written; blueprint only)

One migration after v565 is reserved (suggested next free block: tasks 921300+ and
DZ template ids == mission task ids, both free today). It would need: 5 mission
tasks + 18 access tasks + activities; 5 `dynamic_zone_templates`; 2 new `zone` rows
(shiningcity v1, stonesnake v1); instance `npc_types`/`spawn2`/`spawngroup`/
`spawnentry` (plus doors/loot/reward sets for the Fire-style encounters); and an
ALTER of the `underfoot_tier67_attendance` CHECK to add the five mission task ids
(or a new table). Guard every insert like v559 (preimage availability checks) and
ship a rollback twin. **No such SQL exists today.**

## 4. Local upstream artifacts checked

### 4.1 `reference/external-eqemu-database/repo/migrations/underfoot/fire170`

Data-only, disabled staging for *Fire In The Hole* from a different PEQ snapshot
(`repo/README.md`: PEQ dump 2025-09-28). `target-rows.json` has 254 rows / 17 tables:

* tasks 920167-920170: `The Laws of Physics` (access), `This Magic Moment`
  (access), `Give my creation. . . Life!` (access), `Fire in the Hole` (mission,
  type 1, 3-6 players, `dz_template_id` 920170).
* 31 task_activities (19 for 920170): loot 47748-47762 counts, object uses
  (`inner vault door`, `worshipping area door`), construct create/kill, Vault
  Guardian 490911 kill, Gotonur handin 490912, etc.
* DZ template 920170 (zone 490 v1, `Fire in the Hole`, 3-6, 21600s, zone-in
  0,0,-22.2495, return -12,666,21.125).
* npc_types 490900-490924 (25), spawn2/spawngroup/spawnentry 304062000-304062029
  (brellstemple v1), doors 304062000-304062005 (brellstemple v1); loot tables
  304062000-304062012; reward sets/rewards 920167-920170 (9 rewards, e.g.
  3839201706 = Keystone item 47759); an activation-only change to stock Font door
  35650.

All those ids are free in this DB and all 28 referenced item ids exist
(47748-47762, 110231..., 119688/119691/119706/119727, ...); the reward tables exist
in our schema. **But it is not importable as-is:**

* the rows are `enabled=0` staging on a different server; `actual-release` says
  they were activated there with 30 enable flags and `native_gameplay_acceptance:
  false` (never gameplay-accepted).
* it requires companion native C++ this tree does not have
  (`fire_native_inventory_fence.cpp`, `zone/fungal_item_source_impl.inc`, the
  fungal item-custody / operation tables and `task_client_state.cpp` hooks; see
  the `FUNGAL9-HAIL-R2-COVERAGE.json` source pins).
* there are **no quest/Lua scripts** in the repository for it. Its access tasks'
  `Create->activate...->death` and item-operation objectives depend on that missing
  source; the 3 access task item drops exist in stock loot, but the construct
  activation/click mechanics do not.
* the other migration, `migrations/underfoot/fungal`, is DDL only
  (`rof2_fungal_item_operations` and friends, status
  `ACTUAL_FUNGAL9_HAIL_R2_CODE_INSTALLED_MISSIONS_DISABLED`, no task content).

### 4.2 Search coverage (all negative for Tier 8/9 task content)

* DB: tasks titles (whole table), task_activities zones, dynamic_zone_templates,
  npc_types 407285, task id 407285, rule values.
* `Release-NMS-Server` (source, docs, sql, inc): only the Tier 6/7 v559/v560 content,
  the tier67 port doc, and achievement names (`The Silent Schism Time Trial`, etc.).
* `Release-NMS-Quests`: no giver scripts (before this pass), no tier 8/9 module.
* `Release-NMS-Deploy`, `eqemu_docs`, `agents`, `tmp`, `Temp`: no Underfoot Tier 8/9
  plan or dump.
* `reference`: only Underfoot rank-1 spell merchant lists (`original_mission` names
  for all 11 missions - they confirm the mission names) and the two artifacts above.
* git history: `git log -S 'Silent Schism'` = only old achievement docs;
  `-S 920170` / `-S Gotonur` = nothing; no prior Tier 8 content commit.
* `Release-NMS-Server/database/release-peq.zip` (2026-12-14 snapshot, one 500 MB
  `release-peq-1214.sql`): a full stream scan for the mission/access-task names and
  for 920166-920170 found only achievement-criteria text (e.g. 1700001, 1748102,
  1748402, 1748702, 1748902 component names for all 18 access tasks and the 5
  missions), achievement rows and stock NPC rows (Gotonur 490061). There are zero
  `tasks` rows for any of them and zero occurrences of 920170. It corroborates the
  names (including `Brell's Will Be Done`, `Seeds for the Waterstalkers`,
  `Replenishing the Ranks`, `Searching for a Cure`, `The Trouble with Lichen`, ...)
  but carries no Tier 8/9 mission content. The achievement criteria show further
  partisan-chain tasks (e.g. Replenishing the Ranks, Seeds for the Waterstalkers,
  Searching for a Cure, The Trouble with Lichen) that are also absent and would be
  needed for the full Partisan of ... achievements.
* the other archives (nsqemu source tarball, perl, libuv docs) hold no Underfoot
  quest material.

## 5. Safe subset delivered in this pass

No mission was fabricated. Only existing, guide-verified NPCs receive an
acknowledgement so the v559 Tier 8 zones no longer dead-end on silent givers, and
the Gatekeeper's post-Tier-6/7 line no longer implies the higher trials exist.

* **NEW** `Release-NMS-Quests/lua_modules/rof2_underfoot_tier89.lua` - data table of
  the nine guide givers (npc id -> one line) and `say(e)`: `e.self:Say(line)` for
  the mapped id. It offers no task, changes no state, and is only loaded by the
  nine wrappers below. Replace/delete these when the real Tier 8/9 port lands.
* **NEW** nine wrappers, each `local m=require('rof2_underfoot_tier89'); function
  event_say(e) m.say(e) end` (two lines):
  `shiningcity/484102.lua` (Dvalger), `shiningcity/484053.lua` (Schelly),
  `fungalforest/481071.lua` (Adeenas), `fungalforest/481093.lua` (Deagus),
  `fungalforest/481120.lua` (Orgus), `lichencreep/487046.lua` (Gweddon),
  `lichencreep/487053.lua` (Biddlebokk), `brellstemple/490061.lua` (Gotonur),
  `stonesnake/489007.lua` (Gihbra).
* **EDIT** `Release-NMS-Quests/lua_modules/rof2_underfoot_tier67.lua` gatekeeper
  mask==63 branch only: now names the four Tier 8 zones and says their trials are
  not restored. No logic change; all other branches/tests untouched.
* **NEW** this document.

Not changed: no SQL, no `.inc`, no `database_update_manifest_custom.cpp`, no
`version.h`, no runtime tree, no `questprobe`, no server restart. v565 is not used.

Tests run: luajit syntax check on every new/changed `.lua` (see section 7); diff
readback; read-only DB evidence queries. No live test (owed; the lead handles
migration/live testing).

## 6. Remaining missing Tier 8/9 content (exact enumeration)

**Never allocated in DB (tasks):** all five mission tasks - `The Silent Schism`,
`The Fungal Bloom`, `Bonfire of the Adherents`, `Fire In The Hole`, `Kill the
Hatchlings`; and all 18 access tasks - `Is it Contagious?`, `Where Did It Come
From?`, `Sifting for Clues`, `The Scrying Game`, `Gathering of Essentials`, `Fate
of the Telmira`, `Salvation of Spores`, `The Grand Experiment`, `The Experiment
Begins`, `What Could Go Wrong?`, `The Laws of Physics`, `This Magic Moment`, `Give
My Creation... Life!`, `Into the Fire`, `Uncover the Truth`, `Autochthonous
Support`, `The Arms of Brell`, `Brell's Will Be Done`.

### 6.1 Guide walkthrough NPCs - present vs not found

A name search of `npc_types` for the guide walkthrough names (not the nine givers,
which are listed in 2.3) finds most of the fixed quest NPCs already present in
stock PEQ: e.g. 489042 #Adins_Tarbrew, 489022 #Aremaas_the_Mouth, 484020
#Assistant_Huanir, 484387 #Assistant_Jergis, 481118 #Autoros, 484379
#Bookkeeper_Blanch, 484059 #Chamberlain_Scrimble, 484121 #Cleaner_Bot, 481115
#Eulyris, 481109 #Excrug_Shrivstem, 484110 #Falrorn_Borlakio, 489029
#Fibros_Geripon, 489041 #Leathereyes, 484263 #Lindwiss_Solvolysis, 487041
#Mephit_Shaman, 484028 #Secretary_Kilkin, 483055 #Talbot_Roaringhead, 484344
#Wimzig_Manasieve, 491075 a_bellikos_deceiver, 491230 The_Keymaster.

Not found under the searched spellings: Ugen Proudhammer, Vardnek Tinkerhammer,
Fnarda Scaldpot, Derv Mugglepocket, Bvard the Heretic, Rikkirin, Sigorus the
Veilcaster, Fiddy Stavepockets, Norket the Disgruntled, Duerg Rockpiker, Neerda
Stoneguard, Zwurek, Protector of Clay, Protector of Purity, Vaelani, Sidara the
Beguiler, The Gorgax. These are encounter/instance actors; a port would add them
(or they exist under a different spelling to be checked against live data). The
local `fire170` rows already provide 25 such actors (490900-490924: an ancient
gigyn colossus, a timeworn channeler, a cunning fiend, Protector of Purity/Clay,
the five constructs, The Keymaster, The Vault Guardian, Gotonur instance copy,
Destructive Golem, optional ambient sets, and the three construct-trigger NPCs
Corporeal Construct / Incorporeal Construct / Twisted Homunculus).

**Other absent DB content:** 5 Tier 8/9 mission `dynamic_zone_templates`; zone
rows for `shiningcity` v1 and `stonesnake` v1; every mission spawn/NPC copy, door,
loot drop and reward set for the four Tier 8 encounters and Volska's Husk; the
attendance CHECK extension for the new mission task ids; any Tier 8 attendance
bits / masks.

**Absent scripts:** the real encounters, access-task handins (18 tasks), and the
guide-triggered wave controllers for all four Tier 8 zones + Volska's Husk; only
the nine acknowledgement wrappers above exist.

**Absent C++ support:** 11-mission `Missions` array + 5-deep prerequisites,
separate Tier67/Tier8 masks, Tier 9 (489/491) gate, Lua mask getter, shared-task
access classifications.

**Not verified:** guide walkthrough details beyond first hails (e.g. the 404 page
for `Brell's Will Be Done`), live `Achievements` mapping (`Appease The Gatekeeper`
1700008/1700009 exist in the enabled-nocriteria CSV only), and any of the above
under a running zone.

## 7. Reproduction commands

```powershell
python dbq.py "SELECT id, type, title FROM tasks WHERE id BETWEEN 920000 AND 921000 ORDER BY id"
python dbq.py "SELECT COUNT(*) FROM tasks WHERE id BETWEEN 920166 AND 920174"
python dbq.py "SELECT a.taskid, t.title FROM task_activities a JOIN tasks t ON t.id=a.taskid WHERE a.zones IN ('481','484','487','489','490')"
python dbq.py "SELECT id,zone_id,zone_version,name FROM dynamic_zone_templates WHERE zone_id IN (481,484,487,489,490)"
python dbq.py "SELECT id,zoneidnumber,short_name,version FROM zone WHERE zoneidnumber BETWEEN 481 AND 490 ORDER BY zoneidnumber,version"
python dbq.py "SELECT s2.id,s2.zone,s2.version,s2.x,s2.y,s2.z,se.npcID FROM spawn2 s2 JOIN spawnentry se ON se.spawngroupID=s2.spawngroupID WHERE se.npcID IN (480002,484102,484053,481071,481093,481120,487046,487053,489007,490061) ORDER BY se.npcID,s2.version,s2.id"
python dbq.py "SHOW CREATE TABLE underfoot_tier67_attendance"
python dbq.py "SELECT ruleset_id,rule_name,rule_value FROM rule_values WHERE rule_name LIKE 'Underfoot:%'"
```

Guide pages used:

* https://everquestnexus.com/eq1/expansions/underfoot/progression/group
* .../missions/the-silent-schism, .../the-fungal-bloom, .../bonfire-of-the-adherents,
  .../fire-in-the-hole, .../kill-the-hatchlings
* .../tasks/is-it-contagious, where-did-it-come-from, sifting-for-clues,
  the-scrying-game, gathering-of-essentials, fate-of-the-telmira,
  salvation-of-spores, the-grand-experiment, the-experiment-begins,
  what-could-go-wrong, into-the-fire, uncover-the-truth, autochthonous-support,
  the-arms-of-brell (brells-will-be-done = 404)
* https://www.raspersrealm.com/Everquest/Underfoot/miscGroupProg.html

Local artifact paths:

* `reference/external-eqemu-database/repo/migrations/underfoot/fire170/release/target-rows.json`
* `reference/external-eqemu-database/repo/migrations/underfoot/fire170/actual-release/RELEASE-STATE.json`
* `reference/external-eqemu-database/repo/migrations/underfoot/fire170/actual-release/CONTENT-ACTUAL.json`
* `reference/external-eqemu-database/repo/migrations/underfoot/fungal/actual-disabled-installation/FUNGAL9-HAIL-R2-COVERAGE.json`

