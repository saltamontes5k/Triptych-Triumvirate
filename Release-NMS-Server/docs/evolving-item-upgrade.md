# ⚠ BREAKING EVOLVING-ITEM CHANGE — READ THIS BEFORE UPDATING

> **THIS RELEASE CHANGES HOW EVOLVING ITEMS ARE TRACKED.** Every physical copy of an evolving
> item (the item itself, or an evolving augment socketed in another item) now gets its own
> `character_evolving_items` identity row, bound to its inventory slot in
> `housing_evolving_item_locations`. Characters carrying legacy duplicate copies of the same
> evolving template are adopted and split into per-copy rows at their first zone-in after
> upgrading. **Back up your database before upgrading, and do not downgrade after players have
> logged in.**
>
> A character whose identity rows still cannot be reconciled (housing-held rows, more identity
> rows than physical copies, a single copy carrying several rows, or inconsistent locator
> bindings) is still returned to character select. The zone log now names the character and the
> reason instead of dropping silently; reconcile those rows from a backup before letting the
> player retry.

## What changes

- Before this release, multiple copies of one evolving item could share a single
  `character_evolving_items` row: their evolution progress, activation, equipped state and cap
  slots were aliased together. The Dec 22 evolving-identity work gave every live copy its own
  row; this release is the first to ship it together with the housing preload that verifies it.
- The zone's checked inventory load (`SharedDatabase::GetInventory`) now requires one alive
  identity row per physical copy unless a locator binds the copy to its row. Fully tracked
  copies pass as before; unbound copies with **zero** identity rows, **exactly as many** rows as
  copies, or **fewer** rows than copies are handed to the per-instance allocator
  (`EvolvingItemsManager::DoLootChecks`), which adopts the existing rows, creates the missing
  rows, and writes each copy's locator when the inventory next saves.
- **Legacy duplicates no longer alias each other's progress.** The existing identity row keeps
  its progress and is adopted by one copy; the remaining copies get their own rows at their
  current in-hand state (legacy copies that never had a tracked row start at the template's
  default progress). Activation/equipped flags are re-derived from each copy's real slot.
- Newly acquired evolving items and characters without duplicates are unaffected: the allocator
  gives every new copy its own row as it is acquired.

## What still fails closed

The guard at `Release-NMS-Server/common/shareddb.cpp` (checked evolving load) deliberately
refuses these states instead of guessing an identity assignment:

- any identity row for the template is housing-held (`housing_evolving_item_locations.location_kind = 2`);
- the character has **more** alive identity rows than physical copies of the template;
- a **single** physical copy has more than one alive identity row;
- locator rows that disagree with the inventory slot/component or name a missing/foreign row.

When one of these blocks zone-in, the zone log now records the warning
`Evolving inventory identity validation failed at zone-in for character [...] slot [...] item [...]`
followed by `Character [...] failed inventory preload during zone entry; disconnecting back to
character select`, and the Bazaar/zone log shows the character's connection dropping. There is
no longer a silent drop with no reason.

## Before upgrading

1. **Back up your database** (full dump) and your `quests` folder. The dump is your rollback.
2. Stop world and every zone. Do not swap binaries while players are online.
3. Optional: run the audit query below and save the output so you know which characters carry
   legacy duplicates and whether any are already in a fail-closed state.
4. Tell players that characters with duplicate evolving copies may see those copies split into
   independent progress rows at their first login.

## After upgrading

- On a legacy duplicate's first zone-in, look for
  `Adopting partial legacy evolving identity set at zone-in for character [...] item [...]` in
  the zone log. The existing rows are adopted and one row is allocated per missing copy; locators
  are written on the next inventory save.
- Normal tracked characters log nothing new and zone in as before.
- If a player is still sent back to character select, read the warning line in the zone log; the
  character id, slot and item are named. Audit that character with the query below, take a fresh
  backup, and reconcile the reported item (for example excess or housing-held identity rows). Do
  not delete `character_evolving_items` rows while a character or a housing custody record still
  references them. Never hand-edit the live database without a backup.

## Audit query (read-only)

Run against the server database before or after upgrading. Rows with `physical_copies > 1` or
`alive_rows > 1` are the interesting ones: `alive_rows` equal to 0 or to `physical_copies` (and
`held_rows = 0`) will be adopted automatically on the next zone-in; `alive_rows > physical_copies`, a
single copy with several rows, or `held_rows > 0` still fail closed and need reconciliation.

```sql
SELECT p.character_id, cd.name AS character_name, p.tmpl AS evolving_item_id,
       it.Name AS item_name, p.physical AS physical_copies,
       COALESCE(c.identities, 0) AS alive_rows,
       COALESCE(h.held, 0) AS held_rows,
       CASE
         WHEN COALESCE(h.held, 0) > 0 THEN 'FAIL: housing-held row'
         WHEN COALESCE(c.identities, 0) > p.physical THEN 'FAIL: more rows than copies'
         WHEN p.physical = 1 AND COALESCE(c.identities, 0) > 1 THEN 'FAIL: single copy, several rows'
         WHEN p.physical > 1 AND COALESCE(c.identities, 0) < p.physical THEN 'adopted: rows allocated at zone-in'
         ELSE 'ok'
       END AS status
FROM (
  SELECT character_id, tmpl, COUNT(*) AS physical FROM (
    SELECT character_id, item_id AS tmpl FROM inventory
    UNION ALL SELECT character_id, augment_one FROM inventory WHERE augment_one <> 0
    UNION ALL SELECT character_id, augment_two FROM inventory WHERE augment_two <> 0
    UNION ALL SELECT character_id, augment_three FROM inventory WHERE augment_three <> 0
    UNION ALL SELECT character_id, augment_four FROM inventory WHERE augment_four <> 0
    UNION ALL SELECT character_id, augment_five FROM inventory WHERE augment_five <> 0
    UNION ALL SELECT character_id, augment_six FROM inventory WHERE augment_six <> 0
  ) copies GROUP BY character_id, tmpl
) p
JOIN items it ON it.id = p.tmpl AND it.evoitem <> 0
JOIN character_data cd ON cd.id = p.character_id
LEFT JOIN (
  SELECT character_id, item_id, COUNT(*) AS identities FROM character_evolving_items
  WHERE deleted_at IS NULL GROUP BY character_id, item_id
) c ON c.character_id = p.character_id AND c.item_id = p.tmpl
LEFT JOIN (
  SELECT character_id, item_id, COUNT(*) AS held FROM housing_evolving_item_locations
  WHERE location_kind = 2 GROUP BY character_id, item_id
) h ON h.character_id = p.character_id AND h.item_id = p.tmpl
WHERE p.physical > 1 OR COALESCE(c.identities, 0) > 1
ORDER BY p.character_id, p.tmpl;
```

## Do not downgrade after upgrading

Older binaries matched evolving rows by template id only, shared one row across duplicate
copies, and ignore `housing_evolving_item_locations`. Once players have logged in under the new
code their per-copy rows and locators are authoritative; running old binaries against that data
can mis-bind copies again. The supported rollback is restoring the pre-upgrade database backup
together with the previous binaries. If you are not ready to adopt the new evolving tracking,
stay on the previous release/tag.

## Where the technical record is

- `Release-NMS-Server/common/shareddb.cpp` — checked evolving identity validation and legacy
  duplicate adoption (`Ambiguous unbound evolving inventory identity` guard).
- `Release-NMS-Server/common/evolving_items.cpp` — `EvolvingItemsManager::DoLootChecks` per-instance
  identity allocator (`create_row` / `sync_from_row`).
- `Release-NMS-Server/common/housing/evolving_item_custody_db.h` — locator binding
  (`InventoryIdentity`, `BindInventory`, `CheckLocator`).
- `Release-NMS-Server/zone/housing_house_reload.cpp` — `LoadInventoryWithHouseBindings` zone-entry
  preload; `Release-NMS-Server/zone/client_packet.cpp` — the zone-entry handler that now logs the
  failure before disconnecting.
- Commits `7d9294fb7`, `b7922d63b`, `cb667914a` — evolving identity and legacy-duplicate history.
