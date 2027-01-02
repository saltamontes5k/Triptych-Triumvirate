# ⚠ BREAKING HOUSING UPGRADE — READ THIS BEFORE UPDATING

> **THIS RELEASE REPLACES THE HOUSING SYSTEM.** The old NMS housing code is gone. Old houses,
> plots, free-realtor homes, deeds/keys, placed furniture, services, pets, trophies, and
> vault/crate data are **NOT migrated**. If you have players with NMS housing, upgrading will
> leave that housing behind. They start over on the new system.

> **Housing credit — nightstalker6669.** The upstream RoF2 housing stack this release adopts is
> nightstalker6669's EQEmu housing work: https://github.com/nightstalker6669/EQEmu (the
> rof2-integration line) — the 127-table housing schema, the 89-migration seed/content family,
> the installer manifest, and the housing runtime/content-install code. Huge thanks!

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
  (plot 19, the owner) was deliberately reset to scratch: it was not carried over.

## What to do before upgrading

1. **Back up your database** (full dump) and your `quests` folder.
2. Tell players to pick up and return anything they care about from old NMS houses. The old
   interior tables are only a read-only record after the upgrade; the old house UI and deeds no
   longer work (the house key now follows the new housing model).
3. Stop world and every zone before updating. Do not patch housing while players are online.
4. If you or your players are not ready to start fresh, **stay on the previous release/tag**
   that still ships NMS housing. The old release is the compatibility path.
5. After upgrading, let the new world apply the pending custom manifest migrations (or run
   `world.exe database:updates`), then enable the housing runtime as described in
   **Enabling the housing runtime after an in-place upgrade** below, and buy/claim a new home
   through the upstream housing flow.

## Enabling the housing runtime after an in-place upgrade

The v607 housing schema + seed migration installs the housing tables and content, but it
deliberately does **not** switch the runtime on: `housing_runtime_activation` is a per-database
deployment policy row, and the four `Housing:*` rules default to **off**. The release database
dump (fresh install) already has both, set for the `release_peq` schema. An **in-place upgrade
from an older database** must add them itself, once, after the manifest has applied and before
players log in.

1. Start the new world binary and let it apply the pending custom migrations (or run
   `world.exe database:updates`). Confirm `db_version.custom_version` equals
   `CUSTOM_BINARY_DATABASE_VERSION` in `common/version.h`.
2. Insert the runtime activation row with **your database name**. `database_name` must match
   the schema in your `eqemu_config.json` (`peq` on EQS; `release_peq` for the sanitized dump):

   ```sql
   INSERT INTO housing_runtime_activation
     (id, database_name, client_build, policy_revision, allow_reconstructed_content, review_reference)
   VALUES
     (1, 'peq', 20130510, 1, 1, 'in-place upgrade: enable reconstructed housing content')
   ON DUPLICATE KEY UPDATE
     database_name = VALUES(database_name),
     client_build = VALUES(client_build),
     policy_revision = VALUES(policy_revision),
     allow_reconstructed_content = VALUES(allow_reconstructed_content),
     review_reference = VALUES(review_reference);
   ```

   Without this row — or with a `database_name` that does not match the connected schema —
   `Housing::RuntimeActivation::AllowsReconstructedContent` is false: `CrateRuntime` fails at
   startup and the zones exit.
3. Enable the four housing rules (and the reviewed personal-plot transfer limit) for your
   ruleset. Older rulesets have no `Housing:*` rows at all — the compiled defaults are
   `false`/`0`. `rule_values` is keyed by `(ruleset_id, rule_name)`, so this works whether or
   not the rows already exist:

   ```sql
   INSERT INTO rule_values (ruleset_id, rule_name, rule_value, notes)
   VALUES
     (1, 'Housing:EnablePlayerHousing', 'true', ''),
     (1, 'Housing:EnableNativeFurniturePlacement', 'true', ''),
     (1, 'Housing:EnableNativeEscrowTransfers', 'true', ''),
     (1, 'Housing:EnableNativeHouseSwap', 'true', ''),
     (1, 'Housing:ReviewedPersonalTransferLimit', '3', '')
   ON DUPLICATE KEY UPDATE rule_value = VALUES(rule_value);
   ```

   The old `Custom:HousingPets` / `Custom:HousingTrophies` toggles are unchanged.
4. Restart world and all zones so the rules are loaded, then verify the activation row and the
   rules and test a plot purchase + interior entry.

If you already ran v607 or later before this release and did not apply the five late housing data
repairs by hand, apply these once from `Release-NMS-Server/utils/sql/`:
`20261225_housing_transfer_limit.sql`, `20261225_housing_trophy_waste.sql`,
`20261225_housing_trophy_family.sql`, `20261225_roboboar_housing_pets.sql`,
`20261226_housing_merchant_pet_metadata.sql`. They are now part of the v607 migration for
upgraders coming from an older manifest.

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
- Upstream source: https://github.com/nightstalker6669/EQEmu (nightstalker6669) — the RoF2
  housing schema, seed/content family, installer manifest and housing runtime this release is
  built on.
