# Russianranger fork server fixes (December 2026)

Server-side fixes ported from [Russianranger/Triptych-Triumvirate](https://github.com/Russianranger/Triptych-Triumvirate)
(fork tip `d3b4e7162`, December 26, 2026) onto EQS `main`. The fixes are listed as F01-F159 in the
fork's `FORK_FIXES.md`; F-numbers below are those entries. The fork shares only the 2026-11-30
snapshot with us, and its December work touches files our Underfoot rewrite, housing work and
epic unlocks also changed, so each change was rebased by hand on the local file. A merge was not
used: it would also bring the fork's own rules defaults and a TRASC content migration.

## Ported

| Fix | Fork commit(s) | Change |
|-----|----------------|--------|
| - | `c54e2c239`, `2b7b7929a`, `dcdd0b40a`, `112f0eae4` | `common/dbcore.cpp` / `.h`: shared-connection and strict-transaction safety. The owner's `MYSQL` storage is a member so a reconnect keeps the borrowed handle address stable; `SetMySQL` releases the unused own handle and resets borrower status; a borrowed connection is not reopened/closed by its borrower; a successful query after an owner reconnect restores the borrower state; a failed strict `COMMIT` now rolls back instead of leaving a live transaction; adds `TransactionStrictActive()`. Our `content_database` is blank, so world/zone/shared_memory borrow the main connection. |
| F140 | `0ade06790` | `zone/effects.cpp`: `Client::TrainDiscipline` only refuses Wizard/Enchanter/Magician/Necromancer base classes when multiclassing is off, so a multiclass character can learn a tome for one of its other classes. |
| F19 | `59446eafc`, `8277efdef` | `zone/client_packet.cpp`: augment Insert/Swap validates the socket with `CheckAugmentSocket` before removing the old augment - real socket (type 1-32), matching type or universal, visibility, and empty socket for Insert / filled socket for Swap - with distinct busy/empty messages. Replaces the always-true `IsAugmentSlotAvailable() != -1` test. |
| F152 | `08e4dfa7f` | `zone/tradeskills.cpp`: `GetCombineItemID` stops tier-normalising ids >= 3,000,000 (imported items) and ids in containers with 10+ slots; Enchanted/Legendary copies (base + 1M/2M) still resolve. |
| F38 | `c8ffb01ac`, `e1e761939` | `zone/npc.cpp` and three quest scripts: a wrong-coin hand-in restores the hand-in snapshot too, so the whole stack comes back; Borik Darkanvil, Baobob Miller and Chanda Miller wrote a comparison (`gold == 21`, `platinum == 3000`) in `check_turn_in` where an amount was meant, silently dropping the price. Gameplay change: 3,000 platinum / 21-15-5 gold are now charged. |
| F131 | `7d5547d4b` | `common/item_instance.cpp`: `EQ::ItemInstance::Initialize` starts a charm/scaling item at exp 10000 when `m_exp` is still 0, so a charm with no `EVENT_SCALE_CALC` script keeps its stats and click effect instead of scaling to zero. A charm script still sets its own exp on the next `Client::CalcItemScale` pass. |
| F17 | `718032adb` | `zone/attack.cpp`: removes the dead Speed of the Knight negation from `Client::CheckDoubleAttack`. AA 203 is effect 266 ExtraAttackChance, which only feeds the two-handed extra attack in `Client::DoAttackRounds`; the old rank lookup never matched (and indexed out of bounds if it had). Takes only the final removal, not the withdrawn `97858df26` attempt. |
| F18 | `e0b1b7e2a` | `zone/effects.cpp`: use the `is_detrimental_spell` local in the point-blank AE target cap (the bare `IsDetrimentalSpell` function name was always true). Latent while `Spells:PointBlankAOEMaxTargets` is 0. |
| F43 | `070a1f771` | `zone/lua_general.cpp`: the three `world_wide_add_ldon_win` Lua overloads are registered under the win name rather than the loss name. |
| F44 | `41d5d5a95`, `b12cf0b3a` | `common/shroud/aa_preview.h`: `SelectionAbilities` rejects a rankless ability with `invalid_argument` (both callers catch the exception), documenting the invariant in `PreviewRange`. |
| F157 | `1479c5481` | `zone/zone_save_state.cpp`: a zone-state save sets READ COMMITTED for its transaction (zone rows only, no gap locks) and retries up to 10 times within 10 seconds with a short random pause. A binlog_format=STATEMENT refusal (error 1665) falls back to the default isolation level. Our housing-service filter and loot-tape restore are kept. |

## Not ported in this pass

- **F154** (schema repairs for migrations 9282/9287 that the release version skips) is deferred. Our DB
  already has `merchantlist_temp`; `spell_buckets` still has the old layout (0 rows) while the code
  reads the new column names, and `npc_types.walkspeed` is `tinyint(2)`. There is no live symptom
  (Spells:EnableSpellBuckets is off, walkspeed values are whole numbers), so it waits for a guarded
  migration with a backup.
- **F137** (the fork's SQL data-fix runner) is not imported. Its SQL catalogue overlaps our Underfoot
  retirement and December content; our own numbered migrations remain the route for data.
- **F156/F158/F20** (bot tables, bot deletion, bot pickpocket types) are left until bots are enabled:
  `Bots:Enabled` is false, `bots_version` is 0 and no bot tables exist.
- **F125** (the multiclass class-check sweep) conflicts with our class-agnostic epic unlocks; not taken
  wholesale. **F92** edits the Underfoot raid files we retired in v602; the deletion is kept.
  **F144** targets old Underfoot chests that are orphaned after that retirement. **F138** is already
  satisfied by the current database.

## Verification

- Release build of `tests`, `world`, `zone` and `shared_memory` succeeds on VS2022 (Release), and
  `tests.exe` reports 132 tests, 100% correct.
- The fork's behaviour fixtures for the ported code pass when run locally with an MSVC shim and
  stand-ins for our added hand-in fields and inventory guard: hand-in 14 checks, augment 19,
  shroud 3, dbcore strict 48, charm scale 8, tomes 8, combine ids 8, zone save 11. The fixture
  suites for unported areas (persistence, schema fixes, bot tables, bot delete, quests, SQL) fail
  or need fork-only content, as expected.
- `git -c core.whitespace=cr-at-eol diff --check` is clean; each changed file keeps its line endings
  (the repo mixes LF and CRLF files) and all three changed Lua scripts parse with luajit.
- The port pass itself wrote no database rows, restarted no service and ran no client probe. F131 is
  a gameplay change: the database has 3,834 charm items, 3,817 of them with `scriptfileid = 0`, and
  about 2,832 with no matching charm-script file found under the quest tree. F17's AA data was
  checked with SELECT: all 16 Speed of the Knight ranks are effect 266.

## Live charm check (December 26, after the 22:42 deploy)

The deployed build (zone.exe 22:37, schema 9332/620) was checked as the tester (status-250 tester) in the
Bazaar with `#show stats`, `#summonitem 100085` (Tinmyn's Oil Can, charm file CHRMWealth3Squared with
no script) and a move into charm slot 0:

| state | Health | Mana max | End max | Mitigation AC |
|---|---:|---:|---:|---:|
| baseline, no charm | 3,768 | 3,441 | 3,018 | 8 |
| fresh 100085 after F131 | 4,457 | 4,229 | 3,947 | 48 |
| 100085 saved before F131 | 3,768 | 3,441 | 3,018 | 8 |

The last row exposed an interaction: the housing port's `eqemu.housing.legacy_scaling.v1` state
recorded the pre-fix initialisation value 0, and `LegacyScaling::Restore` applied it after
`Initialize` had set 10000. Commit `5808b008c` makes `Restore` keep the initialised scale for a
saved 0 (a script that wants 0 sets it again in `EVENT_SCALE_CALC`) and tells the legacy-state
comparisons in `LegacyScaling` and `InventoryProjection` that the pre-fix zero equals the
initialised 10000 until the next save rewrites the state. Reloading with a synthetic legacy-zero
state then gave HP 4,457 / AC 48, and the zone-in save wrote experience 10000.

The test items were removed (`#nukeitem 100085`, `#save`); the tester's inventory was back to its two
original items and no permanent database change was left.
