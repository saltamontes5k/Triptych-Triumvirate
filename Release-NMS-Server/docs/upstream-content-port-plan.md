# Upstream content port plan (nightstalker6669/EQEmu-Database)

Status: **approved plan** — Phases 0, 1, 2, 3, 5 are committed; Phase 4 is a **latent
import** (post-85 content staged dormant, no era change, no level-cap change).

Measured 2026-12-12 against the live `peq` DB (`db_version.custom_version = 544`,
`CUSTOM_BINARY_DATABASE_VERSION = 544`) and the upstream repo `main` @ `4ed48b87`
("Add the Void G PEQ release"). Every number below is a DB count or a file:line anchor,
not an assumption.

---

## 0. The frame

Upstream `nightstalker6669/EQEmu-Database` documents a **level-100, single-class RoF2**
server (42 release tags through 2026-12-11, a single linear `r40 -> r63` lineage). EQS is a
**level-85, multiclass** server (`Character:MaxLevel = 85`, `Custom:MulticlassingEnabled =
true`). The two consequences that shape this plan:

1. The RoF2 mission tasks are `min_level 85` (reachable at cap), but their cache/raid gear
   is `reqlevel 98` — **unwearable at 85**. Importing them is fine; shipping them requires a
   retune or a cap raise.
2. EQS already imported the SoD/TSS spine two or three times over, producing **339
   duplicate task-title groups**, including **60 distinct `920xxx` tasks** that duplicate a
   title already held under `3030xx`/`3041xx`/stock. Example: `Drake Scourge` = `303200`
   (`oldfieldofbone`), `304100` (zones 452/453) **and** `920197` (zones 452/453) — all
   `enabled=1`. Dedupe is therefore a prerequisite, not an afterthought.

---

## 1. Phase 0 — dedupe (prerequisite, EQS-only, no upstream)

**STATUS: applied 2026-12-12 as v545** (`utils/sql/20261212_phase0_task_dedupe_v545.sql`,
rollback twin, receipt `utils/sql/receipts/545_20261212_phase0_task_dedupe_v545.json`).
283 duplicate groups analysed; **288 duplicate task rows disabled** (never deleted) and
**111 achievement criteria (115 rows, event_type 4) repointed** at the canonical task the quest
tree actually assigns. Live DB verified: 288/288 disabled, 115/115 criteria moved; enabled
duplicate groups fell 283 → 32. The 32 residuals are intentional: multi-assigned LDON level
brackets, the Blessed/Revered Impressions and Sarnak Recovery variant families, and a handful
of stock pairs where achievements target both ids. Rollback re-enables all 288 and restores the
115 criteria. Applied in place while world/zones ran — zones pick it up on their next reload.

Pick one canonical id per quest and retire the twins. Keep the richest row as canonical
(usually the `920xxx` import — e.g. `920191` carries 20 activities vs `303010`'s 1), and
disable + repoint the rest.

**Worklist**
- Enumerate the 339 duplicate-title groups; the actionable set is the **60 `920xxx` titles
  that also exist outside the 920 range**.
- For each: choose canonical id, then
  - `UPDATE tasks SET enabled=0` on the losers (or `DELETE` after repoint),
  - repoint `task_activities`, `reward_sets`/`reward_sources`/`reward_options`/`rewards`,
    `dynamic_zone_templates`, achievement criteria and quest scripts to the canonical id,
  - remove now-orphaned spawn/zone rows only after confirming no script references them.
- Keep the intentional level variants (`A Goblin's Escort [55]/[60]/[65]`) untouched — they
  are not duplicates, they are tiers.

**Exit criteria**
- No enabled task duplicates the `(title, zones)` of another enabled task.
- A `#list tasks`-style check in one affected zone (Field of Bone) shows a single offer.
- The health check `nms_content_health_check.sql` gains a "no duplicate enabled task" assertion.

**Next free custom version at the time of this plan:** `545` (gate and DB both 544). Re-grep
the manifest max immediately before picking — the AGENTS renumbering warning is live history.

---

## 2. Phase 1 — Collections completion (cheap, level-agnostic)

**STATUS: applied 2026-12-12 as v546** (`utils/sql/20261212_collections_full_v546.sql`,
receipt `utils/sql/receipts/546_*`). 373 pieces retyped (all existed; zero item-id gaps), 334
criteria landed, 231 ground sites live via 227 reused Collector rows + 4 new, 26 of 34 sets
enabled. Measured: 389 collectibles total, 334/334 criteria, 26/26 sets. The 8 corpse-loot-only
sets and 9 metas stay disabled (EQS raises Collect only on a ground-spawn click). Zones 763/764
do not exist here, so the April sets remain excluded. **v552 closes the loot-only sets.** The zone now credits Collect for a collectible looted from an NPC corpse (`zone/corpse.cpp`), and v552 lands the upstream corpse sources: 8 loot tables/drops with 67 item entries, 115 NPC loot associations across zones 753-759, six Chapterhouse donor actors (clone NPC + cloned spawn groups, six stock spawn2 rows rewired), 25 automatic rewards, and the eight loot-only sets plus nine zone metas enabled. Round-trip verified. Remaining exclusions: the 9 April sets (zones 763/764 absent here) and Stalking Fear (Collector's Edition entitlement, C++). The remaining upstream title/item reward bindings (and the 8 loot-only sets' rewards) stay withheld until their acquisition channels exist.

Upstream `rof2-collections` + `rof2-may-collections` = 45 sets / 389 items across 11 zones.
EQS has 2 sets / 16 items (`itemtype=66`) via v539. The bulk of the work is **retyping rows
that already exist**, not creating items.

**Diff basis**
- 473 item ids referenced upstream; **376 exist in our `items`**, of which **359 are still
  `itemtype=11`** and only 16 are `itemtype=66`. The remaining ~97 ids are the only true
  content gap.
- Achievement shells already exist (345 rows in `2,000,000-2,100,000`, mostly `enabled=0`).
  What is missing is criteria (`event_type=14 Collect`) + item retype + ground placements.

**Work**
- Reuse the v539 mechanism (`event_type 14`, `progress_mode 2`).
- Retype the 359 existing rows to 66; add criteria for the remaining 43 sets; add ground
  placements (`10-ROF2-COLLECTIONS-GROUND.sql` fixed-site model, not the pooled
  `ground_spawn_collectibles` table unless we adopt pooled spawns).
- Decide and record the two open questions from the parity plan: click-to-collect vs
  loot-to-collect, and whether existing PEQ items may be retyped.

**Exit criteria**
- `SELECT COUNT(*) FROM items WHERE itemtype=66` ~= 375+ (389 minus genuinely-missing ids).
- Each enabled set has criteria rows and a clickable/lootable source verified by probe.

---

## 3. Phase 2 — SoD Void F/G, reconciled with v542

**STATUS: applied 2026-12-12 as v548** (`utils/sql/20261212_sod_void_fg_v548.sql`, receipt
`utils/sql/receipts/548_*`). 247 additive rows: 8 instance zones, 8 DZ templates, 74 NPCs
(10 cache actors reconstructed from stock chest 460580), 20 spawn groups, 10 loot tables,
1 recipe, 12 disabled tasks, 2 Void G receipt tables. Economy untouched: Twincast 195 /
Mindfreeze 165 already sell at the expected merchants. The 12 upstream mission titles already
exist enabled as EQS 303040-303051, so the upstream copies land disabled pending a content
decision. Owed: their C++/quest half (Tower events, 3 normal Korafax raids, Stardouser).

EQS already ships its own SoD capstone: v542 = Lord Brekt (Korafax raid 4) + Underfoot gate,
v462 = Chronobine vendor economy, 4 Korafax raid tasks, 1 Tower of Discord task. Upstream
`void-f`/`void-g` adds: Kuua/Korafax passage, the Twincast purchase, Stardouser, three
normal-mode Korafax raids, and seven Tower of Discord events.

**Work**
- Import additively around v542 — new ids, **no replacement** of the v542 Brekt path.
- Keep our Chronobine economy (v462); reconcile upstream's "165 Chronobines Mindfreeze /
  195 Twincast" pricing with ours rather than overwriting.
- Add the missing Tower of Discord raid events and Stardouser progression; port their quest
  scripts (from the paired `EQEmu` release — the DB repo has none).
- Faction-neutralize the Stardouser/Pallorax actors as upstream does, guarded, so future
  kills don't trash factions.

**Exit criteria**
- Void F and Void G earned-routes verified end to end (probe: `#gm off`, task completion,
  Chronobine wallet persist across relog).

---

## 4. Phase 3 — PoR wiring (Deathknell / Tower / Tunare / group theater)

**STATUS: schema staged 2026-12-12 as v550** (`utils/sql/20261212_por_wiring_v550.sql`,
receipt `utils/sql/receipts/550_*`). Six empty upstream custody/scene tables landed
(por_group_scene_state, por_deathknell_raid_credit, por_tunare_chalice_sources /
exchange_receipts / orgaf / reward_chests) plus four disabled task shells with 7 activities and
a 34-option reward branch. 25 of 29 upstream task titles already exist live and were skipped
(mapped to the live canonical ids, not duplicated) — the upstream por-* batch turns out to be the
source of EQS's already-shipped public-zone PoR port, so bulk-importing its owned-scene
instances/doors/spawns would have recreated the Phase 0 duplicate problem. The four imported
titles are staged `enabled=0` and flagged do-not-enable until the live Lua flows are reconciled.
**Runtime owed:** the C++ consumers for all six tables (owned-scene step machine, Deathknell
raid-credit ledger, Tunare custody), Deathknell tower scripting, and multiclass validation of the
class-masked reward branches.

**2026-12-31 update:** the Tunare chain is now live. v647 adds the shrine catalog and instances
(379 v20-22), tasks 920346-920349, DZ 920350-920352, the Tunare custody/exchange runtime and the
Tunare Lua modules + zone scripts; legacy 3025/3026/3027/3398 are disabled. v646 created the DoDH
level 68/69/70 claim tables and re-enabled the five Ashengate wing tasks. Group theater,
Deathknell/Tower and the remaining legacy task reconciliation are still owed; see
`docs/dodh-tss-por-parity-plan-2026-12.md`.

Task shells already exist here (Skylance 3010-3012, Saga Skins, Become the Vessel, Samples
of Corruption, Chalice of Life, Tunare's four chain tasks). What is absent is the
owned-scene/custody schema and the new `920300-920337` tasks.

**Work**
- Port `por_group_scene_state` (group theater), `por_deathknell_raid_credit` (8 raids),
  `por_tunare_*` custody tables (4 tables), all empty and additive.
- Add the missing task set: Ao's Chime, Saga Skin Translations, The Theater of Blood,
  Deathknell's Tolling/Vertigo/Unwelcome Guests/Mad Choir, Tower encounters, and the Tunare
  reward receipts.
- Wire class spell/discipline/aura rewards through the multiclass reward resolver — verify
  both of a character's classes receive a valid branch (Saga/Sverag/Tunare rewards).

**Exit criteria**
- Deathknell/Tower raid admission and chest loot verifiable with `#gm off` (door gating).
- Tunare's chalice augmentation exchange grants once, achievement fires.

---

## 5. Phase 4 — latent RoF2 import (post-85, dormant)

**STATUS: applied 2026-12-12 as v547** (`utils/sql/20261212_latent_rof2_missions_v547.sql`,
receipt `utils/sql/receipts/547_*`). 676 rows from the seven post-85 mission packs landed
dormant: 11 zone rows (versions 21-23 only), 11 DZ templates, 60 NPCs, 59 spawn groups,
13 loot tables, 30 tasks (all enabled=0), 158 activities, reward rows disabled. Verified
after apply: 0 version-0 spawns, 11/11 zone rows in 21-23, 0/30 tasks enabled, 0 Yioan spawns.
The one base-world spawn was excluded; the flip-later checklist in §5.4 is unchanged. v553 adds the §5.1 audit registry (`nms_latent_content`): the latent mission batch plus the staged Void F/G copies and PoR shells are now recorded by area, source tag, manifest version and state.

Import the post-85 RoF mission/raid content **now, inert**, so it is available if the level
cap moves post-Underfoot later — **without setting RoF as the default era and without
changing `Character:MaxLevel`**.

This is safe because the upstream content is already version-gated: its zones, NPCs and
spawns live in **zone versions 21/22/23**, which a normal boot never loads. Verified from the
SQL: Breeding Ancients -> `breedinggrounds@21`, Zalikor -> `breedinggrounds@22`, Rivervale ->
`xorbb@21`, Xorbb Hero -> `xorbb@22/23`, Evantil -> `eviltree@21/22`, Grelleth ->
`grelleth@21/22`, Chapterhouse -> `chapterhouse@21/22`.

### 5.1 Import contract

| Import as-is (inert by construction) | Transform on import | Skip entirely |
|---|---|---|
| `zone` rows versions 21-23 | `tasks.enabled 1 -> 0` | the one `beastdomain@0` Evantil spawn (Yioan) |
| `spawn2`/`spawnentry` for v21-23 | `achievements.enabled 1 -> 0` | any `zone.min_status`/`min_expansion`/content-flag change |
| `npc_types`, loot, `npc_spells`, grids, instance doors/zone points | `reward_sets`/`reward_options`/`rewards` `1 -> 0` | any `rule_values` row (incl. the "default era" seed rule — it lives in their `full.sql`, not the migrations) |
| `dynamic_zone_templates` 920400-920422 | `achievement_criteria.enabled 1 -> 0` | `Character:MaxLevel`, `skill_caps`, AA tables, `merc_stats`, item `reqlevel` |
| `rof_*` receipt tables (empty) | | |
| task definitions + activities | | |

Stamp it as one batch (next free version) with a registry row in a new `nms_latent_content`
table: `(area, source_tag, imported_at, state='latent')`, so the later flip is auditable.

### 5.2 Leak list and fixes

1. **Evantil base spawn** (`beastdomain@0`) — exclude or re-version to 21.
2. **Enabled tasks** — upstream inserts `enabled=1`; flip in the generator, not by hand.
3. **Enabled achievements** — Breeding's SQL does `UPDATE achievements SET enabled=1 WHERE
   id=2075730`; strip that line.
4. **Upstream guards keyed to their DB** — their preimages reference their zone ids and
   `min_status`. Port additively with our own guards (v528-v532 pattern).
5. **GM `#dz`** — templates remain GM-requestable; no scripts means no normal entry.
6. **Dedupe guard** — refuse to insert a task whose `(title, zones)` already exists; log the
   skip. Do not repeat the 60-title duplication.

### 5.3 Validation (before calling it done)

```sql
SELECT COUNT(*) FROM spawn2 WHERE version = 0
  AND zone IN ('breedinggrounds','xorbb','eviltree','grelleth','chapterhouse');
SELECT COUNT(*) FROM zone WHERE version = 0 AND id BETWEEN 304102371 AND 304104101;
SELECT COUNT(*) FROM tasks WHERE id BETWEEN 3040488 AND 3040570 AND enabled = 1;
SELECT COUNT(*) FROM achievements WHERE id IN (2075725,2075730) AND enabled = 1; -- 0
SELECT COUNT(*) FROM dynamic_zone_templates WHERE id BETWEEN 920400 AND 920422;
```

Live check: boot base zones, `#list npcs` shows no mission actors; `#dz` request does nothing.

### 5.4 Flip-later checklist (only if/when going post-UF)

1. Raise `Character:MaxLevel`, skill caps, AA ranks, spell tiers, merc cap.
2. Retune cache gear (`reqlevel 98 -> 85`, or leave at 100 if going to 100).
3. `UPDATE tasks/rewards/achievements SET enabled=1` for the latent set.
4. Deploy paired quest scripts from the upstream `EQEmu` release.
5. Add the base-zone requesters/entry spawns skipped in 5.1.
6. Optionally set the era rule.
7. Rebuild shared memory, reboot zones.

**Out of scope for now (parked):** RoF Tier 1-3 raids, Corrupted ToV, merc 86-100, Hot
Hunter/Slayer (HoT/VoA/RoF 90-100 targets), Xorbb partisan — all import under the same latent
pattern if the cap moves; none of them are enabled at 85.

---

## 6. Phase 5 — independent features (committed)

**STATUS: runtime ported 2026-12-12; storage landed as v549.**
The database contract (`utils/sql/20261212_guild_banners_v549.sql`) and the runtime now both
exist: 13 upstream guild-banner files were recovered hash-verified (9 non-public blobs via the
GitHub blob API), adapted to EQS, and integrated with 189 additive lines across 14 files
(opcode lists + 5 RoF2 opcodes, `Guild:BannerMinimumMembers` rule, packet handlers, Lua hooks
`CanAlignBasicGuildBannerPortal`/`OfferBasicGuildBannerPortal`, zone process/clear hooks,
buff-save aura skips, kit/dye material transaction). The `zone` target compiles every changed
translation unit with 0 `error C` lines and fails only at `LNK1104 zone.exe` (live process).
The three `guildhall` quest files were merged with the upstream hunks and synced to the
runtime tree; `Build/bin/Release/patch_RoF2.conf` now carries the five opcodes.
**Placed-hall path:** the upstream `common/housing/` inventory-session subsystem is not
ported (EQS ships its own NMS housing), so the two upstream housing files were adapted instead:
`zone/nms_housing_portal.cpp` now accepts the 88737 splinter at a placed-hall teleport pad
(aligning only while the guild has a live banner the client can travel to), names it
"your guild banner", pins the banner revision at popup time so a replanted banner cannot redirect
a stale popup, and routes the popup to `GuildBanner::TravelFromPortal`. The placed-hall teleport
merchant already stocks 88737 (merchant 345004 slot 19), so no catalog change was needed — the
upstream 76008 filter has no NMS equivalent. This closes the two owed items from the first port.
**Owed:** runtime acceptance (plant/remove/portal with a real client) after the maintenance-window
restart.
Offline bazaar: EQS already ships its own offline trader/parcel implementation
(offline_character_sessions, character_offline_transactions, character_parcels), which
supersedes the upstream bazaar_offline_stalls / bazaar_offline_parcel_quotes design; no import.

**Offline bazaar parcels + stall persistence.** Upstream `001_offline_parcel_checkout.sql` /
`002_offline_trader_restart.sql` -> tables `bazaar_offline_parcel_quotes`,
`bazaar_offline_stalls` (both absent here). Level-agnostic, code-heavy: needs the
`Bazaar:EnableOfflineTraders` rule, parcel delivery opcodes, and the stall-recovery path.

**Guild banners.** One table (`guild_banners`, absent) + handlers; complements v540 house
trophies rather than replacing them. `content_flags` table exists for gating if desired.

**Exit criteria**
- Offline trader survives a logout and a server restart, stock intact.
- Parcel purchase settles buyer/seller/listing/inventory in one transaction.

---

## 7. Sequencing and cross-cutting rules

Order: **0 -> 1 -> 2 -> 3 -> 5**, with **4** as its own batch run anytime after 0 (it is inert,
so it can land in parallel with the live phases). Recommended: run 4 immediately after 0 so
the id space (`3040488+`, DZ `920400-921197`, zone rows `304102371+`) is claimed before
anything else collides.

- **Dedupe guard first, always:** canonical ids only; `(title, zones)` uniqueness enforced by
  the import generator.
- **No era change, no cap change** in any phase — Phase 4 especially must not touch
  `rule_values`, `content_flags`, `min_expansion`, or level/merc/AA tables.
- **Receipts:** each migration lands with a `utils/sql/receipts/<version>_<name>.json`
  (forward/rollback SHA-256, applied_at, db_stamp, verification query + result) per the
  parity-plan M1-M2 methodology.
- **Gate discipline:** re-grep the manifest max and `version.h` immediately before picking a
  version; commit fast; do not reuse a number another session has claimed.
- **No full.sql imports.** Upstream dumps replace tables and are fresh-install-only; only the
  targeted migrations are ported, additively.


---

## 8. Verification performed (2026-12-12)

- **Forward+rollback round-trips on live peq**: each batch was rolled back and re-applied,
  with aggregate CRC32 checksums captured before and after. All seven batches came back
  byte-identical (v545 tasks/criteria; v546 items/achievements/criteria/ground spawns;
  v547 across 17 tables; v548 across 14 tables; v549 table recreate; v550 tasks/rewards and
  six custody tables; v551 rewards/source entries). Record:
  `reference/upstream_port_verification_20261212.json`.
- **Content health check**: a v545-v551 section was added to
  `utils/sql/nms_content_health_check.sql` and every assertion matches its expected value
  (288 dedupe rows, 389 collectibles, 334 criteria, 26 sets, 24 XP rewards, 11 latent zone
  rows with 0 live spawns, 8 Void zones, 74 Void NPCs, 12 disabled Void tasks, 6 PoR tables,
  4 staged PoR tasks).
- **Build evidence**: `common` links green with all seven migration includes. The `world`
  target compiles every translation unit and fails only at the link step with
  `LNK1104 cannot open world.exe` because the live world process holds it. Rebuild, boot,
  shared-memory rebuild and zone reload remain owed to a maintenance window.
- **Manifest re-entry**: every v546-v551 check query returns a row against the applied
  database, so the first boot with the rebuilt binary will skip (not re-run) the migrations
  and stamp `custom_version 551`.

## 9. Deployment

The owed maintenance-window procedure (rebuild, boot-stamp, shared-memory rebuild, zone reload,
post-deploy SQL and in-game acceptance, rollback matrix) lives in
`docs/upstream-port-deployment-runbook.md`. Note that the updater will not auto-back up on this
boot because every manifest check is already satisfied; the runbook requires a manual dump.

**Phase 4b (v554)**: the parked post-85 packs are now latently imported too — RoF2 Tier 1-3 raids
and Corrupted ToV (13 instance-version zone rows, 13 DZ templates, 125 NPCs, 27 spawn groups,
28 loot tables, 96 loot drops, 706 loot entries, seven empty receipt tables), the mercenary 86-100
cohort (600 merc_stats + 188 spell entries + 40 inventory rows), and the three Xorbb partisan
tasks (3 disabled tasks, 47 activities, 9 rewards). All tasks/rewards are enabled=0, there are no
version-0 spawns and no rule/level changes; achievements and the two base-world doors are excluded
for the flip task. A registry row (`rof2_raids_merc_xorbb`, latent) was added to
`nms_latent_content`. Forward/rollback round-trip verified across 17 checksums.

## 10. Latent flip

The consolidated flip procedure for every dormant batch (v547 missions, v554 raids/merc/partisan, plus
the do-not-enable v548/v550 rows) is in `docs/upstream-latent-flip-checklist.md`: prerequisites, exact
enable SQL, the still-owed scripts/doors/achievements, and post-flip verification.

**Phase 4c (v555)**: House of Thule quests and group missions, the hunter objectives and slayer
rewards are now latently imported too — 10 instance-version zone rows (v20), 10 DZ templates,
54 NPCs (50 mission actors + 4 Pillars of Alra peacekeepers), 77 spawn groups at v20 only,
45 disabled tasks, 222 disabled criteria, 4 titles and six disabled rewards. The non-additive
activation rows (549 hunter actors, 336 loot tables, 473 spawnentry updates, 356 criteria retargets,
travel/zone-unlock updates) and the Banestrike AA work are recorded as flip-time items in
`reference/phase4c_hot_hunter_manifest.json` and the flip checklist.

**Phase 2/3 runtime (2026-12-12)**: upstream's SoD progression runtime has been ported into this
tree and deployed with every rule off; the upstream Void F/G quest modules are staged and synced,
and the raid-receipt claim path compiles and is bound. Activation is deliberately deferred until
the six `SodProgression:*` slices are enabled together, the v548 tasks are enabled, the raid
`record_*` procedures are added, and the upstream versioned zone scripts are merged. See
`docs/sod-vfg-runtime-port.md`.

The runtime's database prerequisites landed as **v556**: the four raid receipt stored procedures
the staged Void G / tier-two / tier-three / corrupted-ToV Lua modules call are created (schema only,
no rules or tasks enabled, no caller runs while the rules are off). The remaining activation pieces
are the six rule slices, the v548 task enables, and the upstream versioned zone scripts.

**Phase 1 follow-up (2026-12-12)**: live `Custom:LootSystem=1` routes every NPC corpse's
loot-table items through the NMS personal-loot offers, so the v552 corpse-loot Collect path was
unreachable for players — only the ground-spawn click channel credited collections. The offer
claim/delivery helper in `zone/nms_loot_offers.cpp` now credits `IsCollectionPiece` /
`UpdateAchievementForCollectItem` exactly as `Corpse::LootCorpseItem` does, covering Keep,
Loot All, expired-offer delivery, straight-to-bags modes, bank, vault and craft-hoard delivery.
Compiled clean; relink and deployment are owed until the next maintenance window.

**Phase 3 schema parity audit (2026-12-12)**: the six v550 custody/scene tables were compared
against the upstream `por-group-theater`, `por-deathknell` and `por-tunare` DDL. Column sets,
primary/unique keys and the `por_group_scene_positive`/`por_group_scene_domain` CHECK constraints
all match; every table is still empty (schema staging only), the four shell tasks remain
`enabled=0`, and their 7 activities / 34 reward options are inert. Runtime consumers stay owed
and do-not-enable.

**v557 slice activation (2026-12-12)**: per maintainer direction, the Kithicor slice plus the
Void F/G slices are enabled (`rule_values` true); Oceangreen/Field of Scale/Rathe remain off
because their requesters and phase machines are not ported. Void F/G stay closed until all four
group slices read complete. Kithicor's custom EQS missions are unaffected; the upstream Kithicor
requesters are absent from this tree.

**Phase 0 correction (2026-12-12, v558)**: the dedupe chose the upstream 920191-920193
twins as canonical for the Kithicor group tasks, but the EQS quest tree
(`NMS_sod_utils.pl` SOD_OFFERS/chain flags) assigns `303010-303012`. That left the
Kithicor theme uncompletable and Void F/G unreachable. v558 restores `303010-303012` as the
canonical rows, disables the unused twins, and points the TaskComplete criteria and Kithicor
task sets at the canonical ids. No other dedupe decision changes.

**Underfoot Tier 6/7 (v559, 2026-12-12)**: matched the upstream database release
`peq-rof2-2026-12-12-underfoot-t67` (server commit `0778b30d`): attendance schema, the six
missions and their prerequisite packs, five new mission instances/zones/spawns/loot/NPCs, the
Sporali base rows recovered from the release full.sql, `Underfoot:EnableTier8Progression` true,
and the paired 63 quest files. Server-side runtime (attendance witness + request proof + Tier 8
checks) is ported separately; see `docs/underfoot-tier67-port.md`.

**NMS loot task follow-up (2026-12-27)**: live `Custom:LootSystem=5` hands each group
member a personal replay offer, so corpse loot no longer passes through
`Corpse::LootCorpseItem`. The offer and straight-to-bags delivery paths in
`zone/nms_loot_offers.cpp` therefore never called `UpdateTasksOnLoot`, leaving every
`Loot` activity (1,020 in the live `task_activities`) stuck — e.g. the four Remains
objectives of The Sewers of Nihilia: The Crematory on shared task 28 — and also skipped
`UpdateAchievementForLoot`. `CreditOfferLoot` now fires both exactly as the native corpse
path does: Keep (inventory, partial stack), expired auto-Keep, Sell, Tribute, Bank, Vault,
Craft, Destroy, and `ApplyItemToBags` for modes 2-4 and non-window fallbacks. Offers in
modes 3-4 now carry `corpse_id`/`corpse_serial` so NPC-filtered Loot objectives can resolve
the corpse at claim time; Pass credits the recipient's claim, not the passer, and skill-gain
offers (corpse id 0) stay excluded. Compiled clean; relink/deployment still owed because
the live zone processes hold `zone.exe`.
