#include <filesystem>
#include <set>
#include "database_update.h"
#include "../eqemu_logsys.h"
#include "../database.h"
#include "../database_schema.h"
#include "../strings.h"
#include "../rulesys.h"
#include "../http/httplib.h"

#include "database_update_manifest.cpp"
#include "database_update_manifest_custom.cpp"
#include "database_update_manifest_bots.cpp"
#include "database_dump_service.h"
#include "fork_schema_fixes.h"
#include "fork_bot_tables.inc"

constexpr int BREAK_LENGTH = 70;

void DatabaseUpdate::BackupOnce()
{
	if (m_skip_backup || m_backup_attempted) {
		return;
	}
	DatabaseDumpService dump;
	dump.SetDumpAllTables(true);
	dump.SetDumpWithCompression(true);
	dump.SetDumpTimeoutMinutes(m_dump_timeout_minutes);
	dump.SetFailOnDumpFailure(m_fail_on_dump_failure);
	dump.DatabaseDump();
	m_backup_attempted = true;
}

// Table changes the database release lacks. They cannot run inside a migration
// transaction: a table change commits on its own.
bool DatabaseUpdate::ApplyForkSchemaFixes()
{
	auto *db = m_database;
	for (const auto &f : kForkSchemaFixes) {
		auto pending = db->QueryDatabase(f.pending);
		if (!pending.Success()) {
			LogError("Fork schema check [{}] failed [{}]", f.table, pending.ErrorMessage());
			return false;
		}
		if (!pending.RowCount()) {
			LogInfo("Fork schema fix [{}] in place", f.table);
			continue;
		}
		if (!f.blocked.empty()) {
			auto blocked = db->QueryDatabase(f.blocked);
			if (!blocked.Success()) {
				LogError("Fork schema check [{}] failed [{}]", f.table, blocked.ErrorMessage());
				return false;
			}
			if (blocked.RowCount()) {
				LogWarning("Fork schema fix [{}] left alone, the table has rows in its old layout. See F154 in docs/fork-remaining-fixes-2026-12.md", f.table);
				continue;
			}
		}
		if (m_fail_on_dump_failure) {
			BackupOnce();
		}
		// Never repeat a table change after a lost connection.
		auto repair = db->QueryDatabase(f.repair, false);
		if (!repair.Success()) {
			LogError("Fork schema fix [{}] failed [{}]", f.table, repair.ErrorMessage());
			return false;
		}
		pending = db->QueryDatabase(f.pending);
		if (!pending.Success() || pending.RowCount()) {
			LogError("Fork schema fix [{}] had no effect [{}]", f.table, pending.ErrorMessage());
			return false;
		}
		LogInfo("Fork schema fix [{}] applied", f.table);
	}
	return true;
}

// A database release carries no bot tables, so with Bots:Enabled on the first bot migration
// failed and World stopped at every start (F156). Create them from the copy built into the
// server. The bot migrations then bring them up to date.
//
// Ported from Russianranger/Triptych-Triumvirate (F156, commit 1479c5481). The bootstrap SQL
// is embedded by utils/scripts/generate_fork_data_fixes.py from
// utils/sql/bot_tables_bootstrap.sql; see that script to regenerate the include.
bool DatabaseUpdate::CreateBotTables()
{
	auto *db = m_database;

	// This version marks a setup in progress. Zones do not start before the migrations are
	// through, so what an interrupted setup left holds nobody's bots, and it starts over.
	constexpr int SETTING_UP = 1;

	// A failed query must not pass for a world without bots.
	auto found = db->QueryDatabase("SHOW TABLES LIKE 'bot%'");
	if (!found.Success()) {
		LogError("Cannot look for the bot tables [{}]", found.ErrorMessage());
		return false;
	}
	std::set<std::string> tables;
	for (auto row = found.begin(); row != found.end(); ++row) {
		tables.insert(row[0]);
	}

	const bool exists      = tables.count("bot_data") > 0;
	bool       interrupted = GetDatabaseVersions().bots_database_version == SETTING_UP;
	if (exists && interrupted) {
		auto bots = db->QueryDatabase("SELECT 1 FROM `bot_data` LIMIT 1");
		interrupted = bots.Success() && !bots.RowCount();
	}
	if (exists && !interrupted) {
		return true;
	}

	LogInfo("Setting up the bot tables{}", interrupted ? " again, the last time was interrupted" : "");

	std::vector<std::string> statements = {
		"SET FOREIGN_KEY_CHECKS = 0", // the tables refer to later ones
		fmt::format("UPDATE `db_version` SET `bots_version` = {}", SETTING_UP),
	};
	if (interrupted) {
		for (const auto &table : DatabaseSchema::GetBotTables()) {
			statements.emplace_back(fmt::format("DROP TABLE IF EXISTS `{}`", table));
		}
	}
	for (const auto &t : kForkBotTables) {
		if (interrupted || !tables.count(t.name)) {
			statements.emplace_back(t.create);
			statements.insert(statements.end(), t.rows.begin(), t.rows.end());
		}
	}

	bool ok = true;
	for (const auto &sql : statements) {
		// Never repeat a table change after a lost connection.
		auto result = db->QueryDatabase(sql, false);
		if (!result.Success()) {
			LogError("Cannot set up the bot tables [{}] at [{}]", result.ErrorMessage(), sql.substr(0, 80));
			ok = false;
			break;
		}
	}
	db->QueryDatabase("SET FOREIGN_KEY_CHECKS = 1");
	return ok;
}

DatabaseVersion DatabaseUpdate::GetDatabaseVersions()
{
	auto results = m_database->QueryDatabase("SELECT `version`, `bots_version`, `custom_version` FROM `db_version` LIMIT 1");
	if (!results.Success() || !results.RowCount()) {
		LogError("Failed to read from [db_version] table!");
		return DatabaseVersion{};
	}

	auto r = results.begin();

	return DatabaseVersion{
		.server_database_version = Strings::ToInt(r[0]),
		.bots_database_version = Strings::ToInt(r[1]),
		.custom_database_version = Strings::ToInt(r[2]),
	};
}

DatabaseVersion DatabaseUpdate::GetBinaryDatabaseVersions()
{
	return DatabaseVersion{
		.server_database_version = CURRENT_BINARY_DATABASE_VERSION,
		.bots_database_version = (RuleB(Bots, Enabled) ? CURRENT_BINARY_BOTS_DATABASE_VERSION : 0),
		.custom_database_version = CUSTOM_BINARY_DATABASE_VERSION,
	};
}

// the amount of versions we look-back to ensure we have all migrations
// we may not want to force these, but just warn about the look-backs
constexpr int LOOK_BACK_AMOUNT = 10;

// this check will take action
bool DatabaseUpdate::CheckDbUpdates()
{
	m_backup_attempted = false;
	InjectCustomVersionColumn();
	InjectBotsVersionColumn();
	// F156 (Russianranger/Triptych-Triumvirate): with Bots:Enabled on, set up the bot
	// tables before the bot migrations run on them. A failed setup leaves the rule alone.
	if (RuleB(Bots, Enabled) && !CreateBotTables()) {
		return false;
	}
	auto v = GetDatabaseVersions();
	auto b = GetBinaryDatabaseVersions();
	if (CheckVersionsUpToDate(v, b)) {
		if (!ApplyForkSchemaFixes()) {
			LogError("Fatal | Database schema repairs failed to run");
			LogError("Fatal | Shutting down");
			std::exit(1);
		}
		return true;
	}

	if (UpdateManifest(manifest_entries, v.server_database_version, b.server_database_version)) {
		LogInfo(
			"Updates ran successfully, setting database version to [{}] from [{}]",
			b.server_database_version,
			v.server_database_version
		);
		if (!m_database->QueryDatabase(fmt::format("UPDATE `db_version` SET `version` = {}", b.server_database_version)).Success()) {
			return false;
		}
	}

	if (UpdateManifest(manifest_entries_custom, v.custom_database_version, b.custom_database_version)) {
		LogInfo(
			"Updates ran successfully, setting database version to [{}] from [{}]",
			b.custom_database_version,
			v.custom_database_version
		);
		if (!m_database->QueryDatabase(fmt::format("UPDATE `db_version` SET `custom_version` = {}", b.custom_database_version)).Success()) {
			return false;
		}
	}

	if (b.bots_database_version > 0) {
		if (UpdateManifest(bot_manifest_entries, v.bots_database_version, b.bots_database_version)) {
			LogInfo(
				"Updates ran successfully, setting database version to [{}] from [{}]",
				b.bots_database_version,
				v.bots_database_version
			);
			if (!m_database->QueryDatabase(
				fmt::format(
					"UPDATE `db_version` SET `bots_version` = {}",
					b.bots_database_version
				)
			).Success()) {
				return false;
			}
		}
	}
	if (!ApplyForkSchemaFixes()) {
		LogError("Fatal | Database schema repairs failed to run");
		LogError("Fatal | Shutting down");
		std::exit(1);
	}
	return true;
}

std::string DatabaseUpdate::GetQueryResult(const ManifestEntry& e)
{
	auto results = (e.content_schema_update ? m_content_database : m_database)->QueryDatabase(e.check);

	std::vector<std::string> result_lines = {};

	for (auto row = results.begin(); row != results.end(); ++row) {
		std::vector<std::string> cols;

		int field_count = results.ColumnCount();
		cols.reserve(field_count);
		for (int i = 0; i < field_count; ++i) {
			if (row[i] != nullptr) {
				cols.emplace_back(row[i]);
			}
		}

		result_lines.emplace_back(Strings::Join(cols, " "));
	}

	return Strings::Join(result_lines, "\n");
}

bool DatabaseUpdate::ShouldRunMigration(ManifestEntry &e, std::string query_result)
{
	std::string r = Strings::Trim(query_result);
	if (e.condition == "contains") {
		return Strings::Contains(r, e.match);
	}
	else if (e.condition == "match") {
		return r == e.match;
	}
	else if (e.condition == "missing") {
		return !Strings::Contains(r, e.match);
	}
	else if (e.condition == "empty") {
		return r.empty();
	}
	else if (e.condition == "not_empty") {
		return !r.empty();
	}

	return false;
}

// check if we are running in a terminal
bool is_atty()
{
#ifdef _WINDOWS
	return ::_isatty(_fileno(stdin));
#else
	return isatty(fileno(stdin));
#endif
}

// return true if we ran updates
bool DatabaseUpdate::UpdateManifest(
	std::vector<ManifestEntry> entries,
	int version_low,
	int version_high
)
{
	std::vector<int> missing_migrations = {};
	if (version_low != version_high) {

		EQEmuLogSys::Instance()->DisableMySQLErrorLogs();
		bool force_interactive = false;
		for (int version = version_low + 1; version <= version_high; ++version) {
			for (auto &e: entries) {
				if (e.version == version) {
					bool        has_migration = true;
					std::string r             = GetQueryResult(e);
					if (ShouldRunMigration(e, r)) {
						has_migration = false;
						missing_migrations.emplace_back(e.version);
					}

					std::string prefix = fmt::format(
						"[{}]",
						has_migration ? "ok" : "missing"
					);

					LogInfo(
						"[{}] {:>10} | [{}]",
						e.version,
						prefix,
						e.description
					);

					if (!has_migration && e.force_interactive) {
						force_interactive = true;
					}
				}
			}
		}
		EQEmuLogSys::Instance()->EnableMySQLErrorLogs();
		LogInfo("{}", Strings::Repeat("-", BREAK_LENGTH));

		if (!missing_migrations.empty() && m_skip_backup) {
			LogInfo("Skipping database backup");
		}
		else if (!missing_migrations.empty()) {
			LogInfo("Automatically backing up database before applying updates");
			LogInfo("{}", Strings::Repeat("-", BREAK_LENGTH));
			BackupOnce();
			LogInfo("{}", Strings::Repeat("-", BREAK_LENGTH));
		}

		if (!missing_migrations.empty()) {
			LogInfo("Running database migrations. Please wait...");
			LogInfo("{}", Strings::Repeat("-", BREAK_LENGTH));
		}

		if (force_interactive && !std::getenv("FORCE_INTERACTIVE")) {
			LogInfo("{}", Strings::Repeat("-", BREAK_LENGTH));
			LogInfo("Some migrations require user input. Running interactively");
			LogInfo("This is usually due to a major change that could cause data loss");
			LogInfo("Your server is automatically backed up before these updates are applied");
			LogInfo("but you should also make sure you take a backup prior to running this update");
			LogInfo("Would you like to run this update? [y/n] (Timeout 60s)");
			LogInfo("{}", Strings::Repeat("-", BREAK_LENGTH));

			// user input
			std::string input;
			bool        gave_input        = false;
			time_t      start_time        = time(nullptr);
			time_t      wait_time_seconds = 60;

			// spawn a concurrent thread that waits for input from std::cin
			std::thread t1(
				[&]() {
					std::cin >> input;
					gave_input = true;
				}
			);
			t1.detach();

			// check the inputReceived flag once every 50ms for 10 seconds
			while (time(nullptr) < start_time + wait_time_seconds && !gave_input) {
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
			}

			// prompt for user skip
			if (Strings::Trim(input) != "y") {
				LogInfo("Exiting due to user input");
				std::exit(1);
			}
		}

		for (auto &m: missing_migrations) {
			for (auto &e: entries) {
				if (e.version == m) {
					bool errored_migration = false;

					auto r = (e.content_schema_update ? m_content_database : m_database)->QueryDatabaseMulti(e.sql);

					// ignore empty query result "errors"
					if (r.ErrorNumber() != 1065 && !r.ErrorMessage().empty()) {
						LogError("(#{}) [{}]", r.ErrorNumber(), r.ErrorMessage());
						errored_migration = true;

						LogInfo("Required database update failed. This could be a problem");

						// if terminal attached then prompt for skip
						if (is_atty()) {
							LogInfo("Would you like to skip this update? [y/n] (Timeout 60s)");

							// user input
							std::string input;
							bool        gave_input        = false;
							time_t      start_time        = time(nullptr);
							time_t      wait_time_seconds = 60;

							// spawn a concurrent thread that waits for input from std::cin
							std::thread t1(
								[&]() {
									std::cin >> input;
									gave_input = true;
								}
							);
							t1.detach();

							// check the inputReceived flag once every 50ms for 10 seconds
							while (time(nullptr) < start_time + wait_time_seconds && !gave_input) {
								std::this_thread::sleep_for(std::chrono::milliseconds(50));
							}

							// prompt for user skip
							if (Strings::Trim(input) == "y") {
								errored_migration = false;
								LogInfo("Skipping update [{}] [{}]", e.version, e.description);
							}
						} else {
							errored_migration = true;
							LogInfo("Skipping update [{}] [{}]", e.version, e.description);
						}
					}

					LogInfo(
						"[{}] [{}] [{}]",
						e.version,
						e.description,
						(errored_migration ? "error" : "ok")
					);

					if (errored_migration) {
						LogError("Fatal | Database migration [{}] failed to run", e.description);
						LogError("Fatal | Shutting down");
						std::exit(1);
					}
				}
			}
		}

		LogInfo("{}", Strings::Repeat("-", BREAK_LENGTH));

		return true;
	}

	return false;
}

DatabaseUpdate *DatabaseUpdate::SetDatabase(Database *db)
{
	m_database = db;

	return this;
}

DatabaseUpdate *DatabaseUpdate::SetContentDatabase(Database *db)
{
	m_content_database = db;

	return this;
}

DatabaseUpdate *DatabaseUpdate::SetSkipBackup(bool skip)
{
	m_skip_backup = skip;

	return this;
}

DatabaseUpdate *DatabaseUpdate::SetDumpTimeoutMinutes(int minutes)
{
	m_dump_timeout_minutes = minutes;

	return this;
}

DatabaseUpdate *DatabaseUpdate::SetFailOnDumpFailure(bool fail)
{
	m_fail_on_dump_failure = fail;

	return this;
}

bool DatabaseUpdate::CheckVersionsUpToDate(DatabaseVersion v, DatabaseVersion b)
{
	LogInfo("{}", Strings::Repeat("-", BREAK_LENGTH));

	LogInfo(
		"{:>8} | database [{}] binary [{}] {}",
		"Server",
		v.server_database_version,
		b.server_database_version,
		(v.server_database_version == b.server_database_version) ? "up to date" : "checking updates"
	);

	if (RuleB(Bots, Enabled) && b.bots_database_version > 0) {
		LogInfo(
			"{:>8} | database [{}] binary [{}] {}",
			"Bots",
			v.bots_database_version,
			b.bots_database_version,
			(v.bots_database_version == b.bots_database_version) ? "up to date" : "checking updates"
		);
	}

	if (b.custom_database_version > 0) {
		LogInfo(
			"{:>8} | database [{}] binary [{}] {}",
			"Custom",
			v.custom_database_version,
			b.custom_database_version,
			(v.custom_database_version == b.custom_database_version) ? "up to date" : "checking updates"
		);
	}

	LogInfo("{:>8} | [server.auto_database_updates] [<green>true]", "Config");

	LogInfo("{}", Strings::Repeat("-", BREAK_LENGTH));

	// server database version is required
	bool server_up_to_date = v.server_database_version >= b.server_database_version;
	// bots database version is optional, if not enabled then it is always up-to-date
	bool bots_up_to_date   = RuleB(Bots, Enabled) ? v.bots_database_version >= b.bots_database_version : true;

	// custom database version is optional, if not enabled then it is always up-to-date
	bool custom_up_to_date = v.custom_database_version >= b.custom_database_version;

	return server_up_to_date && bots_up_to_date && custom_up_to_date;
}

// checks to see if there are pending updates
// used by zone to prevent launch or boot loop until updates are applied
bool DatabaseUpdate::HasPendingUpdates()
{
	auto v = GetDatabaseVersions();
	auto b = GetBinaryDatabaseVersions();

	return !CheckVersionsUpToDate(v, b);
}

void DatabaseUpdate::InjectBotsVersionColumn()
{
	auto r = m_database->QueryDatabase("show columns from db_version where Field like '%bots_version%'");
	if (r.RowCount() == 0) {
		m_database->QueryDatabase("ALTER TABLE db_version ADD bots_version int(11) DEFAULT '0' AFTER version");
	}
}

void DatabaseUpdate::InjectCustomVersionColumn()
{
	auto results = m_database->QueryDatabase("SHOW COLUMNS FROM `db_version` LIKE 'custom_version'");
	if (!results.Success() || results.RowCount() == 0) {
		LogInfo("Adding custom_version column to db_version table");
		m_database->QueryDatabase("ALTER TABLE `db_version` ADD COLUMN `custom_version` INT(11) UNSIGNED NOT NULL DEFAULT 0");
	}
}
