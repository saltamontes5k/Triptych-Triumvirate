# Russianranger fork quest fixes (December 2026)

Quest and plugin fixes ported from [Russianranger/Triptych-Triumvirate](https://github.com/Russianranger/Triptych-Triumvirate)
(fork tip `d3b4e7162`, December 26, 2026). The fork lists its fixes as F01-F159 in its own
`FORK_FIXES.md`; the F-numbers and fork commit SHAs below refer to that history. The fork shares the
2026-11-30 snapshot with us and has since rewritten many of the same files (especially Underfoot
and the multiclass class gates), so each change was rebased onto our current `main` rather than
merged.

Scope: the non-Underfoot quest/script fixes in LDoN, DoN, DoDH, The Serpent's Spine and Secrets of
Faydwer, plus the data fixes those quests need. No fix here depends on Voidforged content (checked
against a Voidforged content snapshot: zero Voidforged-only ids referenced by these changes). The
server-side port is described in [fork-server-fixes-2026-12.md](fork-server-fixes-2026-12.md).

A second pass adds the fork's custom-shroud-mission fixes and the pre-PoP (Classic, Kunark, Velious and Luclin)
quest fixes: see [fork-prepop-shroud-fixes-2026-12.md](fork-prepop-shroud-fixes-2026-12.md).

## Ported

### LDoN, DoN, DoDH

| Fix | Fork commit(s) | Local commit | Change |
|-----|----------------|--------------|--------|
| F24 | `3a23a9aee` | `d71ac6181` | `global/script_init.lua` loads `constants/instance_versions`, without which every DoN `script_init.lua` errored on nil `instance_version` before `eq.load_encounter`. |
| F49 | `b6c1ccd15` | `d71ac6181` | Stillmoon Ascent loads the Reflections of Silver encounter for instance version 2 (task 5504). |
| F95 | `3e75bfc41` | `d71ac6181` | Tirranun's Delve's A Goblin's Escort compares the `active` entity variables against `""` instead of truthiness, so the escort starts and foremen stop refusing. |
| F105 | `74f489e77` | `d71ac6181` | Throes of Contagion passes the mob, not its id, to `SpellFinished`; the failure timer now casts Poison Cloud and ends the task. |
| F51 | `c7e298112` | `139327f7c` | Braced `${target_name}'s` in the Guild Lobby zone controller, the Ascendant April Fools plugin and Llara the Mysterious; the unbraced form read as a Perl package variable and dropped the name. The Guild Lobby heckle is latent while `content_flags.april_fools` is off. |
| F112, F82, F77 | `1837c260e`, `9761ee929`, `8b2154490` | `dc065d736` | Corathus `player.pl`: compare the task id with `==` instead of assigning it (every later branch was unreachable), call `Say` on the captain/Izzik instead of undefined `$danika`, and set Izzik's three daily flags so his dailies gate correctly. |
| F116 | `b8d2696be` | `0f55faae9` | Illsalinc's Guardian of the Pit walks the client-list iterator (`for c in cl.entries`) instead of `ipairs` on it, so the hate pass completes and the two Shilgrave legionnaires spawn. |
| F41 | `f6b0175fb` | `2ac440948` | Drithnak the Exiled starts timer `aggro` under the name its handler and stop use. |
| F75 | `b34ac2d75` | `c8a97af2d` | Corathus `#Velog.pl` and the reprogrammed armored clockwork stop the timer names they actually set (`enrage_up`, `spark_spawn`). |
| F118 | `345fbd75f` | `7828dec1e` | Mire's Breath of Gwan hand-in checks level and Monk class before `check_handin` takes the item. |
| F125 | `351a636d7` | `3ff72063f` | Corathus `#Bellfast.lua` uses the real four research classes (Necromancer 11, Wizard 12, Magician 13, Enchanter 14) and picks a class the character owns; `rof2_dodh_demi_spirits.lua` picks its per-class weapon the same way via the new `lua_modules/multiclass.lua`. |
| F122 | `2de48ac6a` | `330b7c5e6` | Renamed the never-loaded Dreadspire script to the name the server looks up (`#Leavor_L-Eriat.lua`). The thirteen TSS renames are in the same commit. |

### The Serpent's Spine

| Fix | Fork commit(s) | Local commit | Change |
|-----|----------------|--------------|--------|
| F07 | `8623309a1` | `2c5aab5dc` | Frostcrypt and Ashengate aggro handlers use `NPCSpecialAttacks` (reset 0 keeps database abilities), drop the nonexistent `SetNextHPEvent` and `silence` calls. Supersedes our partial `6ea3a7e46`, which left `frostcrypt/600224.pl` and `ashengate/600206.pl` still erroring. |
| F23, F40 | `be70eec43`, `1b2b41bd0`, `126324fb7` | `e53def567` | Crescent Reach, Misty Thicket, Moors of Ykesha and Stonehive Lua scripts use client/`eq.*` calls instead of Perl's `quest.*` (nil in Lua); `event_cast` uses `e.spell:ID()`, door and zone events read the fields they actually receive, and spawn checks use `IsMobSpawnedByNpcTypeID`. |
| F125 | `351a636d7` | `a4b95154a` | Sixteen TSS scripts use `HasClassID` (Crescent giver class checks, Highpass Hold's rogue gate); Tenish and Kimem Saydel pick an armor class the character actually owns. The TSS subset needs no `multiclass.lua`. |
| F122 | `2de48ac6a` | `330b7c5e6` | Renamed ten Icefall givers, two Steppes scripts and Y'ssuria in Crescent Reach to the names the server looks up (existing code, comment only). Also deleted the stale backtick-named Drakkin scripts (below). |
| F122, F125 | `2de48ac6a`, `264e4936c`, `a9fc17804` | `0829099de` | The six Drakkin ancestors now run the full heritage scripts (dash names) instead of ProjectEQ stubs: check heritage, level, previous rank and the task pair before granting or taking trophies; Velosk carries his skull via `vergalid/999403.lua`. Shared checks live in new `plugins/drakkin_breath.pl`. The Drakkin breath ranks 1-13 remain quest-only (tasks 600500-600512); this adds no auto-grant. |
| F135 | `5f1d49703` | `99b565763` | New Toxxulia's player script reads the `*_tox` globals the zone sets; `toxxulia/The_Norrath_Spires.lua` gives 414092 the portal script. |
| F148 | `0ae0a3ddc` | `6ba3e9710` | New `ashengate/406000.pl`: Kalim`Kar the Gold trades a Glowing Obsidian Rune for the next Rank III spell of the named class. |
| F126 | `62b7d21fc` | `13298f986` | Grenrik the Addled takes the Jagged Ice Key through `check_handin`. |
| F71 | `6c1d08eab` | `eca4f9480` | Wraithguard Heimgul takes three marks and remembers payment per character, no expiry. |
| F72 | `050e61d0d` | `dcc95d31b` | Portal of War takes one of each fragment and refuses while active. |
| F79 | `67653eb90` | `20b53e246` | `#a_tired_farmer.pl` names the copper and item in the hand-in check (300pp is now charged). Relies on the server F38 fix in `fork-server-fixes-2026-12.md` for whole-stack returns on a wrong coin amount. |
| F80 | `5c6182471` | `6e66bb4d5` | `oceanoftears/Assistant_Jeyular.pl` tests the phylactery stage before `check_handin`. |
| F55 | `aadbf9891` | `6d0337cfa` | Initiate Dakkan uses `quest::ding()`. |
| F35 | `de2a07164` | `75690a8ef` | Mojax Hikspin's `spawn2` call gets the missing heading. |
| F61 | `ad0ef4988` | `533f06103` | Doran Vargnus hands over the randomly picked reward (`summonitem(ChooseRandom(...))`). |

### Secrets of Faydwer

| Fix | Fork commit(s) | Local commit | Change |
|-----|----------------|--------------|--------|
| F115 | `3b1710121`, `633dc6da8` | `cd43bb521` | Loping Plains AA rewards are paid from the new `lopingplains/player.lua` via `sof_loping_aa.lua` (once per character, with catch-up on hail); Vrald keeps task-delivered items through the hand-in. Paired with migration v619. |
| F127 | `f955563a6` | `4e9b3b96a` | Removed NPC `event_task_complete` handlers that never run (Loping Plains 443156/443157/443167, dragonscale/442097.lua). The three Loping Plains scripts keep our expedition zone guards. |
| F146 | `792442e16` | `a372867a8` | `sof_crystallos_raid.lua` maps the ice chest to 446262. The two chest scripts were already corrected in `dffe1a87b`; loot tables come from migration v620. |
| F34 | `35163fd0f` | `31c79fa23` | SoF subset: `Heal(n)` becomes `HealDamage(percent)` (Octa the Collector, Mechalossus, Gorgoth), `MoveTo` calls get their bool argument, and `sof_bloodmoon_raid.lua` passes four arguments to `Damage`. |
| F68, F97, F109 | `c67f9148e`, `28ad73ab0`, `7961b4247` | `a6276af99` | `SetTargetable(true)`; compare `provoked` entity variable with `""`; `#Findleznax_Grimblewimbus.lua` says the player's name instead of `$name`. |
| F26 | `4656a9bf6`, `27597c547`, `e18f8fbcf` | `a9e619829` | Mechanotus Mansion door script uses `e.self` and expects door id 120; clicky item scripts use `e.owner`; the Clockwork Key script moves to `script_8838.lua` guarded on item 36445 and the first click explains the lock. Requires v615 (door id) and v614 (item script ids, e.g. 88283). |

### Data migrations (v614-v620)

The fork applied its `utils/sql/fork/*.sql` files on every update check without version numbers.
Here they are normal guarded custom migrations (same SQL, adapted comments) with twin `.sql`
files under `utils/sql/`. `CUSTOM_BINARY_DATABASE_VERSION` is 620. Each check returns rows only
while its fix is still needed and empty afterwards; the statements change only release-shaped rows.

| Version | Fix | Fork commit(s) | What it changes |
|---------|-----|----------------|-----------------|
| 614 | F133 | `720f13c22`, `a3760422f` | Clear `scriptfileid` on items 37950-37953, 87185, 87292, 88283 when the release id is still set and `charmfile` is empty, so their item-id scripts load. Regenerate the item cache/shared memory afterwards. |
| 615 | F26 | `27597c547` | Move doors 152422 (mechanotus v0, OBJ_MANSION_DOOR) from doorid 300 to 120; skip if 120 is taken. Zones read doors at boot. |
| 616 | F123 | `c1556bbb4` | Set `npc_types.qglobal = 1` for 33 Perl-scripted NPCs whose `%qglobals` checks saw nothing. Includes 394227 Hemfar, 401052 Wraithguard Thentil and 416062 Kirstmycl. |
| 617 | Utenka (F23 follow-up) | `bf89a88ed` | Open task 600272 activity 0 and set both activities to zone 394 when the two-step shape matches. |
| 618 | F122, F125 | `264e4936c`, `a9fc17804` | Open the twelve Drakkin heritage trophy tasks 600260-600271 (activity 0 from self-required to -1) and set zones 404/401/394. |
| 619 | F115 | `633dc6da8` | Reshape task 302000 to the 20 activities the loader keeps: activity 19 becomes the delivery to Vrald 443155 and activity 20 is removed. |
| 620 | F146 | `792442e16` | Create loot tables 1710002000-1710002009 for the Crystallos raid chests, their loot drops and 78 official items plus Prismatic Faycite 37445 at 50%; repoint the ten chests from the clockwork tables (1520007901-1520007910). |

Guards and verification queries in all seven follow fork commit `28666f04a`. The fork's unnumbered
auto-apply runner (`fork_data_fixes.inc`) is not imported; `world database:updates` (or the next
boot) runs these through the normal custom manifest.

## Not ported in this pass

| Item | Files | Why |
|------|-------|-----|
| F05 (Hemfar) | `crescent/394227.pl`, `crescent/#Librarian_Hemfar.pl` | Deferred as a bundle: needs the fork's data-bucket write-through and Perl `TrySetBucket`, the 20-step task 3666 rewrite (SQL), the new charm scale script and the deletion of 394227.pl. Our two files are identical; do not take the delete alone. Also checked nightstalker6669/EQEmu develop (`73ab277b61c20d3e180264d8df7fbd6eeb4de2a6`, 2026-12-26): it has no Lore/Wanderlust plugin (its crescent Hemfar is the pre-Lore PEQ stub) and its mesa override calls missing `plugin::achievement_lore_*`, so it is not a substitute implementation. |
| F125 SoF | `steamfontmts/Godbin_Strumharp.lua`, `steamfontmts/player.lua` | Would restore class gates our `eb26132fd` deliberately removed for the epic unlocks. |
| F11 | `guildhall/player.pl` | Dead file while `player.lua` exists; `player.lua` also carries newer housing edits. |
| F52 | `corathus/#Duke_Rumith.pl`, `corathus/an_unstable_spark.pl` | The premise does not hold on this server's perlbind (boolean converters read bareword `false` as 0, like `0`); harmless text cleanup only. |
| 270c58c45 | Lost Lumpling/Spy Reports: `mansion/437167.lua`, `mechanotus/436000.lua`, `436003.lua`, `436218.lua`, `436726.lua`, `436729.lua`, `436735.lua`, `438070.lua`, `shipworkshop/439013.lua`, `439701.lua` | Deferred: needs the server task-finale model (`tasks.h`, `task_client_state.cpp`, `task_manager.cpp`, `tests/task_state_test.h`) and `sof_fortress.lua` helpers (`delivered`, `ensure_quest_drop`). Our task rows for 300034/300036 already match its validator. Its Morky/202405 Frostfell hunks are stale against our v608 (do not take them). `mechanotus/436735.lua` deliberately keeps our expedition guard and does not receive the `fort.delivered` call until this package lands. |
| Out-of-scope parts | Other files in the same fork commits | Fork commits touch more zones than the five expansions audited here: e.g. F23's bazaar/overthere/poknowledge scripts, F34's six non-SoF files, F41's other timer scripts, F55's iceclad script, F61's other reward scripts, F75's other timer files, F79's other 19 coin hand-ins, F80's `oot` copy, F109's 17 other NPCs, F118's other 26 hand-ins, F122's renames outside these zones, F125's other 60+ files, F127's `rage/374001.lua`. They remain unported. |
| Underfoot | F92, F138, F141-F155, F159, etc. | Audited separately; F92 edits files retired in v602 and F138 is already satisfied; F141+ content/recipes were out of this quest pass. |

## Verification

- All 72 Perl and 56 Lua changed/added scripts parse with the bundled Perl and LuaJIT.
- Migrations v614-v620 ran on a scratch copy of the affected tables (`eqs_fork_audit_migtest`,
  cloned from live `peq` on 2026-12-26): every check returned rows before and none after; each
  fix's verify query returned no rows; a second pass changed nothing. The live database was
  read-only checked (preconditions still present at custom version 613) and has not been
  modified by this pass. The next world database update applies v614-v620 with its normal backup;
  zone task/quest-global caches refresh on zone boot, and shared-memory item data must be
  regenerated after v614.
- `world` builds from this tree. No live-server or client test was run for the quest scripts.
