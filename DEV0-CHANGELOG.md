# dev0 — playtest changelog

Branch `dev0` is the rolling development line; `main` carries published releases. This summary
covers the window **2026-11-03 → 2026-11-12** (migrations v366 → v395, ~95 commits) plus the
working set committed on top of `main` today.

## ⚠ Not thoroughly playtested

Nothing on this branch has had a real playtest pass yet. Expect rough edges — broken spawns,
unfinished UI, crashes. If you build and run from `dev0`, you are the playtest pass: report what
breaks, that is what the branch is for.

## Database

- `database/release-peq.zip` regenerated **2026-11-12**: sanitized live snapshot, custom schema
  **395** (engine 9332). Zero player/secret data — 196 player tables truncated, philanthropy
  donation pools verified empty (hard stop), secrets scrubbed (`peq_admin`, `discord_webhooks`,
  login tokens, `keyring`, GM/banned IPs, spire telemetry). Content parity against live verified
  on `npc_types`, `items`, `spawn2`, `spells_new`, `aa_ranks`, `merchantlist`.
- Stale reference SQL in `utils/sql/` is being cleaned out (one-off ops scripts, rollback twins,
  and the stock svn/git/peq-dump heritage dumps). Migrations themselves live inline in
  `database_update_manifest_custom.cpp` and are unaffected.

## Content & migrations (highlights)

- **v366** estate stowed storage for the housing deposit flow
- **v367** Rune of the Scale component-count fix
- **v368–369** soul-aug weapon slots + charm aug sockets (750 souls, 2,895 charms socketed)
- **v370** Seru augs universal on weapons
- **v371–373** race-correct warder swarms + Hoard Remembers v3 objects/doors
- **v375** personal loot offers — the client loot window and the Hailstone add-on
- **v376–378** berserker Decapitation, Dire Charm II at 70, Bazaar bank tradeskill stations
- **v379** Xeb wears his twin's face, the fracture explained, the Inquisition speaks
- **v380** charm restored on PoP trash families; named exceptions stay immune
- **v381–385** empty-corpse loot offers, house templates + capacity containers, starvation rule
  family, merc broker pull, rider data batches
- **v386–387** fabled FroK/FSoV items and encounters
- **v388–389** potimea tower-top dial + the Triune herald in the Forsaken Hourglass
- **v390–391** spirit shroud content batch
- **v392** the potimea Xebuxoruk shortcut dial moved to the zone-in sundial
- **v393** gfay giant wasp drone spawn chain; Seria Woodwind armor line ungated
- **v394** "A Little Bird" rebrand — herald fleet, newbie greeter, the class-removal NPC now an
  aviak (race 558 client wiring)
- **v395** start_zones backfill — new characters spawn in their selected city

## Housing (furniture UI v2)

- The 72-byte "housing metadata tail" shipped earlier today is **removed**: it shifted every item
  record after the first (zone-in inventory grew by exactly 43 × 72 bytes and gear/bank rendered
  empty). Placeable travels in the quaternary body at +96 and needs no tail.
- Deposits from **inside a bag** now store the item, not the bag (placement packets pack
  `sub<<16|main`; the old decoder read the bag itself).
- The Items list refreshes on every placement commit; storing an item now confirms by name.
- The interior registers as a kind-5 house with a kind-8 plot underfoot — fixes the greyed-out
  placement UI inside the house.
- Placeable catalog widened with the 906xx event-furniture band.
- Open: the Yard pane reads N/A in the neighborhood, and taking an item back out of storage sends
  no packet yet.

## Combat, pets & targets

- Pets never occupy extended-target slots; auto-hater slots stay filled and named.
- Honest aggro meter ratios.
- Instanced NPC banish lands at the zone safe point; same-zone script teleports keep the instance.
- Charmed pets inherit the saved Hold/GHold state; `/pet ghold` beats the custom auto-assist.
- Pet grow/shrink loop fixed; per-cast focus-item message spam removed.

## Client add-on (`dinput8.dll`)

- The gCXStrAccess "drain" is retired — it could not tell a leaked lock level from a live one and
  underflowed the section (the shape of the 1.28 GB `operator new` crashes). It is now read-only
  observation with leak-vs-underflow logging, sampled at frame boundaries only.
- New breadcrumb on the client's out-of-memory trap: failed allocation size + eqgame return
  addresses, written before the crash dialog.
- LoN soundtrack stops with the card game, not the module.
- Vault bag contents format: `item:qty:icon:bagslot:name`, slots 0-based.

## Quests

- Glamour vendors accept two Triune of Fate in place of the 5,000pp fee; world-enchant bundles
  drop to 10 tokens, with a cross-promo for the Guild Lobby philanthropist's gear-donation
  charity.
- Tober Grandim keeps the rod and advances the SpeakWith step on hail; the Inquisition spawn shout
  reverted; the Ring of Time auto-port removed from cleared potimeb wings; the real Coirnav death
  reaches the water event controller; Emperor Bloods cannot stack; poearthb council completion
  fixed.

## Server systems

- Starvation: the curse arms only after 5 confirmed hungry/thirsty ticks — fed players (whose
  auto-consume bounces them off the line) never start the clock; an already-accrued curse is
  never delayed.
- Mercs: hire and upkeep costs scale with proficiency — Apprentice ¼, Journeyman ×1, Master ×2,
  Legendary ×4.

## Known open

- Housing: Yard pane N/A in the neighborhood; storage withdraw silent; in-game retest owed after
  relink.
- Client: `mq2map` stays disabled (`.off`).
