# Database snapshot

The world database is not tracked in this repository. It ships as a **release asset**:
download `release-peq.zip` from the GitHub Releases page for the version you are running.

To import:

```
tar -xf release-peq.zip          # or: unzip release-peq.zip
mariadb -u root < release-peq.sql
```

The dump creates and populates its own schema, **`release_peq`** (it contains no player data).
The shipped `eqemu_config.json.example` and `login.json.example` already point at it — copy them
to their real names and set your credentials.

The custom migration manifest (`common/database/database_update_manifest_custom.cpp`) tracks the
schema version on boot; see `utils/sql/nms_content_health_check.sql` to audit a restored database.
