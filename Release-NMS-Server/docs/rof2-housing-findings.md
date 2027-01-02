# RoF2 Player Housing — Investigation Findings

Status: server-side housing is implemented and working; the client-side neighborhood gate
(`RealEstate[+144]`) was **root-caused on 2026-10-25 — see §9**: the definition "kind" must be
the raw integer 5, and we were sending the IEEE bits of 5.0f. Everything below stands except
where §9 corrects it.

Client under test: RoF2 (`<client-root>\client\eqgame.exe`, ASLR on, image base 0x400000 in IDA).
Server: EQS / Triptych Triumvirate (`Release-NMS-Server`).

---

## 1. What works (verified in game or against the live DB)

| Feature | Evidence |
|---|---|
| Neighborhood list renders in the client | the client requests it (0x2691) and we answer; user saw the window populate |
| Item-based placement persists | DB: lot 19 owned by char 3, `house_id 2`, `house_zone phinterior1a1`, item 61922 consumed from slot 26 |
| House interior reachable | user's key test; `#housing enter` uses the same `MoveZoneInstance` path |
| Enter / leave | `#housing enter`, `#housing leave`, `#leaverealestate` all work |
| Guild plots | `#housing guildplot`, guild-aware ownership in `place`, `#housing bind`; SQL verified (promote lot 18 → 75 player / 1 guild, reverted cleanly) |

Server surface: `nms_housing.cpp` (~1000 lines), `nms_neighborhood` + `nms_plot` tables, commands
`list claim release bind place enter leave guildplot send exterior`.

---

## 2. The neighborhood gate — the blocker

`sub_74BB00` (the handler behind every real-estate action and `CMD_REAL_ESTATE_LEAVE`):

```c
if ( sub_7F5F70( manager[36] ) )   // manager + 0x90 = +144
    sub_74BA70(this);
else
    ShowError(eqstr 8078);          // "You must be in a neighborhood to use that."
```

`sub_7F5F70` returns **true only for the value 5**; `10` is the miss default.

### Who writes +144

Exactly three sites in the whole binary (found by scanning every `mov [reg+0x90], imm` and
`mov [reg+0x90], reg` in .text):

- the manager constructor `sub_5B21E0` and two resets — write the constant **10**
- `0x5B30C3`, inside `case 0x6FD0` of `RealEstate::HandlePacket` (`sub_5B2500`)

```c
case 0x6FD0u:
  v39 = sub_7FE100(new 0x58);            // RealEstate object
  (*v39->vtable[3])(v39, &payload);      // deserialize  (sub_7FDF00)
  a1[35] = v39[5];                       // +140
  a1[36] = sub_7F4FA0(v39[8]);           // +144 = lookup(object+32)
```

### Object deserializer `sub_7FDF00` (vtable slot 3, vtable at 0xA1052C)

Reads in order, all bounds-checked:

| payload | lands at |
|---|---|
| u32 ×3 | +20, +24, +28 |
| **u32 (4th)** | **+32 — the lookup key** |
| u32 ×2 | +36, +40 |
| string, string | +48, +44 |
| u32 | +52 |
| u32 count | — |
| string | +56 |

### Definition table

- Lookup `sub_7F4FA0(this, key)`: buckets at `*(this+1)`, count at `*(this+2)`,
  key compared against `node[27]` (+108), **returns `node[15]` (+60)**, miss → 10.
- Insert `sub_7F52F0(this, struct, key)`: buckets at `*this`, count at `*(this+1)`,
  writes key to `node+108`, no validation.
- Insert is called with `ecx+4`, lookup with `ecx`, so **both resolve to manager+120/+124** —
  the same hash array and the same modulo. Verified by disassembling the 0x2698 case at
  0x5B27A2 (`mov ecx,[ebp+74h]`) and the 0x6FD0 case at 0x5B30AE.

### Definitions: ONE map, fed from the file at startup AND merged from the wire (§9)

```c
case 0x2698u:
  v13 = a1[29];            // the file-fed definition map (manager dword 29 / +116)
  sub_7F5B60(v13, &reader);  // parse entries (sub_7F4C90) and insert into v13+4
  sub_7FC6B0(&reader);     // second list
  sub_5AAAD0(a1[30]);
```

CORRECTED 2026-10-25 (§9): the manager constructor builds the definition map itself
(`sub_5B21E0` → `sub_7F5CE0`, stored at manager dword 29 / +116) and populates it from
`RealEstateDefs.txt` via `sub_7F5380`; parse problems are reported to `RealEstateErrors.txt`.
`case 0x2698` merges wire entries into that **same map** (`v13 = a1[29]` at 0x5B27A2), and the
`0x6FD0` lookup reads the same `a1[29]`. The file ships with no client, but the client does read
it when present. "Seeding the file changed nothing" was true and misleading at once: insert
PREPENDS to the bucket chain (`sub_7F52F0`), so the wire entry for the same id shadowed the
file's — and the wire entry carried the broken kind value (§9).

Definition entry format (`sub_7F4C90`), all fields mandatory:

```
u32 id · u32 ×8 · u32 kind · u32 · string (length-prefixed)
u32 · u32 · u32 ×3 · u32 · u32 child-count (+ count × u32 children)
```

- The kind is struct index 15 (node+60) — the gate value. Defaults to 10, must be the **raw
  integer 5**. CORRECTED 2026-10-25 (§9): every field is stored verbatim (`mov dword`; the
  "f32" here was Hex-Rays type noise), and sending the IEEE bits of 5.0f (0x40A00000) as the
  kind is what broke the gate. Field order verified: id, slots 7–14, kind (15), slot 16,
  string (slot 3), slots 17/18, slots 19–21, slot 22, child count.
- **Short reads do not fail safe.** Three parsers in this handler (`sub_7F5B60`,
  `sub_7F4C90` line ~146, `sub_7FC6B0`) fall back to using the *reader's own address* as the
  value when the buffer is exhausted, which then drives a `do { } while` loop for billions of
  iterations and **crashes the client**. Every trailing field and the second list's count must
  be present.

---

## 3. The exterior packet `0x626E`

Dispatcher `case 25198` at 0x4D058A. Parsers run big-object first, then small-object
(confirmed via the thunks at 0x4D5510 / 0x4D6780, which take the *pushed* pointer).

```
sub_505400:  string(null-terminated, ≤63), u8, u32, u32, string16(null-terminated, ≤16),
             u32 ×3 (+36,+40), u32 ×9 (+124…+148 in the caller's reads),
             u8 ×3, u32 ×8 (+156…+184)
sub_4D60E0:  u8, u16, u16, u16
inline:      u8, u8, u8, u32, u32, u32, u32 count, count × (u32,u32), u32, u32
```

Four defects found and fixed, each independently fatal:

1. **Strings are null-terminated**, not length-prefixed (`strlen`, not a u32 length).
2. **The 16-char identifier must be valid** — `sub_80C920` accepts it only when `strlen == 16`
   *and* decode/re-encode reproduces it. Codec: custom base64, alphabet `0-9A-Za-z+-`,
   table at 0xB61D20; `sub_80C6A0` packs, `sub_80C520` unpacks.
3. **World coordinates are integers**, not float bit patterns (`sub_5384D0` stores int params
   straight into its payload and bounds-checks against integer world limits).
4. **Eight tail dwords, not ten** — two extra shifted the small object by 8 bytes.

With those corrected the packet is 161 bytes and a faithful port of the parser consumes exactly
161/161.

Observed behaviour in game: the client **parses** it (a real-estate placement flow opens) then
rejects it locally with eqstr **5223** "Your real estate item request failed" and sends nothing
back. So it is being read as an *item placement*, not a building spawn — the field semantics
beyond the name/position are still unknown.

Useful safety property: unlike the plot-list reader, every read in `sub_505400`/`sub_505A50` is
bounds-checked, so a short packet leaves defaults rather than overrunning. `sub_80C9B0` (used by
the plot list) is the one that overruns.

### Placement call mapping (0x4D07A3)

`sub_558BB0` receives: a2 manager+0x84, a3 big object, a4 small object, a5–a7 the three bytes,
a8–a10 the three u32s, a11 0. So the small object and those bytes carry the placement parameters
— they are the most likely home of the transform or model selector.

---

## 4. Exteriors are not in the zone's asset list

`neighborhood_assets.txt` (identical in both clients) lists only:

```
stonesquare.eqg  Tradeskill_objects.eqg  phteleporting.eqg  voidportal.eqg
furniture01/03/06/07/10/12.eqg  it12043.eqg  IT23651.eqg
```

No house models — houses are streamed in by the real-estate system. But the models exist on disk:
`thulehouse1.eqg` (24.7 MB), `thulehouse2.eqg` (25.8 MB), `chapterhouse.eqg`,
`housegarden.eqg`. They are PFS archives, so object names are not in plain text and would need
the PFS container parsed.

A static-object stand-in (add the `.eqg` to `neighborhood_assets.txt`, place it as a `doors` row)
remains the pragmatic route to a *visible* exterior if the renderer stays unreachable.

---

## 5. Retail design notes (from the official HoT housing guide)

- Neighborhoods are instanced zones with ~71 plots; more spawn as they fill; each has a name.
- Max **two** plots per player. Bought by clicking the stone marker or the low stone border.
- **Houses are placeable items**, one per plot; placing one grants access to a separate instanced
  zone. Entering is via the house's front door; **retail houses have no interior door** — you leave
  through the real-estate window or `/leaverealestate`, which zones you back outside the plot.
- Plot storage is the "shed", interior storage is the "closet", vault slots cap lower than total
  items (e.g. 300 total / 60 vault).
- Guilds effectively get their own neighborhood; unguilded players form the shared "guildless"
  pool. `nms_neighborhood.guild_id = 0` models that today.

---

## 6. Hypotheses that were disproved

Recorded because each cost real time:

- **"The gate setter is unreachable."** False — the 0x6FD0 case runs; the client echoes back the
  `+140` value we send.
- **"`RealEstateDefs.txt` must exist and be correct."** False — it ships with no client.
- **"The definitions file is loading because no error file appears."** Meaningless — the error
  writer is not a file logger; absence proves nothing either way.
- **"Insert and lookup use different tables."** False — both resolve to manager+120/+124.
- **"The definition entry is keyed wrongly."** False — `lea ecx,[ebp-7C]` then
  `call sub_7F4C90`, and the key is read straight back from that slot.
- **"Ordering: send definitions before the first identity."** Implemented; the gate still refuses.
- **"The 16-byte id is optional / the strings are length-prefixed / coordinates are floats."**
  All three were wrong and all three were fixed; none of them made the building appear.
- **"The definition kind is a float — send the IEEE bits of 5.0f."** THE ROOT CAUSE (§9). The
  parser stores raw dwords and `sub_7F5F70` accepts only the integer 5.
- **"Seeding RealEstateDefs.txt changes nothing, so the file is a dead end."** Misleading — the
  file IS loaded by the manager ctor, but insert prepends, so the wire entry for the same id
  shadowed the file's node (§9).

---

## 7. Open questions

1. ~~**Why does the lookup still return 10**~~ ANSWERED (§9): it was never returning 10 on the
   hit path — the hit returned 0x40A00000 (the IEEE bits of 5.0f we sent as the kind), which
   fails `sub_7F5F70`'s switch exactly like a miss. Table identity was never the problem: one
   map at manager dword 29, shared by the file loader, the 0x2698 merge, and the 0x6FD0 lookup.
2. **What are the real semantics of the `0x626E` placement fields** (small object and the three
   bytes)? Needs a reference packet. The cleanest source would be the client's own *writer* for
   0x2698 and 0x626E — read the sender instead of inferring from the receiver. This is the single
   highest-value next step and is cheap now that an IDA MCP is available.
3. **Interior identity.** `SendRealEstateIdentity` only fires when the zone is named
   `neighborhood`; inside `phinterior*` the client has no real-estate context at all, which is
   why the Real Estate Items window shows *Yard/House/Crate: N/A* and an empty list there.

## 8. Unexplained observation

An upstream EQS-derived server is reported to have working housing/trophy placement, with
screenshots and video of Plot Search working. That means the gate is satisfiable on some client
build. What upstream does differently is unknown and was **not** pursued further — probing another
live server is a ban risk and not worth it.

---

## 9. Resolution (2026-10-25): the gate kind must be the raw integer 5

Every link below was read from the binary (IDA, `<client-dump>/ida/eqgame.i64`; addresses verified
byte-identical between the IDA build and the live spellbook-patched exe, so all RVAs hold):

1. The definition map is a **single object at manager dword 29 (+116)**: the manager ctor
   `sub_5B21E0` builds it via `sub_7F5CE0`, which loads `RealEstateDefs.txt` (`sub_7F5380`:
   first line discarded as a header, 23 `^` tokens per record; the MaxNonRE/MaxPets
   validation CLAMPS to MaxItems and logs to `RealEstateErrors.txt` — it never rejects a
   record), then `sub_5B5890` stores it at `a1[29]`.
2. `case 0x2698` calls `sub_7F5B60(a1[29], reader)`: per entry it parses the record with
   `sub_7F4C90` and inserts with `sub_7F52F0(map+4, record, &id)` — the **same map** the ctor
   fed. Insert **prepends** to the bucket chain, so a wire entry for an id that also exists in
   the file shadows the file's node.
3. `case 0x6FD0` deserializes the identity object (`sub_7FDF00`), then
   `sub_7F4FA0(a1[29], object+32)`: buckets at `*(map+1)`, key compared raw against
   `node[27]`, **returns `node[15]` verbatim**, miss → 10.
4. `sub_7F5F70` is a switch on that value; **only case 5 returns true**. Any other value —
   including 0x40A00000 — falls through to default → false → eqstr 8078.
5. `sub_7F4C90` stores every field with a plain `mov dword` (Hex-Rays renders these as float
   only because the record local is reused for floats later — same illusion as the file
   loader's `COERCE_FLOAT`, which the assembly at 0x7F553B disproves: `mov dword ptr
   [ebp+ArgList], eax`). The file parser likewise stores `atoi(token 14)` raw. The kind is an
   integer everywhere.

The server was sending `memcpy`'d IEEE bits of `5.0f` (`0x40A00000`) as the kind. Every gate
test ever run failed on that alone; "the lookup returns 10" was an inference from the miss
default, never an observation. This also explains why the stand-in file "changed nothing": the
file's kind-5 node was loaded at ctor, then shadowed at zone-in by the wire node carrying
0x40A00000 for the same id.

**Fixes applied 2026-10-25:**
- `nms_housing.cpp` `SendRealEstateDefinitions`: send `U32(5)` raw; comments corrected. Server
  rebuilt green and restarted.
- `RealEstateDefs.txt` / `RealEstateDefRel.txt` refreshed in the live client dir and copied to
  `Release-NMS-Client/ClientFiles` (kind 5; MaxItems 300 / MaxNonRE 60 / MaxPets 10; dangling
  `1^1` DefRel row removed). The file is the belt, the wire defs the suspenders — both now
  produce kind 5, so shadowing order is irrelevant.

**In-game verify owed:** full client RESTART (the map is a per-process singleton built once at
ctor — a re-zone is not enough), zone into `neighborhood`, attempt a gated action; expect no
eqstr 8078. `RealEstateErrors.txt` should stay absent.

---

## 10. Post-verify (2026-10-25): gate 8078 is dead; the second gate (eqstr 727) is decoded

**Verified in game:** after the §9 fix the client accepts the neighborhood — the Plot Search
window renders owned plots ("Type Player / Owner the owner") and the previously ubiquitous
"You must be in a neighborhood" spam is gone. Plot recognition works.

### The second gate: eqstr 727 — "You must be inside a plot or house to use that."

Fired by `sub_747E50` (registered through a UI callback table at `0x9f86dc`; this is what
lot-door edit / manage actions run through):

```c
sel = *(manager + 152);                    // dword 38, ctor/reset default -1
if (sel == -1) → 727
node = plot_map_lookup(sel);               // map at manager+4: buckets mgr+4, count mgr+8
if (!node || node[0] == 0) → 727           // nodes: [0]=object ptr, [1]=key id, [2]=next
else proceed
```

### Manager state model (offsets, all CONFIRMED)

| Offset | Meaning |
|---|---|
| +136 | last spatial-update timestamp |
| +140 | current neighborhood id (0x6FD0 object+20) |
| +144 | context kind (defs lookup of object+32; only 5 passes `sub_7F5F70`) |
| +148 | the real-estate object id under the player's feet |
| +152 | the id of the HOUSE object on that plot (what eqstr 727 tests) |
| +156, +160 | further selection slots (+160 = a sub-result's +20 from `sub_5B0A10`) |
| +164/+168 | placement-request in-flight flag / timer |
| ctor `sub_5B21E0`, reset `sub_5B1CF0` | all of the above to -1 / 10 / 0 |

### The spatial updater — who writes +148/+152

`sub_5B0A10` (manager tick, ~1 Hz):

```
if (mgr+12 <= 0)  # no real-estate context
    +148 = +140; +152 = -1; +156 = -1; +160 = -1
else
    +148 = sub_4B3040(player_ctx) = sub_4B2F40(player_ctx+644)   # object under my feet (spatial)
    if (+148 == -1) +148 = +140                                   # fallback: the neighborhood
    sub_5B00E0:  object = plot_map[+148];
                 +152 = sub_4D6790(object, house_kind_mask)->+20  # walk PARENT chain (+28), max 10,
                                                                   # first ancestor whose defs kind
                                                                   # matches the mask; -1 if none
```

`sub_4D6790` is the hierarchy walk: each RealEstate object carries **+28 = parent object id**,
and defs kind → bitmask via `sub_7F5E30`; masks come from `sub_7F62B0`/`sub_7F62C0`. The kind
predicates so far: **5 = neighborhood** (`sub_7F5F70`, gate 8078), **8 = plot** (`sub_7F6280`).
Kinds 1-11 all exist in the predicate switch.

### The RealEstate object model (0x58 objects, `sub_7FE100`)

Arrive on **0x6FD0** (identity — decoded in §7) and on **0x63FD (25597)** — the second case in
`sub_5B2500`, deserialized with the same vtable slot 3 plus an extra argument, applied the same
way, and refreshing windows when the object's +20 equals the current +152 selection.

| Object field | Meaning |
|---|---|
| +20 | own id (becomes manager +140 for the identity packet) |
| +24 | second id (registered if > 0) |
| +28 | **parent object id** (the hierarchy link `sub_4D6790` walks) |
| +32 | own real-estate definition id (the defs-map key; drives +144) |
| +36 | related id — registered as a map key **only when defs-kind(+32) == 8** |
| +44/+48 | strings; +52 u32; child count + children; +56 string; +60 kind; +64/+68 |

Apply path: `sub_5B5A90` registers the object in the plot map under +20, +24 (if > 0), +32, and
+36 (only when kind(+32) == 8); `sub_5B7C70` (vtable[10], "load by id") indexes it into a map at
manager dword 9 (by +32) and manager dword 17 (by +36 when kind 8) and recurses through children
(+72 count / +76 ids); `sub_5B59A0` erases (unload).

### Why 727 still fires for us

Our identity object registers only id 712 with kind 5. The spatial test finds no plot object
under the player (we send no placement data), so +148 falls back to 712, and the house-walk in
`sub_5B00E0` fails (parent id 0 is not registered; kind 5 is not in the house mask) → +152 = -1
→ 727. It fires even inside `phinterior1a1` because nothing links the interior instance to an
exterior plot object client-side.

### Dead end recorded: 0x2AA6 items data

The dispatcher's 0x2AA6 handler `sub_741670` parses ONE record (u32, u32, u32, cstring ≤63,
cstring ≤31, u8, u32, then count × items via `sub_7FB870`) into a stack local and **discards
it** — parse-and-discard in this build. It is not what populates the selection or the plot map,
and it explains the Real Estate Items window showing "Yard/House/Crate: N/A" with an empty list.

### Implementation path to satisfy eqstr 727 (next phase)

1. Definitions: add kind-8 entries (plots) to the 0x2698 definitions packet — keep 712 = 5.
2. Send plot objects (0x63FD or 0x6FD0) forming the hierarchy: plot object (+32 = plot def id,
   +28 = 712, +20 = plot id) and the placed house as its child, so the apply registers real ids.
3. Feed the spatial index — placement data for each plot (the S→C 0x626E packet decoded in §3,
   161 bytes). Retest the eqstr-5223 rejection with the hierarchy registered first (ordering:
   defs → objects → placements). If the spatial index (`sub_4B2F40` at player_ctx+644) does not
   consume placement objects, decode what does.
4. Server-side interim answer stays `#housing place` (now with a widened name-word auto-detect:
   Hut/Cottage/Manor/Villa/Chalet/Cabin/Lodge join Residence/Deed/House; house items are
   itemtype 11 with no data marker, so names are the only handle — the explicit
   `#housing place <door_id> <item_id>` form always works).

---

## 11. Third batch (2026-10-25): kind-8/4 definitions + 0x63fd plot objects shipped

### 0x63fd ≡ 0x6fd0 on the wire

The 0x63fd case in `sub_5B2500` deserializes with the same vtable slot 3 (`sub_7FDF00`, now
confirmed `__fastcall(object, unused_edx, reader)` — the dispatcher's extra argument is pushed
but ignored) and runs the same apply path. Same wire layout, so plot objects reuse the identity
builder shape. The case additionally refreshes windows when object+20 equals the current +152
selection (`sub_74DCB0`), consistent with 0x63fd being the "your plot data" packet.

### eqstr 5223 is the GENERIC placement failure

`sub_5B0200` executes a placement attempt through a window vtable call and maps the returned
error code: **20→5231, 21→5275, 42→5283, 74→5407, everything else→5223**. Our experimental
`#housing exterior` packet executed and failed with an unmapped code — the reject was never a
parse failure. With the object hierarchy registered the error may become a specific code, which
then names the exact failing validation.

### Shipped in this batch

- `SendRealEstateDefinitions` now sends three definitions with distinct kinds: zone id = 5
  (neighborhood, the +144 gate), id 1 = 8 (plot), id 2 = 4 (house).
- New `SendRealEstatePlotObjects` (called at the end of `SendRealEstateIdentity`): sends every
  plot the player owns in this neighborhood as a 0x63fd object — +20 = door_id (the plot id the
  plot list uses), +28 = zone id (parent = the registered neighborhood object), +32 = 1 (the
  kind-8 def), +60 = 8. The apply registers it in the client's plot map.
- `OP_RealEstateObject=0x63fd` added to `emu_oplist.h` + `patch_RoF2.conf`.

### The one remaining link: the spatial index

The 727 gate reads +152, written by the 1 Hz updater only when the client's spatial index finds
a real-estate object under the player's feet. That index is a hash at `player_ctx + 644`
(`dword_DD2630` context; buckets +644, count +648), scanned by `sub_4B2F40`, whose entries pass
`sub_8D2AD0` and resolve through `sub_4B30F0` to objects whose defs kind `sub_7F6030` accepts —
**only 4 and 8**. The neighborhood fallback (+140) can never satisfy the walk (kind 5 is not in
the 0x88 mask, and the parent chain from the root has nowhere to go), so a placement-driven
spatial registration is mandatory. The insert side is not yet located statically: the placement
result handler `sub_558BB0` constructs the world object (0x504xxx/0x505xxx/0x506xxx creation
helpers), which is the most likely feeder. Next decode: the +644 hash insert (or a runtime probe
of `sub_4B2F40`/`sub_5B00E0` on live), then correct the 0x626e placement semantics.

---

## 12. Fourth batch (2026-10-25): placement positions are floats; plot address column identified

### sub_558BB0 fully read — the 0x626e response spawns the world object, and its positions are FLOATS

The spawn path is `sub_5056B0(new 0xC0 object, big_object, flags…, byte3, u32_1, u32_2, u32_3)`,
and the big object's coordinates are read back as **IEEE floats**: `sub_558BB0` compares
`*(float *)(object + 140 / +144 / +148)` against the player position (a `sqrt(dx²+dy²+dz²) <
radius` visibility gate), and also consults `+132` / `+136` and the tail fields `+176` / `+180`
as floats. The earlier "world coordinates are integers" finding applies **only to the
client→server request** (`sub_5384D0`); the server→client response is float-encoded. The first
`#housing exterior` builds put integer units at +124/+128/+132 and zeros at +140..+148 — the
object could only ever appear at a garbage position near zero, which is exactly the observed
"consumes the item, nothing renders". The builder now writes float bit patterns at
+140/+144/+148, with variants 0-3 sweeping the +132/+136 encodings (zero floats, heading float,
duplicated x/y, and the legacy integer encoding as baseline). The small object
(`u8 + 3×u16`) and the three bytes land on the placement controller (`this[6..8]`) and are reset
once the placement settles, so zeros are a valid baseline there.

Also mapped in `sub_558BB0`: a nonzero byte 1 (`a5`) diverts to an "attach to existing object"
path (`sub_5996E0(u32_3)` resolves a parent world object), byte 2 (`a6`) gates object creation,
and the object's render model comes from the big object via `sub_5056B0` — the 16-char id and
the name string are the identity handles.

### Plot list: the second per-entry string is the Address column

Live-confirmed from the Plot Search window (row order **Address, Type, Owner**; the Address was
blank because we sent `Str("")`): `sub_74C4C0` formats the second string into the Address
column and the first string into Owner. `SendPlotList` now synthesizes a stable address
(`<door_id> <neighborhood name>`); there is no address data column in the schema.

### In-game state after batch 3 (b060b644)

`#housing place 19` consumes the house item and creates the interior (instance works, expiry
message shows), but nothing renders on the lot — expected, the exterior is the 0x626e path
fixed above. Manage/plot-edit still prints eqstr 727 on the lot and inside `phinterior1a1` —
consistent with the spatial index being the last unsatisfied link. Plot objects (0x63fd) and
kind-8/4 definitions are confirmed shipped (zone logs show the plot-object sends).

---

## 13. Sixth batch (2026-10-25): the plot-recognition packet — opcode 0x49df

This is the "plots recognized by the client first" layer upstream shipped before placements.

### The spatial index, fully decoded

- The manager singleton pointer lives at `dword_DCEE30`; the object holds TWO hashes:
  **+0x00** = the ACTIVE area hash (buckets@+0, modulus@+4), **+0x14** = the placement
  override hash (buckets@+0x14, modulus@+0x18, fed by the 0x626e key/value pair list —
  cleared per packet by `sub_4D5B90`; not the scanner's input).
- The scanner `sub_4B2F40` (via the thunk `sub_4B3040`; player position is stored at
  player ctx `dword_DD2630` +0x284) walks the +0x00 hash. Node = {area object, area id,
  next}. Per node: `sub_8D2AD0` → `sub_505BA0` (invert the area's 4×4) → `sub_505F60`
  (transform player position; inside iff every |component| ≤ 1). Then `sub_4B30F0(area_id,
  mgr+140)` must resolve the id in the client's PLOT MAP to an object whose **definition
  field 7 == the current neighborhood id**, with defs kind in {4, 8} (`sub_7F6030`) —
  on success the updater sets RealEstate[+148] = object+20, then `sub_5B00E0` walks the
  {4,8} ancestor mask (mask `sub_7F62B0()` = 0x88) and sets +152 — what eqstr 727 tests.
- **Field 7 of the definition record is the NEIGHBORHOOD LINK** (defs file token "I1";
  first of the eight u32s on the wire). Ours were 0 — the resolution could never match
  even with areas present.

### The 0x49df (18911) area manifest

Dispatcher case at `0x4CA7A5` (`cmp 0x49DF` at 0x4c45c3): builds the reader
(`sub_410C40` = {ptr,len,pos}), then — when `dword_DCEE30` is live — `sub_4B2740` (clear
the +0x14 override hash) and `sub_4B2AB0`: reads `u32 count`, then per entry a new 0x5C
EQAreaBase object filled by `sub_8D2E30`:

```
u32        area id            -> object dword 1 (the hashed key)
f32 x16    4x4 row-major      -> four 16-byte blocks (sub_8D3200): LOCAL [-1,+1]^3 -> WORLD;
                              columns = half-extent axis vectors, 4th row = world center
u32 x5     trailing fields    -> object dwords 18..22 (not read by the inside test)
```

The inside test inverts the 4×4 (`sub_505BA0`) and transforms the player position; the
player is "in" the area when the local coordinates are within ±1 per axis. An axis-aligned
box at the lot is therefore `[hx 0 0 0 / 0 hy 0 0 / 0 0 hz 0 / cx cy cz 1]`.

### Shipped

- `SendRealEstateAreaManifest` (after the identity + plot objects on zone-in): one area per
  owned plot, id = door_id, box centered at the door's world position, half-extents
  15/15/20 — only resolvable ids matter, so owned plots suffice.
- Definitions now carry field 7 = neighborhood id (wire and `RealEstateDefs.txt`; the
  client file also gains explicit plot(1, kind 8) / house(2, kind 4) rows).
- `OP_RealEstateAreas=0x49df` in `emu_oplist.h` + `patch_RoF2.conf`.

### Expected end-to-end (pending in-game verify)

Zone in → defs (field 7 = 1) → identity (+140 = 1) → 0x63fd plot objects (plot map) →
0x49df areas (spatial index) → 1 Hz updater: player on lot ⇒ inside area ⇒ +148 = door_id ⇒
plot object kind 8 ⇒ +152 = door_id ⇒ **Manage no longer prints eqstr 727**.

### Deploy gotcha found 2026-10-25: the runtime opcode conf is a separate copy

The zone/world processes read `Build/bin/Release/patch_RoF2.conf` (cwd of the launched
processes), NOT `utils/patches/patch_RoF2.conf`. The runtime copy was stale — missing the
achievement block, the shroud opcodes, and both new real-estate opcodes — so
`OP_RealEstateObject` (0x63fd) and `OP_RealEstateAreas` (0x49df) resolved to unmapped values
and the client silently ignored every plot object and area manifest ever sent. Fixed by
copying `utils/patches/patch_RoF2.conf` over `Build/bin/Release/patch_RoF2.conf` and
restarting the stack. **Any new opcode in `emu_oplist.h`/`utils/patches/patch_RoF2.conf`
must be followed by syncing the conf to `Build/bin/Release/` before it exists on the wire.**

---

## 14. Seventh batch (2026-10-29): canonical bodies from the public reconstruction

Adopted the documented field layouts from
[nightstalker6669/eqemu-rof2-housing](https://github.com/nightstalker6669/eqemu-rof2-housing)
(`protocol/STRUCTS.md`, `overlay/common/housing/estate_wire.h` and `placement_wire.h`,
GPLv3). Provenance, the licensing note and the upstream-requirements checklist are in
[rof2-housing-upstream-adoption.md](rof2-housing-upstream-adoption.md). What changed in
`zone/nms_housing.cpp`:

- `SendRealEstateDefinitions` now emits the full eleven-u32 record with capacities, the address,
  the icon/NPC fields, the four switch floats and a count-driven child list, followed by the
  cost-scheme list (currently empty). The tenth u32 is still the kind.
  Fields `area_id` (index 1) and `zone_id` (index 7) are both written as the neighborhood id:
  our decode says the spatial resolver reads the first u32 after the id, their struct calls
  index 7 `zone_id`. Writing the same value to both satisfies either reading until a capture
  separates them.
- `SendRealEstateIdentity` and `SendRealEstatePlotObjects` share `WriteEstateSnapshot`. The old
  bodies put the definition kind in what is actually the `default_upkeep_component` slot; the
  field is now emitted with its documented meaning (upkeep component 0, expiry = the plot's
  `upkeep_paid_until`, voting 0). The kind never lived there — `+144` comes from the definition
  lookup (§9) — so the gate is unaffected.
- The neighborhood object now lists the player's owned plots as child estates, and plot objects
  carry their owner name.
- The `0x626e` exterior is a real `ActorRecord` + 34-byte preview suffix (`WritePlacementActor`,
  `SendPlacementPreview`) instead of the four swept variants. It is sent by `#housing place`
  and re-sent for every placed lot on zone-in (`SendRealEstateExteriors`).
- The lot remembers its building item (`nms_plot.house_item_id`, custom migration 264), because
  the preview's model is that item's `idfile`.

**Variant sweep removed.** The four `#housing exterior <door> [variant]` encodings are gone; the
command is now `#housing exterior <door> [item_id] [model]` and sends the canonical packet.

**Why the layout is trusted:** the `0x49df` record is 88 bytes in both decodes with the same field
order (`id + 16 floats + 3 floats + 2 dwords`). Two independent recoveries agreeing on one packet
is a strong signal; the other bodies come from the same codec family.

**Pending in-game verify (batch 7):** plot search still renders (0x6fd0 regression), the house
actually draws after `#housing place`, and it is still drawn after a re-zone. The model-name
assumption (item `idfile`) is the one thing that may need the override form.

---

## 15. Eighth batch (2026-10-29): opcode names fixed, and 0x626e is PlacementBegin

Twenty symbols in `common/emu_oplist.h`, both `patch_RoF2.conf` copies and the
`Client::Handle_OP_*` table now carry the recovered names; no wire number changed. The old and new
names are tabulated in [rof2-housing-upstream-adoption.md](rof2-housing-upstream-adoption.md) §7.

**The rename found a bug.** `0x626e` is `PlacementBegin`, and the recovered body puts *screen*
coordinates at 52/56. Our handler read those as world X/Y and called `TryClaimPlot`, so every
placement attempt claimed whichever lot happened to be nearest to a screen coordinate. That is
gone: the handler now decodes the estate id (offset 32) and item id (36) and, when the estate is a
lot this character may build on, answers with the placement preview from §14. It never claims and
never consumes — `#housing claim` stays the explicit path.

**Cross-check on the preview body.** Their `sub_505400` reading (string, u8, u32, u32, string16,
nine u32s, three u8s, eight u32s) is exactly the `ActorRecord` `WritePlacementActor` emits: model,
is_npc, height, record, guid, estate + item, seven transform floats, three flags, placement type,
six bound floats, light type. Two decodes of the same parser agreeing is the best evidence we have
short of a capture.

**Still unmapped:** `0x711a` (`PlacementCommit`). A placement begun in the client previews and then
cannot commit.

---

## 16. Ninth batch (2026-10-29): the building spawns; the gate now gets a real experiment

In-game confirmed: **0x1045 is the packet that draws a placed building.** The zone log shows
`OP_RealEstateWorldItem [0x1045] 105B` on zone-in and the house appears on the lot. `0x626e` is
only the placement ghost, as suspected.

### eqstr 727 is still up, and the axis order is the prime suspect

Lot 19 sits at (1249.1, -2017.3). Our area record centres the box at `(cy, cx, cz)` — the Y/X swap
taken from the upstream `ServerXYZ` note. If that note is wrong, the box is centred at
(-2017.3, 1249.1), roughly 3300 units from the lot, and no player can ever be inside it. That
failure mode is invisible in-game: it looks exactly like "the gate is broken".

The zone-in manifest therefore now carries **two** regions at the same lot:

| Region id | Encoding | Resolves to |
| --- | --- | --- |
| `door_id` (19) | swapped, translation `(cy, cx, cz)` | the plot object (+20) |
| `door_id + 20000` | unswapped, translation `(cx, cy, cz)` | the same plot object (+24) |

The plot snapshot writes `+24 = door_id + 20000`, and `sub_5B5A90` registers an object under +20
and +24, so either area resolves to the same object and the hierarchy walk still returns `door_id`.
Whichever axis order the client agrees with, `+152` becomes 19 and the gate opens.

`#housing areas <0-3>` still forces a single encoding (0 swapped, 1 unswapped, 2 world->local,
3 box the player at 200 units). Variant 3 is the control: if a 200-unit box around the player
still does not open the gate, the area ingest or the id resolution is broken and the matrix is a
red herring.

### Also: 0x218c now enters the house

The client sends `0x218c` (12 bytes: estate id, item id, 0) when the player asks to enter an
estate — observed as `13 000000 | b2 f1 0000` = estate 19, item 61874. The handler now zones the
player into the interior linked to that lot (the same lookup `#housing enter` does), instead of
only logging.

---

## 17. Tenth batch (2026-10-29): upstream list/region model, purchase, commit, item query

Four changes, three of them taken from the public reconstruction's wire headers rather than
re-derived.

### 1. List headers and row order (`neighborhood_wire.h`)

The byte after the leading u32 is the **estate type**, and the recovered value is 5. We were
sending 0, and the plot-search row was `(door_id, owner_type, 0)` where the recovered order is
`(icon, estate type, estate id, two strings)` — the estate id sat in the icon slot and the estate
slot was zero, so a row could render with no selectable estate. Both are fixed.

### 2. Region ids are definition area ids (`region_wire.h`)

`RegionWire::AxisBoxServerXYZ` produces exactly the matrix we already sent, so the axis-order
suspicion is closed: their encoder uses the same Y/X swap. What differs is the **id model**:
regions are looked up by `definition->area_id`, so each plot needs its own definition carrying a
unique area id.

Now: definition id `500 + door_id`, region id `900000 + door_id`, definition `area_id` = the
region id, definition `zone_id` = the neighbourhood id, plot object `+32` = the plot's own
definition. `#housing areas <0-2>` still forces a single encoding for diagnosis.

### 3. Purchase (0x45be) and commit (0x711a)

- `0x45be` C2S is a 188-byte envelope; we act on the estate id at 0, log the price/upkeep
  component ids at 172/176 (they index cost schemes we deliberately do not publish), claim the
  lot if it is vacant, and answer with the one-byte S2C (nonzero = show management).
- `0x711a` C2S is 96 bytes; we persist the building pose (estate 32, item 36, heading 44,
  position Y/X/Z 60..68) into `nms_plot.house_x/y/z/heading` (migration 274) and re-send the
  world item. **Nothing is consumed**: furniture custody needs a slot mapping we have not
  verified, and consuming on a guess destroys items.

### 4. Item list (0x1cef) — envelope only

`0x050c` now gets a well-formed **empty** `0x1cef` (estate id + zero count). The envelope is
documented; the per-entry ItemPtr framing (`49 + names + ItemPtr`, with a 785-byte DefinitionD)
is not implemented, and a guessed entry can crash the client. An empty list is honest and proves
the framing.

**Not done:** populating that list, furniture custody, and the remaining storage/trophy services.

---

## 18. The 727 resolver contract, read from the binary (IDA, 2026-10-29)

Decompiled with `idat.exe` from `tmp_housing_ida/eqgame.i64`: `sub_4B2F40` (scan),
`sub_4B30F0` (resolver), `sub_5B00E0` + `sub_4D6790` (walk), `sub_5B5A90` (apply/register),
`sub_8D2AD0` + `sub_505BA0` + `sub_505F60` (inside test), `sub_7F6030` (kind predicate),
`sub_7F4F70` (definition lookup), `sub_5B2500` (opcode dispatch).

```c
// scan: for every region whose inside test passes
area_id = area[+4];
obj     = sub_4B30F0(area_id, RealEstate[+140]);
if (sub_7F6030(kind_of(obj)))   return obj[+20];   // -> RealEstate[+148]

// resolver: first object with
defs_lookup(obj[+32])[+28] == area_id          // definition dword 7 IS the area id
&& (neighbourhood == -1 || obj[+20] == RealEstate[+140])

// walk: tests the object ITSELF first, then +28 parents, up to 10, mask 136 = {4,8}
```

Three assumptions were wrong:

1. **Definition dword 7 is the region id, not the neighbourhood link.** We had written the
   neighbourhood id there since batch 6. The neighbourhood appears on the *object's* `+24`.
2. **The zone-context object must carry the player's plot id in `+20`.** `0x6fd0` writes
   `+140 = obj[+20]`, and the resolver rejects any object whose `+20` differs from `+140`.
   With an identity of "neighbourhood 1", no plot object could ever be selected — whatever the
   region geometry said. This is why every region experiment failed, including the 200-unit
   box around the player. The identity keeps the *neighbourhood definition*, so `+144` is
   still kind 5 and the "must be in a neighborhood" gate stays satisfied.
3. **Each plot needs its own definition** (`500 + door`) whose `area_id` is the region id
   (`900000 + door`), because the region id is resolved through the definition.

Correct all along: the matrix orientation (local→world, inverted by `sub_505BA0`, applied by
`sub_505F60`) and registration — `0x63fd` calls the same manager apply (vtable+36) as `0x6fd0`.
Sending plot objects on both opcodes was unnecessary and actively harmful: the identity re-send
that followed re-registered the context under the same id and shadowed the plot object the walk
needs. Removed.

### Packet order that the walk requires

definitions → zone context (id = plot) → plot objects (id = plot) → regions. The apply prepends
to the bucket, so the plot object must be applied *after* the context or it loses the id.



---

## 19. Eleventh batch (2026-11-01): the Manage window, decoded live

Symptom: menu Manage (and show=1 marker inspects) produce a bare title-only shell.
Server additions shipped here: `SendRealEstateAccessList` (0x485d, layout = u32 estate +
7 unconditional group/mask pairs + u32 memberCount + per-member LP32 name + u32 group;
sent on burst, after every 0x796c, and in interiors), inspection `estate_type` fixed to
4 personal / 8 guild (was hardcoded 8), `#housing areas 3` re-keyed under PlotRegionId.

### What the dinput8 state probe proved (live client, plot 19)

- Recognition chain is FULLY ALIVE: RealEstate +140=19, +144=5, +148=19, **+152=19**,
  plot map holds key 19, area hash holds {19, 900019}. The whole section-18 contract works.
- The Manage window singleton (`dword_D1FCBC`, created unconditionally at UI load) exists
  with piece non-null, widgets found, full geometry {0,25,605,465}, styles applied.
- Forced `vtable+216(wnd,1,1,1)` (static 0x7409D0 -> sub_865290) SHOWS the window and the
  visible flag persists (6 s poll: no transition). **The window never closes -- it renders
  zero pixels.** Frame capture (D3D backbuffer) 3 s after the show contains no window at
  all. The report "plot window auto-closes" is the same phenomenon: nothing draws.
- OnShow override (static 0x740960): when shown it calls `sub_776EF0(F758C4, 76, 0)` --
  opens tips page 76 (`help/tips/ctxrealestatemanage.html`) in the tips window. **The
  popup titled `ctxrealestatemana...` is the TIPS WINDOW, not the Manage window.** Its
  per-page enable flag is `byte_B503FC[88*76]` (UI ini, "Tips" section); setting that
  flag off stops the popup masking everything else.
- Bare-Screen test (main Screen stripped to one Label) still rendered nothing -> the
  failure is in the window's own draw path, not the TabBox/children/XML (file exonerated:
  piece parses, all tokens exist in the SIDL pool, `<Header>` refs work in MerchantWnd).

### Where the next session picks up

1. The client runtime base was 0x650000 this session (ASLR is ON; the old "no-ASLR
   0x400000" assumption holds for IDA statics only). Probe reads must stay base-relative.
2. Dump PlotSearch's +406/geometry WHILE it is open and compare -- in every dump it read
   active406=0 even when the user had it on screen, which is itself unexplained.
3. Decompile the remaining Manage vtable slots captured at runtime (base-relative static
   addresses): +220 CanShow=0x749E50, +224=0x7409A0, +152 OnShow=0x740960 (done: opens
   tips), +352=0x868440, +288=0x8660E0.
4. The draw-path gate is the open bug: a full-size, visible-flagged, widget-populated
   SIDL window that draws nothing, for the Manage window only. The tips popup masks it.

## 20. Twelfth batch (2026-11-11): exit, item list, and the house template

Three player-visible defects, each traced to a concrete miss.

### 20.1 `/leaverealestate` did nothing

`0x1da9` is C2S with **4 stale bytes**: the client overwrites only the opcode, so the body is
not an estate id and selects nothing. It was registered log-only, and the zone log has the
packet arriving inside `phinterior1a1` on 2026-10-31 with "unimplemented". It now runs
`Handle_OP_RealEstateExit` → `HousingLeave(notify=false)`: resolve the character's house row
and the lot's door, then `MovePC` to the neighborhood at that door. Outside an interior the
call is a silent no-op, so the retail command can fire anywhere without a chat line.

### 20.2 The Items window was empty, so its menu had nothing to act on

`0x1cef` was only sent in reply to `0x050c`, and **no `0x050c` appears in any zone log**. Worse,
the list's ownership query filtered on the *current* zone short name, which inside
`phinterior*` is not a neighborhood — every row dropped. The list now resolves the lot's
neighborhood zone, carries **X/Y/Z** in the ItemEntry order (it was Y/X/Z), and is pushed with
the interior identity and for every housed owned plot at neighborhood zone-in.

The menu body itself was already right (Menu768 matches upstream's `EncodeChairMenu`), with one
fix: byte 748 nonzero hides the edit actions (2/param 1, 3, 4, 11, 14), so it is only set when no
record was written.

What the client actually sends here is `0x3424` (a deposit): captured from the lot on
2026-11-11 with `destination_action 2` (closet) and refused with result 23. Yard storage is the
shed, interior storage the closet; one row table backs both, so the destination word no longer
decides acceptance. A 2/3 operation from the player's own property is accepted and the standing
context names the container.

### 20.3 A lot's interior did not follow the building

`kDefaultHouseZone` was hardcoded to `phinterior1a1`; `AttachHouseToPlot` ran only from a GM
claim; retail purchase created no house at all; placement commit only stored `house_item_id`.
New `nms_house_template` (v382, 163 rows, seeded from the reviewed RoF2 registry: item →
definition/type/interior `zoneidnumber`/model). `AttachHouseToPlot(zone, door, item)` now takes
the zone from the item, creates the house when there is none, and re-points an existing house row
(new instance, same house id) when the building changes the type. Called from the claim,
`#housing place`, the building commit, `0x218c` Go and `#housing enter`, so an old lot heals on
its next entry. `#housing retemplate <door_id>` forces it.

Live proof of the old behaviour: lot 19 → house 3 → `phinterior1a1`, item 61874. The template
says 61874 → definition 12 / type 3 / zone **714** = `phinterior3a1`. Guild-hall items 66618–66620
and 66660 map to zones 345/738/737/751; only 345 (`guildhall`) exists in this content set, so the
others log a fallback until those zones ship.

### 20.4 Build-system gotchas (both cost a cycle)

- `common/database/database_update.cpp` **#includes** the three manifest `.cpp` files, so the
  authoritative object is `database_update.obj`. Editing a manifest and relinking does **not**
  recompile the includer, and the standalone `database_update_manifest_custom.obj` is ignored at
  link. Delete `Build/common/common.dir/Release/database_update.obj` to force it; the tell is
  `LNK4006 ... already defined in database_update.obj`.
- `CUSTOM_BINARY_DATABASE_VERSION` in `common/version.h` was **378** while the database was at
  **381**, so `world.exe database:updates` reported "binary [378]" and applied nothing. Bumped to
  382 with v382. The binary version — not the manifest maximum — is what gates application.
  The automatic pre-migration backup of `peq` takes a few minutes; world boots after it.

## 21. Thirteenth batch (2026-11-11): capacity profiles, real containers, house swap

### 21.1 Per-house capacity (v385)

`nms_house_capacity` carries the reviewed per-definition totals from the public
`house_variant_capacities.json`: 500 for a three-room personal house, 300 for a one-room, 400
Hermit, 600 Evantil, 1500/2000 for the large guild halls — 33 definitions. The source's
`max_non_estate_items` / `max_npc_items` were **null**; they stay 0 here and the server reads 0 as
"no artificial sub-cap", never as a recovered Live limit. `max_vault` is our policy value for the
closet slot cap (60 personal / 100 guild hall), matching the retail pattern of a vault smaller
than the total.

The interior identity now sends the profile's `max_items` / `max_non_estate_items` / `max_npc_items`
instead of the old hardcoded 300/300/5, so the client's capacity display follows the house.

### 21.2 Containers are rows, not a flag

`nms_house_item.container`: `-1` placed in the world, `0` closet (house), `1` shed (yard), `2`
crate. `stowed` stays in sync (container >= 0) because the older placement code keys off it.

- Deposits (`0x3424`) route by context: inside the interior → closet, on the owned lot → shed,
  action 6 → crate. The capacity check runs first: whole-lot total against `max_items`, and the
  closet against `max_vault`. Refusal is result 9 plus a chat line, not the old result 23.
- Store All now packs placed furniture into the closet (row kept, world actor retired) instead of
  handing everything back to the inventory, and stops at the vault cap.
- `#housing storage [door]` prints totals and per-container counts against the caps;
  `#housing withdraw <0|1|2> <row|all>` takes rows back out.
- `0x1cef` marks a row placed from `container`, not from `stowed`, so the window can show stored
  rows as unplaced in either container.

### 21.3 House swap (0x21ba)

Action 17 / eqstr 5336 ("Swap Houses") is now offered on the building menu, and `0x21ba` is
implemented: the lot's current building goes back into the pack, the carried replacement is
consumed, `nms_plot.house_item_id` changes, and the interior is re-derived from the new item's
template (same 0x21ba layout as the reference: FFFFFFFF@0, zero@4, current estate/item @8/12,
replacement @16/20).

### 21.4 The container props in the interior zones

The 5-6 bag/box models standing in each `phinterior*` zone are **client-side zone geometry**:
`ground_spawns`, `object` and `doors` all have **zero** rows for every interior zone. The server
cannot move or hide them — that needs a zone-file edit, not a DB row.

What the server can do is link them, which is what `nms_house_container_anchor` and
`#housing anchor <0|1|2> [model]` are for: a GM stands on the prop and records the spot, then
`#housing anchors` lists them per zone. Seeding all sixteen interior zones is a one-time pass of
6 commands per zone; the coordinates then let the storage UI point at the physical prop instead of
an abstract container id.

## 22. Container deposits from the physical bags (2026-11-11)

The bag/box props in the interiors **are clickable** and open a container window client-side; they
are still client zone geometry (no `ground_spawns`/`object`/`doors` rows, and the `.zon` carries
only terrain and door objects), but the operation behind them is server-backed.

Live capture, lot 19 in `phinterior1a1` (2026-11-11 12:54:51 and 12:55:00):

```
OP_RealEstateItemOperation [0x3424] size 48
payload 744b6243 67323353 50386657 7a646948 00000000 00000000 1c000000 ffff3e01
        ffffffff ffffffff 00000000 03000000
```

- Source is the inventory profile (estate/item `FFFFFFFF`), slot in location[0] low (0x1C = 28).
- The destination word is **3 for both deposits**, inside the house — so it does not mean "shed".
  Context is what decides: interior → closet, yard → shed, and the word only picks crate/6.
- Both rows landed (`nms_house_item` 1 = item 17590, 2 = item 4644, container 0, stowed 1), the
  0x1cef list refreshed, and result 0 closed the loop.

The reverse direction (dragging an item out of the bag) uses the **estate-source profile** of the
same body: estate/row at 32/36 instead of the FFFFFFFF sentinels. `Handle_OP_RealEstateItemOperation`
now branches on that: it validates the lot, requires the row to be `container >= 0`, returns the
item via `ReturnFurnitureRow`, refreshes the list and answers result 0. The old fail-closed result 9
remains for anything that does not resolve.

## 23. Placeable flag, house pane, and the 948-item furniture catalog (2026-11-11)

### 23.1 Why furniture could not be placed

The client refused every placement with "You have no furniture in your bags to place here"
**without sending a packet** (no `0x626e` in any zone log). The gate is the RoF2 item stream's
`Placeable` byte (`rof2_structs.h ItemQuaternaryBodyStruct`), which `patches/rof2.cpp` wrote as
`0` for every item.

> **Correction 2026-11-12: the 72-byte tail that followed this change was wrong and is removed.**
> It was appended *after* the full quaternary body instead of replacing the body's tail, adding
> 72 bytes to every item record on the wire. `OP_CharInventory` is walked by position, so the
> client parsed the tail's leading u32 as the subitem count and lost every item after the first —
> every character on the server showed empty gear/bank slots (only the lowest-slot item rendered).
> Measured on one character: 41934 bytes before the tail, 45030 after = +43×72. Placement was
> never actually verified with the tail in place; the Placeable byte (+96) is the only item-body
> field this build's client is known to consume.

It now comes from a compiled catalog: `common/housing_placeable.h` (948 ids, the reviewed original
furniture source catalog unioned with the ordinary-placeables class registry) and
`iqbs.Placeable = HousingPlaceable::Is(item->ID) ? 1 : 0`. The same set seeds
`nms_housing_placeable`, the server/GM gate used by `#housing item place`
(`utils/sql/20261111_housing_placeable_catalog.sql`, live-seeded 948 rows).

### 23.2 House vs Yard in the Items window

The window buckets rows by estate id: the plot estate is **Yard**, the house-interior estate is
**House**. We only ever sent the plot list from inside, so every closet deposit appeared as
"Yard / Stored" and the House counters read N/A.

Inside the interior the identity burst now also carries:
- a second definition `kHouseInteriorDefBase + door` with type 2 and the house's capacity, and
- a child estate snapshot (id `kHouseEstateBase + door`, parent = lot) on `0x63fd`, which is what
  the Items window's House pane binds (`sub_5AFFC0` walks the plot-underfoot's type-2 children).

`SendRealEstateItemList` is now estate-keyed: the plot list carries placed/shed/crate rows, the
house list carries closet rows, and each entry echoes the estate id it was requested for.

### 23.3 Open: the ItemPtr framing

A live list of one stored row rendered as the wrong item ("Archived Stone Carved Bed", qty 250)
from a 77-byte packet — the serialized item body was only ~16 bytes, so the client read garbage.
The list now logs `item list entry: ... body [N] bytes, first [....]` on the first row; the next
open will say whether `ItemInstance::Serialize(slotCursor)` is producing the full native stream.

## 24. Furniture placement works inside the house (2026-11-12)

After the kind-5 gate fix, the native placement path works inside the interior: the client sends
the begin/commit pair and the row lands with our `[housing] placed item [61579] in your house
(row 4)` confirmation. The 72-byte housing tail also fixed the item list rendering: stored rows
now show their real names (Warded Satchel, Ogre Graveyard Tombstone) instead of the 16-byte stub
artifact.

Still open: **the Yard pane reads N/A in the neighborhood**, so the yard placement button is
disabled. The interior's own counters worked when the context carried a definition with capacity
(the old kind-8 context); in the yard the context definition is the zone id (kind 5) and the plot
object carries kind 4 for a personal plot. The client appears to bind the Yard pane from the
standing estate's kind/definition rather than from the plot object registered later.

Two candidate one-line experiments, cheapest first:
1. Send personal plot definitions as kind 8 instead of 4 (guild rows are already 8). This is the
   value the window treated as a plot when the interior context used it.
2. Re-introduce the house child estate for the yard, without touching the definition count (the
   earlier regression coincided with the second definition, not necessarily the child).

Do not change either without a live retest of placement inside, plot search, and the tip window:
the last attempt at (2) coincided with the plot-search/tip regressions and was reverted.

## 25. Placeable rule widened; the tail is gone for good (2026-11-12)

The 72-byte "housing metadata tail" was removed from `SerializeItem` (commit a0a64bb0) after it
broke item streams: the client walks an item stream by position, so the inserted block's leading
u32 was read as the subitem count and every record after the first parsed 72 bytes early. The
tell was `OP_CharInventory` growing by exactly 43 x 72 bytes. `Placeable` travels in the
quaternary body at +96 and needs no tail.

The catalog alone also missed event furniture (the Ogre Graveyard Tombstone, 90637, is not in any
reviewed furniture catalog). The flag is now:

```
Placeable = HousingPlaceable::Is(id) || (ItemType == ItemTypeMisc && BagType == 0)
```

Every house item is ItemTypeMisc; the containers (bags/satchels) carry BagType 5/13, furniture and
deeds carry 0. That marks the tombstone placeable while keeping bags unplaceable.

Open at this point: taking an item back **out** of storage produces no client packet at all (no
0x3424, no 0x32ee) in the 11:5x capture, so the withdraw path currently has nothing to answer.

## 26. Realtor: one free home per account, with a lot deed (v399)

Christine (NPC 712000) used to grant a free house **per character** and kept no record, so alts
could claim again and a lost deed had nothing to reissue against.

- `nms_housing_realtor` (account_id PK, char_id, door_id, granted_at) records the one grant. The
  migration backfills it from existing `house` rows, so accounts that already took a house (the owner,
  account 3, door 19) count as used rather than getting a second one.
- `eq.house_realtor_claim(char_id, account_id, zone)` assigns the first vacant personal plot
  (10-year upkeep), writes the ledger row and returns the door id; `eq.house_realtor_door(account_id)`
  reports the recorded lot. Both are new Lua bindings in `zone/lua_general.cpp`.
- Item **9015400 "Sunrise Hills Lot Deed"** is cloned from the house key row, so it inherits the
  same lore/no-drop/no-rent treatment; it is the physical proof the player carries.
- The grant now hands over the house, the lot it stands on, the deed and the key. Replacements
  cost platinum afterwards: 25,000pp key, 10,000pp deed. A second character on the same account is
  refused and told only the grant holder can live there.

Script lives at `Release-NMS-Quests/neighborhood/Christine.lua` and is mirrored into
`Build/bin/Release/quests/neighborhood/` (runtime tree is the live one).
