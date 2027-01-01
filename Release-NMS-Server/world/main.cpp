/**
 * EQEmulator: Everquest Server Emulator
 * Copyright (C) 2001-2019 EQEmulator Development Team (https://github.com/EQEmu/Server)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY except by those people which sell it, which
 * are required to give you total support for your newly bought product;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR
 * A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 *
 */

#include "../common/global_define.h"

#include <iostream>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

#include "../common/strings.h"
#include "../common/eqemu_logsys.h"
#include "../common/queue.h"
#include "../common/timer.h"
#include "../common/eq_packet.h"
#include "../common/seperator.h"
#include "../common/version.h"
#include "../common/eqtime.h"
#include "../common/event/event_loop.h"
#include "../common/net/eqstream.h"
#include "../common/opcodemgr.h"
#include "../common/guilds.h"
#include "../common/eq_stream_ident.h"
#include "../common/rulesys.h"
#include "../common/platform.h"
#include "../common/crash.h"
#include "../common/misc.h"
#include "client.h"
#include "cliententry.h"
#include "worlddb.h"
#include "wguild_mgr.h"
#include "achievement_state_update_manager.h"
#include "../common/evolving_items.h"
#include "../common/repositories/petitions_repository.h"
#include "../common/housing/persistence_service.h"
#include "../common/housing/upkeep_cycle_db.h"
#include "../common/housing/offline_return_batch_db.h"
#include <ctime>

#include <set>
#include <tuple>

#ifdef _WINDOWS
#include <process.h>
#define snprintf	_snprintf
#define strncasecmp	_strnicmp
#define strcasecmp	_stricmp
#include <conio.h>
#else

#include <sys/sem.h>
#include <thread>

#endif

#include "../common/patches/patches.h"
#include "zoneserver.h"
#include "login_server.h"
#include "login_server_list.h"
#include "world_config.h"
#include "zonelist.h"
#include "clientlist.h"
#include "launcher_list.h"
#include "lfplist.h"
#include "adventure_manager.h"
#include "ucs.h"
#include "queryserv.h"
#include "web_interface.h"
#include "console.h"
#include "dynamic_zone_manager.h"
#include "lon_service.h"

#include "world_server_cli.h"
#include "../common/content/world_content_service.h"
#include "../common/repositories/character_expedition_lockouts_repository.h"
#include "../common/repositories/character_task_timers_repository.h"
#include "../common/zone_store.h"
#include "world_event_scheduler.h"
#include "shared_task_manager.h"
#include "world_boot.h"
#include "../common/path_manager.h"
#include "../common/events/player_event_logs.h"
#include "../common/skill_caps.h"
#include "../common/repositories/character_parcels_repository.h"
#include "../common/ip_util.h"
#include "fabled_season.h"

GroupLFPList        LFPGroupList;
AchievementStateUpdateManager achievement_state_update_manager;
LauncherList        launcher_list;
volatile bool       RunLoops   = true;
uint32              numclients = 0;
uint32              numzones   = 0;
const WorldConfig   *Config;

void CatchSignal(int sig_num);

// Recover only checkouts whose owners are absent from
// the World client list on two consecutive passes.
// This also gives zones time to reconnect after a
// World restart without discarding active checkouts.
static void RecoverAbandonedPetitionCheckouts()
{
    using Checkout = std::tuple<
        uint32_t,
        uint32_t,
        std::string,
        int32_t,
        int64_t
    >;

    static std::set<Checkout> previous_candidates;
    std::set<Checkout> current_candidates;

    bool changed = false;

    const auto petitions = PetitionsRepository::GetWhere(
        database, "ischeckedout = 1"
    );

    for (const auto& petition : petitions) {
        auto* guide = petition.lastgm.empty()
            ? nullptr
            : ClientList::Instance()->FindCharacter(
                petition.lastgm.c_str()
            );

        // Preserve connected guides and guides in transit
        // between zones.
        if (guide &&
            guide->Online() >= CLE_Status::Zoning &&
            guide->Admin() >= AccountStatus::QuestTroupe) {
            continue;
        }

        const Checkout candidate = std::make_tuple(
            petition.dib,
            petition.petid,
            petition.lastgm,
            petition.checkouts,
            petition.senttime
        );

        current_candidates.insert(candidate);

        if (!previous_candidates.count(candidate)) {
            continue;
        }

        // Do not release a newer checkout created since
        // the previous observation.
        auto result = database.QueryDatabase(
            fmt::format(
                "UPDATE petitions SET ischeckedout = 0 "
                "WHERE dib = {} AND petid = {} "
                "AND ischeckedout = 1 "
                "AND BINARY lastgm = BINARY '{}' "
                "AND checkouts = {} AND senttime = {}",
                petition.dib,
                petition.petid,
                database.Escape(petition.lastgm),
                petition.checkouts,
                petition.senttime
            )
        );

        if (!result.Success()) {
            LogError(
                "Failed to recover petition [{}]",
                petition.petid
            );
            continue;
        }

        if (result.RowsAffected() == 1) {
            changed = true;

            LogInfo(
                "Recovered abandoned petition checkout [{}]",
                petition.petid
            );
        }
    }

    previous_candidates.swap(current_candidates);

    if (changed) {
        ServerPacket packet(
            ServerOP_Petition,
            sizeof(ServerPetitionUpdate_Struct)
        );

        auto* update =
            reinterpret_cast<ServerPetitionUpdate_Struct*>(
                packet.pBuffer
            );

        *update = {};
        update->status = 0;

        ZSList::Instance()->SendPacket(&packet);
    }
}

inline void UpdateWindowTitle(std::string new_title)
{
#ifdef _WINDOWS
	SetConsoleTitle(new_title.c_str());
#endif
}


/**
 * World process entrypoint
 *
 * @param argc
 * @param argv
 * @return
 */
int main(int argc, char **argv)
{
	RegisterExecutablePlatform(ExePlatformWorld);
	EQEmuLogSys::Instance()->LoadLogSettingsDefaults();
	set_exception_handler();

	if (WorldBoot::HandleCommandInput(argc, argv)) {
		return 0;
	}

	PathManager::Instance()->Init();

	if (!WorldBoot::LoadServerConfig()) {
		// This runs before the file log is opened, so the console is the only record.
		// Returning 0 here hid boot failures completely.
		LogError("World is aborting: could not load the server configuration");
		return 1;
	}

	Config = WorldConfig::get();

	LogInfo("CURRENT_VERSION [{}]", CURRENT_VERSION);

	if (signal(SIGINT, CatchSignal) == SIG_ERR) {
		LogError("Could not set signal handler");
		return 1;
	}

	if (signal(SIGTERM, CatchSignal) == SIG_ERR) {
		LogError("Could not set signal handler");
		return 1;
	}

#ifndef WIN32
	if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
		LogError("Could not set signal handler");
		return 1;
	}
#endif

	WorldBoot::RegisterLoginservers();
	WorldBoot::LoadDatabaseConnections();
	if (!WorldBoot::DatabaseLoadRoutines(argc, argv)) {
		return 1;
	}

	std::unique_ptr<Housing::PersistenceService> housing;
	std::unique_ptr<Database> housing_upkeep_database;
	if (RuleB(Housing, EnablePlayerHousing)) {
		auto housing_database = std::make_unique<Database>();
		if (!housing_database->Connect(Config->DatabaseHost, Config->DatabaseUsername,
			Config->DatabasePassword, Config->DatabaseDB, Config->DatabasePort, "housing-world")) {
			LogError("Housing database connection failed");
			return 1;
		}
		Housing::Options options;
		options.enabled = true;
		options.reserved_instance_ids = RuleI(Instances, ReservedInstances);
		housing = std::make_unique<Housing::PersistenceService>(std::move(housing_database), options);
		auto neighborhoods = housing->ListNeighborhoods();
		if (!neighborhoods) {
			LogError("Housing schema unavailable; apply the optional housing migration before enabling it");
			return 1;
		}
		LogInfo("Housing loaded [{}] persistent neighborhoods", neighborhoods.value.size());
        housing_upkeep_database=std::make_unique<Database>();
        if(!housing_upkeep_database->Connect(Config->DatabaseHost,Config->DatabaseUsername,
            Config->DatabasePassword,Config->DatabaseDB,Config->DatabasePort,"housing-upkeep-world")){
            LogError("Housing upkeep database connection failed");return 1;
        }
	}

	// timers
	Housing::UpkeepClock::Cursor housing_upkeep_cursor;
    uint32_t housing_inactivity_cursor=0;
    uint32_t housing_guild_inactivity_cursor=0;
	Timer housing_upkeep_timer(60000);
	housing_upkeep_timer.Start(60000);
	Timer PurgeInstanceTimer(450000);
	PurgeInstanceTimer.Start(450000);
	Timer EQTimeTimer(600000);
	EQTimeTimer.Start(600000);
	Timer parcel_prune_timer(86400000);
	parcel_prune_timer.Start(86400000);
	Timer player_event_log_process(1000);
	player_event_log_process.Start(1000);
	Timer fabled_season_timer(60000); // NMS: Fabled season expiry/announce bookkeeping
	fabled_season_timer.Start(60000);

	// global loads
	LogInfo("Loading launcher list");
	launcher_list.LoadList();
	ZSList::Instance()->Init();
	LogInfo("Loading Fabled season state");
	WorldFabledSeason::Instance()->Load();
	WorldFabledSeason::Instance()->Broadcast(); // zones that stayed up across a world restart resync here

	if (IpUtil::IsPortInUse(Config->WorldIP, Config->WorldTCPPort)) {
		LogError("World port [{}] already in use", Config->WorldTCPPort);
		return 1;
	}

	std::unique_ptr<EQ::Net::ConsoleServer> console;
	if (Config->TelnetEnabled) {
		LogInfo("Console (TCP) listener started on [{}:{}]", Config->TelnetIP, Config->TelnetTCPPort);
		console = std::make_unique<EQ::Net::ConsoleServer>(Config->TelnetIP, Config->TelnetTCPPort);
		RegisterConsoleFunctions(console);
	}

	WorldContentService::Instance()->SetDatabase(&database)
		->SetContentDatabase(&content_db)
		->SetExpansionContext()
		->ReloadContentFlags();

	SkillCaps::Instance()->SetContentDatabase(&content_db)->LoadSkillCaps();

	std::unique_ptr<EQ::Net::ServertalkServer> server_connection;
	server_connection = std::make_unique<EQ::Net::ServertalkServer>();

	EQ::Net::ServertalkServerOptions server_opts;
	server_opts.port        = Config->WorldTCPPort;
	server_opts.ipv6        = false;
	server_opts.credentials = Config->SharedKey;

	server_connection->Listen(server_opts);
	LogInfo("Server (TCP) listener started on port [{}]", Config->WorldTCPPort);

	server_connection->OnConnectionIdentified(
		"Zone", [&console](std::shared_ptr<EQ::Net::ServertalkServerConnection> connection) {
			numzones++;
			ZSList::Instance()->Add(new ZoneServer(connection, console.get()));

			LogInfo(
				"New Zone Server connection from [{}] at [{}:{}] zone_count [{}]",
				connection->Handle()->RemoteIP(),
				connection->Handle()->RemotePort(),
				connection->GetUUID(),
				numzones
			);
		}
	);

	server_connection->OnConnectionRemoved(
		"Zone", [](std::shared_ptr<EQ::Net::ServertalkServerConnection> connection) {
			numzones--;
			ZSList::Instance()->Remove(connection->GetUUID());

			LogInfo(
				"Removed Zone Server connection from [{}] total zone_count [{}]",
				connection->GetUUID(),
				numzones
			);
		}
	);

	server_connection->OnConnectionIdentified(
		"Launcher", [](std::shared_ptr<EQ::Net::ServertalkServerConnection> connection) {
			LogInfo(
				"New Launcher connection from [{}] at [{}:{}]",
				connection->Handle()->RemoteIP(),
				connection->Handle()->RemotePort(),
				connection->GetUUID()
			);

			launcher_list.Add(connection);
		}
	);

	server_connection->OnConnectionRemoved(
		"Launcher", [](std::shared_ptr<EQ::Net::ServertalkServerConnection> connection) {
			LogInfo(
				"Removed Launcher connection from [{0}]",
				connection->GetUUID()
			);

			launcher_list.Remove(connection);
		}
	);

	server_connection->OnConnectionIdentified(
		"QueryServ", [](std::shared_ptr<EQ::Net::ServertalkServerConnection> connection) {
			LogInfo(
				"New Query Server connection from [{}] at [{}:{}]",
				connection->Handle()->RemoteIP(),
				connection->Handle()->RemotePort(),
				connection->GetUUID());

			QueryServConnection::Instance()->AddConnection(connection);
		}
	);

	server_connection->OnConnectionRemoved(
		"QueryServ", [](std::shared_ptr<EQ::Net::ServertalkServerConnection> connection) {
			LogInfo(
				"Removed Query Server connection from [{}]",
				connection->GetUUID()
			);

			QueryServConnection::Instance()->RemoveConnection(connection);
		}
	);

	server_connection->OnConnectionIdentified(
		"UCS", [](std::shared_ptr<EQ::Net::ServertalkServerConnection> connection) {
			// A duplicate UCS is refused rather than allowed to evict the live one, so
			// the zones must not be told that the UCS state changed.
			if (!UCSConnection::Instance()->SetConnection(connection)) {
				return;
			}

			LogInfo(
				"New UCS Server connection from [{}] at [{}:{}]",
				connection->Handle()->RemoteIP(),
				connection->Handle()->RemotePort(),
				connection->GetUUID()
			);

			ZSList::Instance()->UpdateUCSServerAvailable();
		}
	);

	server_connection->OnConnectionRemoved(
		"UCS", [](std::shared_ptr<EQ::Net::ServertalkServerConnection> connection) {
			auto ucs_connection = UCSConnection::Instance()->GetConnection();

			// GetConnection() is legitimately null between a UCS dropping and the next one
			// arriving, and this used to dereference it unconditionally.
			const bool is_active =
				ucs_connection && ucs_connection->GetUUID() == connection->GetUUID();

			if (!is_active) {
				// A refused duplicate going away; the live UCS connection is unaffected.
				return;
			}

			LogInfo("Connection lost from UCS Server [{}]", connection->GetUUID());
			LogInfo("Removing currently active UCS connection");
			UCSConnection::Instance()->SetConnection(nullptr);
			ZSList::Instance()->UpdateUCSServerAvailable(false);
		}
	);

	server_connection->OnConnectionIdentified(
		"WebInterface", [](std::shared_ptr<EQ::Net::ServertalkServerConnection> connection) {
			LogInfo(
				"New WebInterface Server connection from [{}] at [{}:{}]",
				connection->Handle()->RemoteIP(),
				connection->Handle()->RemotePort(),
				connection->GetUUID()
			);

			WebInterfaceList::Instance()->AddConnection(connection);
		}
	);

	server_connection->OnConnectionRemoved(
		"WebInterface", [](std::shared_ptr<EQ::Net::ServertalkServerConnection> connection) {
			LogInfo(
				"Removed WebInterface Server connection from [{}]",
				connection->GetUUID()
			);

			WebInterfaceList::Instance()->RemoveConnection(connection);
		}
	);

	WorldBoot::CheckForPossibleConfigurationIssues();

	EQStreamManagerInterfaceOptions opts(9000, false, false);
	opts.daybreak_options.resend_delay_ms     = RuleI(Network, ResendDelayBaseMS);
	opts.daybreak_options.resend_delay_factor = RuleR(Network, ResendDelayFactor);
	opts.daybreak_options.resend_delay_min    = RuleI(Network, ResendDelayMinMS);
	opts.daybreak_options.resend_delay_max    = RuleI(Network, ResendDelayMaxMS);
	opts.daybreak_options.outgoing_data_rate  = RuleR(Network, ClientDataRate);

	EQ::Net::EQStreamManager eqsm(opts);

	//register all the patches we have avaliable with the stream identifier.
	EQStreamIdentifier stream_identifier;
	RegisterAllPatches(stream_identifier);
	ZSList::Instance()->shutdowntimer = new Timer(60000);
	ZSList::Instance()->shutdowntimer->Disable();
	ZSList::Instance()->reminder = new Timer(20000);
	ZSList::Instance()->reminder->Disable();
	Timer InterserverTimer(INTERSERVER_TIMER); // does MySQL pings and auto-reconnect
	InterserverTimer.Trigger();
	uint8                              ReconnectCounter = 100;
	std::shared_ptr<EQStreamInterface> eqs;
	EQStreamInterface                  *eqsi;

	eqsm.OnNewConnection(
		[&stream_identifier](std::shared_ptr<EQ::Net::EQStream> stream) {
			stream_identifier.AddStream(stream);
			LogInfo(
				"New [EverQuest Client] connection from IP [{}:{}]",
				long2ip(stream->GetRemoteIP()),
				ntohs(stream->GetRemotePort())
			);
		}
	);

	if (PlayerEventLogs::Instance()->LoadDatabaseConnection()) {
		PlayerEventLogs::Instance()->Init();
	}

	Timer petition_recovery_timer(60000);

	auto loop_fn = [&](EQ::Timer* t) {
		Timer::SetCurrentTime();
        if(housing_upkeep_database&&housing_upkeep_timer.Check()){
            try{
                auto current=std::time(nullptr);
                if(current>0&&uint64_t(current)<=UINT32_MAX){
                    auto batch=Housing::UpkeepCycle::ProcessDue(*housing_upkeep_database,uint32_t(current),housing_upkeep_cursor);
                    try{
                        auto inactivity=Housing::InactivityRetirement::ProcessDue(*housing_upkeep_database,uint32_t(current),housing_inactivity_cursor,&Housing::OfflineReturnBatch::Retire);
                        batch.refresh=batch.refresh||inactivity.refresh;
                        if(inactivity.retired)LogInfo("Housing inactivity retired [{}] reviewed personal properties",inactivity.retired);
                        if(inactivity.deferred)LogInfo("Housing inactivity deferred [{}] properties requiring return, refund or pending resolution",inactivity.deferred);
                    }catch(...){LogError("Housing inactivity assessment failed; upkeep refresh retained");}
                    try{
                        auto guild=Housing::OfflinePropertyDelivery::ProcessGuildDue(*housing_upkeep_database,uint32_t(current),housing_guild_inactivity_cursor,&Housing::OfflineReturnBatch::RetireGuild);
                        batch.refresh=batch.refresh||guild.refresh;
                        if(guild.retired)LogInfo("Housing guild inactivity retired [{}] reviewed properties",guild.retired);
                        if(guild.deferred)LogInfo("Housing guild inactivity deferred [{}] properties requiring safe return",guild.deferred);
                    }catch(...){LogError("Housing guild inactivity assessment failed; no disposition inferred");}
                    if(batch.refresh){ServerPacket refresh(ServerOP_HousingUpkeepRefresh,1);refresh.pBuffer[0]=0;ZSList::Instance()->SendPacket(&refresh);LogInfo("Housing upkeep invalidation broadcast after [{}] applied assessments",batch.applied);}
                    if(batch.unsupported)LogInfo("Housing upkeep deferred [{}] unsupported or pending contracts",batch.unsupported);
                }
            }catch(...){LogError("Housing upkeep tick failed; no success inferred");}
        }

		if (!RunLoops) {
			EQ::EventLoop::Get().Shutdown();
			return;
		}

		eqs = nullptr;

		//give the stream identifier a chance to do its work....
		stream_identifier.Process();

		//check the stream identifier for any now-identified streams
		while ((eqsi = stream_identifier.PopIdentified())) {
			//now that we know what patch they are running, start up their client object
			struct in_addr in {};
			in.s_addr = eqsi->GetRemoteIP();
			if (RuleB(World, UseBannedIPsTable)) { //Lieka: Check to see if we have the responsibility for blocking IPs.
				LogInfo("Checking inbound connection [{}] against BannedIPs table", inet_ntoa(in));
				if (!database.CheckBannedIPs(inet_ntoa(in))) { //Lieka: Check inbound IP against banned IP table.
					LogInfo("Connection [{}] PASSED banned IPs check. Processing connection", inet_ntoa(in));
					auto client = new Client(eqsi);
					// @merth: client->zoneattempt=0;
					ClientList::Instance()->Add(client);
				}
				else {
					LogInfo("Connection from [{}] failed banned IPs check. Closing connection", inet_ntoa(in));
					eqsi->Close(); //Lieka: If the inbound IP is on the banned table, close the EQStream.
				}
			}
			if (!RuleB(World, UseBannedIPsTable)) {
				LogInfo(
					"New connection from [{}]:[{}], processing connection",
					inet_ntoa(in),
					ntohs(eqsi->GetRemotePort())
				);
				auto client = new Client(eqsi);
				// @merth: client->zoneattempt=0;
				ClientList::Instance()->Add(client);
			}
		}

		WorldEventScheduler::Instance()->Process(ZSList::Instance());

		ClientList::Instance()->Process();

		if (petition_recovery_timer.Check()) {
			RecoverAbandonedPetitionCheckouts();
		}

		guild_mgr.Process();

		if (parcel_prune_timer.Check()) {
			if (RuleB(Parcel, EnableParcelMerchants) && RuleB(Parcel, EnablePruning)) {
				LogTrading(
					"Parcel Prune process running for parcels over <red>[{}] days",
					RuleI(Parcel, ParcelPruneDelay)
				);

				auto out = std::make_unique<ServerPacket>(ServerOP_ParcelPrune);
				ZSList::Instance()->SendPacketToBootedZones(out.get());

				database.PurgeCharacterParcels();
			}
		}

		if (fabled_season_timer.Check()) {
			WorldFabledSeason::Instance()->Tick();
		}

		if (PurgeInstanceTimer.Check()) {
			database.PurgeExpiredInstances();
			database.PurgeAllDeletedDataBuckets();
			CharacterExpeditionLockoutsRepository::DeleteWhere(database, "expire_time <= NOW()");
			CharacterTaskTimersRepository::DeleteWhere(database, "expire_time <= NOW()");
		}

		if (EQTimeTimer.Check()) {
			TimeOfDay_Struct tod{};
			ZSList::Instance()->worldclock.GetCurrentEQTimeOfDay(time(nullptr), &tod);
			if (!database.SaveTime(tod.minute, tod.hour, tod.day, tod.month, tod.year)) {
				LogEqTime("Failed to save eqtime");
			}
			else {
				LogEqTimeDetail("EQTime successfully saved - time is now year [{}] month [{}] day [{}] hour [{}] minute [{}]",
					tod.year,
					tod.month,
					tod.day,
					tod.hour - 1,
					tod.minute
				);
			}
		}

		ZSList::Instance()->Process();
		launcher_list.Process();
		LFPGroupList.Process();
		AdventureManager::Instance()->Process();
		SharedTaskManager::Instance()->Process();
		dynamic_zone_manager.Process();
		LoNService::Process();
		achievement_state_update_manager.Process();

		if (!RuleB(Logging, PlayerEventsQSProcess)) {
			if (player_event_log_process.Check()) {
				PlayerEventLogs::Instance()->Process();
			}
		}

		if (InterserverTimer.Check()) {
			InterserverTimer.Start();
			database.ping();
			content_db.ping();

			std::string window_title = fmt::format(
				"World [{}] Clients [{}]",
				Config->LongName,
				ClientList::Instance()->GetClientCount()
			);
			UpdateWindowTitle(window_title);
		}
	};

	// The Legends of Norrath card service (off unless Custom:LoNEnabled).
	LoNService::Start();

	EQ::Timer process_timer(loop_fn);
	process_timer.Start(32, true);

	EQ::EventLoop::Get().Run();

	LogInfo("World main loop completed");
	LogInfo("Shutting down zone connections (if any)");
	ZSList::Instance()->KillAll();
	LogInfo("Zone (TCP) listener stopped");
	LogInfo("Signaling HTTP service to stop");
	EQEmuLogSys::Instance()->CloseFileLogs();

	WorldBoot::Shutdown();

	return 0;
}

void CatchSignal(int sig_num)
{
	LogInfo("Caught signal [{}]", sig_num);
	RunLoops = false;
}
