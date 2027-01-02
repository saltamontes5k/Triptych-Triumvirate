# Underfoot Brell raid progression — diff and port plan

**Scope:** upstream `nightstalker6669/EQEmu` releases r68 `Coin of Brell`, r69 `Emblem of Brell`, r70 `Amulet of Brell` — and the r66/r67 + Fire In The Hole prerequisites they require.

**Status:** PLAN ONLY (2026-12-22). Nothing in this document has been applied: no tracked file changed, no SQL written into the tree, no migration versions claimed, no server touched. Research snapshots live under `tmp/uf-plan/` (scratch, uncommitted).

**Measured against:** local `main` at `a93c05a5` (other sessions are committing concurrently; the tree was at `2f508356` when research began), live DB `db_version.custom_version = 594`, compiled gate `CUSTOM_BINARY_DATABASE_VERSION = 594` (`common/version.h:47`). The next free custom version was **595** at measurement time; the manifest max moved 590→594 during this session. Re-read the manifest, `version.h` and `db_version` immediately before allocating anything.

**2026-12-23 direction (maintainer):** adopt the upstream coin/emblem/amulet chain — its chains, raids and events are more fleshed out than EQS's custom `uf_progression` chain — i.e. **D0 = replace**, and tailor the result for EQS's **multiclass, low-population** server. Because the local custom chain also owns the Audience and Convorteum raids, the target extends to **r71 (`281f135`, Audience) and r72 (`c0f8540`, Convorteum)**; pin the changed server files at r72 state. See **§10 Tailoring addendum** for resolved decisions, concrete low-pop/multiclass changes, retirement of the local chain and the updated phase/version plan. Earlier open-question text for D0/D7 and the r70 stopping point is superseded by §10.

---

## 0. Executive summary

### 0.1 What the commits actually are

The three commits are the **Underfoot raid progression** chain, not more group missions:

| Upstream server | Date | Release tag | Matching DB tag | What it adds |
|---|---|---|---|---|
| `556fec57bc0c` Add Coin of Brell group progression | 2026-12-14 | `rof2-ci-r68-a1-556fec57bc0c` | `peq-rof2-2026-12-14-underfoot-coin` | Fippy's Revenge, The Unburrowing, The Beast Below; Coin item 88391; per-character raid receipts, cache opening, redemption and zone gates. |
| `2ac0f1c20089` Add Emblem of Brell group progression | 2026-12-15 | `rof2-ci-r69-a1-2ac0f1c20089` | `peq-rof2-2026-12-15-underfoot-emblem` | Masked Invaders, The Wrath of Brath, Cliknar Hive Guardians, The Cliknar Queen; Emblem item 88392; Emblem receipt tables and gates. |
| `7ad7d428ba3e` Add Amulet of Brell group progression | 2026-12-15 | `rof2-ci-r70-a1-7ad7d428ba3e` | `peq-rof2-2026-12-15-underfoot-amulet` | A Cunning Plan, The Fungal Corruption, Brell's Trials (Deconstruction + Creation), An Audience with Brell Serilis v32; Amulet item 88393; trial recipes and station gating. |

Each server commit also carries its own guarded DB migration pair (schema + catalog) and release metadata (`RELEASE-NOTES.md`, `release-inputs.json`). r68, r69 and r70 are linear descendants of r66/r67; there are no non-Brell content commits between r66 and r70 that touch the same files (the two roadmap commits between them are docs-only).

### 0.2 Existing EQS Underfoot raid progression — the first decision (D0)

EQS **already ships its own Underfoot raid progression**, built before these upstream releases and independent of them: `Release-NMS-Quests/lua_modules/uf_progression.lua` plus **36 scripts** that require it (in `brellsrest/`, `foundation/`, `underquarry/`, `fungalforest/`, `lichencreep/`, `arthicrex/`, `brellstemple/`, `pellucid/`, `coolingchamber/`, `convorteum/`). It uses:

- the **same key items 88391/88392/88393**, consumed by handing them in to NPCs, and the **same raid names** — Fippy's Revenge, The Unburrowing, The Beast Below, Masked Invaders, The Wrath of Brath, Cliknar Hive Guardians, The Cliknar Queen, A Cunning Plan, The Fungal Corruption, Trial of Deconstruction, Trial of Creation, An Audience with Brell Serilis, plus a 7-stage Convorteum;
- its own old Tier 6/7 request missions **304000–304004** (live and enabled: Clogging the Foundations, Breaking the Quarry, Venting the Hive, Clearing the Creep, Spore and Loathing; DZ templates 6200–6204);
- per-character bucket flags (`uf.prog.*` via `client:SetBucket/GetBucket`), world data buckets for 72-hour open-raid cooldowns (`eq.get_data/set_data`), Lua-created `CreateExpedition` instances on zone versions **1–3** (`foundation`, `underquarry`, `fungalforest`, `lichencreep` v1; `arthicrex` v1/v2; `brellstemple` v1/v2/v3; `convorteum` v1), key hand-ins via `item_lib.check_turn_in`, and 72-hour replay lockouts.

Porting r68–r70 would therefore add a **second, parallel Brell raid progression using the same item IDs and raid names** (v31/v32 templates, receipt tables, right-click flags and stored procedures). It does not overwrite the local chain at DB-ID level (all upstream IDs are free and local raids are Lua-created expeditions, so they do not appear in `dynamic_zone_templates`), and quest resolution would let most root-level local scripts coexist with the new versioned dirs (audit in §3.3) — but existing `uf.prog.*` progress and hand-in keys do **not** satisfy upstream attendance/flags, and players would see two “Coin/Emblem/Amulet of Brell” progressions with two different uses for the same keys. **Decide D0 (replace the local chain / run both as parallel chains / keep local and skip upstream raids) before Phase 4.** Phases 0–3 are independent of this choice, except that T8/T9 add versioned v1 scripts next to existing local v1 raid scripts (§3.3).

### 0.3 Why they cannot be cherry-picked onto the current tree

The local tree is at an **upstream r65-equivalent Underfoot state**: the Tier 6/7 group missions were ported in v559/v560 (`docs/underfoot-tier67-port.md`). The new commits sit on three missing layers:

1. **r66 Tier 8 (`16f66f6`) and r67 Tier 9 (`a4d97ab`) are missing** (tracked as an open gap in `docs/underfoot-tier89-gap.md`, which predates the public r66/r67 releases now available upstream). The Brell scripts read `underfoot_tier8_attendance` and call `GetUnderfootTier8Mask()` / `CanEnterUnderfootPublicZone()`; the Amulet trials require attendance for Fire In The Hole (920170); Emblem's Cunning route requires Tier 8 attendance for 920174. **All of r66 and r67 is effectively a prerequisite.**
2. **The Fire In The Hole baseline (Fire170) is missing.** r66 does not introduce Fire In The Hole — its catalog and scripts *assume* it already exists. The local tree has none of its native source (49 fire/fungal files are absent, including `zone/fungal_item_source_impl.inc`; only unrelated `fellowship_campfire.*` matches) and none of its rows. Eight r66 guards fail today for exactly these preimages (tasks 920167–920170, DZ 920170, spawn2 304062015, spawnentry 304062013→490910, and the pre-move spawn2 304062013 row).
3. **The generic RoF raid-cache receipt C++ is missing.** Upstream r58–r62 added the code that claims a raid cache on open, sets `<event>_raid_events.cache_opened = 1`, and fences cache looting. Local has `zone/rof_tier_one_raid.h` (byte-identical to upstream parent) and the `ClaimRof*RaidVictory` currency path, but no `RofTierOneRaid::FindCache` use in `zone/attack.cpp`, `zone/client.cpp` or `zone/dynamic_zone.cpp`. Coin/Emblem/Amulet redemption is fail-closed on `e.cache_opened=1`; without this code the keys can never be redeemed.

Also missing locally and needed by the raid commits: `zone/underfoot_brell_raid.h` (new in r68), the two Lua getters (`GetUnderfootTier8Mask`, `CanEnterUnderfootPublicZone`), the script helpers outside the five commits (`lua_modules/achievement_native_delivery_handin.lua`, `Lua_ItemInst::GetItemType`, and hand-in custody reconciliation from `94e5f727` — §4.5 D), and small Fire helpers used by the new redeem code (`FirePersonalOccurrenceSource::NativeInventoryFence::SlotAllowed`, `RejectInventorySessionAdmission`). `RejectInventorySessionAdmission` does not exist locally at all (it comes from the Oct–Nov RoF2 housing/mercenary integration); the Fire inventory fence is in `common/fire_native_inventory_fence.*` and is hooked into core inventory files at ~134 upstream call sites.

**Scope nuance for scheduling:** at the C++ symbol level the three Brell commits do not call functions introduced by r66/r67 — their only T8/T9 coupling is a two-line declaration context in `zone/client.h`, so the key/raid code can be developed as a parallel track with Phases 0–3. The dependency is in gameplay and DB: Emblem/Amulet gates read `underfoot_tier8_attendance`, task/NPC rows come from r66/r67, and the loot/redemption path needs the Fire inventory fence and the RoF cache C++. Activation order remains Phase 1 → 6.

### 0.4 Guard preflight against the live database (measured)

All 5 upstream catalogs were parsed (1,796 guard clauses; an early regex missed 43 T8/T9 guards containing nested parentheses — the corrected full extraction is quoted here) and every guard that can run today was executed read-only against the live `peq` DB: **1,756 pass, 29 fail, 11 wait on tables the schemas will create.** None of the 29 failures is an unpredictable content collision:

- **8** are Fire170 preimages required by r66 (T8): tasks 920167–920170, DZ 920170, spawn2 304062015, spawnentry 304062013→490910, and the spawn2 304062013 preimage that T8 later updates.
- **6** are EQS state differences that r66's guards expect differently: brellsarena is already `min_status=0` (not 80); zone rows 481/487/490 v1 already exist (stock IDs 9118/9117/9119); and fungalforest/lichencreep v1 already carry 483/589 stock `spawn2` rows where upstream's r66 baseline had none.
- **15** are cross-batch preimages that the earlier batch inserts (r67 waits on r66's rule row; r68 waits on one r67 NPC; r69 waits on r68/r66/r67 rows; r70 waits on r66/r69 rows).

In other words the upstream data is compatible with the stock EQS items/spells/NPCs (all item and spell guards pass), but the guarded catalogs **cannot be executed verbatim**; they need EQS availability guards and the zone-row adaptation described in §4.4–§5.

### 0.5 Recommendation

Port the chain in order, with the two missing prerequisites scheduled explicitly. **Before Phase 4, answer D0:** EQS already runs its own Underfoot raid progression with the same key items and raid names (§0.2/§3.3); Phases 4–6 below assume replace-or-coexist.

| Phase | Work | Why | Size (rough) |
|---|---|---|---|
| 0 | Generic RoF raid-cache receipt C++ (r58–r62 delta) | Keys cannot be redeemed without `cache_opened=1`; can run before or alongside Phase 2 | ~250–300 lines across 4 files + header/bindings |
| 1 | Fire170 baseline (native runtime + DB rows/activation) | r66 guards/scripts and the Fire-coded hunks require it; Fire In The Hole is required for the Tier 8 mask and for Amulet trials (920170) | 49 native files / ~5.9k lines (46 in common+zone = 5,522 lines; 3 world) + 3 tables + 254 rows + 30 enable flags + Font door row |
| 2 | r66 Tier 8 (`16f66f6`, DB `underfoot-t8`) | Prerequisite for Emblem/Amulet attendance and zone/quest state | 14 server files (+320/−37), 49 quest files, ~237 DB rows |
| 3 | r67 Tier 9 (`a4d97ab`, DB `underfoot-t9`) | Supplies `underfoot_hatchlings_attendance`, Kill the Hatchlings, zone 489 v1, npc 304130101 needed by Coin | 5 server files (+48/−9), 26 quest files, ~183 DB rows |
| 4 | r68 Coin (`556fec5`, DB `underfoot-coin`) | First requested release | 8 server files (+164/−1), 48 quest files, ~183 DB rows + 3 tables/proc |
| 5 | r69 Emblem (`2ac0f1c`, DB `underfoot-emblem`) | Requested release | 8 server files (+90/−37), 60 quest files, ~221 DB rows + 3 tables/proc |
| 6 | r70 Amulet (`7ad7d42`, DB `underfoot-amulet`) | Requested release | 8 server files (+102/−28), 79 quest files, ~302 DB rows + 3 tables/proc |

**If the maintainer wants only the three raid commits and not the group/Fire work, the honest answer is that there is no small faithful subset.** Coin alone still needs r67's NPC 304130101 and the raid-cache receipt C++, and the Emblem/Amulet gates check Tier 8 attendance including Fire In The Hole (920170). A raid-only fork would mean rewriting the Lua admission modules and the progression tables (see §8, decision D1), which is more work than porting r66/r67 after the Fire baseline and would diverge from upstream.

---

## 1. Sources, pins and method

### 1.1 Upstream pins

| Layer | Pin |
|---|---|
| Server r66 | commit `16f66f6da0248415b68a3fd59cc499a05a9c7dc1`, tag `rof2-ci-r66-a1-16f66f6da024` |
| Server r67 | commit `a4d97ab9a8191e2d7a408d6a967da9a462d52458`, tag `rof2-ci-r67-a1-a4d97ab9a819` |
| Server r68 | commit `556fec57bc0ce62587cc9325eda34eaea41dbc46`, tag `rof2-ci-r68-a1-556fec57bc0c` |
| Server r69 | commit `2ac0f1c20089f9c9384e9108849a76995276820e`, tag `rof2-ci-r69-a1-2ac0f1c20089` |
| Server r70 | commit `7ad7d428ba3ec374311fa434406adda2152ca996`, tag `rof2-ci-r70-a1-7ad7d428ba3e` |
| DB migrations | cloned repo tags `peq-rof2-2026-12-13-underfoot-t8`, `…-t9`, `peq-rof2-2026-12-14-underfoot-coin`, `peq-rof2-2026-12-15-underfoot-emblem`, `peq-rof2-2026-12-15-underfoot-amulet` |
| DB release assets | `PEQ-RoF2-upgrade-r65-to-r66.zip` (t8), `r66-to-r67` (t9), `r67-to-r68` (coin), `r68-to-r69` (emblem), `r69-to-r70` (amulet); matching `PEQ-RoF2-full-<tag>.zip` seeds (~37 MB each) |

Note the off-by-one naming: **DB migration files are labelled R65…R69 and upgrade bundles r65→r66 … r69→r70, while the paired server releases are r66…r70.** Server tags r71/r72 (`281f135` An Audience with Brell Serilis raid progression, `c0f8540` Convorteum raid progression, both 2026-12-20) are later follow-ups and are **out of scope**; r70 already includes the Audience *admission*/zone v32 surface, not the Audience raid itself.

### 1.2 Local snapshots used for this analysis

- `tmp/ns-eqemu/` — shallow clone of `nightstalker6669/EQEmu` (ref `origin/develop`, deepened to reach the Nov 6 Fire integration history).
- `tmp/ns-eqemu-db/` — clone of `nightstalker6669/EQEmu-Database` with the five tags; migration dumps copied to `tmp/uf-plan/db/`.
- `tmp/uf-plan/` — extracted Lua modules (`lua/`, `up-lua/`), diff dumps (`diff-*.diff`, `t8-src.diff`, `t9-src.diff`, `*-zone.diff`), guard preflight files (`analysis/raw/`).
- Preflight method: parse every guard with a parenthesis/quote-aware extractor (`IF (SELECT COUNT(*) FROM …) <> n THEN SIGNAL …` and `SELECT COUNT(*) INTO peq_guard_count …`), run each `SELECT COUNT(*) FROM <cond>` read-only through the MariaDB CLI (`--skip-ssl`; the client otherwise fails with `TLS/SSL error: no credentials`), compare to the expected count. The first pass stored in `tmp/uf-plan/analysis/raw/guard-preflight-results.json` missed 43 T8/T9 guards with nested parentheses; the corrected 1,796-guard totals are from the full extraction (detail in `tmp/uf-plan/analysis/db-migrations.md` §4–§5) and the 29 failing conditions are reproduced in Appendix A.

## 2. What upstream ships — diff inventory

### 2.1 Server / runtime commits

Counts exclude `tools/release/release-inputs.json`; `RELEASE-NOTES.md` is the “other” file. All five commits are linear on `develop`.

| Commit | Total files | Server | Quests | Server +/− | Quest +/− |
|---|---|---|---|---|---|
| r66 `16f66f6` Tier 8 | 64 | 14 | 49 (47A/2M) | +320/−37 | +1932/−1 |
| r67 `a4d97ab` Tier 9 | 32 | 5 | 26 (24A/2M) | +48/−9 | +478/−3 |
| r68 `556fec5` Coin | 57 | 8 | 48 (45A/3M) | +164/−1 | +872/−2 |
| r69 `2ac0f1c` Emblem | 69 | 8 | 60 (55A/5M) | +90/−37 | +945/−9 |
| r70 `7ad7d42` Amulet | 88 | 8 | 79 (76A/3M) | +102/−28 | +1009/−5 |

**r66 Tier 8 (`16f66f6`)** — non-Fire core:
- `common/ruletypes.h`: adds `Underfoot:EnableTier9Progression` (bool, default false); existing `Underfoot:EnableTier8Progression` stays default false (live DB row is true from v559).
- `common/shared_task_completion.h`: `UnderfootAttendance` gains `bool tier8`; `Archive()` writes `underfoot_tier8_attendance` instead of `underfoot_tier67_attendance` when set.
- `common/underfoot_progression.h`: adds `Victory`/`Tier8Victories` (920162, 920144, 920174, 920170), `CompleteTier8`, `FindTier8Victory`, zone constants (`VolskasHusk` 489, `Convorteum` 491, `BrellsArena` 492), `KillTheHatchlings` 920166, renames `Find` to `FindTier67`, adds `Tier8Requests` (920162/920144/920174), `RequestRequiringProof`, widens `SharedPrerequisite`, templated `ReadMask`, `Mask`/`Tier8Mask`.
- `world/shared_task_manager.cpp`: request-proof gate for Tier 8 missions (plus Tier 6/7 group mask check), completion records Tier 8 attendance.
- `world/shared_task_world_messaging.cpp`, `zone/task_client_state.cpp`: correlate/verify the request proof and route new missions through `RequestRequiringProof`.
- `zone/client.h` + `zone/zoning.cpp`: `GetUnderfootTier8Mask()`, `CanEnterUnderfootPublicZone(zone_id)`; Tier 8 zones gated on Tier 6/7 mask complete; Brell's Arena private; Volska/Convorteum gated on Tier 8 mask (and Hatchlings in r67).
- `zone/lua_client.cpp` / `.h`: binds `GetUnderfootTier8Mask` and `CanEnterUnderfootPublicZone` for Lua.
- **Fire-coupled hunks (require Fire170 baseline):** `zone/client.cpp` adds `CrossEarnedHelperBarrier` and changes `NativeRunDoorSource::HandleOriginalPacket`; `zone/fungal_item_source_impl.inc` fixes Deagus' spore hand-in; `zone/npc.cpp` changes `FillSpawnStruct` appearances for Fire actors (490900–490924) and T8 actors; `zone/spells.cpp` allows the Bonfire wand rescue spell 17824 through invulnerability for the exact mission context.

**r67 Tier 9 (`a4d97ab`)** — all non-Fire, small:
- `common/shared_task_completion.h`: `enum class UnderfootTier { Tier67, Tier8, Hatchlings }`; `Archive()` picks `underfoot_tier67_attendance` / `underfoot_tier8_attendance` / `underfoot_hatchlings_attendance`.
- `common/underfoot_progression.h`: `Mission::prerequisites` 4→5; `HatchlingsRequest` (920166, zone 489, giver 489007, spawn 136120, prereqs 304130001–304130005) and `HatchlingsVictory`; `RequestRequiringProof` handles 920166; `HasHatchlingsVictory`.
- `world/shared_task_manager.cpp`: Kill the Hatchlings creation gate (Tier 6/7 mask and Tier 8 mask under their rules); completion records Hatchlings attendance.
- `zone/task_client_state.cpp`: extends the reward class/lore filter to task 920166 (920166 + the 920275–920278 block). The 920275–920278 base filter is upstream-only and absent locally, so bring the whole filter over with it (or adapt both); see §4.2 and Phase 3.
- `zone/zoning.cpp`: Convorteum access uses `HasHatchlingsVictory`.

**r68 Coin (`556fec5`)** — new `zone/underfoot_brell_raid.h` (16 lines) plus:
- `zone/rof_tier_one_raid.h`: `Cache::EventTable()`/`VictoryTable()` return `underfoot_brell_raid_events/victories` for tier 6; `Caches` 38→41 adds three tier-6 caches: 304131104 / template 921210 / zone 480 “Fippy's Revenge” / event 304131001; 304131118 / 921211 / 488 “The Unburrowing” / 304131002; 304131123 / 921212 / 483 “The Beast Below” / 304131003.
- `zone/attack.cpp`: `NPC::Damage` — Undying (304131105) with entity variable `underfoot_undying_rune=1` in a zone-480 v31 instance takes −5 damage from positive hits so melee swings still fire the real proc while the rune absorbs.
- `zone/client.h` / `zone/client.cpp`: `MarkUnderfootBrellCoin` (sets custom-data marker `underfoot_brell_victory` = DZ UUID; requires tier-6 cache, matching DZ/instance/name/version/zone, membership, non-GM, `e.cache_opened=1` and a victory row for the character); `RedeemUnderfootBrellCoin` (slot/charges checks, inserts `underfoot_brell_coin_flags` from `underfoot_brell_raid_victories`, deletes the inventory row in the same strict transaction, removes the item, yellow message); `CanEnterMaskedInvaders(instance)` (coin flag + DZ member + expedition in zone 486 v31, non-expired).
- `zone/corpse.cpp`: intercepts looting item 88391; a failed marker rejects the loot and keeps the item on the corpse.
- `zone/client_packet.cpp`: intercepts `OP_CastSpell` (CastingSlot::Item, spell 7651) and `OP_ItemVerifyRequest` for the Coin click.
- `zone/zoning.cpp`: gates Foundation (486) v31 entry on `CanEnterMaskedInvaders`.
- **Missing local helpers used here:** `FirePersonalOccurrenceSource::NativeInventoryFence::SlotAllowed` and `Client::RejectInventorySessionAdmission` (Fire170/Fire session code).

**r69 Emblem (`2ac0f1c`)**:
- `zone/underfoot_brell_raid.h`: Emblem=88392, MaskedGreken=304132108, EmblemEffect=7652, zones Underquarry 482 / Arthicrex 485 / LichenCreep 487, EmblemMarker, route names (`The Wrath of Brath`, `Cliknar Hive Guardians`, `A Cunning Plan`), `KeyedRaid(zone)`.
- `zone/rof_tier_one_raid.h`: tier 7 tables `underfoot_emblem_raid_events/victories`; `Caches` 41→45: 304132119/921213/486 Masked Invaders/event 304132001; 304132139/921214/482 The Wrath of Brath/304132002; 304132159/921215/485 Cliknar Hive Guardians/304132003; 304132179/921215/485 Cliknar Hive Guardians/304132004 (The Cliknar Queen Victory, same template/zone).
- `zone/attack.cpp`: MaskedGreken (304132108) in a Foundation v31 instance with `dodh_raid:occurrence` set and a fire-resist spell heals 4% max HP and takes −5 damage.
- `zone/client.cpp` / `.h`: generalises to `MarkUnderfootBrellKey`, `RedeemUnderfootBrellKey(slot, effect)` and `CanEnterUnderfootBrellRaid(destination, instance)`; keys are Coin/Emblem, tier 6/7; origin is `dz_uuid` for Coin, `dz_uuid:event_id` for Emblem; flag/table prefix selected per role (LichenCreep route uses emblem flags, others coin flags).
- `zone/corpse.cpp`, `zone/client_packet.cpp`: key checks for Coin or Emblem; `zone/zoning.cpp`: gates any `KeyedRaid` zone at v31.

**r70 Amulet (`7ad7d42`)**:
- `zone/underfoot_brell_raid.h`: Amulet=88393, AmuletEffect=7653, FungalForest 481, Temple 490, AudienceVersion 32, AmuletMarker, names (`The Fungal Corruption`, `Brell's Trials`, `An Audience with Brell Serilis`), `IsKey`, `IsKeyEffect`, `KeyedRaid(zone, version)`.
- `zone/rof_tier_one_raid.h`: tier 8 tables `underfoot_amulet_raid_events/victories`; `Caches` 45→49: 304133119/921216/487 A Cunning Plan/event 304133001; 304133139/921217/481 The Fungal Corruption/304133002; 304133159/921218/490 Brell's Trials/304133003 (Trial of Deconstruction Victory); 304133179/921218/490 Brell's Trials/304133004 (Trial of Creation Victory).
- `zone/client.cpp` / `.h`: keys include Amulet (tier 8, AmuletMarker); `CanEnterUnderfootBrellRaid(destination, instance, version)` adds version; Temple v32 (Audience) requires amulet flag and **both** trial victories 304133003 + 304133004; LichenCreep/FungalForest/Temple require emblem flags, others coin flags.
- `zone/corpse.cpp`, `zone/client_packet.cpp`, `zone/zoning.cpp`: use the `IsKey`/`IsKeyEffect`/versioned `KeyedRaid` helpers.
- `zone/tradeskills.cpp`: recipes 304133720–304133725 are only accepted at the matching station inside Trial of Creation (zone 490 v31 instance, exact station DB IDs 304133450/451/452/453); wrong station or public forge is refused, auto-combine says to use Experiment at the station.

### 2.2 Quest / Lua inventory

Distinct quest paths touched across r66–r70: **254** (16 lua_modules + 238 scripts). Per commit:

| Commit | New (A) | Modified (M) | What |
|---|---|---|---|
| r66 T8 | 47 | 2 | New `lua_modules/rof2_underfoot_tier8.lua` + `_data.lua`; `shiningcity/v1`, `fungalforest/v1`, `lichencreep/v1`, `stonesnake/v0/player.lua`, `global/spells/17824.lua`, `brellstemple/v1/490912.lua`, giver wrappers for the four T8 zones. Modifies `rof2_underfoot_tier67.lua` (+40/−4 vs local) and `_data.lua` (+27). |
| r67 T9 | 24 | 2 | New `lua_modules/rof2_underfoot_hatchlings.lua` + `_data.lua`; `stonesnake/v0` givers (489007, 489028/29, 489038–45), `stonesnake/v1` requester scripts, `coolingchamber/v0/483055.lua`, `lichencreep/v0/487041.lua`, `shiningcity/v0/484073.lua`, `convorteum/v0/player.lua`. Modifies `rof2_underfoot_tier67.lua` (again) and `stonesnake/v0/player.lua`. |
| r68 Coin | 45 | 3 | New `lua_modules/rof2_underfoot_coin_{admission,data,raid}.lua`; `brellsrest/v31` (11), `pellucid/v31` (19), `coolingchamber/v31` (8), `foundation/v31` (2: 304131130 + player). Modifies `brellsrest/v0/480108.lua`, `coolingchamber/v0/483054.lua`, `pellucid/v0/488083.lua`. |
| r69 Emblem | 55 | 5 | New `lua_modules/rof2_underfoot_emblem_{admission,data,raid}.lua`; `arthicrex/v31` (22), `underquarry/v31` (15), `lichencreep/v31` (6), `foundation/v31` (12). Modifies `arthicrex/485001.lua`, `underquarry/v0/482186.lua`, `foundation/v0/486072.lua` (new local file), `foundation/v31/304131130.lua`, `foundation/v31/player.lua`. |
| r70 Amulet | 76 | 3 | New `lua_modules/rof2_underfoot_amulet_{admission,data,raid}.lua`; `brellstemple/v31` (42), `brellstemple/v32` (2), `fungalforest/v31` (20), `lichencreep/v31` (11). Modifies `lichencreep/v0/487054.lua` (new local file), `lichencreep/v31/304132180.lua`, `lichencreep/v31/player.lua`. |

Key module facts:
- The three raid modules are self-contained singletons with 5-second heartbeats and hooks (`arrival`, `guide`, `parley`, `trade`, `spawn`, `hp`, `death`, `timer`, `door`, `combine_validate/success`, `forage`, `click`, `fungal_use`, `damage`). They read/write receipts through `rof2_dodh_scene_receipts.read_one` and call the new stored procedures via `Database(Database.Default):prepare(...)`.
- They spawn actors through `rof2_dodh_raid_runtime` (`spawn_owned`, `owned`, `in_instance`, `scope`, `member_target`, …) and gate dialogue with `rof2_por_progression.public/words`.
- **Local copies of `rof2_dodh_raid_runtime.lua`, `rof2_dodh_scene_receipts.lua`, `rof2_por_progression.lua` are byte-identical to upstream r70** — the Lua runtime underneath the new modules already exists here. Local `rof2_tier_one_raid*.lua`, `rof2_tier_two_raid*.lua` are also identical to upstream r70.
- Only `rof2_underfoot_tier67.lua` / `_data.lua` lag: the r66/r67 changes add the Tier 8 mask, hatchlings module wiring, and new mission data; they must be replaced with the r70 versions before T8/T9 scripts are installed (the new Coin scripts require `rof2_underfoot_tier67` at r70 because its `request`/`gatekeeper`/`contact` contract changed).
- `rof2_underfoot_tier8.lua`, `rof2_underfoot_hatchlings.lua` and the r70 `rof2_underfoot_tier67.lua` call `client:GetUnderfootTier8Mask()` and `client:CanEnterUnderfootPublicZone()`; those two Lua bindings are added by r66 (`zone/lua_client.cpp/.h`) and are absent locally.
- **Additional script dependencies outside the five commits (missing locally):** `lua_modules/achievement_native_delivery_handin.lua` (43 lines; required by `rof2_underfoot_tier8.lua` and `rof2_underfoot_hatchlings.lua`; depends on upstream commit `94e5f727` hand-in custody reconciliation, i.e. `ReconcileHandinTaskDeliveries` / `original_count` / `task_delivered_count` in `zone/npc.cpp/.h`, absent locally) and the `Lua_ItemInst::GetItemType` binding (upstream `zone/lua_iteminst.cpp`; called by `rof2_underfoot_hatchlings.lua:76`; absent locally). Other helpers the modules use (`rof2_dodh_scene_scope`, `rof2_dodh_raid_progress`, `rof2_arthicrex_*`, the three shared modules below) are present locally.
- Existing local v0 wrappers are byte-identical to the upstream parent: `brellsrest/v0/480108.lua`, `coolingchamber/v0/483054.lua`, `pellucid/v0/488083.lua`, `arthicrex/485001.lua`, `underquarry/v0/482186.lua` (2–5 lines each); only the upstream r68/r69/r70 edits need applying. `foundation/v0/486072.lua` and `lichencreep/v0/487054.lua` are new local files (r68/r70).
- Local-only **acknowledgement wrappers** from e6c2021b must be retired when the real content lands: `shiningcity/484102.lua`, `shiningcity/484053.lua`, `fungalforest/481071.lua`, `fungalforest/481093.lua`, `fungalforest/481120.lua`, `lichencreep/487046.lua`, `lichencreep/487053.lua`, `brellstemple/490061.lua`, `stonesnake/489007.lua` (each just `require("rof2_underfoot_tier89")`), plus `lua_modules/rof2_underfoot_tier89.lua` and the Gatekeeper text added to `rof2_underfoot_tier67.lua` in that pass. Upstream adds real handlers at `v0/` paths for the same NPCs; leaving both risks the flat wrapper shadowing the versioned script depending on quest-load order — verify and remove the wrappers in the same change.

### 2.3 Database migration batches

All five tags ship a **schema** file and a **catalog** file per batch (in `migrations/underfoot-*/`). The catalog is a single `START TRANSACTION` block of preimage guards followed by inserts/updates. Row counts below are content rows (an `INSERT … SELECT` zone copy counts once).

| Batch (DB files) | Guards | New schema objects | Catalog inserts | Catalog updates |
|---|---|---|---|---|
| t8 `UNDERFOOT-T8-R65-{ATTENDANCE-SCHEMA,CATALOG}.sql` | 386 | table `underfoot_tier8_attendance` (shared_task_id, task_id, character_id, instance_id; CHECK task_id IN 920144/920162/920170/920174) | tasks 14, task_activities 109, zone 4, dynamic_zone_templates 3, spawngroup 16, spawnentry 16, spawn2 16, loottable 6, lootdrop 6, loottable_entries 6, lootdrop_entries 6, npc_types 34, rule_values 1 (**237 rows**) | zone 1, spawn2 1 |
| t9 `UNDERFOOT-T9-R66-{…}.sql` | 230 | table `underfoot_hatchlings_attendance` (CHECK task_id IN 920166) | tasks 6, task_activities 51, zone 1, dynamic_zone_templates 1, npc_types 13, spawngroup 23, spawnentry 23, spawn2 23, loottable 1, lootdrop 1, loottable_entries 1, lootdrop_entries 14, ground_spawns 12, object 1, tradeskill_recipe 2, tradeskill_recipe_entries 10 (**183 rows**) | — |
| coin `UNDERFOOT-COIN-R67-{…}.sql` | 311 | 3 tables (`underfoot_brell_raid_events`, `underfoot_brell_raid_victories`, `underfoot_brell_coin_flags`) + `record_underfoot_brell_raid_event` procedure (7 args, roster validation, transactional) | zone 4, dynamic_zone_templates 4, spawngroup 5, spawnentry 5, spawn2 5, npc_types 43, loottable 3, lootdrop 24, loottable_entries 24, lootdrop_entries 66 (**183 rows**) | — |
| emblem `UNDERFOOT-EMBLEM-R68-{…}.sql` | 367 | 3 tables (`underfoot_emblem_raid_events`, `underfoot_emblem_raid_victories`, `underfoot_brell_emblem_flags`) + `record_underfoot_emblem_raid_event` procedure | zone 3, dynamic_zone_templates 3, spawngroup 3, spawnentry 3, spawn2 3, npc_types 52, loottable 4, lootdrop 32, loottable_entries 32, lootdrop_entries 86 (**221 rows**) | — |
| amulet `UNDERFOOT-AMULET-R69-{…}.sql` | 502 | 3 tables (`underfoot_amulet_raid_events`, `underfoot_amulet_raid_victories`, `underfoot_brell_amulet_flags`) + `record_underfoot_amulet_raid_event` procedure | zone 3, dynamic_zone_templates 3, spawngroup 4, spawnentry 4, spawn2 4, doors 4, object 4, npc_types 72, loottable 4, lootdrop 32, loottable_entries 32, lootdrop_entries 96, tradeskill_recipe 6, tradeskill_recipe_entries 34 (**302 rows**) | — |

Notable ID ranges and expectations:
- **r66** inserts tasks 920158–920161, 304129010–304129013, 920171–920173, 920162, 920144, 920174; DZ templates 920162/920144/920174 (zones 484/481/487 v1); zone copies 304129000–304129003; rule `Underfoot:EnableTier9Progression=true`; updates brellsarena (id 446) `min_status` 80→0 and spawn2 304062015 y/z.
- **r67** inserts tasks 304130001–304130005 + 920166, DZ 920166 (zone 489 v1), zone 304130400 (copy of 447), 23 spawngroups/spawns 304130200-322, ground_spawns 304130650+, object 304130680, recipes 304130700/701. It also expects the T8 rule row (`EnableTier9Progression=true`) and both rules true.
- **r68** inserts DZ 921210–921213 (zones 480/488/483/486 v31), zone copies 304131400–304131403, spawns 304131300–304131304, NPCs 304131100–304131160/304131120–127/304131130, caches 304131104/118/123, loot 304131500+/304131600+. It expects the four Tier 6/7 mission tasks enabled (920148/920157/920165/920153) and NPC 304130101 from r67.
- **r69** inserts DZ 921214–921216 (zones 482/485/487 v31), zone copies 304132400–304132402, spawns 304132300–304132302, NPCs 304132101–304132172, caches 304132119/139/159/179, loot 304132500+/304132600+. It expects r68/r67/r66 rows (zone 304131403, DZ 921213, spawn2 304131303, task 920174, NPCs 304130101/304130105).
- **r70** inserts DZ 921217–921219 (zones 481/490 v31 + 490 v32), zone copies 304133400–304133402, spawns 304133302–304133306, doors/objects 304133xxx, NPCs 304133100–304133193, caches 304133119/139/159/179, loot 304133500+/304133600+, recipes 304133720–304133725 + entries. It expects T8 tasks 920144/920170/920174, and Emblem rows 304132402/921216/304132302/304132119.

Release metadata (`tools/release/RELEASE-NOTES.md`, `release-inputs.json`; upstream `ROADMAP.md` in roadmap commits) is provenance only — do not port it into EQS.

## 3. The gameplay chain — what gates what

The chain is verified from the r70 Lua modules (`rof2_underfoot_*_data.lua`, `*_admission.lua`), the native key code in `zone/client.cpp`, and the catalogue ids. “Group progression” in the commit titles means the raids are gated by prior group-mission **attendance** plus per-character raid victories — the commits do not add new group missions.

### 3.1 Routes, receipts and gates

| Stage | Route | Zone (ver) | DZ template | Victory event → receipt table | Group attendance required (leader) | Gate / cache |
|---|---|---|---|---|---|---|
| Coin | Fippy's Revenge | brellsrest 480 (31) | 921210 | 304131001 → `underfoot_brell_raid_victories` | 920148 (Don't Fear the Destroyer), `underfoot_tier67_attendance` | cache NPC 304131104; giver 480108/spawn 131215 |
| Coin | The Unburrowing | pellucid 488 (31) | 921211 | 304131002 → same | 920157 (The Seeding Frenzy) | cache 304131118; giver 488083/spawn 132051 |
| Coin | The Beast Below | coolingchamber 483 (31) | 921212 | 304131003 → same | 920165 (Tasnise Underbelly) | cache 304131123; giver 483054/spawn 131627 |
| Coin→Emblem | Masked Invaders | foundation 486 (31) | 921213 | 304132001 → `underfoot_emblem_raid_victories` | 920153 (The Search for Saunk) + **3 Coin wins + Coin flag** | cache 304132119; giver 486072/spawn 134438 |
| Emblem | The Wrath of Brath | underquarry 482 (31) | 921214 | 304132002 → emblem victories | 920136 (Scent of a Woman), tier67 | Coin wins 3; cache 304132139; giver 482186/spawn 134922 |
| Emblem | Cliknar Hive Guardians | arthicrex 485 (31) | 921215 | 304132003 → emblem victories | 920140 (To Serve Sporali), tier67 | Coin wins 3; cache 304132159; giver 485001/spawn 133703 |
| Emblem | The Cliknar Queen | arthicrex 485 (31) | 921215 | 304132004 → emblem victories | 920140, tier67 | Coin wins 3; cache 304132179 |
| Emblem→Amulet | A Cunning Plan | lichencreep 487 (31) | 921216 | 304133001 → `underfoot_amulet_raid_victories` | **920174 (Bonfire of the Adherents), `underfoot_tier8_attendance`** + Emblem wins 4 + Emblem flag | cache 304133119; giver 487054/spawn 150681 |
| Amulet | The Fungal Corruption | fungalforest 481 (31) | 921217 | 304133002 → amulet victories | **920144 (The Fungal Bloom), tier8** + Emblem wins 4 + Emblem flag | cache 304133139; giver 481094/spawn 150085 |
| Amulet | Brell's Trials (Trial of Deconstruction, Trial of Creation) | brellstemple 490 (31) | 921218 | 304133003 and 304133004 → amulet victories | **920170 (Fire In The Hole), tier8** + Emblem wins 4 + Emblem flag | caches 304133159 / 304133179; giver 490060/spawn 149748 |
| Amulet | An Audience with Brell Serilis | brellstemple 490 (32) | 921219 | (no receipt in r70 — Audience raid is r71, out of scope) | **920170, tier8** + Emblem wins 4 + Amulet wins 4 (both trials) + Amulet flag | zone/gate only; giver 490060/spawn 149748 |

Victory and flag mechanics (all in `zone/client.cpp`, `zone/corpse.cpp`, `zone/client_packet.cpp`, `zone/zoning.cpp`):

- **Per-character receipts:** each raid's Lua module calls `record_underfoot_<chain>_raid_event(dz, uuid, template, event, instance, count, members)`; the stored procedure locks the expedition row, inserts one `raid_events` row with `cache_opened=0`, and inserts one `raid_victories` row per character on the physical roster. Each member's own row is required — a leader cannot redeem for the group.
- **Keys:** caches spawn 6–9 copies of the key item: Coin **88391** (click effect **7651**), Emblem **88392** (**7652**), Amulet **88393** (**7653**). Looting a key stamps custom data on that item instance (`underfoot_brell_victory`=DZ UUID for Coin; `underfoot_emblem_victory` / `underfoot_amulet_victory`=`DZ UUID:event_id` for Emblem/Amulet). The stamp requires the cache's `cache_opened=1` and the looter's victory row; a failed stamp rejects the loot and leaves the item on the corpse.
- **Redemption:** right-clicking (or the item-click packet) is intercepted in `Handle_OP_ItemVerifyRequest` / `Handle_OP_CastSpell`. The handler validates the marker, starts a strict DB transaction, inserts the character's `underfoot_brell_{coin,emblem,amulet}_flags` row selecting from the victory table, atomically deletes the inventory row with matching custom data, commits, removes the item, and prints the yellow message. All checks are fail-closed; GMs / dead / zoning / stunned / casting / wrong-slot / wrong-charges paths either return quietly or message the player.
- **Access gates:** `CanEnterUnderfootBrellRaid` gates entry to each keyed raid zone (`KeyedRaid(zone, version)`): Coin/Emblem/Cunning/LichenCreep use coin flags, Emblem raids and Fungal/Trials use emblem flags, Temple v32 (Audience) requires amulet flags plus both amulet trial wins (304133003 + 304133004). `zoning.cpp` applies the gate in `Handle_OP_ZoneChange` and in `CanEnterZone` for versioned entry.
- **Lockouts:** 5 days (Coin `5*24*3600` in its admission module; Emblem/Amulet `5*86400`). Admission modules compute active lockouts from `raid_events.won_at` over `raid_members`; the record procedures do not clean old rows — receipts accumulate.
- **Raid size / leader:** all raid admission modules require an unassigned **raid leader**, a raid roster of **6–54** members (SQL count on `raid_members`), and use `CreateExpeditionFromTemplate`.

### 3.2 The two hard dependencies visible in that table

- **Tier 8 must be complete for Emblem/Amulet:** Cunning's leader check reads `underfoot_tier8_attendance` for 920174; Fungal reads it for 920144; Trials/Audience read it for 920170. `underfoot_tier8_attendance` only gets rows from r66 completion archiving, and 920170 is **Fire In The Hole**.
- **Tier 8 itself requires Fire In The Hole:** `Tier8Victories` = {920162, 920144, 920174, **920170**}; `CompleteTier8` is all four bits. r66's zone gates need the Tier 6/7 mask, and Tier 9's Convorteum gate needs the Tier 8 mask + Kill the Hatchlings. Without a working Fire In The Hole there is no complete Tier 8 mask and no Amulet trials path.

### 3.3 Existing EQS custom Underfoot raid chain vs upstream r68–r70

| Content | Local EQS custom chain (already shipped) | Upstream r68–r70 chain |
|---|---|---|
| Fippy's Revenge / The Unburrowing / The Beast Below | World events (open raids; 72h global cooldown) with chests 480250/488250/483150; Coin 88391 drops; `brellsrest/480200.lua`, `480210.lua`, `pellucid/488200/488210.lua`, `coolingchamber/483100/483110.lua` | Zone-version-31 expeditions, templates 921210/921211/921212, per-character victory receipts, Coin stamped at cache loot and right-click redeemed |
| Masked Invaders | `foundation` v1 Lua expedition from `brellsrest/486200.lua` (Coin hand-in; old mission 304000) | `foundation` v31 template 921213, event 304132001, Coin flag + 920153 attendance |
| The Wrath of Brath | `underquarry` v1 Lua expedition from `brellsrest/482400.lua` (Coin hand-in; old mission 304001) | `underquarry` v31 template 921214, event 304132002, Coin wins + emblem flag |
| Cliknar Hive Guardians / The Cliknar Queen | `arthicrex` v1 and v2 Lua expeditions from `brellsrest/485210.lua` (Coin hand-in; old mission 304002) | `arthicrex` v31 template 921215, events 304132003/304132004, emblem flag |
| A Cunning Plan | `lichencreep` v1 Lua expedition from `brellsrest/487100.lua` (Emblem hand-in; old mission 304003) | `lichencreep` v31 template 921216, event 304133001, Emblem flag + Tier 8 attendance (920174) |
| The Fungal Corruption | `fungalforest` v1 Lua expedition from `brellsrest/481200.lua` (Emblem hand-in; old mission 304004) | `fungalforest` v31 template 921217, event 304133002, Emblem flag + Tier 8 attendance (920144) |
| Trial of Deconstruction / Trial of Creation | `brellstemple` v1 / v2 Lua expeditions from `brellsrest/490100.lua` (Emblem/Amulet hand-in) | `brellstemple` v31 template 921218 named `Brell's Trials`, events 304133003/304133004, Emblem flag + Tier 8 attendance (920170) |
| An Audience with Brell Serilis | `brellstemple` v3 Lua expedition from `brellsrest/490100.lua` (Amulet hand-in; `uf.prog.brell_audience`) | `brellstemple` v32 template 921219, Amulet flag + both trials + Tier 8 attendance (920170) |
| The Convorteum | `convorteum` v1 Lua expedition, 7 stages, from `brellsrest/480260.lua` (Amulet hand-in) | r72 Convorteum raid progression (out of scope for r70) |

**What is compatible:** no DB row collision (upstream inserts only new IDs; local uf raids are Lua-created expeditions, old missions 304000–304004 and templates 6200–6204 remain untouched); local uf rewards/flags live in buckets (`uf.prog.*`) and world data buckets, not in the new receipt tables; the shared items already carry the click effects upstream expects (all item guards pass).

**What collides or needs care:**
1. **Product/progression duplication:** the same items and raid names drive two unrelated progression states (local buckets vs upstream receipt/flags). Existing players' local progress is not credited by upstream's gates; dropping a Coin from either source can be used in either system. A replace/coexist decision (D0) is unavoidable.
2. **Script resolution:** `quest_parser_collection.cpp:976-989` resolves per zone version in this order: `quests/<zone>/v<N>/<npc_id|npc_name|...>` → `quests/<zone>/<npc_id|npc_name|...>` → global → `default`s. So adding upstream `v0/`, `v1/`, `v31/`, `v32/` dirs does **not** hide local root scripts for different NPC IDs — local custom `v1` raids would keep their scripts via the root fallback. But any NPC that has both a local root script and an upstream version-dir script for the same version is shadowed (upstream wins in that version). Audit before landing: local root scripts in `fungalforest`, `lichencreep`, `brellstemple` (v1/v2/v3 local raids) vs upstream `v1` files added by T8 (`fungalforest/v1/3041291xx`, `lichencreep/v1/3041291xx`, `brellstemple/v1/490912.lua`) and `v31/v32` files; confirm no shared NPC IDs. Local root `player.lua`-style hooks vs upstream `v31/player.lua`/`v32/player.lua` also need checking (upstream r70 adds player.lua under v31/v32, which apply only to those versions).
3. **Same zone/version sharing:** e.g. `brellstemple` v1 would host both the local Trial of Deconstruction expedition and upstream Fire In The Hole (T8 template 920170); `fungalforest` v1 and `lichencreep` v1 similarly host a local custom raid and a T8 mission on the same zone/version. Instances are independent DZs and NPC IDs differ, but a single spawngroup/zone spawn table is shared by version, so spawned world NPCs and ambient v1 spawns (483/589 rows) appear in both expeditions. Verify no actor IDs/quest globals/spawn conflicts.
4. **Old vs new Tier 6/7 missions:** local chain gates on 304000–304004; upstream gates on 920136–920165 + 920144/920162/920170/920174 attendance. Both mission sets are live/enabled (v559 added the 920xxx set). Progress does not transfer between them.
5. **Title/message ambiguity:** two NPCs/scripts can speak about “Coin of Brell” / “Masked Invaders” with different mechanics (hand-in vs right-click). Label or retire one side per D0.

**Options for D0:** (a) **Replace** the local chain with upstream r68–r70: retire the 36 `uf_progression`-dependent scripts + `uf_progression.lua`, old missions 304000–304004/templates 6200–6204/related spawns (live-player impact; decide how to handle existing `uf.prog.*` buckets), and keep the new receipt-based chain; cleanest single progression, largest content removal. (b) **Coexist:** keep local chain and add upstream chain as a parallel system; technically feasible after a script/actor overlap audit, but duplicate names/keys will confuse players unless clearly separated in dialogue/rewards. (c) **Keep local, skip upstream raids:** port only Phases 0–3 (Fire/Tier 8/Tier 9 group content and prerequisites) or defer the raid commits until a replacement is designed; avoids duplication but leaves the task's raid chain unported. (d) **Adapt upstream scripts to the local model** (or vice versa): heavy fork, not recommended.

---

## 4. Local gap, drift and preflight results

### 4.1 Local snapshot (measured 2026-12-22 ~23:10–23:25 ET)

- Repo: `main` at `a93c05a5`; working tree is dirty with another session's evolving-item work (uncommitted edits under `common/evolving_items.*`, `inventory_profile.*`, `item_instance.*`, `shareddb.cpp`, `zone/inventory.cpp` plus scratch dirs). Do not fold that work into a port branch and do not allocate its version.
- DB: `db_version = (engine 9332, custom 594)`; `common/version.h` gate 594; manifest max 594 (`20261222_evolving_orphan_clones_v594`); **next free 595**.
- Existing Underfoot objects: `underfoot_tier67_attendance` only. No `underfoot_tier8_attendance`, `underfoot_hatchlings_attendance`, `underfoot_brell_*`, `underfoot_emblem_*`, `underfoot_amulet_*`. Task counts: 0 in `304131000–304134000`; 83 tasks in `920100–920250` (the Tier 6/7 block, none 920166–920174).
- Rules: `Underfoot:EnableTier8Progression=true` (live row, added by v559); **no** `Underfoot:EnableTier9Progression` row; compiled default for both is false (`common/ruletypes.h` Underfoot category). `Character:MaxLevel=85` is live, so the cap is already 85 (the level-100 reference in `docs/underfoot-tier67-port.md` is stale). Tier 6/7 tasks have `min_players=1` (v560).
- Zone rows: all Underfoot zones v0 exist. v1 rows exist for 480/483/488/486/482/485 (custom IDs 304128000–304128005, v559) and stock v1 rows exist for 481/484?/486/482/485/487/490/491 (see §4.4). 484 v1 is absent; 481 v1 = 9118, 487 v1 = 9117, 490 v1 = 9119 (stock, safe points differ from upstream's copies). 489 v1 absent; 491 v0 exists (448) and 491 v1 = 9116; 492 v0 exists (446) with `min_status=0`.
- Underfoot docs: `docs/underfoot-tier67-port.md` (deployed v559/v560), `docs/underfoot-tier89-gap.md` (open gap; authoritative for the pre-r66 state but now superseded on availability: r66/r67 server and DB releases exist and are pinned above).

### 4.2 Server file drift map (upstream parent `49b532c` → local)

“Drift” is the size of the upstream-parent-vs-local diff (numstat, add+delete) — a proxy for how much of a patch will apply cleanly. For files above ~1,000 lines of drift, re-author the hunks against local code instead of applying the upstream diff.

| Upstream file | Local | Drift vs parent | r66–r70 touches | Port action / risk |
|---|---|---|---|---|
| `common/ruletypes.h` | present | ~894 | r66 +1 rule | trivial insert; keep local categories |
| `common/shared_task_completion.h` | present | ~45 | r66, r67 | medium: merge tier enum/attendance-table switch into local `Archive()`; preserve local request/solo changes |
| `common/underfoot_progression.h` | present (116 lines vs 192 parent) | ~106 | r66 +96/−10, r67 small | **high**: upstream adds Tier 8/9 arrays, masks, request gating; local has custom `RequestProof`/`MatchesRequest` and solo semantics. Merge by hand; keep local proof struct and add upstream `Victory`/`Tier8Victories`/`Tier8Requests`/`Hatchlings*`/`UnderfootTier` logic |
| `world/shared_task_manager.cpp` | present | ~1,437 | r66, r67 | **high**: local v560 solo admission and proof handling differ; re-apply upstream T8/T9 request/gates inside local control flow |
| `world/shared_task_world_messaging.cpp` | present | ~100 | r66 | medium: proof trailer path; keep local proof wire format |
| `zone/task_client_state.cpp` | present | ~1,287 | r66, r67 | high: `RequestRequiringProof`, proof payload, 920166 reward-class line |
| `zone/zoning.cpp` | present | ~449 | r66, r67, r68, r69, r70 | high: Underfoot zone gate block exists locally (v559); upstream moves to `CanEnterUnderfootPublicZone`, adds versioned raid gate helpers; splice carefully |
| `zone/client.h` | present | ~1,191 | r66, r68, r69, r70 | medium: add getters + key methods; local lacks `RejectInventorySessionAdmission` member storage |
| `zone/client.cpp` | present | ~7,148 | r66 (Fire), r68/r69/r70 (keys) | **very high**: re-author. Add key methods near the file tail (local has no Fire/NativeRunTerminal code); the Coin redeem calls `FirePersonalOccurrenceSource::NativeInventoryFence::SlotAllowed` and `RejectInventorySessionAdmission`, which do not exist locally — either port the Fire fence + session rejection or replace with a local slot/inventory validation |
| `zone/client_packet.cpp` | present | ~5,095 | r68, r69, r70 | high: intercept OP_CastSpell/OP_ItemVerifyRequest at local equivalents (`Handle_OP_CastSpell`, `Handle_OP_ItemVerifyRequest`) |
| `zone/corpse.cpp` | present | ~500 | r68, r69, r70 | medium: add key-loot marker check before existing loot flow |
| `zone/attack.cpp` | present | ~3,387 | r68 (Undying rune), r69 (MaskedGreken heal) | medium: insert two small `NPC::Damage` blocks; local `NPC::Death` also lacks the generic RoF cache guard (Phase 0) |
| `zone/tradeskills.cpp` | present | ~1,094 | r70 (Creation recipes) | medium: inject `IsCreationRecipe` station check in `HandleCombine` and `HandleAutoCombine`; text/API may differ locally (verify `GetTradeskillObject`, `worldcontainer`, `station->GetDBID`) |
| `zone/rof_tier_one_raid.h` | present, **byte-identical to parent** | 0 | r68 (tier6 + 3 caches), r69 (tier7 + 4), r70 (tier8 + 4) | low: header updates apply directly; requires the generic cache C++ (Phase 0) to exist |
| `zone/underfoot_brell_raid.h` | **missing** | new | r68 adds, r69/r70 extend | low: add final r70 version (constants/helpers); all three commits’ hunks assume it |
| `zone/lua_client.cpp` / `.h` | present | ~1,683 / ~208 | r66 adds two bindings | low: insert near local `GetUnderfootTier67Mask` and registration |
| `zone/npc.cpp` | present | ~2,529 | r66 (Fire/T8 appearances) | high to port faithfully (Fire-coupled); could be deferred only if T8 Fire actors are otherwise handled |
| `zone/spells.cpp` | present | ~2,498 | r66 (Bonfire rescue cast) | high (Fire/native context around `SpellOnTargetWithBindingContext`); needed for Bonfire mission |
| `zone/fungal_item_source_impl.inc` | **missing** | new-to-local | r66 modifies Deagus spore trade | only after Fire170 native subset is brought in |
| `world/fungal_item_world_source*`, `common/fire_*`, `common/fungal_*`, `zone/fire_*`, `zone/fungal_*` | **missing** (49 files, ~5,900 lines at parent; local only has unrelated `fellowship_campfire.*`) | — | Fire170 baseline, not a target commit | Phase 1; prerequisite for r66 Fire hunks |

Generic RoF raid-cache receipts (Phase 0; upstream r58–r62, e.g. `cb1e88b`, `7d03584`, `df1af55`, `423d82a`): local `zone/dynamic_zone.cpp` `CanClientLootCorpse` has no `RofTierOneRaid::FindCache` branch; `zone/client.cpp` `HandleLDoNOpen` (local line 7402; the upstream report shortens it to HandleLDOpen) has no cache-claim/`cache_opened` logic; `zone/attack.cpp` `NPC::Death` has no `RofTierOneRaid::FindCache` guard. Local `zone/rof_tier_one_raid.h` already contains the parent's 38 caches, and `ClaimRof*RaidVictory` exists (`client.cpp:9414–9436`), so ~200–250 lines are the missing glue (client.cpp/exports aside).

### 4.3 Quest drift (summary; details in §2.2)

- 254 distinct quest files touched: 247 are new paths and 7 exist locally (5 v0/root givers + the 2 `tier67` module files; all 7 merge without conflicts). 16 are lua_modules (14 new + 2 modified). Directories created: `brellsrest/v31`, `pellucid/v31`, `coolingchamber/v31`, `arthicrex/v31`, `underquarry/v31`, `lichencreep/v31`, `foundation/v31`, `brellstemple/v31`, `brellstemple/v32`, `fungalforest/v31`, plus `shiningcity`/`stonesnake` trees from T8/T9 and `*_/v1` scripts.
- Existing v0 scripts modified by r68/r69 are byte-identical to parent locally; the only merge conflicts are local acknowledgement wrappers (retire) and `foundation/v0/486072.lua` / `lichencreep/v0/487054.lua` (net-new locally).
- Three shared runtime modules the new Lua modules depend on are **identical** locally to r70; no Lua runtime port needed.

### 4.4 Preflight: what the upstream guards say about the live DB

| Batch | Guards | Pass now | Fail now | Wait for schema | Failing guards (all) |
|---|---|---|---|---|---|
| r66 T8 | 386 | 371 | 14 | 1 (`underfoot_tier8_attendance`) | **Fire170 (8):** tasks 920167–920170; DZ 920170; spawn2 304062015; spawnentry 304062013→490910; spawn2 304062013 preimage. **EQS drift (6):** brellsarena min_status=80; zone 481/487/490 v1 expected absent; spawn2 expected absent in fungalforest v1 (483 existing) and lichencreep v1 (589 existing) |
| r67 T9 | 230 | 228 | 1 | 1 (`underfoot_hatchlings_attendance`) | `rule_values … EnableTier9Progression='true'` (r66 inserts it) |
| r68 Coin | 311 | 307 | 1 | 3 (`underfoot_brell_*`) | `npc_types id=304130101` (r67) |
| r69 Emblem | 367 | 358 | 6 | 3 (`underfoot_emblem_*`) | zone 304131403, DZ 921213, spawn2 304131303 (r68); task 920174 (r66); npc_types 304130105, 304130101 (r67) |
| r70 Amulet | 502 | 492 | 7 | 3 (`underfoot_amulet_*`) | tasks 920174, 920144, 920170 (r66; 920170 is Fire); zone 304132402, DZ 921216, spawn2 304132302, npc_types 304132119 (r69) |
| **total** | **1,796** | **1,756** | **29** | **11** | |

Reading: of the 29 failures, 8 are Fire170 and 15 are cross-batch ordering; those 23 clear as the batches land **in order r66 → r67 → r68 → r69 → r70** (r68 needs r67's NPC 304130101; r69 needs r68/r67/r66; r70 needs r69/r66). The remaining 6 are EQS drift to adapt up front. This is a dependency chain, not a content collision.

**EQS drift adaptations (all in r66; r67–r70 guards otherwise pass once earlier batches are in):**

| Row | EQS now | Upstream r66 intent | Required adaptation |
|---|---|---|---|
| zone 481 v1 (fungalforest) | id 9118, safe 2704,233,342 | guard expects absent; inserts 304129001 copied from zone 5882 with safe −829,−899,86.68879, maxclients 6 | keep 9118; update safe_x/y/z/heading + maxclients (and any other copied-over fields) to upstream's values; skip insert + absence guard |
| zone 487 v1 (lichencreep) | id 9117, safe 94,−1270,−5 | guard expects absent; inserts 304129002 copied from 5883 with safe 140.7647,−331.4853,−69.47339 | same (keep 9117) |
| zone 490 v1 (brellstemple) | id 9119, safe 1,43,3 | guard expects absent; inserts 304129003 copied from 5881 with safe 0,0,−25.49954 | same (keep 9119) |
| zone 484 v1 (shiningcity) | absent | insert 304129000 copied from 5884 with safe 121,658,51.65738 | insert as upstream (no conflict) |
| zone 492 v0 (brellsarena) | id 446, `min_status=0` | guard expects `min_status=80`, then `UPDATE … SET min_status=0` | guard/update are no-ops on EQS; replace with an assertion that final `min_status=0` (do not force 80 first) |
| spawn2 v1, fungalforest 481 | 483 stock v1 rows exist | guard expects 0 v1 spawns; inserts 7 new spawn2 rows 304129151/157–162 (map T8 actors) | keep existing 483 rows; skip the absence guard; insert the 7 new rows (IDs free); assert only the new rows are absent beforehand |
| spawn2 v1, lichencreep 487 | 589 stock v1 rows exist | guard expects 0 v1 spawns; inserts 4 new spawn2 rows 304129152/163–165 | keep existing 589 rows; skip absence guard; insert the 4 new rows |
| spawn2 v1, brellstemple 490 | 99 stock v1 rows exist | Fire170 adds 30 spawn2 304062000–304062029 | no r66 absence guard for 490 spawn2; insert 30 Fire rows; total 129 in v1 |

Consequence to verify (not a guard failure): Underfoot **v1** missions will run in zones that already carry stock v1 spawn populations (481: 483, 487: 589, 490: 99, plus T8/Fire additions), whereas upstream's r66-created v1 zones were empty apart from the new content. No other v1 objects exist (0 instance_list / dynamic_zone_templates / doors for 481/487/490 v1, 0 zone_points v1 per DB audit), so the difference is extra ambient spawns only — check spawn caps, encounter interference, and instance copy behaviour during live QA. Do **not** insert T8's duplicate zone rows 304129001–304129003: `zone` has no unique (zoneidnumber,version) index, and `ZoneStore::GetZone` returns the first row, so the new rows would likely be shadowed by 9118/9117/9119.

All other zone copies are new versions (r67 inserts 489 v1 from 447; r68 inserts 480/488/483/486 v31; r69 inserts 482/485/487 v31; r70 inserts 481 v31, 490 v31, 490 v32 — all absent locally today).

**Rules adaptation:** r66 guards `Underfoot:EnableTier8Progression='true'` (already true live), guards that no `EnableTier9Progression` row exists, then inserts it `true`. r67 guards both true. Two subtleties: (1) Boot order is normally safe — `CheckDbUpdates` runs before injected rules seed new compiled rules (`world_boot.cpp:238-255,347` per workflow audit), so the absence guard sees no row on the intended boot and the insert wins. But once the new rule is compiled, a boot with the new binaries before the migration (or an out-of-band apply) can auto-register it as `false`; make the r66 migration accept absent-or-`false` and upsert to `true` (or update the false row), and assert final value `true` in the post-check. (2) Upstream records Tier 8 attendance only when the Tier 9 rule is true (`tier8 = tier8_mission && RuleB(Underfoot, EnableTier9Progression)`), so the chain cannot run with the rule off unless that condition is also changed. Note what is **not** rule-gated: Hatchlings request/archive and all Brell raid admission (flag tables/attendance only). Changing a rule at runtime needs `#rules reload` or a boot (zones cache rules).

### 4.5 Missing prerequisites in detail

**A. Fire170 baseline (phase 1).**
- Upstream history: the Fire feature landed through many 2026-11-05/06 commits and was integrated in `fa538a3` (“Integrate completed RoF2 features and deployed native source for release”, 2026-11-06); r70's tree carries the result. At parent `49b532c` the Fire/fungal family is **49 files / ~5,900 lines** under `common/`, `world/` and `zone/` (plus `fellowship_campfire.*` which is unrelated and already local). T8 touches 4 of the shared/Fire files; Coin/Emblem/Amulet call the Fire inventory fence in the new redeem code.
- DB artifacts live in the DB repo at `migrations/underfoot/fire170/`: `foundation/` (DDL for `rof2_fire_construct_death_receipts`, `rof2_fire_run_actions`, `rof2_fire_run_item_origins` — three tables, currently `.sql.disabled`), `release/target-rows.json` (254 rows / 17 tables: 4 tasks 920167–920170, 31 activities, DZ 920170, 9 rewards + 4 sets/sources + 9 options + 9 option entries, 13 loottables/drops + entries, 25 `npc_types` 490900–490924, 30 `spawngroup`/`spawnentry`/`spawn2` 304062000–304062029, 6 doors 304062000–304062005), the activation step (30 enable flags on tasks/rewards/sets/sources/options), the Font door 35650 update (`keyitem=47759, nokeyring=1, lockpick=32767, disable_timer=0, close_timer_ms=30000`), and the five-item reward type correction. The T8 catalog additionally moves spawn2 304062015 and expects tasks 920167–920170 enabled=1.
- Local `reference/external-eqemu-database/repo/migrations/underfoot/fire170/` has an **older snapshot** of these artifacts (analysed in `docs/underfoot-tier89-gap.md` §4.1, which calls it staging with `native_gameplay_acceptance: false`). Upstream's current snapshot has progressed (release-state `…ACTIVATED_CORRECTED_MATCHED_CACHE_AND_ADMISSION_RELEASED`); use the r66 full seed or the current `migrations/underfoot/fire170` materials, not the stale local copy, and re-verify what state the r66 guards expect (they encode the activated state).
- Live DB has none of the Fire rows. The six EQS drift differences above (three zone rows, brellsarena state, two existing v1 spawn populations) are independent of Fire.

**B. Generic RoF raid-cache receipt C++ (phase 0).**
- Upstream introduced it in r58–r61: `cb1e88b` (Tier 1), `7d03584` (Tier 2), `df1af55` (Tier 3), `423d82a` (Corrupted ToV) — `zone/client.cpp` cache claim/`cache_opened` update/cache death handling in `HandleLDoNOpen` (local line 7402; the upstream analysis shortens the name; about 200 lines), `zone/dynamic_zone.cpp` `CanClientLootCorpse` cache gate, `zone/attack.cpp` `NPC::Death` `FindCache` guard, plus `client.h`/`lua_client.*` bindings. Local has the header (38 caches, identical to parent) and the currency claim path, but none of the cache-open code; hence `cache_opened` would never become 1 for Underfoot caches and every key mark would fail closed.

**C. Small helpers referenced by the key code but absent locally.**
- `FirePersonalOccurrenceSource::NativeInventoryFence::SlotAllowed(&m_inv, slot)` — `common/fire_native_inventory_fence.*` (part of the Fire integration family).
- `Client::RejectInventorySessionAdmission()` / `m_inventory_session_rejected` — added by the RoF2 housing/mercenary integration (`561b49c2`, `af6393cd`, `b10fe81d`), absent locally. Either bring this small member/logic over or adapt the redeem failure path (strict transaction + delete + kick/reload) to local inventory handling. Do not silently drop the post-commit inventory reload protection without stating it.
- `GetUnderfootTier8Mask` / `CanEnterUnderfootPublicZone` C++ getters and Lua bindings: part of r66 itself, not separate prerequisites.

**D. Missing Lua/native hand-in helpers required by the new scripts (not in r66–r70).**
- `lua_modules/achievement_native_delivery_handin.lua` (43 lines, absent locally; present upstream at parent): `rof2_underfoot_tier8.lua` and `rof2_underfoot_hatchlings.lua` require it. It depends on upstream `94e5f727` hand-in custody reconciliation; local `zone/npc.cpp/.h` lacks `ReconcileHandinTaskDeliveries`, `original_count`, `task_delivered_count`.
- `Lua_ItemInst::GetItemType` (upstream `zone/lua_iteminst.cpp`): called by `rof2_underfoot_hatchlings.lua:76`; absent locally.
- Both are small but must be added to the Phase 2/3 scope explicitly; without them the T8/T9 modules fail at load or at runtime.

### 4.6 Local customisations the port must preserve / decide on

- **Solo/low-pop request pipeline (v560):** local `common/underfoot_progression.h` carries a custom `RequestProof` trailer + `MatchesRequest`; `world/shared_task_manager.cpp` accepts 1–6 members for Tier 6/7 missions (upstream requires 3–6 and `request.members.size() < 3` in the proof path); `world/shared_task_world_messaging.cpp` and `zone/task_client_state.cpp` carry the proof between zone and world; `zone/zoning.cpp` `CanRequestUnderfootMission` validates proof fields + static giver/spawn/zone. r66/r67 overwrite these same regions upstream. The port must re-apply the solo rule and proof format for Tier 8/9 (or explicitly drop it for those tiers, decision D3).
- **Rule staging:** `EnableTier8Progression` live true; `EnableTier9Progression` new (default false). Upstream's r66 catalog turns Tier 9 on immediately. Note that upstream's `RecordSharedTaskCompletion` only records **Tier 8 attendance** when `EnableTier9Progression` is true (`tier8 = tier8_mission && RuleB(Underfoot, EnableTier9Progression)`), so leaving Tier 9 off while expecting Emblem/Amulet to work is not viable without a code change. EQS practice (SoD slices, gap-doc work) is rules off until live-verified; decision D2.
- **Zone rows:** keep EQS IDs for 481/487/490 v1 and 492 v0; do not import upstream duplicate rows (D4). Existing custom zone rows 304128000–304128005 are referenced by v559 content and must not be renumbered.
- **Retire/keep acknowledgements:** delete the nine flat wrappers + `rof2_underfoot_tier89.lua` + the tier89 Gatekeeper text when real T8/T9 scripts land (they are local-only and would otherwise shadow/conflict).
- **Local custom Underfoot raid chain (`uf_progression.lua` + 36 scripts, old missions 304000–304004, templates 6200–6204, `uf.prog.*` buckets):** already live; shares key items 88391–88393 and raid names with upstream (§3.3). Do not delete, shadow, or silently override it; D0 decides replace/coexist/skip. Any retirement must remove from staging and runtime and must not drop existing `uf.prog.*` player state without a migration plan.
- **Existing v31 quests?** Local has no `brellsrest/v31`, `pellucid/v31`, etc. (only flat `v0` wrappers and `tier67` modules); the new directories are clean additions. `shiningcity/`, `stonesnake/`, `convorteum/`, `brellstemple/v*` are either absent or only the acknowledgement flat files — verify no other local custom scripts occupy the new NPC ids (a full path collision check is part of execution preflight).

---

## 5. Port plan — phases, changes and acceptance

Each phase is one commit on `main` (feature granularity per AGENTS.md), with its own DB version(s), dated SQL twin, rollback twin, receipts JSON, doc update and verification record. **Activation order is Phase 1 → 2 → 3 → 4 → 5 → 6; code development of Phases 0, 1 and 4–6 can proceed in parallel with Phases 2–3. Phase 4 is gated on maintainer decision D0** (the existing custom `uf_progression` raid chain, §0.2/§3.3). Do not collapse them into a single commit: each phase is independently testable and revertible, and Phase 1 (Fire) in particular is large enough to warrant its own review.

**Version placeholders:** assuming the next free version at execution is `N` (595 at measurement; another session had uncommitted work at 594 and was still committing), the plan needs six content versions: `vN` Fire170, `vN+1` T8, `vN+2` T9, `vN+3` Coin, `vN+4` Emblem, `vN+5` Amulet. If the implementer prefers mirroring upstream's schema/catalog split, double to 11 (Fire split schema+content counts as 2, each batch 2). Re-grep the manifest and `db_version` immediately before claiming each number, and set `CUSTOM_BINARY_DATABASE_VERSION` to the last one in the same commit series.

### Phase 0 — Generic RoF raid-cache receipt C++ (prerequisite, no DB change)

**Why:** sets `cache_opened=1` on raid event rows when a cache is opened, fences cache looting to characters with a victory row, and lets the key marker code succeed. Without it every Underfoot key fails closed.

**Upstream source:** r58–r62 commits `cb1e88b` (Tier 1), `7d03584` (Tier 2), `df1af55` (Tier 3), `423d82a` (Corrupted ToV). Take the **final r70 form** of these hunks so the tier 6–8 cache entries added by r68–r70 work without further edits.

**Changes (adapt to local code; do not apply patches):**
- `zone/client.cpp` `HandleLDoNOpen` (~local line 7402): add the cache-open branch — locate `RofTierOneRaid::FindCache(target->GetNPCTypeID())`; validate DZ (expedition, zone/version/name, non-expired, member + database member, `dodh_raid:occurrence` = DZ UUID); atomically claim `cache_opened` for the opener in the event/victory tables (event_id branch); remember `rof_raid_dz`/`rof_raid_cache_entity`; on `target->Death` set the loot event; on missing corpse release the claim.
- `zone/dynamic_zone.cpp` `DynamicZone::CanClientLootCorpse` (local line 1366): before lockout checks, deny looting cache corpses unless the character has a victory row with `cache_opened=1` in the cache's event/victory tables.
- `zone/attack.cpp` `NPC::Death` head: if the dying NPC is a RoF/Underfoot cache (`RofTierOneRaid::FindCache(GetNPCTypeID())`) and not a legitimate open, return false so ordinary combat cannot destroy the cache.
- `zone/client.h` (if the helper declarations from upstream r58–r62 are not already local), `zone/lua_client.cpp/.h` (only if any `Claim*` bindings are missing locally — verify with `git grep ClaimRof`).

**Guardrails:** the hunks must be driven by `RofTierOneRaid::Cache::EventTable()/VictoryTable()/CacheField()/event_id` (which r68–r70 extend), not hard-coded `rof_tier_one_raid_victories`; local `zone/rof_tier_one_raid.h` is already the parent version and is byte-identical so r68–r70 header diffs will layer cleanly.

**Acceptance:** compiles with no DB content changes; an existing RoF-tier raid cache still opens/records as before (static review + optional existing-content test); after r68–r70, opening an Underfoot cache should set `cache_opened=1` and stamp keys. **Rollback:** revert commit.

### Phase 1 — Fire170 baseline (`vN`)

**Why:** supplies every row r66's guards/scripts and the Amulet/Fire gating depend on, and the native Fire code in which r66's hunks live.

**Source:** upstream `49b532c` tree for native source (integrated by `fa538a3` and the 2026-11-05/06 Fire commits); DB repo `migrations/underfoot/fire170/` (foundation DDL, `release/target-rows.json`, activation/reward corrections) or the r66 full seed `PEQ-RoF2-full-2026-12-13-underfoot-t8.zip` for the activated rows. The local `reference/external-eqemu-database/.../fire170` copy is an older snapshot — do not use it as the data source without diffing against current upstream.

**Server changes:**
- Add the Fire/fungal native family: 49 files / ~5,900 lines at parent (`common/fire_*`, `common/fungal_*`, `world/fungal_*`, `zone/fire_*`, `zone/fungal_*`; list in `tmp/uf-plan/fire-files.txt`); the key ones touched or invoked by r66–r70 are `zone/fungal_item_source_impl.inc` (r66 modifies it), `common/fire_native_inventory_fence.*` (Coin/Emblem/Amulet redeem call `SlotAllowed`), `zone/fire_*` (CrossEarnedHelperBarrier / NativeRunDoorSource / HelperActivation), `zone/npc.cpp` members (`m_fire_original_construct`, `m_fire_run_helper_attempt`, `m_fire_run_terminal_attempt`), `zone/spells.cpp` context.
- Port the Fire-related hunks in shared files from upstream parent (`zone/client.cpp`, `zone/attack.cpp`, `zone/npc.cpp`, `zone/spells.cpp`, `zone/lua_client.*`, `zone/client_packet.cpp`/`zone/doors.cpp` if referenced, world messaging), by diffing parent against local for each symbol (`fire_`, `fungal_`, `NativeRun`, `FirePersonalOccurrenceSource`, `FireRunActionSource`, `FungalInventory`, `RejectInventorySessionAdmission`, `m_inventory_session_rejected`). Expect this to be the largest and least mechanical part; keep a symbol checklist.
- Decide whether to also bring the inventory-session rejection helper (`m_inventory_session_rejected` + `RejectInventorySessionAdmission` + its packet-path use, from the RoF2 housing/mercenary integration) or adapt the redeem code (Phase 4–6) to local inventory semantics. Recommended: port the small helper if it comes with Fire's inventory fence set, otherwise adapt explicitly and document.

**DB (`vN`):** one EQS migration derived from the upstream artifacts, importing the **activated** Fire state in one pass (EQS is not running the upstream stage/activate dance on a live dev baseline):
- create `rof2_fire_construct_death_receipts`, `rof2_fire_run_actions`, `rof2_fire_run_item_origins` (empty; exact schema from `foundation/`);
- insert 254 rows / 17 tables with enable flags set (tasks 920167–920170 enabled=1; rewards/sets/sources/options enabled=1 — 30 flags total); the T8 catalog's expected types: 920167–920169 type 2, 920170 type 1 with `dz_template_id=920170`, DZ 920170 exact (zone 490 v1, name “Fire in the Hole”, min 3, max 6, return zone 490, override_zone_in=1), 25 NPCs 490900–490924, 30 spawn groups/spawn2/spawnentry 304062000–304062029, 6 doors 304062000–304062005, 13 loot tables/drops;
- apply the existing-world Font door update: `doors` id 35650 (`brellstemple` v0, doorid 7): `keyitem=47759, nokeyring=1, lockpick=32767, disable_timer=0, close_timer_ms=30000`;
- include the five reward `type` 1→0 corrections from `reward-item-type-correction`;
- availability guards (tables absent / rows absent), rollback twin (delete rows, drop 3 tables, restore door 35650 and any preimages), receipt JSON.

**Rules:** none new. **Quests:** none in this phase (r66 adds the Fire mission's T8 scripts in Phase 2).

**Acceptance:** build green; DB boot applies `vN`; assert the eight Fire preimage guards r66 expects all pass (tasks 920167–920170 with expected type/enabled/dz id, DZ 920170 fields, spawn2 304062015, spawnentry 304062013→490910, and the pre-move spawn2 304062013 row at x=0,y=1170,z=−3.92), Font door fields exact, 3 tables exist and empty, no Fire rows duplicated; boot logs clean. Full gameplay acceptance (Fire construct/run, cache) is done with Phase 2. **Rollback:** run the twin only while no Fire receipt rows exist; then revert code.

### Phase 2 — r66 Tier 8 (`vN+1`)

**Server (14 files):** apply r66 changes per §2.1. Non-Fire core first (`ruletypes.h`, `shared_task_completion.h`, `underfoot_progression.h`, `shared_task_manager.cpp`, `shared_task_world_messaging.cpp`, `task_client_state.cpp`, `client.h`, `zoning.cpp`, `lua_client.*`), then the Fire-coupled hunks (`client.cpp`, `fungal_item_source_impl.inc`, `npc.cpp`, `spells.cpp`). Merge rules:
- Keep the `RequestProof`/`MatchesRequest` wire shape (upstream parent already has it; local v560 only relaxes the gate to 1–6 + Group/Solo and adds the min-player bypass, D3). Add upstream `Victory`/`Tier8Victories`/`CompleteTier8`/`Tier8Requests`/`RequestRequiringProof` beside the local gate, and route T8/T9 missions through the merged gate. Note upstream only routes Tier 8 non-Fire requests through proof when `Underfoot:EnableTier9Progression` is on — decide with D2/D3 how solo T8 requests are gated. The `Find`→`FindTier67` rename breaks **9 local callers**, including the local-only v560 solo bypass (`world/shared_task_manager.cpp:1481`); widen that exemption to T8/Hatchlings or T8/T9 lose solo access.
- Local `world/shared_task_manager.cpp` is a 2,036-line fork (upstream 2,793): `RecordSharedTaskCompletion` returns `void` locally vs `std::optional<int64_t>` upstream; the local Underfoot gate is a single `Find(task_id) && RuleB(...)` block; upstream's `HouseOfThuleGroup` context block does not exist locally. Re-author the T8/T9 request-gate and completion-recording hunks in local control flow; do not paste upstream functions wholesale. Expect merge-sim conflicts: `shared_task_manager.cpp` 3, `task_client_state.cpp` 2, `shared_task_world_messaging.cpp` 1, `underfoot_progression.h` 1 structural.
- **`zone/spells.cpp` adaptation:** T8's `bonfire_rescue_cast` hunk lives inside upstream's `Mob::SpellOnTargetWithBindingContext`, a function local `spells.cpp` does not have (local has `SpellOnTarget`, and uses `SE_CurrentHP`/`SE_Blank` macros rather than `SpellEffect::` enum values). Re-author the Bonfire wand rescue check in local terms at the local target/invulnerability gate; do not paste the upstream hunk. Expect a merge conflict here (1 block reported in the merge simulation).
- **`world/shared_task_manager.cpp`** local fork is ~2,036 lines vs upstream 2,793; local `RecordSharedTaskCompletion` returns `void` (upstream `std::optional<int64_t>`), and local lacks the upstream `HouseOfThuleGroup` block that appears in the diff context. Re-author both the request gate and the completion/attendance branch against local flow.
- Preserve local build conventions and any local changes in the same files (e.g., `zoning.cpp` Underfoot block from v559); do not replace whole files with upstream copies (drift is large).

**Quests (49 files: 47 new + 2 modified, plus 2 outside-commit helpers):** add the Tier 8 scripts and `rof2_underfoot_tier8.lua`/`_data.lua`; replace `rof2_underfoot_tier67.lua`/`_data.lua` with r70 content (or apply r66 delta now and r67/r70 deltas in later phases — recommended: bring the shared module to its r70 form only at the end of Phase 3 if phased, while ensuring r66 scripts see the functions they require; the simplest safe route is to update the two shared modules once per phase exactly as upstream did). Remove the local acknowledgement wrappers for NPCs that now have real v0 handlers (`brellstemple/490061.lua`, `shiningcity/484102.lua`, `shiningcity/484053.lua`, `fungalforest/481071.lua`, `fungalforest/481093.lua`, `fungalforest/481120.lua`, `lichencreep/487046.lua`, `lichencreep/487053.lua`), unless verified that the versioned script takes precedence and the wrapper is inert; also remove the tier89 Gatekeeper text. **Also add** the missing `lua_modules/achievement_native_delivery_handin.lua` (required by `tier8.lua`) and the `ReconcileHandinTaskDeliveries` / `original_count` / `task_delivered_count` native support in `zone/npc.cpp/.h` from upstream `94e5f727` (§4.5 D); without them T8 fails at load/hand-in. **Coexistence audit for D0:** upstream adds `fungalforest/v1/3041291xx.lua`, `lichencreep/v1/3041291xx.lua`, `brellstemple/v1/490912.lua`; local custom v1 raid scripts sit at zone roots (`fungalforest/481220.lua`, `lichencreep/487120.lua`, `brellstemple/490120.lua`, etc.). Under `GetQIByNPCQuest` order the root scripts remain the fallback for their own NPC IDs, so both sets should load; still enumerate local root NPC IDs vs upstream version-dir NPC IDs before landing and smoke-test the local custom `The Fungal Corruption`, `A Cunning Plan` and `Trial of Deconstruction` raids with the new v1 dirs present.

**DB (`vN+1`):** T8 catalog with the EQS drift adaptations (§4.4): keep existing 481/487/490 v1 zone rows (update their fields per D4; skip T8's 304129001–304129003 inserts) and insert only 484 v1 (304129000); keep existing 483/589 stock v1 spawns and insert T8's 16 new spawn2 rows (5 shiningcity, 7 fungalforest, 4 lichencreep) after asserting only the new IDs are absent; neutralise the brellsarena guard/update; convert the eight Fire preimage guards into presence assertions; upsert the rule per D2 (accept absent or `false`, end at `true`); plus `underfoot_tier8_attendance`. 1 attendance table, 237 rows, zone update 1 (field updates on 9118/9117/9119) + spawn2 update 1. Twin + receipt.

**Acceptance:** build green; migration applies and guards pass; `underfoot_tier8_attendance` exists empty; tasks 920144/920162/920170/920174 enabled with the right types/DZ ids; DZ templates 920144/920162/920174 present; zones 481/487/490 v1 safe points updated, 484 v1 inserted; rules as decided; boot clean. Live (consent required): givers in the four zones respond; each of the four missions can be requested and entered; **Fire In The Hole** completes with the Fire construct/cache; attendance rows appear per member; Tier 6/7 mask + Tier 8 victories grant Volska access; Volska/Convorteum remain gated per rule state. **Rollback:** rollback twin + revert commit.

### Phase 3 — r67 Tier 9 (`vN+2`)

**Server (5 files):** `shared_task_completion.h` (`UnderfootTier`), `underfoot_progression.h` (prereq array 5, `HatchlingsRequest`/`Victory`, `HasHatchlingsVictory`), `shared_task_manager.cpp` (Kill the Hatchlings gate + attendance), `task_client_state.cpp` (920166 reward class/lore line), `zoning.cpp` (Convorteum gate). Small, applies on top of Phase 2; keep solo/proof behaviour consistent (D3). Local `RewardTask` lacks the 920275–920278 class/lore filter that T9 extends to 920166 — port that filter (or adapt it explicitly) rather than adding a dangling 920166 branch. Also add `Lua_ItemInst::GetItemType` (upstream `zone/lua_iteminst.cpp`) and the `achievement_native_delivery_handin.lua` + `ReconcileHandinTaskDeliveries` support from `94e5f727` if not already added in Phase 2; `rof2_underfoot_hatchlings.lua` requires both.

**Quests (26 files: 24 new + 2 modified):** `rof2_underfoot_hatchlings.lua`/`_data.lua`, `stonesnake` tree, `convorteum/v0/player.lua`, `coolingchamber/v0/483055.lua`, `lichencreep/v0/487041.lua`, `shiningcity/v0/484073.lua`; update `stonesnake/v0/player.lua` and the shared `rof2_underfoot_tier67.lua`; retire `stonesnake/489007.lua` acknowledgement wrapper.

**DB (`vN+2`):** `underfoot_hatchlings_attendance` + 183 rows (tasks 304130001–304130005 + 920166, 51 activities, DZ 920166, zone 489 v1 copied from 447, 23 spawn groups, 12 ground_spawns, object 304130680, NPCs 304130100–304130112, recipes 304130700/701, loot 304130450/500). No `rule_values` insert; the guard for `EnableTier9Progression=true` matches the D2 choice. Twin + receipt.

**Acceptance:** build green; migration applies; givers/scripts in `stonesnake`, `shiningcity`, `coolingchamber`, `lichencreep`, `convorteum` load; Kill the Hatchlings requestable at 489007, completes, writes `underfoot_hatchlings_attendance`; Tier 9 zones gate per rule state; Volska → Convorteum path works for a qualifying character. **Rollback:** twin + revert.

### Phase 4 — r68 Coin of Brell (`vN+3`)

**Gate — D0 first:** decide whether to replace, coexist with, or skip in favour of the existing local `uf_progression` raid chain (§3.3). This phase and Phases 5–6 assume replace or coexist.

**Server (8 files, + new header):** `underfoot_brell_raid.h`, `rof_tier_one_raid.h` (tier 6 + 3 caches), `attack.cpp` (Undying rune), `client.h`/`client.cpp` (mark/redeem/CanEnterMaskedInvaders), `corpse.cpp` (key loot marker), `client_packet.cpp` (cast/click intercepts), `zoning.cpp` (Foundation 486 v31 gate). Re-author key methods against local `client.cpp` tail; adapt `NativeInventoryFence::SlotAllowed` / `RejectInventorySessionAdmission` per Phase 1 decision. `rof_tier_one_raid.h` applies directly.

**Quests (48 files: 45 new + 3 modified):** `rof2_underfoot_coin_{admission,data,raid}.lua`, 44 scripts under `brellsrest/v31`, `pellucid/v31`, `coolingchamber/v31`, `foundation/v31`; update the three v0 givers (byte-identical to parent locally; easy merge). Ensure Phase 0 code is in place before testing key looting.

**DB (`vN+3`):** Coin receipt schema (3 tables + `record_underfoot_brell_raid_event` procedure) + catalog (183 rows, zone copies 304131400–304131403, DZ 921210–921213, NPCs 304131100+, spawns 304131300–304, loot 304131500+/304131600+, 3 cache NPCs). All guards pass after Phases 1–3. Twin + receipt.

**Acceptance:** build green; migration applies; givers in brellsrest/pellucid/coolingchamber/foundation respond; a raid meeting the group prereqs requests Fippy's Revenge, clears it, opens the cache (`cache_opened=1`, coins stamped), redeems a Coin (coin flag row), Masked Invaders becomes requestable and gated on Coin flag; `Coin` item consumed; direct entry without flag refused. **Rollback:** twin + revert code/quests.

### Phase 5 — r69 Emblem of Brell (`vN+4`)

**Server (8 files):** extend `underfoot_brell_raid.h` (Emblem constants, `KeyedRaid(zone)`), `rof_tier_one_raid.h` (tier 7 + 4 caches), `attack.cpp` (MaskedGreken heal), `client.cpp/.h` (generalised key mark/redeem/CanEnterUnderfootBrellRaid), `corpse.cpp`, `client_packet.cpp`, `zoning.cpp`. Merge the generalised functions into the Phase 4 code (upstream renames `MarkUnderfootBrellCoin`→`MarkUnderfootBrellKey`, etc.).

**Quests (60 files: 55 new + 5 modified):** `rof2_underfoot_emblem_{admission,data,raid}.lua`, scripts under `arthicrex/v31`, `underquarry/v31`, `lichencreep/v31`, `foundation/v31`; update v0/root givers (2 exist locally byte-identical; `foundation/v0/486072.lua` and `lichencreep/v0/487054.lua` are new locally; `foundation/v31/304131130.lua` + `player.lua` were added in Phase 4).

**DB (`vN+4`):** Emblem receipt schema (3 tables + procedure) + catalog (221 rows: DZ 921214–216, zone copies 304132400–402, NPCs 304132101+, spawns 304132300–302, loot 304132500+/304132600+). All guards pass after Phases 1–4. Twin + receipt.

**Acceptance:** build green; migration applies; Masked Invaders clear + cache → 304132001 victory rows; Emblem loot/redeem → emblem flag; Wrath of Brath, Guardians, Queen requestable/enterable only with Coin+Emblem gates; Cunning Plan (in Amulet scripts) gated on Emblem flag + Tier 8 attendance (920174); denied when a member lacks the flag (upstream's Borga case). **Rollback:** twin + revert.

### Phase 6 — r70 Amulet of Brell (`vN+5`)

**Server (8 files):** extend `underfoot_brell_raid.h` (Amulet constants/`IsKey`/`IsKeyEffect`/versioned `KeyedRaid`), `rof_tier_one_raid.h` (tier 8 + 4 caches), `client.cpp/.h` (Amulet mark/redeem; versioned CanEnterUnderfootBrellRaid with audience/trials/emblem flag table logic), `client_packet.cpp`, `corpse.cpp`, `zoning.cpp` (pass version), `tradeskills.cpp` (Creation recipe station gate).

**Quests (79 files: 76 new + 3 modified):** `rof2_underfoot_amulet_{admission,data,raid}.lua`; `brellstemple/v31` (42) and `v32` (2); `fungalforest/v31` (20); `lichencreep/v31` (11); update `lichencreep/v0/487054.lua`, `lichencreep/v31/304132180.lua`, `lichencreep/v31/player.lua`. `v32` is a new zone version directory; the T5/T8/T9 scripts remain untouched.

**DB (`vN+5`):** Amulet receipt schema (3 tables + procedure) + catalog (302 rows: DZ 921217–219, zone copies 304133400–402 incl. 490 v31/v32, spawns 304133302–306, doors/objects, NPCs 304133100+, loot 304133500+/304133600+, recipes 304133720–725 + entries). All guards pass after Phases 1–5. Twin + receipt.

**Acceptance:** build green; migration applies; Cunning Plan, Fungal Corruption, Trials (Deconstruction + Creation) and Audience v32 gates behave as specified; Creation recipes work only at the right stations inside the Trial; Amulet loot/redeem → amulet flag; Audience gate requires both trials; upstream QA scenarios (three eligible attendees redeem; Borga-style denial) reproduced with the probe where possible. **Rollback:** twin + revert. **Out of scope:** r71 An Audience with Brell Serilis raid progression and r72 Convorteum raid progression — do not pull them into this port.

---

## 6. Database migration plan

### 6.1 Conventions to follow (as of v594)

- Source of truth: `utils/sql/<date>_<name>_vNNN.sql` twin + `<...>_rollback.sql` twin; receipt `utils/sql/receipts/NNN_<date>_<name>_vNNN.json`; SQL string constants in a `common/database/<name>.inc` included by `common/database/database_update_manifest_custom.cpp`; manifest entry `ManifestEntry{ .version = NNN, .description = "<date>_<name>_vNNN", .check = "…", .condition = "not_empty", .match = "", .sql = k…, .content_schema_update = true }`; bump `CUSTOM_BINARY_DATABASE_VERSION` in `common/version.h` to the highest new version in the same change series.
- The updater auto-detects missing versions on boot and runs their SQL; if `.check` is already satisfied the entry is skipped (a satisfied check is why out-of-band content applied before a boot can be stamped without re-running SQL). Always re-run the full manifest/check expectations after authoring.
- `.check` must be an idempotent post-state predicate returning 1 row when satisfied (or no rows: the updater treats empty result as satisfied — match the local style). For batches with many rows, aggregate counts/ranges rather than enumerating every row; still include new tables/procs and total counts so a partial apply is detected.
- **Do not allocate blindly:** versions are claimed by writing an entry; parallel sessions moved the manifest max from 590 to 594 during this research (and one entry briefly shared a number before being committed). Claim versions in the same commit as the manifest entry; re-grep immediately before.

### 6.2 Proposed versions (tentative; `N` = next free, 595 at measurement)

| Phase | Migration | Version | Schema objects | Rows (approx) |
|---|---|---|---|---|
| 1 | Fire170 baseline (foundation + activated rows + Font door + reward-type correction) | `vN` | 3 tables | 254 rows + 30 flags + 1 door update |
| 2 | r66 Tier 8 | `vN+1` | `underfoot_tier8_attendance` | ~237 + 2 updates |
| 3 | r67 Tier 9 | `vN+2` | `underfoot_hatchlings_attendance` | ~183 |
| 4 | r68 Coin | `vN+3` | 3 tables + proc `record_underfoot_brell_raid_event` | ~183 |
| 5 | r69 Emblem | `vN+4` | 3 tables + proc `record_underfoot_emblem_raid_event` | ~221 |
| 6 | r70 Amulet | `vN+5` | 3 tables + proc `record_underfoot_amulet_raid_event` | ~302 |

If an implementation prefers upstream's two-file split per batch (schema then catalog), double each content phase; the schema-first order matters only if the catalog guards expect the new table to exist (they do for the attendance/flag tables). The single-file EQS convention is fine because `CREATE TABLE` precedes the guarded block within one migration; state in the migration header whether it mirrors the upstream schema/catalog pair.

### 6.3 Guard adaptation rules (apply to all six migrations)

1. **Do not copy upstream SIGNAL preimage guards verbatim.** They encode the upstream dev baseline, which differs from EQS in the 26 measured places. Use EQS availability guards (as v559 did): temporary guard table or `SIGNAL` checks that fail loudly when a *target* row already exists or a *required* preimage is missing/incorrect, plus assertions that the final post-state matches.
2. **Keep required preimages strict.** For stock rows the catalogs depend on (items, spells, existing NPCs/missions), assert their expected predicates (`SELECT COUNT(*) … = N`); if a stock row differs in EQS, inspect and adapt explicitly rather than dropping the guard.
3. **Convert cross-batch guards to presence checks** (r67 expects T8's rule row; r68 expects r67's NPC 304130101; r69 expects r68/r66/r67 rows; r70 expects r66/r69 rows) — i.e. assert the earlier phase is installed. This makes out-of-order execution fail fast with a clear message.
4. **Phase 1 Fire preimages (7) become explicit assertions** in the T8 migration: tasks 920167–920170 exist enabled with type/dz_template_id; DZ 920170 matches; spawn2 304062015 exists; spawnentry 304062013→490910 exists; plus the final brellsarena state. The T8 spawn2 UPDATE keeps upstream's pre-move predicate (304062015 at y=1170, z=−3.92 → y=1151, z=−16.92) if Fire170 was staged in pre-move state; if Fire170 is imported post-move, convert the update to an assertion. Pick one convention and document it in the Fire migration header (recommended: import Fire170 pre-move exactly as upstream's target-rows and let T8 perform the update).
5. **Zone and spawn rows:** replace the three upstream `INSERT … SELECT` copies for 481/487/490 v1 with UPDATEs of the existing stock rows (9118/9117/9119) to upstream's copied field values; keep the upstream insert for 484 v1 (304129000). Do not insert duplicate zone rows (no unique key; first-row lookup would shadow them). Keep the 483/589 existing v1 `spawn2` rows, drop the two absence guards, and keep T8's 11 new spawn2 rows into those zones after asserting the new IDs are absent; the 5 shiningcity rows are clean. Replace the 492 `min_status=80` guard + update with an assertion on final `min_status=0`. (If the maintainer chooses not to change stock safe points — D4 — skip those field updates and say so in the migration header; do not leave a half-applied guard.)
6. **Rule row:** per D2, upsert `Underfoot:EnableTier9Progression` so it ends `true` — accept either absent or an auto-registered `false` (EQS auto-registers new compiled rules at boot), then `INSERT … ON DUPLICATE KEY UPDATE rule_value='true'`; post-check asserts the single row is `true`. Default recommendation: faithful `true` (T8 request-proof gating and T8 attendance recording depend on it). If the maintainer insists on staging `false`, the T9 guards/gates and the T8 attendance condition (`tier8 = tier8_mission && RuleB(Underfoot, EnableTier9Progression)`) must be adapted, not just the rule value; the Phase 3 migration must match whatever was chosen.
7. **Receipt schemas/procedures:** copy table DDL and procedure bodies from upstream schema files verbatim (they are self-contained), including `CHECK` constraints and FKs; the procs are `SQL SECURITY INVOKER`. Add a rollback statement `DROP PROCEDURE IF EXISTS …` and `DROP TABLE IF EXISTS …` in reverse dependency order.
8. **Rollback twins:** reverse only the rows/schema the migration added, in reverse order (Amulet → Emblem → Coin → T9 → T8 → Fire); restore the door 35650 fields and the zone safe-point/maxclients fields if modified; delete Fire rows and drop Fire tables only when no Fire receipt rows exist. Rollback does not lower `custom_version`; re-stamp deliberately if that is intended (see `docs/upstream-port-deployment-runbook.md` §8).
9. **Receipts:** record source tag/SHA and SHA-256 of the upstream files used in each SQL/header comment and receipt JSON (v559 header style). Do not paste DB credentials anywhere.

### 6.4 Suggested authoring/execution order

1. Re-run the guard preflight against the live DB (script logic in `tmp/uf-plan/analysis/raw/` — regenerate rather than trusting the stored result) and re-verify IDs free.
2. Author and dry-run each migration on a scratch copy/transaction first (`START TRANSACTION; … ROLLBACK;`) or at least verify the guard SQL as SELECTs; measure row counts; prepare the rollback twin and receipt.
3. Land code + quests + migration in the same phase commit; build; then schedule the maintenance window with the maintainer (explicit in-chat go-ahead), take a manual backup, boot to apply; verify stamp and post-state; run the live checks; record the executed deployment in the phase doc (v559/v560 style).

---

## 7. Build, deployment and verification

### 7.1 Build notes

- No opcode, client DLL or shared-memory schema change is in r66–r70: the packet hooks reuse existing `OP_CastSpell` / `OP_ItemVerifyRequest`; catalogs insert no `items` or `spells_new` rows (items 88391–88393, 7651–7653 spell rows and all stock preimages already exist and passed the preflight). `zone/tradeskills.cpp` adds recipe-station gating only; the six recipes are new `tradeskill_recipe`/`tradeskill_recipe_entries` rows loaded from the DB.
- Phase 1 adds new `.cpp` translation units (`common/fire_native_inventory_fence.cpp`, `world/fungal_native_world_custody.cpp`, `zone/fire_native_item_custody.cpp`, `zone/fungal_native_inventory_custody.cpp`, and any other new Fire `.cpp`); update `common/CMakeLists.txt`, `world/CMakeLists.txt`, `zone/CMakeLists.txt` from upstream and run a **full** `build_server.bat`/CMake reconfigure for the first build after adding files. `rebuild_server.bat` incremental is enough afterwards. `LNK1104` on `world.exe`/`zone.exe` means a live process holds the binary — finish and report the bounce as owed rather than killing processes.
- Run `git diff --cached` credential/binary checks before any commit; source only; use the account noreply identity; no agent attribution.

### 7.2 Deployment sequence (once the maintainer gives the go-ahead)

1. Freeze: ensure the port commits are on `main` in a clean tree (coordinate the other sessions' evolving-item work; do not include it in the port branch).
2. Stop servers (`stop-servers.bat`); confirm no `world.exe`/`zone.exe`; take a manual DB backup (the updater only backs up automatically when it considers migrations missing; with satisfied `.check`s it will not).
3. Build; check exit 0 and current binary timestamps.
4. Sync quest staging → runtime quest tree (`Release-NMS-Quests` → `Build/bin/Release/quests`; additive robocopy as per AGENTS.md), removing retired acknowledgement wrappers from the runtime tree too (stale files persist on additive sync; deletion must be explicit).
5. Boot (`start-servers.bat`); confirm the manifest rows log as applied/ok, `db_version.custom_version` reaches the last version, no migration error lines; reload/load rules (boot loads `rule_values`; `#rules reload` if a rule row is changed later).
6. Start zones; verify no Lua load errors for the new module dirs; optionally `#reload quests` if only scripts changed.
7. Re-run post-state assertions (SQL) and live checks below.

### 7.3 Verification matrix

| Layer | Check |
|---|---|
| Static | `git status` scoped; file counts vs §2; `git grep` symbol checklist; Lua syntax (`perl -c` not applicable; use bundled Lua/luajit check as done in v559/v560); SQL reviewed against upstream blobs |
| Build | Full build after Phase 1 CMake additions; incremental afterwards; zero new warnings treated as fatal only if local policy says so |
| DB pre-migration | Re-run guard preflight: after Fire+adaptations, expected r66 fails = 0; after r66, r67 fails = 0; etc. (see Appendix A) |
| DB post-migration | `db_version.custom_version`; new tables exist with expected row counts (0 for receipt/attendance), catalog row counts per §2.3; zone rows safe points/IDs; brellsarena `min_status=0`; rule row; procs exist |
| Static runtime | `#show ground_spawns` / trainer checks not applicable; check scripts load via zone log; `#rules reload` list includes Underfoot rules |
| Live — group (consent) | For each mission: giver dialogue, request, entry, completion, attendance row per member, cache/next-zone access; GM off paths for gates (`gm_flag:false`), never leave tester GM |
| Live — raid (consent, 6–54 roster) | Coin: 3 raids requestable/enterable/complete; cache opens (`cache_opened=1`), key stamps and redeems (`underfoot_brell_coin_flags` row; item consumed; second redeem refused); Masked Invaders gate with/without flag. Emblem: 4 events incl. Queen retreats/guardians; Cunning gate denial for a member without Emblem, then admission. Amulet: fungal harvest with tool; Deconstruction; Creation station gating and auto-combine refusal; Audience gate requires both trials; Amulet redemption for eligible attendees; re-entry/relog persistence |
| Probe constraints | `questprobe` drives one client; raids need 6–54 real roster characters (upstream used assisted QA). Any probe login or bounce requires asking the maintainer in chat first; `gm_flag:false` for quest doors/zone gates; clean test rows afterwards |

### 7.4 Rollback matrix

| Level | Action |
|---|---|
| Content migration | Run rollback twin for the phase (reverse order if multiple): Amulet → Emblem → Coin → T9 → T8 → Fire170. Restore zone/door fields; Fire rollback only with zero Fire receipt rows |
| Code | Revert the phase commit(s); rebuild; restore previous binaries if needed |
| Runtime | Bounce (consent) after revert; old scripts removed from runtime tree explicitly; old DB stamp remains unless deliberately re-stamped |
| Data safety | No batch deletes existing player/character rows; rollbacks only remove the content rows the batch added. Receipt tables/procs carry player progress — export before dropping if a rollback is ever executed on a live DB |

---

## 8. Decisions required, risks and unknowns

### 8.1 Maintainer decisions

- **D0 — Existing EQS custom Underfoot raid chain (blocks Phase 4).** EQS already runs its own Underfoot raid progression (`uf_progression.lua` + 36 scripts, old missions 304000–304004, `uf.prog.*` buckets, key hand-ins, Lua-created expeditions on versions 1–3) using the **same key items 88391–88393 and the same raid names** as upstream (§3.3). Choose: (a) **replace** it with upstream r68–r70 — retire the local scripts/missions/spawns and decide how to handle existing `uf.prog.*` state and player keys (cleanest single progression; live-content removal); (b) **coexist** — port upstream as a second parallel progression after the script/actor overlap audit, accepting duplicate names and keys (label clearly; recommended only if both are wanted); (c) **keep local, skip upstream raids** — port only Phases 0–3 (Fire/Tier 8/Tier 9 group content) or defer; (d) adapt upstream scripts to the local model — heavy fork, not recommended.
- **D1 — Scope/approach (after D0).** (a) Recommended if replacing or coexisting per D0: full chain port r66→r70 with Phase 0 (RoF raid-cache C++) and Phase 1 (Fire170) prerequisites, rules/runtime gated as below. (b) Defer the raid chain and schedule only Tier 8/9 + Fire as its own project. (c) Raid-only fork: import only raid batches, rewrite admission to EQS progression — not recommended; larger than (a) and permanently diverges. If the answer is “only Coin/Emblem/Amulet”, the plan must still include Phases 0–3 because of the hard gates.
- **D2 — Rule state.** `Underfoot:EnableTier9Progression` (new compiled default false) turns on Tier 9 zone gating (489/491), the strict Tier 8 request-proof path, and — critically — **Tier 8 attendance recording** (`tier8 = tier8_mission && RuleB(Underfoot, EnableTier9Progression)` in upstream `RecordSharedTaskCompletion`). Upstream's r66 catalog inserts it `true`. Not gated by this rule: Hatchlings request/archive and all Brell raid admission (which check flag/attendance tables directly) — so Coin's raids are reachable once `EnableTier8Progression=true` (live) + Tier 6/7 attendance exist, but Emblem/Amulet gates need Tier 8 attendance rows, which need the rule true (or a code change). Recommendations: (i) faithful — upsert to `true` when T8 lands (Fire/Phase 1 in place, T9 content immediately behind); the only option that works without code changes; (ii) staged — keep `false` while testing T8 alone, but then `underfoot_tier8_attendance` stays empty and Emblem/Amulet cannot be tested; flipping later needs a boot/`#rules reload`. Also handle auto-registration: a boot with the new binaries before the migration can seed the rule as `false`, so make the r66 migration accept absent-or-`false` and upsert to `true`. `Underfoot:EnableTier8Progression` stays `true` (existing live value).
- **D3 — Low-pop/solo policy.** Upstream: group proof missions require 3–6 players (`request.members.size() < 3`), raids require 6–54 and a raid leader; local v560 made Tier 6/7 group missions requestable by 1–6 by relaxing the local gate to `Group`/`Solo`, 1–6 members, plus the `min_players` bypass. Decide whether Tier 8/9 group missions get the same treatment (extend local `RequestRequiringProof`/gate to `Tier8Requests` and `HatchlingsRequest`, keep 1–6) and whether raids stay 6–54 (recommended: keep 6–54; EQS low-pop raid testing needs a roster/assist or an explicit separate change to the Lua roster checks). Upstream T8 replaces the gate with `RequestRequiringProof` and adds a Tier 8 mask check; merging it as-is without extending the local gate would drop T8/T9 requests (and Fire's native path) from the gate entirely. Note the D2 interaction: with the Tier 9 rule off, Tier 8 non-Fire requests are not routed through proof at all, and Tier 8 attendance is not recorded.
- **D4 — Zone/spawn-row merge.** Recommended: keep EQS stock zone IDs (9118/9117/9119/446), update only the fields upstream's copy would have set (safe points, maxclients), skip the duplicate zone inserts, insert 484 v1 as upstream; keep the existing 483/589 stock v1 spawns and insert only T8's new spawn2 rows. Alternative: adopt upstream row IDs (renumber/delete stock rows) — not recommended (existing references, unnecessary churn). Verify mission behaviour with the ambient stock v1 spawns present.
- **D5 — Fire170 data source.** Use current upstream DB repo artifacts / r66 full seed (activated state), not the older local `reference/.../fire170` snapshot. Confirm which pre-move/post-move spawn2 convention to import (recommended: upstream target-rows pre-move; let T8 perform its update).
- **D6 — Inventory-session helper.** Port the `RejectInventorySessionAdmission`/session-fence helper (and Fire inventory fence) versus adapt the redeem failure path to local inventory handling; either way the redeem transaction and post-commit kick/reload behaviour must be stated and tested.
- **D7 — Audience/Convorteum boundary.** r70 includes Audience admission (zone v32) and the trials, but the Audience raid is r71 and the Convorteum raid is r72 (both 2026-12-20). Confirm that r70 is the intended stopping point; if “Amulet progression” must include the Audience raid, add r71/r72 to a follow-on plan (do not silently pull them in).
- **D8 — Rewards/economy/level.** All item/spell preimages exist; verify at level 85 cap that rewards/loot are usable and appropriately tuned (Underfoot is an 85-era expansion; upstream runs 100). T9 adds a class-filter fix for 920166's reward; check any other reward-class/level assumptions during live QA.
- **D9 — Scheduling with concurrent work.** Another session was actively committing evolving-item changes (gate moved 590→594; v594). Port commits must not absorb its uncommitted files; version numbers must be claimed at execution time.

### 8.2 Risks (ranked)

**Top product risk — duplicate Underfoot raid progressions (D0):** without deciding D0, porting r68–r70 leaves two live systems with the same key items and raid names, different progression state (`uf.prog.*` buckets vs receipt/flags tables), and two different uses for the same keys. Existing players' local progress earns nothing in the upstream chain, and T8/T9 v1 script dirs share zone versions with local custom v1 raids. Resolve D0 before Phase 4 and audit script/NPC overlap before Phase 2's v1 dirs land.

1. **Fire170 native port is the dominant cost/risk** (49 files / ~5.9k lines plus integration hunks in shared files and 134 `NativeInventoryFence` hooks; symbol-level extraction needed; CMake updates). Mitigate: dedicated phase with symbol checklist, incremental builds, and a smoke target (Fire mission + NPC spawn structs + spells).
2. **Solo-request/proof merge** in `underfoot_progression.h` / `shared_task_manager.cpp` / `shared_task_world_messaging.cpp` / `task_client_state.cpp` / `zoning.cpp` risks regressing live Tier 6/7. The `Find`→`FindTier67` rename touches 9 local call sites, including the v560 solo bypass at `shared_task_manager.cpp:1481`; upstream's rewrite of the request gate (`RequestRequiringProof`, 3–6 members, Tier 8 mask) does not know local 1–6/Group-or-Solo semantics. Mitigate: Phase 2/3 regression tests on a current Tier 6/7 mission (request/enter/complete) plus probe checks before enabling new content.
3. **RoF raid-cache C++ re-authoring**: local `client.cpp` drift (~7k lines) means careful placement in `HandleLDoNOpen` (local line 7402); wrong claim/rollback could strand caches. Mitigate: unit-level review of SQL predicates against stored-proc/table constraints, then live cache open/reloot test.
4. **Hidden runtime coupling in new scripts** (e.g., `dodh_raid:occurrence` entity variables, `max/min` roster SQL, timer names, `Npc:AddItem` / cache death expectations) — static guard checks do not prove runtime behaviour. Mitigate: per-route live smoke as in §7.3 and upstream QA scenario replay.
5. **Zone safe-point/field changes** for 481/487/490 v1 could alter existing behavior; verify return/death locations and decide D4 consciously. **Related risk:** existing v1 ambient populations (481: 483, 487: 589, 490: 99 stock spawns plus 30 Fire rows) will be present in missions/raids where upstream's v1 zones were empty apart from new content — verify spawn caps, interference, and instance loot/behaviour; do not delete stock content.
6. **Version/manifest contention** with parallel sessions; re-grep immediately; never reuse a number. **Related risk:** Fire170's inventory fence touches `item_instance.*`, `inventory_profile.*`, `shareddb.cpp`, `zone/inventory.cpp` (~134 upstream call sites) — the same files the parallel session was editing uncommitted for evolving items. Coordinate landing order before Phase 1; do not absorb that work.
7. **Quest shadowing** from flat acknowledgement wrappers or stale runtime copies; remove explicitly from both staging and runtime trees and verify after boot.
8. **Unbounded receipt tables** (events/victories/flags grow; 5-day lockouts computed from `won_at`; no purge proc). Acceptable for now; monitor and consider a later cleanup job.
9. **Fire170 provenance**: upstream's Fire artifacts describe a long stage/activate history and some held qualifications (readme notes); importing the activated post-state into EQS is a new deployment path. Record what was imported and run the Fire mission live before claiming the phase done.

### 8.3 Open questions to answer during execution

- Exact minimal symbol set of Fire170 native code needed for T8 + key redemption (vs the full 49-file family); produce the list in Phase 1 kickoff by tracing `#include`s/references from the T8 hunks and `NativeInventoryFence`.
- Whether EQS's existing `Instance`/`DynamicZone`/`Raid` runtime supports every Lua helper used by the new modules (static check says the same modules underpin local `rof_tier_two_raid.lua`; verify at runtime).
- Whether `event_id`-driven generic cache code works for Underfoot caches whose `event_id` values (304131xxx/304132xxx/304133xxx) are not task ids (they are synthetic: template + 303209791 for Coin; analogous for Emblem/Amulet) — the stored procedures validate this; verify the C++ claims use the same keys.
- Whether new `zone` versions/v32 require any zone-points/doors cleanup or map entries (none in catalogs beyond listed doors/objects; verify `maps/base` has brellstemple etc. — existing maps are used by all versions).

---

## 9. Provenance and reproduction

- Upstream server clone: `tmp\ns-eqemu` (`origin/develop`). DB clone: `tmp\ns-eqemu-db` (tags fetched with `--depth 1`). Both are scratch under `tmp/` (not committed).
- Scratch evidence: `tmp/uf-plan/files-<sha>.txt` (name-status per commit), `diff-<sha>.diff` (full diffs minus release-inputs/roadmap), `t8-src.diff`, `t9-src.diff`, `coin-zone.diff`, `emblem-zone.diff`, `amulet-zone.diff`, `db/` (10 migration SQL dumps + underfoot-t67), `analysis/raw/all-guards.json` (first-pass extraction; misses 43 nested-paren guards), `analysis/raw/guard-preflight-results.json`, `analysis/raw/preflight-guards.sql/.out`, `analysis/db-migrations.md` (corrected 1,796-guard preflight + collision audit), `analysis/server-runtime.md`, `analysis/local-gap-and-workflow.md`, `analysis/quests-runtime.md` (completed 89 KB: script closure, missing hand-in helpers, `uf_progression` custom-chain collision), `fire170-target-rows.json`, `fire-files.txt` (native Fire/fungal family list), `lua/` + `up-lua/` (extracted r70 modules).
- Reproduce preflight: use a paren/quote-aware guard extractor (do not reuse the first-pass `preflight-guards.sql`; it misses 43 guards) and run each `SELECT COUNT(*) FROM <cond>` read-only with `mariadb --host=127.0.0.1 --user=<from dbq.py> --database=peq --skip-ssl --batch --skip-column-names`; compare to the expected count in the guard. Do not run writes.
- Key upstream references: tags and commits in §1.1; upstream `ROADMAP.md` entries for r65–r70 (server + matching DB links) and `migrations/underfoot-*` in the DB repo; `migrations/underfoot/fire170/` for Fire artifacts.

---

## Appendix A — the 29 guard failures on the live DB today (measured)

Guard numbers are the `Underfoot … guard N` suffixes in the upstream files (corrected paren-aware extraction; detail in `tmp/uf-plan/analysis/db-migrations.md` §4–§5).

| Batch | Guard | Condition (abbreviated) | Expect → got | Root cause |
|---|---|---|---|---|
| t8 | 9 | `zone id=446 … zoneidnumber=492 … short_name='brellsarena' min_status=80` | 1 → 0 | EQS drift: already `min_status=0` → assert final state |
| t8 | 240 | `zone zoneidnumber=481 version=1` (expect absent) | 0 → 1 | EQS drift: stock 9118 → keep/update |
| t8 | 243 | `spawn2 zone='fungalforest' version=1` (expect absent) | 0 → 483 | EQS drift: stock v1 spawns → keep, add new rows |
| t8 | 319 | `zone zoneidnumber=487 version=1` (expect absent) | 0 → 1 | EQS drift: stock 9117 → keep/update |
| t8 | 322 | `spawn2 zone='lichencreep' version=1` (expect absent) | 0 → 589 | EQS drift: stock v1 spawns → keep, add new rows |
| t8 | 381 | `zone zoneidnumber=490 version=1` (expect absent) | 0 → 1 | EQS drift: stock 9119 → keep/update |
| t8 | 374 | `tasks id=920170 enabled=1 dz_template_id=920170` | 1 → 0 | Fire170 |
| t8 | 375 | `tasks id=920167 …` | 1 → 0 | Fire170 |
| t8 | 376 | `tasks id=920168 …` | 1 → 0 | Fire170 |
| t8 | 377 | `tasks id=920169 …` | 1 → 0 | Fire170 |
| t8 | 378 | `dynamic_zone_templates id=920170 zone=490 v1 'Fire in the Hole'` | 1 → 0 | Fire170 |
| t8 | 380 | `spawn2 id=304062015 zone='brellstemple' version=1` | 1 → 0 | Fire170 |
| t8 | 385 | `spawnentry spawngroupID=304062013 npcID=490910` | 1 → 0 | Fire170 |
| t8 | 386 | `spawn2 id=304062013` preimage (x=0,y=1170,z=−3.92) | 1 → 0 | Fire170 |
| t9 | 16 | `rule_values … EnableTier9Progression='true'` | 1 → 0 | r66 inserts it |
| coin | 49 | `npc_types id=304130101` | 1 → 0 | r67 inserts it |
| emblem | 42 | `zone id=304131403 zoneidnumber=486 version=31` | 1 → 0 | r68 inserts it |
| emblem | 43 | `dynamic_zone_templates id=921213 zone=486 v31 'Masked Invaders'` | 1 → 0 | r68 inserts it |
| emblem | 44 | `spawn2 id=304131303 zone='foundation' v31 … npc 304131130` | 1 → 0 | r68 inserts it |
| emblem | 75 | `tasks id=920174 enabled=1` | 1 → 0 | r66 inserts it |
| emblem | 110 | `npc_types id=304130105` | 1 → 0 | r67 inserts it |
| emblem | 123 | `npc_types id=304130101` | 1 → 0 | r67 inserts it |
| amulet | 44 | `tasks id=920174 enabled=1` | 1 → 0 | r66 inserts it |
| amulet | 46 | `zone id=304132402 zoneidnumber=487 version=31` | 1 → 0 | r69 (Emblem) inserts it |
| amulet | 47 | `dynamic_zone_templates id=921216 zone=487 v31 'A Cunning Plan'` | 1 → 0 | Emblem inserts it |
| amulet | 48 | `spawn2 id=304132302 zone='lichencreep' v31 … npc 304132180` | 1 → 0 | Emblem inserts it |
| amulet | 50 | `tasks id=920144 enabled=1` | 1 → 0 | r66 inserts it |
| amulet | 64 | `tasks id=920170 enabled=1` | 1 → 0 | Fire170 / r66 |
| amulet | 226 | `npc_types id=304132119` | 1 → 0 | Emblem inserts it |

(The 11 absent-table guards — T8 attendance, T9 hatchlings attendance, and the three receipt tables for each of Coin/Emblem/Amulet — are not listed; each checks `WHERE 1=1` equals 0 on a table the matching schema creates.)

## Appendix B — Fire/fungal native family present upstream, absent locally (49 files)

`common/`: `fire_native_inventory_fence.cpp/.h`, `fire_shared_activity_origin.h`, `fire_shared_correlation.h`, `fungal_item_custody_sql.h`, `fungal_item_operation_wire.h`, `fungal_unknown_inventory.h`, `fungal_world_hold.h`.
`world/`: `fungal_item_world_source.h`, `fungal_item_world_source_impl.inc`, `fungal_native_world_custody.cpp`.
`zone/`: `fire_construct_death_receipt.h`, `fire_construct_local_profiles.h`, `fire_construct_participants.h`, `fire_gotonur_say_queue.h`, `fire_initial_admission.h`, `fire_material_loot_source.h`, `fire_native_item_custody.cpp/.h`, `fire_native_published_use.h`, `fire_original_construct_death.h`, `fire_original_construct_hail.h`, `fire_original_construct_producer.h`, `fire_original_final_hail_frame.h`, `fire_original_item_snapshot.h`, `fire_personal_after_reward_r2.h`, `fire_personal_construct_identity.h`, `fire_personal_item_use.h`, `fire_personal_occurrence.h`, `fire_personal_successor_dispatch.h`, `fire_prepared_construct_plan.h`, `fire_published_use_sink.h`, `fire_run_action_custody.h`, `fire_run_action_custody_impl.inc`, `fire_run_action_geometry.h`, `fire_run_action_scene.h`, `fire_run_helper_profile.h`, `fire_run_item_origin.h`, `fire_run_item_origin_impl.inc`, `fire_run_terminal_custody.h`, `fire_run_terminal_custody_impl.inc`, `fire_run_terminal_scene.h`, `fire_shared_successor_native.h`, `fire_shared_transform_published.h`, `fire_shared_transform_use.h`, `fire_terminal_local_profiles.h`, `fungal_item_operation_source.h`, `fungal_item_source_impl.inc`, `fungal_native_inventory_custody.cpp`.
(The two `zone/fellowship_campfire.*` files are unrelated; local already has them.) Shared-file integration hunks in `zone/client.cpp`, `zone/attack.cpp`, `zone/npc.cpp`, `zone/spells.cpp`, `zone/lua_client.*` etc. are additional and must be extracted by symbol trace in Phase 1.

---

## 10. Tailoring addendum — replace the custom chain; low-pop + multiclass (2026-12-23)

This section records the maintainer's direction and supersedes the corresponding open decisions in §8.1 (D0, D1, D3, D7) and the r70-only stopping point. It does not change the factual preflight/collision findings in §0–§7; it changes what we build from them.

### 10.1 Resolved decisions

| Decision | Resolution |
|---|---|
| D0 | **Replace** the local custom `uf_progression` chain with the upstream chain (its chains/raids/events are more fleshed out than the local one). Retire the local chain at cutover (§10.3); do not leave two parallel Brell progressions live. |
| D1 | Full chain port with prerequisites: Phase 0 cache C++, Phase 1 Fire170, Phases 2–6 r66–r70, plus **Phase 7 r71 Audience** and **Phase 8 r72 Convorteum** (§10.2). |
| D2 | `Underfoot:EnableTier9Progression=true` when Tier 8 lands (required for Tier 8 attendance recording and T8 request proof). |
| D3 | **Low-pop:** every Underfoot T8/T9 group mission is requestable by 1–6 (solo allowed); every Brell raid (Coin/Emblem/Amulet and the r71/r72 raids) is requestable by a solo player, a group, or a raid of **1–54**, with the requester as leader/solo. Upstream's raid-leader + 6–54 rule is replaced by the EQS party helper (§10.4). |
| D4 | Keep EQS zone IDs/spawns and the existing v1 ambient spawns; insert only the new rows, as in §4.4. |
| D7 | Superseded: target is **r72**, so Audience (r71) and Convorteum (r72) replace the local custom Audience/Convorteum raids. |
| Lockouts | EQS tailor: **72 hours** for the Brell raids (matching the local custom chain's cadence) instead of upstream 5 days; per-event/per-character receipt logic unchanged. Keep one constant per admission module (`M.lockout = 3 * 24 * 60 * 60`) so the maintainer can revert to `5 * 86400` in one line. |

### 10.2 Scope extension: r71 Audience + r72 Convorteum

Retiring the local chain without r71/r72 would drop the Audience and Convorteum raid content it currently provides. Both follow-on releases are public upstream and are now in scope:

| Phase | Server commit (tag) | DB tag / migrations | Size | Notes |
|---|---|---|---|---|
| 7 — An Audience with Brell Serilis raid progression | `281f135` (`rof2-ci-r71-a1-281f135a25d9`, 2026-12-20) | `peq-rof2-2026-12-20-underfoot-audience`, `migrations/underfoot-audience/UNDERFOOT-AUDIENCE-R70-{CATALOG,RECEIPT-SCHEMA}.sql` | 15 files, +615/−116: 11 quests (`brellstemple/v0` 1, `brellstemple/v32` 6, `convorteum/v31` 2, `lua_modules` 2) + `zone/client.cpp`, `zone/underfoot_brell_raid.h` | Completes the Audience v32 encounter/admission whose zone/template r70 only introduced. |
| 8 — Convorteum raid progression | `c0f8540` (`rof2-ci-r72-a1-c0f8540758fa`, 2026-12-20) | `peq-rof2-2026-12-20-underfoot-convorteum`, `migrations/underfoot-convorteum/UNDERFOOT-CONVORTEUM-R71-{CATALOG,RECEIPT-SCHEMA}.sql` | 18 files, +586/−44: 16 quests (`convorteum/v31` 15, `lua_modules` 1) + release metadata only | Server code unchanged (no `common/`/`world/`/`zone/` hunks); DB + quests. |

- **Pin server files at r72 (`c0f8540`)**, not r70: `zone/client.cpp` and `zone/underfoot_brell_raid.h` are modified again by r71 (and by later commits — do not take `origin/develop` tip; stop at `c0f8540`). r72 adds no server code.
- **Not yet preflighted:** the two new DB migration pairs and the r71/r72 script closures have only been scoped here (files/counts). Before Phase 7, run the same guard-extraction, read-only preflight and ID-collision audit on `underfoot-audience` and `underfoot-convorteum`, append any drift/ordering failures to Appendix A, and verify r71/r72 quests do not collide with the retired local Convorteum scripts (`convorteum/491xxx` root scripts — delete at cutover).
- Versions: eight content migrations — `vN` Fire170 (595), `vN+1` T8 (596), `vN+2` T9 (597), `vN+3` Coin (598), `vN+4` Emblem (599), `vN+5` Amulet (600), `vN+6` Audience (601), `vN+7` Convorteum (602); gate 594→602 (re-grep at execution; Fire may alternatively be folded into the T8 version).
- r71/r72 low-pop and multiclass tailoring follows the same rules in §10.4–§10.5 (templates `min_players`→1, party helper in the new admission modules, reward/loot audits).

### 10.3 Local custom chain retirement (cutover plan)

**What the local chain owns (inventory before touching):** `lua_modules/uf_progression.lua` + the **36 scripts** that require it (list: `grep -rl uf_progression Release-NMS-Quests --include=*.lua`); old missions **304000–304004** and DZ templates **6200–6204** (live/enabled); the custom Underfoot NPCs, spawn groups, spawns, chests and key sources defined by the chain's generator SQL (`uf_content` / `20260930_uf_*.sql` per the module header — locate and diff before deleting); per-character bucket flags `uf.prog.*` and world data buckets `uf.open.*`; key hand-ins for 88391–88393; Lua-created expeditions on versions 1–3.

**Principle:** do not retire anything early. Keep the local chain live while Phases 0–8 are built and dev-tested; then do one maintenance-window switchover so players never lose Audience/Convorteum or face two Brell progressions. The switchover needs its own EQS migration/receipt and a fresh backup.

**Cutover checklist:**
1. **Backup + inventory:** snapshot `data_buckets` rows for `uf.%`/`uf.open.%` and count held 88391–88393 items; archive the old mission rows 304000–304004, templates 6200–6204 and the uf NPC/spawn rows; record which players have old mission completions.
2. **Turn off the old key economy first:** disable/remove the old raid givers, key hand-in scripts, old key droppers/chests and old raid actors; disable old missions 304000–304004 and templates 6200–6204 (or delete after the backup). Verify no old source still drops 88391–88393 or accepts them as hand-ins.
3. **Delete old scripts:** remove `uf_progression.lua` + the 36 dependent scripts (plus any old Convorteum root scripts in `convorteum/491xxx`) from **both** staging and runtime trees — additive sync will not delete stale runtime copies. Before deleting a shared-path file, confirm it is not also used by non-uf content.
4. **Player state — recommended fresh start:** `uf.prog.*`/`uf.open.*` buckets are archived/ignored (optionally deleted after export). Existing 88391–88393 items in inventories cannot be redeemed by the new chain (they have no custom-data marker and no victory receipt): leave them inert or purge/convert them and announce it. Old 304000–304004 completions are inert; the v559 Tier 6/7 missions (920136–920165) remain the live T6/7 group chain. **Optional grandfathering** (not default): map old bucket/key evidence to synthetic upstream receipts/flags/attendance — it requires fabricating `underfoot_*_raid_events`/victories/attendance rows and matching completed-task rows; treat as a separate design only if the maintainer wants returning players credited.
5. **Announce and verify:** player-facing note that Underfoot raids are now the upstream chain (keys drop in raid caches and are right-click redeemed). Acceptance: no old uf script loads, no old mission/template is enabled, old keys fail closed, new chain works.

**Remaining risk:** some old uf scripts/NPCs may be referenced by non-raid local content; audit before deleting, and do the cutover in a maintenance window with active old expeditions cleared (manual backup first).

### 10.4 Low-population tailoring (solo / 1–3 player friendly)

#### 10.4.1 Group missions — T8, T9, Fire In The Hole

- **DB (in each phase's EQS migration):** set `tasks.min_players = 1` and `max_players = 6` for **920144, 920162, 920170, 920174, 920166**; set `dynamic_zone_templates.min_players = 1`, `max_players = 6` for templates **920144, 920162, 920170, 920174, 920166**. Fire access tasks 920167–920169 and T8 access tasks already have `min_players` 0/1. (v560 precedent: T6/7 tasks and templates were set to 1–6 the same way.)
- **C++:** one predicate for Underfoot proof missions, e.g. `UnderfootProgression::IsProofMission(task)` covering T6/7 `Missions`, `Tier8Requests`, `HatchlingsRequest`, and Fire `920170`; use it for: `RequestRequiringProof` handling, `world/shared_task_manager.cpp` request gate member check (`request.members.size() < 3` → `< 1`, `> 6` stays, allow `Solo`/`Group`), the v560 min-player bypass at `shared_task_manager.cpp:1481` (`Find(task_id)` → the widened predicate), `zone/task_client_state.cpp` proof emission paths, and `zone/zoning.cpp` request checks. Preserve the local proof trailer/`MatchesRequest` shape. This is the same extension of the local v560 path described for D3; without it, T8/T9/Fire fall back to 3-player minimums or bypass proof.
- **Fire In The Hole (920170) specifically:** it is **not** in `Tier8Requests`; it keeps its own native Gotonur acceptance and correlated request packet (`common/fire_shared_correlation.h`: `MaxMembers = 6`, trailer `Roster` accepts count 1–6 and only rejects an empty roster, and `FireAdmissionOrigin` likewise rejects only empty rosters or >6). The remaining question is whether the zone-side request entry (`FireActualGroup` / Gotonur dialogue) allows a solo player with no group; verify with a solo probe and patch that entry to synthesize a 1-member roster if needed. Set task/DZ 920170 to 1–6 as above.
- **Acceptance:** a solo non-GM multiclass character completes all four Tier 8 missions and Kill the Hatchlings, producing `underfoot_tier8_attendance` / `underfoot_hatchlings_attendance` rows for itself; a 2–3 player group gets one row per member; the Tier 8 mask completes with the solo Fire clear; T6/7 solo regression still passes.

#### 10.4.2 Brell raids — party helper instead of raid-only admission

Findings that make this small: the stored procedures already accept **`p_count` 1–54** with a CSV roster and validate it against the expedition's `dynamic_zone_members`; the raid encounter modules build the winner roster from clients present in the DZ (`physical_members()`, `in_roster()`, `member()`), never from `raid_members`; `GetRaid`/`raid_members`/`IsLeader` appear only in the three **admission** modules. So only admission + templates need changing.

**New EQS-only helper `lua_modules/rof2_underfoot_party.lua`** (used by `rof2_underfoot_coin_admission.lua`, `rof2_underfoot_emblem_admission.lua`, `rof2_underfoot_amulet_admission.lua`, and the r71/r72 admission modules): `party(client)` returns `{members = {character_id,...}, leader = bool, kind = 'raid'|'group'|'solo', count = n}`:
- raid valid → leader via `raid:IsLeader(client)`; members = `SELECT charid FROM raid_members WHERE raidid=? AND charid>0`;
- else group valid → leader via the local group API (verify the exact binding: `Group:IsLeader`/leader guid; `client:GetGroup()`); members = the group's members;
- else solo → leader = true; members = `{client:CharacterID()}`.
Then in each admission module: replace the `GetRaid()`/`IsLeader` gate with `party(client)` (requester must be leader or solo); replace roster count with `#members`; require `#members >= 1` and `<= 54` (upstream constants `M.minimum = 6` → `1` where present, hard-coded `< 6` in Emblem/Amulet → `< 1`, messages changed to “Form a group or raid of 1 to 54 members.”); replace every lockout query that joins `raid_members r ... WHERE r.raidid=?` with a query over the party's character IDs against the receipt tables (preserve upstream's event filters: Coin events 304131001–003; Emblem excludes 304132003 and checks `template_id`; Amulet checks `route.template` for fungal/cunning; Audience uses its own rules). Example shape: `SELECT COUNT(*) FROM underfoot_brell_raid_victories v JOIN underfoot_brell_raid_events e USING(dz_uuid,template_id,event_id,instance_id) WHERE v.character_id IN (…members…) AND v.event_id=? AND e.won_at+?>UNIX_TIMESTAMP()`. Keep the leader/solo `CreateExpeditionFromTemplate(spec.template)` call unchanged — it adds the requester's group/raid to the new expedition.

**DB:** set `dynamic_zone_templates.min_players = 1`, `max_players = 54` for **921210–921219** (and the new r71/r72 templates). `p_count`/proc bodies unchanged. `CanEnterUnderfootBrellRaid` (zone entry) stays flag/version based and needs no change.

**Lockout:** set `M.lockout = 3 * 24 * 60 * 60` (72 h) in the three admission modules (the raid modules use `admission.lockout` for recovery/lockout timers; verify no other hard-coded 5-day copy). Lockout checks then compare each party member's own receipts — a solo player's repeat attempt is blocked for 72 h, same as a member of a full raid.

**Receipts/keys:** `record_*` procedures receive the DZ's actual winner roster (1..N); each member gets their own victory row; caches spawn 9 Coin / 6–9 Emblem / 6–9 Amulet copies, enough for any 1–6 player party. No stored-proc or loot changes needed for low-pop.

#### 10.4.3 Event-by-event low-pop audit (1-player then 2–3 player passes)

No blanket HP/damage nerf at port time: EQS multiclass characters are stronger than upstream's single-class baseline, which is the intended difficulty offset. First pass is **solo non-GM**. Patch only **hard body-count blockers** (mechanics that cannot fire with one client) with small fallbacks: allow sequential/repeated interaction, despawn lingering adds after a timeout, lower a required-count threshold, or allow self-targeting. Record measured clear times for a later, data-driven tuning decision if needed.

| Event | Known mechanics to verify with 1–3 players | Low-pop action if blocked |
|---|---|---|
| Fippy's Revenge (Coin) | wave/add handling, Undying rune (`underfoot_undying_rune` absorb), cache claim | fix scripted body-count gate only if solo fails |
| The Unburrowing (Coin) | barrel interaction; upstream's permanent callback fix; pull/timer state | verify barrel can be done solo; no roster assumption expected |
| The Beast Below (Coin) | pull/add handling, HP events, cache | verify solo; patch triggers if they assume multiple clickers |
| Masked Invaders (Emblem bridge) | 6 actors/emblems, sapper/excavator/etc. roles | lower role/emblem count if it requires simultaneous players |
| The Wrath of Brath (Emblem) | underfloor summon (upstream fixed landing), deck movement, adds | ensure a solo player can recover from the summon; timeout/despawn helpers |
| Cliknar Hive Guardians + Queen (Emblem) | Guardians then Queen; Queen's two retreats; 9 amulets | verify retreat phases with one player; adjust thresholds if they count players |
| A Cunning Plan (Amulet) | key rooms (Mutze, Nene, Yeorick), architect/monarch keys, 6 amulets | sequential room/key flow; patch if it expects simultaneous key holders |
| The Fungal Corruption (Amulet) | equipped-tool harvest, dialogue targeting, spores | verify solo tool use; patch count-based harvest steps only |
| Brell's Trials: Deconstruction + Creation (Amulet) | west/east wings, reward room; six Creation recipes (skills 61–69) at stations 304133450–453; manual Experiment, auto-combine refused | solo can run stations sequentially by design; verify skills/tools with one multiclass character |
| An Audience with Brell Serilis (r71) | audit after port/preflight | same policy |
| Convorteum stages (r72) | 7-stage controller; audit after port | same policy |

**QA matrix (live checks require the maintainer's in-chat go-ahead; probe is one client, so multi-client checks need assisted/real login):** (1) solo non-GM multiclass character clears each T8/T9 mission and every raid event, one at a time, recording receipts per character, cache/key redemption, zone gates, and lockout denial after the first clear; (2) a 2–3 player group repeats a representative Coin → Emblem → Amulet → Audience path and a Convorteum stage; (3) T6/7 solo regression; (4) after cutover, the old chain is absent and old keys fail closed. Test with `gm_flag:false`; leave tester state clean.

### 10.5 Multiclass tailoring

**EQS semantics (basis):** multiclass characters carry the union of up to three classes; `Client::GetClassesBits()` is the union mask, and the reference achievement implementation tests `class_mask & GetClassesBits()` rather than `GetBaseClass()` (`docs/rof2-achievement-port.md:32-38`; `zone/aa.cpp` uses `GetClassesBits()`). Lua's multiclass-safe idiom is `e.self:HasClass(Class.WARRIOR)` (commit `8b6bb177` replaced `Class() == 'Warrior'` string checks across epic scripts). `Custom:MulticlassingEnabled` is on and the level cap is 85.

- **Script scan:** the 254 new quest files contain **no player-class eligibility gates**. The only class checks are NPC-class checks (`n:GetClass() ~= 62` for chests in `rof2_underfoot_tier8.lua` / `rof2_underfoot_hatchlings.lua`), which are correct as-is. Still run a final grep for `:GetClass()`, `Class(`, `Classes`, `GetBaseClass` over the r66–r72 quest diff during implementation and convert any player check to `HasClass(Class.X)`/`GetClassesBits()`.
- **T9 920166 reward filter (known single-class assumption):** upstream `ClientTaskState::RewardTask` filters `reward_id_list` items by `inst->GetItem()->Classes & GetPlayerClassBit(c->GetBaseClass())` and lore conflict; the local tree lacks that filter entirely (upstream-only block for 920275–920278, extended to 920166 by r67). The 920166 list is `119682` Song: Autarchian Mindwrack (Bard, 128), `119697` Spell: Compliant Lurch (Enchanter, 8192), `119703` Tome of Drunken Monkey Style (Monk, 64), `119721` Spell: Splash of Runedust (Shaman, 512). **Tailor:** port the filter using `GetClassesBits()` (any of the character's classes matches), keep lore-conflict skipping, pick the first eligible item in list order (deterministic, one reward as upstream). A multiclass Bard/Monk can receive either; a character with none of those four classes gets no list item — verify the universal cache reward (`Autarchian Fistwraps`) plus 105k/exp is the fallback and decide whether to add a class-agnostic fallback option for uncovered class combinations.
- **Loot/equipment usability:** audit `Classes`/`Races`/`ReqLevel` for every item in the new `lootdrop_entries` / `loottable_entries` (Brell caches, Masked Invaders/Wrath/Brath/Guardians/Queen/Trials, T8/T9/Fire loot) and for `reward_id_list` items. EQS equipment class checking may be base-class or union-based — verify the actual equip path; if class-restricted Underfoot loot cannot be used by most multiclass combinations, **EQS-tailor the Underfoot reward/cache items to all classes (`items.Classes=65535`, `Races=65535` where needed)** in the phase migration, or keep restrictions only where the multiclass union check admits them. Key items 88391–88393 are already all classes/races and `ReqLevel=80` (verified). Any item `ReqLevel > 85` must be retuned or flagged.
- **Tradeskills (Trial of Creation):** six recipes 304133720–304133725 use skills 61–69 at stations 304133450–453; there are no class restrictions on the recipes. EQS multiclass can hold several tradeskills; verify the recipes are usable solo (sequential station use), that the required skill levels are reachable with the multiclass tradeskill caps, and that the `tradeskills.cpp` station gating (r70) does not assume a specific class/race. If a character lacks the trade skill, that is expected gameplay (not a bug).
- **Class/race checks on spell/click rewards:** T9's class spells/tomes follow the 920166 filter above; cache gear and Fire/T8/T9 loot need the item-class/equip audit. The Coin/Emblem/Amulet click effects (7651–7653) are item click effects for all classes; verified.
- **Difficulty vs multiclass power:** keep upstream NPC HP/damage first; a single multiclass character is expected to cover what upstream needed a small raid for. Record clear times and adjust only after the solo audit (see §10.4.3).

### 10.6 Updated phase / version plan

| Phase | Content | Version (tentative; re-grep) | Added tailoring in the phase |
|---|---|---|---|
| 0 | Generic RoF raid-cache receipt C++ | — | none (solo-safe cache claim verified) |
| 1 | Fire170 baseline | vN (595) | Fire task 920170 + DZ 920170 min_players=1 |
| 2 | r66 Tier 8 | vN+1 (596) | 920144/920162/920174 tasks+DZ min_players=1; `IsProofMission`/solo gate + Fire native solo check; retire wrappers |
| 3 | r67 Tier 9 | vN+2 (597) | 920166 task+DZ min_players=1; reward filter via `GetClassesBits()`; add hand-in helpers |
| 4 | r68 Coin | vN+3 (598) | party helper + admission lockout/roster rewrite; templates 921210–921213 min=1; 72 h lockout |
| 5 | r69 Emblem | vN+4 (599) | same for 921214–921216; event low-pop audit fixes |
| 6 | r70 Amulet | vN+5 (600) | same for 921217–921219; Creation recipe solo/multiclass check |
| 7 | r71 Audience | vN+6 (601) | preflight new catalog; party helper/min=1; low-pop/multiclass audits |
| 8 | r72 Convorteum | vN+7 (602) | preflight new catalog; party/min=1; 7-stage low-pop audit |
| 9 | Cutover: retire local uf chain | vN+8 (603) | disable/remove old missions/templates/scripts/NPCs; player-state reset/archive; announce |

Gate 594→603 if all nine migrations are used; keep Fire separate (recommended) and re-check the next free number before claiming. Phases 0–8 can be built in parallel authoring tracks, but activation/live acceptance stays ordered; cutover (Phase 9) must be last, after Phases 7–8 pass so Audience/Convorteum never disappear.

### 10.7 Remaining choices / risks after this direction

- **Player-state reset vs grandfathering (recommended: fresh start, §10.3).** If returning players should keep progress, a separate mapping design is needed (old `uf.prog.*` + keys → synthetic receipts/flags/attendance/task completions); old keys will not redeem otherwise.
- **Multiclass loot policy:** relax class restrictions on Underfoot cache/reward loot (`Classes=65535`) vs relying on multiclass union equipment checks. Audit first; put the chosen list in the phase migration.
- **r71/r72 preflight pending:** new DB migrations/quests may add guard failures or overlaps; run the same preflight before Phase 7 and update Appendix A. The r71 server hunks layer on `zone/client.cpp`/`underfoot_brell_raid.h` at r72 state.
- **Low-pop event blockers unknown until a solo run:** budget a tuning iteration after the first 1-player pass; only hard body-count blockers get fallbacks initially.
- **Fire native solo/duo path unverified:** trailer logic supports 1–6, but the zone entry path may assume a group.
- **Lockout 72 h vs upstream 120 h:** one constant per admission module; easy to revisit after player feedback.
- **Version contention / parallel work:** the port now needs up to nine contiguous versions (595–603 if free) and repeats code edits on files with active uncommitted work (evolving items, inventory). Re-grep gate/manifest/`db_version` before every claim; coordinate the landing order (Phase 1 inventory fence vs evolving-item work).

---

## 11. Implementation status (2026-12-23 ~01:05 ET)

Direction applied: the upstream Brell raid chain (r68-r72) is being landed first as a **low-pop, multiclass-neutral replacement candidate** on top of the existing live Tier 6/7 group progression; Tier 8/9/Fire native content remains a later phase. A concurrent session landed the Fire170 DB baseline (`78e474ec` v595, include fix `08bfd18d`); this work did not author those files.

| Commit | Content | State |
|---|---|---|
| `8da5e8d5` | Phase 0: RoF raid-cache claim/open/loot fence C++ | committed |
| `57931d6b` | Brell raid C++ hooks (header, caches tiers 6-8, key mark/redeem, gates, Undying/MaskedGreken, Creation station fence) | committed |
| `2df27afa` | DB v596-v600 (Coin, Emblem, Amulet, Audience, Convorteum receipts/catalogs) + manifest/inc + gate 600 | committed |
| `86987da6` | r68-r72 quest scripts (206 paths) + low-pop party helper and admission tailoring | committed |
| `2bbf291b` | Manifest checks as postconditions | committed |

**Verified this pass:** `rebuild_server.bat` exit 0 with world.exe/zone.exe linked (build6 log); all five migrations applied to live `peq` (14 `underfoot_%` tables including v559's attendance table, 5 `record_underfoot_*` procs, templates 921210-921220 at `min_players=1`, `max_players=54`); `world.exe database:updates` reports v596-v600 `[ok]` and stamped `db_version.custom_version` 595 -> **600** (gate 600); postcondition checks all return a row; Lua `loadfile` syntax passed for 16 changed/new modules; staging quests robocopied to `Build/bin/Release/quests` (also written to staging).

**Tailoring landed in the raid chain:** `rof2_underfoot_party.lua` resolves raid/group/solo context; Coin, Emblem, Amulet and Audience admission request as any unassigned group/raid leader or solo (1-54 instead of raid-only 6-54), with per-character victory lockouts at 72 h; Audience encounter starts with 1 eligible member instead of 3; Cunning Plan group proxy is 920153; Emblem Cunning and all Amulet routes require the full Tier 6/7 attendance set (instead of Tier 8 attendance) plus the upstream coin/emblem/amulet win and flag requirements; redemption drops the unported Fire inventory-fence/session helper (slot + click-casting checks remain, commit failure kicks for reload). Key items 88391-88393 are all/all at ReqLevel 80; Creation recipes are class-agnostic.

**Still owed (not done):**
- Cutover D0: retire the local custom `uf_progression` chain (36 scripts, old missions 304000-304004/templates 6200-6204, NPCs/spawns/key drops, buckets) in one maintenance window with backup; until then both chains share the same key item IDs (old keys now get the new "no earned raid cache receipt" click path, old hand-ins still work). Do not advertise the new chain as live before cutover/QA.
- Tier 8/9/Fire C++ + scripts from the full plan (v595 DB only); low-pop solo proof extension (`IsProofMission`); the low-pop/multiclass loot class audit and T9 `GetClassesBits()` reward filter.
- Guarded/upstream-fidelity migration guards and rollback twins/receipts for v596-v600 (catalogs were applied as tailored INSERT batches without preimage SIGNAL guards because Tier 8/9 baselines are deferred); r71/r72 preflight never ran.
- Live boot and gameplay QA: `start-servers.bat` / zone boot, NPC/quest load errors, solo Coin -> Emblem -> Amulet -> Audience -> Convorteum clear, lockout/gate checks with `gm_flag:false`, multiclass reward/loot usability; world/zone processes were not started and no live character was touched this pass.

---

## 12. Cutover landed (2026-12-23 ~23:25 ET)

**Direction status:** the local custom `uf_progression` chain is retired and the tailored upstream r68-r72 Brell raid chain is the Underfoot raid progression on `main` / live `peq`. No Tier 8/9/Fire native port is required for this chain: its gates use the live Tier 6/7 group attendance plus Coin/Emblem/Amulet victory and flag requirements.

| Commit | Content |
|---|---|
| `b73d6a06` | v602 retirement migration + rollback twin + inc/manifest/version 602; deletes the 37 retired `uf_progression` scripts from staging (runtime tree cleaned separately) |
| `2b069911` | restores missing `lua_modules/achievement_native_delivery_handin.lua` (upstream r72, 43 lines) |

**Retirement applied to live `peq` (v602):** old tasks 304000-304004 set `enabled=0`; old `dynamic_zone_templates` 6200-6204 deleted; 28 custom old-chain `spawn2` rows (givers/instance actors) deleted while stock `brellstemple` v0 spawn 149707 (`#Brell_Serilis`) is preserved; 19 Coin/Emblem/Amulet entries removed from the old `UF_*` chest loot drops. Verified post-state: 5 disabled tasks, 0 old templates, 0 old key loot entries; 0 `uf_progression` references remain in staging or runtime quests. Pre-cutover player state on the old chain was empty (0 completions/in-progress, 0 `uf.*` buckets in `data_buckets`, 0 held key items), so no player-state migration was necessary. Rollback twin: `utils/sql/20261223_retire_uf_custom_raid_chain_v602_rollback.sql`.

**Migration verification:** `rebuild_server.bat` exit 0 (build7, world.exe/zone.exe linked); `world.exe database:updates` reports `20261223_retire_uf_custom_raid_chain_v602 [ok]` and advances `db_version.custom_version` 601 -> **602**; gate is 602.

**Missing handin module fix:** `rof2_arthicrex_sporali.lua` (and later T8/hatchling scripts) require `achievement_native_delivery_handin`; it was absent from local `lua_modules`, which would fail the module load for the T6/7 Arthicrex mission (task 920140) that Amulet/Emblem gating needs. Restored upstream r72 `achievement_native_delivery_handin.lua`; local native bindings already expose `Lua_ItemInst:GetTaskDeliveredCount`, `Lua_NPC:CheckHandin` and `Lua_NPC:ReturnHandinItems`. Residual risk: upstream's native-delivery custody/reconciliation fix (`94e5f727`) is not in this tree and `m_task_delivered_count` is never populated in C++, so complex partial hand-ins may still need a native follow-up; the module loads and simple mission hand-ins are expected to work.

**Multiclass loot audit (raid chain):** new Underfoot raid loot is class/race locked in `items` (e.g. 111000-111222 bitmasks; `ReqLevel=85`, matching the cap 85) but EQS equip validation calls `ItemData::IsEquipable(race, class_bits)` with `Classes & class_bits` where callers pass `GetClassesBits()` (the union of the character's up-to-3 classes). A multiclass character can therefore equip any raid drop if at least one of its classes matches the mask; no class relaxation migration is needed for this chain. Race is checked against the base race. The T9 `RewardTask` `GetClassesBits()` filter is only relevant if Tier 9 is ported later. No class checks exist in the new Coin/Emblem/Amulet/Audience/Convorteum Lua scripts (static scan: 0).

**Post-cutover boot:** `start-servers.bat` launched loginserver, world, UCS, QueryServ, eqlaunch and 35 zone processes (30 dynamic pool + ecommons/bazaar/guildlobby/nexus/poknowledge static boot set) at 23:23 ET. Fresh logs since boot show 0 quest/Lua/module errors. Other static zones (including the Underfoot zones and the v31/v32 raid instances) boot on demand via the dynamic pool.

**QA still owed (not claimed as verified):** no live character login or `questprobe` run was performed this pass (AGENTS live-probe rule requires an explicit in-chat go-ahead first). Still needed: solo/group clear of Coin -> Emblem -> Amulet -> Audience -> Convorteum; confirm T6/7 attendance gating and 72 h lockouts with real characters; Creation station/recipe gate; Audience 1-member start; cache key mark/redemption and inventory fencing; multiclass looting/equipping a raid drop; confirm no old chain NPC/mission/key source is reachable.

**Still out of scope / future:** Tier 8/9/Fire C++ + quests and solo proof extension (`v595` is only the Fire170 DB baseline from the concurrent session); T9 920166 multiclass reward filter; r71/r72 preimage guards and rollback twins for v596-v600; full native hand-in reconciliation if complex deliveries are exercised; optional old NPC/loot-table cleanup (actors are unspawned and inert, so harmless).

---

## 13. First live QA pass on the tester + two runtime blockers fixed (2026-12-24 ~00:45 ET)

### Blockers found and fixed
1. **Twelve raid NPCs silently missing from v596-v600.** The Coin/Emblem/Amulet catalogs clone cache chests (and two Emblem actors) from T9 NPCs 304130101 and 304130105, which are absent in this Tier8/9-deferred baseline; those `INSERT ... SELECT` statements inserted 0 rows without error. A clone-source audit of all 210 `INSERT ... SELECT` statements across v596-v600 found **exactly 12 orphaned targets**: Coin caches 304131104/118/123; Emblem 304132108/111 and caches 304132119/139/159/179; Amulet caches 304133139/159/179. **v603** (`20261223_underfoot_raid_clone_npcs_v603.sql` + rollback twin) reconstructs the two T9 templates from stock clone sources 485911 and 491176, inserts the 12 rows in dependency order, then removes the two temporary T9 rows. Verified post-state: 43/52/72 NPCs in the 304131/304132/304133 ranges, 0 T9 template rows. This is the only clone-source gap in the five raid batches.
2. **Lua database reads broken by old client library against the MariaDB 12.3 server.** Every non-empty `stmt:fetch_array()` (and therefore `rof2_dodh_scene_receipts.read_one`) threw `std::exception: 'Bad optional access'`: the bundled `libmariadb.dll` 3.1.12 returns `MYSQL_FIELD.type = 0` for all columns from this server, so `Lua_PreparedStmt::PushValue` took an unhandled branch and `.value()` aborted. Empty results worked, which is why the failure looked like failed attendance checks. Replacing the runtime and vcpkg-bin `libmariadb.dll` with the MariaDB 12.3 client library (3.4.9; `C:/Program Files/MariaDB 12.3/lib/libmariadb.dll`) fixed the metadata layout without rebuilding against new headers; the old 3.1.12 DLL is backed up in the scratch `tmp` area. **Environment note:** a clean vcpkg export would reintroduce 3.1.12; future builds on this machine must keep the 3.4.9 DLL in `Build/bin/Release` (and the local vcpkg `bin` copy was updated).

### Live QA completed (tester the tester, the tester account)
- Boot after the DLL swap and before the v603 rebuild: loginserver/world/UCS/QueryServ/eqlaunch + dynamic pool started; zone processes load `libmariadb.dll` 3.4.9; fresh logs showed no Lua/SQL errors.
- **Admission gate denial:** before any attendance fixture, saying `face him` to `#Algera_Chindlebolt` (Brell's Rest) returned `You have not earned the victories required to request this expedition.`
- **Expedition creation + low-pop bounds:** after seeding a temporary Tier 6/7 attendance fixture for the tester (all six live tasks 920136/140/148/153/157/165), `plot` to Rodrick Cleanheart in Cooling Chamber created `The Beast Below` (DZ 1106898, instance 354, leader the tester, min_players 1, max_players 54) with no error. `face him` to Algera created `Fippy's Revenge` (DZ 1106899, instance 371) the same way.
- **Instance entry + guide + encounter start:** with GM travel enabled for the atlas zone-in check, then `#gm off` inside, `way` moved the tester into brellsrest version 31 instance 371 (solo); guide `Algera_Chindlebolt` was present at pad 0 (353,192,-27.75) and `begin the raid` started the encounter (`Fippy returns in a new form. Keep the shades away from him.`).
- **Fippy phase transition:** `#damage 500000` on `Fippy_Darkpaw` (2.2M HP) triggered the 80% HP event: Fippy faded and 12 `a_shade_of_Fippy_Darkpaw` + 3 `a_weak_minded_brute` spawned. `#damage 1000000000` on `a_shade_of_Fippy_Darkpaw009` produced a client-killer death, the raid death handler ran (shade removed), and the corpse yielded **Shattered Sabertooth Essence (17566)** to the cursor. The second shade attempt in the same probe run failed because the probe's name anchor selected the first shade's unemptied corpse (probe corpse/naming limitation), not a script error.

### Not verified live / follow-ups
- **Full solo clear** of Fippy (phases 2-5, rune break with 17566 + 21700/21701, cache open/loot) and the remaining Coin/Emblem/Amulet/Audience/Convorteum encounters. The encounter state is per-instance process and resets when the instance idles, so each QA pass must complete within one login session.
- **Cache opening:** caches are class-62 LDoN treasure NPCs opened by the client's `OP_LDoNOpen`; questprobe has no LDoNOpen step yet (only ground-object click/personal loot), so cache opening/coin loot was not exercised. Adding an `ldo_open` probe step is the next QA-tool change.
- **Key redemption:** the C++ mark/redeem paths were build-verified only. A DB-forged inventory Coin did not appear in the probe's login snapshot and `#summonitem`+stow hit the tester's full inventory/lore state; this test fixture route was abandoned and cleaned up.
- **Tier 6/7 missions themselves** were not run during this pass; attendance was seeded as a test fixture (fixture ids 900001-900006). **Multi-class equip** of a raid drop, Emblem/Amulet/Audience request chains and Audience 1-member start remain for the next QA window.

### Cleanup and current state
- All QA fixtures removed: DZs 1106898/1106899/1106900 and their members/instances, test events/victories/flags, the six Tier 6/7 attendance fixture rows and completed archives, and test key items (17566/88391). the tester reset to the Bazaar safe location with `gm=1` restored; runtime debug edits were reverted from staging copies, and temporary diagnostic zone scripts removed.
- Server left **running** after the v603 rebuild with the 3.4.9 client DLL; see the final chat report for the last verification and any remaining owed items.
