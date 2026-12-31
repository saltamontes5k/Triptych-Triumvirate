# DoDH / TSS / PoR parity plan (2026-12-31)

> **Status: implemented and deployed 2026-12-31** — see "Batch record" at the end. This plan records what
> "parity" means for Depths of Darkhollow, The Serpent's Spine and Prophecy of Ro, what was already scaffolded
> in the EQS tree, what this batch closed, and the ordered work that remains for PoR group theater and
> Deathknell/Tower.

## 1. How to read this plan

EQS and the upstream RoF2 restoration (the `nightstalker6669` server/quests and database repositories)
overlap three different ways per expansion:

1. **Native restoration content** — upstream re-authored the progression with owned instances, new task
   ids (mostly `9203xx`), new zone versions and new runtime tables. This is what "parity" means for the
   content that EQS has not imported yet.
2. **EQS-native substitutes** — EQS already built its own implementation of the same gameplay (for example
   the Ashengate admission/mark layer in `zone/tss_ashengate.h`, the older public-zone PoR task ids
   `3000-3017` / `303225-233`, or the Kithicor/DoDH lineage). These are not rewritten just because upstream
   has a file with the same name; they are kept unless a batch replaces them with a verified native route.
3. **Old public-zone content** — older EQS PoR content (and older DoDH/TSS task ids such as the `505xxx`
   DoDH missions) that duplicates a native route title-for-title. The v545 dedupe policy says duplicate
   *enabled* tasks must not coexist: the native route is adopted first, then the superseded legacy rows are
   disabled (history and completion rows are never deleted by a content migration).

A subsystem is only at parity when **all five** of these are true: the database schema and rows exist, the
C++ runtime consumes them, the quest layer drives them, the intended tasks/zones are enabled, and a live
probe has exercised the route (or the doc says exactly which part is static-only).

## 2. Reference inputs

- **Server/quests snapshot:** a local copy of the upstream `develop` tree, which
  contains the work of `b827c9ac3d` (Kithicor/DoDH), `5ae547238d` (PoR group theater), `324c2e4787`
  (Deathknell), `d63799cc14` (Tunare's Shrine) and `17edda9213` (Ashengate East/West). Ports are per-commit
  hunk rebases onto the EQS tree, never file replacements.
- **Database packs:** `nightstalker6669/EQEmu-Database` releases under `migrations/`: `darkhollow-progression`,
  `tss-vergalid`, `tss-ashengate-wings`, `por-group-theater`, `por-deathknell`, `por-deathknell-tower`,
  `por-tunare`. The packs are the source of truth for native ids, zones, templates, actors and loot.
- **Earlier EQS analyses:** `docs/upstream-content-port-plan.md` (Phase 3 PoR wiring, v550 staging),
  `docs/upstream-runtime-conflicts.md` (duplicate-catalog warning), `docs/kithicor-dodh-port-2026-12.md`,
  `docs/sod-slices-parity-port-2026-12.md`, and the v550 reference classification.

## 3. State before this batch

| Area | Database | Server / quests | Gap |
|---|---|---|---|
| **DoDH** | 36 native tasks (920223-245, 920251-255, 920270-284), 10 Dreadspire raids (920380-389 / DZ 920390-399), 18 `dodh_*` tables; legacy 505xxx DoDH tasks also live | 50+ `rof2_dodh_*` modules, 266 zone scripts, DoDH runtime headers | `dodh_level68/69/70_claims` missing (claims fail closed); 20 hard-variant ids + 920246-250 not shipped in any upstream DB pack |
| **TSS** | 920360-376 tasks, DZ 920364/365/375/376, zones 404/406 v20/v21, 4 `tss_ashengate_*` tables, catalog; v512-v521 | `tss_ashengate.h` EQS-native substitute + 4 Ashengate modules + Vergalid modules | five wing tasks live-disabled (block wings / East cycle); old Vergalid lever script; upstream 4 `tss_ashengate_*.inc` not ported (substitute stays) |
| **PoR** | 25 legacy public-zone tasks enabled (3000-3017, 3025-3027, 303225-233, 3379, 3398); v550 put 6 custody/scene tables live and 4 disabled shell tasks (920335-337, 920345) | only `rof2_por_progression.lua` + `por_helper.lua`; `por_chime_exchange.h`, `por_tunare_exchange.h`, `original_trade_custody.h` Tunare branch already present | whole owned-instance layer: group theater (zones 6300-6306, tasks 920300-310 + 920326-337), Deathknell (6307-6310, DZ 920340-343), Tunare (6311-6313, DZ 920350-352, tasks 920346-349), server trade/custody hooks, ~33 modules/zone scripts |

### 3.1 PoR legacy id map (all currently enabled unless noted)

| Legacy EQS id | Title | Native upstream equivalent | Disposition |
|---|---|---|---|
| 3000 | Saga Skins | 920303 | phase 2 |
| 3001 | Preparing Your New Skins | 920304 | phase 2 |
| 3002 | Become the Vessel | 920305 | phase 2 |
| 3010 / 3011 / 3012 | Skylance: The Library / Oubliette / Laboratory | 920300 / 920301 / 920302 | phase 2 |
| 3013 | Samples of Corruption | 920306 | phase 2 |
| 3014 | The Key to the Past | 920307 | phase 2 |
| 3015 | The Burning Prince | 920308 | phase 2 |
| 3016 | Message from the Past | 920309 | phase 2 |
| 3017 | The Chalice of Life | 920310 | phase 2 |
| 3025 / 3026 / 3027 / 3398 | Investigating the Elddar / Questioning the Priest / Key to Corruption / The Corruption of Ro | 920346 / 920347 / 920348 / 920349 | **disabled in v647** (Tunare batch) |
| 303225-303233 | nine Sverag trophy tasks | 920326-920334 (Sverag route) | phase 2 |
| 3379 | Entrance to Daosheen's Chamber | 920344 | phase 3 |
| 3028-3030, 3019-3024, 303220-303224 | Arcstone side quests / Steamworks | share catalogue actors, not 1:1 tasks | phase 2 review |

`920335` Saga Skin Translations, `920336` Ao's Chime, `920337` The Theater of Blood and `920345` Legendary
Berserker Bones remain disabled shells from v550; v550 also added their reward options. They become live
in phase 2/3 after the corresponding native route exists.

## 4. Cross-cutting rules

- **Adopt native ids, disable legacy ids.** New native scripts hard-code 9203xx ids and zone versions;
  rewriting them to older EQS ids would fork every script. Native rows are inserted, verified, and only then
  are superseded legacy rows disabled. Completed history is left alone.
- **Script shadowing is real.** A new `elddar/v0/378059.lua` shadows the older name/ID script for zone 378
  version 0, and new `v20+` directories take precedence over unversioned scripts. Therefore legacy tasks must
  be disabled in the same batch that installs shadowing scripts, or existing players on legacy tasks break.
- **No duplicate enabled titles.** After each batch, `nms_content_health_check.sql` plus the manifest check
  must show no two enabled tasks with the same title/zone route (the v545 rule).
- **Migration hygiene.** New custom versions use a *pending* check query (`SELECT 1 AS pending FROM DUAL
  WHERE ...`, `condition = "not_empty"`): it returns a row while work is outstanding. Each entry has a
  twin under `utils/sql/` and a rollback twin, plus health-check rows in `nms_content_health_check.sql`.
  Version-gate bumps need a rebuilt world/zone before applying. Re-grep `version.h`, the manifest max and
  live `db_version` immediately before reserving a version (parallel sessions have renumbered each other).
- **Server ports are hunks, not replacements.** Local `zone/kithicor_poison_trade.inc`, `corpse.cpp`,
  `lua_client.*`, `trading.cpp`, `zone_save_state.cpp` carry EQS adaptations and later DoDH work; extract the
  PoR/Tunare hunks from the upstream snapshot and adapt to the local file. Watch for missing includes
  (`por_chime_exchange.h` in the trade module, `por_tunare_custody.h` in corpse/lua/save-state).
- **Verification ladder.** (1) compile + `tests.exe`; (2) SQL dry-run/transaction rollback where possible and
  preimage queries; (3) apply; (4) DB assertions (tables/columns/checks, counts, enabled set, pending check
  empty); (5) runtime sync, server restart, no log errors; (6) in-game probe with fixtures and cleanup;
  (7) docs and commits. Some paths will remain static-only; say which.
- **Live discipline.** Deploy/restart/probe need explicit in-chat approval that turn; back up before applying;
  stop servers before relinking; sync `Release-NMS-Quests` -> runtime `quests/` (excluding `plugins/`) and
  `Release-NMS-Plugins` -> `quests/plugins/`; no pushes. The tester position/inventory/state must be restored
  and fixture rows removed after probing.

## 5. Phased roadmap

### Phase 0 / 1 — this batch (2026-12-31)

- **v646:** create `dodh_level69_claims`, `dodh_level68_claims`, `dodh_level70_claims` in the upstream shape
  (6 columns, PK `(character_id, route_id)`, class-list CHECKs, InnoDB/ascii) and enable the five wing tasks
  `920362, 920363, 920368, 920373, 920374`. The upstream DDL was checked; the local `ClaimDodhCursor` reads
  and writes exactly those six columns.
- **Vergalid lever:** replace the local `SetOpenState` toggle with the upstream lever logic (zone 404 v0 only,
  leaves 17396-17398, levers 17399-17400, validate DBID + disable timer, `ForceOpen`/`ForceClose`, 6 s
  guard). Local `Lua_Door` already binds the required methods, so this is quest-only.
- **Tunare chain (v647):** port the `d63799cc14` surface — `por_tunare_custody.h/.inc`, the Tunare hooks in
  `kithicor_poison_trade.inc` (with the shared PorChime exchange prerequisites it needs), `ClaimsTunareOffer`
  in `dodh_exchange.h`/`trading.cpp`, corpse loot/capture in `corpse.cpp`, `ReconcileTunareGive` in
  `lua_client.*`, corpse markers in `zone_save_state.cpp`; quest modules `rof2_por_tunare_*` + `rof2_por_takish`;
  zone scripts `elddar/v0`, `elddara/v20-22`, `innothuleb/v0`, `southro/player.lua`; DB pack `por-tunare`
  (tasks 920346-349, DZ 920350-352, zones 6311-6313, doors/NPCs/spawns/loot, recipe 304090000, achievement
  criteria 500990210, takish ground door); disable legacy 3025/3026/3027/3398.
- **Ashengate five:** the live rows were `enabled=0` while the manifest baseline inserts them enabled and
  upstream qualifications verified all five routes; v646 restores them and a health check asserts the set.

### Phase 2 — PoR group theater

Upstream source: `5ae547238d` + `por-group-theater` pack (with the chime/PorCustody part of `324c2e4787`).

- **DB:** zone copies 6300-6306 (Skylance v10-12, Ragea v10, Takishruins v10-11, Takishruinsa v10), ~40
  instance doors, ~150 spawn rows, DZ templates 920300-920309, tasks 920300-310 + 920326-337, catalogue
  NPCs/loot, Sverag controllers, skull route enable.
- **Server:** `por_group_admission.h`, scene-state consumer, PorChime trade section in
  `kithicor_poison_trade.inc` (overlaps the Tunare prerequisite, so most of this lands with phase 1),
  `zone_save_state`/`lua_client` scene hooks from `5ae547238d`.
- **Quests:** `rof2_por_{maelin,razorthorn,scene_state,skylance,sverag_trophies,takish,theater_muses,sullon}.lua`
  plus the zone scripts under `skylance/`, `takishruins/`, `takishruinsa/`, `theatera/`, `ragea/`, `relic/`,
  `rage/`, `devastation/`, `elddar/`, `northro/`, `arcstone/`, `freeportwest/`, `poknowledge/` and `player.lua`
  files. Legacy ids 3000-3017 and 303225-233 are disabled after verification; 920335-337 are evaluated here.
- **Exit criteria:** Skylance three owned missions + Saga skins + Ao's Chime/Theater of Blood; Sverag route;
  Takish/Root of Ro; no duplicate enabled titles; probe covers at least request/accept, one owned instance and
  one exchange.

### Phase 3 — Deathknell and Tower

Upstream source: `324c2e4787`, `por-deathknell`, `por-deathknell-tower`.

- **DB:** zone copies 6307-6310 (relic v20, ragea v20, takishruinsa v20, theatera v20), 4 owned raid
  templates 920340-343, requester tasks 920344/345, raid actors/loot, tower content, Daosheen/Suchun fixes.
- **Server:** `por_deathknell_custody.h`, `por_deathknell_shard.inc`, `por_deathknell_vertigo.h`,
  `por_deathknell_harp_loot.h`, Deathknell/tower hooks in the trade module + corpse/save-state.
- **Quests:** `rof2_por_{daosheen,deathknell,deathknell_contacts,porthio,suchun,suchun_layout}.lua`, the six
  `rof2_deathknell_*` tower modules, the `freeportwest`/`arcstone`/`devastation`/`relic`/`theatera` scripts.
- **Reconcile:** 3379 -> 920344 and any existing Deathknell raid tasks (the raid fight ids are existing PEQ
  task ids; map before enabling).
- **Exit criteria:** requester tasks, all four owned raids, tower progression, chest/guardian custody; probe
  request/entry/one boss; legacy counterparts disabled.

### Phase 4 — close-out and guards

- Retire any remaining superseded PoR legacy tasks; confirm no duplicate enabled titles.
- Multiclass validation for the class-masked reward options on 920335/920336 (v550 warning).
- Decide whether to replace the Ashengate EQS-native substitute with the upstream `tss_ashengate_*.inc` set
  (`17edda9213`) once the surrounding `zone_save_state`/`lua_client` hooks are worth porting; until then the
  substitute is documented and tested.
- Health-check rows for every new batch; keep `docs/upstream-content-port-plan.md` and
  `docs/upstream-runtime-conflicts.md` current; note DoDH hard variants + 920246-250 as upstream-pending
  (reserved in code, no published DB/quest content), not an import gap.

## 6. Verification and deployment checklist (per batch)

1. `git status` / current HEAD / parallel-session check; re-grep `CUSTOM_BINARY_DATABASE_VERSION`, manifest
   max and live `db_version`.
2. Build (`rebuild_server.bat`) with servers stopped; `Build/bin/Release/tests.exe`.
3. SQL sanity: DDL in temp tables where possible; DML dry-run inside a rolled-back transaction; preimages.
4. Backup: mysqldump to an out-of-tree backup directory + old binaries/runtime; world CLI backup.
5. `world.exe database:updates` -> expect `[NNN] [description] [ok]`; verify `db_version.custom_version`.
6. DB assertions and the manifest `.check` returns no pending row; run `nms_content_health_check.sql`
   v-lines.
7. Robocopy quests/plugins into the runtime tree; verify changed files exist there.
8. `start-servers.bat`; confirm world/eqlaunch/zones; scan logs for QuestErrors/SQL errors.
9. Run probe scenarios with fixtures, capture results, then cleanup probe and fixture state and restore the
   tester position/state; confirm no stray task/activity/DZ/item rows.
10. Commit (EQS only; no push) with area prefixes; update docs in the same batch.

## 7. Batch record (2026-12-31)

**Commits** (local repository only; nothing pushed): the DB migration commit (`v646`/`v647`, manifest,
gate to `647`, health-check rows, twins and rollbacks), the server commit (Tunare custody/exchange
hooks), the quests commit (Tunare modules/scripts, southro/innothule/takish wiring, Vergalid
lever), and the docs commit (this plan and the deployment record).

**Applied.** `world.exe database:updates` upgraded custom version 645 -> 647.
- v646: created `dodh_level68_claims`, `dodh_level69_claims`, `dodh_level70_claims`; enabled
  `920362`, `920363`, `920368`, `920373`, `920374`.
- v647: added tasks 920346-920349 (24 activities), DZ templates 920350-920352, zones 6311-6313
  (379 v20/v21/v22), 12 NPCs, 153 spawns, 6 doors, 6 loottables, 8 lootdrops, recipe 304090000,
  5 achievement criteria for 500990210, and the Takish door 16846 binding; disabled legacy
  3025/3026/3027/3398. The first update run skipped v647 because the pending-check SQL was
  missing its final closing parenthesis; the check was fixed, `custom_version` reset to 646,
  and v647 re-applied. Both manifest pending checks now return no rows; the 13 v646/v647
  health-check assertions all match their expected values (3/18/3/5 and 3/4/24/3/12/153/5/1/4).
- Build: `rebuild_server.bat` clean; `tests.exe` 134/134; world + eqlaunch + 35 zones up; no
  script/SQL errors in the logs; runtime quests/plugins synced and the new files verified in
  the runtime tree.

**Live probe results.**

| Check | Result |
|---|---|
| DoDH level 69 claim (Brother Hidden Path; archived 920228/920230/920232/920234) | PASS - item 77913 delivered; claim row route 1, class 8, spell 8030, positive serial |
| DoDH level 68 claim (archived 920236-920240) | PASS - item 77914 delivered; claim row route 2, class 8, spell 8031 |
| DoDH level 70 claim | not testable with the bard tester (no class-8 level-70 reward); DDL, columns and CHECKs verified separately |
| Ashengate 920362/920363 offers and accepts (Zhubis/Jenray) | PASS |
| Ashengate 920368 offer and accept (East cycle) | PASS |
| Ashengate 920373/920374 offers and accepts (East/West wing tasks) | PASS |
| Vergalid lever click sequence (41 -> 42 guard -> leaf -> 42 close -> 42 rapid -> leaf) | PASS - all expected clicks, GM flag dropped and restored; the probe cannot print leaf open state, so door state is not asserted by the probe |
| Tunare 920346 offer (Shalowen dialogue, raid-leader refusal) | PASS |
| Tunare owned entry (920346 -> 379 v20 instance 405, `a_priest_of_Ro` anchored, unassign) | PASS |
| Tunare public 920348 chain (4 woods -> Orgaf hand-in -> 120 s wait -> key -> reward chest) | chain completed: 920348 archived, `por_tunare_reward_chests` and `por_tunare_orgaf` rows present. The scenario expected all three chest items, but the chest lootdrop has `droplimit=1/mindrop=1` so only one (39135) dropped; the probe expectation was over-strict, not the content. |

**Cleanup.** The failed first 920348 attempt (adds killed the tester before the last two treants)
and the partial second attempt were cleaned up: shared tasks unassigned, the Elddar zone force-
repopped, fixture archive rows removed, and the tester character restored from the pre-deployment
backup (4 inventory rows, original zone/position, account invulnerability off, no corpse, no
shared task, no `por_tunare_*`/custody residue).

**Not live-probed / limits.** Full 920346 (owned chest, five priests, figurine combine, hand-in),
920347 (capped-damage dialogue fight and scroll) and 920349 (raid, Guardian, chalice exchange) were
not driven end to end; the owned entry (v20) and the 920348 public chain were. The level-70 claim and
multiclass claim branches remain untested; the Ashengate winged mission runs and expedition entry
were not exercised (offers/accepts only); Vergalid leaf state relies on the Doors log or a client,
not the probe. These are the first candidates for the next live-probe pass.
