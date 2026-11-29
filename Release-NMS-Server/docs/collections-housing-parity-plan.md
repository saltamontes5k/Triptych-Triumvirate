# Collections and housing — parity plan

Measured 2026-11-28 against the live `peq` database and the working tree. Every claim below is
either a DB count (query shown) or a file:line anchor; nothing here is inferred from the upstream
docs alone.

Upstream reference: `nightstalker6669/EQEmu-Database` (content) + their `EQEmu@rof2-integration`
overlay (code). Their DB ships the rows; their code ships the handlers. We have neither wholesale.

---

## 1. Collections (RoF2 collectibles)

### What exists today

| Layer | State | Evidence |
|---|---|---|
| Item type constant | **present** | `common/item_data.h:127` `ItemTypeCollectible` (= 66; Count=65, Container=67) |
| Bazaar search filter | **present** | `common/bazaar.cpp:267` maps it to `items.itemtype = 66` |
| Catalogue achievements | **present, hollow** | 345 achievements in id range 2,000,000–2,100,000, all `enabled=1`; `2040752 Fear in Pieces` and `2060752 Alaran in Chains` exist with `has_reward=1, points=10` — but **0 criteria rows** |
| Achievement categories | **present** | 17 categories named `Collections`; category 2009 has 66 achievement associations |
| Criteria event type | **missing** | `common/achievements.h:28-43` enum stops at `SkillCap = 13`; DB has no `event_type = 14` rows |
| Collectible items | **missing** | `SELECT COUNT(*) FROM items WHERE itemtype = 66` → **0** |
| Ground spawns | present (3,616 rows) | none are collectibles |
| Collectible pool table | **missing** | their `ground_spawn_collectibles(ground_spawn_id, item_id)` does not exist here |

So the *window* already has a place to draw (categories + achievement shells); what is absent is
everything that makes a collection progress.

### Work items

**C1 — event type 14 (small, ~0.5 session).**
`common/achievements.h`: add `Collect = 14` to `EventType`. `AchievementManager` indexes criteria
by event type (`zone/achievement_manager.h:82` `m_criteria_by_event`), so the loader picks the new
rows up with no other change. Copy path: `Client::UpdateAchievementForLootItem` →
`m_achievement_state->ProcessEvent(EventType::LootItem, item_id, 0, quantity)`
(`zone/client_achievements.cpp:3632`).

**C2 — the collect action (medium, ~1 session).**
`Client::Handle_OP_ClickObject` (`zone/client_packet.cpp:5712`) is the ground-spawn click path.
On a spawn whose item is `itemtype == 66`: mark the criterion (`ProcessEvent(EventType::Collect,
item_id, 0, 1)`), consume the spawn for that character, and persist. Decide the model first —
collect-on-click (Live) vs collect-on-loot (simpler, works from any source) — because it decides
whether `ground_spawns` is the only source or one of several.

**C3 — data import (medium, ~1 session, mechanical).**
From their `migrations/rof2-collections` + `rof2-may-collections`: collectible items (itemtype 66),
`achievement_criteria` rows (`event_type=14`, `target_id`=item id), `indicator`/count fields, and
`ground_spawns` placements. Their guards key on `zone.id = 5893`, achievement ids 2040752/2060752
(both already ours) and `items 77389..77396 itemtype = 66` (ours are itemtype 11 — must be
retyped, which is a content decision, not a blind import).

**C4 — pool table (small).**
`ground_spawn_collectibles` exists in their schema for pooled spawns where any set member can
appear at a site. Only needed if we adopt pooled spawns; a fixed one-item-per-site model (their
`10-ROF2-COLLECTIONS-GROUND.sql` does exactly this) does not need it.

**C5 — verification (small, per milestone).**
`#list objects` in the zone + a questprobe scenario that clicks the spawn and asserts the
achievement progress row appears in `character_achievement_progress`. Note `#npctypespawn`-style
commands do not prove ground-spawn behaviour.

**C6 — display check (small).** The client renders categories from the definition packet
(`AchievementManager::DefinitionPacket()`); a Collections category with criteria should appear
with no client patch. If items must show the collectible bit, that rides the item metadata tail
(`common/nms_housing_item_tail.h:96` already reserves a `collectible` slot).

**Recommended order:** C1 → C2 (one achievement, hand-authored row) → verify end to end → C3 bulk
import → C4 if pooled.

---

## 2. Housing

### Handler coverage

69 `RealEstate*`/`GuildTrophy*` opcodes are mapped in `utils/patches/patch_RoF2.conf`;
**20 have handlers**, 49 do not. Of the 49, `docs/rof2-opcode-harvest.md` documents at least 11 as
S2C (`0x2b35 PlotSearchOpen`, `0x087f ItemDelta`, `0x2a9e WorldRemove`, `0x3968 AccessList`,
`0x1baf ItemRemoved`, `0x2cf7 ItemRowAdd`, `0x1097 ItemSummaryUpdate`, `0x4f09 Remove`,
`0x76c6 OwnedListToggle`, `0x0c13 OwnedItemListToggle`, `0x7d28 ItemSummaryForget`,
`0x0351/0x3d94 Nop`) — those need *senders*, not handlers. The rest need direction triage before
any work is scheduled.

### Feature matrix

| Area | State | Anchor |
|---|---|---|
| Plot buy / sell / house swap | live | `nms_housing.cpp` `Handle_OP_RealEstatePurchase/Sale/HouseSwap` |
| Placement begin + commit + pickup + store-all | live | `...PlacementBegin/PlacementCommit/Pickup/StoreAll` |
| Item inspect / query / menu / operation | live | `...ItemMenu/ItemInspect/ItemQuery/ItemOperation` |
| Containers (closet/shed/crate) | live as `nms_house_item.container` rows | `kContainerCrate` etc. |
| House trophies | live | `nms_housing_trophies.cpp` (17 KB) |
| Portals, service NPCs, house pets | live | `nms_housing_portal.cpp`, `nms_housing_service.cpp`, `nms_housing_pets.cpp` |
| Capacity / templates / realtor / addresses | live | `nms_house_capacity`, `nms_house_template` (163), `nms_plot_address` (69), `nms_housing_realtor` |
| Upkeep | **partial** | only `upkeep_paid_until` date; no billing cycle, no catch-up, no escrow |
| Escrow / custody sessions | **not ported** | `nms_housing.cpp:3957` comment; adoption doc §4 |
| ACL (house access) | **missing** | `OP_RealEstateAccess(0x485d)`, `AccessEdit(0x3146)` unhandled; no handler, no table |
| Guild trophies | **missing** | 7 `OP_GuildTrophy*` opcodes, zero handlers; our trophy code is house-scoped |
| Item-list streaming to the manage window | **deliberately empty** | `0x1cef` empty form; `0x087f` deltas absent (doc: a guessed entry can crash the client) |
| Layout load / pack / voting opt-out | **missing** | `0x5b41`, `0x613d`, `0x6573` |

### Work items, in value order

**H1 — ACL (access) — medium, highest player-facing value.** Needs a table (estate id, grantee
char id, permission level) and three handlers: `0x485d` read, `0x3146` write, plus sending
`0x3968 AccessList` back. This is the difference between "my house" and "our guild house".

**H2 — guild trophies — medium.** Seven opcodes, guild-scoped storage, benefit application. Large
by breadth (7 messages) but each body is small; the risk is the benefit semantics (what a trophy
grants). Our house trophy code is a working template.

**H3 — upkeep billing — small-to-medium.** `upkeep_paid_until` already exists; add the cycle
(charge on period boundary, grace, and a "past due" state the client already renders). Skip escrow
custody entirely unless trading houses for currency becomes a requirement.

**H4 — item-list streaming — medium, lowest risk of regression if left alone.** `0x1cef` entries +
`0x087f` deltas are what make the manage window list contents. The doc records a real incident
(wrong 72-byte tail blanked every gear/bank slot) — treat as its own guarded batch with a client
pass, not a quick fill.

**H5 — layout load / pack / voting — low priority.** Layout load is a nice-to-have; pack and voting
are cosmetic until guild housing exists.

**Explicitly out of scope:** the ~200-table `housing_*` overlay, escrow custody, the housing
installer. Adoption doc §4 already ruled these out and nothing since changes that.

---

## 3. Methodology — release receipts

Their repo's real differentiator is not SQL, it is **application evidence**: every batch carries
`applied_status`, forward/rollback hashes, row preimages, "expected affected rows", and honest
qualifiers (installed vs accepted vs native-tested). Ours currently relies on the manifest plus
`utils/sql/nms_content_health_check.sql`.

Adopt a light version:

**M1 — receipt per migration.** `utils/sql/receipts/<version>_<name>.json`:
`{version, description, forward_sha256, rollback_sha256, applied_at, db_stamp, content_counts:{table:rows}, verification_query, verification_result, qualifiers:[]}`.
Generate it from the same generator that writes the migration, so it cannot drift from the bytes.

**M2 — one verifier.** A `utils/sql/verify_migrations.sql` (or a small PowerShell driver) that
walks applied receipts oldest→newest and re-runs each `verification_query`, failing on mismatch —
the SQL analogue of `--check`.

**M3 — status vocabulary.** Use theirs: `applied` / `source_only` / `disabled` / `unknown`, and
never let "row exists" imply "content accepted". This is exactly the distinction AGENTS.md §Rules of
reporting already demands for rules; it just needs to exist for content too.

**M4 — health check extension.** Fold M2's assertions into `nms_content_health_check.sql` so a
release has one command.

Cost: ~1 session to bootstrap with v528–v532 backfilled as the first receipts. Value: every future
content batch becomes auditable by someone who was not in the session.

---

## 4. Suggested sequence

1. **C1 + C2 + one hand-authored collection** — smallest end-to-end proof that collections can work
   at all; ~1.5 sessions incl. probe verification.
2. **H1 ACL** — biggest housing gap that players touch daily.
3. **C3 bulk import** — once the mechanism is proven.
4. **M1–M2 receipts** — before the next content wave, so it lands audited.
5. **H2 guild trophies**, then **H3 upkeep**.
6. **H4 item-list streaming** last, as its own guarded batch with a client pass.

## 5. Decisions needed before starting

- **Collection model:** click-to-collect (Live) or loot-to-collect (simpler, server-truth)?
- **Collectible retyping:** may existing PEQ items be retyped to `itemtype 66`, or only new rows?
- **ACL scope:** character-level grants only, or guild-rank-based too?
- **Guild trophies:** port benefit semantics as-is from their overlay, or author our own?
