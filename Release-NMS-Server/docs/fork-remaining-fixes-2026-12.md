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
decision: the 246xxx `#Chaotic_Manifestation` NPCs spawn only in `takd`, not `kattacastrum`.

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
  20/20 each. v629 is not applied to the live database yet; the next World update check runs it.
- **F154** — `DatabaseUpdate::ApplyForkSchemaFixes` runs the three guarded schema repairs the
  database release skips: create `merchantlist_temp` when missing; convert an empty old-layout
  `spell_buckets` to the current columns (leave rows in the old layout alone with a warning); and
  widen `npc_types.walkspeed` from an integer to `float`. It runs on the already-up-to-date path
  as well as after migrations, backs up before operator DDL, does not retry a lost-connection DDL,
  and fails closed. On the live database at the time of the port, `merchantlist_temp` already
  existed; `spell_buckets` and `npc_types.walkspeed` were still on the old layouts, so the next
  World boot (or `world.exe database:updates`) will repair those two.

## Verification

- Release build (`rebuild_server.bat`) succeeds; `tests.exe` reports 132 tests, 100% correct.
- All changed Lua files parse with the bundled LuaJIT and all changed Perl files pass the bundled
  `perl -c`; the Hemfar script and `CHRMSerpentSeeker.lua` are included.
- The fork's Hemfar behavior fixture and Charm of Lore task-SQL fixture each pass 20/20 checks.
- `git diff --check` clean for the ported files.
- The runtime quest tree has been synced with these files; a reload/zone restart is still needed.
  Migration v629 and the F154 schema repairs are not applied to the live database yet and will
  run on the next World update check. No live client/zone behavior test was run. The Katta
  portal-key source remains an owner decision; the parallel GoD batch was left to its own commit.

## Not ported / still open

- **F159 Bazaar mercenary liaison** — SQL-only feature, but placement and Apprentice/Journeyman
  tier list are a product decision.
- **F156/F158 bot table bootstrap and bot deletion**, and residual bot-persistence commit
  `86e2b245a` — deferred until bots are enabled.
- **F31 pet aggro** — gameplay decision; patch is ready but not applied.
- **F144** Underfoot raid chests (orphaned by v602), **F137** fork SQL runner (local numbered
  migrations remain the route), **F66/F125** epic and SoF class gates (local epics are deliberately
  class-agnostic), **F52** (refuted on this perlbind), **F56** (withdrawn by the fork).
- The 80–85 armor/recipe content batch (F141–F155) is still a separate follow-up pass.

## Credit

These fixes were written by Russianranger and the Triptych-Triumvirate fork:
https://github.com/Russianranger/Triptych-Triumvirate. EQS's changes are per-file rebases that
preserve the local Underfoot, housing, epic, multiclass and quest customizations.
