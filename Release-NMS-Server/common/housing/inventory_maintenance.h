#ifndef EQEMU_HOUSING_INVENTORY_MAINTENANCE_H
#define EQEMU_HOUSING_INVENTORY_MAINTENANCE_H
// Header-only shared maintenance/diagnostics for housing inventory recovery.
//
// This file deliberately exposes only pure formatting/classification helpers plus
// read-only inspection helpers: it never mutates the database and never accepts or
// returns claim tokens/client_key values. The operator CLI owns all mutations.
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <tlhelp32.h>
#elif defined(__linux__)
#include <filesystem>
#include <fstream>
#include <system_error>
#endif

#include <mysqld_error.h>
#include "../database.h"
#include "../shared_core/coin_pending_guard.h"
#include "../shared_core/pending_operations.h"

namespace Housing::InventoryMaintenance {

// ---------------------------------------------------------------------------
// Exit codes (stable CLI contract; see inventory_recovery_cli.cpp usage text).
// ---------------------------------------------------------------------------
enum class ExitCode : int {
	Clean                 = 0,  // clean audit / successful release / help
	Usage                 = 2,  // invalid arguments / bad process key
	ConfigOrGate          = 3,  // config load, database connect, activation gate
	QueryFailure          = 4,  // DB/schema inspection query failed
	ReconcileFailure      = 5,  // supervised reconcile or offline transaction failed/rolled back
	Unexpected            = 6,  // supervisory/unexpected exception
	LiveWriters           = 7,  // writer process(es) present or quiescence not provable
	AuditBlockersFound    = 10, // read-only audit found DB-state blockers
	OfflineReleaseRefused = 11, // offline release refused due to DB-state blockers/mismatch
};

// ---------------------------------------------------------------------------
// Writer process recognition. These are pure functions and case-insensitive on
// the exact basename; world.exe, eqlaunch.exe and zone.exe all count as unsafe
// for offline maintenance. Non-exact names (world, myworld.exe, zone.exe.bak)
// are not matched.
// ---------------------------------------------------------------------------
enum class WriterImageKind { None = 0, World, EqLaunch, Zone };

inline WriterImageKind ClassifyInventoryMaintenanceWriterImage(std::string image)
{
	const auto slash = image.find_last_of("/\\");
	if (slash != std::string::npos) {
		image.erase(0, slash + 1);
	}
	for (char &c : image) {
		if (c >= 'A' && c <= 'Z') {
			c = static_cast<char>(c - 'A' + 'a');
		}
	}
	if (image == "world.exe") return WriterImageKind::World;
	if (image == "eqlaunch.exe") return WriterImageKind::EqLaunch;
	if (image == "zone.exe") return WriterImageKind::Zone;
	return WriterImageKind::None;
}

// True only for an exact, case-insensitive basename match against world.exe,
// eqlaunch.exe or zone.exe (path prefixes are ignored; suffix variants are not).
inline bool IsInventoryMaintenanceWriterImage(std::string image)
{
	return ClassifyInventoryMaintenanceWriterImage(std::move(image)) != WriterImageKind::None;
}

struct WriterProcess {
	uint32_t pid = 0;
	std::string image;
	WriterImageKind kind = WriterImageKind::None;
};

struct WriterScan {
	bool enumeration_ok = false;
	std::vector<WriterProcess> writers;
	bool HasWriters() const { return !writers.empty(); }
};

namespace Detail {
inline int WriterKindOrder(WriterImageKind kind)
{
	switch (kind) {
	case WriterImageKind::World: return 0;
	case WriterImageKind::EqLaunch: return 1;
	case WriterImageKind::Zone: return 2;
	default: return 3;
	}
}

inline void SortWriters(std::vector<WriterProcess> &writers)
{
	std::sort(writers.begin(), writers.end(), [](const WriterProcess &a, const WriterProcess &b) {
		if (WriterKindOrder(a.kind) != WriterKindOrder(b.kind)) {
			return WriterKindOrder(a.kind) < WriterKindOrder(b.kind);
		}
		return a.pid < b.pid;
	});
}

#if defined(__linux__)
inline WriterImageKind PosixWriterKind(const std::string &name)
{
	auto kind = ClassifyInventoryMaintenanceWriterImage(name);
	if (kind != WriterImageKind::None) return kind;
	// Fail closed for extensionless ELF/server names under /proc (comm never
	// includes the path). These are not matched by the Windows .exe helper.
	std::string lower = name;
	for (char &c : lower) {
		if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
	}
	if (lower == "world") return WriterImageKind::World;
	if (lower == "eqlaunch") return WriterImageKind::EqLaunch;
	if (lower == "zone") return WriterImageKind::Zone;
	return WriterImageKind::None;
}
#endif
}

// Enumerate writer processes. Windows uses Toolhelp32; POSIX reads /proc and
// treats unreadable/live entries or incomplete enumeration fail-closed
// (enumeration_ok == false). This check is a point-in-time snapshot, not a lock.
inline WriterScan ScanInventoryMaintenanceWriters() noexcept
{
	WriterScan out;
#if defined(_WIN32)
	HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snapshot == INVALID_HANDLE_VALUE) {
		return out;
	}
	struct HandleCloser {
		HANDLE handle;
		~HandleCloser() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
	} closer{snapshot};
	PROCESSENTRY32W entry{};
	entry.dwSize = static_cast<DWORD>(sizeof(entry));
	if (!Process32FirstW(snapshot, &entry)) {
		return out;
	}
	do {
		std::wstring wide(entry.szExeFile);
		std::string image;
		image.reserve(wide.size());
		for (const wchar_t c : wide) {
			image += (c >= 0 && c <= 0x7f) ? static_cast<char>(c) : '?';
		}
		const auto kind = ClassifyInventoryMaintenanceWriterImage(image);
		if (kind != WriterImageKind::None) {
			out.writers.push_back({static_cast<uint32_t>(entry.th32ProcessID), image, kind});
		}
	} while (Process32NextW(snapshot, &entry));
	if (GetLastError() != ERROR_NO_MORE_FILES) {
		out.writers.clear();
		return out;
	}
	out.enumeration_ok = true;
	Detail::SortWriters(out.writers);
	return out;
#elif defined(__linux__)
	namespace fs = std::filesystem;
	std::error_code error;
	fs::directory_iterator current("/proc", error), end;
	if (error) {
		return out;
	}
	for (; current != end; current.increment(error)) {
		if (error) {
			out.writers.clear();
			return out;
		}
		const auto path = current->path();
		const std::string pid = path.filename().string();
		if (pid.empty() || pid.find_first_not_of("0123456789") != std::string::npos) {
			continue;
		}
		std::ifstream comm(path / "comm");
		std::string executable;
		if (!comm || !std::getline(comm, executable) || executable.empty()) {
			// A process can exit between directory enumeration and open. If it is
			// still present, or its existence cannot be checked, quiescence is
			// not provable.
			std::error_code exists_error;
			const bool present = fs::exists(path, exists_error);
			if (exists_error || present) {
				out.writers.clear();
				return out;
			}
			continue;
		}
		const auto kind = Detail::PosixWriterKind(executable);
		if (kind == WriterImageKind::None) {
			continue;
		}
		uint64_t value = 0;
		try {
			value = std::stoull(pid);
		} catch (...) {
			continue;
		}
		if (value > UINT32_MAX) {
			out.writers.clear();
			return out;
		}
		out.writers.push_back({static_cast<uint32_t>(value), executable, kind});
	}
	if (error) {
		out.writers.clear();
		return out;
	}
	out.enumeration_ok = true;
	Detail::SortWriters(out.writers);
	return out;
#else
	// Unknown platform: never claim quiescence.
	return out;
#endif
}

inline std::string FormatWriterProcesses(const std::vector<WriterProcess> &writers)
{
	if (writers.empty()) {
		return "count=0";
	}
	std::string out = "count=" + std::to_string(writers.size());
	for (const auto &writer : writers) {
		out += ", ";
		out += writer.image.empty() ? "?" : writer.image;
		out += " pid=" + std::to_string(writer.pid);
	}
	return out;
}

inline std::string FormatWriterScan(const WriterScan &scan)
{
	if (!scan.enumeration_ok) {
		return "unavailable (process enumeration failed; quiescence not proven)";
	}
	if (scan.writers.empty()) {
		return "absent (count=0)";
	}
	return "present (" + FormatWriterProcesses(scan.writers) + ")";
}

// ---------------------------------------------------------------------------
// Pure blocker facts: formatting and classification without any DB access.
// Facts intentionally carry only IDs, epochs, flags and small counts; tokens,
// client_key and full process_key values are never part of this struct.
// ---------------------------------------------------------------------------
enum class BlockerCode {
	LiveWriterProcesses = 0,
	ProcessRecordsPresent,
	PendingLeaseKey,
	ActiveLease,
	LeaseOwnershipMismatch,
	ActiveSession,
	UnreleasedHistory,
	SessionHistoryMismatch,
	CoinPending,
	CoinUnavailable,
	PendingOperationsPending,
	PendingOperationsUnavailable,
	UncompletedReceipt,
	UnappliedReceipt,
	SchemaUnavailable,
	MalformedData,
	QueryFailure,
};

enum class BlockerClassification { Clear = 0, LiveWriters, DatabaseUnavailable, Blocked };

struct BlockerFacts {
	bool writer_process_present = false;
	bool process_record_present = false;

	bool lease_row_present = false;
	bool lease_active = false;
	bool lease_pending = false;
	bool lease_ownership_mismatch = false;
	uint64_t lease_epoch = 0;
	uint32_t lease_account_id = 0;

	bool session_row_present = false;
	bool session_active = false;
	uint64_t session_epoch = 0;
	uint32_t session_account_id = 0;
	uint32_t session_zone_id = 0;
	uint32_t session_instance_id = 0;

	bool history_row_present = false;
	bool history_released = false;
	uint64_t history_epoch = 0;
	bool session_history_mismatch = false;

	bool coin_escrow_pending = false;
	bool coin_purchase_pending = false;
	bool coin_unavailable = false;
	bool pending_operations_pending = false;
	bool pending_operations_unavailable = false;

	int uncompleted_live_receipts = 0;
	int unapplied_live_receipts = 0;
	int unapplied_escrow_receipts = 0;
	int unapplied_house_receipts = 0;
	int unresolved_purchase_receipts = 0;

	bool schema_unavailable = false;
	bool query_failure = false;
	bool malformed_data = false;

	// Optional caller-supplied sanitized detail. Never put keys/tokens here.
	std::string detail;
};

// Individual blocker codes, deterministic order.
inline std::vector<BlockerCode> ClassifyInventoryBlocker(const BlockerFacts &facts)
{
	std::vector<BlockerCode> codes;
	auto add = [&codes](BlockerCode code) { codes.push_back(code); };
	if (facts.writer_process_present) add(BlockerCode::LiveWriterProcesses);
	if (facts.process_record_present) add(BlockerCode::ProcessRecordsPresent);
	if (facts.schema_unavailable) add(BlockerCode::SchemaUnavailable);
	if (facts.query_failure) add(BlockerCode::QueryFailure);
	if (facts.malformed_data) add(BlockerCode::MalformedData);
	if (facts.lease_pending) add(BlockerCode::PendingLeaseKey);
	if (facts.lease_active) add(BlockerCode::ActiveLease);
	if (facts.lease_ownership_mismatch) add(BlockerCode::LeaseOwnershipMismatch);
	if (facts.session_active) add(BlockerCode::ActiveSession);
	if (facts.history_row_present && !facts.history_released) add(BlockerCode::UnreleasedHistory);
	if (facts.session_history_mismatch) add(BlockerCode::SessionHistoryMismatch);
	if (facts.coin_escrow_pending || facts.coin_purchase_pending) add(BlockerCode::CoinPending);
	if (facts.coin_unavailable) add(BlockerCode::CoinUnavailable);
	if (facts.pending_operations_pending) add(BlockerCode::PendingOperationsPending);
	if (facts.pending_operations_unavailable) add(BlockerCode::PendingOperationsUnavailable);
	if (facts.uncompleted_live_receipts > 0) add(BlockerCode::UncompletedReceipt);
	if (facts.unapplied_live_receipts > 0 || facts.unapplied_escrow_receipts > 0 ||
	    facts.unapplied_house_receipts > 0 || facts.unresolved_purchase_receipts > 0) {
		add(BlockerCode::UnappliedReceipt);
	}
	return codes;
}

inline bool HasInventoryBlocker(const BlockerFacts &facts)
{
	return !ClassifyInventoryBlocker(facts).empty();
}

// Top-level class: live writers dominate; otherwise unavailable schema/queries
// are reported distinctly from ordinary state blockers.
inline BlockerClassification SummarizeInventoryBlocker(const BlockerFacts &facts)
{
	if (facts.writer_process_present) return BlockerClassification::LiveWriters;
	const auto codes = ClassifyInventoryBlocker(facts);
	if (codes.empty()) return BlockerClassification::Clear;
	for (const auto code : codes) {
		if (code == BlockerCode::SchemaUnavailable || code == BlockerCode::QueryFailure ||
		    code == BlockerCode::CoinUnavailable || code == BlockerCode::PendingOperationsUnavailable) {
			return BlockerClassification::DatabaseUnavailable;
		}
	}
	return BlockerClassification::Blocked;
}

// Deterministic human-readable summary. Never includes secrets: BlockerFacts
// has no token/client_key/process_key fields; only IDs, epochs, zones and flags.
inline std::string FormatInventoryBlocker(const BlockerFacts &facts)
{
	if (ClassifyInventoryBlocker(facts).empty()) {
		return "no inventory blockers";
	}
	std::vector<std::string> parts;
	auto add = [&parts](std::string text) { parts.push_back(std::move(text)); };
	if (facts.writer_process_present) add("live writer processes present");
	if (facts.process_record_present) add("inventory process record present");
	if (facts.schema_unavailable) add("schema unavailable");
	if (facts.query_failure) add("query failure");
	if (facts.malformed_data) add("malformed session/history/lease data");
	// The lease/session/history group is printed whenever any fact in that group
	// is present. Absent rows inside an otherwise relevant group are shown as
	// "<kind> none" so a wait diagnostic names exactly what is (not) holding it.
	const bool inventory_identity_facts =
		facts.lease_row_present || facts.lease_active || facts.lease_pending ||
		facts.session_row_present || facts.session_active || facts.history_row_present ||
		facts.lease_ownership_mismatch || facts.session_history_mismatch;
	if (inventory_identity_facts) {
		if (facts.lease_row_present) {
			std::string lease = facts.lease_active ? "lease active" : "lease inactive";
			if (!facts.lease_active && facts.lease_pending) lease = "lease pending";
			lease += " epoch=" + std::to_string(facts.lease_epoch);
			lease += " account=" + std::to_string(facts.lease_account_id);
			lease += facts.lease_pending ? " pending=yes" : " pending=no";
			add(std::move(lease));
		} else {
			add("lease none");
		}
		if (facts.lease_ownership_mismatch) add("lease ownership mismatch");
		if (facts.session_row_present) {
			std::string session = facts.session_active ? "session active" : "session inactive";
			session += " epoch=" + std::to_string(facts.session_epoch);
			session += " zone=" + std::to_string(facts.session_zone_id);
			session += " instance=" + std::to_string(facts.session_instance_id);
			session += " account=" + std::to_string(facts.session_account_id);
			add(std::move(session));
		} else {
			add("session none");
		}
		if (facts.history_row_present) {
			add(std::string("history ") + (facts.history_released ? "released" : "unreleased") +
			    " epoch=" + std::to_string(facts.history_epoch));
		} else {
			add("history none");
		}
		if (facts.session_history_mismatch) add("session/history mismatch");
	}
	if (facts.coin_escrow_pending) add("coin pending (escrow)");
	if (facts.coin_purchase_pending) add("coin pending (purchase)");
	if (facts.coin_unavailable) add("coin unavailable");
	if (facts.pending_operations_pending) add("pending operations pending");
	if (facts.pending_operations_unavailable) add("pending operations unavailable");
	if (facts.uncompleted_live_receipts > 0) {
		add("uncompleted live receipts=" + std::to_string(facts.uncompleted_live_receipts));
	}
	if (facts.unapplied_live_receipts > 0) {
		add("unapplied live receipts=" + std::to_string(facts.unapplied_live_receipts));
	}
	if (facts.unapplied_escrow_receipts > 0) {
		add("unapplied escrow receipts=" + std::to_string(facts.unapplied_escrow_receipts));
	}
	if (facts.unapplied_house_receipts > 0) {
		add("unapplied house receipts=" + std::to_string(facts.unapplied_house_receipts));
	}
	if (facts.unresolved_purchase_receipts > 0) {
		add("unresolved purchase receipts=" + std::to_string(facts.unresolved_purchase_receipts));
	}
	if (!facts.detail.empty()) add("detail=" + facts.detail);
	std::string out;
	for (const auto &part : parts) {
		if (!out.empty()) out += "; ";
		out += part;
	}
	return out;
}

// Safe process_key prefix for audit/diagnostic output: first prefix_length
// printable characters, "..." appended when truncated, "(none)" for empty.
// Full process keys, client_key and tokens are never emitted by this API.
inline std::string FormatProcessKeyPrefix(const std::string &process_key, size_t prefix_length = 8)
{
	if (process_key.empty()) return "(none)";
	const size_t count = std::min(prefix_length, process_key.size());
	std::string out;
	out.reserve(count + 3);
	for (size_t i = 0; i < count; ++i) {
		const unsigned char c = static_cast<unsigned char>(process_key[i]);
		const bool safe = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
		                  (c >= '0' && c <= '9') || c == ':' || c == '_' || c == '-' || c == '.';
		out += safe ? static_cast<char>(c) : '?';
	}
	if (process_key.size() > count) out += "...";
	return out;
}

// ---------------------------------------------------------------------------
// Read-only schema/table probes shared by audit, offline release and tests.
// ---------------------------------------------------------------------------
enum class InventoryTableStatus { Ready = 0, Missing, Unavailable };

inline InventoryTableStatus CheckInventoryMaintenanceTable(
	Database &db,
	const std::string &table,
	const std::vector<std::string> &required_columns) noexcept
{
	try {
		if (db.GetStatus() != DBcore::Connected) return InventoryTableStatus::Unavailable;
		auto schema = db.QueryDatabase(
			"SELECT engine FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name='" +
			db.Escape(table) + "'", false);
		if (!schema.Success()) return InventoryTableStatus::Unavailable;
		if (!schema.RowCount()) return InventoryTableStatus::Missing;
		if (schema.RowCount() != 1 || !schema.begin()[0] || std::string(schema.begin()[0]) != "InnoDB") {
			return InventoryTableStatus::Unavailable;
		}
		if (!required_columns.empty()) {
			auto columns = db.QueryDatabase(
				"SELECT column_name FROM information_schema.columns WHERE table_schema=DATABASE() AND table_name='" +
				db.Escape(table) + "'", false);
			if (!columns.Success()) return InventoryTableStatus::Unavailable;
			std::vector<std::string> present;
			present.reserve(columns.RowCount());
			for (auto row = columns.begin(); row != columns.end(); ++row) {
				if (row[0]) present.emplace_back(row[0]);
			}
			for (const auto &required : required_columns) {
				if (std::find(present.begin(), present.end(), required) == present.end()) {
					return InventoryTableStatus::Unavailable;
				}
			}
		}
		return InventoryTableStatus::Ready;
	} catch (...) {
		return InventoryTableStatus::Unavailable;
	}
}

namespace Detail {
inline bool ParseUnsigned(const char *text, uint64_t &out)
{
	if (!text || !*text) return false;
	try {
		std::string value(text);
		if (value.empty() || value[0] == '-') return false;
		for (const unsigned char c : value) {
			if (c < '0' || c > '9') return false;
		}
		size_t consumed = 0;
		const auto parsed = std::stoull(value, &consumed, 10);
		if (consumed != value.size()) return false;
		out = parsed;
		return true;
	} catch (...) {
		return false;
	}
}

inline bool ParseU32(const char *text, uint32_t &out)
{
	uint64_t value = 0;
	if (!ParseUnsigned(text, value) || value > UINT32_MAX) return false;
	out = static_cast<uint32_t>(value);
	return true;
}

inline bool ValidTokenHex(const std::string &hex)
{
	if (hex.size() != 64) return false;
	for (const unsigned char c : hex) {
		const bool digit = c >= '0' && c <= '9';
		const bool upper = c >= 'A' && c <= 'F';
		const bool lower = c >= 'a' && c <= 'f';
		if (!digit && !upper && !lower) return false;
	}
	return true;
}

// Adds receipt/pending blocker counts for one character. Missing optional
// receipt tables are skipped here (strict offline mode verifies schema first).
inline void AddReceiptCounts(Database &db, uint32_t character_id, BlockerFacts &facts) noexcept
{
	auto count = [&](const std::string &sql) -> std::optional<uint64_t> {
		try {
			auto rows = db.QueryDatabase(sql, false);
			if (!rows.Success()) {
				if (rows.ErrorNumber() != ER_NO_SUCH_TABLE) facts.query_failure = true;
				return std::nullopt;
			}
			if (rows.RowCount() != 1 || !rows.begin()[0]) {
				facts.query_failure = true;
				return std::nullopt;
			}
			uint64_t value = 0;
			if (!ParseUnsigned(rows.begin()[0], value)) {
				facts.query_failure = true;
				return std::nullopt;
			}
			return value;
		} catch (...) {
			facts.query_failure = true;
			return std::nullopt;
		}
	};
	const std::string actor = std::to_string(character_id);
	if (const auto value = count("SELECT COUNT(*) FROM housing_live_item_receipts WHERE character_id=" + actor +
	                             " AND completed=0")) {
		facts.uncompleted_live_receipts = static_cast<int>(std::min<uint64_t>(*value, 1000000));
	}
	if (const auto value = count("SELECT COUNT(*) FROM housing_live_item_receipts WHERE character_id=" + actor +
	                             " AND applied=0")) {
		facts.unapplied_live_receipts = static_cast<int>(std::min<uint64_t>(*value, 1000000));
	}
	if (const auto value = count("SELECT COUNT(*) FROM housing_live_escrow_receipts WHERE character_id=" + actor +
	                             " AND applied=0")) {
		facts.unapplied_escrow_receipts = static_cast<int>(std::min<uint64_t>(*value, 1000000));
	}
	if (const auto value = count("SELECT COUNT(*) FROM housing_house_inventory_receipts WHERE character_id=" + actor +
	                             " AND applied=0")) {
		facts.unapplied_house_receipts = static_cast<int>(std::min<uint64_t>(*value, 1000000));
	}
	if (const auto value = count("SELECT COUNT(*) FROM housing_native_plot_purchase_receipts WHERE character_id=" + actor +
	                             " AND applied=0 AND reconciled=0")) {
		facts.unresolved_purchase_receipts = static_cast<int>(std::min<uint64_t>(*value, 1000000));
	}
}
} // namespace Detail

// Read-only per-character blocker inspection used by world admission wait
// diagnostics and audit. No FOR UPDATE, no writes, never logs tokens/keys.
// Populates writer_process_present=false (caller adds process scan if needed)
// and best-effort receipt counts; schema_unavailable covers the core admission
// schema plus process history. Never throws.
inline BlockerFacts InspectInventoryBlockerFacts(Database &db, uint32_t character_id) noexcept
{
	BlockerFacts facts;
	try {
		if (!character_id || db.GetStatus() != DBcore::Connected) {
			facts.schema_unavailable = true;
			return facts;
		}
		const auto lease_status = CheckInventoryMaintenanceTable(db, "housing_live_item_leases",
			{"character_id", "account_id", "epoch", "session_key", "token", "active", "pending_key"});
		const auto session_status = CheckInventoryMaintenanceTable(db, "housing_inventory_sessions",
			{"character_id", "account_id", "epoch", "token", "process_key", "client_key", "zone_id", "instance_id", "active"});
		const auto history_status = CheckInventoryMaintenanceTable(db, "housing_inventory_session_history",
			{"character_id", "account_id", "epoch", "token", "process_key", "client_key", "zone_id", "instance_id", "released"});
		const auto process_status = CheckInventoryMaintenanceTable(db, "housing_inventory_processes",
			{"process_key", "reaped"});
		if (lease_status != InventoryTableStatus::Ready || session_status != InventoryTableStatus::Ready ||
		    history_status != InventoryTableStatus::Ready || process_status != InventoryTableStatus::Ready) {
			facts.schema_unavailable = true;
		}

		struct Identity {
			uint32_t account = 0;
			uint64_t epoch = 0;
			std::string token_hex;
			std::string process_key;
			std::string client_key;
			uint32_t zone = 0;
			uint32_t instance = 0;
			bool operator==(const Identity &other) const
			{
				return account == other.account && epoch == other.epoch &&
				       token_hex == other.token_hex && process_key == other.process_key &&
				       client_key == other.client_key && zone == other.zone &&
				       instance == other.instance;
			}
		};
		Identity session_identity;
		std::string session_process_key;
		bool session_identity_valid = false;

		if (session_status == InventoryTableStatus::Ready) {
			auto rows = db.QueryDatabase(
				"SELECT account_id,epoch,HEX(token),process_key,client_key,zone_id,instance_id,active "
				"FROM housing_inventory_sessions WHERE character_id=" + std::to_string(character_id), false);
			if (!rows.Success()) {
				facts.query_failure = true;
			} else if (rows.RowCount() > 1) {
				facts.malformed_data = true;
			} else if (rows.RowCount() == 1) {
				auto row = rows.begin();
				uint64_t account = 0, epoch = 0, zone = 0, instance = 0, active = 0;
				const bool parsed = Detail::ParseUnsigned(row[0], account) &&
					Detail::ParseUnsigned(row[1], epoch) &&
					row[2] && Detail::ValidTokenHex(row[2]) &&
					Detail::ParseUnsigned(row[5], zone) &&
					Detail::ParseUnsigned(row[6], instance) &&
					Detail::ParseUnsigned(row[7], active) &&
					account > 0 && account <= UINT32_MAX && epoch > 0 &&
					zone > 0 && zone <= UINT32_MAX && instance <= UINT32_MAX &&
					(active == 0 || active == 1) && row[3] && row[4] &&
					row[3][0] != '\0' && row[4][0] != '\0';
				if (!parsed) {
					facts.malformed_data = true;
				} else {
					facts.session_row_present = true;
					facts.session_active = active == 1;
					facts.session_epoch = epoch;
					facts.session_account_id = static_cast<uint32_t>(account);
					facts.session_zone_id = static_cast<uint32_t>(zone);
					facts.session_instance_id = static_cast<uint32_t>(instance);
					session_identity = {static_cast<uint32_t>(account), epoch, row[2], row[3],
						row[4], static_cast<uint32_t>(zone), static_cast<uint32_t>(instance)};
					session_process_key = row[3];
					session_identity_valid = true;
				}
			}
		}

		if (history_status == InventoryTableStatus::Ready) {
			auto rows = db.QueryDatabase(
				"SELECT epoch,account_id,HEX(token),process_key,client_key,zone_id,instance_id,released "
				"FROM housing_inventory_session_history WHERE character_id=" + std::to_string(character_id) +
				" AND released=0 ORDER BY epoch", false);
			if (!rows.Success()) {
				facts.query_failure = true;
			} else {
				std::vector<Identity> unreleased;
				for (auto row = rows.begin(); row != rows.end(); ++row) {
					uint64_t epoch = 0, account = 0, zone = 0, instance = 0, released = 0;
					const bool parsed = Detail::ParseUnsigned(row[0], epoch) &&
						Detail::ParseUnsigned(row[1], account) &&
						row[2] && Detail::ValidTokenHex(row[2]) &&
						Detail::ParseUnsigned(row[5], zone) &&
						Detail::ParseUnsigned(row[6], instance) &&
						Detail::ParseUnsigned(row[7], released) &&
						account > 0 && account <= UINT32_MAX && epoch > 0 &&
						zone > 0 && zone <= UINT32_MAX && instance <= UINT32_MAX &&
						released == 0 && row[3] && row[4] && row[3][0] != '\0' && row[4][0] != '\0';
					if (!parsed) {
						facts.malformed_data = true;
						facts.session_history_mismatch = true;
						continue;
					}
					unreleased.push_back({static_cast<uint32_t>(account), epoch, row[2], row[3], row[4],
						static_cast<uint32_t>(zone), static_cast<uint32_t>(instance)});
				}
				if (!unreleased.empty()) {
					facts.history_row_present = true;
					facts.history_released = false;
					facts.history_epoch = unreleased.front().epoch;
				}
				if (facts.session_active && session_identity_valid) {
					if (unreleased.size() != 1 || !(unreleased.front() == session_identity)) {
						facts.session_history_mismatch = true;
					}
				} else if (!unreleased.empty()) {
					// Unreleased history without an exact active session.
					facts.session_history_mismatch = true;
				}
				if (unreleased.size() > 1) {
					facts.malformed_data = true;
				}
			}
		}

		if (lease_status == InventoryTableStatus::Ready) {
			auto rows = db.QueryDatabase(
				"SELECT account_id,epoch,active,pending_key IS NOT NULL FROM housing_live_item_leases "
				"WHERE character_id=" + std::to_string(character_id), false);
			if (!rows.Success()) {
				facts.query_failure = true;
			} else if (rows.RowCount() > 1) {
				facts.malformed_data = true;
			} else if (rows.RowCount() == 1) {
				auto row = rows.begin();
				uint64_t account = 0, epoch = 0, active = 0, pending = 0;
				const bool parsed = Detail::ParseUnsigned(row[0], account) &&
					Detail::ParseUnsigned(row[1], epoch) &&
					Detail::ParseUnsigned(row[2], active) &&
					Detail::ParseUnsigned(row[3], pending) &&
					account > 0 && account <= UINT32_MAX && epoch > 0 &&
					(active == 0 || active == 1) && (pending == 0 || pending == 1);
				if (!parsed) {
					facts.malformed_data = true;
				} else {
					facts.lease_row_present = true;
					facts.lease_active = active == 1;
					facts.lease_pending = pending != 0;
					facts.lease_epoch = epoch;
					facts.lease_account_id = static_cast<uint32_t>(account);
				}
			}
		}

		if (facts.lease_row_present) {
			if (facts.session_row_present) {
				if (facts.lease_account_id != facts.session_account_id) {
					facts.lease_ownership_mismatch = true;
				} else if (facts.lease_active && !facts.session_active) {
					facts.lease_ownership_mismatch = true;
				}
			} else if (facts.lease_active) {
				facts.lease_ownership_mismatch = true;
			}
		}

		if (process_status == InventoryTableStatus::Ready && !session_process_key.empty()) {
			auto rows = db.QueryDatabase(
				"SELECT 1 FROM housing_inventory_processes WHERE process_key='" +
				db.Escape(session_process_key) + "' LIMIT 1", false);
			if (!rows.Success()) {
				facts.query_failure = true;
			} else if (rows.RowCount()) {
				facts.process_record_present = true;
			}
		}

		const auto escrow = EQEmu::SharedCore::CoinPending::InspectEscrow(db, character_id, false);
		const auto purchase = EQEmu::SharedCore::CoinPending::InspectPurchase(db, character_id, false);
		if (escrow == EQEmu::SharedCore::CoinPending::State::Pending) facts.coin_escrow_pending = true;
		else if (escrow == EQEmu::SharedCore::CoinPending::State::Unavailable) facts.coin_unavailable = true;
		if (purchase == EQEmu::SharedCore::CoinPending::State::Pending) facts.coin_purchase_pending = true;
		else if (purchase == EQEmu::SharedCore::CoinPending::State::Unavailable) facts.coin_unavailable = true;

		const auto pending = EQEmu::SharedCore::PendingOperations::InspectPending(db, character_id, false);
		if (pending == EQEmu::SharedCore::PendingOperations::PendingState::Pending) facts.pending_operations_pending = true;
		else if (pending == EQEmu::SharedCore::PendingOperations::PendingState::Unavailable) facts.pending_operations_unavailable = true;

		Detail::AddReceiptCounts(db, character_id, facts);
	} catch (...) {
		facts.query_failure = true;
	}
	return facts;
}

inline std::string InspectAndFormatInventoryBlocker(Database &db, uint32_t character_id) noexcept
{
	try {
		return FormatInventoryBlocker(InspectInventoryBlockerFacts(db, character_id));
	} catch (...) {
		return "query failure";
	}
}

} // namespace Housing::InventoryMaintenance

#endif
