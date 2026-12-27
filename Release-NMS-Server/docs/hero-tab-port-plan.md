# Hero tab — Rockin-Vik port plan

Status: **plan, nothing implemented** (the UI page is the exception, already in
`Release-NMS-Client/ClientFiles/uifiles/default/EQUI_Inventory.xml`). Written 2026-11-22.

Source: `Rockin-Vik/NMS-Release` @ **0321afb** (2026-09-10), sparse clone
(`Release-NMS-Client`, `Release-NMS-Deploy`, `Release-NMS-Quests`, `Release-NMS-Plugins`,
`Release-NMS-Server/zone`, `.../utils/patches`).

Scope: bring the Hero (multiclass add/remove) tab from NMS into EQS, on the **Class** page that
already exists here (hero top, rule, shroud forms bottom). Does not include shroud catalog import.

---

## 0. What the port actually is

Four layers, and only the first is new to EQS:

| Layer | NMS shape | EQS today |
|---|---|---|
| 1. Stat keys `ClassLevel1..16` in `OP_ServerAuthStats` | per-class levels ride the bulk stats packet (§11.1 D11) | stat subsystem **exists**, keys do **not** |
| 2. `OP_HeroRequest` + `Handle_OP_HeroRequest` | client→server add/remove; reply is a bulk stats push | absent |
| 3. `hero_tab.cpp/.h` + stat accessors + click detour | 323-line painter, ScreenID lookups per use | absent |
| 4. Quest policy `EVENT_HERO_REQUEST` → `plugin::HeroRequest` | doors share one Perl policy | plugin exists, no HeroRequest |

The reason the port is small on the server side is that EQS already inherited
`Custom:ServerAuthStats`, `SendBulkStatsUpdate`, and the multiclass core
(`AddExtraClass`/`RemoveExtraClass`, `GestaltClasses` bucket).

## 1. Current EQS state (verified)

| Thing | Where | State |
|---|---|---|
| `AddExtraClass` | `zone/client.cpp:14938` | yes — bool, no reason code, **no shroud guard** |
| `RemoveExtraClass` | `zone/client.cpp:14976` | yes — unscribes/unmems/untrains/ejects; **no shroud guard** |
| class cap rule | `Client::GetMaxPlayerClasses` (`Custom:MaxPlayerClasses`) | yes — NMS's name is `Custom:MaxMulticlasses` |
| `StatEntry` enum | `common/eq_packet_structs.h:1429–1559` (`statMax` at 1559) | yes |
| `SendBulkStatsUpdate` | `zone/inventory.cpp:3994` | yes — sends `statMax-1` entries |
| dll stat decode | `MQ2Labels.cpp:1113–1132`, `eStatEntry` at 189 | yes — **tolerant**: skips keys `>= eStatMax` |
| multiclass helpers in dll | `ClassAbbr[17]`, `BuildClassAbbrFromMask`, `GetClassAbbreviationString` | yes |
| dll send helper | `SendEQMessage` — `eqgame.cpp:3668`, declared `MQ2Main.h:471` | yes — P3 needs no new transport |
| dll feature flags | `_options.h` | yes — the P3 flag goes here |
| `OP_HeroRequest` | — | **absent** |
| `hero_tab.cpp/.h` | — | **absent** |
| `EVENT_HERO_REQUEST` | `zone/event_codes.h` | **absent** |
| `plugin::HeroRequest` | `Release-NMS-Plugins/NMS_multiclass_utils.pl` | **absent** (has `AddClass`, `RemoveClass`, `IsValidToAddClass`) |
| `#hero` command | `zone/gm_commands/` | **absent** (NMS: `gm_commands/hero.cpp`) |

## 2. Opcode: 0x140C is taken here

NMS reserves `0x140C`. **This server already uses it.** `patch_RoF2.conf`:

| Value | Owner |
|---|---|
| 0x1400 | `OP_CustomDiscTimer` |
| 0x1402–0x1409 | waypoints, character sets, `OP_SuppressBuffNameInfo` |
| 0x140A | `OP_NMSWindowData` |
| 0x140B | `OP_NMSWindowEvent` |
| **0x140C** | **`OP_NmsLootOffer`** |
| 0x140D | `OP_NmsLootDecision` |
| 0x140E | skipped (free) |
| 0x140F | `OP_ClientReport` |
| 0x1410 / 0x1411 | `OP_PersonalLootList` / `OP_PersonalLootAction` |

### Verdict: **0x1401 is free — CONFIRMED 2026-11-28** (maintainer asked for the check first)

| Check | Result |
|---|---|
| `0x1401` in this tree (server `common`/`zone`/`world`, all `utils/patches/*.conf`, client dll, `reference/`, `tools/dev-client/crates`) | **0 hits** |
| `0x1401` in EQEmu upstream `master` `patch_RoF2.conf` (753-line canonical RoF2 dump) | **0 hits** |
| Stock RoF2 opcodes in the whole `0x14xx` range, per that dump | **4 only**: `0x1444`, `0x14bf`, `0x14c6`, `0x1456` — all already mapped here |
| `0x1401` in NMS (conf + dll) | unused — NMS left it free too and took `0x140C` |
| Git history (`git log -S`) | no commit ever assigned it |

So `0x1401` is not a stock RoF2 opcode and has never been claimed in this lineage. **Take it.**

Three guard rails:

1. **Strict decode.** The handler must require exactly 8 bytes, `op` in {1,2}, and
   `class_id` in 1..16, and drop anything else silently. That makes an unmapped-stock packet
   landing on 0x1401 (if one exists that the canonical dump does not name) a no-op instead of a
   class change.
2. **Do not take `0x140E`.** The conf explains it: the `/nmsloot` block says the Hailstone add-on
   "keeps ITS numbers" and "only 0x140E is skipped" — it is deliberately withheld, not free.
3. Record the assignment in the `#CUSTOM` comment block at `patch_RoF2.conf:748`, because this
   region has been double-booked before (`0x140A`/`0x140B` are the NMS window channel *and* the
   module's loot channel per that same comment).

Hero is **client→server only**, so no server→client encoder is needed: the reply is the existing
`OP_ServerAuthStats` push. A collision would only affect our own traffic.

## 3. Decisions

| # | Decision | Why |
|---|---|---|
| D1 | Hero opcode = **0x1401** (verified free, §2), not NMS's 0x140C. | 0x140C is `OP_NmsLootOffer` here; 0x1401 is absent from the canonical RoF2 table. |
| D2 | Phase 1 handler calls the existing bool `AddExtraClass`/`RemoveExtraClass` and composes refusal text inline. Do **not** port NMS's `AddClassResult`/`RemoveClassResult` reason-code API up front. | The reason-code API (`client.cpp:15000–15116`, plus Perl/Lua bindings) is a refactor of every door. Port it only if message parity with the guildmasters is required. |
| D3 | Keep `Custom:MaxPlayerClasses`. Do not import `Custom:MaxMulticlasses`. | Same semantic, our names are already deployed in quests. |
| D4 | **Ship the server keys first, dll second.** | `MQ2Labels.cpp:1128` already skips unknown keys, so an old dll receiving 16 extra entries is safe; the reverse (new dll, old server) just shows an empty list. No lockstep release needed. |
| D5 | Add the shroud guard NMS never needed: `AddExtraClass`/`RemoveExtraClass` return false while `IsShrouded()`, and the handler refuses before dispatch. | `RemoveExtraClass` unscribes spells, untrains discs and ejects worn items — fatal against a shroud snapshot. See `shroud-tab-ownership-spec.md` D5. |
| D6 | New event constant in `zone/event_codes.h` + `perl_event_export_settings` row; confirm the next free id, do not reuse NMS's 146. | Event ids are global; ours has drifted. |
| D7 | The tab stays as built: one **Class** page, hero top, rule, shroud forms bottom. No sixth tab, no takeover of the stock ACP controls. | Already shipped in the XML; keeps the shroud row home intact. |

## 4. Phases

| Phase | Work | Exit criteria |
|---|---|---|
| **P1** | Server stat keys: 16 entries inserted **before `statDummyValue`** (trap below), not after it; `GetStatEntryValue` cases; dll `eStatEntry` mirror in the same order; `NMS_GetClassesBitmask`/`NMS_GetClassLevel(/_Raw)`/`NMS_GetClassAbbr` accessors. | Old dll + new server: no UI change, stats still correct. New dll + new server: accessors return real per-class levels (probe with `/echo` or a temporary debug print). |
| **P2** | Opcode: `emu_oplist.h`, `patch_RoF2.conf` (0x1401), `client_packet.h` decl, `Handle_OP_HeroRequest`, REGHANDLER entry; handler = D5 guard → D2 bool call → `SendBulkStatsUpdate()`. **Written 2026-11-28** — strict 8-byte decode, shroud guard, combat guard (`IsEngaged`), red refusal lines; `AddExtraClass`/`RemoveExtraClass` now also refuse while shrouded. | A hand-built 8-byte packet (or `#hero`) adds and removes a class; shrouded character is refused. Link still owed (live zones). |
| **P3** | Client tab: port `hero_tab.cpp/.h`; `vcxproj` entries; `HeroTab_OnStatsUpdated()` call after the stat-map refresh; `HeroTab_HandleClick()` from the existing `CSidlScreenWnd::WndNotification` detour; `_options.h` flag. **Written + built 2026-11-29.** Opcode changed to 0x1401; accessors live in `MQ2Labels.cpp`; flag `isHeroTabEnabled` in `_options.h`. Build note: this machine has only the v145 toolset and SDK 19041, so the dll was built with `/p:PlatformToolset=v145 /p:WindowsTargetPlatformVersion=10.0.19041.0` overrides (the project file still pins v142/18362 and was not edited). | Tab lists 16 classes with levels/status; Add/Remove work; list survives `/loadskin`. |
| **P4** | Quest policy: `EVENT_HERO_REQUEST` dispatch (global player script only), `global_player.pl` case, `plugin::HeroRequest` in `NMS_multiclass_utils.pl` (reusing `AddClass`/`RemoveClass`). | One policy for the tab, guildmasters and Lady Lachesis; refusal text comes from one place. |
| **P5** | `#hero` GM command — **done 2026-11-28** as a registration of `command_multiclass` under the name `hero` (same list/add/remove/forceadd policy, target-or-self), so the tab, guildmasters, `#multiclass` and `#hero` cannot drift. Listed in `GM-COMMANDS.md`. | `#hero add 5` / `#hero remove 5` work for a GM. |

P1 and P2 can land without the dll; P3 is the first phase that needs a client build.

## 5. Risks

| Risk | Mitigation |
|---|---|
| Stat enum drift between server and dll (order matters, `statMax` is the count) | Insert both sides in one commit; keep `ClassLevel1..16` contiguous. |
| **`statMax-1` send loop drops the last enum value.** `SendBulkStatsUpdate` sends keys `0..statMax-2`, so a key appended after `statDummyValue` (the current last-before-sentinel) is **never transmitted**. Insert the 16 keys *before* `statDummyValue` so `ClassLevel16` is the last sent key and `statDummyValue` stays the unsent dummy. |
| `RemoveExtraClass` destructiveness inside a shroud | D5 guard, tested with the legacy shroud path before the shroud engine is unified. |
| `OP_HeroRequest` colliding with an unlisted 0x1401 use | Verified free (§2). Handler strict-decodes size/op/class_id, and the conf comment records the assignment. |
| Tab repaint storms (`OP_ServerAuthStats` fires on every HP/mana tick) | Port NMS's dirty-check memo (mask/level/selection/list pointer) rather than redrawing per packet. |
| Quest door drift: tab adds, guildmasters remove, plugin rules disagree | P4 makes `plugin::HeroRequest` the single entry; the tab only sends and displays. |

## 5.1 Class-tab economy and staff cap (updated 2026-12-27)

| Rule | Default | Effect |
|---|---|---|
| `Custom:HeroClassChangeCost` | `0` (platinum) | Charged per add or remove through `OP_HeroRequest` when set above 0. Default 0 = free. |

- **Class changes are free** from the Class tab, the Bazaar guildmasters and Big Bird. Big Bird no longer charges Triune of Fate to remove a class; his AA resets and level changes keep their prices.
- **Staff are exempt** from the fee and from `Custom:MaxPlayerClasses` (`GetGM()` or `Admin()` >= `AccountStatus::GMAdmin`).
- When the rule is set above 0, the fee is charged *before* the change and **refunded** if the change fails, so a refused request never costs anything.
- Preconditions are checked before money moves: already-held on add, not-held and last-class on remove, cap for players.
- `OP_HeroRequest` op 3 (class_id unused) ends the shroud from the same page (`Hero_RemoveShroudButton`, 120×22 under the shroud detail pane); the server refuses when not shrouded or in combat and otherwise calls `Client::RemoveShroud()`, which restores the legacy snapshot or the native spirit form and reloads the client.
- Every successful class add — Class tab, guildmaster, `#hero`/`#multiclass`, or a quest script — runs `Client::AddExtraClass`, which credits tutorial task 3's optional "Gain additional Classes" activity (3, 2) once. The Class tab no longer leaves new players stuck at 0/2 for selecting classes there.
- To tune without a rebuild, add a `rule_values` row for `Custom:HeroClassChangeCost`; until then the compiled default applies.

## 6. Open questions

1. Reason-code API (D2) — ship inline messages now, or port `CanAddExtraClass`/`CanRemoveExtraClass` first so all three doors share wording?
2. Does EQS keep NMS's catch-up rule at all (join-at-watermark)? Our `AddExtraClass` has no watermark parameter, so the port either drops catch-up or grows the signature.

**Settled 2026-11-28:** opcode `0x1401` (§2); `#hero` is in scope (P5); tab is one **Class** page, hero
top / rule / shroud forms bottom.

## 7. Coordination note

Another session has uncommitted work in this tree on the marketplace opcodes
(`common/emu_oplist.h`, `zone/client_packet.cpp`, `zone/client.h`, 216 insertions). **P2 touches two of
those same files**, so take P1 first (stat keys only: `common/eq_packet_structs.h` and
`zone/inventory.cpp` are untouched by it), then re-read `emu_oplist.h`/`client_packet.cpp` before
editing them so the marketplace block is preserved.
