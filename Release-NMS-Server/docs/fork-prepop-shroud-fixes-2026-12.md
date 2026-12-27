# Russianranger fork pre-PoP and custom-shroud mission fixes (December 2026)

Follow-up to [fork-quest-fixes-2026-12.md](fork-quest-fixes-2026-12.md). That pass covered the
non-Underfoot quest fixes in LDoN, DoN, DoDH, The Serpent's Spine and Secrets of Faydwer. This pass
brings in the fork's fixes for our custom prop-shroud missions and the December 14-19 quest fixes
for the expansions before Planes of Power (Classic, Kunark, Velious, Luclin), including the shared
modules and scripts they depend on.

Source: [Russianranger/Triptych-Triumvirate](https://github.com/Russianranger/Triptych-Triumvirate),
fork tip `d3b4e7162` (2026-12-26); F-numbers and fork commit SHAs are that history's. Ported as
57 commits over `00a894047..fork-port-prepop`: 222 files (+617/-780), script/plugin only. No
C++, SQL or database migration is part of this pass, and no fix here depends on Voidforged content.

## Custom shroud missions

Our custom prop-shroud missions are the eight spirit-shroud encounters: cake (Rivervale), keg
(Kaladima), golem (Beholder), boat (Ocean of Tears), moorwalker (Moors), ghost (Skyshrine),
armour (Soldungb) and the Derelict Space Station (Netherbian, Old Man McKenzie).

| Fix | Fork commit | Change |
|-----|-------------|--------|
| F32 | `6ca770fce` | `beholder/#Pottery_Trial_Controller.lua`: `dress_golem` called `e.self:CastSpell` with no `e` in scope. The toughen/grow casts errored from stage 2 on and `to_stage2` aborted before `spawn_stage2`, so the Pottery Trial could not be won. Cast through `eq.get_owner()`. |
| F104, F101 | `2f8c72c58`, `f82c029e8` | `soldungb/player.pl`: Defending the Lair's dragon abilities read `$message`, which EVENT_SAY does not export, so no spoken ability fired (`lc($text)`). EVENT_TARGET_CHANGE also dereferenced a cleared target for level >80 non-GM players; check the target first. |
| F111 | `b698c165c` | `kaladima/a_wedding_guest.lua`: guests sent their checkpoint/objector signals from `event_spell_effect`, which the server dispatches to the spell's own script, never to an NPC's. Use `event_cast_on` and `e.spell:ID()`. Keg Blast (Gale Force 8328) is an instant stun with no buff for the controller's poll, so without this the seven objectors were never counted and the keg wedding could not be won. Fork-documented caveat: `event_cast_on` precedes immunity/resist, so attempted resisted casts count. |
| F15 | `ab2d27361` | `oot/player.pl` (the Boat Lesson mission's dock emote): `quest::zone_emote` is not exported in Perl; use `quest::ze`. Only this file's hunk is part of the shroud fix; the rest of F15's pre-PoP files are covered below. |
| F23 | `be70eec43` | Already in the first pass (`e53def567`): `moors/player.lua` + Moors tasks now signal the King of the Monsters controller with `eq.signal`. |
| F44 | `41d5d5a95`, `b12cf0b3a` | Already in the server pass (`ceff0c5cc`): `common/shroud/aa_preview.h` rejects an ability with no ranks. |

Verified against the fork's post-base shroud-API file set: it is identical to ours (21 files), no
shroud mission, controller, guest or safety-net clause was added or deleted, and main already
matches the fork for the unchanged controllers. The eighth mission (Netherbian) is unchanged by
the fork and present here. Not ported: the fork's `zone/shroud.cpp` POSIX/ARM64 compile fix
(`9a5b7f88f`); our VS2022 build compiles the existing `_WIN32 && _MSC_VER` SEH path, so it has no
runtime effect on this server.

Live DB read-only check (engine 9332, bots 0, custom 620): all eight `spirit_shroud_templates`
are enabled with their `mission:*` keys, shrouds 500-506 exist, all eight controller rows are
present in the right zone/version, tasks 800004-800007 exist and every referenced spell exists
(including 8328 with effect 21 and duration 0). No SQL or migration is needed. Six missions have
pre-existing duplicate `zone` rows for the same zoneidnumber/version; that is not from these fixes.

## Pre-PoP quest fixes (Classic, Kunark, Velious, Luclin)

All fork post-base script fixes in zones of expansions 0-3 are ported, together with the shared
scripts they need. F-numbers in this pass (some also appear in the first pass or are partial):

F03, F04, F12, F13, F14, F15, F22, F23, F32, F34, F36, F37, F39, F42, F45, F46, F50, F54, F55, F57,
F58, F59, F61, F62, F65, F66 (partial), F67, F70, F75, F78, F79, F80, F81, F83, F84, F85, F88, F89,
F90, F91, F93, F96, F99, F100, F101, F102, F103, F104, F107, F109, F110, F111, F113, F118, F122,
F124 (partial), F125 (partial), F129, F134, F136.

Highlights and decisions:

- **F99 Khati Sha**: the 15 legacy `acrylia/` scripts are deleted and the encounter's final script
  is taken, so only the encounter runs the trial; jammers skip themselves and failure clears every
  survivor. The fork parked pristine legacy copies under `.disabled/acrylia_legacy/`; they are
  deleted here. F30/F34/F36/F50/F75 changes that targeted those deleted scripts are superseded by
  F99 (F34's Burningwood files, F36's other scripts, F50's East Wastes files and F75's
  North Karana/Swamp of No Hope files are included normally).
- **F124/F70 Nights of the Dead**: `kithicor/#Void_Defense_Controller.pl` takes the second-pass
  participant credit, idle reset and commander timeout logic, merged with the spawn z values from
  our v608/v610 floor pass. `gfaydark/1500200076-78.pl` gain the "spawn the Elder only if none is
  up" guard while keeping our relocated safe-point coordinates and task ids. The Kithicor void NPCs
  and `Elder_Ritualist_Longshadow.pl` take the fork's final scripts. `gfaydark/Skinwalker.pl` and
  the look-alike spawn coordinates stay ours: our v608 relocation moved them from the off-map east
  pocket to the safe point, which the fork does not have. `global/spells/122100.pl` is not taken;
  the fork notes it covers only an older shovel spell, and the release shovel casts 44026 whose
  script already uses the live ids.
- **F125 class checks**: the seven non-epic pre-PoP files are taken (Cazic-Thule's sickly mosquito,
  Droga's bloated drogan spiders v0/v1, Larn Brugal, Anson McBale, Shakey Scarecrow, Sirens'
  twitching swordfish). The six epic loot/trigger files we deliberately made class-agnostic
  (`dreadlands/player.lua`, `iceclad/player.lua`, `mischiefplane/player.lua`,
  `scarlet/player.lua`, `sebilis/encounters/berserkerepic_1_5.lua`,
  `westwastes/player.lua`) are left on our versions; restoring `HasClassID` there would undo
  every-class epics. SoF's `steamfontmts` files were already excluded in the first pass.
- **F66 string checks**: `feerrott/#druid_epic_trap.pl` and `neriakb/Morgalanth_Tal-Raeloen.pl`
  are taken. `lakeofillomen/Astral_Projection.pl` and `mistmoore/Black_Dire.pl` are left out:
  F66 re-applies Monk/Shaman epic 1.0 class gates there, which conflicts with our class-agnostic
  epics (the current Perl string comparisons are always true). `poknowledge/Yeril_Imsin.pl` is PoP
  and out of scope.
- **F52**: skipped (all nine pre-PoP files too). As recorded in the first pass, the premise does
  not hold on this server's perlbind; the changes are cosmetic text clean-up.
- **F13 progression**: the five pre-PoP Wayfarer magi get `prog.gate_travel(e.other, "GoD")`, and
  `lua_modules/nms_progression.lua` gains `gate_travel`, seasonal-aware progress reads matching
  `plugin::GetProgressFlag`, and lower-cased objective names. Merged onto our tree's Underfoot
  (`lord brekt`) and Post-Underfoot (`the first creation`) prereq gates, which are kept. The two
  GoD magi are out of scope.
- **F15 / F22 / F03 / F91 shared dependencies**: F15 brings the pre-PoP scripts plus
  `Release-NMS-Plugins/spawn_utils.pl` (`FaceBestHeading` uses `GMMove` instead of the missing
  `SendPosition`) and the Bazaar's `Morvain_the_Diminisher.pl` (one unaugmented item, server-like
  lore and augment checks, base item returned attuned). PoP's `poknowledge/Tratlan_Jowyr.pl` is
  left out. F22 is the one-line Easter-egg `DeleteItemInInventory` arity fix in
  `global/global_player.pl`, applied to our diverged file. F03 adds the missing
  `lua_modules/translocators.lua` required by the Butcherblock translocators. F91 takes
  `lua_modules/nms_fabled_toolkit.lua` with the Fabled Nagafen script.
- **F54/F42/F45/F12/F122 renames and moves**: `dreadlands/player.pl` becomes `player_v2.pl`;
  the 11 F122 scripts are renamed to the names the server looks NPCs up by; the obsolete names are
  deleted. F129's three scripts are pointed at items/NPCs that exist in our DB (11164, 118207,
  checked read-only: NPC 11164, NPC 118207 and item 2002610 exist).
- **F118**: hand-in order fixed in the pre-PoP scripts; `lfaydark/a_brownie_noble.lua` is merged to
  keep our class-agnostic epic hail check.

### Left out / deferred

| Item | Why |
|------|-----|
| F05 (Hemfar / Charm of Lore) | Still deferred as a bundle: needs the fork's data-bucket write-through and Perl `TrySetBucket`, the 20-step task 3666 SQL rewrite, the new charm scale script and deletion of `crescent/394227.pl`. See the first-pass doc. **Nightstalker6669/EQEmu develop is not a substitute**: at `73ab277b61c20d3e180264d8df7fbd6eeb4de2a6` (2026-12-26) its crescent Hemfar is the stock pre-Lore PEQ callback (its README explicitly excludes the Lore/Wanderlust plugin) and its mesa override calls `plugin::achievement_lore_offer_charm`/`handin`, which no file in that repo or its older achievements repo defines. It has no Charm of Lore items, state, task or scaling. |
| F52 | Premise refuted on this perlbind; harmless text clean-up. |
| F66 epic gates | `lakeofillomen/Astral_Projection.pl`, `mistmoore/Black_Dire.pl` re-apply class gates to Monk/Shaman epics; our tree keeps epics class-agnostic. |
| F125 epic gates | Six pre-PoP epic files would restore class gates our `eb26132fd`/`8b6bb1772` removed; kept ours. |
| F124 relocation | Our v608 safe-point relocation of `gfaydark/Skinwalker.pl` and the look-alike spawns is kept; the fork still uses the off-map east-pocket coordinates. |
| F14 Steppes module | `lua_modules/steppes_encounter_native.lua` is TSS content, outside the pre-PoP scope. |
| F03/F15/F23/F51/F38 first-pass or other-expansion parts | Already landed earlier or left for their expansions; Bazaar and Overthere pre-PoP parts are included. |
| 270c58c45 | Lost Lumpling/Spy Reports finale still deferred (needs the server task-finale model). |
| Other global/holiday/plugin fixes | F16, F31, F33, F41's global companions, F53, F63, F64, F69, F76, F108, F120, F132-F135 server/plugin parts, etc. and all post-PoP expansion fixes are not part of this pre-PoP pass. |
| ARM64 shroud.cpp | POSIX compile adaptation only; no effect on the Windows MSVC build. |

## Verification

- `perl -c` with the bundled Perl: **110/110** changed Perl scripts pass. LuaJIT load check:
  **97/97** changed Lua scripts pass. (Lua files use `loadfile` only; no runtime test.)
- Diff audit against fork and base: of the 239 fork-changed pre-PoP files, 198 match fork final,
  15 are the intentionally deleted F99 legacy scripts, 6 are intentional merges
  (`kithicor/#Void_Defense_Controller.pl`, `gfaydark/1500200076-78.pl`, `hateplaneb/player.lua`,
  `lfaydark/a_brownie_noble.lua`), and the remaining 20 are the documented exclusions
  (F52 9, F125 epic 6, F66 epic 2, Skinwalker 1, Morky 1, tutoriala Arias 1). Shared added/changed
  files are `lua_modules/nms_progression.lua`, `lua_modules/nms_fabled_toolkit.lua`,
  `lua_modules/translocators.lua` (new), `Release-NMS-Plugins/spawn_utils.pl`,
  `global/global_player.pl` and `bazaar/Morvain_the_Diminisher.pl`.
- No DB writes, no migrations (v614-v620 were already applied; live read-only at 9332/0/620), no
  server rebuild, no live sync, no restart, no probe. The scripts are committed in the staging
  tree only.
- **Deployment owed**: sync `Release-NMS-Quests/` and `Release-NMS-Plugins/` to
  `Release-NMS-Server/Build/bin/Release/quests/` and `quests/plugins/` (or boot from a clean
  copy), delete the 15 removed F99 legacy files from the runtime quests tree if using additive
  copying, then `#rq` in the touched zones or restart within the maintainer's window. F111 should
  be behaviour-checked on a real wedding attempt; F32 and F104/F101 in the Pottery Trial and
  Defending the Lair. No world server source changed, so no rebuild is required for this pass.
