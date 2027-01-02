# RoF2 opcode harvest from the rof2-* review layers

Source: the `rof2-*` branches of `nightstalker6669/EQEmu` (GPLv3), replayed onto upstream
develop `c9c8747ac949deddb140d196d241fa4e777500c7` — which is still upstream `develop` head on
2026-10-30. Harvested 2026-10-30.

Method: parse `utils/patches/patch_RoF2.conf` from each branch head and diff the name sets
against this tree's copy. On the 715 names both trees carry there are **zero hex
disagreements**, so the numbers below come from one shared recovery effort, not two.

An opcode name alone adds no behaviour: a name with no `ConnectedOpcodes` entry is decoded and
dropped, and one with an entry runs whatever that handler does. The status section below says
which of these have a handler today.

## Status in this tree (2026-10-30)

All 62 feature names below are now in `common/emu_oplist.h` and
`utils/patches/patch_RoF2.conf`. Implemented handlers:

- `0x2b35` `OP_RealEstatePlotSearchOpen` -- sent before the plot list on a search request
  (`search_type` 4/5) and available as `#housing plotsearch [mode]`.
- `0x21ec` `OP_RealEstateItemMenu` -- the 768-byte frame is answered with Inspect (eqstr 720)
  and, for the lot's owner, Enter (eqstr 723).
- `0x58c7` `OP_RealEstateItemInspect` -- replies with the serialized item, gated on the item
  being the building the lot actually holds.
- `0x796c` `OP_RealEstateInspect` -- the 4-byte estate request is answered with the inspection
  record (type, five ids, four strings, show byte) using the same door/zone ids the snapshot
  registered.
- `0x2aa7` `OP_RealEstateOwnedList` -- sent after the identity and the placed scenes: a full
  replacement list (count + estate ids) of the plots the character or their guild owns.

Every other name is registered against `Client::Handle_OP_Unimplemented`, which logs the
opcode name and size and grants no behaviour. The five upstream renames (`0x659c`, `0x4f4b`,
`0x3377`, `0x5882`, `0x36e8`) are deliberately not added: this tree already maps those
numbers under its older names, so a second name for the same number would collide.

## Counts per branch head (measured before the mapping pass)

| Branch head | Names there | Names here | Missing here | Feature work | Upstream drift |
| --- | --- | --- | --- | --- | --- |
| `rof2-housing` | 701 | 662 | 39 | 33 | 6 |
| `rof2-fellowship` | 707 | 668 | 39 | 33 | 6 |
| `rof2-mercenaries` | 720 | 668 | 52 | 46 | 6 |
| `rof2-spirit-shrouds` | 736 | 668 | 68 | 62 | 6 |

The branches stack, so these are cumulative: housing adds 33, mercenaries adds 13, spirit
shrouds adds 16. Fellowship adds no opcode of its own.

The six "upstream drift" names are not part of this feature work — they are newer upstream
develop opcodes this tree has not taken: `OP_BuffDefinition` 0x659c, `OP_RefreshTargetBuffs`
0x4f4b, `OP_RefreshBuffs` 0x3377, `OP_RefreshPetBuffs` 0x5882, `OP_MercenarySwitch` 0x1b37,
`OP_AvailableTask` 0x36e8.

## Where this tree stands on housing

Mapped and handled in `zone/nms_housing.cpp` (6): `0x45be` purchase, `0x711a` placement
commit, `0x050c` item query, `0x2691` neighborhood, `0x218c` Go, `0x626e` placement begin.

Mapped, then dropped with a log line, by the `NMS_HOUSING_LOG_ONLY` block at
`zone/nms_housing.cpp:606` (13): `0x2036` pickup, `0x3424` item operation, `0x21ba` house swap,
`0x2aa6` escrow, `0x3c8b` text request, `0x58c7` item inspect, `0x5b41` load layout,
`0x613d` pack, `0x6573` voting opt-out, `0x6917` store-all, `0x792c` sale, `0x796c` inspect,
`0x7ad1` action-5 request.

Unmapped entirely (33): the 27 real-estate names and 6 guild-trophy names below.

## Housing: 27 real-estate + 6 guild-trophy names to map

| Opcode | Name (fork) | Shape recovered in the fork's `common/housing/*_wire.h` |
| --- | --- | --- |
| 0x2b35 | `OP_RealEstatePlotSearchOpen` | S2C, one byte; opens the plot-search window |
| 0x2aa7 | `OP_RealEstateOwnedList` | owned-estate list; `estate_wire.h` |
| 0x485d | `OP_RealEstateAccess` | ACL read; `access_policy.h` |
| 0x3146 | `OP_RealEstateAccessEdit` | ACL write; `access_policy.h` |
| 0x507f | `OP_RealEstateTransfer` | ownership transfer; `transfer_consent_wire.h` |
| 0x087f | `OP_RealEstateItemDelta` | single-item estate delta; `item_list_wire.h` (`Packets.deltas`) |
| 0x2a9e | `OP_RealEstateWorldRemove` | remove a world actor |
| 0x2523 | `OP_RealEstatePlacementSource` | placement source selection |
| 0x6213 | `OP_RealEstatePlacementEnd` | leave placement mode |
| 0x1228 | `OP_RealEstateOperationResult` | generic operation result |
| 0x21ec | `OP_RealEstateItemMenu` | 768-byte query (`MenuSize`): `{profile, source, mouse[2], opaque}`; source = 18-byte guid + 2 pad + 3 `u32` location |
| 0x51e3 | `OP_RealEstateCustomInteraction` | custom-interaction menu; `interaction_wire.h` |
| 0x1da9 | `OP_RealEstateExit` | 4-byte body; the client leaves stale buffer bytes, they select nothing |
| 0x51a9 / 0x756a / 0x4b65 | trophy open / toggle / record | `trophy_anchor_wire.h`, `guild_trophy_wire.h` |
| 0x7697 / 0x51ae / 0x08bf | trophy list / timer / clear | as above |
| 0x7bb1 | `OP_RealEstateAnchorConfirm` | placement anchor confirmation |
| 0x1967 | `OP_RealEstateOwnerItemPurge` | owner purge of estate items |
| 0x3e00 / 0x66df | owned item list / archived list | `item_list_wire.h` |
| 0x66bf / 0x68ba / 0x5a63 | sale result / transfer result / transfer consent | `u32` emulator response profile, per the fork's conf comment |
| 0x21ea | `OP_RealEstateBindSpawn` | spawn-to-item binding, "canonical 32 consumed-byte profile" |
| 0x7db5 / 0x7dd2 / 0x039d / 0x7c1d / 0x7a41 / 0x02bc | guild trophy available / active / toggle / save / modify / opt-in | see below |

Guild-trophy bodies, measured in `guild_trophy_wire.h`: Toggle = 12 bytes, Modify = 80,
Save = 68 (four `u32` ids from +20 plus four `i32` tiers), Member/OptIn = 80 (one enabled byte,
NUL-terminated name up to 64 bytes from +8), Available = `{guild, count, ids...}`,
Active = `{guild, favor, remaining_ms, enabled, 4 ids, 4 tiers}`. Every decoder rejects a wrong
size instead of parsing best-effort.

## Layouts worth keeping even without the feature

- `layout_wire.h` — load-layout `0x5b41`: `Load{yard_estate_id, house_estate_id, operations[]}`
  with `UINT32_MAX` sentinels on the wire, converted to 0 only for the server's attached-house
  context. `DecodeLoad` is the reader.
- `escrow_wire.h` — `0x2aa6`: `Message` carrying `Value{type, subtype, i64 amount}` plus
  `EncodeCursorAssignment(action, estate_id, denomination, quantity)`, where quantity is the
  **resulting** cursor state, not a delta.
- `placement_wire.h` — begin 60 bytes, commit 96 bytes with scale `transform[3] > 0` validated;
  the world actor record is scale-first and is not the commit tuple.
- `item_wire.h` — item metadata tail (`EmptyTailSize` = 72) carrying `placeable,
  ignore_collisions, placement_type, definition_id, scale_min/max, upkeep_id, max_per_estate,
  housepet_filename (<=31), interactive, trophy_benefit_id, disable_rotation,
  disable_free_placement, socket subclasses`. `IsNpcItem` = housepet filename present and not
  interactive.
  **Do not graft this tail onto EQS's RoF2 item body (measured 2026-11-12).** The reference
  replaces the quaternary struct's last bytes with it (96 + 72 = 168); this client's item record
  is the full `ItemQuaternaryBodyStruct` (171 bytes under `#pragma pack(1)`, `Placeable` at +96),
  and the stream is walked by position. Appending the tail instead of replacing anything put +72
  on every record, so `OP_CharInventory` rendered only its first item for every character. The
  working zone-in size for the owner was 41934 bytes; the tail build sent 45030 = 41934 + 43×72.
  `zone/nms_housing.cpp` placement actors and `SendRealEstateItemList` do not need it either —
  `patches/rof2.cpp` `SerializeItem` is the only place that touches the item body.
- `item_list_wire.h` — full list plus per-item deltas; the comment warns against truncating to
  a prototype's 32 items.

## Mercenaries: 13 names to map

`OP_MercenaryAutoAssist` 0x0b72, `Assist` 0x7e6f, `TransferRequest` 0x5df8,
`TransferResponse` 0x4333, `Unshroud` 0x69ca, `UnshroudResponse` 0x6e9f, `Dead` 0x038f,
`Restricted` 0x0e52, `RestoreReady` 0x2749, `Upkeep` 0x5f88, `CostUpdate` 0x3cbc,
`CurrencyMessage` 0x29ec, `TimerUpdate` 0x2b4f.

Machine-readable layouts live in the fork at `common/mercenary/rof2_opcodes.json` (15,272 B),
`common/mercenary/wire-layouts.json` (16,429 B) and `PROTOCOL.md`. Its README states the layer
is not standalone: payment paths reuse the housing inventory-session lease.

## Spirit shrouds: 16 names, plus better labels for two of ours

Same numbers wherever both trees name the opcode, so this is labelling only:

| Hex | This tree | Fork |
| --- | --- | --- |
| 0x2ec3 | `OP_ShroudSelectionWindow` | `OP_SpiritShroudSelection` |
| 0x2b37 | `OP_ShroudRequestStats` | `OP_SpiritShroudRequest` |
| 0x6c04 | `OP_ShroudRespondStats` | `OP_SpiritShroudDetails` |
| 0x1cd0 | `OP_ShroudSelect` | `OP_SpiritShroudSelect` |
| 0x79da | `OP_ShroudSelectCancel` | `OP_SpiritShroudCancel` |
| 0x541d | `OP_ShroudProgress` | `OP_SpiritShroudProgressReplace` |
| 0x3823 | `OP_ShroudProgress2` | `OP_SpiritShroudProgressAppend` |
| 0x6562 | `OP_Shroud` | `OP_SpiritShroudTransform` |
| 0x2507 | `OP_ShroudPointsUpdate` (commented "unnamed manager opcode") | `OP_SpiritShroudEquipment` |
| 0x006e | `OP_ShroudStateUpdate` (commented "unnamed manager opcode") | `OP_SpiritShroudAbilityReady` |
| 0x67e8 | `OP_ShroudRemove` | not named there |

Names this tree lacks: `AbilityRequest` 0x3acc, `EquipmentRequest` 0x4b25, `Complete` 0x7786,
`Bank` 0x7b71, `BankItems` 0x1115, `BankEmpty` 0x0728.

### The shroud bank trio

From the fork's `zone/client_spirit_shroud_native.cpp`. The handler revalidates a keeper NPC on
every action and refuses the whole opcode while the player is shroudED, so this is a pre-shroud
storage window, not a container for temporary-form items:

- `0x7b71` `Bank`: `u32 action` + arguments. `action 0` with an 8-byte body
  (`action, keeper_id`) requests the window; the reply is `{u32 0, u32 keeper_id}` and arms a
  120-second menu. `action 5` with a 24-byte body withdraws, key `u64` at +8..+16 (`slot + 1`,
  rejected above 9000). Refusal is `{u32 2, u32 0, u64 max}`.
- `0x1115` `BankItems`: `{u32 0, u32 count}`, then per row `{name, icon u32, key u64,
  stack u32}` — stack size for stackables, 1 otherwise.
- `0x0728` `BankEmpty`: empty-bank notice.

## Hailstone housing cross-reference (2026-11-17)

Source: the Hailstone client, `projecthailstone/hailstone-client` v0.7.1-beta
(`src/net/real_estate_packets.h`, read-only; the numbers are the original client's, taken from
`RealEstateManagerClient_HandleMessage` @0x5b2500 and friends). Method: extract every
`kOpRe*` constant and every `HAILSTONE_OP` entry, then diff the number sets against this
tree's `utils/patches/patch_RoF2.conf`. 633 client numbers against our 658: 41 housing numbers
were already ours under another name, and these eleven had no entry here at all. Added with the
wiring below — name in `common/emu_oplist.h`, number in the conf, and a `k_log_only_rof2`
line so the message logs with its name instead of dropping as unknown. No handler, no behaviour.

| Hex | Name here | Client constant | Direction and shape |
| --- | --- | --- | --- |
| 0x0351 | `OP_RealEstateNop1` | `kOpReNop1` | S2C explicit no-op |
| 0x0c13 | `OP_RealEstateOwnedItemListToggle` | `kOpReOwnedBToggle` | S2C toggle beside 0x3e00 |
| 0x1097 | `OP_RealEstateItemSummaryUpdate` | `kOpReItemSummaryUpdate` | S2C item-summary update (client handler 0x5afe00) |
| 0x1baf | `OP_RealEstateItemRemoved` | `kOpReItemRemoved` | S2C summary row removed |
| 0x2cf7 | `OP_RealEstateItemRowAdd` | `kOpReItemRowAdd` | S2C add one summary row (0x5afe00) |
| 0x3968 | `OP_RealEstateAccessList` | `kOpReAccess` | S2C access list; its last dword is optional. Our 0x485d is the client's `kOpReAccessUpdate` |
| 0x3d94 | `OP_RealEstateNop2` | `kOpReNop2` | S2C explicit no-op |
| 0x4f09 | `OP_RealEstateRemove` | `kOpReRemove` | S2C estate record removal, same body as 0x63fd/0x6fd0 |
| 0x64a3 | `OP_RealEstateItemMenu13` | `kOpReMenu13` | item-menu case 13; semantics unresolved, named for reference |
| 0x76c6 | `OP_RealEstateOwnedListToggle` | `kOpReOwnedAToggle` | S2C toggle beside 0x2aa7 |
| 0x7d28 | `OP_RealEstateItemSummaryForget` | `kOpReItemSummaryForget` | S2C forget the summary |

Direction evidence: every one of these except 0x64a3 has a `case` in the client's inbound
handler `src/net/game_connection_real_estate.cpp`; 0x64a3 is only a constant next to the other
menu cases (0x050c, 0x51e3, 0x7ad1), so it is filed as a C2S request.

Deliberately **not** added: the client's own server-support family `0x1430`-`0x1439`
(`kOpHailstoneGuild`, `kOpHsFiles*`, `kOpHsQuestNpcs*`, `kOpHsZoneLinks*`). Hailstone's
server script (`server/README.md`, `quests/global/encounters/hailstone.lua`) hears those through
`event_unhandled_opcode`; naming them here would route them to `Handle_OP_Unimplemented` and the
script would stop seeing the requests. Also out of scope: the marketplace and player-packet
numbers the client carries (0x0114, 0x09bf, 0x0a37, 0x1e9f, 0x356f, 0x4a74, 0x4b7f, 0x5148,
0x5bd5, 0x76c3, 0x77a7, 0xb07f, 0x004c, 0x0e44, 0x150e, 0x15e7, 0x1f65, 0x2b8e, 0x344f,
0x3ed4, 0x51e5, 0x52f7, 0x5369, 0x5a79, 0x7d50, 0x7d89) — none are housing.

### What the server now sends (2026-11-17)

The list (`0x1cef`) is a merge, not a replacement: the client keys rows by `(estate, row)` and
only appends or overwrites (`game::RealEstateManager::add_item_rows`), so a deleted row survives a
list resend and the whole pane can never be cleared by listing rows. Three incremental messages are
now sent from `zone/nms_housing.cpp`:

- `0x2cf7` `OP_RealEstateItemRowAdd` — one row, same shape as a list entry
  (`WriteEstateItemRow`). Sent on a deposit into an estate and on a yard/interior placement, just
  before the list. The list stays the authoritative refresh; the row is the precise message.
- `0x1baf` `OP_RealEstateItemRowRemoved` — `{u32 estate, u32 row}`. Sent by
  `ReturnFurnitureRow` after the row is deleted, for both summary keys (`door` for the yard pane,
  `kHouseEstateBase + door` for the interior pane); an unknown key is a no-op client-side.
- `0x7d28` `OP_RealEstateItemSummaryForget` — `{u32 estate}`. Sent with the same both-keys rule
  when the lot's last row goes away (`PlotItemCount(door, -2) == 0`), so the pane does not stay
  behind empty-but-populated.

Not wired: `0x1967` (the client's `kOpReItemSummaryRename`, `{u32 re, NUL-terminated name}`).
This tree already maps 0x1967 as `OP_RealEstateOwnerItemPurge`, and a second name for one number
collides (see the renames note above), so the estate name in the Items window waits on that
naming decision rather than being sent under a label that says "purge". `0x1097`
(`kOpReItemSummaryUpdate`) is not decoded by the client at all — it only marks the UI dirty, which
the list and the row already do.

The 41 housing numbers both trees already carry keep this tree's names; only the eleven above were
missing. No existing enum value moves: the names are appended at the end of
`common/emu_oplist.h`, after `OP_NMSWindowEvent`.

## How the mapping is wired

1. The name goes in `common/emu_oplist.h` (appended, so existing enum values do not move) and
   the number in `utils/patches/patch_RoF2.conf`.
2. `zone/client_packet.cpp` holds the single `k_log_only_rof2` table of named-but-unimplemented
   opcodes; `MapOpcodes` registers each against `Client::Handle_OP_Unimplemented`, and only
   where no real handler claimed the opcode, so a log-only entry cannot shadow an
   implementation.
3. Renaming an existing opcode is still not free: check every `ConnectedOpcodes` entry, every
   `OP_` use and any quest API exposure before swapping a label.
