#ifndef __EQEMU_TESTS_HOUSING_INVENTORY_MAINTENANCE_H
#define __EQEMU_TESTS_HOUSING_INVENTORY_MAINTENANCE_H

// CppUnit coverage for the pure helpers in
// common/housing/inventory_maintenance.h. These tests exercise only in-memory
// policies; they never open a database, scan processes or touch the live server.

#include "cppunit/cpptest.h"
#include "../common/housing/inventory_maintenance.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

namespace IM = Housing::InventoryMaintenance;

class HousingInventoryMaintenanceTest : public Test::Suite {
	typedef IM::BlockerClassification BlockerClassification;
	typedef IM::BlockerCode BlockerCode;
	typedef IM::BlockerFacts BlockerFacts;
	typedef IM::ExitCode ExitCode;
	typedef IM::WriterImageKind WriterImageKind;
	typedef IM::WriterProcess WriterProcess;
	typedef IM::WriterScan WriterScan;

public:
	HousingInventoryMaintenanceTest()
	{
		TEST_ADD(HousingInventoryMaintenanceTest::WriterImageExactBasenames);
		TEST_ADD(HousingInventoryMaintenanceTest::WriterImageCaseInsensitive);
		TEST_ADD(HousingInventoryMaintenanceTest::WriterImagePathPrefixes);
		TEST_ADD(HousingInventoryMaintenanceTest::WriterImageNegativeNames);
		TEST_ADD(HousingInventoryMaintenanceTest::WriterImageNegativePaths);
		TEST_ADD(HousingInventoryMaintenanceTest::WriterProcessFormatting);
		TEST_ADD(HousingInventoryMaintenanceTest::WriterScanFormatting);
		TEST_ADD(HousingInventoryMaintenanceTest::ProcessKeyPrefixBasics);
		TEST_ADD(HousingInventoryMaintenanceTest::ProcessKeyPrefixCustomLengths);
		TEST_ADD(HousingInventoryMaintenanceTest::ProcessKeyPrefixSanitizesUnsafeCharacters);
		TEST_ADD(HousingInventoryMaintenanceTest::ProcessKeyPrefixRedactsFullKey);
		TEST_ADD(HousingInventoryMaintenanceTest::ExitCodeContract);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerClearFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerWriterFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerProcessRecordFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerSchemaAndQueryFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerMalformedFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerLeaseFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerLeaseOwnershipMismatchFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerSessionFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerHistoryFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerSessionHistoryMismatchFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerCoinFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerPendingOperationsFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerReceiptFacts);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerAllCategoriesOrdering);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerSummaryPrecedence);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerFailClosedInvariants);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerInertFactsStayClear);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerFormattingDetailsAndOrder);
		TEST_ADD(HousingInventoryMaintenanceTest::BlockerFormattingNeverIncludesSecrets);
	}

	~HousingInventoryMaintenanceTest()
	{
	}

private:
	static std::string KindName(WriterImageKind kind)
	{
		switch (kind) {
		case WriterImageKind::None: return "None";
		case WriterImageKind::World: return "World";
		case WriterImageKind::EqLaunch: return "EqLaunch";
		case WriterImageKind::Zone: return "Zone";
		}
		return "Unknown";
	}

	static std::string BlockerCodeName(BlockerCode code)
	{
		switch (code) {
		case BlockerCode::LiveWriterProcesses: return "LiveWriterProcesses";
		case BlockerCode::ProcessRecordsPresent: return "ProcessRecordsPresent";
		case BlockerCode::PendingLeaseKey: return "PendingLeaseKey";
		case BlockerCode::ActiveLease: return "ActiveLease";
		case BlockerCode::LeaseOwnershipMismatch: return "LeaseOwnershipMismatch";
		case BlockerCode::ActiveSession: return "ActiveSession";
		case BlockerCode::UnreleasedHistory: return "UnreleasedHistory";
		case BlockerCode::SessionHistoryMismatch: return "SessionHistoryMismatch";
		case BlockerCode::CoinPending: return "CoinPending";
		case BlockerCode::CoinUnavailable: return "CoinUnavailable";
		case BlockerCode::PendingOperationsPending: return "PendingOperationsPending";
		case BlockerCode::PendingOperationsUnavailable: return "PendingOperationsUnavailable";
		case BlockerCode::UncompletedReceipt: return "UncompletedReceipt";
		case BlockerCode::UnappliedReceipt: return "UnappliedReceipt";
		case BlockerCode::SchemaUnavailable: return "SchemaUnavailable";
		case BlockerCode::MalformedData: return "MalformedData";
		case BlockerCode::QueryFailure: return "QueryFailure";
		}
		return "Unknown";
	}

	static std::string ClassificationName(BlockerClassification classification)
	{
		switch (classification) {
		case BlockerClassification::Clear: return "Clear";
		case BlockerClassification::LiveWriters: return "LiveWriters";
		case BlockerClassification::DatabaseUnavailable: return "DatabaseUnavailable";
		case BlockerClassification::Blocked: return "Blocked";
		}
		return "Unknown";
	}

	static std::string ExpectedCodes(std::initializer_list<BlockerCode> codes)
	{
		std::string out;
		for (const BlockerCode code : codes) {
			if (!out.empty()) out += "|";
			out += BlockerCodeName(code);
		}
		return out;
	}

	static std::string CodesToString(const std::vector<BlockerCode> &codes)
	{
		std::string out;
		for (const BlockerCode code : codes) {
			if (!out.empty()) out += "|";
			out += BlockerCodeName(code);
		}
		return out;
	}

	static std::string JoinFragments(std::initializer_list<const char *> fragments)
	{
		std::string out;
		for (const char *fragment : fragments) {
			if (!out.empty()) out += "; ";
			out += fragment;
		}
		return out;
	}

	static WriterProcess MakeWriter(uint32_t pid, const char *image, WriterImageKind kind)
	{
		WriterProcess writer;
		writer.pid = pid;
		writer.image = image;
		writer.kind = kind;
		return writer;
	}

	void AssertNotContains(const std::string &text, const std::string &needle, const std::string &label)
	{
		TEST_ASSERT_MSG(text.find(needle) == std::string::npos,
			(label + ": unexpectedly found '" + needle + "' in '" + text + "'").c_str());
	}

	void AssertFragmentsInOrder(const std::string &text, std::initializer_list<const char *> fragments)
	{
		size_t offset = 0;
		for (const char *fragment : fragments) {
			const std::string needle(fragment);
			const size_t found = text.find(needle, offset);
			TEST_ASSERT_MSG(found != std::string::npos,
				("missing or out-of-order fragment '" + needle + "' in '" + text + "'").c_str());
			if (found == std::string::npos) return;
			offset = found + needle.size();
		}
	}

	void CheckClassification(const std::string &label, const BlockerFacts &facts,
		std::initializer_list<BlockerCode> expected_codes, BlockerClassification expected_summary)
	{
		const std::string expected = ExpectedCodes(expected_codes);
		const std::string got = CodesToString(IM::ClassifyInventoryBlocker(facts));
		TEST_ASSERT_EQUALS_MSG(expected, got, label.c_str());
		TEST_ASSERT_MSG(IM::HasInventoryBlocker(facts),
			("expected HasInventoryBlocker=true for " + label).c_str());
		const std::string summary = ClassificationName(IM::SummarizeInventoryBlocker(facts));
		TEST_ASSERT_EQUALS_MSG(ClassificationName(expected_summary), summary, label.c_str());
	}

	void CheckBlocker(const std::string &label, const BlockerFacts &facts,
		std::initializer_list<BlockerCode> expected_codes, BlockerClassification expected_summary,
		std::initializer_list<const char *> expected_fragments)
	{
		CheckClassification(label, facts, expected_codes, expected_summary);
		const std::string text = IM::FormatInventoryBlocker(facts);
		TEST_ASSERT_MSG(text != "no inventory blockers",
			("blocker facts formatted as clear: " + label + " -> " + text).c_str());
		AssertFragmentsInOrder(text, expected_fragments);
	}

	void CheckClear(const std::string &label, const BlockerFacts &facts)
	{
		const std::vector<BlockerCode> codes = IM::ClassifyInventoryBlocker(facts);
		TEST_ASSERT_MSG(codes.empty(),
			("expected no blocker codes for " + label + " but got " + CodesToString(codes)).c_str());
		TEST_ASSERT_MSG(!IM::HasInventoryBlocker(facts),
			("expected HasInventoryBlocker=false for " + label).c_str());
		TEST_ASSERT_EQUALS_MSG(std::string("Clear"), ClassificationName(IM::SummarizeInventoryBlocker(facts)),
			label.c_str());
		TEST_ASSERT_EQUALS_MSG(std::string("no inventory blockers"), IM::FormatInventoryBlocker(facts),
			label.c_str());
	}

	void WriterImageExactBasenames()
	{
		TEST_ASSERT_EQUALS(std::string("World"),
			KindName(IM::ClassifyInventoryMaintenanceWriterImage("world.exe")));
		TEST_ASSERT_EQUALS(std::string("EqLaunch"),
			KindName(IM::ClassifyInventoryMaintenanceWriterImage("eqlaunch.exe")));
		TEST_ASSERT_EQUALS(std::string("Zone"),
			KindName(IM::ClassifyInventoryMaintenanceWriterImage("zone.exe")));
		TEST_ASSERT(IM::IsInventoryMaintenanceWriterImage("world.exe"));
		TEST_ASSERT(IM::IsInventoryMaintenanceWriterImage("eqlaunch.exe"));
		TEST_ASSERT(IM::IsInventoryMaintenanceWriterImage("zone.exe"));
		// world.exe is a writer for offline-maintenance safety, not just zone/eqlaunch.
		TEST_ASSERT(IM::ClassifyInventoryMaintenanceWriterImage("world.exe") == WriterImageKind::World);
	}

	void WriterImageCaseInsensitive()
	{
		const char *world[] = {"WORLD.EXE", "World.Exe", "wOrLd.eXe"};
		for (const char *image : world) {
			TEST_ASSERT_EQUALS_MSG(std::string("World"),
				KindName(IM::ClassifyInventoryMaintenanceWriterImage(image)), image);
			TEST_ASSERT_MSG(IM::IsInventoryMaintenanceWriterImage(image), image);
		}
		const char *eqlaunch[] = {"EQLAUNCH.EXE", "EqLaunch.Exe", "eQlAuNcH.eXe"};
		for (const char *image : eqlaunch) {
			TEST_ASSERT_EQUALS_MSG(std::string("EqLaunch"),
				KindName(IM::ClassifyInventoryMaintenanceWriterImage(image)), image);
			TEST_ASSERT_MSG(IM::IsInventoryMaintenanceWriterImage(image), image);
		}
		const char *zone[] = {"ZONE.EXE", "Zone.Exe", "zOnE.eXe"};
		for (const char *image : zone) {
			TEST_ASSERT_EQUALS_MSG(std::string("Zone"),
				KindName(IM::ClassifyInventoryMaintenanceWriterImage(image)), image);
			TEST_ASSERT_MSG(IM::IsInventoryMaintenanceWriterImage(image), image);
		}
	}

	void WriterImagePathPrefixes()
	{
		struct Case {
			const char *image;
			WriterImageKind kind;
		};
		const Case cases[] = {
			{"C:\\EQEmu\\Release-NMS-Server\\Build\\bin\\Release\\world.exe", WriterImageKind::World},
			{"C:/EQEmu/Release-NMS-Server/Build/bin/Release/world.exe", WriterImageKind::World},
			{"/opt/eqemu/bin/world.exe", WriterImageKind::World},
			{"/world.exe", WriterImageKind::World},
			{"\\\\fileserver\\share\\world.exe", WriterImageKind::World},
			{"relative\\dir/world.exe", WriterImageKind::World},
			{"C:\\EQEmu\\Release-NMS-Server\\Build\\bin\\Release\\eqlaunch.exe", WriterImageKind::EqLaunch},
			{"C:/EQEmu/Release-NMS-Server/Build/bin/Release/eqlaunch.exe", WriterImageKind::EqLaunch},
			{"/opt/eqemu/bin/eqlaunch.exe", WriterImageKind::EqLaunch},
			{"./eqlaunch.exe", WriterImageKind::EqLaunch},
			{"../bin/EQLAUNCH.EXE", WriterImageKind::EqLaunch},
			{"C:\\EQEmu\\Release-NMS-Server\\zone.exe", WriterImageKind::Zone},
			{"C:/EQEmu/Release-NMS-Server/zone.exe", WriterImageKind::Zone},
			{"/usr/local/bin/zone.exe", WriterImageKind::Zone},
			{"..\\bin\\Zone.Exe", WriterImageKind::Zone},
			{"\\\\server\\share\\dir\\ZONE.EXE", WriterImageKind::Zone},
		};
		for (const Case &test_case : cases) {
			TEST_ASSERT_EQUALS_MSG(KindName(test_case.kind),
				KindName(IM::ClassifyInventoryMaintenanceWriterImage(test_case.image)), test_case.image);
			TEST_ASSERT_MSG(IM::IsInventoryMaintenanceWriterImage(test_case.image),
				(std::string("expected writer image: ") + test_case.image).c_str());
		}
	}

	void WriterImageNegativeNames()
	{
		const char *images[] = {
			"", "world", "eqlaunch", "zone", "WORLD", "ZONE", "EqLaunch",
			"world.exe.bak", "world.exe.old", "world.exe.tmp", "world.exe.", "world.exe ",
			" world.exe", "world.exe\t", "world.exe\n", "world.exe:stream", "world..exe",
			"world .exe", "world.exe.exe", "myworld.exe", "notworld.exe", "xworld.exe",
			"worldx.exe", ".world.exe",
			"eqlaunch.exe.bak", "eqlaunch.exe ", "eqlaunch.exe.old", "myeqlaunch.exe",
			"eqlaunch.exe.exe", ".eqlaunch.exe",
			"zone.exe.bak", "zone.exe.old", "zone.exe ", "zone.exe\t", "zone.exe:1",
			"myzone.exe", "zone.exe.exe", "zhone.exe", "zonex.exe", ".zone.exe",
		};
		for (const char *image : images) {
			TEST_ASSERT_MSG(KindName(IM::ClassifyInventoryMaintenanceWriterImage(image)) == "None",
				(std::string("expected None for image: '") + image + "'").c_str());
			TEST_ASSERT_MSG(!IM::IsInventoryMaintenanceWriterImage(image),
				(std::string("expected non-writer image: '") + image + "'").c_str());
		}
	}

	void WriterImageNegativePaths()
	{
		const char *images[] = {
			"C:\\world.exe\\child.exe",
			"C:\\dir\\world.exe\\zone.exe.bak",
			"C:\\dir\\world.exe/child.exe",
			"world.exe/child",
			"world.exe\\",
			"C:\\world.exe\\",
			"C:\\dir\\",
			"/",
			".",
			"..",
			"C:world.exe",
			"C:\\fakeworld.exe",
			"C:\\dir\\world.exe.pdb",
			"dir/zone.exe.bak",
			"\\\\server\\share\\eqlaunch.exe.bak",
			"eqlaunch.exe/..",
		};
		for (const char *image : images) {
			TEST_ASSERT_MSG(KindName(IM::ClassifyInventoryMaintenanceWriterImage(image)) == "None",
				(std::string("expected None for path: '") + image + "'").c_str());
			TEST_ASSERT_MSG(!IM::IsInventoryMaintenanceWriterImage(image),
				(std::string("expected non-writer path: '") + image + "'").c_str());
		}
	}

	void WriterProcessFormatting()
	{
		const std::vector<WriterProcess> none;
		TEST_ASSERT_EQUALS(std::string("count=0"), IM::FormatWriterProcesses(none));
		const WriterProcess world = MakeWriter(123, "world.exe", WriterImageKind::World);
		const WriterProcess eqlaunch = MakeWriter(456, "eqlaunch.exe", WriterImageKind::EqLaunch);
		const WriterProcess zone = MakeWriter(789, "zone.exe", WriterImageKind::Zone);
		const std::vector<WriterProcess> writers{world, eqlaunch, zone};
		TEST_ASSERT_EQUALS(std::string("count=3, world.exe pid=123, eqlaunch.exe pid=456, zone.exe pid=789"),
			IM::FormatWriterProcesses(writers));
		std::vector<WriterProcess> unnamed(1);
		unnamed[0].pid = 7;
		unnamed[0].kind = WriterImageKind::None;
		TEST_ASSERT_EQUALS(std::string("count=1, ? pid=7"), IM::FormatWriterProcesses(unnamed));
	}

	void WriterScanFormatting()
	{
		WriterScan unavailable;
		unavailable.enumeration_ok = false;
		TEST_ASSERT(!unavailable.HasWriters());
		TEST_ASSERT_EQUALS(std::string("unavailable (process enumeration failed; quiescence not proven)"),
			IM::FormatWriterScan(unavailable));

		WriterScan absent;
		absent.enumeration_ok = true;
		TEST_ASSERT(!absent.HasWriters());
		TEST_ASSERT_EQUALS(std::string("absent (count=0)"), IM::FormatWriterScan(absent));

		WriterScan present;
		present.enumeration_ok = true;
		present.writers.push_back(MakeWriter(321, "ZONE.EXE", WriterImageKind::Zone));
		present.writers.push_back(MakeWriter(99, "world.exe", WriterImageKind::World));
		TEST_ASSERT(present.HasWriters());
		TEST_ASSERT_EQUALS(std::string("present (count=2, ZONE.EXE pid=321, world.exe pid=99)"),
			IM::FormatWriterScan(present));

		WriterScan failed_with_writers;
		failed_with_writers.enumeration_ok = false;
		failed_with_writers.writers = present.writers;
		TEST_ASSERT(failed_with_writers.HasWriters());
		// A failed enumeration never proves quiescence, even if some writers were seen.
		TEST_ASSERT_EQUALS(std::string("unavailable (process enumeration failed; quiescence not proven)"),
			IM::FormatWriterScan(failed_with_writers));
	}

	void ProcessKeyPrefixBasics()
	{
		TEST_ASSERT_EQUALS(std::string("(none)"), IM::FormatProcessKeyPrefix(""));
		TEST_ASSERT_EQUALS(std::string("(none)"), IM::FormatProcessKeyPrefix("", 8));
		TEST_ASSERT_EQUALS(std::string("6d6eb47b..."), IM::FormatProcessKeyPrefix("6d6eb47b07ece07d"));
		TEST_ASSERT_EQUALS(std::string("6d6eb47b..."), IM::FormatProcessKeyPrefix("6d6eb47b07ece07d", 8));
		TEST_ASSERT_EQUALS(std::string("abc"), IM::FormatProcessKeyPrefix("abc"));
		TEST_ASSERT_EQUALS(std::string("12345678"), IM::FormatProcessKeyPrefix("12345678"));
		TEST_ASSERT_EQUALS(std::string("12345678..."), IM::FormatProcessKeyPrefix("123456789"));
		TEST_ASSERT_EQUALS(std::string("abcdefgh..."), IM::FormatProcessKeyPrefix("abcdefghij"));
	}

	void ProcessKeyPrefixCustomLengths()
	{
		const std::string key = "abcdefghijklmnop";
		TEST_ASSERT_EQUALS(std::string("abcd..."), IM::FormatProcessKeyPrefix(key, 4));
		TEST_ASSERT_EQUALS(std::string("a..."), IM::FormatProcessKeyPrefix(key, 1));
		TEST_ASSERT_EQUALS(std::string("..."), IM::FormatProcessKeyPrefix(key, 0));
		TEST_ASSERT_EQUALS(std::string("abcdefghijklmnop"), IM::FormatProcessKeyPrefix(key, 16));
		TEST_ASSERT_EQUALS(std::string("abcdefghijklmnop"), IM::FormatProcessKeyPrefix(key, 17));
		TEST_ASSERT_EQUALS(std::string("abcdefghijklmnop"), IM::FormatProcessKeyPrefix(key, 1000));
		TEST_ASSERT_EQUALS(std::string("abc"), IM::FormatProcessKeyPrefix("abc", 4));
		TEST_ASSERT_EQUALS(std::string("abcd"), IM::FormatProcessKeyPrefix("abcd", 4));
		TEST_ASSERT_EQUALS(std::string("(none)"), IM::FormatProcessKeyPrefix("", 0));
		TEST_ASSERT_EQUALS(std::string("(none)"), IM::FormatProcessKeyPrefix("", 1000));
	}

	void ProcessKeyPrefixSanitizesUnsafeCharacters()
	{
		TEST_ASSERT_EQUALS(std::string("abc?defg..."), IM::FormatProcessKeyPrefix("abc/defghi", 8));
		TEST_ASSERT_EQUALS(std::string("abc?defg..."), IM::FormatProcessKeyPrefix("abc\\defghi", 8));
		const std::string unsafe_chars = " \t\n\r\"'=;?/\\|&$%#@!~*()[]{}<>,+^`";
		for (const char c : unsafe_chars) {
			std::string key = "abc";
			key.push_back(c);
			key += "def";
			TEST_ASSERT_EQUALS_MSG(std::string("abc?def"), IM::FormatProcessKeyPrefix(key, 7),
				(std::string("unsafe char value=") +
					std::to_string(static_cast<int>(static_cast<unsigned char>(c)))).c_str());
		}
		const std::string safe_chars =
			"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:_.-";
		TEST_ASSERT_EQUALS(safe_chars, IM::FormatProcessKeyPrefix(safe_chars, 100));

		const std::string with_nul("abc\0def", 7);
		TEST_ASSERT_EQUALS(std::string("abc?def"), IM::FormatProcessKeyPrefix(with_nul, 7));

		const unsigned int non_ascii[] = {0x7fu, 0x80u, 0xffu};
		for (const unsigned int value : non_ascii) {
			std::string key = "abc";
			key.push_back(static_cast<char>(value));
			key += "def";
			TEST_ASSERT_EQUALS_MSG(std::string("abc?def"), IM::FormatProcessKeyPrefix(key, 7),
				(std::string("non-ASCII byte=") + std::to_string(value)).c_str());
		}
	}

	void ProcessKeyPrefixRedactsFullKey()
	{
		const std::string key = "6d6eb47b07ece07dSECRETTAIL";
		const std::string prefix = IM::FormatProcessKeyPrefix(key);
		TEST_ASSERT_EQUALS(std::string("6d6eb47b..."), prefix);
		TEST_ASSERT_EQUALS(size_t(11), prefix.size());
		TEST_ASSERT(prefix.find(key) == std::string::npos);
		TEST_ASSERT(prefix.find(key.substr(8)) == std::string::npos);
		TEST_ASSERT(prefix.find("SECRET") == std::string::npos);

		const std::string token(64, 'a');
		const std::string token_prefix = IM::FormatProcessKeyPrefix(token);
		TEST_ASSERT_EQUALS(std::string("aaaaaaaa..."), token_prefix);
		TEST_ASSERT(token_prefix.find(token) == std::string::npos);

		const std::string binary_key = std::string("6d6eb47b") + std::string(40, '\x01') + "TAIL";
		const std::string binary_prefix = IM::FormatProcessKeyPrefix(binary_key);
		TEST_ASSERT_EQUALS(std::string("6d6eb47b..."), binary_prefix);
		TEST_ASSERT(binary_prefix.find("TAIL") == std::string::npos);
	}

	void ExitCodeContract()
	{
		TEST_ASSERT_EQUALS(0, static_cast<int>(ExitCode::Clean));
		TEST_ASSERT_EQUALS(2, static_cast<int>(ExitCode::Usage));
		TEST_ASSERT_EQUALS(3, static_cast<int>(ExitCode::ConfigOrGate));
		TEST_ASSERT_EQUALS(4, static_cast<int>(ExitCode::QueryFailure));
		TEST_ASSERT_EQUALS(5, static_cast<int>(ExitCode::ReconcileFailure));
		TEST_ASSERT_EQUALS(6, static_cast<int>(ExitCode::Unexpected));
		TEST_ASSERT_EQUALS(7, static_cast<int>(ExitCode::LiveWriters));
		TEST_ASSERT_EQUALS(10, static_cast<int>(ExitCode::AuditBlockersFound));
		TEST_ASSERT_EQUALS(11, static_cast<int>(ExitCode::OfflineReleaseRefused));
	}

	void BlockerClearFacts()
	{
		const BlockerFacts facts;
		CheckClear("default BlockerFacts", facts);
		TEST_ASSERT_EQUALS(std::string("no inventory blockers"), IM::FormatInventoryBlocker(facts));
	}

	void BlockerWriterFacts()
	{
		BlockerFacts facts;
		facts.writer_process_present = true;
		CheckBlocker("writer process present", facts, {BlockerCode::LiveWriterProcesses},
			BlockerClassification::LiveWriters, {"live writer processes present"});
	}

	void BlockerProcessRecordFacts()
	{
		BlockerFacts facts;
		facts.process_record_present = true;
		CheckBlocker("inventory process record present", facts, {BlockerCode::ProcessRecordsPresent},
			BlockerClassification::Blocked, {"inventory process record present"});
	}

	void BlockerSchemaAndQueryFacts()
	{
		BlockerFacts schema;
		schema.schema_unavailable = true;
		CheckBlocker("schema unavailable", schema, {BlockerCode::SchemaUnavailable},
			BlockerClassification::DatabaseUnavailable, {"schema unavailable"});

		BlockerFacts query;
		query.query_failure = true;
		CheckBlocker("query failure", query, {BlockerCode::QueryFailure},
			BlockerClassification::DatabaseUnavailable, {"query failure"});

		BlockerFacts both = schema;
		both.query_failure = true;
		CheckBlocker("schema + query failure", both,
			{BlockerCode::SchemaUnavailable, BlockerCode::QueryFailure},
			BlockerClassification::DatabaseUnavailable, {"schema unavailable", "query failure"});
	}

	void BlockerMalformedFacts()
	{
		BlockerFacts facts;
		facts.malformed_data = true;
		CheckBlocker("malformed session/history/lease data", facts, {BlockerCode::MalformedData},
			BlockerClassification::Blocked, {"malformed session/history/lease data"});
	}

	void BlockerLeaseFacts()
	{
		BlockerFacts pending;
		pending.lease_row_present = true;
		pending.lease_pending = true;
		pending.lease_epoch = 69;
		pending.lease_account_id = 3;
		CheckBlocker("pending lease key", pending, {BlockerCode::PendingLeaseKey},
			BlockerClassification::Blocked,
			{"lease pending epoch=69 account=3 pending=yes"});
		const std::string pending_text = IM::FormatInventoryBlocker(pending);
		TEST_ASSERT(pending_text.find("lease active") == std::string::npos);
		TEST_ASSERT(pending_text.find("pending=yes") != std::string::npos);

		BlockerFacts active;
		active.lease_row_present = true;
		active.lease_active = true;
		active.lease_epoch = 69;
		active.lease_account_id = 3;
		CheckBlocker("active lease", active, {BlockerCode::ActiveLease},
			BlockerClassification::Blocked,
			{"lease active epoch=69 account=3 pending=no"});
		const std::string active_text = IM::FormatInventoryBlocker(active);
		TEST_ASSERT(active_text.find("lease pending") == std::string::npos);
		TEST_ASSERT(active_text.find("pending=yes") == std::string::npos);
		TEST_ASSERT(active_text.find("pending=no") != std::string::npos);

		BlockerFacts active_with_pending = active;
		active_with_pending.lease_pending = true;
		CheckBlocker("active lease with pending key", active_with_pending,
			{BlockerCode::PendingLeaseKey, BlockerCode::ActiveLease},
			BlockerClassification::Blocked,
			{"lease active epoch=69 account=3 pending=yes"});
	}

	void BlockerLeaseOwnershipMismatchFacts()
	{
		BlockerFacts mismatch;
		mismatch.lease_ownership_mismatch = true;
		CheckBlocker("lease ownership mismatch flag", mismatch, {BlockerCode::LeaseOwnershipMismatch},
			BlockerClassification::Blocked, {"lease ownership mismatch"});

		BlockerFacts active_with_mismatch;
		active_with_mismatch.lease_row_present = true;
		active_with_mismatch.lease_active = true;
		active_with_mismatch.lease_ownership_mismatch = true;
		active_with_mismatch.lease_epoch = 70;
		active_with_mismatch.lease_account_id = 4;
		CheckBlocker("active lease with ownership mismatch", active_with_mismatch,
			{BlockerCode::ActiveLease, BlockerCode::LeaseOwnershipMismatch},
			BlockerClassification::Blocked,
			{"lease active epoch=70 account=4 pending=no", "lease ownership mismatch"});
	}

	void BlockerSessionFacts()
	{
		BlockerFacts session;
		session.session_row_present = true;
		session.session_active = true;
		session.session_epoch = 341;
		session.session_account_id = 3;
		session.session_zone_id = 712;
		session.session_instance_id = 396;
		CheckBlocker("active session", session, {BlockerCode::ActiveSession},
			BlockerClassification::Blocked,
			{"session active epoch=341 zone=712 instance=396 account=3"});

		BlockerFacts inactive;
		inactive.session_row_present = true;
		inactive.session_active = false;
		inactive.session_epoch = 341;
		inactive.session_account_id = 3;
		inactive.session_zone_id = 712;
		inactive.session_instance_id = 396;
		CheckClear("inactive session row only", inactive);

		BlockerFacts active_without_row;
		active_without_row.session_active = true;
		CheckClassification("session_active flag without row", active_without_row,
			{BlockerCode::ActiveSession}, BlockerClassification::Blocked);
	}

	void BlockerHistoryFacts()
	{
		BlockerFacts unreleased;
		unreleased.history_row_present = true;
		unreleased.history_released = false;
		unreleased.history_epoch = 341;
		CheckBlocker("unreleased history", unreleased, {BlockerCode::UnreleasedHistory},
			BlockerClassification::Blocked, {"history unreleased epoch=341"});

		BlockerFacts released;
		released.history_row_present = true;
		released.history_released = true;
		released.history_epoch = 341;
		CheckClear("released history only", released);

		const BlockerFacts absent;
		CheckClear("absent history", absent);
	}

	void BlockerSessionHistoryMismatchFacts()
	{
		BlockerFacts mismatch;
		mismatch.session_history_mismatch = true;
		CheckBlocker("session/history mismatch flag", mismatch,
			{BlockerCode::SessionHistoryMismatch}, BlockerClassification::Blocked,
			{"session/history mismatch"});

		BlockerFacts combined;
		combined.session_row_present = true;
		combined.session_active = true;
		combined.session_epoch = 341;
		combined.session_account_id = 3;
		combined.session_zone_id = 712;
		combined.session_instance_id = 396;
		combined.history_row_present = true;
		combined.history_released = false;
		combined.history_epoch = 341;
		combined.session_history_mismatch = true;
		CheckBlocker("active session with unreleased mismatched history", combined,
			{BlockerCode::ActiveSession, BlockerCode::UnreleasedHistory,
				BlockerCode::SessionHistoryMismatch},
			BlockerClassification::Blocked,
			{"session active epoch=341 zone=712 instance=396 account=3",
				"history unreleased epoch=341", "session/history mismatch"});
	}

	void BlockerCoinFacts()
	{
		BlockerFacts escrow;
		escrow.coin_escrow_pending = true;
		CheckBlocker("coin pending escrow", escrow, {BlockerCode::CoinPending},
			BlockerClassification::Blocked, {"coin pending (escrow)"});
		TEST_ASSERT(IM::FormatInventoryBlocker(escrow).find("purchase") == std::string::npos);

		BlockerFacts purchase;
		purchase.coin_purchase_pending = true;
		CheckBlocker("coin pending purchase", purchase, {BlockerCode::CoinPending},
			BlockerClassification::Blocked, {"coin pending (purchase)"});
		TEST_ASSERT(IM::FormatInventoryBlocker(purchase).find("escrow") == std::string::npos);

		BlockerFacts both = escrow;
		both.coin_purchase_pending = true;
		CheckBlocker("coin pending escrow + purchase", both, {BlockerCode::CoinPending},
			BlockerClassification::Blocked,
			{"coin pending (escrow)", "coin pending (purchase)"});

		BlockerFacts unavailable;
		unavailable.coin_unavailable = true;
		CheckBlocker("coin unavailable", unavailable, {BlockerCode::CoinUnavailable},
			BlockerClassification::DatabaseUnavailable, {"coin unavailable"});

		BlockerFacts pending_but_unavailable = escrow;
		pending_but_unavailable.coin_unavailable = true;
		CheckBlocker("coin pending + coin unavailable", pending_but_unavailable,
			{BlockerCode::CoinPending, BlockerCode::CoinUnavailable},
			BlockerClassification::DatabaseUnavailable,
			{"coin pending (escrow)", "coin unavailable"});
	}

	void BlockerPendingOperationsFacts()
	{
		BlockerFacts pending;
		pending.pending_operations_pending = true;
		CheckBlocker("pending operations pending", pending, {BlockerCode::PendingOperationsPending},
			BlockerClassification::Blocked, {"pending operations pending"});

		BlockerFacts unavailable;
		unavailable.pending_operations_unavailable = true;
		CheckBlocker("pending operations unavailable", unavailable,
			{BlockerCode::PendingOperationsUnavailable},
			BlockerClassification::DatabaseUnavailable, {"pending operations unavailable"});

		BlockerFacts both = pending;
		both.pending_operations_unavailable = true;
		CheckBlocker("pending operations pending + unavailable", both,
			{BlockerCode::PendingOperationsPending, BlockerCode::PendingOperationsUnavailable},
			BlockerClassification::DatabaseUnavailable,
			{"pending operations pending", "pending operations unavailable"});
	}

	void BlockerReceiptFacts()
	{
		BlockerFacts uncompleted;
		uncompleted.uncompleted_live_receipts = 3;
		CheckBlocker("uncompleted live receipts", uncompleted, {BlockerCode::UncompletedReceipt},
			BlockerClassification::Blocked, {"uncompleted live receipts=3"});

		BlockerFacts live;
		live.unapplied_live_receipts = 2;
		CheckBlocker("unapplied live receipts", live, {BlockerCode::UnappliedReceipt},
			BlockerClassification::Blocked, {"unapplied live receipts=2"});

		BlockerFacts escrow;
		escrow.unapplied_escrow_receipts = 4;
		CheckBlocker("unapplied escrow receipts", escrow, {BlockerCode::UnappliedReceipt},
			BlockerClassification::Blocked, {"unapplied escrow receipts=4"});

		BlockerFacts house;
		house.unapplied_house_receipts = 5;
		CheckBlocker("unapplied house receipts", house, {BlockerCode::UnappliedReceipt},
			BlockerClassification::Blocked, {"unapplied house receipts=5"});

		BlockerFacts purchase;
		purchase.unresolved_purchase_receipts = 6;
		CheckBlocker("unresolved purchase receipts", purchase, {BlockerCode::UnappliedReceipt},
			BlockerClassification::Blocked, {"unresolved purchase receipts=6"});

		BlockerFacts all;
		all.uncompleted_live_receipts = 1;
		all.unapplied_live_receipts = 2;
		all.unapplied_escrow_receipts = 3;
		all.unapplied_house_receipts = 4;
		all.unresolved_purchase_receipts = 5;
		CheckBlocker("all receipt categories", all,
			{BlockerCode::UncompletedReceipt, BlockerCode::UnappliedReceipt},
			BlockerClassification::Blocked,
			{"uncompleted live receipts=1", "unapplied live receipts=2",
				"unapplied escrow receipts=3", "unapplied house receipts=4",
				"unresolved purchase receipts=5"});

		BlockerFacts zero;
		zero.uncompleted_live_receipts = 0;
		zero.unapplied_live_receipts = 0;
		zero.unapplied_escrow_receipts = 0;
		zero.unapplied_house_receipts = 0;
		zero.unresolved_purchase_receipts = 0;
		CheckClear("zero receipt counts", zero);
	}

	void BlockerAllCategoriesOrdering()
	{
		BlockerFacts all;
		all.writer_process_present = true;
		all.process_record_present = true;
		all.schema_unavailable = true;
		all.query_failure = true;
		all.malformed_data = true;
		all.lease_row_present = true;
		all.lease_pending = true;
		all.lease_active = true;
		all.lease_ownership_mismatch = true;
		all.lease_epoch = 69;
		all.lease_account_id = 3;
		all.session_row_present = true;
		all.session_active = true;
		all.session_epoch = 341;
		all.session_account_id = 3;
		all.session_zone_id = 712;
		all.session_instance_id = 396;
		all.history_row_present = true;
		all.history_released = false;
		all.history_epoch = 341;
		all.session_history_mismatch = true;
		all.coin_escrow_pending = true;
		all.coin_purchase_pending = true;
		all.coin_unavailable = true;
		all.pending_operations_pending = true;
		all.pending_operations_unavailable = true;
		all.uncompleted_live_receipts = 1;
		all.unapplied_live_receipts = 2;
		all.unapplied_escrow_receipts = 3;
		all.unapplied_house_receipts = 4;
		all.unresolved_purchase_receipts = 5;
		all.detail = "audit-row=7";

		CheckClassification("all blocker categories", all,
			{BlockerCode::LiveWriterProcesses, BlockerCode::ProcessRecordsPresent,
				BlockerCode::SchemaUnavailable, BlockerCode::QueryFailure,
				BlockerCode::MalformedData, BlockerCode::PendingLeaseKey,
				BlockerCode::ActiveLease, BlockerCode::LeaseOwnershipMismatch,
				BlockerCode::ActiveSession, BlockerCode::UnreleasedHistory,
				BlockerCode::SessionHistoryMismatch, BlockerCode::CoinPending,
				BlockerCode::CoinUnavailable, BlockerCode::PendingOperationsPending,
				BlockerCode::PendingOperationsUnavailable, BlockerCode::UncompletedReceipt,
				BlockerCode::UnappliedReceipt},
			BlockerClassification::LiveWriters);

		const std::string expected_format = JoinFragments({
			"live writer processes present",
			"inventory process record present",
			"schema unavailable",
			"query failure",
			"malformed session/history/lease data",
			"lease active epoch=69 account=3 pending=yes",
			"lease ownership mismatch",
			"session active epoch=341 zone=712 instance=396 account=3",
			"history unreleased epoch=341",
			"session/history mismatch",
			"coin pending (escrow)",
			"coin pending (purchase)",
			"coin unavailable",
			"pending operations pending",
			"pending operations unavailable",
			"uncompleted live receipts=1",
			"unapplied live receipts=2",
			"unapplied escrow receipts=3",
			"unapplied house receipts=4",
			"unresolved purchase receipts=5",
			"detail=audit-row=7",
		});
		TEST_ASSERT_EQUALS(expected_format, IM::FormatInventoryBlocker(all));
	}

	void BlockerSummaryPrecedence()
	{
		BlockerFacts writer;
		writer.writer_process_present = true;
		writer.schema_unavailable = true;
		writer.query_failure = true;
		writer.coin_unavailable = true;
		writer.pending_operations_unavailable = true;
		writer.lease_row_present = true;
		writer.lease_active = true;
		CheckClassification("writer dominates unavailable/blocked facts", writer,
			{BlockerCode::LiveWriterProcesses, BlockerCode::SchemaUnavailable,
				BlockerCode::QueryFailure, BlockerCode::ActiveLease,
				BlockerCode::CoinUnavailable, BlockerCode::PendingOperationsUnavailable},
			BlockerClassification::LiveWriters);

		BlockerFacts no_writer = writer;
		no_writer.writer_process_present = false;
		CheckClassification("unavailable facts dominate ordinary blocker", no_writer,
			{BlockerCode::SchemaUnavailable, BlockerCode::QueryFailure,
				BlockerCode::ActiveLease, BlockerCode::CoinUnavailable,
				BlockerCode::PendingOperationsUnavailable},
			BlockerClassification::DatabaseUnavailable);

		BlockerFacts only_blocked;
		only_blocked.process_record_present = true;
		only_blocked.malformed_data = true;
		only_blocked.lease_row_present = true;
		only_blocked.lease_active = true;
		CheckClassification("ordinary blockers only", only_blocked,
			{BlockerCode::ProcessRecordsPresent, BlockerCode::MalformedData,
				BlockerCode::ActiveLease},
			BlockerClassification::Blocked);
	}

	void BlockerFailClosedInvariants()
	{
		struct SingleFactCase {
			std::string label;
			BlockerFacts facts;
			BlockerCode code;
			BlockerClassification summary;
		};
		std::vector<SingleFactCase> cases;
		auto add_case = [&cases](const std::string &label, const BlockerFacts &facts,
			BlockerCode code, BlockerClassification summary) {
			SingleFactCase entry;
			entry.label = label;
			entry.facts = facts;
			entry.code = code;
			entry.summary = summary;
			cases.push_back(entry);
		};
		{
			BlockerFacts facts;
			facts.writer_process_present = true;
			add_case("writer present", facts, BlockerCode::LiveWriterProcesses,
				BlockerClassification::LiveWriters);
		}
		{
			BlockerFacts facts;
			facts.process_record_present = true;
			add_case("process record present", facts, BlockerCode::ProcessRecordsPresent,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.schema_unavailable = true;
			add_case("schema unavailable", facts, BlockerCode::SchemaUnavailable,
				BlockerClassification::DatabaseUnavailable);
		}
		{
			BlockerFacts facts;
			facts.query_failure = true;
			add_case("query failure", facts, BlockerCode::QueryFailure,
				BlockerClassification::DatabaseUnavailable);
		}
		{
			BlockerFacts facts;
			facts.malformed_data = true;
			add_case("malformed data", facts, BlockerCode::MalformedData,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.lease_pending = true;
			add_case("pending lease flag without row", facts, BlockerCode::PendingLeaseKey,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.lease_active = true;
			add_case("active lease flag without row", facts, BlockerCode::ActiveLease,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.lease_ownership_mismatch = true;
			add_case("lease ownership mismatch", facts, BlockerCode::LeaseOwnershipMismatch,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.session_active = true;
			add_case("active session flag without row", facts, BlockerCode::ActiveSession,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.history_row_present = true;
			add_case("unreleased history", facts, BlockerCode::UnreleasedHistory,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.session_history_mismatch = true;
			add_case("session/history mismatch", facts, BlockerCode::SessionHistoryMismatch,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.coin_escrow_pending = true;
			add_case("coin escrow pending", facts, BlockerCode::CoinPending,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.coin_purchase_pending = true;
			add_case("coin purchase pending", facts, BlockerCode::CoinPending,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.coin_unavailable = true;
			add_case("coin unavailable", facts, BlockerCode::CoinUnavailable,
				BlockerClassification::DatabaseUnavailable);
		}
		{
			BlockerFacts facts;
			facts.pending_operations_pending = true;
			add_case("pending operations pending", facts, BlockerCode::PendingOperationsPending,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.pending_operations_unavailable = true;
			add_case("pending operations unavailable", facts, BlockerCode::PendingOperationsUnavailable,
				BlockerClassification::DatabaseUnavailable);
		}
		{
			BlockerFacts facts;
			facts.uncompleted_live_receipts = 1;
			add_case("uncompleted live receipt", facts, BlockerCode::UncompletedReceipt,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.unapplied_live_receipts = 1;
			add_case("unapplied live receipt", facts, BlockerCode::UnappliedReceipt,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.unapplied_escrow_receipts = 1;
			add_case("unapplied escrow receipt", facts, BlockerCode::UnappliedReceipt,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.unapplied_house_receipts = 1;
			add_case("unapplied house receipt", facts, BlockerCode::UnappliedReceipt,
				BlockerClassification::Blocked);
		}
		{
			BlockerFacts facts;
			facts.unresolved_purchase_receipts = 1;
			add_case("unresolved purchase receipt", facts, BlockerCode::UnappliedReceipt,
				BlockerClassification::Blocked);
		}

		for (const SingleFactCase &test_case : cases) {
			CheckClassification(test_case.label, test_case.facts, {test_case.code}, test_case.summary);
			const std::string text = IM::FormatInventoryBlocker(test_case.facts);
			TEST_ASSERT_MSG(text != "no inventory blockers",
				("blocker formatted as clear: " + test_case.label + " -> " + text).c_str());
		}
	}

	void BlockerInertFactsStayClear()
	{
		const BlockerFacts empty;
		CheckClear("empty facts", empty);

		BlockerFacts inactive_lease;
		inactive_lease.lease_row_present = true;
		inactive_lease.lease_active = false;
		inactive_lease.lease_pending = false;
		inactive_lease.lease_epoch = 69;
		inactive_lease.lease_account_id = 3;
		CheckClear("inactive non-pending lease row", inactive_lease);

		BlockerFacts inactive_session;
		inactive_session.session_row_present = true;
		inactive_session.session_active = false;
		inactive_session.session_epoch = 341;
		inactive_session.session_account_id = 3;
		inactive_session.session_zone_id = 712;
		inactive_session.session_instance_id = 396;
		CheckClear("inactive session row", inactive_session);

		BlockerFacts released_history;
		released_history.history_row_present = true;
		released_history.history_released = true;
		released_history.history_epoch = 341;
		CheckClear("released history row", released_history);

		BlockerFacts zero_counts;
		zero_counts.uncompleted_live_receipts = 0;
		zero_counts.unapplied_live_receipts = 0;
		zero_counts.unapplied_escrow_receipts = 0;
		zero_counts.unapplied_house_receipts = 0;
		zero_counts.unresolved_purchase_receipts = 0;
		CheckClear("zero receipt counts", zero_counts);

		BlockerFacts detail_only;
		detail_only.detail = "safe detail";
		CheckClear("detail only", detail_only);

		BlockerFacts numeric_fields_only;
		numeric_fields_only.lease_epoch = 69;
		numeric_fields_only.lease_account_id = 3;
		numeric_fields_only.session_epoch = 341;
		numeric_fields_only.session_account_id = 3;
		numeric_fields_only.session_zone_id = 712;
		numeric_fields_only.session_instance_id = 396;
		numeric_fields_only.history_epoch = 341;
		CheckClear("numeric fields without rows or blocker flags", numeric_fields_only);
	}

	void BlockerFormattingDetailsAndOrder()
	{
		BlockerFacts facts;
		facts.lease_row_present = true;
		facts.lease_pending = true;
		facts.lease_epoch = 69;
		facts.lease_account_id = 3;
		facts.session_row_present = true;
		facts.session_active = true;
		facts.session_epoch = 341;
		facts.session_account_id = 3;
		facts.session_zone_id = 712;
		facts.session_instance_id = 396;
		facts.history_row_present = true;
		facts.history_released = false;
		facts.history_epoch = 341;
		facts.session_history_mismatch = true;
		facts.uncompleted_live_receipts = 2;
		facts.unapplied_escrow_receipts = 4;
		facts.detail = "audit-row=7";

		CheckClassification("pending lease + active session + unreleased history", facts,
			{BlockerCode::PendingLeaseKey, BlockerCode::ActiveSession,
				BlockerCode::UnreleasedHistory, BlockerCode::SessionHistoryMismatch,
				BlockerCode::UncompletedReceipt, BlockerCode::UnappliedReceipt},
			BlockerClassification::Blocked);
		const std::string expected = JoinFragments({
			"lease pending epoch=69 account=3 pending=yes",
			"session active epoch=341 zone=712 instance=396 account=3",
			"history unreleased epoch=341",
			"session/history mismatch",
			"uncompleted live receipts=2",
			"unapplied escrow receipts=4",
			"detail=audit-row=7",
		});
		TEST_ASSERT_EQUALS(expected, IM::FormatInventoryBlocker(facts));
	}

	void BlockerFormattingNeverIncludesSecrets()
	{
		const std::string token64 =
			"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
		const std::string client_key = "client-key-9f3a7c2b1d4e6f80SECRETCLIENTTAIL";
		const std::string process_key = "6d6eb47b07ece07dPROCESSTAILSECRET";
		const std::string pending_key = "pending-key-1234567890abcdefTAIL";

		BlockerFacts facts;
		facts.lease_row_present = true;
		facts.lease_active = true;
		facts.lease_pending = true;
		facts.lease_epoch = 69;
		facts.lease_account_id = 3;
		facts.lease_ownership_mismatch = true;
		facts.session_row_present = true;
		facts.session_active = true;
		facts.session_epoch = 341;
		facts.session_account_id = 3;
		facts.session_zone_id = 712;
		facts.session_instance_id = 396;
		facts.history_row_present = true;
		facts.history_released = false;
		facts.history_epoch = 341;
		facts.session_history_mismatch = true;
		facts.coin_escrow_pending = true;
		facts.coin_purchase_pending = true;
		facts.pending_operations_pending = true;
		facts.uncompleted_live_receipts = 1;
		facts.unapplied_live_receipts = 2;
		facts.detail = "audit-row=7";

		const std::string text = IM::FormatInventoryBlocker(facts);
		TEST_ASSERT(text.find("lease active epoch=69 account=3 pending=yes") != std::string::npos);
		TEST_ASSERT(text.find("detail=audit-row=7") != std::string::npos);

		const std::string secrets[] = {
			token64, token64.substr(8), client_key, process_key, process_key.substr(8),
			pending_key, "SECRET", "TAIL", "CLIENTTAIL", "PROCESSTAIL",
		};
		for (const std::string &secret : secrets) {
			AssertNotContains(text, secret, "formatted blocker output");
		}
		const char *labels[] = {"token", "client_key", "process_key", "pending_key", "request_key"};
		for (const char *label : labels) {
			AssertNotContains(text, label, "formatted blocker output");
		}

		// The process key helper is the only key-derived formatter and is prefix-only.
		const std::string redacted = IM::FormatProcessKeyPrefix(process_key);
		TEST_ASSERT_EQUALS(std::string("6d6eb47b..."), redacted);
		AssertNotContains(redacted, process_key, "process key prefix");
		AssertNotContains(redacted, "PROCESSTAIL", "process key prefix");
		AssertNotContains(redacted, "SECRET", "process key prefix");
	}
};

#endif
