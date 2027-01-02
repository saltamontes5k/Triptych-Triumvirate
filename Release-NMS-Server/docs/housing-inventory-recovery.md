# Housing inventory recovery and safe server restarts

Operator reference for the stale-writer cleanup added after the 2026-12-25/26 login
freeze. Incident notes: `housing-h5-handoff.md`.

## What went wrong

Housing inventory is leased per character. While a character is logged in, `world.exe`
and the owning zone hold an active `housing_live_item_leases` row, a history row
(`housing_inventory_session_history.released=0`) and a session row
(`housing_inventory_sessions.active=1`). The normal release path retires those rows and
also retires matching `housing_live_placement_reservations` previews (`state=0 -> 2`).

If the writers are force-killed without that release, the rows stay active. The next
login then waits on world's durable inventory-writer teardown (the world log shows
`Character [3] waiting for durable inventory writer teardown`), so the client appears
to sit silently at login. the owner (character 3) and the tester (character 39) hit this after
forced restarts; the old `restart-zones.bat` in particular killed `zone.exe` while
`world.exe` stayed up.

Do **not** use the old manual three-table `UPDATE` snippet (history `released=1`,
sessions `active=0`, leases `active=0`). It bypasses recovery guards: it can release
rows while a writer is still alive, ignore a non-NULL `pending_key`, pending coin or
house-inventory operations, an unreleased/unapplied `housing_live_item_receipts` row or
a mismatched session/history/lease identity, and it leaves placement preview
reservations behind. Use the helper below.

## `housing_recovery.exe`

Run it with working directory `Release-NMS-Server\Build\bin\Release` (the helper loads
`eqemu_config.json` from `.`). Output goes to the console and is appended to
`logs\housing_inventory_audit.log` under that directory (the helper creates `logs\` if
missing; if the append fails it warns loudly but still reports the database outcome).
Each line is prefixed with a UTC timestamp and the mode. `--help` prints usage and the
exit codes, and exits 0.

### `--audit` — read-only, safe at any time

Lists active/unreleased session and lease rows, pending blockers and live writer
processes (`world.exe`, `eqlaunch.exe`, `zone.exe`). Makes no database changes (it only
appends to the audit log). Exit 0 means no blockers, nonzero means blockers were found
(see exit codes below). Because it is read-only it is safe while the server is live:
expect exit 7 when writers are running. Use it to see what would block a restart or to
diagnose a stuck login.

### `--release-offline` — only with the stack fully stopped

Idempotent: exit 0 when the inventory is already clean or when stale rows are safely
released. It **refuses with a nonzero exit** when any of these is true:

- `world.exe`, `eqlaunch.exe` or `zone.exe` is running;
- any `housing_inventory_processes` row exists (a registered writer);
- any lease has a non-NULL `pending_key`;
- a pending coin operation (escrow or plot purchase) or a pending house-inventory
  operation exists;
- a candidate character has an uncompleted receipt, an unapplied receipt (live, escrow
  or house) or an unresolved purchase receipt, or a session/history/lease identity does
  not match exactly;
- a candidate character has pending Kithicor poison custody when the optional
  `kithicor_poison_custody` journal is installed (exit 11; an absent journal is
  normal), or that journal's state cannot be read.

When allowed it runs in one strict transaction: locks the exact rows, retires matching
`housing_live_placement_reservations` rows `state=0 -> 2`, sets
`housing_live_item_leases.active=0`, `housing_inventory_session_history.released=1` and
`housing_inventory_sessions.active=0` using character/account/epoch/token/process/client/
zone/instance predicates. The lease, history and session updates must each affect exactly
one row and placement retirement must match the locked count, or the transaction rolls
back. Pending or uncertain state is never forced. Do not run this while the server is
live. Exit 0 means the inventory is clean or the stale rows were released. Neither mode
can be overridden to force a release, and `--release-offline` never kills processes.

### Exit codes (both modes)

| Code | Meaning |
|---|---|
| 0 | clean audit / successful or already-clean release / `--help` |
| 2 | usage error (bad arguments or malformed 64-hex key) |
| 3 | config load, database connect, or runtime activation gate failed |
| 4 | SQL/schema inspection failure |
| 5 | offline transaction failed, rolled back or uncertain (or supervised reconcile failed) |
| 6 | unexpected exception |
| 7 | writer process present, or process enumeration unavailable (quiescence not proven) |
| 10 | `--audit` found database-state blockers (no live writers) |
| 11 | `--release-offline` refused: database-state blockers or identity mismatch (no live writers) |

Audit precedence is fatal query failure (4) > live writers (7) > database blockers (10)
> clean (0). Any nonzero code from `--release-offline` is a hard stop for the scripts.

### `housing_recovery.exe <64-lowercase-hex>` — supervised mode, unchanged

The existing single-lease mode for the future direct-parent supervisor. It takes a
64-lowercase-hex `process_key` of a registered process and requires the supervisor's
persisted exact-child death evidence; it cannot mint death proof or release arbitrary
stale rows. It is not an operator command and the scripts below do not use it.

## Safe procedure

Run from the repo root during an approved maintenance window:

1. Optional read-only check while live: from
   `Release-NMS-Server\Build\bin\Release`, run `housing_recovery.exe --audit`.
2. `stop-servers.bat` stops `eqlaunch.exe` first (so it cannot respawn zones), then
   `zone.exe`, then the other services. It polls until all server processes are gone,
   then runs `housing_recovery.exe --release-offline` with the correct working directory
   and reports success or failure plus the audit-log path. It exits nonzero on any
   remaining process, a missing helper, or a failed/refused release.
3. `start-servers.bat` refuses if any server process is already running (now including
   `zone.exe`); it runs offline recovery before opening anything and aborts on a missing
   helper or nonzero recovery exit. Only then does it launch
   loginserver/world/ucs/queryserv/eqlaunch.
4. `restart-zones.bat` is now a full stack restart: it calls `stop-servers.bat`, then
   `start-servers.bat`, and propagates either failure. It no longer hard-kills zones
   while `world.exe` stays up.

If any step fails: do not start the server, do not delete rows by hand. Read the console
message and `Release-NMS-Server\Build\bin\Release\logs\housing_inventory_audit.log`.
A live writer must be stopped before retrying; pending operations must be resolved by
their owning flow (offline release will keep refusing until then).

## Scope and live status

This hardening covers the C++ core (`common/housing/inventory_maintenance.h`,
`inventory_recovery_cli.cpp`, `world/client.*`), the three root scripts and these docs.
`housing_recovery.exe` has been rebuilt (01:42:50) with the new `--audit` /
`--release-offline` modes, and the test suite is 132/132 green. The hardened world is
already live: the on-disk `world.exe` (01:31:30, built from the updated `client.cpp`) is
running as PID 15792, started 01:31:38, so it has the new blocker diagnostics and 60 s
fail-closed wait timeout (which denies zone entry visibly and never releases a lease).
`--audit` is read-only and safe while live, but exits 7 while world/eqlaunch/zone writers
are running. Remaining work is commit/ship only.

This docs/script task did not restart the live stack or touch live DB rows; the root
scripts take effect the next time the operator runs them, and an approved stop/start
also runs offline recovery.
