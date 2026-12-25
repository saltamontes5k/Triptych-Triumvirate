# ⚠ BREAKING HOUSING UPGRADE — READ THIS BEFORE UPDATING

> **THIS RELEASE REPLACES THE HOUSING SYSTEM.** The old NMS housing code is gone. Old houses,
> plots, free-realtor homes, deeds/keys, placed furniture, services, pets, trophies, and
> vault/crate data are **NOT migrated**. If you have players with NMS housing, upgrading will
> leave that housing behind. They start over on the new system.

## What changes

- The housing runtime is now the upstream `nightstalker6669/EQEmu` housing stack (the content
  under `common/housing`, the zone housing handlers, and the housing content installed through
  `housing_install`).
- The legacy NMS housing handler set is retired. Its old tables (`house`, `nms_plot`,
  `nms_plot_address`, `nms_house_item`, `nms_house_service`, `nms_housing_realtor`,
  `nms_house_template`, `nms_house_capacity`, `nms_housing_placeable`, NMS guild-trophy tables)
  are left on disk as an archive, but nothing migrates them.
- The old NMS realtor grant (`neighborhood/Christine.lua`) and the NMS interior `zone.lua`
  messages are retired. Christine still stands in Sunrise Hills: her hail now grants one free
  personal plot in the new housing model plus a starter house item to place on it.
- The Sunrise Hills house key (`9015300`) is restored against the new housing model: it carries
  its owner to their placed house interior and names the plot address. The old NMS lot deed
  (`9015400`) is retired and no longer does anything.
- Old NMS plots/houses/items are not recreated as upstream estates. The only live legacy estate
  (plot 19, Judy) was deliberately reset to scratch: it was not carried over.

## What to do before upgrading

1. **Back up your database** (full dump) and your `quests` folder.
2. Tell players to pick up and return anything they care about from old NMS houses. The old
   interior tables are only a read-only record after the upgrade; the old house UI and deeds no
   longer work (the house key now follows the new housing model).
3. Stop world and every zone before updating. Do not patch housing while players are online.
4. If you or your players are not ready to start fresh, **stay on the previous release/tag**
   that still ships NMS housing. The old release is the compatibility path.
5. After upgrading, install the housing content/schema for your database as described in the
   housing integration plan; then start the server with the new housing rules enabled and
   buy/claim a new home through the upstream housing flow.

## What you may keep

- Your characters, inventory, guilds, and everything outside housing.
- The legacy NMS tables remain in the database as evidence/archive. Do not drop them until you
  have accepted the migration; they are not read by the new housing runtime.
- The pre-upgrade SQL backup is your only rollback path. Once players start placing items in
  new-format houses, restore + old binary is the only sound rollback.

## No automatic conversion

There is no general NMS→upstream converter. NMS stored only `(item_id, charges, pose, stowed,
container)` for placed items; two of the old live estate rows were evolving mounts whose full
item state was already lost. A hand migration for the one operator estate was attempted and
abandoned (reset to scratch). Treat the housing change as a fresh start.

## Where the technical record is

- `Release-NMS-Server/docs/housing-upstream-integration-plan.md` — the integration plan and
  H1–H5 checkpoints.
- `Release-NMS-Server/docs/housing-h4-estate-audit.json` — read-only snapshot of the single old
  NMS estate that was reset.
