#include "inventory_maintenance.h"
#include "runtime_activation_db.h"
// Optional clone-only helper. This program cannot mint or certify process death.
// The direct parent supervisor records exact owned-child wait evidence first.
#include "inventory_process_recovery.h"
#include "../kithicor_poison_custody.h"
#include "../eqemu_config.h"
#include "../platform.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

const EQEmuConfig* Config=nullptr;

namespace {
namespace Maintenance=Housing::InventoryMaintenance;
using Maintenance::ExitCode;
constexpr const char* kAuditLogPath="logs/housing_inventory_audit.log";
// Offline maintenance is a point-in-time writer check plus one strict
// transaction. It never kills processes, never takes time-based ownership, and
// never forges death reconciliation or marks receipts applied.

std::string UtcTimestamp()
{
	std::time_t now=std::time(nullptr);
	std::tm tm{};
#if defined(_WIN32)
	gmtime_s(&tm,&now);
#else
	gmtime_r(&now,&tm);
#endif
	char buffer[32]{};
	std::strftime(buffer,sizeof(buffer),"%Y-%m-%dT%H:%M:%SZ",&tm);
	return buffer;
}

std::string Join(const std::vector<std::string>& values,const std::string& separator)
{
	std::string out;
	for(const auto& value:values){
		if(!out.empty())out+=separator;
		out+=value;
	}
	return out;
}

// Appends every line to logs/housing_inventory_audit.log relative to cwd and
// echoes it to stdout. If the log cannot be written, stdout-only output is
// announced loudly on both streams. No caller passes secrets to this sink.
class AuditSink {
public:
	explicit AuditSink(std::string mode):mode_(std::move(mode)){}
	void Line(const std::string& message)
	{
		const std::string line="["+UtcTimestamp()+"] "+mode_+" "+message;
		std::cout<<line<<std::endl;
		Append(line);
	}
private:
	void Append(const std::string& line)
	{
		try{
			std::error_code error;
			std::filesystem::create_directories("logs",error);
			std::ofstream out(kAuditLogPath,std::ios::app|std::ios::binary);
			if(out){
				out<<line<<"\n";
				out.flush();
				if(out.good())return;
			}
		}catch(...){}
		WarnOnce();
	}
	void WarnOnce()
	{
		if(warned_)return;
		warned_=true;
		const std::string warning=std::string("WARNING: could not append persistent audit log ")+kAuditLogPath+" (relative cwd); continuing with stdout-only audit output";
		std::cerr<<warning<<std::endl;
		std::cout<<warning<<std::endl;
	}
	std::string mode_;
	bool warned_=false;
};

void PrintUsage(std::ostream& out)
{
	out<<"Usage:\n"
	   <<"  housing_recovery <64-lowercase-hex-process-key>  Supervised reconcile after recorded child death\n"
	   <<"  housing_recovery --audit                          Read-only inventory audit (safe any time)\n"
	   <<"  housing_recovery --release-offline                Offline maintenance release (all writers stopped)\n"
	   <<"  housing_recovery --help                           Show this help\n"
	   <<"Exit codes: 0 clean/success; 2 usage; 3 config/database/activation gate; 4 query/schema inspection failure;\n"
	   <<"            5 reconcile or offline transaction failure; 6 unexpected error; 7 live writers/quiescence unproven;\n"
	   <<"            10 audit blockers found; 11 offline release refused (blocked state).\n"
	   <<"Audit log: "<<kAuditLogPath<<" (appended relative to cwd; all audit/release lines are also printed to stdout).\n"
	   <<"Offline release requires world.exe, eqlaunch.exe and zone.exe to be absent (case-insensitive).\n";
}

// Query failure: step text never includes SQL with row values/keys.
struct QueryError {
	std::string step;
	uint32_t error_number=0;
};
struct ReleaseError {
	std::string detail;
};
struct MalformedRows {
	std::vector<std::string> issues;
};

MySQLRequestResult Q(Database& db,const std::string& sql,const std::string& step)
{
	auto rows=db.QueryDatabase(sql,false);
	if(!rows.Success())throw QueryError{step,rows.ErrorNumber()};
	return rows;
}

std::string Quote(Database& db,const std::string& value)
{
	return "'"+db.Escape(value)+"'";
}

bool ParseU64(const char* text,uint64_t& out)
{
	if(!text||!*text)return false;
	const std::string value(text);
	if(value.size()>20)return false;
	for(const unsigned char c:value)if(c<'0'||c>'9')return false;
	try{
		size_t consumed=0;
		const auto parsed=std::stoull(value,&consumed,10);
		if(consumed!=value.size())return false;
		out=parsed;
		return true;
	}catch(...){return false;}
}

bool ParseU32(const char* text,uint32_t& out)
{
	uint64_t value=0;
	if(!ParseU64(text,value)||value>UINT32_MAX)return false;
	out=static_cast<uint32_t>(value);
	return true;
}

bool ValidTokenHex(const std::string& hex)
{
	if(hex.size()!=64)return false;
	for(const unsigned char c:hex){
		if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')||(c>='a'&&c<='f')))return false;
	}
	return true;
}

std::string SafeDisplay(const char* text)
{
	if(!text)return "?";
	std::string out;
	for(const unsigned char* p=reinterpret_cast<const unsigned char*>(text);*p;++p){
		const unsigned char c=*p;
		out+= (c<0x20||c==0x7f) ? '?' : static_cast<char>(c);
	}
	return out.empty()?"?":out;
}

uint64_t CountRows(Database& db,const std::string& sql,const std::string& step)
{
	auto rows=Q(db,sql,step);
	if(rows.RowCount()!=1||!rows.begin()[0])throw QueryError{step+" (unexpected count result)",0};
	uint64_t value=0;
	if(!ParseU64(rows.begin()[0],value))throw QueryError{step+" (invalid count)",0};
	return value;
}

class Transaction {
public:
	explicit Transaction(Database& db):db_(db){}
	~Transaction(){Rollback();}
	void Begin(bool read_only=false)
	{
		auto started=db_.QueryDatabase(std::string(read_only?"START TRANSACTION READ ONLY":"START TRANSACTION"),false);
		if(!started.Success())throw QueryError{"START TRANSACTION",started.ErrorNumber()};
		active_=true;
		auto in_tx=db_.QueryDatabase(std::string("SELECT @@in_transaction"),false);
		if(!in_tx.Success()||in_tx.RowCount()!=1||!in_tx.begin()[0]||std::string(in_tx.begin()[0])!="1"){
			Rollback();
			throw QueryError{"verify @@in_transaction",in_tx.Success()?0:in_tx.ErrorNumber()};
		}
	}
	void Rollback()
	{
		if(!active_)return;
		active_=false;
		try{db_.QueryDatabase(std::string("ROLLBACK"),false);}catch(...){}
	}
	bool Commit()
	{
		if(!active_)return false;
		try{
			auto committed=db_.QueryDatabase(std::string("COMMIT"),false);
			active_=false;
			return committed.Success();
		}catch(...){
			active_=false;
			return false;
		}
	}
private:
	Database& db_;
	bool active_=false;
};

// New maintenance modes require config, an exclusive connection and the
// reconstructed-content activation gate (same gate as the supervised path).
// Exit code 3 is shared by config load, connection and gate refusal.
int OpenMaintenanceDatabase(std::unique_ptr<Database>& db,const char* label)
{
	try{
		if(!EQEmuConfig::LoadConfig("."))return static_cast<int>(ExitCode::ConfigOrGate);
		const auto* cfg=EQEmuConfig::get();
		if(!cfg)return static_cast<int>(ExitCode::ConfigOrGate);
		auto candidate=std::make_unique<Database>();
		if(!candidate->Connect(cfg->DatabaseHost,cfg->DatabaseUsername,cfg->DatabasePassword,cfg->DatabaseDB,cfg->DatabasePort,label)){
			return static_cast<int>(ExitCode::ConfigOrGate);
		}
		if(!Housing::RuntimeActivation::AllowsReconstructedContent(*candidate)){
			return static_cast<int>(ExitCode::ConfigOrGate);
		}
		db=std::move(candidate);
		return 0;
	}catch(...){
		return static_cast<int>(ExitCode::ConfigOrGate);
	}
}

// ---------------------------------------------------------------------------
// Typed rows. Tokens/process_key/client_key are held only in memory for exact
// predicate construction; no formatter or log line accepts them.
// ---------------------------------------------------------------------------
struct SessionRow {
	uint32_t character_id=0;
	uint32_t account_id=0;
	uint64_t epoch=0;
	std::string token_hex;
	std::string process_key;
	std::string client_key;
	uint32_t zone_id=0;
	uint32_t instance_id=0;
	bool active=false;
};
struct HistoryRow {
	uint32_t character_id=0;
	uint32_t account_id=0;
	uint64_t epoch=0;
	std::string token_hex;
	std::string process_key;
	std::string client_key;
	uint32_t zone_id=0;
	uint32_t instance_id=0;
	bool released=false;
};
struct LeaseRow {
	uint32_t character_id=0;
	uint32_t account_id=0;
	uint64_t epoch=0;
	std::string token_hex;
	std::string session_key;
	bool active=false;
	bool pending=false;
};
struct PlacementRow {
	uint64_t native_item_id=0;
	uint32_t character_id=0;
	uint32_t account_id=0;
	uint64_t lease_epoch=0;
	uint32_t state=0;
};
struct ProcessRow {
	std::string process_key;
	bool reaped_known=false;
	bool reaped=false;
	std::string child_pid="NULL";
};
struct PendingEscrowRow { uint32_t character_id=0,account_id=0; uint64_t inventory_epoch=0; };
struct PendingPurchaseRow { uint32_t character_id=0,account_id=0; uint64_t inventory_epoch=0; };
struct PendingHouseRow { uint32_t character_id=0; uint64_t inventory_epoch=0; };

bool ParseSessionRow(MySQLRequestRow& row,SessionRow& out)
{
	uint64_t character=0,account=0,epoch=0,zone=0,instance=0,active=0;
	if(!ParseU64(row[0],character)||!ParseU64(row[1],account)||!ParseU64(row[2],epoch)||
	   !row[3]||!row[4]||!row[5]||!ParseU64(row[6],zone)||!ParseU64(row[7],instance)||
	   !ParseU64(row[8],active))return false;
	const std::string token(row[3]);
	if(character==0||character>UINT32_MAX||account==0||account>UINT32_MAX||epoch==0||zone==0||zone>UINT32_MAX||
	   instance>UINT16_MAX||active!=1||!ValidTokenHex(token))return false;
	const std::string process_key(row[4]),client_key(row[5]);
	if(process_key.empty()||process_key.size()>96||client_key.empty()||client_key.size()>96)return false;
	out=SessionRow{};
	out.character_id=static_cast<uint32_t>(character);
	out.account_id=static_cast<uint32_t>(account);
	out.epoch=epoch;
	out.token_hex=token;
	out.process_key=process_key;
	out.client_key=client_key;
	out.zone_id=static_cast<uint32_t>(zone);
	out.instance_id=static_cast<uint32_t>(instance);
	out.active=true;
	return true;
}

bool ParseHistoryRow(MySQLRequestRow& row,HistoryRow& out)
{
	uint64_t character=0,account=0,epoch=0,zone=0,instance=0,released=0;
	if(!ParseU64(row[0],character)||!ParseU64(row[1],account)||!ParseU64(row[2],epoch)||
	   !row[3]||!row[4]||!row[5]||!ParseU64(row[6],zone)||!ParseU64(row[7],instance)||
	   !ParseU64(row[8],released))return false;
	const std::string token(row[3]);
	if(character==0||character>UINT32_MAX||account==0||account>UINT32_MAX||epoch==0||zone==0||zone>UINT32_MAX||
	   instance>UINT16_MAX||released!=0||!ValidTokenHex(token))return false;
	const std::string process_key(row[4]),client_key(row[5]);
	if(process_key.empty()||process_key.size()>96||client_key.empty()||client_key.size()>96)return false;
	out=HistoryRow{};
	out.character_id=static_cast<uint32_t>(character);
	out.account_id=static_cast<uint32_t>(account);
	out.epoch=epoch;
	out.token_hex=token;
	out.process_key=process_key;
	out.client_key=client_key;
	out.zone_id=static_cast<uint32_t>(zone);
	out.instance_id=static_cast<uint32_t>(instance);
	out.released=false;
	return true;
}

bool ParseLeaseRow(MySQLRequestRow& row,LeaseRow& out)
{
	uint64_t character=0,account=0,epoch=0,active=0,pending=0;
	if(!ParseU64(row[0],character)||!ParseU64(row[1],account)||!ParseU64(row[2],epoch)||
	   !row[3]||!row[4]||!ParseU64(row[5],active)||!ParseU64(row[6],pending))return false;
	const std::string token(row[4]);
	if(character==0||character>UINT32_MAX||account==0||account>UINT32_MAX||epoch==0||
	   active>1||pending>1||!ValidTokenHex(token))return false;
	const std::string session_key(row[3]);
	if(session_key.empty()||session_key.size()>96)return false;
	out=LeaseRow{};
	out.character_id=static_cast<uint32_t>(character);
	out.account_id=static_cast<uint32_t>(account);
	out.epoch=epoch;
	out.session_key=session_key;
	out.token_hex=token;
	out.active=active==1;
	out.pending=pending==1;
	return true;
}

bool ParsePlacementRow(MySQLRequestRow& row,PlacementRow& out)
{
	uint64_t native_id=0,character=0,account=0,epoch=0,state=0;
	if(!ParseU64(row[0],native_id)||!ParseU64(row[1],character)||!ParseU64(row[2],account)||
	   !ParseU64(row[3],epoch)||!ParseU64(row[4],state))return false;
	if(native_id==0||character==0||character>UINT32_MAX||account==0||account>UINT32_MAX||epoch==0||state>2)return false;
	out=PlacementRow{};
	out.native_item_id=native_id;
	out.character_id=static_cast<uint32_t>(character);
	out.account_id=static_cast<uint32_t>(account);
	out.lease_epoch=epoch;
	out.state=static_cast<uint32_t>(state);
	return true;
}

bool SameIdentity(const SessionRow& session,const HistoryRow& history)
{
	return session.character_id==history.character_id&&session.account_id==history.account_id&&
	       session.epoch==history.epoch&&session.token_hex==history.token_hex&&
	       session.process_key==history.process_key&&session.client_key==history.client_key&&
	       session.zone_id==history.zone_id&&session.instance_id==history.instance_id;
}

std::vector<SessionRow> LoadActiveSessions(Database& db,bool lock,MalformedRows& malformed)
{
	auto rows=Q(db,std::string("SELECT character_id,account_id,epoch,HEX(token),process_key,client_key,zone_id,instance_id,active FROM housing_inventory_sessions WHERE active=1 ORDER BY character_id")+(lock?" FOR UPDATE":""),"load active inventory sessions");
	std::vector<SessionRow> out;
	size_t index=0;
	for(auto row=rows.begin();row!=rows.end();++row,++index){
		SessionRow parsed;
		if(!ParseSessionRow(row,parsed)){
			malformed.issues.push_back("malformed housing_inventory_sessions row at index "+std::to_string(index));
			continue;
		}
		out.push_back(std::move(parsed));
	}
	return out;
}

std::vector<HistoryRow> LoadUnreleasedHistory(Database& db,bool lock,MalformedRows& malformed)
{
	auto rows=Q(db,std::string("SELECT character_id,account_id,epoch,HEX(token),process_key,client_key,zone_id,instance_id,released FROM housing_inventory_session_history WHERE released=0 ORDER BY character_id,epoch")+(lock?" FOR UPDATE":""),"load unreleased inventory session history");
	std::vector<HistoryRow> out;
	size_t index=0;
	for(auto row=rows.begin();row!=rows.end();++row,++index){
		HistoryRow parsed;
		if(!ParseHistoryRow(row,parsed)){
			malformed.issues.push_back("malformed housing_inventory_session_history row at index "+std::to_string(index));
			continue;
		}
		out.push_back(std::move(parsed));
	}
	return out;
}

std::vector<LeaseRow> LoadLeases(Database& db,bool lock,MalformedRows& malformed)
{
	auto rows=Q(db,std::string("SELECT character_id,account_id,epoch,session_key,HEX(token),active,pending_key IS NOT NULL FROM housing_live_item_leases ORDER BY character_id")+(lock?" FOR UPDATE":""),"load live item leases");
	std::vector<LeaseRow> out;
	size_t index=0;
	for(auto row=rows.begin();row!=rows.end();++row,++index){
		LeaseRow parsed;
		if(!ParseLeaseRow(row,parsed)){
			malformed.issues.push_back("malformed housing_live_item_leases row at index "+std::to_string(index));
			continue;
		}
		out.push_back(std::move(parsed));
	}
	return out;
}

std::vector<ProcessRow> LoadProcesses(Database& db,bool lock,MalformedRows& malformed)
{
	auto rows=Q(db,std::string("SELECT process_key,reaped,child_pid FROM housing_inventory_processes ORDER BY process_key")+(lock?" FOR UPDATE":""),"load inventory process rows");
	std::vector<ProcessRow> out;
	size_t index=0;
	for(auto row=rows.begin();row!=rows.end();++row,++index){
		ProcessRow parsed;
		parsed.process_key=row[0]?std::string(row[0]):std::string();
		if(row[1]){
			const std::string reaped(row[1]);
			if(reaped=="0"){parsed.reaped_known=true;parsed.reaped=false;}
			else if(reaped=="1"){parsed.reaped_known=true;parsed.reaped=true;}
		}
		if(row[2])parsed.child_pid=std::string(row[2]);
		if(parsed.process_key.empty()||!parsed.reaped_known){
			malformed.issues.push_back("malformed housing_inventory_processes row at index "+std::to_string(index));
		}
		out.push_back(std::move(parsed));
	}
	return out;
}

std::vector<PendingEscrowRow> LoadPendingEscrow(Database& db,bool lock,MalformedRows& malformed)
{
	auto rows=Q(db,std::string("SELECT character_id,account_id,inventory_epoch FROM housing_live_escrow_pending ORDER BY character_id")+(lock?" FOR UPDATE":""),"load coin escrow pending rows");
	std::vector<PendingEscrowRow> out;
	size_t index=0;
	for(auto row=rows.begin();row!=rows.end();++row,++index){
		PendingEscrowRow parsed;
		uint64_t character=0,account=0,epoch=0;
		if(!ParseU64(row[0],character)||!ParseU64(row[1],account)||!ParseU64(row[2],epoch)||character==0||character>UINT32_MAX||account==0||account>UINT32_MAX||epoch==0){
			malformed.issues.push_back("malformed housing_live_escrow_pending row at index "+std::to_string(index));
			continue;
		}
		parsed.character_id=static_cast<uint32_t>(character);
		parsed.account_id=static_cast<uint32_t>(account);
		parsed.inventory_epoch=epoch;
		out.push_back(parsed);
	}
	return out;
}

std::vector<PendingPurchaseRow> LoadPendingPurchase(Database& db,bool lock,MalformedRows& malformed)
{
	auto rows=Q(db,std::string("SELECT character_id,account_id,inventory_epoch FROM housing_native_plot_purchase_pending ORDER BY character_id")+(lock?" FOR UPDATE":""),"load plot purchase pending rows");
	std::vector<PendingPurchaseRow> out;
	size_t index=0;
	for(auto row=rows.begin();row!=rows.end();++row,++index){
		PendingPurchaseRow parsed;
		uint64_t character=0,account=0,epoch=0;
		if(!ParseU64(row[0],character)||!ParseU64(row[1],account)||!ParseU64(row[2],epoch)||character==0||character>UINT32_MAX||account==0||account>UINT32_MAX||epoch==0){
			malformed.issues.push_back("malformed housing_native_plot_purchase_pending row at index "+std::to_string(index));
			continue;
		}
		parsed.character_id=static_cast<uint32_t>(character);
		parsed.account_id=static_cast<uint32_t>(account);
		parsed.inventory_epoch=epoch;
		out.push_back(parsed);
	}
	return out;
}

std::vector<PendingHouseRow> LoadPendingHouse(Database& db,bool lock,MalformedRows& malformed)
{
	auto rows=Q(db,std::string("SELECT character_id,inventory_epoch FROM housing_house_inventory_pending ORDER BY character_id")+(lock?" FOR UPDATE":""),"load house inventory pending rows");
	std::vector<PendingHouseRow> out;
	size_t index=0;
	for(auto row=rows.begin();row!=rows.end();++row,++index){
		PendingHouseRow parsed;
		uint64_t character=0,epoch=0;
		if(!ParseU64(row[0],character)||!ParseU64(row[1],epoch)||character==0||character>UINT32_MAX||epoch==0){
			malformed.issues.push_back("malformed housing_house_inventory_pending row at index "+std::to_string(index));
			continue;
		}
		parsed.character_id=static_cast<uint32_t>(character);
		parsed.inventory_epoch=epoch;
		out.push_back(parsed);
	}
	return out;
}

struct TableSpec {
	std::string name;
	std::vector<std::string> columns;
	bool optional=false;
};

const std::vector<TableSpec>& MaintenanceTables()
{
	static const std::vector<TableSpec> tables={
		{"housing_inventory_sessions",{"character_id","account_id","epoch","token","process_key","client_key","zone_id","instance_id","active"},false},
		{"housing_inventory_session_history",{"character_id","account_id","epoch","token","process_key","client_key","zone_id","instance_id","released"},false},
		{"housing_live_item_leases",{"character_id","account_id","epoch","session_key","token","active","pending_key"},false},
		{"housing_inventory_processes",{"process_key","reaped"},false},
		{"housing_live_item_receipts",{"character_id","completed","applied"},false},
		{"housing_live_escrow_pending",{"character_id","account_id","inventory_epoch","request_key"},false},
		{"housing_live_escrow_receipts",{"character_id","applied"},false},
		{"housing_native_plot_purchase_pending",{"character_id","account_id","inventory_epoch","request_key"},false},
		{"housing_native_plot_purchase_receipts",{"character_id","applied","reconciled"},false},
		{"housing_house_inventory_pending",{"character_id","inventory_epoch","request_key"},false},
		{"housing_house_inventory_receipts",{"character_id","applied"},false},
		{"housing_house_instances",{"house_id","revision","pending_request_key"},false},
		{"housing_house_receipt_effects",{"request_key","house_id"},false},
		{"housing_layout_inventory_batches",{"request_key","character_id","applied"},false},
		{"housing_layout_mixed_batches",{"request_key","character_id","applied"},false},
		{"housing_escrow_transfers",{"request_key","character_id","completed"},false},
		{"housing_purchase_requests",{"request_key","character_id","completed"},false},
		{"housing_live_placement_reservations",{"native_item_id","character_id","account_id","lease_epoch","session_key","state"},true},
	};
	return tables;
}

struct SchemaResult {
	std::map<std::string,Maintenance::InventoryTableStatus> status;
	std::vector<std::string> blockers;
	std::vector<std::string> notes;
	bool Ready(const std::string& table)const
	{
		auto found=status.find(table);
		return found!=status.end()&&found->second==Maintenance::InventoryTableStatus::Ready;
	}
};

SchemaResult CheckSchema(Database& db)
{
	SchemaResult result;
	for(const auto& table:MaintenanceTables()){
		const auto status=Maintenance::CheckInventoryMaintenanceTable(db,table.name,table.columns);
		result.status[table.name]=status;
		if(status==Maintenance::InventoryTableStatus::Ready)continue;
		const std::string label=table.name+" "+(status==Maintenance::InventoryTableStatus::Missing?"(missing)":"(unavailable: wrong engine or missing columns)");
		if(status==Maintenance::InventoryTableStatus::Missing&&table.optional){
			result.notes.push_back("optional table absent: "+label);
			continue;
		}
		result.blockers.push_back("schema unavailable: "+label);
	}
	return result;
}

struct ReceiptCounts {
	uint64_t live_uncompleted=0;
	uint64_t live_unapplied=0;
	uint64_t escrow_unapplied=0;
	uint64_t house_unapplied=0;
	uint64_t purchase_unresolved=0;
	uint64_t house_pending_keys=0;
	uint64_t layout_inventory_unapplied=0;
	uint64_t layout_mixed_unapplied=0;
	uint64_t escrow_transfers_incomplete=0;
	uint64_t purchase_requests_incomplete=0;
};

ReceiptCounts LoadReceiptCounts(Database& db,const SchemaResult& schema)
{
	ReceiptCounts counts;
	if(schema.Ready("housing_live_item_receipts")){
		counts.live_uncompleted=CountRows(db,"SELECT COUNT(*) FROM housing_live_item_receipts WHERE completed=0","count uncompleted live item receipts");
		counts.live_unapplied=CountRows(db,"SELECT COUNT(*) FROM housing_live_item_receipts WHERE applied=0","count unapplied live item receipts");
	}
	if(schema.Ready("housing_live_escrow_receipts")){
		counts.escrow_unapplied=CountRows(db,"SELECT COUNT(*) FROM housing_live_escrow_receipts WHERE applied=0","count unapplied escrow receipts");
	}
	if(schema.Ready("housing_house_inventory_receipts")){
		counts.house_unapplied=CountRows(db,"SELECT COUNT(*) FROM housing_house_inventory_receipts WHERE applied=0","count unapplied house inventory receipts");
	}
	if(schema.Ready("housing_native_plot_purchase_receipts")){
		counts.purchase_unresolved=CountRows(db,"SELECT COUNT(*) FROM housing_native_plot_purchase_receipts WHERE applied=0 AND reconciled=0","count unresolved plot purchase receipts");
	}
	if(schema.Ready("housing_house_instances")&&schema.Ready("housing_house_inventory_receipts")){
		counts.house_pending_keys=CountRows(db,"SELECT COUNT(*) FROM housing_house_instances WHERE pending_request_key IS NOT NULL","count pending house request keys");
	}
	if(schema.Ready("housing_layout_inventory_batches")){
		counts.layout_inventory_unapplied=CountRows(db,"SELECT COUNT(*) FROM housing_layout_inventory_batches WHERE applied=0","count unapplied layout inventory batches");
	}
	if(schema.Ready("housing_layout_mixed_batches")){
		counts.layout_mixed_unapplied=CountRows(db,"SELECT COUNT(*) FROM housing_layout_mixed_batches WHERE applied=0","count unapplied layout mixed batches");
	}
	if(schema.Ready("housing_escrow_transfers")){
		counts.escrow_transfers_incomplete=CountRows(db,"SELECT COUNT(*) FROM housing_escrow_transfers WHERE completed=0","count incomplete escrow transfers");
	}
	if(schema.Ready("housing_purchase_requests")){
		counts.purchase_requests_incomplete=CountRows(db,"SELECT COUNT(*) FROM housing_purchase_requests WHERE completed=0","count incomplete purchase requests");
	}
	return counts;
}

std::map<uint32_t,std::string> LoadCharacterNames(Database& db,std::vector<uint32_t> ids)
{
	std::map<uint32_t,std::string> names;
	std::sort(ids.begin(),ids.end());
	ids.erase(std::unique(ids.begin(),ids.end()),ids.end());
	if(ids.empty())return names;
	std::string in;
	for(const auto id:ids){
		if(!in.empty())in+=",";
		in+=std::to_string(id);
	}
	try{
		auto rows=db.QueryDatabase("SELECT id,name FROM character_data WHERE id IN ("+in+")",false);
		if(!rows.Success())return names;
		for(auto row=rows.begin();row!=rows.end();++row){
			uint32_t id=0;
			if(!ParseU32(row[0],id)||!row[1])continue;
			names[id]=SafeDisplay(row[1]);
		}
	}catch(...){}
	return names;
}

std::string NameOf(const std::map<uint32_t,std::string>& names,uint32_t character)
{
	auto found=names.find(character);
	return found==names.end()?"?":found->second;
}

std::string PendingFlags(const Maintenance::BlockerFacts& facts)
{
	std::string coin="no";
	if(facts.coin_escrow_pending||facts.coin_purchase_pending)coin="yes";
	else if(facts.coin_unavailable)coin="unavailable";
	std::string pending="no";
	if(facts.pending_operations_pending)pending="yes";
	else if(facts.pending_operations_unavailable)pending="unavailable";
	return "coin_pending="+coin+" pending_operations="+pending+
	       " lease_active="+std::string(facts.lease_active?"1":"0")+
	       " lease_pending="+std::string(facts.lease_pending?"1":"0");
}

std::string ProcessBlockerText(const ProcessRow& process)
{
	return "inventory process row present: process_key_prefix="+
	       Maintenance::FormatProcessKeyPrefix(process.process_key)+
	       " reaped="+(process.reaped_known?(process.reaped?"1":"0"):"?")+
	       " child_pid="+process.child_pid;
}

// ===========================================================================
// --audit : read-only snapshot report. Safe while writers are live.
// ===========================================================================
int RunAudit()
{
	AuditSink sink("audit");
	const auto scan=Maintenance::ScanInventoryMaintenanceWriters();
	sink.Line("writers: "+Maintenance::FormatWriterScan(scan));
	std::unique_ptr<Database> db;
	if(const int config=OpenMaintenanceDatabase(db,"inventory-audit")){
		sink.Line("audit result: configuration/database/activation gate unavailable; exit_code="+std::to_string(config));
		return config;
	}
	Transaction tx(*db);
	try{
		tx.Begin(true);
		const SchemaResult schema=CheckSchema(*db);
		for(const auto& note:schema.notes)sink.Line("schema_note: "+note);
		std::vector<std::string> blockers;
		for(const auto& blocker:schema.blockers){
			sink.Line("schema_issue: "+blocker);
			blockers.push_back(blocker);
		}
		if(schema.blockers.empty())sink.Line("schema: ok");

		MalformedRows malformed;
		std::vector<SessionRow> sessions;
		std::vector<HistoryRow> histories;
		std::vector<LeaseRow> leases;
		std::vector<ProcessRow> processes;
		if(schema.Ready("housing_inventory_sessions"))sessions=LoadActiveSessions(*db,false,malformed);
		if(schema.Ready("housing_inventory_session_history"))histories=LoadUnreleasedHistory(*db,false,malformed);
		if(schema.Ready("housing_live_item_leases"))leases=LoadLeases(*db,false,malformed);
		if(schema.Ready("housing_inventory_processes"))processes=LoadProcesses(*db,false,malformed);
		std::vector<PendingEscrowRow> escrow_pending;
		std::vector<PendingPurchaseRow> purchase_pending;
		std::vector<PendingHouseRow> house_pending;
		if(schema.Ready("housing_live_escrow_pending"))escrow_pending=LoadPendingEscrow(*db,false,malformed);
		if(schema.Ready("housing_native_plot_purchase_pending"))purchase_pending=LoadPendingPurchase(*db,false,malformed);
		if(schema.Ready("housing_house_inventory_pending"))house_pending=LoadPendingHouse(*db,false,malformed);
		for(const auto& issue:malformed.issues)blockers.push_back(issue);
		const auto receipt_counts=LoadReceiptCounts(*db,schema);

		std::map<uint32_t,SessionRow> active_by_char;
		std::map<uint32_t,std::vector<HistoryRow>> unreleased_by_char;
		std::map<uint32_t,LeaseRow> lease_by_char;
		for(auto& row:sessions)active_by_char[row.character_id]=row;
		for(auto& row:histories)unreleased_by_char[row.character_id].push_back(row);
		for(auto& row:leases)lease_by_char[row.character_id]=row;

		std::set<uint32_t> report_chars;
		for(const auto& row:sessions)report_chars.insert(row.character_id);
		for(const auto& row:histories)report_chars.insert(row.character_id);
		for(const auto& row:leases)if(row.active||row.pending)report_chars.insert(row.character_id);
		for(const auto& row:escrow_pending)report_chars.insert(row.character_id);
		for(const auto& row:purchase_pending)report_chars.insert(row.character_id);
		for(const auto& row:house_pending)report_chars.insert(row.character_id);

		std::vector<uint32_t> name_ids(report_chars.begin(),report_chars.end());
		const auto names=LoadCharacterNames(*db,name_ids);

		std::map<uint32_t,Maintenance::BlockerFacts> facts_cache;
		auto facts_for=[&](uint32_t character)->const Maintenance::BlockerFacts& {
			auto found=facts_cache.find(character);
			if(found==facts_cache.end()){
				found=facts_cache.emplace(character,Maintenance::InspectInventoryBlockerFacts(*db,character)).first;
			}
			return found->second;
		};

		// Report rows first, then aggregate counts and blocker lines.
		for(const auto& row:sessions){
			const auto& facts=facts_for(row.character_id);
			sink.Line("session_active: character_id="+std::to_string(row.character_id)+
			          " name="+NameOf(names,row.character_id)+
			          " account_id="+std::to_string(row.account_id)+
			          " epoch="+std::to_string(row.epoch)+
			          " zone_id="+std::to_string(row.zone_id)+
			          " instance_id="+std::to_string(row.instance_id)+
			          " active=1 process_key_prefix="+Maintenance::FormatProcessKeyPrefix(row.process_key)+
			          " "+PendingFlags(facts));
			blockers.push_back("active session: character_id="+std::to_string(row.character_id)+
			                   " epoch="+std::to_string(row.epoch)+
			                   " zone_id="+std::to_string(row.zone_id)+
			                   " instance_id="+std::to_string(row.instance_id));
		}
		for(const auto& row:histories){
			const auto& facts=facts_for(row.character_id);
			sink.Line("history_unreleased: character_id="+std::to_string(row.character_id)+
			          " name="+NameOf(names,row.character_id)+
			          " account_id="+std::to_string(row.account_id)+
			          " epoch="+std::to_string(row.epoch)+
			          " zone_id="+std::to_string(row.zone_id)+
			          " instance_id="+std::to_string(row.instance_id)+
			          " released=0 process_key_prefix="+Maintenance::FormatProcessKeyPrefix(row.process_key)+
			          " "+PendingFlags(facts));
			blockers.push_back("unreleased history: character_id="+std::to_string(row.character_id)+
			                   " epoch="+std::to_string(row.epoch));
		}
		for(const auto& row:leases){
			if(!row.active&&!row.pending)continue;
			const auto& facts=facts_for(row.character_id);
			sink.Line("lease_row: character_id="+std::to_string(row.character_id)+
			          " name="+NameOf(names,row.character_id)+
			          " account_id="+std::to_string(row.account_id)+
			          " epoch="+std::to_string(row.epoch)+
			          " active="+std::string(row.active?"1":"0")+
			          " pending_key_present="+std::string(row.pending?"1":"0")+
			          " "+PendingFlags(facts));
			if(row.pending){
				blockers.push_back("lease pending_key present: character_id="+std::to_string(row.character_id)+
				                   " account_id="+std::to_string(row.account_id)+
				                   " epoch="+std::to_string(row.epoch)+
				                   " active="+std::string(row.active?"1":"0"));
			}
			if(row.active){
				blockers.push_back("active lease: character_id="+std::to_string(row.character_id)+
				                   " account_id="+std::to_string(row.account_id)+
				                   " epoch="+std::to_string(row.epoch));
			}
		}
		for(const auto& process:processes){
			sink.Line("process_row: process_key_prefix="+Maintenance::FormatProcessKeyPrefix(process.process_key)+
			          " reaped="+(process.reaped_known?(process.reaped?"1":"0"):"?")+
			          " child_pid="+process.child_pid);
			blockers.push_back(ProcessBlockerText(process));
		}
		for(const auto& row:escrow_pending){
			sink.Line("coin_escrow_pending: character_id="+std::to_string(row.character_id)+
			          " name="+NameOf(names,row.character_id)+
			          " account_id="+std::to_string(row.account_id)+
			          " inventory_epoch="+std::to_string(row.inventory_epoch));
			blockers.push_back("coin escrow pending row: character_id="+std::to_string(row.character_id)+
			                   " inventory_epoch="+std::to_string(row.inventory_epoch));
		}
		for(const auto& row:purchase_pending){
			sink.Line("coin_purchase_pending: character_id="+std::to_string(row.character_id)+
			          " name="+NameOf(names,row.character_id)+
			          " account_id="+std::to_string(row.account_id)+
			          " inventory_epoch="+std::to_string(row.inventory_epoch));
			blockers.push_back("coin purchase pending row: character_id="+std::to_string(row.character_id)+
			                   " inventory_epoch="+std::to_string(row.inventory_epoch));
		}
		for(const auto& row:house_pending){
			sink.Line("house_inventory_pending: character_id="+std::to_string(row.character_id)+
			          " name="+NameOf(names,row.character_id)+
			          " inventory_epoch="+std::to_string(row.inventory_epoch));
			blockers.push_back("house inventory pending row: character_id="+std::to_string(row.character_id)+
			                   " inventory_epoch="+std::to_string(row.inventory_epoch));
		}

		// Session <-> history and lease ownership classification.
		for(const auto character:report_chars){
			const auto session_it=active_by_char.find(character);
			const auto history_it=unreleased_by_char.find(character);
			const size_t history_count=history_it==unreleased_by_char.end()?0:history_it->second.size();
			if(history_count>1){
				blockers.push_back("multiple unreleased history rows: character_id="+std::to_string(character)+
				                   " count="+std::to_string(history_count));
			}
			if(session_it!=active_by_char.end()&&history_count==0){
				blockers.push_back("active session missing unreleased history: character_id="+std::to_string(character)+
				                   " session_epoch="+std::to_string(session_it->second.epoch));
			}
			if(session_it==active_by_char.end()&&history_count>=1){
				blockers.push_back("unreleased history without active session: character_id="+std::to_string(character)+
				                   " history_epoch="+std::to_string(history_it->second.front().epoch));
			}
			if(session_it!=active_by_char.end()&&history_count==1&&
			   !SameIdentity(session_it->second,history_it->second.front())){
				blockers.push_back("session/history identity mismatch: character_id="+std::to_string(character)+
				                   " session_epoch="+std::to_string(session_it->second.epoch)+
				                   " history_epoch="+std::to_string(history_it->second.front().epoch));
			}
		}
		for(const auto& lease:leases){
			const auto session_it=active_by_char.find(lease.character_id);
			if(session_it==active_by_char.end()){
				if(lease.active){
					blockers.push_back("active lease without active session/history: character_id="+std::to_string(lease.character_id)+
					                   " account_id="+std::to_string(lease.account_id)+
					                   " lease_epoch="+std::to_string(lease.epoch));
				}
			}else if(session_it->second.account_id!=lease.account_id){
				blockers.push_back("lease ownership mismatch: character_id="+std::to_string(lease.character_id)+
				                   " lease_account_id="+std::to_string(lease.account_id)+
				                   " session_account_id="+std::to_string(session_it->second.account_id)+
				                   " lease_epoch="+std::to_string(lease.epoch));
			}
		}
		for(const auto character:report_chars){
			const auto& facts=facts_for(character);
			if(facts.coin_unavailable)blockers.push_back("coin unavailable: character_id="+std::to_string(character));
			if(facts.pending_operations_unavailable)blockers.push_back("pending operations unavailable: character_id="+std::to_string(character));
			if(facts.query_failure)blockers.push_back("query failure while inspecting character_id="+std::to_string(character));
			if(facts.uncompleted_live_receipts>0)blockers.push_back("uncompleted live receipts: character_id="+std::to_string(character)+" count="+std::to_string(facts.uncompleted_live_receipts));
			if(facts.unapplied_live_receipts>0)blockers.push_back("unapplied live receipts: character_id="+std::to_string(character)+" count="+std::to_string(facts.unapplied_live_receipts));
			if(facts.unapplied_escrow_receipts>0)blockers.push_back("unapplied escrow receipts: character_id="+std::to_string(character)+" count="+std::to_string(facts.unapplied_escrow_receipts));
			if(facts.unapplied_house_receipts>0)blockers.push_back("unapplied house receipts: character_id="+std::to_string(character)+" count="+std::to_string(facts.unapplied_house_receipts));
			if(facts.unresolved_purchase_receipts>0)blockers.push_back("unresolved plot purchase receipts: character_id="+std::to_string(character)+" count="+std::to_string(facts.unresolved_purchase_receipts));
		}

		if(receipt_counts.live_uncompleted>0)blockers.push_back("uncompleted live item receipts: count="+std::to_string(receipt_counts.live_uncompleted));
		if(receipt_counts.live_unapplied>0)blockers.push_back("unapplied live item receipts: count="+std::to_string(receipt_counts.live_unapplied));
		if(receipt_counts.escrow_unapplied>0)blockers.push_back("unapplied escrow receipts: count="+std::to_string(receipt_counts.escrow_unapplied));
		if(receipt_counts.house_unapplied>0)blockers.push_back("unapplied house inventory receipts: count="+std::to_string(receipt_counts.house_unapplied));
		if(receipt_counts.purchase_unresolved>0)blockers.push_back("unresolved plot purchase receipts: count="+std::to_string(receipt_counts.purchase_unresolved));
		if(receipt_counts.house_pending_keys>0)blockers.push_back("house pending_request_key rows present: count="+std::to_string(receipt_counts.house_pending_keys));
		if(receipt_counts.layout_inventory_unapplied>0)blockers.push_back("unapplied layout inventory batches: count="+std::to_string(receipt_counts.layout_inventory_unapplied));
		if(receipt_counts.layout_mixed_unapplied>0)blockers.push_back("unapplied layout mixed batches: count="+std::to_string(receipt_counts.layout_mixed_unapplied));
		if(receipt_counts.escrow_transfers_incomplete>0)blockers.push_back("incomplete escrow transfers: count="+std::to_string(receipt_counts.escrow_transfers_incomplete));
		if(receipt_counts.purchase_requests_incomplete>0)blockers.push_back("incomplete purchase requests: count="+std::to_string(receipt_counts.purchase_requests_incomplete));

		size_t leases_active=0,leases_pending=0;
		for(const auto& row:leases){
			if(row.active)++leases_active;
			if(row.pending)++leases_pending;
		}
		sink.Line("counts: active_sessions="+std::to_string(sessions.size())+
		          " unreleased_history="+std::to_string(histories.size())+
		          " leases_active="+std::to_string(leases_active)+
		          " leases_pending="+std::to_string(leases_pending)+
		          " process_rows="+std::to_string(processes.size())+
		          " coin_escrow_pending="+std::to_string(escrow_pending.size())+
		          " coin_purchase_pending="+std::to_string(purchase_pending.size())+
		          " house_inventory_pending="+std::to_string(house_pending.size())+
		          " live_receipts_uncompleted="+std::to_string(receipt_counts.live_uncompleted)+
		          " live_receipts_unapplied="+std::to_string(receipt_counts.live_unapplied)+
		          " escrow_receipts_unapplied="+std::to_string(receipt_counts.escrow_unapplied)+
		          " house_receipts_unapplied="+std::to_string(receipt_counts.house_unapplied)+
		          " purchase_receipts_unresolved="+std::to_string(receipt_counts.purchase_unresolved)+
		          " house_pending_request_keys="+std::to_string(receipt_counts.house_pending_keys)+
		          " layout_inventory_unapplied="+std::to_string(receipt_counts.layout_inventory_unapplied)+
		          " layout_mixed_unapplied="+std::to_string(receipt_counts.layout_mixed_unapplied)+
		          " escrow_transfers_incomplete="+std::to_string(receipt_counts.escrow_transfers_incomplete)+
		          " purchase_requests_incomplete="+std::to_string(receipt_counts.purchase_requests_incomplete));
		for(const auto& blocker:blockers)sink.Line("blocker: "+blocker);
		sink.Line("blockers_total="+std::to_string(blockers.size()));
		tx.Rollback();
		const bool writers_present=!scan.enumeration_ok||scan.HasWriters();
		int code=static_cast<int>(ExitCode::Clean);
		const char* result="clean";
		if(writers_present){
			code=static_cast<int>(ExitCode::LiveWriters);
			result="live_writers_or_quiescence_unproven";
		}else if(!blockers.empty()){
			code=static_cast<int>(ExitCode::AuditBlockersFound);
			result="blockers_found";
		}
		sink.Line(std::string("audit result: ")+result+"; exit_code="+std::to_string(code));
		return code;
	}catch(const QueryError& error){
		tx.Rollback();
		sink.Line("audit failed: query failure at "+error.step+" (mysql errno "+std::to_string(error.error_number)+"); exit_code=4");
		return static_cast<int>(ExitCode::QueryFailure);
	}catch(const std::exception&){
		tx.Rollback();
		sink.Line("audit failed: unexpected error; exit_code=6");
		return static_cast<int>(ExitCode::Unexpected);
	}catch(...){
		tx.Rollback();
		sink.Line("audit failed: unexpected error; exit_code=6");
		return static_cast<int>(ExitCode::Unexpected);
	}
}

struct ReleaseCandidate {
	SessionRow session;
	HistoryRow history;
	bool has_active_lease=false;
	LeaseRow lease;
	uint64_t expected_zero_placements=0;
};

// ===========================================================================
// --release-offline : explicit maintenance under enforced writer quiescence.
// One strict transaction: verify + lock + release side effects; any blocker or
// row-count mismatch rolls back. Idempotent when clean. Never forges death
// reconciliation rows, never marks receipts applied, never prints secrets.
// ===========================================================================
int RunOfflineRelease()
{
	AuditSink sink("offline-release");
	sink.Line("starting offline release (requires world.exe/eqlaunch.exe/zone.exe absent)");
	std::unique_ptr<Database> db;
	if(const int config=OpenMaintenanceDatabase(db,"inventory-offline-release")){
		sink.Line("offline_release refused: configuration/database/activation gate unavailable; exit_code="+std::to_string(config));
		return config;
	}
	// Re-check writers after gate and immediately before opening the transaction.
	const auto scan=Maintenance::ScanInventoryMaintenanceWriters();
	if(!scan.enumeration_ok){
		sink.Line("writers: "+Maintenance::FormatWriterScan(scan));
		sink.Line("offline_release refused: writer process enumeration unavailable; quiescence not proven; exit_code=7");
		return static_cast<int>(ExitCode::LiveWriters);
	}
	if(scan.HasWriters()){
		sink.Line("writers: "+Maintenance::FormatWriterScan(scan));
		sink.Line("offline_release refused: live writer processes present (world.exe/eqlaunch.exe/zone.exe); exit_code=7");
		return static_cast<int>(ExitCode::LiveWriters);
	}
	sink.Line("writers: absent (count=0)");

	Database& conn=*db;
	Transaction tx(conn);
	try{
		tx.Begin();
		const SchemaResult schema=CheckSchema(conn);
		for(const auto& note:schema.notes)sink.Line("schema_note: "+note);
		if(!schema.blockers.empty()){
			for(const auto& blocker:schema.blockers)sink.Line("blocker: "+blocker);
			tx.Rollback();
			sink.Line("offline_release refused: blockers="+std::to_string(schema.blockers.size())+" (schema unavailable); exit_code=11");
			return static_cast<int>(ExitCode::OfflineReleaseRefused);
		}
		sink.Line("schema: ok");

		std::vector<std::string> blockers;
		MalformedRows malformed;
		const auto sessions=LoadActiveSessions(conn,true,malformed);
		const auto histories=LoadUnreleasedHistory(conn,true,malformed);
		const auto leases=LoadLeases(conn,true,malformed);
		const auto processes=LoadProcesses(conn,true,malformed);
		const auto escrow_pending=LoadPendingEscrow(conn,true,malformed);
		const auto purchase_pending=LoadPendingPurchase(conn,true,malformed);
		const auto house_pending=LoadPendingHouse(conn,true,malformed);
		for(const auto& issue:malformed.issues)blockers.push_back(issue);

		// Global blockers: supervised process records (any row, reaped or not).
		for(const auto& process:processes)blockers.push_back(ProcessBlockerText(process));

		// Global blockers: pending coin rows anywhere block this maintenance run;
		// CoinPending per candidate is checked again below.
		for(const auto& row:escrow_pending){
			blockers.push_back("coin escrow pending row: character_id="+std::to_string(row.character_id)+
			                   " inventory_epoch="+std::to_string(row.inventory_epoch));
		}
		for(const auto& row:purchase_pending){
			blockers.push_back("coin purchase pending row: character_id="+std::to_string(row.character_id)+
			                   " inventory_epoch="+std::to_string(row.inventory_epoch));
		}
		for(const auto& row:house_pending){
			blockers.push_back("house inventory pending row: character_id="+std::to_string(row.character_id)+
			                   " inventory_epoch="+std::to_string(row.inventory_epoch));
		}
		// Receipts are fail-closed globally: with all writers quiescent, any
		// uncompleted/unapplied live or house receipt is unresolved state that
		// offline maintenance must not paper over.
		const auto receipt_counts=LoadReceiptCounts(conn,schema);
		if(receipt_counts.live_uncompleted>0)blockers.push_back("uncompleted live item receipts: count="+std::to_string(receipt_counts.live_uncompleted));
		if(receipt_counts.live_unapplied>0)blockers.push_back("unapplied live item receipts: count="+std::to_string(receipt_counts.live_unapplied));
		if(receipt_counts.escrow_unapplied>0)blockers.push_back("unapplied escrow receipts: count="+std::to_string(receipt_counts.escrow_unapplied));
		if(receipt_counts.house_unapplied>0)blockers.push_back("unapplied house inventory receipts: count="+std::to_string(receipt_counts.house_unapplied));
		if(receipt_counts.purchase_unresolved>0)blockers.push_back("unresolved plot purchase receipts: count="+std::to_string(receipt_counts.purchase_unresolved));
		if(receipt_counts.house_pending_keys>0)blockers.push_back("house pending_request_key rows present: count="+std::to_string(receipt_counts.house_pending_keys));
		if(receipt_counts.layout_inventory_unapplied>0)blockers.push_back("unapplied layout inventory batches: count="+std::to_string(receipt_counts.layout_inventory_unapplied));
		if(receipt_counts.layout_mixed_unapplied>0)blockers.push_back("unapplied layout mixed batches: count="+std::to_string(receipt_counts.layout_mixed_unapplied));
		if(receipt_counts.escrow_transfers_incomplete>0)blockers.push_back("incomplete escrow transfers: count="+std::to_string(receipt_counts.escrow_transfers_incomplete));
		if(receipt_counts.purchase_requests_incomplete>0)blockers.push_back("incomplete purchase requests: count="+std::to_string(receipt_counts.purchase_requests_incomplete));

		std::map<uint32_t,SessionRow> active_by_char;
		std::map<uint32_t,std::vector<HistoryRow>> unreleased_by_char;
		std::map<uint32_t,LeaseRow> lease_by_char;
		for(auto& row:sessions)active_by_char[row.character_id]=row;
		for(auto& row:histories)unreleased_by_char[row.character_id].push_back(row);
		for(auto& row:leases)lease_by_char[row.character_id]=row;

		std::set<uint32_t> all_chars;
		for(const auto& entry:active_by_char)all_chars.insert(entry.first);
		for(const auto& entry:unreleased_by_char)all_chars.insert(entry.first);
		for(const auto& entry:lease_by_char)all_chars.insert(entry.first);

		std::map<uint32_t,ReleaseCandidate> candidates;
		for(const auto character:all_chars){
			const auto session_it=active_by_char.find(character);
			const auto history_it=unreleased_by_char.find(character);
			const size_t history_count=history_it==unreleased_by_char.end()?0:history_it->second.size();
			if(history_count>1){
				blockers.push_back("multiple unreleased history rows: character_id="+std::to_string(character)+
				                   " count="+std::to_string(history_count));
			}
			if(session_it!=active_by_char.end()&&history_count==0){
				blockers.push_back("active session missing unreleased history: character_id="+std::to_string(character)+
				                   " session_epoch="+std::to_string(session_it->second.epoch));
			}
			if(session_it==active_by_char.end()&&history_count>=1){
				blockers.push_back("unreleased history without active session: character_id="+std::to_string(character)+
				                   " history_epoch="+std::to_string(history_it->second.front().epoch));
			}
			if(session_it!=active_by_char.end()&&history_count==1){
				if(!SameIdentity(session_it->second,history_it->second.front())){
					blockers.push_back("session/history identity mismatch: character_id="+std::to_string(character)+
					                   " session_epoch="+std::to_string(session_it->second.epoch)+
					                   " history_epoch="+std::to_string(history_it->second.front().epoch));
				}else{
					ReleaseCandidate candidate;
					candidate.session=session_it->second;
					candidate.history=history_it->second.front();
					candidates.emplace(character,std::move(candidate));
				}
			}
		}

		// Lease ownership: pending_key is globally forbidden; an active lease must
		// belong to an exact active session/history candidate and account.
		for(const auto& lease:leases){
			if(lease.pending){
				blockers.push_back("lease pending_key present: character_id="+std::to_string(lease.character_id)+
				                   " account_id="+std::to_string(lease.account_id)+
				                   " epoch="+std::to_string(lease.epoch)+
				                   " active="+std::string(lease.active?"1":"0"));
			}
			auto candidate_it=candidates.find(lease.character_id);
			if(lease.active){
				if(candidate_it==candidates.end()){
					blockers.push_back("active lease without active session/history: character_id="+std::to_string(lease.character_id)+
					                   " account_id="+std::to_string(lease.account_id)+
					                   " lease_epoch="+std::to_string(lease.epoch));
				}else if(candidate_it->second.session.account_id!=lease.account_id){
					blockers.push_back("lease ownership mismatch: character_id="+std::to_string(lease.character_id)+
					                   " lease_account_id="+std::to_string(lease.account_id)+
					                   " session_account_id="+std::to_string(candidate_it->second.session.account_id)+
					                   " lease_epoch="+std::to_string(lease.epoch));
				}else{
					candidate_it->second.has_active_lease=true;
					candidate_it->second.lease=lease;
				}
			}else if(candidate_it!=candidates.end()&&candidate_it->second.session.account_id!=lease.account_id){
				blockers.push_back("lease ownership mismatch: character_id="+std::to_string(lease.character_id)+
				                   " lease_account_id="+std::to_string(lease.account_id)+
				                   " session_account_id="+std::to_string(candidate_it->second.session.account_id)+
				                   " lease_epoch="+std::to_string(lease.epoch));
			}
		}

		const bool placement_ready=schema.Ready("housing_live_placement_reservations");

		// Per-candidate pending/coin/receipt checks and placement locks.
		for(auto& entry:candidates){
			ReleaseCandidate& candidate=entry.second;
			const uint32_t character=candidate.session.character_id;
			const std::string actor=std::to_string(character);

			const auto escrow=EQEmu::SharedCore::CoinPending::InspectEscrow(conn,character,true);
			if(escrow==EQEmu::SharedCore::CoinPending::State::Pending){
				blockers.push_back("coin pending (escrow): character_id="+actor);
			}else if(escrow==EQEmu::SharedCore::CoinPending::State::Unavailable){
				blockers.push_back("coin unavailable (escrow): character_id="+actor);
			}
			const auto purchase=EQEmu::SharedCore::CoinPending::InspectPurchase(conn,character,true);
			if(purchase==EQEmu::SharedCore::CoinPending::State::Pending){
				blockers.push_back("coin pending (purchase): character_id="+actor);
			}else if(purchase==EQEmu::SharedCore::CoinPending::State::Unavailable){
				blockers.push_back("coin unavailable (purchase): character_id="+actor);
			}
			const auto pending_ops=EQEmu::SharedCore::PendingOperations::InspectPending(conn,character,true);
			if(pending_ops==EQEmu::SharedCore::PendingOperations::PendingState::Pending){
				blockers.push_back("pending operations pending: character_id="+actor);
			}else if(pending_ops==EQEmu::SharedCore::PendingOperations::PendingState::Unavailable){
				blockers.push_back("pending operations unavailable: character_id="+actor);
			}
			// Mirror InventorySessions::Release: the optional Kithicor poison
			// custody journal blocks release while pending; schema/query failure
			// refuses offline maintenance rather than escalating to an exception.
			try{
				if(KithicorPoisonCustody::Pending(conn,character)){
					blockers.push_back("kithicor poison custody pending: character_id="+actor);
				}
			}catch(...){
				blockers.push_back("kithicor custody state unavailable: character_id="+actor);
			}

			// House inventory pending rows and unapplied live/house receipts.
			{
				auto rows=Q(conn,"SELECT request_key FROM housing_house_inventory_pending WHERE character_id="+actor+" FOR UPDATE","lock house inventory pending rows");
				if(rows.RowCount()>0){
					blockers.push_back("house inventory pending rows: character_id="+actor+" count="+std::to_string(rows.RowCount()));
				}
			}
			{
				auto rows=Q(conn,"SELECT request_key,completed,applied FROM housing_live_item_receipts WHERE character_id="+actor+" AND (completed=0 OR applied=0) FOR UPDATE","lock unresolved live item receipts");
				size_t uncompleted=0,unapplied=0;
				for(auto row=rows.begin();row!=rows.end();++row){
					uint64_t completed=0,applied=0;
					if(!row[1]||!row[2]||!ParseU64(row[1],completed)||!ParseU64(row[2],applied)||completed>1||applied>1){
						blockers.push_back("malformed live item receipt row: character_id="+actor);
						continue;
					}
					if(completed==0)++uncompleted;
					if(applied==0)++unapplied;
				}
				if(uncompleted>0||unapplied>0){
					blockers.push_back("live item receipts unresolved: character_id="+actor+
					                   " uncompleted="+std::to_string(uncompleted)+" unapplied="+std::to_string(unapplied));
				}
			}
			{
				auto rows=Q(conn,"SELECT request_key FROM housing_live_escrow_receipts WHERE character_id="+actor+" AND applied=0 FOR UPDATE","lock unapplied escrow receipts");
				if(rows.RowCount()>0){
					blockers.push_back("unapplied escrow receipts: character_id="+actor+" count="+std::to_string(rows.RowCount()));
				}
			}
			{
				auto rows=Q(conn,"SELECT request_key FROM housing_house_inventory_receipts WHERE character_id="+actor+" AND applied=0 FOR UPDATE","lock unapplied house inventory receipts");
				if(rows.RowCount()>0){
					blockers.push_back("unapplied house inventory receipts: character_id="+actor+" count="+std::to_string(rows.RowCount()));
				}
			}
			{
				auto rows=Q(conn,"SELECT request_key FROM housing_native_plot_purchase_receipts WHERE character_id="+actor+" AND applied=0 AND reconciled=0 FOR UPDATE","lock unresolved plot purchase receipts");
				if(rows.RowCount()>0){
					blockers.push_back("unresolved plot purchase receipts: character_id="+actor+" count="+std::to_string(rows.RowCount()));
				}
			}
			{
				auto rows=Q(conn,"SELECT h.house_id FROM housing_house_instances h JOIN housing_house_inventory_receipts r ON r.request_key=h.pending_request_key WHERE r.character_id="+actor+" AND h.pending_request_key IS NOT NULL FOR UPDATE","lock pending house request keys");
				if(rows.RowCount()>0){
					blockers.push_back("house pending_request_key present: character_id="+actor+" count="+std::to_string(rows.RowCount()));
				}
			}

			if(candidate.has_active_lease&&placement_ready){
				const auto& lease=candidate.lease;
				auto rows=Q(conn,"SELECT native_item_id,character_id,account_id,lease_epoch,state FROM housing_live_placement_reservations WHERE character_id="+actor+
				             " AND lease_epoch="+std::to_string(lease.epoch)+" AND session_key="+Quote(conn,lease.session_key)+" ORDER BY native_item_id FOR UPDATE",
				             "lock placement reservations for active lease");
				uint64_t zero_rows=0;
				for(auto row=rows.begin();row!=rows.end();++row){
					PlacementRow placement;
					if(!ParsePlacementRow(row,placement)||placement.character_id!=character||placement.lease_epoch!=lease.epoch){
						blockers.push_back("malformed placement reservation row: character_id="+actor+" lease_epoch="+std::to_string(lease.epoch));
						continue;
					}
					if(placement.account_id!=candidate.session.account_id){
						blockers.push_back("placement reservation ownership mismatch: character_id="+actor+
						                   " lease_epoch="+std::to_string(lease.epoch)+
						                   " placement_account_id="+std::to_string(placement.account_id));
					}
					if(placement.state==0)++zero_rows;
				}
				candidate.expected_zero_placements=zero_rows;
			}
		}

		if(!blockers.empty()){
			for(const auto& blocker:blockers)sink.Line("blocker: "+blocker);
			sink.Line("blockers_total="+std::to_string(blockers.size()));
			tx.Rollback();
			sink.Line("offline_release refused: blockers="+std::to_string(blockers.size())+"; no rows changed; exit_code=11");
			return static_cast<int>(ExitCode::OfflineReleaseRefused);
		}

		if(candidates.empty()){
			const auto final_scan=Maintenance::ScanInventoryMaintenanceWriters();
			if(!final_scan.enumeration_ok||final_scan.HasWriters()){
				sink.Line("writers: "+Maintenance::FormatWriterScan(final_scan));
				tx.Rollback();
				sink.Line("offline_release refused: writer processes appeared during clean check; exit_code=7");
				return static_cast<int>(ExitCode::LiveWriters);
			}
			sink.Line("candidates: active_sessions=0 unreleased_history=0 active_leases=0");
			tx.Rollback();
			sink.Line("offline_release clean: no active sessions or leases to release; exit_code=0");
			return static_cast<int>(ExitCode::Clean);
		}

		// All checks passed. Mirror normal release side effects in this single
		// transaction; lease/history/session must each affect exactly one row.
		uint64_t released_leases=0;
		uint64_t released_placements=0;
		uint64_t released_history=0;
		uint64_t released_sessions=0;
		for(auto& entry:candidates){
			ReleaseCandidate& candidate=entry.second;
			const auto& session=candidate.session;
			const auto& history=candidate.history;
			const std::string actor=std::to_string(session.character_id);
			const std::string epoch=std::to_string(session.epoch);
			const std::string token="x'"+session.token_hex+"'";

			if(candidate.has_active_lease){
				const auto& lease=candidate.lease;
				if(placement_ready){
					auto retired=Q(conn,
						"UPDATE housing_live_placement_reservations SET state=2 WHERE character_id="+actor+
						" AND lease_epoch="+std::to_string(lease.epoch)+
						" AND session_key="+Quote(conn,lease.session_key)+" AND state=0",
						"retire placement reservations for lease");
					if(retired.RowsAffected()!=candidate.expected_zero_placements){
						throw ReleaseError{"placement reservation update affected "+std::to_string(retired.RowsAffected())+
						                   " rows, expected "+std::to_string(candidate.expected_zero_placements)+
						                   " (character_id="+actor+" lease_epoch="+std::to_string(lease.epoch)+")"};
					}
					released_placements+=retired.RowsAffected();
				}
				auto cleared=Q(conn,
					"UPDATE housing_live_item_leases SET active=0 WHERE character_id="+actor+
					" AND account_id="+std::to_string(lease.account_id)+
					" AND epoch="+std::to_string(lease.epoch)+
					" AND session_key="+Quote(conn,lease.session_key)+
					" AND token=x'"+lease.token_hex+"' AND active=1 AND pending_key IS NULL",
					"release live item lease");
				if(cleared.RowsAffected()!=1){
					throw ReleaseError{"live item lease update affected "+std::to_string(cleared.RowsAffected())+
					                   " rows, expected 1 (character_id="+actor+" lease_epoch="+std::to_string(lease.epoch)+")"};
				}
				++released_leases;
			}

			auto history_updated=Q(conn,
				"UPDATE housing_inventory_session_history SET released=1 WHERE character_id="+actor+
				" AND account_id="+std::to_string(history.account_id)+
				" AND epoch="+epoch+
				" AND token="+token+
				" AND process_key="+Quote(conn,history.process_key)+
				" AND client_key="+Quote(conn,history.client_key)+
				" AND zone_id="+std::to_string(history.zone_id)+
				" AND instance_id="+std::to_string(history.instance_id)+
				" AND released=0",
				"release inventory session history");
			if(history_updated.RowsAffected()!=1){
				throw ReleaseError{"inventory session history update affected "+std::to_string(history_updated.RowsAffected())+
				                   " rows, expected 1 (character_id="+actor+" epoch="+epoch+")"};
			}
			++released_history;

			auto session_updated=Q(conn,
				"UPDATE housing_inventory_sessions SET active=0 WHERE character_id="+actor+
				" AND account_id="+std::to_string(session.account_id)+
				" AND epoch="+epoch+
				" AND token="+token+
				" AND process_key="+Quote(conn,session.process_key)+
				" AND client_key="+Quote(conn,session.client_key)+
				" AND zone_id="+std::to_string(session.zone_id)+
				" AND instance_id="+std::to_string(session.instance_id)+
				" AND active=1",
				"release inventory session");
			if(session_updated.RowsAffected()!=1){
				throw ReleaseError{"inventory session update affected "+std::to_string(session_updated.RowsAffected())+
				                   " rows, expected 1 (character_id="+actor+" epoch="+epoch+")"};
			}
			++released_sessions;
		}

		// Last-moment quiescence re-check before COMMIT: a writer that started
		// mid-maintenance turns the release into a rollback (never a partial one).
		const auto final_scan=Maintenance::ScanInventoryMaintenanceWriters();
		if(!final_scan.enumeration_ok||final_scan.HasWriters()){
			sink.Line("writers: "+Maintenance::FormatWriterScan(final_scan));
			tx.Rollback();
			sink.Line("offline_release refused: writer processes appeared during offline release; rolled back; exit_code=7");
			return static_cast<int>(ExitCode::LiveWriters);
		}

		if(!tx.Commit()){
			sink.Line("offline_release failed: COMMIT did not succeed; outcome uncertain; no retry performed; exit_code=5");
			return static_cast<int>(ExitCode::ReconcileFailure);
		}
		sink.Line("offline_release committed: leases="+std::to_string(released_leases)+
		          " placement_reservations="+std::to_string(released_placements)+
		          " history="+std::to_string(released_history)+
		          " sessions="+std::to_string(released_sessions)+"; exit_code=0");
		return static_cast<int>(ExitCode::Clean);
	}catch(const QueryError& error){
		tx.Rollback();
		sink.Line("offline_release failed: query failure at "+error.step+" (mysql errno "+std::to_string(error.error_number)+"); rolled back; exit_code=4");
		return static_cast<int>(ExitCode::QueryFailure);
	}catch(const ReleaseError& error){
		tx.Rollback();
		sink.Line("offline_release failed: "+error.detail+"; rolled back; exit_code=5");
		return static_cast<int>(ExitCode::ReconcileFailure);
	}catch(const std::exception&){
		tx.Rollback();
		sink.Line("offline_release failed: unexpected error; rolled back; exit_code=6");
		return static_cast<int>(ExitCode::Unexpected);
	}catch(...){
		tx.Rollback();
		sink.Line("offline_release failed: unexpected error; rolled back; exit_code=6");
		return static_cast<int>(ExitCode::Unexpected);
	}
}
} // namespace

int main(int argc,char** argv)
{
 try {
  if(argc==2){
   const std::string mode=argv[1];
   if(mode=="--help"||mode=="-h"){
    PrintUsage(std::cout);
    return 0;
   }
   if(mode=="--audit"||mode=="--release-offline"){
    RegisterExecutablePlatform(ExePlatformClientImport);
    EQEmuLogSys::Instance()->LoadLogSettingsDefaults();
    return mode=="--audit"?RunAudit():RunOfflineRelease();
   }
   if(mode.size()>=2&&mode[0]=='-'&&mode[1]=='-'){
    PrintUsage(std::cerr);
    return static_cast<int>(ExitCode::Usage);
   }
  }
  if(argc!=2)return 2;
  const std::string process=argv[1];
  if(process.size()!=64)return 2;
  for(char c:process) if(!((c>='0'&&c<='9')||(c>='a'&&c<='f'))) return 2;
  RegisterExecutablePlatform(ExePlatformClientImport);
  EQEmuLogSys::Instance()->LoadLogSettingsDefaults();
  // This standalone helper is launched with cwd=server; PathManager is not initialized.
  if(!EQEmuConfig::LoadConfig(".")) return 3;
  const auto* cfg=EQEmuConfig::get();
  if(!cfg) return 3;
  auto connect=[&] {
   auto db=std::make_unique<Database>();
   if(!db->Connect(cfg->DatabaseHost,cfg->DatabaseUsername,cfg->DatabasePassword,cfg->DatabaseDB,cfg->DatabasePort,"supervised-recovery")) throw std::runtime_error("connect");
   return db;
  };
  auto db=connect();
  if(!Housing::RuntimeActivation::AllowsReconstructedContent(*db))return 3;
  auto rows=db->QueryDatabase("SELECT character_id,account_id,epoch,HEX(token),client_key,zone_id,instance_id FROM housing_inventory_sessions WHERE process_key='"+process+"' AND active=1 ORDER BY character_id",false);
  if(!rows.Success())return 4;
  std::vector<Housing::InventorySessions::Lease> leases;
  auto nibble=[](char c)->uint8_t {if(c>='0'&&c<='9')return c-'0';if(c>='A'&&c<='F')return c-'A'+10;throw std::runtime_error("token");};
  for(auto row=rows.begin();row.operator!=(rows.end());++row){
   Housing::InventorySessions::Lease lease;
   lease.actor={uint32_t(std::stoul(row[0])),uint32_t(std::stoul(row[1]))};
   lease.epoch=std::stoull(row[2]);
   if(!row[3]||std::string(row[3]).size()!=64)return 4;
   for(size_t i=0;i<32;++i)lease.token[i]=(nibble(row[3][i*2])<<4)|nibble(row[3][i*2+1]);
   lease.owner={process,row[4],uint32_t(std::stoul(row[5])),uint16_t(std::stoul(row[6]))};lease.active=true;
   leases.push_back(std::move(lease));
  }
  for(const auto& lease:leases){
   bool reconciled=false;
   // Fresh-connection idempotent retry only after a commit uncertainty. No retry
   // inside a transaction and no fallback forced release after a failure.
   for(int attempt=0;attempt<3;++attempt){
    Housing::InventoryRecovery::Service service(connect(),true);
    const auto result=service.Reconcile(lease);
    if(result){reconciled=true;break;}
    if(result.error!=Housing::InventoryRecovery::Error::CommitUncertain)return 5;
   }
   if(!reconciled)return 5;
  }
  return 0;
 }catch(...){return 6;}
}
