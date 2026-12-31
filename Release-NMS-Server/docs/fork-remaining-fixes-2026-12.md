# Russianranger fork remaining quest, plugin and schema fixes (December 2026)

Second port pass from [Russianranger/Triptych-Triumvirate](https://github.com/Russianranger/Triptych-Triumvirate)
(fork tip `d3b4e7162`; F-numbers and fork commits are those in the fork's `FORK_FIXES.md`).
The earlier passes are recorded in [fork-server-fixes-2026-12.md](fork-server-fixes-2026-12.md),
[fork-quest-fixes-2026-12.md](fork-quest-fixes-2026-12.md) and
[fork-prepop-shroud-fixes-2026-12.md](fork-prepop-shroud-fixes-2026-12.md). This pass brings in the
remaining audited fixes from the fork, rebased per file onto local `main` because EQS has its own
customizations in the same zones and scripts. Credit for the original fixes and formulas belongs to
Russianranger and the Triptych-Triumvirate fork.

## Ported

### Gates of Discord

- **F08** — 27 Riwwi, Tacvi and Ikkinz arena scripts: parenthesized the client-only bounds after
  `IsClient()`, so pets/mercs cannot reach `CastToClient()` or wipe boss hate.
- **F09** — Riwwi `#Pixtt_Master_Hviqu.lua`: merged the duplicate `event_spawn` so the 40% HP
  event and the three `ModSkillDmgTaken` mods both run.
- **F41 residual** — Txevu `encounters/acm.lua`: signal handlers now set/stop `hatchlings` and
  `aoe`, the names the combat/timer half handles.
- **F60** — Inktu'Ta curse trigger compares the numeric wipe signal to `2`, so the reset runs.
- **F106** — Tacvi Living Phylactery passes the mob, not its numeric id, to `SpellFinished`.
- **F119** — Txevu Vrex Stonemaster uses the real `MT.SayEcho` message type.
- **F128** — Uqua Tqiv placeholders test `.valid` rather than a never-nil lookup wrapper.
- **F13 residual** — Natimbi `Magus_Releua.lua` and Abyssal `Magus_Pellen.lua` now enforce the
  GoD travel gate through `nms_progression.gate_travel`.
- **F94** — Abyssal `#De-van_Szostek.lua`: checks the empty bucket string, so the Tome of New
  Beginnings is awarded.
- **F118 residual** — Abyssal `#Alexsa_Whyte.pl`: tests the `SkinSampleTM` qglobal before the
  hand-in consumes the Tunat'Muram sample.
- **Qinimi physical slot loops (F36/F103/F39 residual)** — `lua_modules/qinimi_execution.lua` walks
  group slots 0-5 and raid slots 0-71 instead of `Count()-1`, so a gap leaves nobody behind;
  the trial `MoveGroup` loop in `qinimi/encounters/execution.lua` walks slots 0-5 the same way.

### Planes of Power

Ported F10, F14 (Soke, Tallon, Grandmaster), F15 (Tratlan), F23 (Erollisi Day tasks), F25 (hedge
trial reset), F27/F100 (Soke of Storms, Edmuund, Edmuund the Bold, Plane of War hand-in order),
F29 (PoN paladin globals), F36 (Hanging trial eject and zone emoter), F39 (Grenic's six-slot
reward), F41 (pit-add timer registration), F47/F86 (Torture and Flame tribunal signals), F48
(Drelg/Tallon/Vallon HP phases), F66 (Yeril Imsin timer compare), F70 (Dieffer, Illis), F74
(Edmund per-character buckets and hand-in), F81 (Roosevelt item ids without reverting the local
task removal), F87 (water-wing hunters in the live `potimeb/zone_status.lua`, not the retired
controller), F98 (Krepp/Dyrginal), F100 (Plane of War hand-in order), F101 (Xebuxoruk hint),
F109 (PoP dialogue names), F118 (Captain Ryglot), and F122 renames for
`poair/#Lossenmachar.pl` and `ponightmare/Untel-Dak.lua`.

### The Serpent's Spine, Secrets of Faydwer, pre-PoP and global

Ported F14 (Steppes shared-task member count shim), F16 (arcade Lua), F33/F108 (St. Nicholas),
F35 (`group_utility.pl` MovePCInstance), F36 (Bazaar Gliblixl timers), F41 (four
CompanionOfNecessity timer names), F53 (The Warden spawn loop), F63/F64 (Halloween scripts),
F66/F118 (Astral Projection level check before hand-in, keeping class-agnostic epics), F69
(`npc_ext.lua` RandomRoam), F76 (achievement spell handlers check `IsNPC()` before `CastToNPC`),
F79 (Keeper of Knowledge and South Ro Bratoq coin hand-ins), F109 (PoP/TBS name strings where
not already applied), F118 (Purveyor of Glamour checks Triune before consuming the item), F120
(group HP/Brotherhood charms read slots 0-5 with `.valid`), F125 (11 missed Freeport/Chardok
quests and four global weapon charms; Brotherhood uses the fork's final multiclass count).

### Omens of War, The Buried Sea and Seeds of Destruction

Ported F14 (Keldovan `eq.set_timer`; OMM removes the unbound `DeathNotification` and resolves
pet/bot owners), F28 (13 TBS saylink task givers), F34/F121/F114 (six Sol Teris encounters),
F73 (Katta Castrum Archarcanist Kirstmycl), F109 (Korshawn name strings), F114 (Atiiki and
Zhisza case-insensitive says), F118 (Caller Donivin checks the Girplan spawn before hand-in), and
F125 (10 multiclass OoW/TBS vendors and priests). F73's portal-key source remains an owner
decision at that point: the 246xxx `#Chaotic_Manifestation` NPCs spawn only in `takd`, not
`kattacastrum`. It is supplied separately by custom migration v639 below.

### Level 80 to 85 content and armor (F141-F153)

Ported the fork's level 80-85 content batch as guarded custom migrations v630-v637. The
three recipe fixes add exactly **14,236** new or rewired recipes:

- **v630 (F141)** - 889 Underfoot class armor recipes (49 templates, 784 pieces, 56 wrist
  swaps).
- **v631 (F142)** - 5,184 Seeds of Destruction armor recipes (group and raid tiers, wrist and
  essence swaps, vortex reversions).
- **v632 (F150)** - 8,163 imported recipes receive containers (12,084 container entries), and
  55 duplicate recipes that blocked working ones are switched off. This local database has
  19,697 enabled recipes without containers rather than the fork's 19,701 because local v578
  already gave containers to four recipes (931776, 931777, 932874, 935705); the target query
  still selects exactly 8,163 no-container rows plus the 55 blockers, so 889 + 5,184 + 8,163 =
  14,236. The correctness half, F152 (`GetCombineItemID`), was already local.
- **v633 (F143)** - armor essences on 63 live named monsters and one clay material per Underfoot
  zone as global loot. The fork list has 96 rows; 33 of those NPC ids do not exist locally and
  are left for a later content review.
- **v634 (F145)** - Seeds of Destruction raid chest loot: 26 lootdrops, 267 entries and 89
  links across the 20 normal/hard chests. The fork's F145 lootdrop block collided with local
  v627's `1710003001` Tipt key-room drop, so the incoming block is renumbered to
  `1711003000..1711003901` consistently in the SQL and its verification/rollback.
- **v635 (F147)** - 74 merchant rows sell 63 Rank I spells and tomes that had no source.
- **v636 (F151)** - 82 missing crafting ingredients get sources: 52 merchant rows, 23 research
  papers and 7 hides in global loot.
- **v637 (F153)** - swarm pet definitions, 3 familiars, 144 appearance/stat updates, 7 NPC spell
  lists, plus the five `global/a_*_ward.lua` and `an_elemental_horde.lua` scripts.
- **F149** - `brellsrest/480104.pl`: Holdegar Bairdun turns Underfoot Trade-In Gems into Rank II
  scrolls and tomes.
- **F155 / v638** - already satisfied by local v628, which switches off the same 23 unused task
  copies. v638 is intentionally unused so the next migration is v639.
- F146, F148 and F152 were already in local main. F144 (Underfoot raid chests) remains skipped
  because v602 retired the custom raid chain and the 19 target chests have no spawns.

### Katta Castrum portal keys and Bazaar mercenary liaison

- **v639 (F73 follow-up)** - 10 no-loot `#Chaotic_Manifestation` copies (NPC 416900-416909),
  spawn group 416900 and 27 spawn2 points 416900-416926 in Kattacastrum version 0, one at each
  abs(x)_abs(y) ziggurat pair in `kattacastrum/#Chaotic_Manifestation.pl`. Every one of the 29
  portal keys required by tasks 600221-600223 is now obtainable; the existing 246xxx Takish-Hiz
  NPCs and their `takd` spawns are untouched. Coordinates are reconstructed from the map and
  the original signed locations; the Wand of Portal Stabilization (32895) is still given for
  task 3, but this implementation awards keys on killing the manifestations rather than through
  a wand click/proximity ambush. The key table and the Katta portal work originate in the
  Russianranger fork's F73.
- **v640 (F159)** - Mercenary Captain Merrick (NPC 1700000100) in the Bazaar at (100, -816,
  3.13), with his own list 1700000100 containing the 40 Apprentice and Journeyman mercenaries
  (proficiency 1 and 2) copied from the human Plane of Knowledge list. Master and Legendary
  stay in Plane of Knowledge and Crescent Reach. Adds 46 rows in total, guarded against an
  existing Bazaar class-71 liaison and against id collisions.

### Special bundles and schema

- **F06 + F139** — SoD Void loremaster reclaim uses the bound `GetFreeSpellBookSlot`, teaches
  only the character's own classes, trains combat abilities instead of scribing them, strikes
  misplaced entries, and includes the 25 missed Rank III spells.
- **F132** — SoD hard-mode bosses keep their original max HP in `sod_hard_base_hp`, so a wipe and
  re-pull no longer stacks another 50% (or 1.6x for Lord Brekt).
- **F20** — Bot pickpocket uses numeric `steal_skill`/`steal_chance` like the player path; latent
  while bots are off.
- **F05** — Hemfar and the Charm of Lore: enrolment and artifacts live in character buckets,
  receipt checks and distinct-artifact counting gate the one charm, `CHRMSerpentSeeker.lua` scales
  it from the ledger, the shadowing `394227.pl` ID script is removed, and task 3666 is reshaped
  for the 20-step loader by custom migration v629. The fork's Hemfar and task-SQL fixtures pass
  20/20 each. v629 is applied on live (custom version 629, 20 activity rows and the
  `nms_fork:charm_of_lore_tasks=grouped` marker present).
- **F154** — `DatabaseUpdate::ApplyForkSchemaFixes` runs the three guarded schema repairs the
  database release skips: create `merchantlist_temp` when missing; convert an empty old-layout
  `spell_buckets` to the current columns (leave rows in the old layout alone with a warning); and
  widen `npc_types.walkspeed` from an integer to `float`. It runs on the already-up-to-date path
  as well as after migrations, backs up before operator DDL, does not retry a lost-connection DDL,
  and fails closed. On the live database at the time of the port, `merchantlist_temp` already
  existed, while `spell_buckets` and `npc_types.walkspeed` were on the old layouts; the live
  database has since reached custom 640 and has the current `spell_buckets` columns and a
  floating-point `walkspeed`.

### Bots: code/tables parity, player side still off

- **F156** (`1479c5481`) — embedded bot-table bootstrap (`utils/sql/bot_tables_bootstrap.sql`,
  compiled into `common/database/fork_bot_tables.inc`), `DatabaseUpdate::CreateBotTables`,
  corrected bot migrations 9037-9039, the embedded `world.exe bots:enable` path with the rule
  saved last, and the stored-`false` guard in `world_boot` so bot tables no longer auto-enable
  themselves. `CheckDbUpdates` now returns bool and all three callers handle failure.
- **F158** (`fad233c21`) and **86e2b245a** — transactional bot saves and deletion, correct
  `bot_id`/`pets_index` deletes, autosave-interval reloads, bounded cooldown persistence, and
  `bot_persistence.h` plus its unit tests. Bot pet snapshots stay disabled by policy
  (`SavePetSnapshots=false`).
- **Live state:** `db_version` is 9332/9054/640, with **21 `bot%` tables** and their seed rows
  (`bot_spells_entries` 2,840, `bot_spell_casting_chances` 2,465, `bot_create_combinations` 16,
  `bot_command_settings` 101; `bot_data` empty). The tables were bootstrapped while the server
  was stopped with `world.exe bots:enable`, then `Bots:Enabled` was set back to `false` in
  ruleset `default` before starting. World booted without re-enabling it, so players still
  cannot use bot commands. Enabling later is the rule switch plus the usual restart, not
  another code port.

## Verification

- Full Release build (`rebuild_server.bat`) succeeds with the bot stack; `tests.exe` reports
  **134 tests, 100% correct**. The server was stopped for the build and restarted cleanly.
- All changed Lua files parse with the bundled LuaJIT and all changed Perl files pass the bundled
  `perl -c`; the Hemfar script and `CHRMSerpentSeeker.lua` are included.
- The fork's Hemfar behavior fixture and Charm of Lore task-SQL fixture each pass 20/20 checks.
- Scratch-database runs for v630-v637, v639 and v640 passed apply/check/idempotence/rollback, and
  the manifest checks returned their pending rows before apply (v630 861, v631 5,168, v632 8,218,
  v633 135, v634 46, v635 62, v636 82, v637 4, v639 1, v640 1). On the live database, v630-v640
  applied through `world.exe database:updates`; all ten checks now return 0 rows, and the F153
  pet check returns no rows (938 pets, 3 familiars, 7 Servant of Ro spell lists).

Live post-deploy counts: 6,073 new recipe rows (889 Underfoot + 5,184 Seeds) and 12,084 F150
container entries; 27 Katta ziggurat spawns; 10 Katta manifestation NPCs; 1 Bazaar liaison with
40 Apprentice/Journeyman entries; 21 bot tables with `bots_version=9054` and
`Bots:Enabled=false`; all processes (world, eqlaunch, loginserver, ucs, queryserv, zones) up.
- `git diff --check` clean for the ported files.
- The runtime quest tree is synced with the F149/F153 and Katta scripts. No live client behavior
  test was run; the Katta ziggurat signs/z are reconstructed and still need an in-game
  reachability check. Bot tables are present but bot commands remain disabled by the rule.

## Not ported / still open

- **F31 pet aggro** — gameplay decision; patch is ready but not applied.
- **F144** Underfoot raid chests (orphaned by v602), **F137** fork SQL runner (local numbered
  migrations remain the route), **F66/F125** epic and SoF class gates (local epics are deliberately
  class-agnostic), **F52** (refuted on this perlbind), **F56** (withdrawn by the fork).
- **Bot activation** — bot tables, commands, spell data and persistence are installed, but
  `Bots:Enabled` remains false. Turning bots on is a separate product decision.

## Adjustments and decisions

- **Attempted casts (F111):** `event_cast_on` is intentionally left unfiltered. It runs before
  the immunity and resist checks, so a resisted or invalid cast on the seven wedding objectors
  still counts and signals the controller. That matches live intent: the cast aggros the NPC
  even when the spell does not land.
- **Lua shadows Perl (580 same-name pairs):** a port-wide check of the 235 `.pl` files changed
  since 2026-12-26 found three shadowed by a winning `.lua`. `natimbi/player.pl` mirrors logic
  already in `natimbi/player.lua`; `nurga/a_sleeping_ogre.pl` had the F118 level gate, which
  was moved into the winning `a_sleeping_ogre.lua`; `stonebrunt/Cedric_Trallus.pl` already has
  its qglobal-before-hand-in ordering in the winning `Cedric_Trallus.lua`. The other 232 changed
  `.pl` files have no `.lua` twin. No other shadowed `.pl` fix from this pass was left
  ineffective, and the 580-pair tree was not otherwise swept because only the named pairs held
  losing-`.pl` logic that mattered.

## Credit

These fixes were written by Russianranger and the Triptych-Triumvirate fork:
https://github.com/Russianranger/Triptych-Triumvirate. EQS's changes are per-file rebases that
preserve the local Underfoot, housing, epic, multiclass and quest customizations.

## Kithicor / DoDH server pieces (2026-12-31)

The FORK_FIXES "DoDH scene modules" gap (`kithicor_poison_custody` table and `Zone:RequestDodhDesertingEnd` plus the
Kithicor progression and DoDH server runtime) is ported from nightstalker6669/EQEmu `b827c9ac3d`: v644 creates the runtime
tables and moves the native Kithicor tasks 920191–920196 to canonical; the trade writer, Lua bindings, task/reward hooks,
DoDH server hooks, 30 Kithicor/DoDH quest files and the `NMS_sod_utils.pl` native mappings are in the tree. See
[kithicor-dodh-port-2026-12.md](kithicor-dodh-port-2026-12.md) for decisions, verification and deployment
(v644 applied live 2026-12-31, binaries relinked, runtime synced, 35 zones up; in-game probe not run).

## Oceangreen / Field of Scale / Rathe slice parity (2026-12-31)

The remaining SoD slice gap (native Oceangreen, Field of Scale and Rathe quests/scripts, FoS food/transform/message-admission runtime,
FoS/Rathe Lua bindings, reward-quote/Chronobine/faction delivery, shared completion/popularity, and the merchant-language requirement
gate) is ported from nightstalker6669/EQEmu `b827c9ac3d` plus the ns-develop quest tree; v645 creates the five remaining runtime tables,
enables 36/36 slice tasks, turns on the three slice rules and repoints 14 criteria. The EQS `Custom:SoDMercTiers` bucket cap is
kept in place of upstream `FilterSodMercenaryOffers`, with native group chains mapped into the same theme flags. See
[sod-slices-parity-port-2026-12.md](sod-slices-parity-port-2026-12.md) for decisions, verification and deployment
(v645 applied live 2026-12-31, binaries relinked, runtime synced, 35 zones up; focused in-game probe passed, with deeper subsystem probes still listed there).
