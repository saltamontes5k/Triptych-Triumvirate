#ifdef _WINDOWS
#include <winsock2.h>
#endif

#include "misc_functions.h"
#include "eqemu_logsys.h"
#include "timer.h"

#include "dbcore.h"
#include "mysql_stmt.h"

#include <fstream>
#include <iostream>
#include <mysqld_error.h>
#include <string.h>
#include "strings.h"

#ifdef _WINDOWS
#define snprintf	_snprintf
#define strncasecmp	_strnicmp
#define strcasecmp	_stricmp
#include <process.h>
#else

#include "unix.h"
#include <pthread.h>

#endif

#ifdef _EQDEBUG
#define DEBUG_MYSQL_QUERIES 0
#else
#define DEBUG_MYSQL_QUERIES 0
#endif

DBcore::DBcore()
{
	mysql      = mysql_init(&m_mysql_storage);
	mysqlOwner = true;
	pHost      = nullptr;
	pUser      = nullptr;
	pPassword  = nullptr;
	pDatabase  = nullptr;
	pCompress  = false;
	pSSL       = false;
	pStatus    = Closed;
	m_mutex    = new Mutex;
}

DBcore::~DBcore()
{
	/**
	 * This prevents us from doing a double free in multi-tenancy setups where we
	 * are re-using the default database connection pointer when we dont have an
	 * external configuration setup ex: (content_database)
	 */
	if (mysqlOwner) {
		mysql_close(mysql);
	}

	safe_delete_array(pHost);
	safe_delete_array(pUser);
	safe_delete_array(pPassword);
	safe_delete_array(pDatabase);
}

// Sends the MySQL server a keepalive
void DBcore::ping()
{
	if (!m_mutex->trylock()) {
		// well, if's it's locked, someone's using it. If someone's using it, it doesnt need a keepalive
		return;
	}
	mysql_ping(mysql);
	m_mutex->unlock();
}

MySQLRequestResult DBcore::QueryDatabase(const std::string& query, bool retryOnFailureOnce)
{
	auto r = QueryDatabase(query.c_str(), query.length(), retryOnFailureOnce);
	return r;
}

bool DBcore::DoesTableExist(const std::string& table_name)
{
	auto results = QueryDatabase(fmt::format("SHOW TABLES LIKE '{}'", table_name));

	return results.RowCount() > 0;
}

MySQLRequestResult DBcore::QueryDatabase(const char *query, uint32 querylen, bool retryOnFailureOnce)
{
	BenchTimer timer;
	timer.reset();

	LockMutex lock(m_mutex);

	if (m_strict_transaction_active && m_strict_transaction_failed) {
		return {};
	}

	// SetMySQL borrowers normally report Closed even on a live session.
	// Error, however, means the session was lost. Rollback temporarily clears
	// the failed flag and must not send SQL or reset a handle in that state.
	if (pStatus != Connected) {
		if (m_strict_transaction_active && (mysqlOwner || pStatus == Error)) {
			m_strict_transaction_failed = true;
			return {};
		}
		if (mysqlOwner) {
			Open();
		}
	}

	// request query. != 0 indicates some kind of error.
	if (mysql_real_query(mysql, query, querylen) != 0) {
		unsigned int errorNumber = mysql_errno(mysql);
		if (m_strict_transaction_active) {
			m_strict_transaction_failed = true;
			retryOnFailureOnce = false;
		}

		if (errorNumber == CR_SERVER_GONE_ERROR) {
			pStatus = Error;
		}

		// error appears to be a disconnect error, may need to try again.
		if (errorNumber == CR_SERVER_LOST || errorNumber == CR_SERVER_GONE_ERROR) {

			if (retryOnFailureOnce && mysqlOwner) {
				LogInfo("Database Error: Lost connection, attempting to recover");
				MySQLRequestResult requestResult = QueryDatabase(query, querylen, false);

				if (requestResult.Success()) {
					LogInfo("Reconnection to database successful");
					return requestResult;
				}

			}

			pStatus = Error;

			auto errorBuffer = new char[MYSQL_ERRMSG_SIZE];

			snprintf(errorBuffer, MYSQL_ERRMSG_SIZE, "#%i: %s", mysql_errno(mysql), mysql_error(mysql));

			return MySQLRequestResult(nullptr, 0, 0, 0, 0, (uint32) mysql_errno(mysql), errorBuffer);
		}

		auto errorBuffer = new char[MYSQL_ERRMSG_SIZE];
		snprintf(errorBuffer, MYSQL_ERRMSG_SIZE, "#%i: %s", mysql_errno(mysql), mysql_error(mysql));

		/**
		 * Error logging
		 */
		if (mysql_errno(mysql) > 0 && query[0] != '\0') {
			LogMySQLError("MySQL Error ({}) [{}] Query [{}]", mysql_errno(mysql), mysql_error(mysql), query);
		}

		return MySQLRequestResult(nullptr, 0, 0, 0, 0, mysql_errno(mysql), errorBuffer);
	}

	// After the owner restores service, a successful new request (including
	// START TRANSACTION) proves the borrowed session is usable again.
	if (!mysqlOwner && pStatus == Error) {
		pStatus = Closed;
	}

	// successful query. get results.
	MYSQL_RES *res     = mysql_store_result(mysql);
	uint32    rowCount = 0;

	if (res != nullptr) {
		rowCount = (uint32) mysql_num_rows(res);
	}

	MySQLRequestResult requestResult(
		res,
		(uint32) mysql_affected_rows(mysql),
		rowCount,
		(uint32) mysql_field_count(mysql),
		(uint32) mysql_insert_id(mysql)
	);

	if (EQEmuLogSys::Instance()->log_settings[Logs::MySQLQuery].is_category_enabled == 1) {
		if ((strncasecmp(query, "select", 6) == 0)) {
			LogMySQLQuery(
				"{0} -- ({1} row{2} returned) ({3}s)",
				query,
				requestResult.RowCount(),
				requestResult.RowCount() == 1 ? "" : "s",
				std::to_string(timer.elapsed())
			);
		}
		else {
			LogMySQLQuery(
				"{0} -- ({1} row{2} affected) ({3}s)",
				query,
				requestResult.RowsAffected(),
				requestResult.RowsAffected() == 1 ? "" : "s",
				std::to_string(timer.elapsed())
			);
		}
	}

	return requestResult;
}

MySQLRequestResult DBcore::TransactionBegin()
{
	if (m_strict_transaction_active) {
		m_strict_transaction_failed = true;
		return {};
	}
	return QueryDatabase("START TRANSACTION");
}

MySQLRequestResult DBcore::TransactionCommit()
{
	if (m_strict_transaction_active) {
		m_strict_transaction_failed = true;
		return {};
	}
	return QueryDatabase("COMMIT");
}

void DBcore::TransactionRollback()
{
	if (m_strict_transaction_active) {
		TransactionRollbackStrict();
		return;
	}
	QueryDatabase("ROLLBACK");
}

MySQLRequestResult DBcore::TransactionBeginStrict()
{
	if (m_strict_transaction_active) {
		return {};
	}

	auto result = QueryDatabase("START TRANSACTION", 17, false);
	if (result.Success()) {
		m_strict_transaction_active = true;
		m_strict_transaction_failed = false;
	}
	return result;
}

MySQLRequestResult DBcore::TransactionCommitStrict()
{
	if (!m_strict_transaction_active) {
		return {};
	}
	if (m_strict_transaction_failed) {
		TransactionRollbackStrict();
		return {};
	}

	auto result = QueryDatabase("COMMIT", 6, false);
	if (!result.Success()) {
		// Some statement errors leave a live transaction on the connection.
		// Never allow a later START TRANSACTION to implicitly commit it.
		TransactionRollbackStrict();
		return result;
	}
	m_strict_transaction_active = false;
	m_strict_transaction_failed = false;
	return result;
}

void DBcore::TransactionRollbackStrict()
{
	if (!m_strict_transaction_active) {
		return;
	}

	// A failed strict statement suppresses all later statements. Temporarily
	// clear that latch so a still-live session can receive ROLLBACK.
	m_strict_transaction_failed = false;
	QueryDatabase("ROLLBACK", 8, false);
	m_strict_transaction_active = false;
	m_strict_transaction_failed = false;
}

void DBcore::TransactionFailStrict()
{
	if (m_strict_transaction_active) {
		m_strict_transaction_failed = true;
	}
}

bool DBcore::TransactionStrictFailed() const
{
	return m_strict_transaction_active && m_strict_transaction_failed;
}

uint32 DBcore::DoEscapeString(char *tobuf, const char *frombuf, uint32 fromlen)
{
//	No good reason to lock the DB, we only need it in the first place to check char encoding.
//	LockMutex lock(&MDatabase);
	return mysql_real_escape_string(mysql, tobuf, frombuf, fromlen);
}

bool DBcore::Open(
	const char *iHost,
	const char *iUser,
	const char *iPassword,
	const char *iDatabase,
	uint32 iPort,
	uint32 *errnum,
	char *errbuf,
	bool iCompress,
	bool iSSL
)
{
	LockMutex lock(m_mutex);
	safe_delete_array(pHost);
	safe_delete_array(pUser);
	safe_delete_array(pPassword);
	safe_delete_array(pDatabase);
	pHost     = strcpy(new char[strlen(iHost) + 1], iHost);
	pUser     = strcpy(new char[strlen(iUser) + 1], iUser);
	pPassword = strcpy(new char[strlen(iPassword) + 1], iPassword);
	pDatabase = strcpy(new char[strlen(iDatabase) + 1], iDatabase);
	pCompress = iCompress;
	pPort     = iPort;
	pSSL      = iSSL;
	return Open(errnum, errbuf);
}

bool DBcore::Open(uint32 *errnum, char *errbuf)
{
	if (errbuf) {
		errbuf[0] = 0;
	}
	LockMutex lock(m_mutex);
	// This guard also covers callers other than QueryDatabase. Checking
	// pHost below is too late to protect a borrowed connection from close.
	if (!mysqlOwner) {
		return false;
	}
	if (GetStatus() == Connected) {
		return true;
	}
	if (GetStatus() == Error) {
		mysql_close(mysql);
		mysql_init(&m_mysql_storage);
	}
	if (!pHost) {
		return false;
	}
	/*
	Added CLIENT_FOUND_ROWS flag to the connect
	otherwise DB update calls would say 0 rows affected when the value already equalled
	what the function was tring to set it to, therefore the function would think it failed
	*/
	uint32 flags = CLIENT_FOUND_ROWS;
	if (pCompress) {
		flags |= CLIENT_COMPRESS;
	}
	if (pSSL) {
		flags |= CLIENT_SSL;
	}
	if (mysql_real_connect(mysql, pHost, pUser, pPassword, pDatabase, pPort, 0, flags)) {
		pStatus = Connected;

		std::string connected_origin_host = pHost;
		SetOriginHost(connected_origin_host);

		return true;
	}
	else {
		if (errnum) {
			*errnum = mysql_errno(mysql);
		}
		if (errbuf) {
			snprintf(errbuf, MYSQL_ERRMSG_SIZE, "#%i: %s", mysql_errno(mysql), mysql_error(mysql));
		}
		pStatus = Error;
		return false;
	}
}

const std::string &DBcore::GetOriginHost() const
{
	return origin_host;
}

void DBcore::SetOriginHost(const std::string &origin_host)
{
	DBcore::origin_host = origin_host;
}

std::string DBcore::Escape(const std::string& s)
{
	const std::size_t s_len = s.length();
	std::vector<char> temp((s_len * 2) + 1, '\0');
	mysql_real_escape_string(mysql, temp.data(), s.c_str(), s_len);

	return temp.data();
}

void DBcore::SetMutex(Mutex *mutex)
{
	if (m_mutex && m_mutex != mutex) {
		safe_delete(m_mutex);
	}

	DBcore::m_mutex = mutex;
}

// "DELIMITER <token>" is a mysql client directive, not SQL. Scripts written for the client
// (every migration twin under utils/sql, and anything sourced through #dburl) terminate stored
// programs and anonymous blocks with a token the server cannot parse. Mirror the client's line
// scan: drop the directive lines and fold the active terminator back to ";". Scripts without a
// directive are returned untouched.
static std::string FoldClientDelimiterDirectives(const std::string &sql)
{
	std::string delimiter = ";";
	std::string folded;

	for (auto &line: Strings::Split(sql, "\n")) {
		std::string trimmed = line;
		Strings::Trim(trimmed);

		if (Strings::BeginsWith(Strings::ToLower(trimmed), "delimiter")) {
			std::string token = trimmed.substr(9);
			Strings::Trim(token);
			if (!token.empty()) {
				delimiter = token;
			}
			continue;
		}

		const bool comment_line = Strings::BeginsWith(trimmed, "--") || Strings::BeginsWith(trimmed, "#");
		if (delimiter != ";" && !comment_line && Strings::EndsWith(trimmed, delimiter)) {
			size_t trailing_start = line.size();
			while (trailing_start > 0 && isspace((unsigned char) line[trailing_start - 1])) {
				--trailing_start;
			}

			line = trimmed.substr(0, trimmed.size() - delimiter.size()) + ";" + line.substr(trailing_start);
		}

		folded += line;
		folded += "\n";
	}

	return folded;
}

// executes multiple statements in one query
// do not use this in application logic
// this was built and maintained for database migrations only
MySQLRequestResult DBcore::QueryDatabaseMulti(const std::string &query)
{
	SetMultiStatementsOn();

	BenchTimer timer;
	timer.reset();

	LockMutex lock(m_mutex);

	// Reconnect if we are not connected before hand.
	if (pStatus != Connected) {
		Open();
	}
	auto r = MySQLRequestResult{};

	const bool        has_client_delimiter = Strings::ContainsLower(query, "delimiter");
	const std::string sql                  = has_client_delimiter ? FoldClientDelimiterDirectives(query) : query;

	if (has_client_delimiter) {
		LogInfo("Folded client DELIMITER directives before executing a multi-statement script");
	}

	int status = mysql_real_query(mysql, sql.c_str(), sql.length());

	// A failed multi-statement query has no usable result set to drain.
	if (status != 0) {
		const auto error_number = mysql_errno(mysql);
		const std::string error_message = mysql_error(mysql);

		if (error_number == CR_SERVER_GONE_ERROR) {
			pStatus = Error;
		}

		// error logging
		if (error_number > 0 && !sql.empty() && error_number != 1065) {
			std::string error_raw   = fmt::format("{}", error_message);
			std::string mysql_err   = Strings::Trim(error_raw);
			std::string clean_query = Strings::Replace(sql, "\n", "");
			LogMySQLError("[{}] ({}) query [{}]", mysql_err, error_number, clean_query);
		}

		r = MySQLRequestResult(
			nullptr,
			(uint32) mysql_affected_rows(mysql),
			0,
			(uint32) mysql_field_count(mysql),
			(uint32) mysql_insert_id(mysql)
		);
		r.SetErrorMessage(error_message);
		r.SetErrorNumber(error_number);

		SetMultiStatementsOff();
		return r;
	}

	int index = 0;

	// there could be a query with a semicolon in the actual data, this is best effort for
	// logging / display purposes
	// rare that we see this when this is only used in DDL statements
	auto pieces = Strings::Split(sql, ";");

	// process each statement result
	do {
		MYSQL_RES *res = mysql_store_result(mysql);
		const uint32 row_count = res ? (uint32) mysql_num_rows(res) : 0;

		// QueryDatabaseMulti callers consume status and metadata only. Keep the
		// wrapper non-owning so the current result can be freed exactly once
		// before mysql_next_result advances the multi-statement protocol.
		r = MySQLRequestResult(
			nullptr,
			(uint32) mysql_affected_rows(mysql),
			row_count,
			(uint32) mysql_field_count(mysql),
			(uint32) mysql_insert_id(mysql)
		);

		if (index < pieces.size()) {
			auto piece = pieces[index];
			LogMySQLQuery(
				"{} -- ({} row{} affected) ({}s)",
				piece,
				r.RowsAffected(),
				r.RowsAffected() == 1 ? "" : "s",
				std::to_string(timer.elapsed())
			);
		}

		if (res) {
			mysql_free_result(res);
			res = nullptr;
		}

		// more results? -1 = no, >0 = error, 0 = yes (keep looping)
		if ((status = mysql_next_result(mysql)) > 0) {
			const auto error_number = mysql_errno(mysql);
			const std::string error_message = mysql_error(mysql);
			if (error_number > 0) {
				LogMySQLError("[{}] [{}]", error_number, error_message);
			}

			// error logging
			r.SetErrorMessage(error_message);
			r.SetErrorNumber(error_number);

			SetMultiStatementsOff();

			// we handle errors elsewhere
			return r;
		}

		index++;
	} while (status == 0);

	SetMultiStatementsOff();

	return r;
}

mysql::PreparedStmt DBcore::Prepare(std::string query)
{
	return mysql::PreparedStmt(*mysql, std::move(query), m_mutex);
}
