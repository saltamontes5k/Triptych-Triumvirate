// Generated 2026-12-24 from utils/sql/20261224_housing_schema_v607.sql (keep in sync).
inline const std::string kHousingSchemaV607 = [] {
  std::string s;
  s += R"UHV607_0(-- v607 (2026-12-24) -- Upstream housing schema + seed family (89 migrations, installer order).
-- Source: nightstalker6669/EQEmu r70 extensions/rof2/housing/installer-migrations.json
-- (overlay/* paths, sha256 verified). Not filename-sorted. EQS adaptations are
-- listed below; everything else is byte-identical to the upstream manifest files.
--
-- EQS schema/content adaptations (clone peq_housing_test_h3 validated):
--  [73] trophy_supported_catalogue: tributes 213/216 already exist in EQS (NMS trophy rows,
--       same names); INSERT IGNORE keeps the EQS rows and still adds 111 + levels/sources.
--  [76] sunrise guild markers: doorids 199-202 are EQS NMS neighborhood doors; remapped
--       the four OBP_GUILDSQUARE markers to unused 203-206.
--  [88] brimming marker orientation now targets the remapped doorid 206.
--  [79]/[81] Evantil zone 766 and Hermit zone 723 exist as EQS stubs (empty map/file_name,
--       safe points, cancombat=1, ztype=255); the seed UPDATEs them to the reviewed
--       upstream policy instead of refusing on the identity match.
--  [84] service contract NPC templates 345007/345008 are occupied in EQS (Petra_Werlikanin,
--       a_portal_pad_anchor); remapped the two new templates to free ids 345021/345022.
--  [85] service vendor: EQS v454 deliberately repriced the guild service contracts to
--       10000000 copper (upstream expects 1000) -> check accepts 10000000; Brent_Harnak
--       spawngroup renamed and spawn2 712091 moved to upstream r70 coords (2050,-2700,2,h0).
--
-- EQS application: Database::QueryDatabaseMulti folds client DELIMITER directives for the
-- 13 guarded-procedure migrations. This is H3 schema only: no housing_runtime_activation
-- row is inserted, so production peq stays gated (Housing:EnablePlayerHousing=false).
-- Twin: utils/sql/20261224_housing_schema_v607.sql (keep in sync).

-- ==== [1/89] 00__001_milestone_b_persistence.sql ====
-- Optional, additive Milestone B schema. No automatic installation, rule changes,
-- fabricated plot seeds, existing instance rewrites, or destructive initialization.
-- PersistenceService is disabled unless its world owner explicitly enables it.
CREATE TABLE IF NOT EXISTS housing_instance_allocator (
    id TINYINT UNSIGNED NOT NULL PRIMARY KEY,
    last_instance_id INT UNSIGNED NOT NULL DEFAULT 0
) ENGINE=InnoDB;
INSERT IGNORE INTO housing_instance_allocator (id) VALUES (1);

CREATE TABLE IF NOT EXISTS housing_neighborhoods (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    request_key VARBINARY(96) NOT NULL,
    name VARCHAR(128) NOT NULL,
    zone_id INT UNSIGNED NOT NULL,
    zone_version TINYINT UNSIGNED NOT NULL,
    instance_id SMALLINT UNSIGNED NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY housing_neighborhood_request (request_key),
    UNIQUE KEY housing_neighborhood_instance (instance_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS housing_plot_definitions (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    neighborhood_id INT UNSIGNED NOT NULL,
    plot_number INT UNSIGNED NOT NULL,
    label VARCHAR(128) NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY housing_plot_number (neighborhood_id, plot_number),
    CONSTRAINT housing_plot_neighborhood FOREIGN KEY (neighborhood_id)
        REFERENCES housing_neighborhoods (id) ON DELETE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS housing_estates (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    request_key VARBINARY(96) NOT NULL,
    plot_id INT UNSIGNED NOT NULL,
    owner_kind TINYINT UNSIGNED NOT NULL,
    owner_id INT UNSIGNED NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY housing_estate_request (request_key),
    active TINYINT UNSIGNED NOT NULL DEFAULT 1,
    active_plot_id INT UNSIGNED AS (CASE WHEN active=1 THEN plot_id ELSE NULL END) STORED,
    UNIQUE KEY housing_estate_active_plot (active_plot_id),
    KEY housing_estate_plot_history (plot_id),
    CONSTRAINT housing_estate_active_flag CHECK (active<=1),
    CONSTRAINT housing_estate_plot_fk FOREIGN KEY (plot_id)
        REFERENCES housing_plot_definitions (id) ON DELETE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Instance metadata is validated through the service instead of a foreign key
-- to legacy instance_list, whose id type/engine varies across supported schemas.
-- No interiors are created by plot ownership. Future house custody/placement
-- migrations must give each house its own persistent interior identity.

-- Current authority is distinct from immutable historical ownership generations.
CREATE OR REPLACE ALGORITHM=MERGE VIEW housing_current_estates AS
 SELECT id,request_key,plot_id,owner_kind,owner_id,created_at FROM housing_estates WHERE active=1;

-- ==== [2/89] 01__002_vendor_prices.sql ====
-- Optional merchant-specific housing prices. No item or ordinary vendor prices change.
-- Core integration must additionally gate lookups on Housing:EnablePlayerHousing,
-- verified housing zone/session and the actual NPC type; this table is not authorization.
CREATE TABLE IF NOT EXISTS housing_vendor_prices (
    merchant_npc_type_id INT UNSIGNED NOT NULL,
    item_id INT UNSIGNED NOT NULL,
    copper_price INT UNSIGNED NOT NULL,
    enabled TINYINT UNSIGNED NOT NULL DEFAULT 0,
    category VARCHAR(32) NOT NULL,
    evidence_uri VARCHAR(512) NOT NULL,
    PRIMARY KEY (merchant_npc_type_id, item_id)
) ENGINE=InnoDB;

-- No catalog data is seeded by this migration. Verified catalogs are an explicit,
-- isolated provisioning action. No guessed package contents are defined here.

-- ==== [3/89] 02__003_personal_plot_purchase_foundation.sql ====
-- Optional atomic purchase foundation. No Live catalog, plot, currency or prices seeded.
-- Funding0 is unsupported. Fixture1 is usable only through the isolated service API.
CREATE TABLE IF NOT EXISTS housing_purchase_offers (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    plot_id INT UNSIGNED NOT NULL,
    revision INT UNSIGNED NOT NULL,
    cost_scheme_id INT UNSIGNED NOT NULL,
    cost_component_id INT UNSIGNED NOT NULL,
    currency_type_id INT UNSIGNED NOT NULL,
    currency_subtype_id INT UNSIGNED NOT NULL,
    copper_price BIGINT NOT NULL,
    funding_source TINYINT UNSIGNED NOT NULL DEFAULT 0,
    enabled TINYINT UNSIGNED NOT NULL DEFAULT 0,
    fixture_only TINYINT UNSIGNED NOT NULL DEFAULT 1,
    UNIQUE KEY housing_offer_plot (plot_id),
    CONSTRAINT housing_offer_plot_fk FOREIGN KEY (plot_id)
        REFERENCES housing_plot_definitions (id) ON DELETE RESTRICT
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS housing_purchase_requests (
    request_key VARBINARY(96) NOT NULL PRIMARY KEY,
    character_id INT UNSIGNED NOT NULL,
    account_id INT UNSIGNED NOT NULL,
    plot_id INT UNSIGNED NOT NULL,
    offer_id INT UNSIGNED NOT NULL,
    offer_revision INT UNSIGNED NOT NULL,
    estate_id INT UNSIGNED NOT NULL DEFAULT 0,
    charged_copper BIGINT NOT NULL DEFAULT 0,
    remaining_carried_copper BIGINT NOT NULL DEFAULT 0,
    completed TINYINT UNSIGNED NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY housing_purchase_estate (estate_id, request_key)
) ENGINE=InnoDB;

-- A pending request is never committed separately. Request, currency debit and
-- estate ownership commit together. Receipts are retained for uncertain-commit replay.

-- ==== [4/89] 03__004_personal_estate_acl.sql ====
-- Optional additive ACL persistence. Requires001; no estate/catalog/policy seeds.
-- Native May10,2013 defaults are supplied by service when no custom state exists.
-- Character/account relationships are checked and locked by service, not client names.
CREATE TABLE IF NOT EXISTS housing_acl_state (
    estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
    revision BIGINT UNSIGNED NOT NULL,
    CONSTRAINT housing_acl_estate_fk FOREIGN KEY (estate_id)
        REFERENCES housing_estates(id) ON DELETE CASCADE
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_acl_groups (
    estate_id INT UNSIGNED NOT NULL,
    group_id TINYINT UNSIGNED NOT NULL,
    capabilities INT UNSIGNED NOT NULL,
    PRIMARY KEY (estate_id,group_id),
    CONSTRAINT housing_acl_group_state_fk FOREIGN KEY (estate_id)
        REFERENCES housing_acl_state(estate_id) ON DELETE CASCADE,
    CONSTRAINT housing_acl_group_bounds CHECK (group_id <=6 AND capabilities <=8191 AND (group_id <>6 OR capabilities=0))
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_acl_members (
    estate_id INT UNSIGNED NOT NULL,
    character_id INT UNSIGNED NOT NULL,
    group_id TINYINT UNSIGNED NOT NULL,
    PRIMARY KEY (estate_id,character_id),
    CONSTRAINT housing_acl_member_state_fk FOREIGN KEY (estate_id)
        REFERENCES housing_acl_state(estate_id) ON DELETE CASCADE,
    CONSTRAINT housing_acl_member_bounds CHECK (group_id <=5 AND character_id >0)
) ENGINE=InnoDB;
)UHV607_0";
  s += R"UHV607_1(-- No foreign key to legacy character_data: its IDs/types/engines vary. Service
-- refuses non-InnoDB actor tables and detects unknown/deleted member records.

-- ==== [5/89] 04__005_isolated_coin_escrow.sql ====
-- Optional additive escrow foundation; requires001 and004. No content/rule seeds.
-- Only explicitly tagged isolated synthetic harness actors may mutate these tables.
-- Integer copper is authoritative; doubles belong only to native display snapshots.
CREATE TABLE IF NOT EXISTS housing_escrow_balances (
    estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
    copper BIGINT NOT NULL DEFAULT 0,
    CONSTRAINT housing_escrow_nonnegative CHECK (copper>=0),
    CONSTRAINT housing_escrow_estate_fk FOREIGN KEY (estate_id)
        REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_escrow_transfers (
    request_key VARBINARY(96) NOT NULL PRIMARY KEY,
    character_id INT UNSIGNED NOT NULL,
    account_id INT UNSIGNED NOT NULL,
    estate_id INT UNSIGNED NOT NULL,
    action TINYINT UNSIGNED NOT NULL,
    denomination TINYINT UNSIGNED NOT NULL,
    quantity BIGINT NOT NULL,
    before_copper INT NOT NULL,
    before_silver INT NOT NULL,
    before_gold INT NOT NULL,
    before_platinum INT NOT NULL,
    after_copper INT NOT NULL DEFAULT 0,
    after_silver INT NOT NULL DEFAULT 0,
    after_gold INT NOT NULL DEFAULT 0,
    after_platinum INT NOT NULL DEFAULT 0,
    copper_transferred BIGINT NOT NULL DEFAULT 0,
    escrow_before BIGINT NOT NULL DEFAULT 0,
    escrow_after BIGINT NOT NULL DEFAULT 0,
    completed TINYINT UNSIGNED NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX housing_escrow_actor (character_id),
    INDEX housing_escrow_estate (estate_id),
    CONSTRAINT housing_escrow_transfer_bounds CHECK
        (action<=1 AND denomination<=3 AND quantity>0 AND quantity<=2147483647 AND
         before_copper>=0 AND before_silver>=0 AND before_gold>=0 AND before_platinum>=0 AND
         after_copper>=0 AND after_silver>=0 AND after_gold>=0 AND after_platinum>=0 AND
         copper_transferred>=0 AND escrow_before>=0 AND escrow_after>=0 AND completed<=1)
) ENGINE=InnoDB;
-- Receipts have no cascading estate FK: committed immutable audit evidence must
-- not disappear on deletion. Estate/balance custody and retention need a later policy.
-- Pending records are NEVER committed separately from wallet/balance/receipt.

-- ==== [6/89] 05__006_isolated_item_custody.sql ====
-- Synthetic isolated domain only. NEVER use ItemInstance::Serialize pointers here.
-- Canonical internal versioned record_blob preserves exact opaque item bytes and
-- immutable provenance/identity/lore/no-drop; not a guessed native item serializer.
CREATE TABLE IF NOT EXISTS housing_fixture_item_custody (
 instance_key VARBINARY(96) NOT NULL PRIMARY KEY,
 owner_character_id INT UNSIGNED NOT NULL,
 catalog_item_id INT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL,
 custody_state TINYINT UNSIGNED NOT NULL,
 holder_character_id INT UNSIGNED NULL,
 inventory_slot INT UNSIGNED NULL,
 estate_id INT UNSIGNED NULL,
 record_blob MEDIUMBLOB NOT NULL,
 UNIQUE KEY housing_fixture_inventory_slot(holder_character_id,inventory_slot),
 CONSTRAINT housing_fixture_custody_bounds CHECK
  (revision>0 AND owner_character_id>0 AND catalog_item_id>0 AND
  ((custody_state=0 AND holder_character_id IS NOT NULL AND holder_character_id=owner_character_id AND inventory_slot IS NOT NULL AND inventory_slot>0 AND estate_id IS NULL) OR
   (custody_state IN (1,2) AND holder_character_id IS NULL AND inventory_slot IS NULL AND estate_id IS NOT NULL AND estate_id>0))),
 CONSTRAINT housing_fixture_item_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_fixture_item_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 estate_id INT UNSIGNED NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
 completed TINYINT UNSIGNED NOT NULL DEFAULT 0,
 after_blob MEDIUMBLOB NULL,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 CONSTRAINT housing_fixture_item_receipt_state CHECK (completed<=1 AND (completed=0 OR after_blob IS NOT NULL))
) ENGINE=InnoDB;
-- No automatic seeds, runtime bindings or production inventory reads/writes.
-- Custody is ONE row per item instance, updated atomically, never copied on move.
-- Receipts retained independently of estate lifetime; later retention/custody policy required.

-- ==== [7/89] 06__007_live_inventory_custody.sql ====
-- Optional REAL inventory-row custody foundation. Runtime integration stays disabled.
-- Current Client save/mutation fence is a trusted adapter contract, not implemented here.
CREATE TABLE IF NOT EXISTS housing_live_item_leases (
 character_id INT UNSIGNED NOT NULL PRIMARY KEY,
 account_id INT UNSIGNED NOT NULL,
 epoch BIGINT UNSIGNED NOT NULL,
 session_key VARBINARY(96) NOT NULL,
 token BINARY(32) NOT NULL,
 active TINYINT UNSIGNED NOT NULL DEFAULT 1,
 pending_key VARBINARY(96) NULL,
 CONSTRAINT housing_live_lease_state CHECK (epoch>0 AND active<=1 AND (active=1 OR pending_key IS NULL))
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_live_item_custody (
 custody_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
 estate_id INT UNSIGNED NOT NULL,
 owner_character_id INT UNSIGNED NOT NULL,
 schema_descriptor VARBINARY(768) NOT NULL,
 row_blob MEDIUMBLOB NOT NULL,
 catalog_blob VARBINARY(16) NOT NULL,
 CONSTRAINT housing_live_custody_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_live_item_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,
 session_key VARBINARY(96) NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
 completed TINYINT UNSIGNED NOT NULL DEFAULT 0,
 applied TINYINT UNSIGNED NOT NULL DEFAULT 0,
 after_blob MEDIUMBLOB NULL,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 CONSTRAINT housing_live_receipt_state CHECK (completed<=1 AND applied<=1 AND (applied=0 OR completed=1) AND (completed=0 OR after_blob IS NOT NULL))
) ENGINE=InnoDB;
-- Receipt/journalpending/custody/source delete or destination insert share ONE commit.
-- No pending record commits separately, no auto lease timeout, no compensating restore.
-- No catalog/runtime seeds. Receipts retained independently; closure/recovery explicit.

-- ==== [8/89] 07__008_native_catalog.sql ====
-- Optional additive catalog schema. No catalog or Live geometry is seeded.
-- Canonical binary records retain every source float bit and native opaque field.
CREATE TABLE IF NOT EXISTS housing_catalogs (
 catalog_key VARBINARY(96) NOT NULL PRIMARY KEY,
 revision BIGINT UNSIGNED NOT NULL DEFAULT 0,
 origin TINYINT UNSIGNED NOT NULL,
 source VARCHAR(255) NOT NULL,
 source_sha256 CHAR(64) CHARACTER SET ascii NOT NULL,
 client_build INT UNSIGNED NOT NULL,
 definitions_blob MEDIUMBLOB NOT NULL,
 regions_blob MEDIUMBLOB NOT NULL,
 updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
 CONSTRAINT housing_catalog_origin CHECK(origin IN(1,2))
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_native_estates (
 native_id INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
 catalog_key VARBINARY(96) NOT NULL,
 node_key VARBINARY(96) NOT NULL,
 parent_native_id INT UNSIGNED NULL,
 neighborhood_id INT UNSIGNED NOT NULL,
 plot_id INT UNSIGNED NULL,
 ownership_estate_id INT UNSIGNED NULL,
 definition_id INT UNSIGNED NOT NULL,
 static_id INT UNSIGNED NOT NULL,
 active TINYINT UNSIGNED NOT NULL DEFAULT 1,
 UNIQUE KEY housing_native_node(catalog_key,node_key),
 UNIQUE KEY housing_native_plot(plot_id),
 UNIQUE KEY housing_native_ownership(ownership_estate_id),
 INDEX housing_native_neighborhood(neighborhood_id,active),
 CONSTRAINT housing_native_catalog FOREIGN KEY(catalog_key) REFERENCES housing_catalogs(catalog_key) ON DELETE RESTRICT,
 CONSTRAINT housing_native_parent FOREIGN KEY(parent_native_id) REFERENCES housing_native_estates(native_id) ON DELETE RESTRICT,
 CONSTRAINT housing_native_neighborhood_fk FOREIGN KEY(neighborhood_id) REFERENCES housing_neighborhoods(id) ON DELETE RESTRICT,
 CONSTRAINT housing_native_plot_fk FOREIGN KEY(plot_id) REFERENCES housing_plot_definitions(id) ON DELETE RESTRICT,
 CONSTRAINT housing_native_owner_fk FOREIGN KEY(ownership_estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB AUTO_INCREMENT=10000000;
-- IDs are server-issued runtime identities, not copied historical static IDs.
-- Root/node graph references are checked transactionally by the service.

-- ==== [9/89] 08__009_inventory_session_reservation.sql ====
-- Optional pre-load inventory admission reservation. Housing rule applies to ALL
)UHV607_1";
  s += R"UHV607_2(-- character client versions. No expiration, takeover or automatic crash cleanup.
CREATE TABLE IF NOT EXISTS housing_inventory_sessions (
 character_id INT UNSIGNED NOT NULL PRIMARY KEY,
 account_id INT UNSIGNED NOT NULL,
 epoch BIGINT UNSIGNED NOT NULL,
 token BINARY(32) NOT NULL,
 process_key VARBINARY(96) NOT NULL,
 client_key VARBINARY(96) NOT NULL,
 zone_id INT UNSIGNED NOT NULL,
 instance_id SMALLINT UNSIGNED NOT NULL,
 active TINYINT UNSIGNED NOT NULL,
 CONSTRAINT housing_inventory_session_state CHECK (epoch>0 AND active<=1 AND zone_id>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_inventory_session_history (
 character_id INT UNSIGNED NOT NULL,
 epoch BIGINT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 token BINARY(32) NOT NULL,
 process_key VARBINARY(96) NOT NULL,
 client_key VARBINARY(96) NOT NULL,
 zone_id INT UNSIGNED NOT NULL,
 instance_id SMALLINT UNSIGNED NOT NULL,
 released TINYINT UNSIGNED NOT NULL DEFAULT 0,
 PRIMARY KEY(character_id,epoch),
 UNIQUE KEY housing_inventory_claim_identity(character_id,process_key,client_key),
 CONSTRAINT housing_inventory_history_state CHECK (epoch>0 AND released<=1 AND zone_id>0)
) ENGINE=InnoDB;
-- Binding columns/history identity never change. released advances0->1 only in
-- the same commit that clears exact active ownership. Retain historical epochs.
-- No inventory, currency, catalog, actor or client fixture seeds.

-- ==== [10/89] 09__010_live_furniture_placement.sql ====
-- Optional actual furniture placement, no content/geometry/catalog seeds.
CREATE TABLE IF NOT EXISTS housing_live_placement_reservations (
 native_item_id INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
 request_key VARBINARY(96) NOT NULL UNIQUE,
 character_id INT UNSIGNED NOT NULL,account_id INT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,session_key VARBINARY(96) NOT NULL,
 estate_id INT UNSIGNED NOT NULL,native_estate_id INT UNSIGNED NOT NULL,
 catalog_key VARBINARY(96) NOT NULL,catalog_revision BIGINT UNSIGNED NOT NULL,
 source_row MEDIUMBLOB NOT NULL,runtime_serial INT NOT NULL,
 state TINYINT UNSIGNED NOT NULL DEFAULT 0,custody_id BIGINT UNSIGNED NULL UNIQUE,
 CONSTRAINT housing_preview_state CHECK(state<=2 AND runtime_serial>0),
 CONSTRAINT housing_preview_native_estate FOREIGN KEY(native_estate_id) REFERENCES housing_native_estates(native_id) ON DELETE RESTRICT,
 CONSTRAINT housing_preview_domain_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB AUTO_INCREMENT=10000000;
CREATE TABLE IF NOT EXISTS housing_live_placed_items (
 custody_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 native_item_id INT UNSIGNED NOT NULL UNIQUE,
 pose_revision BIGINT UNSIGNED NOT NULL DEFAULT 1,
 pose_blob BINARY(28) NOT NULL,
 CONSTRAINT housing_placed_custody FOREIGN KEY(custody_id) REFERENCES housing_live_item_custody(custody_id) ON DELETE RESTRICT,
 CONSTRAINT housing_placed_reservation FOREIGN KEY(native_item_id) REFERENCES housing_live_placement_reservations(native_item_id) ON DELETE RESTRICT,
 CONSTRAINT housing_placed_revision CHECK(pose_revision>0)
) ENGINE=InnoDB;

-- Pose-only journal. Rendering is reconstructed from current rows, never this
-- historical outcome. No inventory pending/application acknowledgement is used.
CREATE TABLE IF NOT EXISTS housing_live_pose_moves (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,account_id INT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,session_key VARBINARY(96) NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,outcome_blob MEDIUMBLOB NOT NULL
) ENGINE=InnoDB;

-- ==== [11/89] 10__011_supervised_inventory_recovery.sql ====
-- Optional direct-supervisor inventory recovery. No timeout or takeover.
-- Only the supervisor owning the exact spawned child records reaped death.
-- Existing EQlaunch STOPPED/TCP/CLE/heartbeat state is never death evidence.
CREATE TABLE IF NOT EXISTS housing_inventory_processes (
 process_key VARBINARY(96) NOT NULL PRIMARY KEY,
 supervisor_token BINARY(32) NOT NULL,
 child_pid BIGINT UNSIGNED NULL,
 reaped TINYINT UNSIGNED NOT NULL DEFAULT 0,
 exit_code INT NULL,
 reaped_at DATETIME NULL,
 CONSTRAINT housing_inventory_process_reaped CHECK (
  reaped<=1 AND (reaped=0 OR (child_pid IS NOT NULL AND child_pid>0 AND exit_code IS NOT NULL AND reaped_at IS NOT NULL))
 )
) ENGINE=InnoDB;

-- Both lease identities are immutable; one custody epoch has exactly one writer.
CREATE TABLE IF NOT EXISTS housing_inventory_custody_links (
 character_id INT UNSIGNED NOT NULL,
 inventory_epoch BIGINT UNSIGNED NOT NULL,
 inventory_token BINARY(32) NOT NULL,
 process_key VARBINARY(96) NOT NULL,
 client_key VARBINARY(96) NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 custody_epoch BIGINT UNSIGNED NOT NULL,
 custody_session VARBINARY(96) NOT NULL,
 custody_token BINARY(32) NOT NULL,
 PRIMARY KEY(character_id,inventory_epoch,custody_epoch),
 UNIQUE KEY housing_inventory_custody_identity(character_id,custody_epoch),
 KEY housing_inventory_custody_process(process_key),
 CONSTRAINT housing_inventory_link_epochs CHECK(inventory_epoch>0 AND custody_epoch>0)
) ENGINE=InnoDB;

-- A verified durable outcome after writer death is distinct from m_inv apply.
-- Never set housing_live_item_receipts.applied=1 from restart recovery.
CREATE TABLE IF NOT EXISTS housing_inventory_death_reconciliations (
 character_id INT UNSIGNED NOT NULL,
 inventory_epoch BIGINT UNSIGNED NOT NULL,
 process_key VARBINARY(96) NOT NULL,
 inventory_token BINARY(32) NOT NULL,
 custody_epoch BIGINT UNSIGNED NULL,
 custody_session VARBINARY(96) NULL,
 pending_key VARBINARY(96) NULL,
 outcome_blob MEDIUMBLOB NULL,
 reconciled_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 PRIMARY KEY(character_id,inventory_epoch)
) ENGINE=InnoDB;
-- No process, actor, catalog or recovery fixture seeds; opt-in stays disabled.

-- ==== [12/89] 11__012_typed_scene_acl.sql ====
-- Optional typed native reserved subjects. Existing character grants remain004.
-- No grants, memberships, ownership or Live content are seeded.
CREATE TABLE IF NOT EXISTS housing_acl_special_members (
 estate_id INT UNSIGNED NOT NULL,
 subject_kind TINYINT UNSIGNED NOT NULL,
 subject_id INT UNSIGNED NOT NULL,
 group_id TINYINT UNSIGNED NOT NULL,
 PRIMARY KEY(estate_id,subject_kind,subject_id),
 CONSTRAINT housing_acl_special_state FOREIGN KEY(estate_id) REFERENCES housing_acl_state(estate_id) ON DELETE CASCADE,
 CONSTRAINT housing_acl_special_valid CHECK(group_id<=5 AND ((subject_kind=1 AND subject_id BETWEEN 1 AND 8) OR (subject_kind=2 AND subject_id=0)))
) ENGINE=InnoDB;
-- subject_kind1=GuildRank;2=Fellowship. Fellowship membership has no authoritative
-- source in this server slice and therefore never matches in Scene::Service.

-- ==== [13/89] 12__013_placement_content_binding.sql ====
-- Optional additive per-reservation server-computed content identity.
-- Existing rows remain bothNULL. No backfill, catalog, geometry or Live seeds.
ALTER TABLE housing_live_placement_reservations
 ADD COLUMN IF NOT EXISTS content_binding_version SMALLINT UNSIGNED NULL,
 ADD COLUMN IF NOT EXISTS content_binding_digest BINARY(32) NULL;
-- Runtime validates bothNULL legacy exact-global-revision semantics or supported
-- version1 plus exactly32 bytes. Partial/unknown values fail closed.

-- ==== [14/89] 13__014_native_acl_receipts.sql ====
-- Optional server-owned operation journal for complete May2013 native ACL edits.
-- Requires004+012. Native3146 has neither request ID nor expected revision.
-- Caller supplies a unique operation key and trusted sent-snapshot cache revision.
CREATE TABLE IF NOT EXISTS housing_native_acl_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,
 session_key VARBINARY(96) NOT NULL,
 lease_token BINARY(32) NOT NULL,
 estate_id INT UNSIGNED NOT NULL,
 native_plot_id INT UNSIGNED NOT NULL,
 expected_revision BIGINT UNSIGNED NOT NULL,
 committed_revision BIGINT UNSIGNED NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
 outcome_blob MEDIUMBLOB NOT NULL,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 CONSTRAINT housing_native_acl_receipt_bounds CHECK(lease_epoch>0)
) ENGINE=InnoDB;
-- No native content, estate, member, capability, grant or runtime fixture seeds.

-- ==== [15/89] 14__015_live_cursor_escrow.sql ====
-- Optional, disabled runtime foundation. No pricing/catalog/currency fixture seeds.
-- Requires005 integer balances and the existing007/009 trusted session fences.
CREATE TABLE IF NOT EXISTS housing_live_escrow_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,account_id INT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,session_key VARBINARY(96) NOT NULL,
 lease_token BINARY(32) NOT NULL,
 inventory_epoch BIGINT UNSIGNED NOT NULL,inventory_token BINARY(32) NOT NULL,
 process_key VARBINARY(96) NOT NULL,client_key VARBINARY(96) NOT NULL,
)UHV607_2";
  s += R"UHV607_3( estate_id INT UNSIGNED NOT NULL,native_plot_id INT UNSIGNED NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,outcome_blob MEDIUMBLOB NOT NULL,
 applied TINYINT UNSIGNED NOT NULL DEFAULT 0,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 CONSTRAINT housing_live_escrow_applied CHECK(applied<=1 AND lease_epoch>0 AND inventory_epoch>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_live_escrow_pending (
 character_id INT UNSIGNED NOT NULL PRIMARY KEY,
 account_id INT UNSIGNED NOT NULL,
 inventory_epoch BIGINT UNSIGNED NOT NULL,inventory_token BINARY(32) NOT NULL,
 request_key VARBINARY(96) NOT NULL UNIQUE,
 CONSTRAINT housing_live_escrow_pending_receipt FOREIGN KEY(request_key)
  REFERENCES housing_live_escrow_receipts(request_key) ON DELETE RESTRICT,
 CONSTRAINT housing_live_escrow_pending_epoch CHECK(inventory_epoch>0)
) ENGINE=InnoDB;
-- Pending blocks new admission, final009release, and item-only crash recovery.
-- Only real AFTER memory proof clears it. Coin-specific certified-death recovery
-- is deliberately not implemented; old coin pending remains quarantined.

-- ==== [16/89] 15__016_house_binding.sql ====
-- Optional durable HOUSE identity/location foundation. No seeds or runtime hook.
-- Requires 007/008/009; caller-owned transactions join existing custody receipts.
-- Current legacy instance_list.id is signed INT. Check FK compatibility before
-- installing on another schema; do not rewrite the legacy table to fit this DDL.
-- No custom_data or GUID identity and no inventory.v1 descriptor changes.
CREATE TABLE IF NOT EXISTS housing_house_instances (
 house_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
 item_template_id INT UNSIGNED NOT NULL,
 created_by_character_id INT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL DEFAULT 1,
 pending_request_key VARBINARY(96) NULL,
 CONSTRAINT housing_house_template CHECK(item_template_id>0),
 CONSTRAINT housing_house_revision CHECK(revision>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_house_locations (
 house_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 location_kind TINYINT UNSIGNED NOT NULL,
 character_id INT UNSIGNED NULL,
 slot_id INT UNSIGNED NULL,
 custody_id BIGINT UNSIGNED NULL,
 UNIQUE KEY housing_house_inventory_location(character_id,slot_id),
 UNIQUE KEY housing_house_custody_location(custody_id),
 CONSTRAINT housing_house_location_identity FOREIGN KEY(house_id)
  REFERENCES housing_house_instances(house_id) ON DELETE RESTRICT,
 CONSTRAINT housing_house_location_custody FOREIGN KEY(custody_id)
  REFERENCES housing_live_item_custody(custody_id) ON DELETE RESTRICT,
 CONSTRAINT housing_house_location_shape CHECK(
  (location_kind=1 AND character_id IS NOT NULL AND character_id>0
   AND slot_id IS NOT NULL AND custody_id IS NULL) OR
  (location_kind=2 AND character_id IS NULL AND slot_id IS NULL
   AND custody_id IS NOT NULL AND custody_id>0))
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_house_interiors (
 house_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 native_estate_id INT UNSIGNED NOT NULL UNIQUE,
 instance_id INT NOT NULL UNIQUE,
 catalog_key VARBINARY(96) NOT NULL,
 definition_id INT UNSIGNED NOT NULL,
 zone_id INT UNSIGNED NOT NULL,
 zone_version TINYINT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 CONSTRAINT housing_house_interior_identity FOREIGN KEY(house_id)
  REFERENCES housing_house_instances(house_id) ON DELETE RESTRICT,
 CONSTRAINT housing_house_interior_native FOREIGN KEY(native_estate_id)
  REFERENCES housing_native_estates(native_id) ON DELETE RESTRICT,
 CONSTRAINT housing_house_interior_instance FOREIGN KEY(instance_id)
  REFERENCES instance_list(id) ON DELETE RESTRICT,
 CONSTRAINT housing_house_interior_catalog FOREIGN KEY(catalog_key)
  REFERENCES housing_catalogs(catalog_key) ON DELETE RESTRICT,
 CONSTRAINT housing_house_interior_ids CHECK(native_estate_id>0 AND native_estate_id<4294967295
  AND instance_id>0 AND instance_id<=32000 AND zone_id>0 AND definition_id>0 AND catalog_revision>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_house_receipt_effects (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 house_id BIGINT UNSIGNED NOT NULL,
 effects_version INT UNSIGNED NOT NULL,
 effects_blob MEDIUMBLOB NOT NULL,
 CONSTRAINT housing_house_effect_parent FOREIGN KEY(request_key)
  REFERENCES housing_live_item_receipts(request_key) ON DELETE RESTRICT,
 CONSTRAINT housing_house_effect_identity FOREIGN KEY(house_id)
  REFERENCES housing_house_instances(house_id) ON DELETE RESTRICT,
 CONSTRAINT housing_house_effect_version CHECK(effects_version=1)
) ENGINE=InnoDB;
-- Exactly one location is enforced per house by PK and service invariants. SQL
-- cannot assert every instance has a child location: mint + location is ONE tx.
-- No deletion, trade, move/swap, guild policy or automatic crash recovery adapter.

-- ==== [17/89] 16__017_house_inventory_transition.sql ====
-- Optional dormant ordinary HOUSE inventory permutation journal. No seeds.
-- Uses existing009 reservation identity; NOT another lease or007 Store/Return.
CREATE TABLE IF NOT EXISTS housing_house_inventory_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 inventory_epoch BIGINT UNSIGNED NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
 outcome_blob MEDIUMBLOB NOT NULL,
 applied TINYINT UNSIGNED NOT NULL DEFAULT 0,
 CONSTRAINT housing_house_inventory_receipt_state CHECK(inventory_epoch>0 AND applied<=1 AND LEFT(request_key,9)=_binary'houseinv:')
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_house_inventory_pending (
 character_id INT UNSIGNED NOT NULL PRIMARY KEY,
 inventory_epoch BIGINT UNSIGNED NOT NULL,
 request_key VARBINARY(96) NOT NULL UNIQUE,
 CONSTRAINT housing_house_inventory_pending_receipt FOREIGN KEY(request_key)
  REFERENCES housing_house_inventory_receipts(request_key) ON DELETE RESTRICT,
 CONSTRAINT housing_house_inventory_pending_epoch CHECK(inventory_epoch>0)
) ENGINE=InnoDB;
-- Existing016 house pending keys join this journal in the SAME transaction.
-- Successful ACK clears actor pending + every exact house pending + marks its
-- receipt.applied together. No automatic takeover/recovery/independent mint.
-- Required cross-service optional guard hooks remain INACTIVE until reviewed.

-- ==== [18/89] 17__018_house_item_scope.sql ====
-- Durable containment of real item custody by stable HouseID, independent of
-- the exterior plot, allocated room instance, original creator or item GUID.
-- Requires007 and016. No seeds; no runtime or authority inferred from membership.
-- Insert/delete/CAS must join the real custody operation transaction and receipt.
-- House pickup/replacement leaves these links untouched. Individual item Return
-- must delete its link before releasing custody in that same checked transaction.
-- Placed/closet/vault state and capacity are separate; this table supplies neither.
-- custody.estate_id remains its existing ledger domain; current authorization
-- must resolve the actual current house parent rather than that historical field.
CREATE TABLE IF NOT EXISTS housing_house_item_scopes (
 custody_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 house_id BIGINT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL DEFAULT 1,
 KEY housing_house_item_scope_container(house_id,custody_id),
 CONSTRAINT housing_house_item_scope_custody FOREIGN KEY(custody_id)
  REFERENCES housing_live_item_custody(custody_id) ON DELETE RESTRICT,
 CONSTRAINT housing_house_item_scope_house FOREIGN KEY(house_id)
  REFERENCES housing_house_instances(house_id) ON DELETE RESTRICT,
 CONSTRAINT housing_house_item_scope_shape CHECK(custody_id>0 AND house_id>0 AND revision>0)
) ENGINE=InnoDB;

-- ==== [19/89] 18__019_house_room_profiles.sql ====
-- Optional separate room content, preserving the exterior house v2 definition.
-- Requires016. No seeds, runtime enablement or historically verified data.
-- Room native ID/route and current access are resolved from locked HouseID;
-- profile presence or FK alone never authorizes a room or an item operation.
CREATE TABLE IF NOT EXISTS housing_house_room_profiles (
 house_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 revision BIGINT UNSIGNED NOT NULL DEFAULT 1,
 origin TINYINT UNSIGNED NOT NULL,
 client_build INT UNSIGNED NOT NULL,
 zone_short_name VARBINARY(96) NOT NULL,
 client_asset_sha256 BINARY(32) NOT NULL,
 collision_map_sha256 BINARY(32) NOT NULL,
 manifest_sha256 BINARY(32) NOT NULL,
 definitions_blob BLOB NOT NULL,
 regions_blob BLOB NOT NULL,
 CONSTRAINT housing_room_profile_house FOREIGN KEY(house_id)
  REFERENCES housing_house_interiors(house_id) ON DELETE RESTRICT,
 CONSTRAINT housing_room_profile_shape CHECK(house_id>0 AND revision>0
  AND origin IN (1,2) AND client_build=20130510
  AND OCTET_LENGTH(zone_short_name)>0
  AND OCTET_LENGTH(definitions_blob)>0 AND OCTET_LENGTH(regions_blob)>0)
) ENGINE=InnoDB;

-- ==== [20/89] 19__020_interior_placement_reservations.sql ====
)UHV607_3";
  s += R"UHV607_4(-- Optional room-specific witness attached to a normal native item reservation.
-- Requires010/019. No seeds or runtime activation. Exterior content codecs remain
-- v1/v2; room identity is explicit here until ALL mutation/recovery paths exist.
CREATE TABLE IF NOT EXISTS housing_interior_placement_reservations (
 native_item_id INT UNSIGNED NOT NULL PRIMARY KEY,
 house_id BIGINT UNSIGNED NOT NULL,
 house_revision BIGINT UNSIGNED NOT NULL,
 profile_revision BIGINT UNSIGNED NOT NULL,
 source_zone INT UNSIGNED NOT NULL,
 source_version TINYINT UNSIGNED NOT NULL,
 source_instance INT NOT NULL,
 content_version INT UNSIGNED NOT NULL,
 content_digest BINARY(32) NOT NULL,
 CONSTRAINT housing_interior_preview_native FOREIGN KEY(native_item_id)
  REFERENCES housing_live_placement_reservations(native_item_id) ON DELETE RESTRICT,
 CONSTRAINT housing_interior_preview_profile FOREIGN KEY(house_id)
  REFERENCES housing_house_room_profiles(house_id) ON DELETE RESTRICT,
 CONSTRAINT housing_interior_preview_instance FOREIGN KEY(source_instance)
  REFERENCES instance_list(id) ON DELETE RESTRICT,
 CONSTRAINT housing_interior_preview_shape CHECK(native_item_id>0 AND native_item_id<4294967295
  AND house_id>0 AND house_revision>0 AND profile_revision>0
  AND source_zone>0 AND source_instance>0 AND source_instance<=32000 AND content_version=3)
) ENGINE=InnoDB;

-- ==== [21/89] 20__021_live_item_storage.sql ====
-- Optional estate disposition. The real custody row, native item ID, creator,
-- room scope and last pose are retained while an item is in storage.
-- Requires007/010. No content seeds or runtime enablement.
CREATE TABLE IF NOT EXISTS housing_live_item_storage (
 custody_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 revision BIGINT UNSIGNED NOT NULL,
 stowed TINYINT UNSIGNED NOT NULL,
 native_estate_id INT UNSIGNED NOT NULL,
 CONSTRAINT housing_storage_custody FOREIGN KEY(custody_id)
  REFERENCES housing_live_item_custody(custody_id) ON DELETE RESTRICT,
 CONSTRAINT housing_storage_estate FOREIGN KEY(native_estate_id)
  REFERENCES housing_native_estates(native_id) ON DELETE RESTRICT,
 CONSTRAINT housing_storage_shape CHECK(custody_id>0 AND revision>0
  AND stowed<=1 AND native_estate_id>0 AND native_estate_id<4294967295)
) ENGINE=InnoDB;
-- Historical outcomes survive inventory return, so custody is not a journal FK.
CREATE TABLE IF NOT EXISTS housing_live_storage_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 binding_blob BLOB NOT NULL,
 custody_id BIGINT UNSIGNED NOT NULL,
 before_revision BIGINT UNSIGNED NOT NULL,
 after_revision BIGINT UNSIGNED NOT NULL,
 CONSTRAINT housing_storage_receipt_shape CHECK(character_id>0 AND account_id>0
  AND custody_id>0 AND after_revision>before_revision AND OCTET_LENGTH(binding_blob)>0)
) ENGINE=InnoDB;

-- ==== [22/89] 21__022_live_item_transfers.sql ====
-- Optional immutable transfer journal. Requires010/018/019/020/021.
-- Custody and original creator remain unchanged; native placement identity is
-- replaced so historical reservations/receipts can remain byte-for-byte intact.
CREATE TABLE IF NOT EXISTS housing_live_transfer_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
 custody_id BIGINT UNSIGNED NOT NULL,
 before_native_item_id INT UNSIGNED NOT NULL,
 after_native_item_id INT UNSIGNED NOT NULL,
 target_native_estate_id INT UNSIGNED NOT NULL,
 storage_revision BIGINT UNSIGNED NOT NULL,
 CONSTRAINT housing_transfer_shape CHECK(character_id>0 AND account_id>0 AND custody_id>0
  AND before_native_item_id>0 AND before_native_item_id<4294967295
  AND after_native_item_id>0 AND after_native_item_id<4294967295
  AND before_native_item_id<>after_native_item_id
  AND target_native_estate_id>0 AND target_native_estate_id<4294967295
  AND storage_revision>0)
) ENGINE=InnoDB;

-- ==== [23/89] 22__023_crate_binding.sql ====
-- Optional non-zoned crate identity and containment. No seeds/runtime enablement.
-- Requires007/010/016. Install only after parent FK types have been checked.
-- A crate can be carried or placed; native identity and contents are independent
-- of its mutable inventory slot/custody location. No house interior instance.
CREATE TABLE IF NOT EXISTS housing_crate_instances (
 crate_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
 item_template_id INT UNSIGNED NOT NULL,
 created_by_character_id INT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL DEFAULT 1,
 packed TINYINT UNSIGNED NOT NULL DEFAULT 0,
 creation_request_key VARBINARY(96) NOT NULL UNIQUE,
 content_manifest_sha256 BINARY(32) NOT NULL,
 CONSTRAINT housing_crate_creation_parent FOREIGN KEY(creation_request_key)
  REFERENCES housing_live_item_receipts(request_key) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_instance_shape CHECK(item_template_id>0
  AND created_by_character_id>0 AND revision>0 AND packed<=1)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_crate_locations (
 crate_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 location_kind TINYINT UNSIGNED NOT NULL,
 character_id INT UNSIGNED NULL,
 slot_id INT UNSIGNED NULL,
 custody_id BIGINT UNSIGNED NULL UNIQUE,
 UNIQUE KEY housing_crate_inventory_location(character_id,slot_id),
 CONSTRAINT housing_crate_location_identity FOREIGN KEY(crate_id)
  REFERENCES housing_crate_instances(crate_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_location_custody FOREIGN KEY(custody_id)
  REFERENCES housing_live_item_custody(custody_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_location_shape CHECK(
  (location_kind=1 AND character_id IS NOT NULL AND character_id>0
   AND slot_id IS NOT NULL AND custody_id IS NULL) OR
  (location_kind=2 AND character_id IS NULL AND slot_id IS NULL
   AND custody_id IS NOT NULL AND custody_id>0))
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_crate_estates (
 crate_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 native_estate_id INT UNSIGNED NOT NULL UNIQUE,
 parent_native_estate_id INT UNSIGNED NOT NULL,
 ownership_estate_id INT UNSIGNED NOT NULL,
 definition_id INT UNSIGNED NOT NULL,
 catalog_key VARBINARY(96) NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 CONSTRAINT housing_crate_estate_identity FOREIGN KEY(crate_id)
  REFERENCES housing_crate_instances(crate_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_estate_native FOREIGN KEY(native_estate_id)
  REFERENCES housing_native_estates(native_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_estate_parent FOREIGN KEY(parent_native_estate_id)
  REFERENCES housing_native_estates(native_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_estate_owner FOREIGN KEY(ownership_estate_id)
  REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_estate_catalog FOREIGN KEY(catalog_key)
  REFERENCES housing_catalogs(catalog_key) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_estate_shape CHECK(native_estate_id>0
  AND native_estate_id<4294967295 AND parent_native_estate_id>0
  AND parent_native_estate_id<4294967295
  AND native_estate_id<>parent_native_estate_id AND ownership_estate_id>0
  AND definition_id>0 AND catalog_revision>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_crate_members (
 custody_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 crate_id BIGINT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL DEFAULT 1,
 origin_native_estate_id INT UNSIGNED NOT NULL,
 origin_house_id BIGINT UNSIGNED NULL,
 origin_pose_blob BINARY(28) NOT NULL,
 origin_stowed TINYINT UNSIGNED NOT NULL,
 CONSTRAINT housing_crate_member_custody FOREIGN KEY(custody_id)
  REFERENCES housing_live_item_custody(custody_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_member_container FOREIGN KEY(crate_id)
  REFERENCES housing_crate_estates(crate_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_member_origin FOREIGN KEY(origin_native_estate_id)
  REFERENCES housing_native_estates(native_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_member_house FOREIGN KEY(origin_house_id)
  REFERENCES housing_house_interiors(house_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_member_shape CHECK(custody_id>0 AND crate_id>0
  AND revision>0 AND origin_native_estate_id>0
  AND origin_native_estate_id<4294967295 AND origin_stowed<=1)
) ENGINE=InnoDB;
-- Services must join mint/location/native binding atomically and reject nested
-- cycles, self-containment, capacity violations and cross-scope membership.
-- No generic inventory/custody path may retire or move a crate with members.

-- ==== [24/89] 23__024_crate_storage.sql ====
-- Atomic member transfers; identity/pose/creator custody are preserved.
-- Requires023 and021. No runtime enablement or content seeds.
CREATE TABLE IF NOT EXISTS housing_crate_storage_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
)UHV607_4";
  s += R"UHV607_5( crate_id BIGINT UNSIGNED NOT NULL,
 custody_id BIGINT UNSIGNED NOT NULL,
 crate_revision BIGINT UNSIGNED NOT NULL,
 storage_revision BIGINT UNSIGNED NOT NULL,
 CONSTRAINT housing_crate_storage_identity FOREIGN KEY(crate_id)
  REFERENCES housing_crate_instances(crate_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_storage_shape CHECK(character_id>0 AND account_id>0
  AND crate_id>0 AND custody_id>0 AND crate_revision>1 AND storage_revision>0)
) ENGINE=InnoDB;

-- ==== [25/89] 24__025_crate_batches.sql ====
-- Atomic exact-set bulk packing/unpacking. Requires024. No runtime enablement.
CREATE TABLE IF NOT EXISTS housing_crate_batch_receipts (
 request_key VARBINARY(80) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
 crate_id BIGINT UNSIGNED NOT NULL,
 crate_revision BIGINT UNSIGNED NOT NULL,
 member_count INT UNSIGNED NOT NULL,
 CONSTRAINT housing_crate_batch_identity FOREIGN KEY(crate_id)
  REFERENCES housing_crate_instances(crate_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_batch_shape CHECK(character_id>0 AND account_id>0
  AND crate_id>0 AND crate_revision>1 AND member_count>0 AND member_count<=1000)
) ENGINE=InnoDB;

-- ==== [26/89] 25__026_crate_house_relocations.sql ====
-- Optional immutable per-house effects of a real parent crate Store.
-- No seeds or runtime enablement. Requires007/016/023.
CREATE TABLE IF NOT EXISTS housing_crate_house_relocations (
 request_key VARBINARY(96) NOT NULL,
 house_id BIGINT UNSIGNED NOT NULL,
 crate_id BIGINT UNSIGNED NOT NULL,
 before_revision BIGINT UNSIGNED NOT NULL,
 after_revision BIGINT UNSIGNED NOT NULL,
 before_parent_native_id INT UNSIGNED NOT NULL,
 after_parent_native_id INT UNSIGNED NOT NULL,
 interior_native_id INT UNSIGNED NOT NULL,
 interior_instance_id INT NOT NULL,
 PRIMARY KEY(request_key,house_id),
 CONSTRAINT housing_crate_house_move_parent FOREIGN KEY(request_key)
  REFERENCES housing_live_item_receipts(request_key) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_house_move_identity FOREIGN KEY(house_id)
  REFERENCES housing_house_instances(house_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_house_move_container FOREIGN KEY(crate_id)
  REFERENCES housing_crate_instances(crate_id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_house_move_shape CHECK(before_revision>0
  AND after_revision=before_revision+1 AND before_parent_native_id>0
  AND after_parent_native_id>0 AND before_parent_native_id<>after_parent_native_id
  AND interior_native_id>0 AND interior_instance_id>0 AND interior_instance_id<=32000)
) ENGINE=InnoDB;

-- ==== [27/89] 26__027_house_catalog_relocation_effects.sql ====
-- Retain v1 historical house effects; v2 carries old/new catalog provenance
-- while preserving the native interior and permanent instance identity.
ALTER TABLE housing_house_receipt_effects
 DROP CONSTRAINT IF EXISTS housing_house_effect_version,
 ADD CONSTRAINT housing_house_effect_version CHECK(effects_version IN (1,2));

-- ==== [28/89] 27__028_large_room_regions.sql ====
-- Administrative schema widening only; preserve existing bytes and revisions.
-- Room profiles may retain a bounded region bootstrap over64KiB. Exact native
-- fragmented delivery still requires acceptance before enabling a large profile.
-- No content seeds, active profile changes, or global packet policy changes.
ALTER TABLE housing_house_room_profiles MODIFY regions_blob MEDIUMBLOB NOT NULL;
ALTER TABLE housing_catalogs MODIFY regions_blob MEDIUMBLOB NOT NULL;

-- ==== [29/89] 28__029_layout_batches.sql ====
-- Immutable property-only layout outcome. Same transaction as all member writes.
-- Inventory application/recovery is a separate required integration before
-- inventory-bearing layout activation; this table alone supplies no ACK proof.
CREATE TABLE IF NOT EXISTS housing_layout_batches (
 request_key VARBINARY(96) NOT NULL,
 format_version SMALLINT UNSIGNED NOT NULL,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,
 session_key VARBINARY(96) NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
 outcome_blob MEDIUMBLOB NOT NULL,
 PRIMARY KEY (request_key)
) ENGINE=InnoDB;

-- ==== [30/89] 29__030_layout_inventory_batches.sql ====
-- Internal inventory-member batch family. Native activation additionally needs
-- committed memory application/ACK, certified-death dispatch, mixed property
-- outcomes and full coordinator checks. Do not deploy this migration alone.
CREATE TABLE IF NOT EXISTS housing_layout_inventory_batches (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 format_version SMALLINT UNSIGNED NOT NULL,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,
 session_key VARBINARY(96) NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
 outcome_blob MEDIUMBLOB NOT NULL,
 applied TINYINT UNSIGNED NOT NULL DEFAULT 0
) ENGINE=InnoDB;

-- ==== [31/89] 30__031_layout_mixed_batches.sql ====
-- Optional typed full layout journal. Requires030 plus property outcome hooks.
-- Do not activate native loads until live property/inventory application/ACK
-- and certified writer-death reconciliation consume this exact family.
CREATE TABLE IF NOT EXISTS housing_layout_mixed_batches (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 format_version SMALLINT UNSIGNED NOT NULL,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,
 session_key VARBINARY(96) NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
 outcome_blob MEDIUMBLOB NOT NULL,
 applied TINYINT UNSIGNED NOT NULL DEFAULT 0,
 CONSTRAINT housing_layout_mixed_state CHECK(format_version=1 AND applied<=1)
) ENGINE=InnoDB;

-- ==== [32/89] 31__032_upkeep_selection.sql ====
-- Optional native action2 payment-option selection. No rates/timers/content seeds.
CREATE TABLE IF NOT EXISTS housing_upkeep_selection (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 owner_kind TINYINT UNSIGNED NOT NULL,
 owner_id INT UNSIGNED NOT NULL,
 definition_id INT UNSIGNED NOT NULL,
 component_id INT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_upkeep_selection_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,
 session_key VARBINARY(96) NOT NULL,
 lease_token BINARY(32) NOT NULL,
 estate_id INT UNSIGNED NOT NULL,
 native_plot_id INT UNSIGNED NOT NULL,
 component_id INT UNSIGNED NOT NULL,
 selection_revision BIGINT UNSIGNED NOT NULL
) ENGINE=InnoDB;

-- ==== [33/89] 32__033_estate_retirement.sql ====
-- Target runtime uses MariaDB. Retain ALL old estate IDs, keys, owners and FKs.
-- One active ownership generation per plot, arbitrarily many retired generations.
ALTER TABLE housing_estates ADD COLUMN IF NOT EXISTS active TINYINT UNSIGNED NOT NULL DEFAULT 1;
ALTER TABLE housing_estates ADD COLUMN IF NOT EXISTS active_plot_id INT UNSIGNED AS (CASE WHEN active=1 THEN plot_id ELSE NULL END) STORED;
ALTER TABLE housing_estates ADD INDEX IF NOT EXISTS housing_estate_plot_history(plot_id);
ALTER TABLE housing_estates DROP INDEX IF EXISTS housing_estate_plot;
ALTER TABLE housing_estates ADD UNIQUE INDEX IF NOT EXISTS housing_estate_active_plot(active_plot_id);
-- Preserve additive/idempotent upgrades where the fresh base already has it.
SET @housing_retirement_check_sql = (SELECT IF(COUNT(*)=0,
 'ALTER TABLE housing_estates ADD CONSTRAINT housing_estate_active_flag CHECK (active<=1)',
 'SELECT 1') FROM information_schema.table_constraints
 WHERE constraint_schema=DATABASE() AND table_name='housing_estates'
 AND constraint_name='housing_estate_active_flag');
PREPARE housing_retirement_schema_stmt FROM @housing_retirement_check_sql;
EXECUTE housing_retirement_schema_stmt;
DEALLOCATE PREPARE housing_retirement_schema_stmt;
CREATE OR REPLACE ALGORITHM=MERGE VIEW housing_current_estates AS
 SELECT id,request_key,plot_id,owner_kind,owner_id,created_at FROM housing_estates WHERE active=1;
CREATE TABLE IF NOT EXISTS housing_estate_retirements (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 request_key VARBINARY(96) NOT NULL UNIQUE,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,
 session_key VARBINARY(96) NOT NULL,
 lease_token BINARY(32) NOT NULL,
 native_plot_id INT UNSIGNED NOT NULL,
 plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 CONSTRAINT housing_retirement_generation FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;

-- ==== [34/89] 33__034_crate_house_ownership_recovery.sql ====
-- Requires026 and the matching generation-aware crate reader/writer.
-- Stop housing writers and back up the ledger before this one-time ALTER.
)UHV607_5";
  s += R"UHV607_6(-- Legacy cross-plot history remains valid with both ownership IDs NULL.
-- No seeds, pricing changes or automatic lifecycle activation.
ALTER TABLE housing_crate_house_relocations
 ADD COLUMN before_ownership_estate_id INT UNSIGNED NULL,
 ADD COLUMN after_ownership_estate_id INT UNSIGNED NULL,
 DROP CONSTRAINT housing_crate_house_move_shape,
 ADD CONSTRAINT housing_crate_house_move_shape CHECK(before_revision>0
  AND after_revision=before_revision+1 AND before_parent_native_id>0
  AND after_parent_native_id>0
  AND ((before_ownership_estate_id IS NULL AND after_ownership_estate_id IS NULL
        AND before_parent_native_id<>after_parent_native_id)
    OR (before_ownership_estate_id IS NOT NULL AND after_ownership_estate_id IS NOT NULL
        AND before_ownership_estate_id>0 AND after_ownership_estate_id>0
        AND (before_parent_native_id<>after_parent_native_id
             OR before_ownership_estate_id<>after_ownership_estate_id)))
  AND interior_native_id>0 AND interior_instance_id>0 AND interior_instance_id<=32000);

-- ==== [35/89] 34__035_catalog_crate_upgrade_journal.sql ====
-- Optional administrative catalog transition journal. No content is activated.
CREATE TABLE housing_catalog_crate_upgrades (
 request_key VARBINARY(128) NOT NULL PRIMARY KEY,
 catalog_key VARBINARY(128) NOT NULL,
 from_revision BIGINT UNSIGNED NOT NULL,
 to_revision BIGINT UNSIGNED NOT NULL,
 plan_sha256 BINARY(32) NOT NULL,
 before_definitions MEDIUMBLOB NOT NULL,
 after_definitions MEDIUMBLOB NOT NULL,
 regions_sha256 BINARY(32) NOT NULL,
 bindings_blob MEDIUMBLOB NOT NULL,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 UNIQUE KEY one_catalog_transition(catalog_key,from_revision)
) ENGINE=InnoDB;

-- ==== [36/89] 35__2026_10_16_housing_placement_flags.sql ====
-- Required before a binary containing the named housing placement flag loader.
-- Historical UNK232..238 are intentionally not backfilled: their packed layout
-- is not established by the retained 2013 native reader or current item schema.
-- NULL means unknown; it must not authorize a new placement class/mode.
ALTER TABLE items
  ADD COLUMN housing_disable_rotation TINYINT UNSIGNED NULL DEFAULT NULL,
  ADD COLUMN housing_disable_free_placement TINYINT UNSIGNED NULL DEFAULT NULL,
  ADD CONSTRAINT chk_housing_disable_rotation CHECK (housing_disable_rotation IS NULL OR housing_disable_rotation IN (0,1)),
  ADD CONSTRAINT chk_housing_disable_free_placement CHECK (housing_disable_free_placement IS NULL OR housing_disable_free_placement IN (0,1));

-- ==== [37/89] 36__2026_10_16_housing_npc_item_metadata.sql ====
-- Optional, reviewed original native item-definition metadata only.
-- No automatic seeds/backfill from names, IDFile icons, filename or UNK fields.
-- An absent row is UNKNOWN, retaining the old empty/zero serializer bytes.
-- These sources do NOT authorize housing NPC placement, local entity height,
-- animated collision, services, respawn timers or pet capacity. Those classes
-- remain rejected by the existing ordinary placement/scene/content paths.
CREATE TABLE IF NOT EXISTS housing_native_npc_item_sources (
  item_id int NOT NULL,
  housepet_filename varbinary(31) NOT NULL,
  interactive_object tinyint unsigned NOT NULL,
  npc_respawn_interval int unsigned NOT NULL,
  source_sha256 binary(32) NOT NULL,
  PRIMARY KEY (item_id)
) ENGINE=InnoDB;

-- ==== [38/89] 37__2026_10_16_housing_npc_runtime.sql ====
-- Additive, unseeded reviewed actor input. Requires frozen NPC metadata schema.
-- Bits are native float32 Actor.NPCHeight, NOT the derived entity collision height.
ALTER TABLE housing_native_npc_item_sources ADD COLUMN IF NOT EXISTS actor_height_bits INT UNSIGNED NOT NULL DEFAULT 0;
-- Zero preserves metadata-only behavior and does not enable a runtime class.

-- ==== [39/89] 38__2026_10_16_housing_npc_frames.sql ====
-- Unseeded per-placement native NPC frame. Original actor origin is distinct
-- from submitted ground position and from another viewer's mutable model mode.
-- Rows retire on Return; custody/native identities and last frame remain history.
CREATE TABLE IF NOT EXISTS housing_live_npc_frames (
 custody_id BIGINT UNSIGNED NOT NULL,
 native_item_id INT UNSIGNED NOT NULL,
 pose_revision BIGINT UNSIGNED NOT NULL,
 height_bits INT UNSIGNED NOT NULL,
 origin_z_bits INT UNSIGNED NOT NULL,
 active TINYINT UNSIGNED NOT NULL DEFAULT 1,
 PRIMARY KEY(custody_id), UNIQUE KEY native_item_id(native_item_id)
) ENGINE=InnoDB;

-- ==== [40/89] 39__2026_10_16_housing_ownership_transfer.sql ====
-- Internal ownership generations; no native fields, catalog/content or tariff seeds.
CREATE TABLE IF NOT EXISTS housing_ownership_state (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 revision BIGINT UNSIGNED NOT NULL,
 owner_character_id INT UNSIGNED NOT NULL,
 CONSTRAINT housing_ownership_state_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id),
 CONSTRAINT housing_ownership_state_bounds CHECK(revision>0 AND owner_character_id>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_ownership_transfer_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,account_id INT UNSIGNED NOT NULL,
 estate_id INT UNSIGNED NOT NULL,native_plot_id INT UNSIGNED NOT NULL,
 old_owner INT UNSIGNED NOT NULL,new_owner INT UNSIGNED NOT NULL,
 ownership_revision BIGINT UNSIGNED NOT NULL,acl_revision BIGINT UNSIGNED NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,outcome_blob MEDIUMBLOB NOT NULL,
 UNIQUE KEY estate_generation(estate_id,ownership_revision),
 CONSTRAINT housing_ownership_transfer_bounds CHECK(ownership_revision>0 AND acl_revision>0 AND old_owner>0 AND new_owner>0 AND old_owner<>new_owner)
) ENGINE=InnoDB;

-- ==== [41/89] 40__2026_10_16_housing_native_plot_purchase.sql ====
-- Additive only, no historical tariffs or active policy enabled by this schema.
CREATE TABLE IF NOT EXISTS housing_native_plot_purchase_policies (
 catalog_key VARCHAR(128) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 definition_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 definitions_sha256 CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 regions_sha256 CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 policy_revision BIGINT UNSIGNED NOT NULL,
 allow_carried_copper TINYINT UNSIGNED NOT NULL DEFAULT 0,
 max_owned_plots INT UNSIGNED NOT NULL,
 enabled TINYINT UNSIGNED NOT NULL DEFAULT 0,
 review_source VARCHAR(255) NOT NULL,
 PRIMARY KEY(catalog_key,definition_id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_native_plot_purchase_receipts (
 request_key VARCHAR(96) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 character_id INT UNSIGNED NOT NULL, account_id INT UNSIGNED NOT NULL,
 estate_id INT UNSIGNED NOT NULL, native_plot_id INT UNSIGNED NOT NULL,
 inventory_epoch BIGINT UNSIGNED NOT NULL, inventory_token BINARY(32) NOT NULL,
 process_key VARCHAR(96) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL, outcome_blob MEDIUMBLOB NOT NULL,
 applied TINYINT UNSIGNED NOT NULL DEFAULT 0, reconciled TINYINT UNSIGNED NOT NULL DEFAULT 0,
 PRIMARY KEY(request_key), UNIQUE KEY estate_purchase(estate_id), KEY actor(character_id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_native_plot_purchase_pending (
 character_id INT UNSIGNED NOT NULL,account_id INT UNSIGNED NOT NULL,
 request_key VARCHAR(96) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 inventory_epoch BIGINT UNSIGNED NOT NULL,inventory_token BINARY(32) NOT NULL,
 PRIMARY KEY(character_id),UNIQUE KEY pending_request(request_key),
 CONSTRAINT housing_plot_purchase_pending_receipt FOREIGN KEY(request_key) REFERENCES housing_native_plot_purchase_receipts(request_key)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_native_plot_purchase_reconciliations (
 request_key VARCHAR(96) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 character_id INT UNSIGNED NOT NULL,inventory_epoch BIGINT UNSIGNED NOT NULL,
 inventory_token BINARY(32) NOT NULL,process_key VARCHAR(96) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 outcome_blob MEDIUMBLOB NOT NULL,PRIMARY KEY(request_key)
) ENGINE=InnoDB;

-- ==== [42/89] 41__2026_10_16_housing_native_guild_plot_purchase.sql ====
-- Explicit reviewed emulator policy only; no original tariff or funding claim.
-- Existing personal policy/receipt bytes remain unchanged. No policy is enabled.
ALTER TABLE housing_native_plot_purchase_policies
 ADD COLUMN IF NOT EXISTS allow_guild_zero_copper TINYINT UNSIGNED NOT NULL DEFAULT 0,
 ADD COLUMN IF NOT EXISTS reviewed_minimum_guild_members INT UNSIGNED NOT NULL DEFAULT 0;

-- ==== [43/89] 42__2026_10_17_housing_estate_preferences.sql ====
-- Per-ownership generation: retired/new plots do not inherit voting preferences.
CREATE TABLE IF NOT EXISTS housing_estate_preferences (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 voting_opted_out TINYINT UNSIGNED NOT NULL DEFAULT 0,
)UHV607_6";
  s += R"UHV607_7( CONSTRAINT housing_estate_preferences_owner FOREIGN KEY(estate_id) REFERENCES housing_estates(id),
 CONSTRAINT housing_estate_preferences_boolean CHECK(voting_opted_out<=1)
) ENGINE=InnoDB;

-- ==== [44/89] 43__2026_10_17_housing_house_storage.sql ====
-- Server-issued reservation intent: a stored house is not a second placed
-- child. The marker never grants custody, ACL, adoption or placement authority.
CREATE TABLE IF NOT EXISTS housing_house_storage_reservations (
 native_item_id INT UNSIGNED NOT NULL PRIMARY KEY,
 CONSTRAINT housing_house_storage_reservation FOREIGN KEY(native_item_id)
  REFERENCES housing_live_placement_reservations(native_item_id) ON DELETE RESTRICT
) ENGINE=InnoDB;

-- ==== [45/89] 44__2026_10_17_housing_house_swaps.sql ====
-- Optional property-only house replacement journal. No runtime enablement.
-- Complete immutable outcome and all custody/property mutations share one TX.
CREATE TABLE IF NOT EXISTS housing_house_swap_receipts (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 format_version INT UNSIGNED NOT NULL,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 binding_blob BLOB NOT NULL,
 outcome_blob MEDIUMBLOB NOT NULL,
 CONSTRAINT housing_house_swap_shape CHECK(format_version=1 AND character_id>0 AND account_id>0
  AND OCTET_LENGTH(binding_blob)>0 AND OCTET_LENGTH(outcome_blob)>0)
) ENGINE=InnoDB;

-- ==== [46/89] 45__housing_vault_storage.sql ====
-- Optional typed native vault storage, installed before enabling the new path.
-- Uses the SAME immutable canonical custody row and native item ID allocator;
-- no spatial placement row/world actor is created for vault items.
CREATE TABLE housing_live_vault_items (
 custody_id BIGINT UNSIGNED NOT NULL,
 native_item_id INT UNSIGNED NOT NULL,
 realm_estate_id INT UNSIGNED NOT NULL,
 house_id BIGINT UNSIGNED NULL,
 revision BIGINT UNSIGNED NOT NULL,
 PRIMARY KEY(custody_id),UNIQUE KEY(native_item_id),KEY(house_id),KEY(realm_estate_id),
 CONSTRAINT housing_vault_custody_fk FOREIGN KEY(custody_id) REFERENCES housing_live_item_custody(custody_id),
 CONSTRAINT housing_vault_native_fk FOREIGN KEY(native_item_id) REFERENCES housing_live_placement_reservations(native_item_id),
 CONSTRAINT housing_vault_revision_check CHECK(revision>0)
) ENGINE=InnoDB;
CREATE TABLE housing_live_vault_transfers (
 request_key VARBINARY(96) NOT NULL,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 binding_blob MEDIUMBLOB NOT NULL,
 custody_id BIGINT UNSIGNED NOT NULL,
 native_item_id INT UNSIGNED NOT NULL,
 native_estate_id INT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL,
 PRIMARY KEY(request_key)
) ENGINE=InnoDB;

-- ==== [47/89] 46__2026_10_17_housing_vault_partitions.sql ====
-- Additive custody-only partial transfer evidence; no policy/content seeds.
CREATE TABLE IF NOT EXISTS housing_live_vault_partitions (
 request_key VARCHAR(96) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 format_version INT UNSIGNED NOT NULL,
 outcome_blob MEDIUMBLOB NOT NULL,
 PRIMARY KEY(request_key)
) ENGINE=InnoDB;

-- ==== [48/89] 47__036_crate_vault_members.sql ====
-- Additive, unseeded typed list-only membership. Never substitutes dummy poses
-- into housing_crate_members; custody and original vault markers remain intact.
CREATE TABLE IF NOT EXISTS housing_crate_vault_members (
 custody_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 crate_id BIGINT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL,
 origin_native_estate_id INT UNSIGNED NOT NULL,
 origin_house_id BIGINT UNSIGNED NULL,
 origin_realm_estate_id INT UNSIGNED NOT NULL,
 vault_revision BIGINT UNSIGNED NOT NULL,
 source_row MEDIUMBLOB NOT NULL,
 catalog_blob BLOB NOT NULL,
 schema_descriptor TEXT NOT NULL,
 KEY(crate_id,custody_id)
) ENGINE=InnoDB;

-- ==== [49/89] 48__housing_upkeep_cycles.sql ====
-- Optional bounded upkeep charging. No contracts, prices, currency or dates seeded.
-- An administrator must supply the reviewed first billing epoch and provenance.
-- The service intentionally refuses paid plots/houses, room-scoped paid items,
-- fractional copper, alternate currencies, ambiguous partial funding and catch-up.
CREATE TABLE IF NOT EXISTS housing_upkeep_contracts (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 owner_kind TINYINT UNSIGNED NOT NULL,
 owner_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 next_due_epoch INT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL DEFAULT 1,
 review_reference VARBINARY(255) NOT NULL,
 CONSTRAINT housing_upkeep_contract_shape CHECK(estate_id>0 AND native_plot_id>0 AND native_plot_id<4294967295 AND owner_id>0 AND catalog_revision>0 AND next_due_epoch>0 AND next_due_epoch<=4294963695 AND revision>0 AND OCTET_LENGTH(review_reference)>0),
 FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_upkeep_cycles (
 estate_id INT UNSIGNED NOT NULL,
 due_epoch INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 contract_revision BIGINT UNSIGNED NOT NULL,
 escrow_before BIGINT NOT NULL,
 escrow_after BIGINT NOT NULL,
 charged_copper BIGINT NOT NULL,
 stowed_count INT UNSIGNED NOT NULL,
 PRIMARY KEY(estate_id,due_epoch),
 CONSTRAINT housing_upkeep_cycle_conservation CHECK(escrow_before>=0 AND escrow_after>=0 AND charged_copper>=0 AND escrow_before=escrow_after+charged_copper)
) ENGINE=InnoDB;
-- Immutable per-cycle witnesses survive Return and ownership retirement.
CREATE TABLE IF NOT EXISTS housing_upkeep_cycle_items (
 estate_id INT UNSIGNED NOT NULL,
 due_epoch INT UNSIGNED NOT NULL,
 custody_id BIGINT UNSIGNED NOT NULL,
 native_item_id INT UNSIGNED NOT NULL,
 creator_character_id INT UNSIGNED NOT NULL,
 component_id INT UNSIGNED NOT NULL,
 hourly_copper BIGINT NOT NULL,
 charged_copper BIGINT NOT NULL,
 storage_before BIGINT UNSIGNED NOT NULL,
 storage_after BIGINT UNSIGNED NOT NULL,
 source_row MEDIUMBLOB NOT NULL,
 PRIMARY KEY(estate_id,due_epoch,custody_id),
 FOREIGN KEY(estate_id,due_epoch) REFERENCES housing_upkeep_cycles(estate_id,due_epoch) ON DELETE RESTRICT,
 CONSTRAINT housing_upkeep_item_shape CHECK(custody_id>0 AND native_item_id>0 AND creator_character_id>0 AND hourly_copper>0 AND charged_copper>=0 AND (charged_copper=hourly_copper OR charged_copper=0) AND storage_after>=storage_before)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_upkeep_item_state (
 custody_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 estate_id INT UNSIGNED NOT NULL,
 native_item_id INT UNSIGNED NOT NULL,
 expired_since INT UNSIGNED NOT NULL,
 last_due_epoch INT UNSIGNED NOT NULL,
 CONSTRAINT housing_upkeep_item_state_shape CHECK(custody_id>0 AND estate_id>0 AND native_item_id>0 AND last_due_epoch>0)
) ENGINE=InnoDB;

-- ==== [50/89] 49__housing_upkeep_full_property.sql ====
-- Requires housing_upkeep_cycles.sql; no enrollment, tariff, date or wallet seeds.
CREATE TABLE IF NOT EXISTS housing_upkeep_property_state (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 expired_since INT UNSIGNED NOT NULL,
 last_due_epoch INT UNSIGNED NOT NULL,
 CHECK(estate_id>0 AND native_plot_id>0 AND native_plot_id<4294967295 AND last_due_epoch>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_upkeep_property_cycles (
 estate_id INT UNSIGNED NOT NULL,
 due_epoch INT UNSIGNED NOT NULL,
 component_id INT UNSIGNED NOT NULL,
 hourly_copper BIGINT NOT NULL,
 charged_copper BIGINT NOT NULL,
 expired_before INT UNSIGNED NOT NULL,
 expired_after INT UNSIGNED NOT NULL,
 PRIMARY KEY(estate_id,due_epoch),
 FOREIGN KEY(estate_id,due_epoch) REFERENCES housing_upkeep_cycles(estate_id,due_epoch) ON DELETE RESTRICT,
 CHECK(hourly_copper>=0 AND charged_copper>=0 AND (charged_copper=0 OR charged_copper=hourly_copper))
) ENGINE=InnoDB;
-- Additional immutable billing witnesses do not confer placement/entry rights.
-- Existing real placement journals continue to own raw item/geometry authority.
CREATE TABLE IF NOT EXISTS housing_upkeep_cycle_scopes (
 estate_id INT UNSIGNED NOT NULL,
 due_epoch INT UNSIGNED NOT NULL,
 custody_id BIGINT UNSIGNED NOT NULL,
 subject_kind TINYINT UNSIGNED NOT NULL,
 native_estate_id INT UNSIGNED NOT NULL,
 house_id BIGINT UNSIGNED NOT NULL,
 profile_revision BIGINT UNSIGNED NOT NULL,
 proof_blob MEDIUMBLOB NOT NULL,
 PRIMARY KEY(estate_id,due_epoch,custody_id),
 FOREIGN KEY(estate_id,due_epoch,custody_id) REFERENCES housing_upkeep_cycle_items(estate_id,due_epoch,custody_id) ON DELETE RESTRICT,
 CHECK(subject_kind BETWEEN 1 AND 3 AND native_estate_id>0 AND OCTET_LENGTH(proof_blob)>0)
) ENGINE=InnoDB;
-- Unpaid assessments above are HISTORY, not proof of a debt or an arrears rule.
-- No row is installed. Current-cycle-only recovery requires an explicit review;
-- unresolved original recovery/arrears semantics otherwise defer unchanged.
CREATE TABLE IF NOT EXISTS housing_upkeep_reactivation_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
)UHV607_7";
  s += R"UHV607_8( native_plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 mode TINYINT UNSIGNED NOT NULL,
 review_reference VARBINARY(255) NOT NULL,
 CHECK(estate_id>0 AND native_plot_id>0 AND native_plot_id<4294967295 AND catalog_revision>0 AND mode=1 AND OCTET_LENGTH(review_reference)>0)
) ENGINE=InnoDB;

-- ==== [51/89] 50__2026_10_18_housing_upkeep_rounding.sql ====
-- Optional explicit compatibility rounding, not recovered original phase.
-- Integral daily tariffs keep existing behavior without any policy row.
-- No existing property is enrolled and no price or wallet policy is seeded.
CREATE TABLE IF NOT EXISTS housing_upkeep_rounding_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 mode TINYINT UNSIGNED NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_upkeep_rounding_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_upkeep_rounding_shape CHECK(native_plot_id>0 AND native_plot_id<4294967295 AND catalog_revision>0 AND mode=1 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;

-- Mode1: first assessment one hour after purchase; copper-only tariffs;
-- reviewed UTC fractional-copper phase. No alternate currency or arrears policy.
-- Existing independent purchase authorization must also admit the same catalog.
CREATE TABLE IF NOT EXISTS housing_upkeep_enrollment_policy (
 catalog_key VARBINARY(96) NOT NULL,
 definition_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 definitions_sha256 CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 regions_sha256 CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 mode TINYINT UNSIGNED NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 PRIMARY KEY(catalog_key,definition_id),
 CONSTRAINT housing_upkeep_enrollment_shape CHECK(definition_id>0 AND catalog_revision>0 AND mode=1 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;

-- Original 2010 housing guide specifies 90 days since login for personal plots.
-- This initial disposition supports ONLY empty properties with zero escrow.
-- Occupied property/crates, vaults and refunds are deferred, never discarded.
CREATE TABLE IF NOT EXISTS housing_inactivity_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 inactive_seconds INT UNSIGNED NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_inactivity_policy_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_inactivity_policy_shape CHECK(native_plot_id>0 AND native_plot_id<4294967295 AND catalog_revision>0 AND inactive_seconds=7776000 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_inactivity_retirements (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 plot_id INT UNSIGNED NOT NULL,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 last_login INT UNSIGNED NOT NULL,
 retired_epoch INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_inactivity_receipt_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_inactivity_receipt_shape CHECK(native_plot_id>0 AND plot_id>0 AND character_id>0 AND account_id>0 AND last_login>0 AND retired_epoch>=last_login AND retired_epoch-last_login>=7776000 AND catalog_revision>0 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;

-- ==== [52/89] 51__2026_10_18_housing_escrow_bulk_controls.sql ====
-- Explicit compatibility policy: carried-only day/week funding and Withdraw All.
-- Native May 2013 requests contain no funding account. This is not a claim of
-- recovered Live server debit selection. No policy is enabled by installing SQL.
CREATE TABLE IF NOT EXISTS housing_escrow_bulk_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 mode TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT '1 carried-only normalized copper; never bank/shared-bank/cursor',
 enabled TINYINT UNSIGNED NOT NULL DEFAULT 0,
 review_reference VARCHAR(96) NOT NULL
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_escrow_bulk_death_reconciliations (
 request_key VARCHAR(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 inventory_epoch BIGINT UNSIGNED NOT NULL,
 inventory_token BINARY(32) NOT NULL,
 process_key VARCHAR(96) NOT NULL,
 outcome_blob MEDIUMBLOB NOT NULL,
 reconciled_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB;

-- Optional future-purchase opt-in. Existing fee review rows remain rent-only.
-- Absence of this column is supported by the enrollment reader as false.
ALTER TABLE IF EXISTS housing_upkeep_enrollment_policy
 ADD COLUMN IF NOT EXISTS allow_bulk_carried_copper TINYINT UNSIGNED NOT NULL DEFAULT 0;

-- ==== [53/89] 52__2026_10_18_housing_witnessed_upkeep_catchup.sql ====
-- No catch-up review or retrospective checkpoint is seeded. Known unchanged
-- on-time state is required before any historical assessment is authorized.
CREATE TABLE IF NOT EXISTS housing_upkeep_catchup_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 owner_kind TINYINT UNSIGNED NOT NULL,
 owner_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 definitions_sha256 CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 regions_sha256 CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 max_overdue_hours INT UNSIGNED NOT NULL,
 enabled TINYINT UNSIGNED NOT NULL DEFAULT 0,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_catchup_policy_shape CHECK(estate_id>0 AND native_plot_id>0 AND native_plot_id<4294967295 AND owner_kind IN(1,3) AND owner_id>0 AND catalog_revision>0 AND max_overdue_hours BETWEEN 1 AND 2160 AND enabled IN(0,1) AND CHAR_LENGTH(review_reference)>0),
 FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_upkeep_catchup_checkpoints (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 next_due_epoch INT UNSIGNED NOT NULL,
 anchor_due_epoch INT UNSIGNED NOT NULL,
 observed_at_epoch INT UNSIGNED NOT NULL,
 contract_revision BIGINT UNSIGNED NOT NULL,
 escrow_copper BIGINT UNSIGNED NOT NULL,
 obligations_sha256 BINARY(32) NOT NULL,
 policy_sha256 BINARY(32) NOT NULL,
 CONSTRAINT housing_catchup_checkpoint_shape CHECK(anchor_due_epoch>0 AND next_due_epoch>=anchor_due_epoch AND observed_at_epoch>0 AND observed_at_epoch<anchor_due_epoch AND contract_revision>0 AND escrow_copper<=9223372036854775807),
 FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_upkeep_catchup_audits (
 estate_id INT UNSIGNED NOT NULL,
 due_epoch INT UNSIGNED NOT NULL,
 anchor_due_epoch INT UNSIGNED NOT NULL,
 observed_at_epoch INT UNSIGNED NOT NULL,
 processed_at_epoch INT UNSIGNED NOT NULL,
 before_sha256 BINARY(32) NOT NULL,
 after_sha256 BINARY(32) NOT NULL,
 policy_sha256 BINARY(32) NOT NULL,
 PRIMARY KEY(estate_id,due_epoch),
 FOREIGN KEY(estate_id,due_epoch) REFERENCES housing_upkeep_cycles(estate_id,due_epoch) ON DELETE RESTRICT
) ENGINE=InnoDB;
-- Scope the immutable funding-history scan to one generation. The original
-- escrow receipt migration had no estate index; this adds no policy or data.
ALTER TABLE IF EXISTS housing_live_escrow_receipts
 ADD INDEX IF NOT EXISTS housing_escrow_estate_history (estate_id);

-- Optional future-purchase enrollment only. Apply after upkeep rounding/enrollment.
-- Existing review rows default to zero; no existing estate, catch-up policy or
-- checkpoint is enabled or synthesized by this migration. Values 1..2160 opt in
-- only successful subsequent purchases under the exact reviewed catalogue.
ALTER TABLE housing_upkeep_enrollment_policy
 ADD COLUMN IF NOT EXISTS max_catchup_hours INT UNSIGNED NOT NULL DEFAULT 0;
ALTER TABLE housing_upkeep_enrollment_policy
 ADD CONSTRAINT IF NOT EXISTS housing_enrollment_catchup_shape CHECK(max_catchup_hours BETWEEN 0 AND 2160);

-- ==== [54/89] 53__2026_10_18_housing_paid_guild_plot_purchase.sql ====
-- Additive opt-in. No current policy or property is changed by this migration.
-- Requires native personal/guild plot purchase and upkeep enrollment schemas.
-- Paid guild plots use the current authorized guild leader's carried coin only;
-- retain exact catalogue/hash review, action27, member minimum and profile journal.
ALTER TABLE housing_native_plot_purchase_policies
 ADD COLUMN IF NOT EXISTS allow_guild_carried_copper TINYINT UNSIGNED NOT NULL DEFAULT 0;

-- ==== [55/89] 54__2026_10_18_housing_crate_creation_origins.sql ====
-- Separate immutable live-client and server-owned offline creation provenance.
)UHV607_8";
  s += R"UHV607_9(-- Never insert a synthetic Client receipt to satisfy an offline creation FK.
CREATE TABLE IF NOT EXISTS housing_crate_creation_origins (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 kind TINYINT UNSIGNED NOT NULL,
 live_request_key VARBINARY(96) NULL UNIQUE,
 offline_estate_id INT UNSIGNED NULL UNIQUE,
 CONSTRAINT housing_crate_origin_live FOREIGN KEY(live_request_key) REFERENCES housing_live_item_receipts(request_key) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_origin_offline FOREIGN KEY(offline_estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_crate_origin_shape CHECK((kind=1 AND live_request_key IS NOT NULL AND live_request_key=request_key AND offline_estate_id IS NULL) OR (kind=2 AND live_request_key IS NULL AND offline_estate_id IS NOT NULL AND request_key=CONCAT('offline-inactivity:',offline_estate_id)))
) ENGINE=InnoDB;
INSERT IGNORE INTO housing_crate_creation_origins(request_key,kind,live_request_key,offline_estate_id)
 SELECT c.creation_request_key,1,c.creation_request_key,NULL FROM housing_crate_instances c JOIN housing_live_item_receipts r ON r.request_key=c.creation_request_key;
ALTER TABLE housing_crate_instances DROP FOREIGN KEY IF EXISTS housing_crate_creation_parent;
ALTER TABLE housing_crate_instances DROP FOREIGN KEY IF EXISTS housing_crate_creation_origin;
ALTER TABLE housing_crate_instances ADD CONSTRAINT housing_crate_creation_origin FOREIGN KEY(creation_request_key) REFERENCES housing_crate_creation_origins(request_key) ON DELETE RESTRICT;

-- ==== [56/89] 55__2026_10_18_housing_offline_property_delivery.sql ====
-- Explicit opt-in extension of the 90-day personal-property inactivity review.
-- Mode1 is an emulator compatibility policy: free ordinary saved-inventory slot,
-- and unused escrow credited as carried copper without denomination conversion.
-- This does not claim recovery of Live's offline wallet-selection rules.
-- No automatic activation; populated/loose/vault/foreign items defer safely.
CREATE TABLE IF NOT EXISTS housing_inactivity_delivery_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 mode TINYINT UNSIGNED NOT NULL,
 crate_manifest_sha256 BINARY(32) NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_inactivity_delivery_policy_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_inactivity_delivery_policy_shape CHECK(native_plot_id>0 AND native_plot_id<4294967295 AND catalog_revision>0 AND mode=1 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_inactivity_deliveries (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 crate_id BIGINT UNSIGNED NULL,
 source_custody_id BIGINT UNSIGNED NULL,
 destination_slot INT UNSIGNED NULL,
 refund_copper BIGINT UNSIGNED NOT NULL,
 currency_before BINARY(64) NOT NULL,
 currency_after BINARY(64) NOT NULL,
 root_before MEDIUMBLOB NOT NULL,
 root_after MEDIUMBLOB NOT NULL,
 cargo_blob MEDIUMBLOB NOT NULL,
 cargo_sha256 BINARY(32) NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_inactivity_delivery_receipt FOREIGN KEY(estate_id) REFERENCES housing_inactivity_retirements(estate_id) ON DELETE RESTRICT,
 CONSTRAINT housing_inactivity_delivery_shape CHECK(character_id>0 AND CHAR_LENGTH(review_reference)>0 AND ((crate_id IS NULL AND source_custody_id IS NULL AND destination_slot IS NULL AND OCTET_LENGTH(root_before)=0 AND OCTET_LENGTH(root_after)=0) OR (crate_id IS NOT NULL AND source_custody_id IS NOT NULL AND destination_slot IS NOT NULL AND crate_id>0 AND source_custody_id>0 AND destination_slot BETWEEN 23 AND 30 AND OCTET_LENGTH(root_before)>0 AND OCTET_LENGTH(root_after)>0)))
) ENGINE=InnoDB;

-- ==== [57/89] 56__2026_10_18_housing_offline_property_packing.sql ====
-- Optional extension of existing reviewed offline personal-property delivery.
-- Only an existing small moving crate; no generated container or policy seeds.
-- Mode1 packs supported loose yard items (including one furnished house),
-- preserving the original payloads/poses and origin stowed flags in one TX.
CREATE TABLE IF NOT EXISTS housing_inactivity_packing_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 mode TINYINT UNSIGNED NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_inactivity_packing_policy_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_inactivity_packing_policy_shape CHECK(native_plot_id>0 AND native_plot_id<4294967295 AND catalog_revision>0 AND mode=1 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_inactivity_packings (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 crate_id BIGINT UNSIGNED NOT NULL,
 member_count INT UNSIGNED NOT NULL,
 before_allocation BLOB NOT NULL,
 after_allocation BLOB NOT NULL,
 before_blob MEDIUMBLOB NOT NULL,
 after_blob MEDIUMBLOB NOT NULL,
 before_sha256 BINARY(32) NOT NULL,
 after_sha256 BINARY(32) NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_inactivity_packing_receipt FOREIGN KEY(estate_id) REFERENCES housing_inactivity_deliveries(estate_id) ON DELETE RESTRICT,
 CONSTRAINT housing_inactivity_packing_shape CHECK(crate_id>0 AND member_count BETWEEN 1 AND 1000 AND OCTET_LENGTH(before_allocation)>0 AND OCTET_LENGTH(after_allocation)>0 AND OCTET_LENGTH(before_blob)>0 AND OCTET_LENGTH(after_blob)>0 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;

-- ==== [58/89] 57__2026_10_18_housing_offline_crate_creation.sql ====
-- Prerequisites: offline_property_delivery and offline_property_packing.
-- Source kind1 retains all existing pickup/refund semantics. Kind2 is a newly
-- allocated carried crate, without fabricated placed custody or Client lease.
ALTER TABLE housing_inactivity_deliveries ADD COLUMN IF NOT EXISTS source_kind TINYINT UNSIGNED NOT NULL DEFAULT 1;
ALTER TABLE housing_inactivity_deliveries DROP CONSTRAINT IF EXISTS housing_inactivity_delivery_shape;
ALTER TABLE housing_inactivity_deliveries ADD CONSTRAINT housing_inactivity_delivery_shape CHECK (
 character_id>0 AND CHAR_LENGTH(review_reference)>0 AND (
 (source_kind=1 AND ((crate_id IS NULL AND source_custody_id IS NULL AND destination_slot IS NULL AND OCTET_LENGTH(root_before)=0 AND OCTET_LENGTH(root_after)=0) OR (crate_id IS NOT NULL AND source_custody_id IS NOT NULL AND destination_slot IS NOT NULL AND crate_id>0 AND source_custody_id>0 AND destination_slot BETWEEN 23 AND 30 AND OCTET_LENGTH(root_before)>0 AND OCTET_LENGTH(root_after)>0))) OR
 (source_kind=2 AND crate_id IS NOT NULL AND crate_id>0 AND source_custody_id IS NULL AND destination_slot IS NOT NULL AND destination_slot BETWEEN 23 AND 30 AND OCTET_LENGTH(root_before)=0 AND OCTET_LENGTH(root_after)>0))
);
CREATE TABLE IF NOT EXISTS housing_inactivity_crate_creation_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 mode TINYINT UNSIGNED NOT NULL,
 crate_manifest_sha256 BINARY(32) NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_inactivity_creation_policy_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_inactivity_creation_policy_shape CHECK(native_plot_id>0 AND native_plot_id<4294967295 AND catalog_revision>0 AND mode=1 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_inactivity_crate_creations (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 crate_id BIGINT UNSIGNED NOT NULL UNIQUE,
 native_estate_id INT UNSIGNED NOT NULL UNIQUE,
 inventory_row BLOB NOT NULL,
 initial_allocation BLOB NOT NULL,
 delivered_allocation BLOB NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_inactivity_created_delivery FOREIGN KEY(estate_id) REFERENCES housing_inactivity_deliveries(estate_id) ON DELETE RESTRICT,
 CONSTRAINT housing_inactivity_created_crate FOREIGN KEY(crate_id) REFERENCES housing_crate_instances(crate_id) ON DELETE RESTRICT,
 CONSTRAINT housing_inactivity_created_native FOREIGN KEY(native_estate_id) REFERENCES housing_native_estates(native_id) ON DELETE RESTRICT,
 CONSTRAINT housing_inactivity_created_shape CHECK(crate_id>0 AND native_estate_id>0 AND OCTET_LENGTH(inventory_row)>0 AND OCTET_LENGTH(initial_allocation)>0 AND OCTET_LENGTH(delivered_allocation)>0 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;

-- ==== [59/89] 58__2026_10_18_housing_guild_inactivity_returns.sql ====
-- Opt-in RoF2 guild inactivity disposition. Apply AFTER the personal offline
-- delivery, packing, crate creation and typed creation-origin migrations.
-- Original client text specifies 30 days without any guild-member login.
-- Current-roster activity, explicit current-leader recipient, one reviewed
)UHV607_9";
  s += R"UHV607_10(-- small crate, and carried-copper refund are compatibility policies. No seed.
-- Recipient identity is checked/locked by the retirement service. No FK to
-- legacy character_data: normal upstream character saves use DELETE-like REPLACE.
CREATE TABLE IF NOT EXISTS housing_guild_inactivity_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 definitions_sha256 BINARY(32) NOT NULL,
 regions_sha256 BINARY(32) NOT NULL,
 recipient_character_id INT UNSIGNED NOT NULL,
 inactive_seconds INT UNSIGNED NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_guild_inactive_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_guild_inactive_shape CHECK(native_plot_id>0 AND native_plot_id<4294967295 AND catalog_revision>0 AND recipient_character_id>0 AND inactive_seconds=2592000 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_guild_inactivity_retirements (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 guild_id INT UNSIGNED NOT NULL,
 native_plot_id INT UNSIGNED NOT NULL,
 plot_id INT UNSIGNED NOT NULL,
 character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 last_login INT UNSIGNED NOT NULL,
 retired_epoch INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_guild_inactive_receipt_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_guild_inactive_receipt_shape CHECK(guild_id>0 AND native_plot_id>0 AND plot_id>0 AND character_id>0 AND account_id>0 AND last_login>0 AND retired_epoch>=last_login AND retired_epoch-last_login>=2592000 AND catalog_revision>0 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;
-- LIKE preserves the already-installed byte-level receipt shape and checks;
-- foreign keys are deliberately rebound to the guild disposition receipt.
CREATE TABLE IF NOT EXISTS housing_guild_inactivity_deliveries LIKE housing_inactivity_deliveries;
CREATE TABLE IF NOT EXISTS housing_guild_inactivity_packings LIKE housing_inactivity_packings;
CREATE TABLE IF NOT EXISTS housing_guild_inactivity_crate_creations LIKE housing_inactivity_crate_creations;
ALTER TABLE housing_guild_inactivity_deliveries DROP FOREIGN KEY IF EXISTS housing_guild_delivery_receipt;
ALTER TABLE housing_guild_inactivity_deliveries ADD CONSTRAINT housing_guild_delivery_receipt FOREIGN KEY(estate_id) REFERENCES housing_guild_inactivity_retirements(estate_id) ON DELETE RESTRICT;
ALTER TABLE housing_guild_inactivity_packings DROP FOREIGN KEY IF EXISTS housing_guild_packing_receipt;
ALTER TABLE housing_guild_inactivity_packings ADD CONSTRAINT housing_guild_packing_receipt FOREIGN KEY(estate_id) REFERENCES housing_guild_inactivity_retirements(estate_id) ON DELETE RESTRICT;
ALTER TABLE housing_guild_inactivity_crate_creations DROP FOREIGN KEY IF EXISTS housing_guild_creation_receipt;
ALTER TABLE housing_guild_inactivity_crate_creations ADD CONSTRAINT housing_guild_creation_receipt FOREIGN KEY(estate_id) REFERENCES housing_guild_inactivity_retirements(estate_id) ON DELETE RESTRICT;
ALTER TABLE housing_crate_creation_origins ADD COLUMN IF NOT EXISTS offline_character_id INT UNSIGNED NULL;
ALTER TABLE housing_crate_creation_origins DROP CONSTRAINT IF EXISTS housing_crate_origin_shape;
ALTER TABLE housing_crate_creation_origins ADD CONSTRAINT housing_crate_origin_shape CHECK(
 (kind=1 AND live_request_key IS NOT NULL AND live_request_key=request_key AND offline_estate_id IS NULL AND offline_character_id IS NULL)
 OR (kind=2 AND live_request_key IS NULL AND offline_estate_id IS NOT NULL AND offline_character_id IS NULL AND request_key=CONCAT('offline-inactivity:',offline_estate_id))
 OR (kind=3 AND live_request_key IS NULL AND offline_estate_id IS NOT NULL AND offline_character_id IS NOT NULL AND offline_character_id>0 AND request_key=CONCAT('offline-guild-inactivity:',offline_estate_id))
);

-- ==== [60/89] 59__2026_10_21_housing_character_save_compatibility.sql ====
-- Keep opt-in guild recipient policies compatible with the upstream character
-- save path, which uses REPLACE and therefore transiently deletes the old row.
-- Drop ONLY the exact incompatible recipient FK; preserve every policy/receipt.
-- Current guild/leader/recipient/account/deleted_at checks remain in RetireGuild.
-- No change to upstream character save code or its other constraints.
-- Stop concurrent schema writers. ALTER TABLE commits implicitly; this procedure
-- performs every check before its single DDL operation and is idempotent.
DELIMITER //
DROP PROCEDURE IF EXISTS housing_character_save_compatibility_20261021//
CREATE PROCEDURE housing_character_save_compatibility_20261021()
BEGIN
 DECLARE found_count INT DEFAULT 0;
 DECLARE exact_count INT DEFAULT 0;
 SELECT COUNT(*) INTO found_count FROM information_schema.tables
 WHERE table_schema=DATABASE() AND table_name='housing_guild_inactivity_policy' AND engine='InnoDB';
 IF found_count<>1 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Character-save compatibility requires installed InnoDB guild policy';
 END IF;
 SELECT COUNT(*) INTO found_count FROM information_schema.columns
 WHERE table_schema=DATABASE() AND table_name='housing_guild_inactivity_policy'
 AND column_name='recipient_character_id' AND data_type='int'
 AND column_type LIKE '%unsigned' AND is_nullable='NO';
 IF found_count<>1 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Guild recipient policy column differs; nothing changed';
 END IF;
 SELECT COUNT(*) INTO found_count FROM information_schema.table_constraints
 WHERE constraint_schema=DATABASE() AND table_name='housing_guild_inactivity_policy'
 AND constraint_name='housing_guild_inactive_recipient';
 IF found_count<>0 THEN
  SELECT COUNT(*) INTO exact_count FROM information_schema.key_column_usage k
  JOIN information_schema.referential_constraints r
   ON r.constraint_schema=k.constraint_schema AND r.table_name=k.table_name
   AND r.constraint_name=k.constraint_name
  WHERE k.constraint_schema=DATABASE() AND k.table_name='housing_guild_inactivity_policy'
   AND k.constraint_name='housing_guild_inactive_recipient'
   AND k.column_name='recipient_character_id' AND k.ordinal_position=1
   AND k.referenced_table_schema=DATABASE() AND k.referenced_table_name='character_data'
   AND k.referenced_column_name='id' AND r.delete_rule='RESTRICT' AND r.update_rule='RESTRICT';
  IF found_count<>1 OR exact_count<>1 OR
   (SELECT COUNT(*) FROM information_schema.key_column_usage WHERE constraint_schema=DATABASE()
    AND table_name='housing_guild_inactivity_policy' AND constraint_name='housing_guild_inactive_recipient')<>1 THEN
   SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Recipient FK differs from exact supported constraint; nothing changed';
  END IF;
 END IF;
 SELECT COUNT(*) INTO exact_count FROM information_schema.key_column_usage
 WHERE constraint_schema=DATABASE() AND table_name='housing_guild_inactivity_policy'
 AND column_name='recipient_character_id' AND referenced_table_name IS NOT NULL
 AND constraint_name<>'housing_guild_inactive_recipient';
 IF exact_count<>0 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Unexpected recipient FK remains; nothing changed';
 END IF;
 IF found_count=1 THEN
  ALTER TABLE housing_guild_inactivity_policy DROP FOREIGN KEY housing_guild_inactive_recipient;
 END IF;
END//
CALL housing_character_save_compatibility_20261021()//
DROP PROCEDURE housing_character_save_compatibility_20261021//
DELIMITER ;

-- ==== [61/89] 60__2026_10_18_housing_offline_direct_returns.sql ====
-- Optional server-owned direct item returns. No rows or authority enabled here.
-- No FK to deleted custody: immutable before/after witness outlives disposition.
CREATE TABLE IF NOT EXISTS housing_offline_return_items (
 estate_id INT UNSIGNED NOT NULL,
 custody_id BIGINT UNSIGNED NOT NULL,
 owner_character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 destination_slot INT UNSIGNED NOT NULL,
 source_kind TINYINT UNSIGNED NOT NULL COMMENT '1 non-placeable vault; 2 ordinary static furniture; 3 existing empty exterior crate',
 native_item_id INT UNSIGNED NOT NULL,
 house_id BIGINT UNSIGNED NULL,
 crate_id BIGINT UNSIGNED NULL,
 allocation_before MEDIUMBLOB NULL,
 allocation_after MEDIUMBLOB NULL,
 row_before MEDIUMBLOB NOT NULL,
 row_after MEDIUMBLOB NOT NULL,
 state_before MEDIUMBLOB NOT NULL,
 before_sha256 BINARY(32) NOT NULL,
 after_sha256 BINARY(32) NOT NULL,
 state_sha256 BINARY(32) NOT NULL,
 returned_epoch BIGINT UNSIGNED NOT NULL,
 PRIMARY KEY(estate_id,custody_id),
 KEY housing_offline_return_recipient(owner_character_id),
)UHV607_10";
  s += R"UHV607_11( CONSTRAINT housing_offline_return_shape CHECK(estate_id>0 AND custody_id>0 AND owner_character_id>0 AND account_id>0 AND destination_slot BETWEEN 23 AND 30 AND source_kind IN(1,2,3) AND native_item_id>0 AND native_item_id<4294967295 AND (house_id IS NULL OR house_id>0) AND ((source_kind=3 AND crate_id IS NOT NULL AND crate_id>0 AND allocation_before IS NOT NULL AND allocation_after IS NOT NULL AND OCTET_LENGTH(allocation_before)>0 AND OCTET_LENGTH(allocation_after)>0 AND house_id IS NULL) OR (source_kind IN(1,2) AND crate_id IS NULL AND allocation_before IS NULL AND allocation_after IS NULL)) AND OCTET_LENGTH(row_before)>0 AND OCTET_LENGTH(row_after)>0 AND OCTET_LENGTH(state_before)>0),
 CONSTRAINT housing_offline_return_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;

-- ==== [62/89] 61__2026_10_18_housing_return_settlement.sql ====
-- Optional immutable conservation receipts for reviewed atomic offline returns.
-- No existing return is certified, and no guild is deleted by this migration.
-- Child witnesses are inserted first inside the caller transaction; the sealed
-- parent manifest is written LAST. Child rows alone never authorize dissolution.
CREATE TABLE IF NOT EXISTS housing_return_settlement_items (
 estate_id INT UNSIGNED NOT NULL,
 custody_id BIGINT UNSIGNED NOT NULL,
 route TINYINT UNSIGNED NOT NULL,
 recipient_character_id INT UNSIGNED NOT NULL,
 recipient_account_id INT UNSIGNED NOT NULL,
 destination_slot INT UNSIGNED NOT NULL DEFAULT 0,
 crate_id BIGINT UNSIGNED NOT NULL DEFAULT 0,
 house_id BIGINT UNSIGNED NOT NULL DEFAULT 0,
 source_blob MEDIUMBLOB NOT NULL,
 source_sha256 BINARY(32) NOT NULL,
 delivery_blob MEDIUMBLOB NOT NULL,
 delivery_sha256 BINARY(32) NOT NULL,
 PRIMARY KEY(estate_id,custody_id),
 CONSTRAINT housing_return_item_shape CHECK(custody_id>0 AND recipient_character_id>0 AND recipient_account_id>0 AND route IN(1,2,3)),
 FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_return_settlement_crates (
 estate_id INT UNSIGNED NOT NULL,
 crate_id BIGINT UNSIGNED NOT NULL,
 recipient_character_id INT UNSIGNED NOT NULL,
 recipient_account_id INT UNSIGNED NOT NULL,
 identity_blob MEDIUMBLOB NOT NULL,
 identity_sha256 BINARY(32) NOT NULL,
 PRIMARY KEY(estate_id,crate_id),
 CONSTRAINT housing_return_crate_shape CHECK(crate_id>0 AND recipient_character_id>0 AND recipient_account_id>0),
 FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_return_settlements (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 owner_kind TINYINT UNSIGNED NOT NULL,
 owner_id INT UNSIGNED NOT NULL,
 catalog_key VARBINARY(96) NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 escrow_copper BIGINT UNSIGNED NOT NULL,
 refund_recipient_character_id INT UNSIGNED NOT NULL,
 refund_recipient_account_id INT UNSIGNED NOT NULL,
 source_count INT UNSIGNED NOT NULL,
 crate_count INT UNSIGNED NOT NULL,
 manifest_sha256 BINARY(32) NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 CONSTRAINT housing_return_settlement_shape CHECK(estate_id>0 AND native_plot_id>0 AND owner_kind IN(1,3) AND owner_id>0 AND catalog_revision>0 AND source_count<=10000 AND crate_count<=1000 AND CHAR_LENGTH(review_reference)>0),
 FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT
) ENGINE=InnoDB;

-- ==== [63/89] 62__2026_10_18_housing_mixed_return_batches.sql ====
-- Apply after guild inactivity returns, direct returns and return settlement.
-- Explicit, generation/catalogue-bound all-recipient disposition. No seed.
CREATE TABLE IF NOT EXISTS housing_offline_return_batch_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 definitions_sha256 BINARY(32) NOT NULL,
 regions_sha256 BINARY(32) NOT NULL,
 crate_manifest_sha256 BINARY(32) NOT NULL,
 max_recipients INT UNSIGNED NOT NULL,
 max_crates INT UNSIGNED NOT NULL,
 items_per_crate INT UNSIGNED NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_return_batch_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_return_batch_shape CHECK(native_plot_id>0 AND native_plot_id<4294967295 AND catalog_revision>0 AND max_recipients BETWEEN 1 AND 32 AND max_crates BETWEEN 1 AND 32 AND items_per_crate BETWEEN 1 AND 1000 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_offline_return_finance (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 recipient_character_id INT UNSIGNED NOT NULL,
 recipient_account_id INT UNSIGNED NOT NULL,
 refund_copper BIGINT UNSIGNED NOT NULL,
 currency_before BINARY(64) NOT NULL,
 currency_after BINARY(64) NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_return_finance_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_return_finance_shape CHECK(recipient_character_id>0 AND recipient_account_id>0 AND CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;
-- Multiple immutable recipient/ordinal origins may share one retired estate.
-- Keep an estate index supporting the existing FK before removing uniqueness.
ALTER TABLE housing_crate_creation_origins ADD INDEX IF NOT EXISTS housing_crate_origin_estate(offline_estate_id);
ALTER TABLE housing_crate_creation_origins DROP INDEX IF EXISTS offline_estate_id;
ALTER TABLE housing_crate_creation_origins ADD COLUMN IF NOT EXISTS offline_return_ordinal INT UNSIGNED NULL;
ALTER TABLE housing_crate_creation_origins DROP CONSTRAINT IF EXISTS housing_crate_origin_shape;
ALTER TABLE housing_crate_creation_origins ADD CONSTRAINT housing_crate_origin_shape CHECK(
 (kind=1 AND live_request_key IS NOT NULL AND live_request_key=request_key AND offline_estate_id IS NULL AND offline_character_id IS NULL AND offline_return_ordinal IS NULL)
 OR (kind=2 AND live_request_key IS NULL AND offline_estate_id IS NOT NULL AND offline_character_id IS NULL AND offline_return_ordinal IS NULL AND request_key=CONCAT('offline-inactivity:',offline_estate_id))
 OR (kind=3 AND live_request_key IS NULL AND offline_estate_id IS NOT NULL AND offline_character_id IS NOT NULL AND offline_character_id>0 AND offline_return_ordinal IS NULL AND request_key=CONCAT('offline-guild-inactivity:',offline_estate_id))
 OR (kind=4 AND live_request_key IS NULL AND offline_estate_id IS NOT NULL AND offline_character_id IS NOT NULL AND offline_character_id>0 AND offline_return_ordinal IS NOT NULL AND offline_return_ordinal BETWEEN 1 AND 32 AND request_key=CONCAT('offline-return:',offline_estate_id,':',offline_character_id,':',offline_return_ordinal))
);

-- ==== [64/89] 63__037_return_parcels.sql ====
-- Optional native parcel overflow for reviewed atomic retirement batches.
-- No recipient, policy or historical retirement is activated by installation.
-- Sidecars survive native parcel deletion: a claimed ID can never fall through
-- to template-only parcel retrieval. All source bytes remain authoritative.
CREATE TABLE IF NOT EXISTS housing_return_parcels (
 parcel_id INT UNSIGNED NOT NULL PRIMARY KEY,
 estate_id INT UNSIGNED NOT NULL,
 owner_kind TINYINT UNSIGNED NOT NULL,
 estate_owner_id INT UNSIGNED NOT NULL,
 owner_character_id INT UNSIGNED NOT NULL,
 account_id INT UNSIGNED NOT NULL,
 source_custody_id BIGINT UNSIGNED NULL,
 crate_id BIGINT UNSIGNED NULL,
 generated TINYINT UNSIGNED NOT NULL DEFAULT 0,
 native_slot INT UNSIGNED NOT NULL,
 native_quantity INT UNSIGNED NOT NULL,
 sent_epoch BIGINT UNSIGNED NOT NULL,
 schema_descriptor VARBINARY(768) NOT NULL,
 row_blob MEDIUMBLOB NOT NULL,
 row_sha256 BINARY(32) NOT NULL,
 source_state MEDIUMBLOB NOT NULL,
 state_sha256 BINARY(32) NOT NULL,
 claim_key VARBINARY(96) NULL UNIQUE,
 claim_slot INT UNSIGNED NULL,
 claim_row MEDIUMBLOB NULL,
 claim_sha256 BINARY(32) NULL,
 lease_epoch BIGINT UNSIGNED NULL,
 session_key VARBINARY(96) NULL,
 lease_token BINARY(32) NULL,
 claimed_epoch BIGINT UNSIGNED NULL,
 UNIQUE KEY housing_return_parcel_source(estate_id,source_custody_id),
 KEY housing_return_parcel_recipient(owner_character_id),
 CONSTRAINT housing_return_parcel_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_return_parcel_crate FOREIGN KEY(crate_id) REFERENCES housing_crate_instances(crate_id) ON DELETE RESTRICT,
)UHV607_11";
  s += R"UHV607_12( CONSTRAINT housing_return_parcel_shape CHECK(parcel_id>0 AND estate_id>0 AND owner_kind IN(1,3) AND estate_owner_id>0 AND owner_character_id>0 AND account_id>0 AND native_slot>0 AND native_quantity>0 AND sent_epoch>0 AND generated<=1 AND ((generated=0 AND source_custody_id IS NOT NULL AND source_custody_id>0) OR (generated=1 AND source_custody_id IS NULL AND crate_id IS NOT NULL AND crate_id>0)) AND OCTET_LENGTH(row_blob)>0 AND OCTET_LENGTH(source_state)>0 AND ((claim_key IS NULL AND claim_slot IS NULL AND claim_row IS NULL AND claim_sha256 IS NULL AND lease_epoch IS NULL AND session_key IS NULL AND lease_token IS NULL AND claimed_epoch IS NULL) OR (claim_key IS NOT NULL AND OCTET_LENGTH(claim_key)>0 AND claim_slot BETWEEN 23 AND 30 AND claim_row IS NOT NULL AND OCTET_LENGTH(claim_row)>0 AND claim_sha256 IS NOT NULL AND lease_epoch>0 AND session_key IS NOT NULL AND OCTET_LENGTH(session_key)>0 AND lease_token IS NOT NULL AND claimed_epoch>0)))
) ENGINE=InnoDB;
ALTER TABLE housing_crate_locations ADD COLUMN IF NOT EXISTS parcel_id INT UNSIGNED NULL;
ALTER TABLE housing_crate_locations ADD UNIQUE INDEX IF NOT EXISTS housing_crate_parcel_location(parcel_id);
ALTER TABLE housing_crate_locations DROP CONSTRAINT IF EXISTS housing_crate_location_shape;
ALTER TABLE housing_crate_locations ADD CONSTRAINT housing_crate_location_shape CHECK(
 (location_kind=1 AND character_id IS NOT NULL AND character_id>0 AND slot_id IS NOT NULL AND custody_id IS NULL AND parcel_id IS NULL) OR
 (location_kind=2 AND character_id IS NULL AND slot_id IS NULL AND custody_id IS NOT NULL AND custody_id>0 AND parcel_id IS NULL) OR
 (location_kind=3 AND character_id IS NULL AND slot_id IS NULL AND custody_id IS NULL AND parcel_id IS NOT NULL AND parcel_id>0));
ALTER TABLE housing_offline_return_batch_policy ADD COLUMN IF NOT EXISTS allow_parcel_overflow TINYINT UNSIGNED NOT NULL DEFAULT 0;
-- Extend the route set without changing existing immutable route encodings.
ALTER TABLE housing_return_settlement_items DROP CONSTRAINT IF EXISTS housing_return_item_shape;
ALTER TABLE housing_return_settlement_items ADD CONSTRAINT housing_return_item_shape CHECK(custody_id>0 AND recipient_character_id>0 AND recipient_account_id>0 AND route IN(1,2,3,4));
-- The sidecar is a durable tombstone; references must outlive native deletion.
SET @housing_parcel_fk_sql = (SELECT IF(COUNT(*)=0,
 'ALTER TABLE housing_crate_locations ADD CONSTRAINT housing_crate_location_parcel FOREIGN KEY(parcel_id) REFERENCES housing_return_parcels(parcel_id) ON DELETE RESTRICT',
 'SELECT 1') FROM information_schema.table_constraints
 WHERE constraint_schema=DATABASE() AND table_name='housing_crate_locations'
 AND constraint_name='housing_crate_location_parcel');
PREPARE housing_parcel_fk_stmt FROM @housing_parcel_fk_sql;
EXECUTE housing_parcel_fk_stmt;
DEALLOCATE PREPARE housing_parcel_fk_stmt;

-- ==== [65/89] 64__housing_occupied_refund_review_policy.sql ====
-- UNSEEDED SERVER REVIEW POLICY. This is not an asserted RoF2 wallet rule.
-- Whole escrow -> carried copper only, without denomination normalization.
-- Native funded Move Out remains rejected absent exact generation/catalog policy.
CREATE TABLE IF NOT EXISTS housing_occupied_refund_policy (
 estate_id INT UNSIGNED NOT NULL PRIMARY KEY,
 native_plot_id INT UNSIGNED NOT NULL,
 catalog_revision BIGINT UNSIGNED NOT NULL,
 destination_mode TINYINT UNSIGNED NOT NULL,
 enabled TINYINT UNSIGNED NOT NULL DEFAULT 0,
 review_reference VARCHAR(255) NOT NULL,
 CONSTRAINT housing_refund_review_estate FOREIGN KEY(estate_id) REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_refund_review_mode CHECK(destination_mode=1),
 CONSTRAINT housing_refund_review_enabled CHECK(enabled IN (0,1)),
 CONSTRAINT housing_refund_review_reference CHECK(CHAR_LENGTH(review_reference)>0)
) ENGINE=InnoDB;
-- Deliberately no INSERT, default economy, scheduler, fee or 90-day disposition.

-- Separate immutable proof; receipt.applied remains 0 after certified-death load.
CREATE TABLE IF NOT EXISTS housing_occupied_refund_death_reconciliations (
 request_key VARBINARY(96) NOT NULL PRIMARY KEY,
 character_id INT UNSIGNED NOT NULL,
 inventory_epoch BIGINT UNSIGNED NOT NULL,
 inventory_token BINARY(32) NOT NULL,
 process_key VARBINARY(96) NOT NULL,
 outcome_blob MEDIUMBLOB NOT NULL,
 reconciled_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 CONSTRAINT housing_refund_death_receipt FOREIGN KEY(request_key) REFERENCES housing_live_escrow_receipts(request_key) ON DELETE RESTRICT
) ENGINE=InnoDB;

-- ==== [66/89] 65__2026_10_19_housing_catalog_pricing_upgrade.sql ====
-- Offline, economic-only catalog changes. No automatic debit or old rent reset.
CREATE TABLE IF NOT EXISTS housing_catalog_pricing_upgrades (
 catalog_key VARBINARY(96) NOT NULL,
 from_revision BIGINT UNSIGNED NOT NULL,
 to_revision BIGINT UNSIGNED NOT NULL,
 before_definitions MEDIUMBLOB NOT NULL,
 after_definitions MEDIUMBLOB NOT NULL,
 review_reference VARCHAR(255) NOT NULL,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 PRIMARY KEY(catalog_key,from_revision),
 CHECK(from_revision>0 AND to_revision=from_revision+1)
) ENGINE=InnoDB;

-- ==== [67/89] 66__039_house_capacity_policies.sql ====
-- Optional capacity-only room policy history. Requires019. No content seeds.
-- Immutable room profile bytes/revisions and historical furniture tags remain
-- untouched. Each effective policy pins its exact base and predecessor hashes.
-- Apply through the checked maintenance API with world/all zones stopped.
CREATE TABLE IF NOT EXISTS housing_house_capacity_policies (
 house_id BIGINT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL,
 base_revision BIGINT UNSIGNED NOT NULL,
 base_manifest_sha256 BINARY(32) NOT NULL,
 base_definitions_sha256 BINARY(32) NOT NULL,
 base_regions_sha256 BINARY(32) NOT NULL,
 previous_sha256 BINARY(32) NOT NULL,
 source_reference VARBINARY(1024) NOT NULL,
 source_sha256 BINARY(32) NOT NULL,
 definitions_blob BLOB NOT NULL,
 policy_sha256 BINARY(32) NOT NULL,
 PRIMARY KEY(house_id,revision),
 CONSTRAINT housing_capacity_base FOREIGN KEY(house_id)
  REFERENCES housing_house_room_profiles(house_id) ON DELETE RESTRICT,
 CONSTRAINT housing_capacity_shape CHECK(house_id>0 AND revision>0
  AND base_revision>0 AND OCTET_LENGTH(source_reference)>0
  AND OCTET_LENGTH(definitions_blob)>0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_house_capacity_heads (
 house_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 revision BIGINT UNSIGNED NOT NULL,
 CONSTRAINT housing_capacity_head FOREIGN KEY(house_id,revision)
  REFERENCES housing_house_capacity_policies(house_id,revision) ON DELETE RESTRICT,
 CONSTRAINT housing_capacity_head_shape CHECK(house_id>0 AND revision>0)
) ENGINE=InnoDB;

-- Exact immutable template/base grants cover future legacy-profile allocations.
-- Registration is maintenance-only; only newly inserted EMPTY room profiles
-- may consume a grant in their existing allocation transaction.
CREATE TABLE IF NOT EXISTS housing_house_capacity_templates (
 item_template_id INT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL,
 base_revision BIGINT UNSIGNED NOT NULL,
 base_manifest_sha256 BINARY(32) NOT NULL,
 base_definitions_sha256 BINARY(32) NOT NULL,
 base_regions_sha256 BINARY(32) NOT NULL,
 source_reference VARBINARY(1024) NOT NULL,
 source_sha256 BINARY(32) NOT NULL,
 definitions_blob BLOB NOT NULL,
 policy_sha256 BINARY(32) NOT NULL,
 PRIMARY KEY(item_template_id,base_manifest_sha256,revision),
 CONSTRAINT housing_capacity_template_shape CHECK(item_template_id>0
  AND revision>0 AND base_revision>0 AND OCTET_LENGTH(source_reference)>0
  AND OCTET_LENGTH(definitions_blob)>0)
) ENGINE=InnoDB;

-- ==== [68/89] 67__2026_10_21_housing_evolving_custody.sql ====
-- UID locator only: deliberately no FK to REPLACE-written character/evolving rows.
-- All item/progress changes share the existing fenced housing transaction.
CREATE TABLE IF NOT EXISTS housing_evolving_item_locations (
 evolving_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 location_kind TINYINT UNSIGNED NOT NULL,
 character_id INT UNSIGNED NOT NULL,
 item_id INT UNSIGNED NOT NULL,
 slot_id INT UNSIGNED NOT NULL,
 inventory_guid BIGINT UNSIGNED NOT NULL,
 component TINYINT UNSIGNED NOT NULL,
 custody_id BIGINT UNSIGNED NOT NULL,
 path TINYINT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL,
 KEY inventory_location(character_id,slot_id,component),
 KEY custody_location(custody_id,path,component)
) ENGINE=InnoDB;

-- ==== [69/89] 68__2026_10_21_housing_guild_portal_alignment.sql ====
-- Persistent housing-only guild hall portal alignment. Legacy basic guildhall
-- guild_portal-* quest buckets are deliberately untouched. Apply after016.
CREATE TABLE IF NOT EXISTS housing_guild_portal_alignments (
 house_id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
 estate_id INT UNSIGNED NOT NULL,
 guild_id INT UNSIGNED NOT NULL,
 zone_id INT UNSIGNED NOT NULL,
 instance_id INT NOT NULL,
 stone_item_id INT UNSIGNED NOT NULL,
)UHV607_12";
  s += R"UHV607_13( expires_epoch BIGINT UNSIGNED NOT NULL,
 revision BIGINT UNSIGNED NOT NULL,
 CONSTRAINT housing_portal_house_fk FOREIGN KEY (house_id)
  REFERENCES housing_house_instances(house_id) ON DELETE RESTRICT,
 CONSTRAINT housing_portal_estate_fk FOREIGN KEY (estate_id)
  REFERENCES housing_estates(id) ON DELETE RESTRICT,
 CONSTRAINT housing_portal_identity CHECK(estate_id>0 AND guild_id>0 AND zone_id>0
  AND instance_id>0 AND instance_id<=32000 AND expires_epoch>0 AND revision>0),
 CONSTRAINT housing_portal_destination CHECK(stone_item_id IN
  (10092,10094,64191,76000,76001,76002,76003,76004,76005,76006,76007,
   76009,76010,76011,76012,76070,88735,88736,88738,88739,88740))
) ENGINE=InnoDB;

-- ==== [70/89] 69__2026_10_21_housing_runtime_activation.sql ====
-- Empty until the installer explicitly enrolls this configured database.
-- This authorizes reviewed reconstructed Origin2 content, not fixture funding.
CREATE TABLE IF NOT EXISTS housing_runtime_activation (
 id TINYINT UNSIGNED NOT NULL PRIMARY KEY,
 database_name VARCHAR(64) NOT NULL,
 client_build INT UNSIGNED NOT NULL,
 policy_revision INT UNSIGNED NOT NULL,
 allow_reconstructed_content TINYINT UNSIGNED NOT NULL DEFAULT 0,
 review_reference VARCHAR(192) NOT NULL
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS housing_content_installations (
 catalog_key VARCHAR(128) CHARACTER SET ascii COLLATE ascii_bin NOT NULL PRIMARY KEY,
 source_sha256 CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 neighborhood_id INT UNSIGNED NOT NULL
) ENGINE=InnoDB;

-- ==== [71/89] 70__trophy_benefits.sql ====
-- Explicit server-reviewed binding only. NO original benefit/tier/cost seeds.
-- Native definitions come from tributes + tribute_levels; neither table in
-- current PEQ has the missing original trophy definitions. Importing invented
-- values as historical content is not part of this patch.
CREATE TABLE IF NOT EXISTS housing_trophy_benefit_sources (
 benefit_id INT UNSIGNED PRIMARY KEY,
 placed_item_id INT UNSIGNED NOT NULL,
 source_sha256 CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 source_description VARCHAR(255) NOT NULL,
 UNIQUE KEY one_benefit_per_trophy (placed_item_id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_trophy_benefit_state (
 character_id INT UNSIGNED PRIMARY KEY,
 enabled TINYINT UNSIGNED NOT NULL DEFAULT 0,
 revision BIGINT UNSIGNED NOT NULL DEFAULT 1,
 CHECK (enabled IN (0,1)), CHECK (revision > 0)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_trophy_benefit_selections (
 character_id INT UNSIGNED NOT NULL,
 slot TINYINT UNSIGNED NOT NULL,
 benefit_id INT UNSIGNED NOT NULL,
 tier TINYINT UNSIGNED NOT NULL,
 PRIMARY KEY (character_id,slot),
 UNIQUE KEY distinct_benefit (character_id,benefit_id),
 CHECK (slot < 10), CHECK (tier < 10)
) ENGINE=InnoDB;

-- ==== [72/89] 71__guild_trophies.sql ====
-- Mechanisms only: no original trophy definitions, tier assignments or policy seeds.
ALTER TABLE guild_members ADD COLUMN IF NOT EXISTS trophy_enable TINYINT UNSIGNED NOT NULL DEFAULT 0;
CREATE TABLE IF NOT EXISTS housing_guild_trophy_state (
 guild_id INT UNSIGNED PRIMARY KEY,enabled TINYINT UNSIGNED NOT NULL DEFAULT 0,
 revision BIGINT UNSIGNED NOT NULL DEFAULT 1,remaining_ms INT UNSIGNED NOT NULL DEFAULT 0,
 paid_until_ms BIGINT UNSIGNED NOT NULL DEFAULT 0,
 selection_hash CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT '',
 CHECK(enabled IN(0,1))
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_guild_trophy_selections (
 guild_id INT UNSIGNED NOT NULL,slot TINYINT UNSIGNED NOT NULL,benefit_id INT UNSIGNED NOT NULL,
 tier TINYINT UNSIGNED NOT NULL,custody_id BIGINT UNSIGNED NOT NULL,house_id BIGINT UNSIGNED NOT NULL,
 current_host_estate_id INT UNSIGNED NOT NULL,
 source_digest CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 PRIMARY KEY(guild_id,slot),UNIQUE KEY(guild_id,benefit_id),CHECK(slot<4),CHECK(tier<10)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_guild_trophy_billing_policy (
 singleton TINYINT UNSIGNED PRIMARY KEY,period_ms INT UNSIGNED NOT NULL,policy INT UNSIGNED NOT NULL,
 source_sha256 CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,source_description VARCHAR(255) NOT NULL,
 CHECK(singleton=1),CHECK(period_ms=600000),CHECK(policy=1)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS housing_guild_trophy_favor_charges (
 guild_id INT UNSIGNED NOT NULL,state_revision BIGINT UNSIGNED NOT NULL,
 favor_before INT UNSIGNED NOT NULL,favor_after INT UNSIGNED NOT NULL,cost INT UNSIGNED NOT NULL,
 period_ms INT UNSIGNED NOT NULL,paid_until_ms BIGINT UNSIGNED NOT NULL,
 selection_hash CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 PRIMARY KEY(guild_id,state_revision),CHECK(favor_before>=favor_after),CHECK(cost=favor_before-favor_after)
) ENGINE=InnoDB;

-- ==== [73/89] 72__trophy_billing.sql ====
-- Original help fixes duration at 600000ms. NO policy, cost or definition seeds.
-- Explicit policy1 is documented server behavior, not a recovered Live enum.
CREATE TABLE IF NOT EXISTS housing_trophy_billing_policy (
 scope VARCHAR(16) CHARACTER SET ascii COLLATE ascii_bin PRIMARY KEY,
 period_ms INT UNSIGNED NOT NULL,
 policy INT UNSIGNED NOT NULL,
 source_sha256 CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 source_description VARCHAR(255) NOT NULL,
 CHECK(scope='personal'), CHECK(period_ms=600000), CHECK(policy=1)
) ENGINE=InnoDB;
ALTER TABLE housing_trophy_benefit_state ADD COLUMN IF NOT EXISTS remaining_ms INT UNSIGNED NOT NULL DEFAULT 0;
ALTER TABLE housing_trophy_benefit_state ADD COLUMN IF NOT EXISTS paid_until_ms BIGINT UNSIGNED NOT NULL DEFAULT 0;
ALTER TABLE housing_trophy_benefit_state ADD COLUMN IF NOT EXISTS selection_hash CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL DEFAULT '';
CREATE TABLE IF NOT EXISTS housing_trophy_favor_charges (
 character_id INT UNSIGNED NOT NULL,
 state_revision BIGINT UNSIGNED NOT NULL,
 lease_epoch BIGINT UNSIGNED NOT NULL,
 session_key VARBINARY(96) NOT NULL,
 favor_before INT UNSIGNED NOT NULL,
 favor_after INT UNSIGNED NOT NULL,
 cost INT UNSIGNED NOT NULL,
 period_ms INT UNSIGNED NOT NULL,
 paid_until_ms BIGINT UNSIGNED NOT NULL,
 selection_hash CHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
 PRIMARY KEY(character_id,state_revision),
 CHECK(favor_before>=favor_after), CHECK(cost=favor_before-favor_after)
) ENGINE=InnoDB;

-- ==== [74/89] 73__trophy_supported_catalogue.sql ====
-- Evidence-supported reconstructed trophy profile. NOT an authenticated May2013 catalogue.
-- Unknown costs/levels are excluded, including all unverified tradeskill benefit minimum levels.
-- Apply to a reviewed server only; refuses existing keys rather than replacing data.
START TRANSACTION;
INSERT IGNORE INTO tributes(id,`unknown`,name,descr,isguild) VALUES (216,1,'Trophy of the Giant','documented later cost/level/effect; reconstructed stat association',0);
INSERT INTO tribute_levels(tribute_id,level,cost,item_id) VALUES (216,95,75,68736);
INSERT INTO housing_trophy_benefit_sources(benefit_id,placed_item_id,source_sha256,source_description) VALUES (216,68730,'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1','Compatibility20261018: published effects/costs, reconstructed bindings; not authenticated2013');
INSERT IGNORE INTO tributes(id,`unknown`,name,descr,isguild) VALUES (213,1,'Trophy of the Landing','documented later cost/level/effect; reconstructed stat association',0);
INSERT INTO tribute_levels(tribute_id,level,cost,item_id) VALUES (213,95,250,68733);
INSERT INTO housing_trophy_benefit_sources(benefit_id,placed_item_id,source_sha256,source_description) VALUES (213,68727,'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1','Compatibility20261018: published effects/costs, reconstructed bindings; not authenticated2013');
INSERT IGNORE INTO tributes(id,`unknown`,name,descr,isguild) VALUES (111,1,'Trophy of Hardened Steel','documented later cost/level/effect; reconstructed stat association',1);
INSERT INTO tribute_levels(tribute_id,level,cost,item_id) VALUES (111,90,225,66571);
INSERT INTO housing_trophy_benefit_sources(benefit_id,placed_item_id,source_sha256,source_description) VALUES (111,66750,'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1','Compatibility20261018: published effects/costs, reconstructed bindings; not authenticated2013');
INSERT INTO housing_trophy_billing_policy(scope,period_ms,policy,source_sha256,source_description) VALUES ('personal',600000,1,'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1','Reviewed ten-minute cycle; existing emulator paid-time policy');
INSERT INTO housing_guild_trophy_billing_policy(singleton,period_ms,policy,source_sha256,source_description) VALUES (1,600000,1,'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1','Reviewed ten-minute cycle; existing emulator paid-time policy');
COMMIT;

-- ==== [75/89] 74__trophy_verified_catalogue_correction_20261020.sql ====
)UHV607_13";
  s += R"UHV607_14(-- Withdraw ONLY the exact ten level1 tradeskill benefit seeds from 2026-10-18.
-- Run with world/zone processes stopped and no other database writers.
-- Requires the housing trophy migrations and ordinary tribute schema to exist.
-- Refuses custom/partial rows and ANY affected selection; never clears selections,
-- paid time, favor, charge history, physical inventory, placements or evolution.
-- Already-absent complete seed triplets are accepted (idempotent reapplication).
DELIMITER //
DROP PROCEDURE IF EXISTS housing_withdraw_unverified_trophy_levels_20261020//
CREATE PROCEDURE housing_withdraw_unverified_trophy_levels_20261020()
BEGIN
 DECLARE found_rows INT DEFAULT 0;
 DECLARE exact_rows INT DEFAULT 0;
 DECLARE references_found INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
 START TRANSACTION;
 SELECT COUNT(*) INTO found_rows FROM information_schema.tables
 WHERE table_schema=DATABASE() AND engine='InnoDB' AND table_name IN
 ('tributes','tribute_levels','housing_trophy_benefit_sources',
 'housing_trophy_benefit_selections','housing_guild_trophy_selections',
 'character_tribute','guild_tributes');
 IF found_rows<>7 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy correction requires all seven reference tables using InnoDB';
 END IF;
 -- Benefit 313: Denmother's Rolling Pin.
 SET found_rows=0; SET exact_rows=0;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=313 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=313 AND `unknown`=1 AND BINARY name=BINARY 'Denmother''s Rolling Pin' AND BINARY descr=BINARY 'documented effect/zero-cost; reconstructed benefit binding; explicit level1 server policy' AND isguild=0;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=313 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=313 AND level=1 AND cost=0 AND item_id=57724;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=313 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=313 AND placed_item_id=95014 AND BINARY source_sha256=BINARY 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1' AND BINARY source_description=BINARY 'Compatibility20261018: published effects/costs, reconstructed bindings; explicit level1 policy';
 SET exact_rows=exact_rows+references_found;
 IF found_rows<>0 AND (found_rows<>3 OR exact_rows<>3) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy 313 differs from original seed or is partially present; no changes made';
 END IF;
 -- Benefit 320: Brewmaster's Mug.
 SET found_rows=0; SET exact_rows=0;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=320 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=320 AND `unknown`=1 AND BINARY name=BINARY 'Brewmaster''s Mug' AND BINARY descr=BINARY 'documented effect/zero-cost; reconstructed benefit binding; explicit level1 server policy' AND isguild=0;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=320 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=320 AND level=1 AND cost=0 AND item_id=57731;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=320 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=320 AND placed_item_id=95021 AND BINARY source_sha256=BINARY 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1' AND BINARY source_description=BINARY 'Compatibility20261018: published effects/costs, reconstructed bindings; explicit level1 policy';
 SET exact_rows=exact_rows+references_found;
 IF found_rows<>0 AND (found_rows<>3 OR exact_rows<>3) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy 320 differs from original seed or is partially present; no changes made';
 END IF;
 -- Benefit 327: Fletcher's Arrow.
 SET found_rows=0; SET exact_rows=0;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=327 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=327 AND `unknown`=1 AND BINARY name=BINARY 'Fletcher''s Arrow' AND BINARY descr=BINARY 'documented effect/zero-cost; reconstructed benefit binding; explicit level1 server policy' AND isguild=0;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=327 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=327 AND level=1 AND cost=0 AND item_id=57738;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=327 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=327 AND placed_item_id=95028 AND BINARY source_sha256=BINARY 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1' AND BINARY source_description=BINARY 'Compatibility20261018: published effects/costs, reconstructed bindings; explicit level1 policy';
 SET exact_rows=exact_rows+references_found;
 IF found_rows<>0 AND (found_rows<>3 OR exact_rows<>3) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy 327 differs from original seed or is partially present; no changes made';
 END IF;
 -- Benefit 334: Intricate Jewelers Glass.
 SET found_rows=0; SET exact_rows=0;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=334 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=334 AND `unknown`=1 AND BINARY name=BINARY 'Intricate Jewelers Glass' AND BINARY descr=BINARY 'documented effect/zero-cost; reconstructed benefit binding; explicit level1 server policy' AND isguild=0;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=334 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=334 AND level=1 AND cost=0 AND item_id=57745;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=334 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=334 AND placed_item_id=95035 AND BINARY source_sha256=BINARY 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1' AND BINARY source_description=BINARY 'Compatibility20261018: published effects/costs, reconstructed bindings; explicit level1 policy';
 SET exact_rows=exact_rows+references_found;
 IF found_rows<>0 AND (found_rows<>3 OR exact_rows<>3) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy 334 differs from original seed or is partially present; no changes made';
)UHV607_14";
  s += R"UHV607_15( END IF;
 -- Benefit 341: Peerless Pestle.
 SET found_rows=0; SET exact_rows=0;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=341 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=341 AND `unknown`=1 AND BINARY name=BINARY 'Peerless Pestle' AND BINARY descr=BINARY 'documented effect/zero-cost; reconstructed benefit binding; explicit level1 server policy' AND isguild=0;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=341 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=341 AND level=1 AND cost=0 AND item_id=57752;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=341 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=341 AND placed_item_id=95042 AND BINARY source_sha256=BINARY 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1' AND BINARY source_description=BINARY 'Compatibility20261018: published effects/costs, reconstructed bindings; explicit level1 policy';
 SET exact_rows=exact_rows+references_found;
 IF found_rows<>0 AND (found_rows<>3 OR exact_rows<>3) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy 341 differs from original seed or is partially present; no changes made';
 END IF;
 -- Benefit 348: Clay Flinger's Loop.
 SET found_rows=0; SET exact_rows=0;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=348 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=348 AND `unknown`=1 AND BINARY name=BINARY 'Clay Flinger''s Loop' AND BINARY descr=BINARY 'documented effect/zero-cost; reconstructed benefit binding; explicit level1 server policy' AND isguild=0;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=348 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=348 AND level=1 AND cost=0 AND item_id=57759;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=348 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=348 AND placed_item_id=95049 AND BINARY source_sha256=BINARY 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1' AND BINARY source_description=BINARY 'Compatibility20261018: published effects/costs, reconstructed bindings; explicit level1 policy';
 SET exact_rows=exact_rows+references_found;
 IF found_rows<>0 AND (found_rows<>3 OR exact_rows<>3) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy 348 differs from original seed or is partially present; no changes made';
 END IF;
 -- Benefit 355: Blacksmith's Adamantine Hammer.
 SET found_rows=0; SET exact_rows=0;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=355 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=355 AND `unknown`=1 AND BINARY name=BINARY 'Blacksmith''s Adamantine Hammer' AND BINARY descr=BINARY 'documented effect/zero-cost; reconstructed benefit binding; explicit level1 server policy' AND isguild=0;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=355 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=355 AND level=1 AND cost=0 AND item_id=57766;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=355 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=355 AND placed_item_id=95056 AND BINARY source_sha256=BINARY 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1' AND BINARY source_description=BINARY 'Compatibility20261018: published effects/costs, reconstructed bindings; explicit level1 policy';
 SET exact_rows=exact_rows+references_found;
 IF found_rows<>0 AND (found_rows<>3 OR exact_rows<>3) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy 355 differs from original seed or is partially present; no changes made';
 END IF;
 -- Benefit 362: Ethereal Quill.
 SET found_rows=0; SET exact_rows=0;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=362 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=362 AND `unknown`=1 AND BINARY name=BINARY 'Ethereal Quill' AND BINARY descr=BINARY 'documented effect/zero-cost; reconstructed benefit binding; explicit level1 server policy' AND isguild=0;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=362 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=362 AND level=1 AND cost=0 AND item_id=57773;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=362 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=362 AND placed_item_id=95063 AND BINARY source_sha256=BINARY 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1' AND BINARY source_description=BINARY 'Compatibility20261018: published effects/costs, reconstructed bindings; explicit level1 policy';
 SET exact_rows=exact_rows+references_found;
 IF found_rows<>0 AND (found_rows<>3 OR exact_rows<>3) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy 362 differs from original seed or is partially present; no changes made';
 END IF;
 -- Benefit 369: Mystical Bolt.
 SET found_rows=0; SET exact_rows=0;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=369 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=369 AND `unknown`=1 AND BINARY name=BINARY 'Mystical Bolt' AND BINARY descr=BINARY 'documented effect/zero-cost; reconstructed benefit binding; explicit level1 server policy' AND isguild=0;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=369 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=369 AND level=1 AND cost=0 AND item_id=57780;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=369 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
)UHV607_15";
  s += R"UHV607_16( SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=369 AND placed_item_id=95070 AND BINARY source_sha256=BINARY 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1' AND BINARY source_description=BINARY 'Compatibility20261018: published effects/costs, reconstructed bindings; explicit level1 policy';
 SET exact_rows=exact_rows+references_found;
 IF found_rows<>0 AND (found_rows<>3 OR exact_rows<>3) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy 369 differs from original seed or is partially present; no changes made';
 END IF;
 -- Benefit 376: Hovering Contraption.
 SET found_rows=0; SET exact_rows=0;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=376 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tributes WHERE id=376 AND `unknown`=1 AND BINARY name=BINARY 'Hovering Contraption' AND BINARY descr=BINARY 'documented effect/zero-cost; reconstructed benefit binding; explicit level1 server policy' AND isguild=0;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=376 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM tribute_levels WHERE tribute_id=376 AND level=1 AND cost=0 AND item_id=57787;
 SET exact_rows=exact_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=376 FOR UPDATE;
 IF references_found>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Duplicate trophy seed rows; no changes made'; END IF;
 SET found_rows=found_rows+references_found;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_sources WHERE benefit_id=376 AND placed_item_id=95077 AND BINARY source_sha256=BINARY 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1' AND BINARY source_description=BINARY 'Compatibility20261018: published effects/costs, reconstructed bindings; explicit level1 policy';
 SET exact_rows=exact_rows+references_found;
 IF found_rows<>0 AND (found_rows<>3 OR exact_rows<>3) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Trophy 376 differs from original seed or is partially present; no changes made';
 END IF;
 SELECT COUNT(*) INTO references_found FROM housing_trophy_benefit_selections WHERE benefit_id IN (313,320,327,334,341,348,355,362,369,376) FOR UPDATE;
 IF references_found<>0 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Affected trophy selection exists in housing_trophy_benefit_selections; stop and review';
 END IF;
 SELECT COUNT(*) INTO references_found FROM housing_guild_trophy_selections WHERE benefit_id IN (313,320,327,334,341,348,355,362,369,376) FOR UPDATE;
 IF references_found<>0 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Affected trophy selection exists in housing_guild_trophy_selections; stop and review';
 END IF;
 SELECT COUNT(*) INTO references_found FROM character_tribute WHERE tribute IN (313,320,327,334,341,348,355,362,369,376) FOR UPDATE;
 IF references_found<>0 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Affected trophy selection exists in character_tribute; stop and review';
 END IF;
 SELECT COUNT(*) INTO references_found FROM guild_tributes WHERE tribute_id_1 IN (313,320,327,334,341,348,355,362,369,376) OR tribute_id_2 IN (313,320,327,334,341,348,355,362,369,376) FOR UPDATE;
 IF references_found<>0 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Affected ordinary guild tribute selection exists; stop and review';
 END IF;
 DELETE FROM housing_trophy_benefit_sources WHERE benefit_id IN (313,320,327,334,341,348,355,362,369,376);
 DELETE FROM tribute_levels WHERE tribute_id IN (313,320,327,334,341,348,355,362,369,376);
 DELETE FROM tributes WHERE id IN (313,320,327,334,341,348,355,362,369,376);
 COMMIT;
END//
CALL housing_withdraw_unverified_trophy_levels_20261020()//
DROP PROCEDURE housing_withdraw_unverified_trophy_levels_20261020//
DELIMITER ;

-- ==== [76/89] 75__2026_10_20_housing_verified_personal_trophy_placement.sql ====
-- Optional content repair for physical Landing68727 and Giant68730 only.
-- Retained later item collector metadata + matching original RoF2 IT11223 geometry.
-- Not authenticated May2013 metadata, not an invented Live catalogue.
-- Provenance: common/housing/personal_trophy_placement.{md,json}.
-- Run while world/zone are stopped, then rebuild/reload shared item data.
-- Existing nonempty conflicting metadata fails; no benefits, costs or unknown
-- placement restriction flags are granted or rewritten by this repair.
DROP PROCEDURE IF EXISTS housing_install_verified_personal_trophy_placement;
DELIMITER //
CREATE PROCEDURE housing_install_verified_personal_trophy_placement()
BEGIN
 DECLARE matched INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
 SELECT COUNT(*) INTO matched FROM information_schema.tables
 WHERE table_schema=DATABASE() AND table_name='items' AND ENGINE='InnoDB';
 IF matched<>1 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Personal trophy repair requires InnoDB items';
 END IF;
 START TRANSACTION;
 SELECT id FROM items WHERE id IN (68727,68730) ORDER BY id FOR UPDATE;
 SELECT COUNT(*) INTO matched FROM items
 WHERE ((id=68727 AND BINARY Name=BINARY 'Trophy of the Landing')
     OR (id=68730 AND BINARY Name=BINARY 'Trophy of the Giant'))
   AND BINARY idfile=BINARY 'IT11223' AND itemclass=0 AND bagslots=0
   AND stackable=0 AND UNK225=0 AND UNK226=0 AND UNK227=0
   AND ((UNK224=0 AND UNK228=0 AND UNK229=0 AND UNK230=0 AND UNK231=0)
     OR (UNK224=12 AND UNK228=1036831949 AND UNK229=1075838976 AND UNK230=4 AND UNK231=1));
 IF matched<>2 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Personal trophy identity or placement metadata conflict';
 END IF;
 UPDATE items SET UNK224=12,UNK228=1036831949,UNK229=1075838976,UNK230=4,UNK231=1
 WHERE id IN (68727,68730);
 COMMIT;
END//
DELIMITER ;
CALL housing_install_verified_personal_trophy_placement();
DROP PROCEDURE housing_install_verified_personal_trophy_placement;

-- ==== [77/89] 76__2026_10_18_housing_sunrise_guild_markers.sql ====
-- Original guild frame models for the four reconstructed Sunrise sites.
-- Adds only previously unused neighborhood/version0 static IDs199..202.
-- Coordinate/heading reconstruction is documented in sunrise_neighborhood_defaults.md.
-- Does not create plots or replace existing personal markers/catalogues.
DELIMITER //
CREATE PROCEDURE housing_add_sunrise_guild_markers_1018()
BEGIN
 DECLARE conflict_count INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION
 BEGIN
  ROLLBACK;
  RESIGNAL;
 END;
 START TRANSACTION;
 SELECT COUNT(*) INTO conflict_count FROM doors WHERE zone='neighborhood' AND version=0 AND doorid=203 AND (name<>'OBP_GUILDSQUARE' OR ABS(pos_x-(2743.542))>0.01 OR ABS(pos_y-(2612.9705))>0.01 OR ABS(pos_z-(110))>0.01 OR ABS(heading-(128.0))>0.01 OR opentype<>160 OR size<>100 OR door_param NOT IN(-1,0));
 IF conflict_count<>0 THEN ROLLBACK; SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Sunrise guild marker identity collision'; END IF;
 INSERT INTO doors(doorid,zone,version,name,pos_x,pos_y,pos_z,heading,opentype,size,door_param) SELECT 203,'neighborhood',0,'OBP_GUILDSQUARE',2743.542,2612.9705,110,128.0,160,100,-1 WHERE NOT EXISTS(SELECT 1 FROM doors WHERE zone='neighborhood' AND version=0 AND doorid=203);
 SELECT COUNT(*) INTO conflict_count FROM doors WHERE zone='neighborhood' AND version=0 AND doorid=204 AND (name<>'OBP_GUILDSQUARE' OR ABS(pos_x-(-1104.2726))>0.01 OR ABS(pos_y-(2418.262))>0.01 OR ABS(pos_z-(110))>0.01 OR ABS(heading-(128.0))>0.01 OR opentype<>160 OR size<>100 OR door_param NOT IN(-1,0));
 IF conflict_count<>0 THEN ROLLBACK; SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Sunrise guild marker identity collision'; END IF;
 INSERT INTO doors(doorid,zone,version,name,pos_x,pos_y,pos_z,heading,opentype,size,door_param) SELECT 204,'neighborhood',0,'OBP_GUILDSQUARE',-1104.2726,2418.262,110,128.0,160,100,-1 WHERE NOT EXISTS(SELECT 1 FROM doors WHERE zone='neighborhood' AND version=0 AND doorid=204);
 SELECT COUNT(*) INTO conflict_count FROM doors WHERE zone='neighborhood' AND version=0 AND doorid=205 AND (name<>'OBP_GUILDSQUARE' OR ABS(pos_x-(2993.658))>0.01 OR ABS(pos_y-(-765.9966))>0.01 OR ABS(pos_z-(0))>0.01 OR ABS(heading-(128.0))>0.01 OR opentype<>160 OR size<>100 OR door_param NOT IN(-1,0));
 IF conflict_count<>0 THEN ROLLBACK; SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Sunrise guild marker identity collision'; END IF;
)UHV607_16";
  s += R"UHV607_17( INSERT INTO doors(doorid,zone,version,name,pos_x,pos_y,pos_z,heading,opentype,size,door_param) SELECT 205,'neighborhood',0,'OBP_GUILDSQUARE',2993.658,-765.9966,0,128.0,160,100,-1 WHERE NOT EXISTS(SELECT 1 FROM doors WHERE zone='neighborhood' AND version=0 AND doorid=205);
 SELECT COUNT(*) INTO conflict_count FROM doors WHERE zone='neighborhood' AND version=0 AND doorid=206 AND (name<>'OBP_GUILDSQUARE' OR ABS(pos_x-(571.65))>0.01 OR ABS(pos_y-(-2227.774825))>0.01 OR ABS(pos_z-(0))>0.01 OR ABS(heading-(508.9409912886563))>0.01 OR opentype<>160 OR size<>100 OR door_param NOT IN(-1,0));
 IF conflict_count<>0 THEN ROLLBACK; SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Sunrise guild marker identity collision'; END IF;
 INSERT INTO doors(doorid,zone,version,name,pos_x,pos_y,pos_z,heading,opentype,size,door_param) SELECT 206,'neighborhood',0,'OBP_GUILDSQUARE',571.65,-2227.774825,0,508.9409912886563,160,100,-1 WHERE NOT EXISTS(SELECT 1 FROM doors WHERE zone='neighborhood' AND version=0 AND doorid=206);
 UPDATE doors SET door_param=-1 WHERE zone='neighborhood' AND version=0 AND doorid BETWEEN 203 AND 206 AND name='OBP_GUILDSQUARE' AND door_param=0;
 COMMIT;
END//
DELIMITER ;
CALL housing_add_sunrise_guild_markers_1018();
DROP PROCEDURE housing_add_sunrise_guild_markers_1018;

-- ==== [78/89] 77__038_standard_guild_hall_door.sql ====
-- Optional RoF2 Standard housing-hall model door visibility.
-- The C++ click hook independently proves a current permanent housing hall and
-- resolves its source-bound safe exit. Legacy Lobby routing fields are retained.
-- Do not activate the duplicate GUILD_DOOR or alter basic version1 halls.
-- Exact known model/type/position guards avoid replacing customized door rows.
UPDATE doors
SET client_version_mask = client_version_mask | 64
WHERE zone = 'guildhall' AND version = 0 AND doorid = 4
  AND name = 'OBJ_GUILD_DOOR' AND opentype = 58
  AND ABS(pos_x - (-3.4)) < 0.01 AND ABS(pos_y - (-162.9)) < 0.01
  AND ABS(pos_z - 6.9) < 0.01 AND ABS(heading - 128) < 0.01
  AND client_version_mask IN (0, 64);

-- ==== [79/89] 78__2026_10_21_housing_evantil_metadata.sql ====
-- Reviewed Evantil's Abode (77407) housing metadata only.
-- Source: retained items.sodeq.org collector row 68671, collectversion 2.5.2.2,
-- created 2015-11-28, updated 2021-09-18; this is later collection evidence,
-- Retained compressed dump SHA256:
-- ec0699f4f0e7f070b2e99297f521e9a266b13010b41b0b443216da2be2865302
-- Row77407 line SHA256:
-- bcb84a4acb0a5a329d401282c7e706077886d457b15ea0333ba5ed8bc54a0a14
-- NOT an authenticated May2013 item packet. Original RoF2 client independently
-- registers Evantil's Abode at zone766/phinteriortree; original IT23651 geometry
-- has been reviewed separately. Install matching runtime/profile support first.
-- UNKNOWN40..44 map to UNK227..231. Scale fields store IEEE754 binary32 bits,
-- not numeric percentages: 0.11f=1038174126, 1.0f=1065353216.
-- Stop world/zone and other item writers; reload shared items after success.
-- Exact previously-unpopulated metadata or exact reviewed postimage only.
-- Unknown named rotation/free-placement flags and every other field are preserved.
DELIMITER //
DROP PROCEDURE IF EXISTS housing_evantil_metadata_20261021//
CREATE PROCEDURE housing_evantil_metadata_20261021()
BEGIN
 DECLARE matches_found INT DEFAULT 0;
 DECLARE before_matches INT DEFAULT 0;
 DECLARE after_matches INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
 START TRANSACTION;
 SELECT COUNT(*) INTO matches_found FROM information_schema.tables
 WHERE table_schema=DATABASE() AND table_name='items' AND engine='InnoDB';
 IF matches_found<>1 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Evantil correction requires InnoDB items';
 END IF;
 SELECT COUNT(*) INTO matches_found FROM items WHERE id=77407 FOR UPDATE;
 IF matches_found<>1 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Evantil item77407 is missing or duplicated';
 END IF;
 SELECT COUNT(*) INTO before_matches FROM items WHERE id=77407
 AND BINARY name=BINARY 'Evantil''s Abode' AND BINARY lore=BINARY 'A 2 room Tree House.'
 AND BINARY idfile=BINARY 'IT23651' AND itemclass=0
 AND UNK224=0 AND UNK225=0 AND UNK226=0 AND UNK227=0
 AND UNK228=0 AND UNK229=0 AND UNK230=0 AND UNK231=0;
 SELECT COUNT(*) INTO after_matches FROM items WHERE id=77407
 AND BINARY name=BINARY 'Evantil''s Abode' AND BINARY lore=BINARY 'A 2 room Tree House.'
 AND BINARY idfile=BINARY 'IT23651' AND itemclass=0
 AND UNK224=8 AND UNK225=0 AND UNK226=0 AND UNK227=42
 AND UNK228=1038174126 AND UNK229=1065353216 AND UNK230=25 AND UNK231=-1;
 IF before_matches=0 AND after_matches=0 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Evantil item metadata differs from reviewed before/after images; no changes made';
 END IF;
 IF before_matches=1 THEN
  SELECT COUNT(*) INTO matches_found FROM housing_house_instances WHERE item_template_id=77407 FOR UPDATE;
  IF matches_found<>0 THEN
   SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Evantil already has retained house bindings; review provenance instead of rewriting';
  END IF;
  UPDATE items SET UNK224=8,UNK227=42,UNK228=1038174126,
   UNK229=1065353216,UNK230=25,UNK231=-1 WHERE id=77407;
 END IF;
 COMMIT;
END//
CALL housing_evantil_metadata_20261021()//
DROP PROCEDURE housing_evantil_metadata_20261021//
DELIMITER ;

-- ==== [80/89] 79__2026_10_21_housing_evantil_zone.sql ====
-- Register the missing server zone for reviewed Evantil's Abode content.
-- Original May2013 client registration identifies zone766/phinteriortree and
-- long name Evantil's Abode; original EQG/map hashes are pinned by the separately
-- reviewed house_variant_geometry.json. This does not install client assets.
-- Safe0,0,4 is a source-map-checked TECHNICAL entry, not a recovered Live spawn.
-- No-bind/noncombat, housing ztype0, bounds/clip, expansion-check bypass and
-- suspended buffs are EXPLICIT emulator housing policies; other columns use
-- this installation's ordinary zone schema defaults, not asserted Live values.
-- No existing zone row is overwritten. Conflicts/duplicate routes fail closed.
-- Stop conflicting metadata writers; refresh world/zone caches after success.
DELIMITER //
DROP PROCEDURE IF EXISTS housing_evantil_zone_20261021//
CREATE PROCEDURE housing_evantil_zone_20261021()
BEGIN
 DECLARE rows_found INT DEFAULT 0;
 DECLARE exact_matches INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
 START TRANSACTION;
 SELECT COUNT(*) INTO rows_found FROM information_schema.tables
 WHERE table_schema=DATABASE() AND table_name='zone' AND engine='InnoDB';
 IF rows_found<>1 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Evantil zone registration requires InnoDB zone table';
 END IF;
 SELECT COUNT(*) INTO rows_found FROM zone
 WHERE zoneidnumber=766 OR short_name='phinteriortree' FOR UPDATE;
 IF rows_found=0 THEN
  INSERT INTO zone(zoneidnumber,version,short_name,long_name,map_file_name,file_name,
   safe_x,safe_y,safe_z,safe_heading,min_status,canbind,cancombat,ztype,
   underworld,minclip,maxclip,bypass_expansion_check,suspendbuffs,note)
  VALUES(766,0,'phinteriortree','Evantil''s Abode','phinteriortree','phinteriortree',
   0,0,4,0,0,0,0,0,-1000,50,2200,1,1,
   'Housing20261021: original RoF2 zone identity; source-map technical safe0,0,4 and explicit emulator housing policy');
 ELSE
  SELECT COUNT(*) INTO exact_matches FROM zone WHERE zoneidnumber=766 AND version=0
   AND BINARY short_name=BINARY 'phinteriortree' AND BINARY long_name=BINARY 'Evantil''s Abode'
   AND BINARY map_file_name=BINARY 'phinteriortree' AND BINARY file_name=BINARY 'phinteriortree'
   AND safe_x=0 AND safe_y=0 AND safe_z=4 AND safe_heading=0 AND min_status=0
   AND canbind=0 AND cancombat=0 AND ztype=0 AND underworld=-1000
   AND minclip=50 AND maxclip=2200 AND bypass_expansion_check=1 AND suspendbuffs=1
   AND BINARY note=BINARY 'Housing20261021: original RoF2 zone identity; source-map technical safe0,0,4 and explicit emulator housing policy';
  IF exact_matches<>1 THEN
   UPDATE zone SET map_file_name='phinteriortree', file_name='phinteriortree', safe_z=4,
    min_status=0, canbind=0, cancombat=0, ztype=0, underworld=-1000, minclip=50,
    maxclip=2200, bypass_expansion_check=1, suspendbuffs=1,
    note='Housing20261021: original RoF2 zone identity; source-map technical safe0,0,4 and explicit emulator housing policy'
    WHERE zoneidnumber=766 AND version=0 AND short_name='phinteriortree'
     AND IFNULL(map_file_name,'')='' AND IFNULL(file_name,'')='' AND safe_z=0 AND cancombat=1 AND ztype=255 AND underworld=-300;
   IF ROW_COUNT()<>1 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing Evantil zone ID/name conflicts with reviewed registration; nothing overwritten';
   END IF;
  END IF;
 END IF;
 COMMIT;
END//
CALL housing_evantil_zone_20261021()//
DROP PROCEDURE housing_evantil_zone_20261021//
DELIMITER ;

-- ==== [81/89] 80__2026_10_21_housing_hermit_metadata.sql ====
)UHV607_17";
  s += R"UHV607_18(-- Hermit's Hideaway54999: reviewed later collector physical metadata.
-- Source https://items.sodeq.org/downloads/items.txt.gz row47932, collector2.5.2.3.
-- Compressed SHA256 ec0699f4f0e7f070b2e99297f521e9a266b13010b41b0b443216da2be2865302
-- Raw row SHA256 19dce41c7e21ffa0073c83426b435324413c998252fb396784ce01bf926c4ca6
-- Created2015-12-11,updated2021-09-18; NOT authenticated May2013packet.
-- Route723 is a reviewed reconstruction from original dragon-themed723geometry,
-- authenticdragon-loveritemlore and later primary direct723 association.
-- This migration only repairs exact zero physical fields; no route/capacity data.
-- 0.9f/1.1f use IEEE754bits1063675494/1066192077. Named unknown flags preserved.
-- Quiesce item writers and reload shared cache after successful separate deployment.
DELIMITER //
DROP PROCEDURE IF EXISTS housing_hermit_metadata_20261021//
CREATE PROCEDURE housing_hermit_metadata_20261021()
BEGIN
 DECLARE matches_found INT DEFAULT 0;
 DECLARE before_matches INT DEFAULT 0;
 DECLARE after_matches INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
 START TRANSACTION;
 SELECT COUNT(*) INTO matches_found FROM information_schema.tables
 WHERE table_schema=DATABASE() AND table_name='items' AND engine='InnoDB';
 IF matches_found<>1 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Hermit correction requires InnoDB items';
 END IF;
 SELECT COUNT(*) INTO matches_found FROM items WHERE id=54999 FOR UPDATE;
 IF matches_found<>1 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Hermit item54999 is missing or duplicated';
 END IF;
 SELECT COUNT(*) INTO before_matches FROM items WHERE id=54999
 AND BINARY name=BINARY 'Hermit''s Hideaway' AND BINARY lore=BINARY 'A fitting abode for the reclusive dragon lover'
 AND BINARY idfile=BINARY 'IT20022' AND itemclass=0
 AND UNK224=0 AND UNK225=0 AND UNK226=0 AND UNK227=0
 AND UNK228=0 AND UNK229=0 AND UNK230=0 AND UNK231=0;
 SELECT COUNT(*) INTO after_matches FROM items WHERE id=54999
 AND BINARY name=BINARY 'Hermit''s Hideaway' AND BINARY lore=BINARY 'A fitting abode for the reclusive dragon lover'
 AND BINARY idfile=BINARY 'IT20022' AND itemclass=0
 AND UNK224=8 AND UNK225=0 AND UNK226=0 AND UNK227=30
 AND UNK228=1063675494 AND UNK229=1066192077 AND UNK230=25 AND UNK231=-1;
 IF before_matches=0 AND after_matches=0 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Hermit item metadata differs from reviewed before/after images; no changes made';
 END IF;
 IF before_matches=1 THEN
  SELECT COUNT(*) INTO matches_found FROM housing_house_instances WHERE item_template_id=54999 FOR UPDATE;
  IF matches_found<>0 THEN
   SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Hermit already has retained house bindings; review provenance instead of rewriting';
  END IF;
  UPDATE items SET UNK224=8,UNK227=30,UNK228=1063675494,
   UNK229=1066192077,UNK230=25,UNK231=-1 WHERE id=54999;
 END IF;
 COMMIT;
END//
CALL housing_hermit_metadata_20261021()//
DROP PROCEDURE housing_hermit_metadata_20261021//
DELIMITER ;

-- ==== [82/89] 81__2026_10_21_housing_hermit_zone.sql ====
-- Register723/phinterior1d1 for the reviewed reconstructed Hermit54999 route.
-- Exact original May2013 registered long name is Dragon House Interior.
-- Item-to-zone association is reconstructed from original dragon-themedgeometry,
-- retained authenticdragon-loveritemlore and later primary723name association.
-- NOT a recovered May2013 server definition route or original Live spawn.
-- Safe0,0,4 passed actualMap floor and105boundedclearance-ray checks.
-- No-bind/noncombat, clip bounds, suspension and bypass are explicit emulatorpolicy.
-- Only insert when absent; exact policy postimage is idempotent. Conflicts refuse.
-- Other columns retain installation schema defaults; no active deployment here.
DELIMITER //
DROP PROCEDURE IF EXISTS housing_hermit_zone_20261021//
CREATE PROCEDURE housing_hermit_zone_20261021()
BEGIN
 DECLARE rows_found INT DEFAULT 0;
 DECLARE exact_matches INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
 START TRANSACTION;
 SELECT COUNT(*) INTO rows_found FROM information_schema.tables
 WHERE table_schema=DATABASE() AND table_name='zone' AND engine='InnoDB';
 IF rows_found<>1 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Hermit zone registration requires InnoDB zone table';
 END IF;
 SELECT COUNT(*) INTO rows_found FROM zone
 WHERE zoneidnumber=723 OR short_name='phinterior1d1' FOR UPDATE;
 IF rows_found=0 THEN
  INSERT INTO zone(zoneidnumber,version,short_name,long_name,map_file_name,file_name,
   safe_x,safe_y,safe_z,safe_heading,min_status,canbind,cancombat,ztype,
   underworld,minclip,maxclip,bypass_expansion_check,suspendbuffs,note)
  VALUES(723,0,'phinterior1d1','Dragon House Interior','phinterior1d1','phinterior1d1',
   0,0,4,0,0,0,0,0,-1000,50,2200,1,1,
   'Housing20261021: original RoF2 zone identity; source-map technical safe0,0,4 and explicit emulator housing policy');
 ELSE
  SELECT COUNT(*) INTO exact_matches FROM zone WHERE zoneidnumber=723 AND version=0
   AND BINARY short_name=BINARY 'phinterior1d1' AND BINARY long_name=BINARY 'Dragon House Interior'
   AND BINARY map_file_name=BINARY 'phinterior1d1' AND BINARY file_name=BINARY 'phinterior1d1'
   AND safe_x=0 AND safe_y=0 AND safe_z=4 AND safe_heading=0 AND min_status=0
   AND canbind=0 AND cancombat=0 AND ztype=0 AND underworld=-1000
   AND minclip=50 AND maxclip=2200 AND bypass_expansion_check=1 AND suspendbuffs=1
   AND BINARY note=BINARY 'Housing20261021: original RoF2 zone identity; source-map technical safe0,0,4 and explicit emulator housing policy';
  IF exact_matches<>1 THEN
   UPDATE zone SET long_name='Dragon House Interior', map_file_name='phinterior1d1', file_name='phinterior1d1',
    safe_x=0, safe_y=0, safe_z=4, safe_heading=0, min_status=0, canbind=0, cancombat=0, ztype=0,
    underworld=-1000, minclip=50, maxclip=2200, bypass_expansion_check=1, suspendbuffs=1,
    note='Housing20261021: original RoF2 zone identity; source-map technical safe0,0,4 and explicit emulator housing policy'
    WHERE zoneidnumber=723 AND version=0 AND short_name='phinterior1d1' AND long_name='House Interior'
     AND IFNULL(map_file_name,'')='' AND IFNULL(file_name,'')=''
     AND safe_x=14 AND safe_y=15 AND safe_z=0 AND cancombat=1 AND ztype=255 AND underworld=-300;
   IF ROW_COUNT()<>1 THEN
    SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing Hermit zone ID/name conflicts with reviewed registration; nothing overwritten';
   END IF;
  END IF;
 END IF;
 COMMIT;
END//
CALL housing_hermit_zone_20261021()//
DROP PROCEDURE housing_hermit_zone_20261021//
DELIMITER ;

-- ==== [83/89] 82__2026_10_21_housing_supported_guild_zones.sql ====
-- Supported original guild-room zone registration / normal-player access.
-- Original client IDs/short names:737guildhalllrg,738guildhallsml,751guildhall3.
-- Registered zone long names are independent of the purchased hall SKU:
-- reviewed physical Palatial66620 routes737; Grand66619 routes738; Modest66660 routes751.
-- min_status0 is EXPLICIT operator housing-access policy, NOT a recovered
-- historical status limit. Existing matched rows change ONLY255->0; other
-- columns, safe points, auto IDs and historical room bindings stay untouched.
-- Missing rows receive explicitly technical housing defaults and the existing
-- reviewed entry references737(0,0,4.13),738/751(60,100,-17.9), not Live spawns.
-- Grand capacity is a separately approved configurable default, not a recovered Live value.
-- Stop conflicting zone-metadata writers; refresh world/zone caches afterward.
DELIMITER //
DROP PROCEDURE IF EXISTS housing_supported_guild_zones_20261021//
CREATE PROCEDURE housing_supported_guild_zones_20261021()
BEGIN
 DECLARE rows_found INT DEFAULT 0;
 DECLARE identity_matches INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
 START TRANSACTION;
 SELECT COUNT(*) INTO rows_found FROM information_schema.tables
 WHERE table_schema=DATABASE() AND table_name='zone' AND engine='InnoDB';
 IF rows_found<>1 THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Supported guild-room registration requires InnoDB zone table';
 END IF;
 SELECT COUNT(*) INTO rows_found FROM zone
 WHERE zoneidnumber=737 OR short_name='guildhalllrg' FOR UPDATE;
 IF rows_found=0 THEN
  INSERT INTO zone(zoneidnumber,version,short_name,long_name,map_file_name,file_name,
   safe_x,safe_y,safe_z,safe_heading,min_status,canbind,cancombat,ztype,
   underworld,minclip,maxclip,bypass_expansion_check,suspendbuffs,note)
  VALUES(737,0,'guildhalllrg','Grand Guild Hall','guildhalllrg','guildhalllrg',
   0,0,4.13,0,0,0,0,0,-1000,50,2200,1,1,
   'Housing20261021: supported original guild-room identity; explicit normal-player access and technical housing defaults');
 ELSE
  SELECT COUNT(*) INTO identity_matches FROM zone WHERE zoneidnumber=737 AND version=0
   AND BINARY short_name=BINARY 'guildhalllrg'
)UHV607_18";
  s += R"UHV607_19(   AND (BINARY long_name=BINARY 'Grand Guild Hall' OR BINARY long_name=BINARY 'EXPERIMENTAL original guildhalllrg interior')
   AND BINARY map_file_name=BINARY 'guildhalllrg' AND BINARY file_name=BINARY 'guildhalllrg'
   AND min_status IN(0,255);
  IF rows_found<>1 OR identity_matches<>1 THEN
   SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Guild-room 737 identity/version/status conflicts with reviewed rows; no changes committed';
  END IF;
  UPDATE zone SET min_status=0 WHERE zoneidnumber=737 AND version=0 AND min_status=255;
 END IF;
 SELECT COUNT(*) INTO rows_found FROM zone
 WHERE zoneidnumber=738 OR short_name='guildhallsml' FOR UPDATE;
 IF rows_found=0 THEN
  INSERT INTO zone(zoneidnumber,version,short_name,long_name,map_file_name,file_name,
   safe_x,safe_y,safe_z,safe_heading,min_status,canbind,cancombat,ztype,
   underworld,minclip,maxclip,bypass_expansion_check,suspendbuffs,note)
  VALUES(738,0,'guildhallsml','Greater Guild Hall','guildhallsml','guildhallsml',
   60,100,-17.9,0,0,0,0,0,-1000,50,2200,1,1,
   'Housing20261021: supported original guild-room identity; explicit normal-player access and technical housing defaults');
 ELSE
  SELECT COUNT(*) INTO identity_matches FROM zone WHERE zoneidnumber=738 AND version=0
   AND BINARY short_name=BINARY 'guildhallsml'
   AND (BINARY long_name=BINARY 'Greater Guild Hall' OR BINARY long_name=BINARY 'EXPERIMENTAL original guildhallsml interior')
   AND BINARY map_file_name=BINARY 'guildhallsml' AND BINARY file_name=BINARY 'guildhallsml'
   AND min_status IN(0,255);
  IF rows_found<>1 OR identity_matches<>1 THEN
   SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Guild-room 738 identity/version/status conflicts with reviewed rows; no changes committed';
  END IF;
  UPDATE zone SET min_status=0 WHERE zoneidnumber=738 AND version=0 AND min_status=255;
 END IF;
 SELECT COUNT(*) INTO rows_found FROM zone
 WHERE zoneidnumber=751 OR short_name='guildhall3' FOR UPDATE;
 IF rows_found=0 THEN
  INSERT INTO zone(zoneidnumber,version,short_name,long_name,map_file_name,file_name,
   safe_x,safe_y,safe_z,safe_heading,min_status,canbind,cancombat,ztype,
   underworld,minclip,maxclip,bypass_expansion_check,suspendbuffs,note)
  VALUES(751,0,'guildhall3','Modest Guild Hall','guildhall3','guildhall3',
   60,100,-17.9,0,0,0,0,0,-1000,50,2200,1,1,
   'Housing20261021: supported original guild-room identity; explicit normal-player access and technical housing defaults');
 ELSE
  SELECT COUNT(*) INTO identity_matches FROM zone WHERE zoneidnumber=751 AND version=0
   AND BINARY short_name=BINARY 'guildhall3'
   AND (BINARY long_name=BINARY 'Modest Guild Hall' OR BINARY long_name=BINARY 'EXPERIMENTAL original guildhall3 interior')
   AND BINARY map_file_name=BINARY 'guildhall3' AND BINARY file_name=BINARY 'guildhall3'
   AND min_status IN(0,255);
  IF rows_found<>1 OR identity_matches<>1 THEN
   SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Guild-room 751 identity/version/status conflicts with reviewed rows; no changes committed';
  END IF;
  UPDATE zone SET min_status=0 WHERE zoneidnumber=751 AND version=0 AND min_status=255;
 END IF;
 COMMIT;
END//
CALL housing_supported_guild_zones_20261021()//
DROP PROCEDURE housing_supported_guild_zones_20261021//
DELIMITER ;

-- ==== [84/89] 83__2026_10_21_housing_holgresh_npc_binding.sql ====
-- Genuine RoF Holgresh House Pet77408: later collector physical/key metadata,
-- original HLG715/2 model association, explicit source-derived model-default
-- sizing policy. Historical Live raw actor height remains unknown, stored0.
-- Runtime emits size6 from exact original racedata; source0 is not wire0.
-- Opaque respawn4500 is preserved on the item wire; no timing unit/AI is seeded.
-- Install matching NPC runtime first, stop all world/zones and item writers,
-- apply prerequisite NPC source/runtime schemas, and regenerate shared items.
-- Audit that item77408 has no pre-existing retained custody before activation.
-- Preserve every unrelated item column and every original house/custody identity.
-- Reviewed binding JSON SHA256: 4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00
DELIMITER //
DROP PROCEDURE IF EXISTS housing_holgresh_npc_binding_20261021//
CREATE PROCEDURE housing_holgresh_npc_binding_20261021()
BEGIN
 DECLARE found_count INT DEFAULT 0;
 DECLARE before_count INT DEFAULT 0;
 DECLARE after_count INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
 START TRANSACTION;
 SELECT COUNT(*) INTO found_count FROM information_schema.tables
 WHERE table_schema=DATABASE() AND table_name IN ('items','housing_native_npc_item_sources') AND engine='InnoDB';
 IF found_count<>2 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Holgresh binding requires InnoDB item and NPC source tables'; END IF;
 SELECT COUNT(*) INTO found_count FROM information_schema.columns
 WHERE table_schema=DATABASE() AND table_name='housing_native_npc_item_sources' AND column_name='actor_height_bits' AND data_type='int' AND column_type LIKE '%unsigned' AND is_nullable='NO';
 IF found_count<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Holgresh binding requires the NPC runtime column'; END IF;
 SELECT COUNT(*) INTO found_count FROM items WHERE id=77408 AND BINARY name=BINARY 'Holgresh House Pet'
 AND BINARY idfile=BINARY 'IT63' AND itemclass=0 AND bagslots=0 AND stackable=0 AND stacksize=1 AND evoitem=0
 AND UNK225=0 AND UNK226=0 AND UNK227=0 AND UNK230=0
 AND housing_disable_rotation IS NULL AND housing_disable_free_placement IS NULL FOR UPDATE;
 IF found_count<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Holgresh physical item/unknown flag fields conflict; no changes made'; END IF;
 SELECT COUNT(*) INTO before_count FROM items WHERE id=77408 AND UNK224=0 AND UNK228=0 AND UNK229=0 AND UNK231=0;
 SELECT COUNT(*) INTO after_count FROM items WHERE id=77408 AND UNK224=142 AND UNK228=1065353216 AND UNK229=1065353216 AND UNK231=-1;
 IF before_count=0 AND after_count=0 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Holgresh housing metadata differs from exact before/after; no changes made'; END IF;
 SELECT COUNT(*) INTO found_count FROM housing_native_npc_item_sources WHERE item_id=77408 FOR UPDATE;
 IF found_count=0 THEN
  INSERT INTO housing_native_npc_item_sources(item_id,housepet_filename,interactive_object,npc_respawn_interval,source_sha256,actor_height_bits)
  VALUES(77408,'a_holgresh',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0);
 ELSE
  SELECT COUNT(*) INTO after_count FROM housing_native_npc_item_sources WHERE item_id=77408
   AND BINARY housepet_filename=BINARY 'a_holgresh' AND interactive_object=0 AND npc_respawn_interval=4500
   AND source_sha256=UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00') AND actor_height_bits=0;
  IF found_count<>1 OR after_count<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Existing Holgresh NPC source differs; no changes made'; END IF;
 END IF;
 IF before_count=1 THEN UPDATE items SET UNK224=142,UNK228=1065353216,UNK229=1065353216,UNK231=-1 WHERE id=77408; END IF;
 COMMIT;
END//
CALL housing_holgresh_npc_binding_20261021()//
DROP PROCEDURE housing_holgresh_npc_binding_20261021//
DELIMITER ;

-- ==== [85/89] 84__2026_10_21_housing_service_contracts.sql ====
-- Real guild-hall purchased service contracts. No automatic/default placement.
-- Key/interactive/opaque respawn/scale metadata is later collector evidence.
-- Appearance and size are labelled server equivalents of basic guild-hall NPCs;
-- the pad uses original I28/706 resources under a reviewed item association.
-- Stop all world/zones and item writers before applying; rebuild shared items.
-- Prerequisites: housing NPC metadata/runtime schemas and matching source code.
-- No existing estate, custody, inventory, spawnpoint or merchant row is changed.
DELIMITER //
DROP PROCEDURE IF EXISTS housing_service_contracts_20261021//
CREATE PROCEDURE housing_service_contracts_20261021()
BEGIN
 DECLARE n INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; DROP TEMPORARY TABLE IF EXISTS housing_service_npc_stage; RESIGNAL; END;
 START TRANSACTION;
 SELECT COUNT(*) INTO n FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name IN('items','npc_types','housing_native_npc_item_sources') AND engine='InnoDB';
 IF n<>3 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing services require InnoDB items, NPC and metadata tables'; END IF;
 SELECT COUNT(*) INTO n FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='housing_native_npc_item_sources' AND column_name='actor_height_bits' AND data_type='int' AND column_type LIKE '%unsigned' AND is_nullable='NO';
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing services require NPC runtime column'; END IF;
 SELECT COUNT(*) INTO n FROM items WHERE id=66639 AND BINARY name=BINARY 'Friendly Guild General Supply Merchant' AND BINARY idfile=BINARY 'IT63'
)UHV607_19";
  s += R"UHV607_20( AND itemclass=0 AND bagslots=0 AND stackable=0 AND stacksize=1 AND evoitem=0 AND UNK225=0 AND UNK226=0 AND UNK227=0 AND UNK230=0
 AND housing_disable_rotation IS NULL AND housing_disable_free_placement IS NULL
 AND ((UNK224=0 AND UNK228=0 AND UNK229=0 AND UNK231=0) OR (UNK224=2 AND UNK228=1065353216 AND UNK229=1065353216 AND UNK231=-1)) FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service item 66639 differs; no changes made'; END IF;
 SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66639 FOR UPDATE;
 IF n=0 THEN
  INSERT INTO housing_native_npc_item_sources(item_id,housepet_filename,interactive_object,npc_respawn_interval,source_sha256,actor_height_bits) VALUES(66639,'NGH_Merchant_General',1,750,UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5'),0);
 ELSE
  SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66639 AND BINARY housepet_filename=BINARY 'NGH_Merchant_General' AND interactive_object=1 AND npc_respawn_interval=750 AND source_sha256=UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5') AND actor_height_bits=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service source 66639 conflicts; no changes made'; END IF;
 END IF;
 UPDATE items SET UNK224=2,UNK228=1065353216,UNK229=1065353216,UNK231=-1 WHERE id=66639 AND UNK224=0;
 SELECT COUNT(*) INTO n FROM items WHERE id=66640 AND BINARY name=BINARY 'Friendly Guild Teleportation Assistant' AND BINARY idfile=BINARY 'IT63'
 AND itemclass=0 AND bagslots=0 AND stackable=0 AND stacksize=1 AND evoitem=0 AND UNK225=0 AND UNK226=0 AND UNK227=0 AND UNK230=0
 AND housing_disable_rotation IS NULL AND housing_disable_free_placement IS NULL
 AND ((UNK224=0 AND UNK228=0 AND UNK229=0 AND UNK231=0) OR (UNK224=2 AND UNK228=1065353216 AND UNK229=1065353216 AND UNK231=-1)) FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service item 66640 differs; no changes made'; END IF;
 SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66640 FOR UPDATE;
 IF n=0 THEN
  INSERT INTO housing_native_npc_item_sources(item_id,housepet_filename,interactive_object,npc_respawn_interval,source_sha256,actor_height_bits) VALUES(66640,'NGH_Teleport_Assistant',1,750,UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5'),0);
 ELSE
  SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66640 AND BINARY housepet_filename=BINARY 'NGH_Teleport_Assistant' AND interactive_object=1 AND npc_respawn_interval=750 AND source_sha256=UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5') AND actor_height_bits=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service source 66640 conflicts; no changes made'; END IF;
 END IF;
 UPDATE items SET UNK224=2,UNK228=1065353216,UNK229=1065353216,UNK231=-1 WHERE id=66640 AND UNK224=0;
 SELECT COUNT(*) INTO n FROM items WHERE id=66641 AND BINARY name=BINARY 'Friendly Guild Personal-Banker' AND BINARY idfile=BINARY 'IT63'
 AND itemclass=0 AND bagslots=0 AND stackable=0 AND stacksize=1 AND evoitem=0 AND UNK225=0 AND UNK226=0 AND UNK227=0 AND UNK230=0
 AND housing_disable_rotation IS NULL AND housing_disable_free_placement IS NULL
 AND ((UNK224=0 AND UNK228=0 AND UNK229=0 AND UNK231=0) OR (UNK224=2 AND UNK228=1065353216 AND UNK229=1065353216 AND UNK231=-1)) FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service item 66641 differs; no changes made'; END IF;
 SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66641 FOR UPDATE;
 IF n=0 THEN
  INSERT INTO housing_native_npc_item_sources(item_id,housepet_filename,interactive_object,npc_respawn_interval,source_sha256,actor_height_bits) VALUES(66641,'NGH_Banker_Personal',1,750,UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5'),0);
 ELSE
  SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66641 AND BINARY housepet_filename=BINARY 'NGH_Banker_Personal' AND interactive_object=1 AND npc_respawn_interval=750 AND source_sha256=UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5') AND actor_height_bits=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service source 66641 conflicts; no changes made'; END IF;
 END IF;
 UPDATE items SET UNK224=2,UNK228=1065353216,UNK229=1065353216,UNK231=-1 WHERE id=66641 AND UNK224=0;
 SELECT COUNT(*) INTO n FROM items WHERE id=66642 AND BINARY name=BINARY 'Friendly Guild Guild-Banker' AND BINARY idfile=BINARY 'IT63'
 AND itemclass=0 AND bagslots=0 AND stackable=0 AND stacksize=1 AND evoitem=0 AND UNK225=0 AND UNK226=0 AND UNK227=0 AND UNK230=0
 AND housing_disable_rotation IS NULL AND housing_disable_free_placement IS NULL
 AND ((UNK224=0 AND UNK228=0 AND UNK229=0 AND UNK231=0) OR (UNK224=2 AND UNK228=1065353216 AND UNK229=1065353216 AND UNK231=-1)) FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service item 66642 differs; no changes made'; END IF;
 SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66642 FOR UPDATE;
 IF n=0 THEN
  INSERT INTO housing_native_npc_item_sources(item_id,housepet_filename,interactive_object,npc_respawn_interval,source_sha256,actor_height_bits) VALUES(66642,'NGH_Banker_Guild',1,750,UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5'),0);
 ELSE
  SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66642 AND BINARY housepet_filename=BINARY 'NGH_Banker_Guild' AND interactive_object=1 AND npc_respawn_interval=750 AND source_sha256=UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5') AND actor_height_bits=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service source 66642 conflicts; no changes made'; END IF;
 END IF;
 UPDATE items SET UNK224=2,UNK228=1065353216,UNK229=1065353216,UNK231=-1 WHERE id=66642 AND UNK224=0;
 SELECT COUNT(*) INTO n FROM items WHERE id=66643 AND BINARY name=BINARY 'Friendly Guild Guild-Tribute Master' AND BINARY idfile=BINARY 'IT63'
 AND itemclass=0 AND bagslots=0 AND stackable=0 AND stacksize=1 AND evoitem=0 AND UNK225=0 AND UNK226=0 AND UNK227=0 AND UNK230=0
 AND housing_disable_rotation IS NULL AND housing_disable_free_placement IS NULL
 AND ((UNK224=0 AND UNK228=0 AND UNK229=0 AND UNK231=0) OR (UNK224=2 AND UNK228=1065353216 AND UNK229=1065353216 AND UNK231=-1)) FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service item 66643 differs; no changes made'; END IF;
 SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66643 FOR UPDATE;
 IF n=0 THEN
  INSERT INTO housing_native_npc_item_sources(item_id,housepet_filename,interactive_object,npc_respawn_interval,source_sha256,actor_height_bits) VALUES(66643,'NGH_Tribute_Guild',1,750,UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5'),0);
 ELSE
  SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66643 AND BINARY housepet_filename=BINARY 'NGH_Tribute_Guild' AND interactive_object=1 AND npc_respawn_interval=750 AND source_sha256=UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5') AND actor_height_bits=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service source 66643 conflicts; no changes made'; END IF;
 END IF;
 UPDATE items SET UNK224=2,UNK228=1065353216,UNK229=1065353216,UNK231=-1 WHERE id=66643 AND UNK224=0;
 SELECT COUNT(*) INTO n FROM items WHERE id=66644 AND BINARY name=BINARY 'Friendly Guild Personal-Tribute Master' AND BINARY idfile=BINARY 'IT63'
 AND itemclass=0 AND bagslots=0 AND stackable=0 AND stacksize=1 AND evoitem=0 AND UNK225=0 AND UNK226=0 AND UNK227=0 AND UNK230=0
 AND housing_disable_rotation IS NULL AND housing_disable_free_placement IS NULL
 AND ((UNK224=0 AND UNK228=0 AND UNK229=0 AND UNK231=0) OR (UNK224=2 AND UNK228=1065353216 AND UNK229=1065353216 AND UNK231=-1)) FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service item 66644 differs; no changes made'; END IF;
 SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66644 FOR UPDATE;
 IF n=0 THEN
  INSERT INTO housing_native_npc_item_sources(item_id,housepet_filename,interactive_object,npc_respawn_interval,source_sha256,actor_height_bits) VALUES(66644,'NGH_Tribute_Personal',1,750,UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5'),0);
 ELSE
  SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66644 AND BINARY housepet_filename=BINARY 'NGH_Tribute_Personal' AND interactive_object=1 AND npc_respawn_interval=750 AND source_sha256=UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5') AND actor_height_bits=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service source 66644 conflicts; no changes made'; END IF;
 END IF;
)UHV607_20";
  s += R"UHV607_21( UPDATE items SET UNK224=2,UNK228=1065353216,UNK229=1065353216,UNK231=-1 WHERE id=66644 AND UNK224=0;
 SELECT COUNT(*) INTO n FROM items WHERE id=66646 AND BINARY name=BINARY 'Guild Teleportation Device' AND BINARY idfile=BINARY 'IT63'
 AND itemclass=0 AND bagslots=0 AND stackable=0 AND stacksize=1 AND evoitem=0 AND UNK225=0 AND UNK226=0 AND UNK227=0 AND UNK230=0
 AND housing_disable_rotation IS NULL AND housing_disable_free_placement IS NULL
 AND ((UNK224=0 AND UNK228=0 AND UNK229=0 AND UNK231=0) OR (UNK224=2 AND UNK228=1065353216 AND UNK229=1065353216 AND UNK231=1)) FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service item 66646 differs; no changes made'; END IF;
 SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66646 FOR UPDATE;
 IF n=0 THEN
  INSERT INTO housing_native_npc_item_sources(item_id,housepet_filename,interactive_object,npc_respawn_interval,source_sha256,actor_height_bits) VALUES(66646,'NGH_Teleport_Device',1,750,UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5'),0);
 ELSE
  SELECT COUNT(*) INTO n FROM housing_native_npc_item_sources WHERE item_id=66646 AND BINARY housepet_filename=BINARY 'NGH_Teleport_Device' AND interactive_object=1 AND npc_respawn_interval=750 AND source_sha256=UNHEX('f5b0b81d3db6a72de9e907b09b36a4e4d8b93cd193ac8c786de94ffa92fac4e5') AND actor_height_bits=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service source 66646 conflicts; no changes made'; END IF;
 END IF;
 UPDATE items SET UNK224=2,UNK228=1065353216,UNK229=1065353216,UNK231=1 WHERE id=66646 AND UNK224=0;
 -- These two templates provide missing service roles, with explicit server
 -- equivalent appearance. Existing basic guild-hall templates stay unchanged.
 SELECT COUNT(*) INTO n FROM npc_types WHERE id=345001 AND BINARY name=BINARY 'Melody_the_Singer_of_Great_Deeds' AND race=1 AND gender=1 AND size=6 AND `class`=64 AND merchant_id=0 FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Basic guild tribute template differs'; END IF;
 SELECT COUNT(*) INTO n FROM npc_types WHERE id=345002 AND BINARY name=BINARY 'a_bank_broker' AND race=1 AND gender=1 AND size=6 AND `class`=40 AND merchant_id=0 FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Basic guild banker template differs'; END IF;
 SELECT COUNT(*) INTO n FROM npc_types WHERE id=345021 FOR UPDATE;
 IF n=0 THEN
  CREATE TEMPORARY TABLE housing_service_npc_stage LIKE npc_types;
  INSERT INTO housing_service_npc_stage SELECT * FROM npc_types WHERE id=345001;
  UPDATE housing_service_npc_stage SET id=345021,name='Housing_Personal_Tribute_Master',lastname='Personal Tribute Master',`class`=63;
  INSERT INTO npc_types SELECT * FROM housing_service_npc_stage;
  DROP TEMPORARY TABLE housing_service_npc_stage;
 ELSE
  SELECT COUNT(*) INTO n FROM npc_types WHERE id=345021 AND BINARY name=BINARY 'Housing_Personal_Tribute_Master' AND BINARY lastname=BINARY 'Personal Tribute Master' AND race=1 AND gender=1 AND size=6 AND `class`=63 AND merchant_id=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='NPC template345021 conflicts'; END IF;
 END IF;
 SELECT COUNT(*) INTO n FROM npc_types WHERE id=345022 FOR UPDATE;
 IF n=0 THEN
  CREATE TEMPORARY TABLE housing_service_npc_stage LIKE npc_types;
  INSERT INTO housing_service_npc_stage SELECT * FROM npc_types WHERE id=345002;
  UPDATE housing_service_npc_stage SET id=345022,name='Housing_Guild_Teleportation_Device',lastname='',race=706,gender=2,size=6,`class`=1,merchant_id=0,texture=0,helmtexture=0,herosforgemodel=0,bodytype=11,no_target_hotkey=1,findable=0,show_name=0,trackable=0;
  INSERT INTO npc_types SELECT * FROM housing_service_npc_stage;
  DROP TEMPORARY TABLE housing_service_npc_stage;
 ELSE
  SELECT COUNT(*) INTO n FROM npc_types WHERE id=345022 AND BINARY name=BINARY 'Housing_Guild_Teleportation_Device' AND BINARY lastname=BINARY '' AND race=706 AND gender=2 AND size=6 AND `class`=1 AND merchant_id=0 AND texture=0 AND helmtexture=0 AND herosforgemodel=0 AND bodytype=11 AND no_target_hotkey=1 AND findable=0 AND show_name=0 AND trackable=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='NPC template345022 conflicts'; END IF;
 END IF;
 COMMIT;
END//
CALL housing_service_contracts_20261021()//
DROP PROCEDURE housing_service_contracts_20261021//
DELIMITER ;

-- ==== [86/89] 85__2026_10_21_housing_service_vendor.sql ====
-- Brent Harnak, Guildhall Accessories: six authentic assistant contracts.
-- Device66646 is an explicitly labelled additional SERVER STOCK POLICY; its
-- original direct vendor is unknown, but it is a genuine original item and
-- appears in Collection of Standard Guild Services66653. This avoids requiring
-- a GM grant while full package acquisition is outside this service addition.
-- Source: https://everquest.allakhazam.com/db/npc.html?id=38576
-- Dated November2011 location is /loc Y=-2700,X=2050,Z=2; EQEmu uses X,Y,Z.
-- The original NPC appearance/heading is not recovered: this explicit server
-- equivalent clones the existing human merchant712022 and uses heading0.
-- Six stock items retain their existing1000-copper base prices and normal
-- merchant price calculations. No claim of an exact universal purchase quote.
-- The seventh slot does NOT claim original Brent stock for the device.
-- No existing NPC, stock, price or spawnpoint is overwritten.
-- Stop all world/zones before applying. Matching service-contract seed is first.
DELIMITER //
DROP PROCEDURE IF EXISTS housing_service_vendor_20261021//
CREATE PROCEDURE housing_service_vendor_20261021()
BEGIN
 DECLARE n INT DEFAULT 0;
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; DROP TEMPORARY TABLE IF EXISTS housing_service_vendor_stage; DROP TEMPORARY TABLE IF EXISTS housing_service_spawn_stage; RESIGNAL; END;
 START TRANSACTION;
 SELECT COUNT(*) INTO n FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name IN('npc_types','merchantlist','spawngroup','spawnentry','spawn2','items') AND engine='InnoDB';
 IF n<>6 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service merchant requires six InnoDB source tables'; END IF;
 SELECT COUNT(*) INTO n FROM items WHERE id IN(66639,66640,66641,66642,66643,66644,66646) AND itemclass=0 AND bagslots=0 AND stackable=0 AND stacksize=1 AND price=10000000 AND sellrate=1 AND UNK224=2 AND UNK228=1065353216 AND UNK229=1065353216 AND ((id<>66646 AND UNK231=-1) OR (id=66646 AND UNK231=1)) FOR UPDATE;
 IF n<>7 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing service vendor item metadata/price differs'; END IF;
 SELECT COUNT(*) INTO n FROM npc_types WHERE id=712022 AND BINARY name=BINARY '#Lorekeeper_Arbel_Neklene' AND race=1 AND gender=0 AND size=6 AND `class`=41 AND merchant_id=712022 AND bodytype=1 FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing merchant appearance source differs'; END IF;
 SELECT COUNT(*) INTO n FROM npc_types WHERE id=712091 FOR UPDATE;
 IF n=0 THEN
  CREATE TEMPORARY TABLE housing_service_vendor_stage LIKE npc_types;
  INSERT INTO housing_service_vendor_stage SELECT * FROM npc_types WHERE id=712022;
  UPDATE housing_service_vendor_stage SET id=712091,name='Brent_Harnak',lastname='Guildhall Accessories',merchant_id=712091;
  INSERT INTO npc_types SELECT * FROM housing_service_vendor_stage;
  DROP TEMPORARY TABLE housing_service_vendor_stage;
 ELSE
  SELECT COUNT(*) INTO n FROM npc_types WHERE id=712091 AND BINARY name=BINARY 'Brent_Harnak' AND BINARY lastname=BINARY 'Guildhall Accessories' AND race=1 AND gender=0 AND size=6 AND `class`=41 AND merchant_id=712091 AND bodytype=1;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing Brent NPC slot712091 conflicts'; END IF;
 END IF;
 SELECT COUNT(*) INTO n FROM merchantlist WHERE merchantid=712091 FOR UPDATE;
 IF n=0 THEN
  INSERT INTO merchantlist(merchantid,slot,item) VALUES(712091,1,66639),(712091,2,66640),(712091,3,66641),(712091,4,66642),(712091,5,66643),(712091,6,66644),(712091,7,66646);
 ELSE
  IF n<>7 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing Brent merchant stock conflicts'; END IF;
  SELECT COUNT(*) INTO n FROM merchantlist WHERE merchantid=712091 AND ((slot BETWEEN 1 AND 6 AND item=66638+slot) OR (slot=7 AND item=66646)) AND faction_required=-100 AND level_required=0 AND min_status=0 AND max_status=255 AND alt_currency_cost=0 AND classes_required=65535 AND probability=100 AND bucket_name='' AND bucket_value='' AND bucket_comparison=0 AND min_expansion=-1 AND max_expansion=-1 AND content_flags IS NULL AND content_flags_disabled IS NULL;
  IF n<>7 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing Brent stock policy differs'; END IF;
 END IF;
 SELECT COUNT(*) INTO n FROM spawngroup WHERE id=712091 OR BINARY name=BINARY 'Brent_Harnak_Housing_Service_Contracts_20261021' FOR UPDATE;
)UHV607_21";
  s += R"UHV607_22( UPDATE spawngroup SET name='Brent_Harnak_Housing_Service_Contracts_20261021' WHERE id=712091 AND BINARY name=BINARY 'Brent_Harnak_Housing_Service_Contracts';
 IF n=0 THEN INSERT INTO spawngroup(id,name) VALUES(712091,'Brent_Harnak_Housing_Service_Contracts_20261021');
 ELSE
  SELECT COUNT(*) INTO n FROM spawngroup WHERE id=712091 AND BINARY name=BINARY 'Brent_Harnak_Housing_Service_Contracts_20261021' AND spawn_limit=0 AND dist=0 AND max_x=0 AND min_x=0 AND max_y=0 AND min_y=0 AND despawn=0 AND wp_spawns=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing Brent spawn group conflicts'; END IF;
 END IF;
 SELECT COUNT(*) INTO n FROM spawnentry WHERE spawngroupID=712091 FOR UPDATE;
 IF n=0 THEN INSERT INTO spawnentry(spawngroupID,npcID,chance) VALUES(712091,712091,100);
 ELSE
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing Brent spawn entries conflict'; END IF;
  SELECT COUNT(*) INTO n FROM spawnentry WHERE spawngroupID=712091 AND npcID=712091 AND chance=100 AND condition_value_filter=1 AND min_time=0 AND max_time=0 AND min_expansion=-1 AND max_expansion=-1 AND content_flags IS NULL AND content_flags_disabled IS NULL;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing Brent spawn entry policy differs'; END IF;
 END IF;
 SELECT COUNT(*) INTO n FROM spawn2 WHERE id=138007 AND zone='neighborhood' AND version=0 AND x=2015.625 AND y=-2849.125 AND z=3.25 FOR UPDATE;
 IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing merchant zone source differs'; END IF;
 SELECT COUNT(*) INTO n FROM spawn2 WHERE id=712091 OR spawngroupID=712091 FOR UPDATE;
 UPDATE spawn2 SET x=2050,y=-2700,z=2,heading=0 WHERE id=712091 AND spawngroupID=712091 AND zone='neighborhood' AND version=0 AND x=2065 AND y=-2825 AND z=3 AND heading=240;
 IF n=0 THEN
  CREATE TEMPORARY TABLE housing_service_spawn_stage LIKE spawn2;
  INSERT INTO housing_service_spawn_stage SELECT * FROM spawn2 WHERE id=138007;
  UPDATE housing_service_spawn_stage SET id=712091,spawngroupID=712091,x=2050,y=-2700,z=2,heading=0,pathgrid=0,_condition=0,cond_value=1,animation=0;
  INSERT INTO spawn2 SELECT * FROM housing_service_spawn_stage;
  DROP TEMPORARY TABLE housing_service_spawn_stage;
 ELSE
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing Brent spawnpoint conflicts'; END IF;
  SELECT COUNT(*) INTO n FROM spawn2 WHERE id=712091 AND spawngroupID=712091 AND zone='neighborhood' AND version=0 AND x=2050 AND y=-2700 AND z=2 AND heading=0 AND pathgrid=0 AND _condition=0 AND cond_value=1 AND animation=0;
  IF n<>1 THEN SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Housing Brent spawnpoint policy differs'; END IF;
 END IF;
 COMMIT;
END//
CALL housing_service_vendor_20261021()//
DROP PROCEDURE housing_service_vendor_20261021//
DELIMITER ;

-- ==== [87/89] 86__040_complete_item_payload_receipts.sql ====
-- Complete RoF2 bag payloads can contain up to 200 children.
-- Individual canonical rows remain MEDIUMBLOB; aggregate receipts and HEX
-- witnesses may repeat that capsule. Widen without rewriting historical bytes.
-- Apply after ALL prior housing schema and lifecycle/layout extensions.
ALTER TABLE housing_live_item_receipts MODIFY COLUMN binding_blob LONGBLOB NOT NULL;
ALTER TABLE housing_live_item_receipts MODIFY COLUMN after_blob LONGBLOB NULL;
ALTER TABLE housing_inventory_death_reconciliations MODIFY COLUMN outcome_blob LONGBLOB NULL;
ALTER TABLE housing_layout_inventory_batches MODIFY COLUMN binding_blob LONGBLOB NOT NULL;
ALTER TABLE housing_layout_inventory_batches MODIFY COLUMN outcome_blob LONGBLOB NOT NULL;
ALTER TABLE housing_layout_mixed_batches MODIFY COLUMN binding_blob LONGBLOB NOT NULL;
ALTER TABLE housing_layout_mixed_batches MODIFY COLUMN outcome_blob LONGBLOB NOT NULL;
ALTER TABLE housing_live_pose_moves MODIFY COLUMN binding_blob LONGBLOB NOT NULL;
ALTER TABLE housing_live_pose_moves MODIFY COLUMN outcome_blob LONGBLOB NOT NULL;
ALTER TABLE housing_ownership_transfer_receipts MODIFY COLUMN binding_blob LONGBLOB NOT NULL;
ALTER TABLE housing_ownership_transfer_receipts MODIFY COLUMN outcome_blob LONGBLOB NOT NULL;
ALTER TABLE housing_live_transfer_receipts MODIFY COLUMN binding_blob LONGBLOB NOT NULL;
ALTER TABLE housing_live_vault_transfers MODIFY COLUMN binding_blob LONGBLOB NOT NULL;
ALTER TABLE housing_house_inventory_receipts MODIFY COLUMN binding_blob LONGBLOB NOT NULL;
ALTER TABLE housing_house_inventory_receipts MODIFY COLUMN outcome_blob LONGBLOB NOT NULL;
ALTER TABLE housing_house_swap_receipts MODIFY COLUMN outcome_blob LONGBLOB NOT NULL;
ALTER TABLE housing_return_settlement_items MODIFY COLUMN source_blob LONGBLOB NOT NULL;
ALTER TABLE housing_return_settlement_items MODIFY COLUMN delivery_blob LONGBLOB NOT NULL;
ALTER TABLE housing_offline_return_items MODIFY COLUMN state_before LONGBLOB NOT NULL;
ALTER TABLE housing_return_parcels MODIFY COLUMN source_state LONGBLOB NOT NULL;
ALTER TABLE housing_inactivity_packings MODIFY COLUMN before_blob LONGBLOB NOT NULL;
ALTER TABLE housing_inactivity_packings MODIFY COLUMN after_blob LONGBLOB NOT NULL;
ALTER TABLE housing_guild_inactivity_packings MODIFY COLUMN before_blob LONGBLOB NOT NULL;
ALTER TABLE housing_guild_inactivity_packings MODIFY COLUMN after_blob LONGBLOB NOT NULL;
ALTER TABLE housing_inactivity_deliveries MODIFY COLUMN cargo_blob LONGBLOB NOT NULL;
ALTER TABLE housing_guild_inactivity_deliveries MODIFY COLUMN cargo_blob LONGBLOB NOT NULL;
ALTER TABLE housing_upkeep_cycle_scopes MODIFY COLUMN proof_blob LONGBLOB NOT NULL;
ALTER TABLE housing_catalog_crate_upgrades MODIFY COLUMN bindings_blob LONGBLOB NOT NULL;
ALTER TABLE housing_crate_batch_receipts MODIFY COLUMN binding_blob LONGBLOB NOT NULL;
ALTER TABLE housing_crate_storage_receipts MODIFY COLUMN binding_blob LONGBLOB NOT NULL;

-- ==== [88/89] 87__2026_10_22_housing_palatial_front_exit.sql ====
-- Original RoF2 FrontEntrance mesh; reviewed XY/yaw, collision floor/lintel Z.
-- Explicit emulator switch-pose reconstruction; not a captured Live door record.
-- Server policy: type58 clickable exit, RoF2 mask64, parent-bound destination.
-- Source geometry and transform reviewed; no client asset changes.
DROP PROCEDURE IF EXISTS housing_palatial_front_exit_20261022;
DELIMITER $$
CREATE PROCEDURE housing_palatial_front_exit_20261022()
BEGIN
 DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
 START TRANSACTION;
 IF EXISTS(SELECT 1 FROM doors WHERE zone='guildhalllrg' AND version=0 AND doorid=1 AND
  (name<>'OBJ_FRONTENTRANCE' OR ABS(pos_x-88.89984894)>0.05 OR ABS(pos_y-0.68527031)>0.05 OR (ABS(pos_z+13.65774345)>0.05 AND ABS(pos_z-8.25539354)>0.05) OR heading<>384 OR opentype<>58 OR size<>100 OR client_version_mask<>64 OR dest_zone<>'NONE')) THEN
  SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Custom Palatial door1 conflicts with reviewed front entrance';
 END IF;
 INSERT INTO doors(doorid,zone,version,name,pos_x,pos_y,pos_z,heading,opentype,size,client_version_mask,dest_zone)
 SELECT 1,'guildhalllrg',0,'OBJ_FRONTENTRANCE',88.89984894,0.68527031,8.25539354,384,58,100,64,'NONE'
 WHERE NOT EXISTS(SELECT 1 FROM doors WHERE zone='guildhalllrg' AND version=0 AND doorid=1);
 UPDATE doors SET pos_z=8.25539354 WHERE zone='guildhalllrg' AND version=0 AND doorid=1 AND name='OBJ_FRONTENTRANCE' AND ABS(pos_z+13.65774345)<0.05;
 -- Only replace our known experimental labels; preserve operator names.
 UPDATE zone SET long_name='Palatial Guild Hall' WHERE zoneidnumber=737 AND version=0 AND short_name='guildhalllrg' AND long_name='EXPERIMENTAL original guildhalllrg interior';
 UPDATE zone SET long_name='Grand Guild Hall' WHERE zoneidnumber=738 AND version=0 AND short_name='guildhallsml' AND long_name='EXPERIMENTAL original guildhallsml interior';
 COMMIT;
END$$
DELIMITER ;
CALL housing_palatial_front_exit_20261022();
DROP PROCEDURE housing_palatial_front_exit_20261022;

-- ==== [89/89] 88__2026_10_22_housing_brimming_guild_marker_orientation.sql ====
-- Original OBP_GUILDSQUARE mesh reviewed with exact native rotation matrices.
-- Face the valley ramp; compensate the pivot to preserve the world XY bounds.
-- Legal region, prices, ownership and placed-item transforms are unchanged.
-- Idempotent: only the known old reconstructed marker transform is eligible.
UPDATE doors SET pos_x=pos_x-2.96590555516104,pos_y=pos_y+9.83795808445734,heading=MOD(heading+256,512)
WHERE zone='neighborhood' AND version=0 AND doorid=206 AND name='OBP_GUILDSQUARE'
 AND size=100 AND opentype=160 AND ABS(pos_x-571.65)<0.01 AND ABS(pos_y+2227.774825)<0.01 AND ABS(pos_z)<0.01 AND ABS(heading-508.940979004)<0.01;
)UHV607_22";
  s += R"UHV607_LATE0(
-- ============================================================================
-- 2026-12-27 -- late housing data repairs folded into v607 from their manual SQL
-- twins (these were only ever applied by hand on live, so an in-place upgrader
-- running the manifest would otherwise miss them):
--   utils/sql/20261225_housing_transfer_limit.sql
--   utils/sql/20261225_housing_trophy_waste.sql
--   utils/sql/20261225_housing_trophy_family.sql
--   utils/sql/20261225_roboboar_housing_pets.sql
--   utils/sql/20261226_housing_merchant_pet_metadata.sql
-- Idempotent (UPDATE / INSERT ... ON DUPLICATE KEY), run in the order above.
-- ============================================================================

-- ---- from 20261225_housing_transfer_limit.sql ----
-- 20261225_housing_transfer_limit.sql
--
-- Personal plot ownership transfer is implemented (OP_RealEstateTransfer / consent /
-- OwnershipTransfer::Service) but was disabled by policy: rule
-- Housing:ReviewedPersonalTransferLimit defaults to 0, and Service::Inspect/Transfer
-- returns UnreviewedLimit unless the limit is 1..3. In-game (21:33) the client never
-- even sent the 0x507f request because the player was not standing inside the plot;
-- the server also returns Unauthorized when the requester's position is not inside the
-- plot region (OwnershipTransfer::LockedSource -> ExteriorExit::Inside).
--
-- Review: the installed Sunrise purchase policy allows max_owned_plots = 3 for plot 69
-- (101 Market Street) and for 71 of the 75 plots (4 allow 1). Use 3 so transfer and
-- purchase agree. Applies after the next zone (re)start: rules are loaded at boot, or
-- live with '#rules setdb Housing:ReviewedPersonalTransferLimit 3' (zone-local until
-- the next restart).

UPDATE rule_values SET rule_value = '3'
 WHERE ruleset_id = 1 AND rule_name = 'Housing:ReviewedPersonalTransferLimit' AND rule_value = '0';

SELECT ruleset_id, rule_name, rule_value FROM rule_values WHERE rule_name = 'Housing:ReviewedPersonalTransferLimit';

-- ---- from 20261225_housing_trophy_waste.sql ----
-- 20261225_housing_trophy_waste.sql
--
-- Two data repairs behind the 'Trophy of the Waste is not read and not placeable' report:
--
-- 1) The trophy catalogue validator (common/housing/trophy_benefits_db.h) requires
--    tributes.unknown == COUNT(tribute_levels rows) for every source-backed benefit, or it
--    returns UnsupportedItem for the WHOLE catalogue. The v607 upstream seed
--    ([73] 73__trophy_supported_catalogue.sql) inserted level-95 tier rows for 213 and 216
--    on top of the v475 level-65 rows, leaving unknown=1 with two levels. On 2026-12-25
--    20:32 the trophy window's OP_RealEstateTrophyOpen logged 'Native trophy window open'
--    but no OP_RealEstateTrophyList/Timer was sent: the read failed. Drop the duplicate
--    level-95 rows (v475 chose the level-65 band for the personal trophies).
--
-- 2) Trophy of the Waste (item 68728) never got the treatment its siblings Landing (68727)
--    and Giant (68730) got in v474/v477: its item placement-profile block is all zero (so
--    the client cannot place it), and there is no tribute 214 / tribute_levels row,
--    no housing_trophy_benefit_sources row and no legacy nms_housing_trophy_benefits row.
--    Candidate values from trophy-catalogue-candidates.json: benefit 214, tier 1,
--    stat item 68734, cost 150, min level 95 -> use 65 like 213/216 (v475).
--    Placement profile is the same guarded copy from reference furniture 57681 as v477.
--
-- Idempotent: DELETE-guarded inserts and guarded UPDATE. Applied directly to live peq on
-- 2026-12-25 (a standalone twin; the custom migration manifest is left to the in-flight v611).

START TRANSACTION;

-- 1. drop the duplicate level-95 tier rows the v607 upstream seed re-added
DELETE FROM tribute_levels WHERE tribute_id IN (213,216) AND level = 95;

-- 2. placement profile for 68728 (same field list as v477)
UPDATE items dst JOIN items src ON src.id = 57681
SET dst.UNK013 = src.UNK013, dst.UNK014 = src.UNK014, dst.UNK120 = src.UNK120,
    dst.UNK224 = src.UNK224, dst.UNK228 = src.UNK228, dst.UNK229 = src.UNK229,
    dst.UNK230 = src.UNK230, dst.UNK231 = src.UNK231, dst.UNK233 = src.UNK233,
    dst.UNK237 = src.UNK237, dst.UNK238 = src.UNK238, dst.UNK240 = src.UNK240
WHERE dst.id = 68728 AND dst.UNK224 = 0 AND (dst.UNK228 = 0 OR dst.UNK228 IS NULL);

-- 3. legacy NMS trophy benefit row (free activation, level-65 band)
REPLACE INTO nms_housing_trophy_benefits
  (benefit_id, placed_item_id, name, min_level, favor_cost, stat_item_id)
VALUES (214, 68728, 'Trophy of the Waste', 65, 0, 68734);

-- 4. client tribute catalogue entry for benefit 214
DELETE FROM tributes WHERE id = 214 AND isguild = 0;
INSERT INTO tributes (id, unknown, name, descr, isguild) VALUES
  (214, 1, 'Trophy of the Waste',
   'Estate trophy: +5 mana regen and +40 spell damage while active. Requires a placed Trophy of the Waste.', 0);
DELETE FROM tribute_levels WHERE tribute_id = 214;
INSERT INTO tribute_levels (tribute_id, level, cost, item_id) VALUES (214, 65, 150, 68734);

-- 5. v607 benefit source row: puts benefit 214 into the TrophyBenefits catalogue
DELETE FROM housing_trophy_benefit_sources WHERE benefit_id = 214;
INSERT INTO housing_trophy_benefit_sources (benefit_id, placed_item_id, source_sha256, source_description)
VALUES (214, 68728, 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1',
  'Compatibility20261018: published effects/costs, reconstructed bindings; not authenticated2013');

COMMIT;

-- verification: expect tiers=1 for each of 213/214/216, profile 68728 UNK224=12,
-- 4 catalogue definitions (213,214,216), sources 4, tributes 214 unknown=1
SELECT t.id, t.unknown, COUNT(l.tribute_id) tiers FROM tributes t
  LEFT JOIN tribute_levels l ON l.tribute_id = t.id
  WHERE t.id IN (213,214,216) GROUP BY t.id, t.unknown ORDER BY t.id;
SELECT id, UNK224, UNK228, UNK229, UNK230, UNK231 FROM items WHERE id IN (68727,68728,68730) ORDER BY id;
SELECT s.benefit_id, s.placed_item_id, COUNT(l.tribute_id) tiers, t.unknown
  FROM housing_trophy_benefit_sources s JOIN tributes t ON t.id=s.benefit_id
  JOIN tribute_levels l ON l.tribute_id=t.id WHERE t.isguild=0
  GROUP BY s.benefit_id, s.placed_item_id, t.unknown ORDER BY s.benefit_id;

-- ---- from 20261225_housing_trophy_family.sql ----
-- 20261225_housing_trophy_family.sql
--
-- Completes the trophy catalogue after the Trophy of the Waste repair:
--   * the three remaining siblings of the 68727-68732 'Trophy of the ...' family
--     (68729 Caverns -> benefit 215, 68731 Tree -> 217, 68732 Breeding Grounds -> 218) were
--     never seeded (same gap as 68728: zero placement profile, no tribute/level/source/nms row).
--     Candidate values from trophy-catalogue-candidates.json (tier 1, stat items 68735/68737/
--     68738, costs 150/250/250); minimum level 65 like 213/214/216 (v475 band).
--   * the eight PEQ 'Trophy Benefit' items (benefits 90-97, placed_item = stat_item) kept
--     their v478 nms_housing_trophy_benefits / tributes / tribute_levels rows and item
--     profiles, but the v607 upstream import introduced housing_trophy_benefit_sources and
--     only seeded 111/213/216 there. Without a source row the new TrophyBenefits catalogue
--     never lists them. Add the eight missing source rows with the same compatibility digest.
--
-- Applied directly to live peq on 2026-12-25. Companion: 20261225_housing_trophy_waste.sql.

START TRANSACTION;

-- 1. placement profile for the three missing siblings (same guarded copy from 57681 as v477)
UPDATE items dst JOIN items src ON src.id = 57681
SET dst.UNK013 = src.UNK013, dst.UNK014 = src.UNK014, dst.UNK120 = src.UNK120,
    dst.UNK224 = src.UNK224, dst.UNK228 = src.UNK228, dst.UNK229 = src.UNK229,
    dst.UNK230 = src.UNK230, dst.UNK231 = src.UNK231, dst.UNK233 = src.UNK233,
    dst.UNK237 = src.UNK237, dst.UNK238 = src.UNK238, dst.UNK240 = src.UNK240
WHERE dst.id IN (68729,68731,68732) AND dst.UNK224 = 0 AND (dst.UNK228 = 0 OR dst.UNK228 IS NULL);

-- 2. legacy NMS trophy benefit rows (free activation, level-65 band)
REPLACE INTO nms_housing_trophy_benefits
  (benefit_id, placed_item_id, name, min_level, favor_cost, stat_item_id)
VALUES
  (215, 68729, 'Trophy of the Caverns', 65, 0, 68735),
  (217, 68731, 'Trophy of the Tree', 65, 0, 68737),
  (218, 68732, 'Trophy of the Breeding Grounds', 65, 0, 68738);

-- 3. client tribute catalogue entries
DELETE FROM tributes WHERE id IN (215,217,218) AND isguild = 0;
INSERT INTO tributes (id, unknown, name, descr, isguild) VALUES
  (215, 1, 'Trophy of the Caverns',
   'Estate trophy: +5 mana regen and +40 healing while active. Requires a placed Trophy of the Caverns.', 0),
  (217, 1, 'Trophy of the Tree',
   'Estate trophy: +20 heroic strength and +20 attack cap while active. Requires a placed Trophy of the Tree.', 0),
  (218, 1, 'Trophy of the Breeding Grounds',
   'Estate trophy: +20 heroic dexterity and +5 riposte while active. Requires a placed Trophy of the Breeding Grounds.', 0);
DELETE FROM tribute_levels WHERE tribute_id IN (215,217,218);
INSERT INTO tribute_levels (tribute_id, level, cost, item_id) VALUES
  (215, 65, 150, 68735),
  (217, 65, 250, 68737),
  (218, 65, 250, 68738);

-- 4. v607 benefit source rows for the three siblings
DELETE FROM housing_trophy_benefit_sources WHERE benefit_id IN (215,217,218);
INSERT INTO housing_trophy_benefit_sources (benefit_id, placed_item_id, source_sha256, source_description) VALUES
  (215, 68729, 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1', 'Compatibility20261018: published effects/costs, reconstructed bindings; not authenticated2013'),
  (217, 68731, 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1', 'Compatibility20261018: published effects/costs, reconstructed bindings; not authenticated2013'),
)UHV607_LATE0";
  s += R"UHV607_LATE1(  (218, 68732, 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1', 'Compatibility20261018: published effects/costs, reconstructed bindings; not authenticated2013');

-- 5. v607 benefit source rows for the eight Trophy Benefit items (benefits 90-97)
DELETE FROM housing_trophy_benefit_sources WHERE benefit_id BETWEEN 90 AND 97;
INSERT INTO housing_trophy_benefit_sources (benefit_id, placed_item_id, source_sha256, source_description)
SELECT b.benefit_id, b.placed_item_id, 'f4eee966b4ce20a590be206f1e523330b4516c7aac9d2e265436916a4075d0e1',
       'Compatibility20261018: PEQ Trophy Benefit items (v478); placed item is its own stat item'
FROM nms_housing_trophy_benefits b WHERE b.benefit_id BETWEEN 90 AND 97;

COMMIT;

-- verification: every source-backed personal benefit must have unknown == tier count and a resolvable stat item
SELECT s.benefit_id, s.placed_item_id, t.unknown, COUNT(l.tribute_id) tiers, COUNT(i.id) stat_items
  FROM housing_trophy_benefit_sources s JOIN tributes t ON t.id = s.benefit_id
  JOIN tribute_levels l ON l.tribute_id = t.id LEFT JOIN items i ON i.id = l.item_id
  WHERE t.isguild = 0 GROUP BY s.benefit_id, s.placed_item_id, t.unknown
  HAVING t.unknown <> COUNT(l.tribute_id) OR COUNT(i.id) <> COUNT(l.tribute_id);
-- expect zero rows above; then the catalogue:
SELECT COUNT(*) benefits, SUM(t.unknown) tiers FROM housing_trophy_benefit_sources s
  JOIN tributes t ON t.id = s.benefit_id WHERE t.isguild = 0;

-- ---- from 20261225_roboboar_housing_pets.sql ----
-- Roboboar mount family: restore the housing-pet metadata that only two
-- base items (42985 Shiny New Collapsible Roboboar, 77939 Collapsible Roboboar)
-- carried, across the chain/class base, Enchanted (+1,000,000) and Legendary
-- (+2,000,000) tiers. Same reviewed profile: race 472 CWR, size 7, yard pet.
-- Never touches kits/devices/tokens/upgrade parts.

UPDATE items SET UNK224=142, UNK225=0, UNK226=0, UNK227=0, UNK228=1065353216, UNK229=1065353216, UNK230=0, UNK231=-1 WHERE id IN (42985,42987,42988,43528,43529,43530,43533,43537,43541,43542,43545,43546,43549,43558,77939,97888,97889,97890,97891,1042985,1042987,1042988,1043528,1043529,1043530,1043533,1043537,1043541,1043542,1043545,1043546,1043549,1043558,2042985,2042987,2042988,2043528,2043529,2043530,2043533,2043537,2043541,2043542,2043545,2043546,2043549,2043558,9015133,9015134) AND Name LIKE '%Roboboar%' AND Name NOT REGEXP 'Kit|Device|Token|Parts|Polishing|Rusting|Upgrade';

INSERT INTO housing_native_npc_item_sources(item_id,housepet_filename,interactive_object,npc_respawn_interval,source_sha256,actor_height_bits) VALUES
(42987,UNHEX(HEX('pet_42987')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(42988,UNHEX(HEX('pet_42988')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43528,UNHEX(HEX('pet_43528')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43529,UNHEX(HEX('pet_43529')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43530,UNHEX(HEX('pet_43530')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43533,UNHEX(HEX('pet_43533')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43537,UNHEX(HEX('pet_43537')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43541,UNHEX(HEX('pet_43541')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43542,UNHEX(HEX('pet_43542')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43545,UNHEX(HEX('pet_43545')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43546,UNHEX(HEX('pet_43546')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43549,UNHEX(HEX('pet_43549')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(43558,UNHEX(HEX('pet_43558')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(97888,UNHEX(HEX('pet_97888')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(97889,UNHEX(HEX('pet_97889')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(97890,UNHEX(HEX('pet_97890')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(97891,UNHEX(HEX('pet_97891')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1042985,UNHEX(HEX('pet_1042985')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1042987,UNHEX(HEX('pet_1042987')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1042988,UNHEX(HEX('pet_1042988')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043528,UNHEX(HEX('pet_1043528')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043529,UNHEX(HEX('pet_1043529')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043530,UNHEX(HEX('pet_1043530')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043533,UNHEX(HEX('pet_1043533')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043537,UNHEX(HEX('pet_1043537')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043541,UNHEX(HEX('pet_1043541')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043542,UNHEX(HEX('pet_1043542')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043545,UNHEX(HEX('pet_1043545')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043546,UNHEX(HEX('pet_1043546')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043549,UNHEX(HEX('pet_1043549')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(1043558,UNHEX(HEX('pet_1043558')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2042985,UNHEX(HEX('pet_2042985')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2042987,UNHEX(HEX('pet_2042987')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2042988,UNHEX(HEX('pet_2042988')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043528,UNHEX(HEX('pet_2043528')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043529,UNHEX(HEX('pet_2043529')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043530,UNHEX(HEX('pet_2043530')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043533,UNHEX(HEX('pet_2043533')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043537,UNHEX(HEX('pet_2043537')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043541,UNHEX(HEX('pet_2043541')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043542,UNHEX(HEX('pet_2043542')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043545,UNHEX(HEX('pet_2043545')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043546,UNHEX(HEX('pet_2043546')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043549,UNHEX(HEX('pet_2043549')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(2043558,UNHEX(HEX('pet_2043558')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(9015133,UNHEX(HEX('pet_9015133')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
(9015134,UNHEX(HEX('pet_9015134')),0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0)
ON DUPLICATE KEY UPDATE housepet_filename=VALUES(housepet_filename), interactive_object=0, npc_respawn_interval=4500, source_sha256=VALUES(source_sha256), actor_height_bits=0;

INSERT IGNORE INTO nms_housing_placeable(item_id,added_by,added_at,pet_race,pet_gender,pet_size,pet_name,pet_yard_only) VALUES
(42987,0,NULL,472,2,7,'Pet',0),
(42988,0,NULL,472,2,7,'Pet',0),
(43528,0,NULL,472,2,7,'Pet',0),
(43529,0,NULL,472,2,7,'Pet',0),
(43530,0,NULL,472,2,7,'Pet',0),
(43533,0,NULL,472,2,7,'Pet',0),
(43537,0,NULL,472,2,7,'Pet',0),
(43541,0,NULL,472,2,7,'Pet',0),
(43542,0,NULL,472,2,7,'Pet',0),
(43545,0,NULL,472,2,7,'Pet',0),
(43546,0,NULL,472,2,7,'Pet',0),
(43549,0,NULL,472,2,7,'Pet',0),
(43558,0,NULL,472,2,7,'Pet',0),
(97888,0,NULL,472,2,7,'Pet',0),
(97889,0,NULL,472,2,7,'Pet',0),
(97890,0,NULL,472,2,7,'Pet',0),
(97891,0,NULL,472,2,7,'Pet',0),
(1042985,0,NULL,472,2,7,'Pet',0),
(1042987,0,NULL,472,2,7,'Pet',0),
(1042988,0,NULL,472,2,7,'Pet',0),
(1043528,0,NULL,472,2,7,'Pet',0),
(1043529,0,NULL,472,2,7,'Pet',0),
(1043530,0,NULL,472,2,7,'Pet',0),
(1043533,0,NULL,472,2,7,'Pet',0),
(1043537,0,NULL,472,2,7,'Pet',0),
(1043541,0,NULL,472,2,7,'Pet',0),
(1043542,0,NULL,472,2,7,'Pet',0),
(1043545,0,NULL,472,2,7,'Pet',0),
(1043546,0,NULL,472,2,7,'Pet',0),
(1043549,0,NULL,472,2,7,'Pet',0),
(1043558,0,NULL,472,2,7,'Pet',0),
(2042985,0,NULL,472,2,7,'Pet',0),
(2042987,0,NULL,472,2,7,'Pet',0),
(2042988,0,NULL,472,2,7,'Pet',0),
(2043528,0,NULL,472,2,7,'Pet',0),
(2043529,0,NULL,472,2,7,'Pet',0),
(2043530,0,NULL,472,2,7,'Pet',0),
(2043533,0,NULL,472,2,7,'Pet',0),
(2043537,0,NULL,472,2,7,'Pet',0),
(2043541,0,NULL,472,2,7,'Pet',0),
(2043542,0,NULL,472,2,7,'Pet',0),
(2043545,0,NULL,472,2,7,'Pet',0),
(2043546,0,NULL,472,2,7,'Pet',0),
(2043549,0,NULL,472,2,7,'Pet',0),
(2043558,0,NULL,472,2,7,'Pet',0),
)UHV607_LATE1";
  s += R"UHV607_LATE2((9015133,0,NULL,472,2,7,'Pet',0),
(9015134,0,NULL,472,2,7,'Pet',0);

-- ---- from 20261226_housing_merchant_pet_metadata.sql ----
-- Housing pets sold by Gebsle Nogflop (merchant 712023, Sunrise Hills):
-- the 28 remaining stock items had UNK224=142 (placeable) but no housing
-- NPC source row and no NpcReviewedBindings entry, so NpcRuntime::Cached
-- returned nullopt -> KnownFurniture false -> Begin rejected at
-- source-model-guid with result 9 ('The item was not found at the
-- specified location. ... out of sync with the zone').
--
-- Add the reviewed NPC source rows for the complete merchant stock.
-- Convention (all existing pet rows): housepet_filename='pet_<id>',
-- interactive_object=0, npc_respawn_interval=4500, actor_height_bits=0,
-- shared NpcReviewedBindings::SourceSha256 digest. The matching Binding
-- rows are in common/housing/npc_reviewed_item_bindings.h.
--
-- item ids / actor prefixes / sizes (see housing-h5-handoff.md):
--  107135 Scrounging Rat        BUU 269 g2 size 3
--  107136 Dirty Rat             RAT 36  g2 size 4
--  107137 Fabled Icerat         RTN 415 g2 size 4
--  107138-141 bunnies           BNY 668 g2 size 3
--  107142 Shik`Nar Spawn        SKN 199 g2 size 2
--  107143-145 crawler/spiders   SPI 38  g2 size 2
--  107146-151 Aviak family      AVI 13  g2 size 5-12
--  107153-155 bears             BEA 43  g2 size 4
--  107156-157 Worgs             WOR 580 g2 size 3 / 1.5
--  107158 Haze Panther          PUM 76  g2 size 8 (race 439 has no model prefix)
--  107160 Icefall Leopard       PUM 76  g2 size 9 (race 439 has no model prefix)
--  107162 Timorous Tigeraptor   RAP 163 g2 size 10
--  107164 Obstructive Werewolf  WER 14  g2 size 6 (UNK224=6: interiors only)
--  107165 Friendly Canine       WOL 42  g2 size 6
--  107167 Desert Coyote         WOL 42  g2 size 6 (UNK224=12: personal only)
--
-- Twin of the header edit in the same commit; the live peq database was
-- updated in place, then shared items regenerated before the zone restart.
-- Applied 2026-12-26. There is no schema or gate bump (data-only).

INSERT INTO housing_native_npc_item_sources
  (item_id, housepet_filename, interactive_object, npc_respawn_interval, source_sha256, actor_height_bits)
VALUES
  (107135,'pet_107135',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107136,'pet_107136',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107137,'pet_107137',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107138,'pet_107138',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107139,'pet_107139',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107140,'pet_107140',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107141,'pet_107141',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107142,'pet_107142',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107143,'pet_107143',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107144,'pet_107144',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107145,'pet_107145',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107146,'pet_107146',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107147,'pet_107147',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107148,'pet_107148',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107149,'pet_107149',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107150,'pet_107150',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107151,'pet_107151',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107153,'pet_107153',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107154,'pet_107154',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107155,'pet_107155',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107156,'pet_107156',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107157,'pet_107157',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107158,'pet_107158',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107160,'pet_107160',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107162,'pet_107162',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107164,'pet_107164',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107165,'pet_107165',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0),
  (107167,'pet_107167',0,4500,UNHEX('4367281d3ea244b1f8eba86d5f8428535b0eb698f9cde375f822223444f74a00'),0)
ON DUPLICATE KEY UPDATE
  housepet_filename=VALUES(housepet_filename), interactive_object=VALUES(interactive_object),
  npc_respawn_interval=VALUES(npc_respawn_interval), source_sha256=VALUES(source_sha256),
  actor_height_bits=VALUES(actor_height_bits);

-- Expected after apply: 28 new rows, total housing_native_npc_item_sources = 469 + 28 = 497.
-- (was 469 before this change: 462 existing pet rows + 7 service rows).
)UHV607_LATE2";
  return s;
}();
