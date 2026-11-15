# Shroud implementation — status and plan

*Status as of 2026-11-15, after the Tier 3 cut-over to the spirit engine.*

## Terminology (read this first)

Three different things get called "shrouds", and this file is strict about it:

| Term | Means | Gated by |
|---|---|---|
| **quest shrouds** | our custom keeper system: the `shrouds` table (496 rows), `ApplyShroud`/`RemoveShroud`, the tree the old keeper window built | `Custom:ShroudsEnabled` |
| **spirit shrouds** | the OG live 2008 system: `spirit_shroud_*` tables, native `OP_SpiritShroud*` protocol, monster points, purchasable form abilities | `Custom:EnableSpiritShrouds` |
| **mission forms** | the seven prop shrouds belonging to the tradeskill/expedition missions (cake, keg, boat, moorwalker, dwarven ghost, station armour, clay golem), applied by their controllers by id | their mission |

Earlier notes in this tree (including my own) used "legacy" for **quest shrouds** and
"native" for **spirit shrouds**. That was backwards and is now corrected above.

## Tiers

| Tier | What | State |
|---|---|---|
| **0R** | Form applied on the zone-in profile; a form change is a same-zone evac reload; no runtime `OP_Shroud` transform | **done, live, tested** |
| **1** | Delete every shroud patch from `dinput8.dll`; keep only the AA pane scan bound (content contract) and `$Shrouded` | **done, live, tested** — shrouding works with no DLL at all |
| **2** | AA ids | **withdrawn** by maintainer; AAs stay as they are |
| **3** | One engine, quests as entry points, one catalog | **content done, engine switched, two gaps left** |

## What is live and verified

- Enter/leave a form: reload into the same zone, position restored, no transform packet.
- Every branch applies with the correct model (Imp = race 46, not the VahShir it pointed at).
- Form survives zoning, death and bind; `say remove` to a keeper restores you.
- A transformed character receives **only the form's own loadout** (`spirit_shroud_starter_equipment`); the unshroud reload returns the real inventory.
- Achievements are excluded while shrouded (progress, completion, rewards, reconcile), and the two Warrior Proficiency lines earned during the 13 Nov exploit were deleted.
- `dinput8.dll` carries no shroud code; the OEM offset bug that crashed character select (`0x40DF30` vs `0xDF30`) is fixed and prologue-guarded.
- Catalog: 492 spirit templates (476 native + 16 backported), 9,092 ability rows; the 124 legacy abilities were re-categorised to ShroudPassive/ShroudActive so `EnterNativeShroud` accepts them.

## Tier 3 cut-over — what was done

- `OpenShroudWindowFor(npc, ids)` / `OpenSpiritshroudsFor(ids)`: mission-scoped window on both engines. An empty list means the catalog (keeper); a list means exactly those forms.
- `ApplySpiritShroud(id)` / `RemoveSpiritShroud()` quest bindings; the three tradeskill controllers use them.
- `GetShroudID()` reports the spirit template id when the form is native, so `global_player.pl`'s mission cleanup matches either engine (ids 110125 / 100125 / 120125).
- Wendel_Sweetcrumb is the single tradeskill mission desk (cake, keg, pottery); Dorgan_Thunderbrew and Pimm_Mudshoes are retired (scripts deleted, spawns removed).
- Mission templates enabled with class-matched gear copied from an existing form; cake/keg/golem carry `entitlement_key` so keepers do not list them, and the mission window's id list acts as the entitlement.
- `Custom:EnableSpiritShrouds = true`.

### The bug that blocked it

The keeper's spirit window failed with `shroud database disconnected`. Root cause, found last:
`Q()` in `zone/client_spirit_shroud.cpp` gated on `db.GetStatus() == DBcore::Connected`. When no separate
content database is configured, `zone/main.cpp` points `content_db` at the primary connection with
`SetMySQL(database)`; the proxy never sets its own status, so it reports Disconnected while every query
works. The gate is removed — run the query, let its error text diagnose.

Two wrong turns before that, both worth remembering: the config block edited was
`Release-NMS-Server/eqemu_config.json`, while the server reads
`Build/bin/Release/eqemu_config.json`; and the quest trees under `Release-NMS-*` are staging only — the
zone reads `Build/bin/Release/quests`.

## Remaining work

1. **Verify the keeper window** after the status-gate fix: catalog lists the enabled forms minus the three entitled mission forms.
2. **Port the four remaining props** (boat 502, moorwalker 503, dwarven ghost 504, station armour 505) from quest shrouds to spirit templates with their own `entitlement_key` and loadouts — their controllers currently still call `ApplyShroud`.
3. **Author real gear** for cake/keg/golem (currently copied by class from Fairy Trickster / Earth Elemental Fighter).
4. **Retire the quest path** once nothing calls it: delete the `shrouds`/`shroud_abilities` path, and the now-unreachable `ENCODE(OP_Shroud)`/`BuildShroudProfileBlock` in `common/patches/rof2.cpp`.
5. Keeper `entitlement_key` scoping for *future* mission sets (the mechanism exists; only the three forms use it).

## Operational notes

- Build: `rebuild_server.bat`; restart: `stop-servers.bat` then `start-servers.bat` via `Start-Process cmd /c`.
- Quest edits: write the **runtime** tree (`Build/bin/Release/quests`), then `sync-quests.bat` (repo root) mirrors it onto `Release-NMS-Quests`/`Release-NMS-Plugins` and reports drift both ways.
- Live config is `Build/bin/Release/eqemu_config.json`; the copy under `Release-NMS-Server` is not read.
