#include "shared_task_manager.h"
#include "sod_original_transform_world.h"
#include "cliententry.h"
#include "clientlist.h"
#include "dynamic_zone.h"
#include "dynamic_zone_manager.h"
#include "vergalid_lockouts.h"
#include "zonelist.h"
#include "zoneserver.h"
#include "shared_task_world_messaging.h"
#include "dodh_longshadow_outbox.h"
#include "../common/rulesys.h"
#include "../common/repositories/character_data_repository.h"
#include "../common/repositories/character_task_timers_repository.h"
#include "../common/repositories/shared_task_members_repository.h"
#include "../common/repositories/shared_task_activity_state_repository.h"
#include "../common/repositories/completed_shared_tasks_repository.h"
#include "../common/repositories/completed_shared_task_members_repository.h"
#include "../common/repositories/completed_shared_task_activity_state_repository.h"
#include "../common/repositories/shared_task_dynamic_zones_repository.h"
#include "../common/dodh_bellfast_admission.h"
#include "../common/dodh_longshadow_admission.h"
#include "../common/sod_admission.h"
#include "../common/dodh_hard_variant.h"
#include "../common/kithicor_mission.h"
#include "../common/shared_task_admission.h"
#include "../common/shared_task_average.h"
#include "../common/sod_reward_quote.h"
#include "../common/sod_message_admission.h"
#include "../common/sod_shared_activity.h"
#include "../common/sod_task_activation.h"
#include "../common/underfoot_progression.h"
#include "../common/shared_task_completion.h"
#include "../common/fire_shared_correlation.h"
#include "../common/fire_shared_activity_origin.h"
#include "fungal_item_world_source.h"
#include <algorithm>
#include <ctime>
#include <map>
#include <optional>
#include <set>

SharedTaskManager::SharedTaskManager()
	: m_process_timer{ static_cast<uint32_t>(RuleI(TaskSystem, SharedTasksWorldProcessRate)) }
{
}

SharedTaskManager *SharedTaskManager::SetDatabase(Database *db)
{
	SharedTaskManager::m_database = db;

	return this;
}

SharedTaskManager *SharedTaskManager::SetContentDatabase(Database *db)
{
	SharedTaskManager::m_content_database = db;

	return this;
}

namespace {
void SendFireSharedResponse(uint32_t character,uint32_t giver,uint32_t accepted,
 const FireSharedCorrelation::Trailer& trailer) {
 ServerSharedTaskRequest_Struct base{};
 base.requested_character_id=character;base.requested_task_id=920170;
 base.requested_npc_entity_id=giver;base.accept_time=accepted;
 ServerPacket packet(ServerOP_SharedTaskAcceptNewTask,sizeof(base)+sizeof(trailer));
 std::memcpy(packet.pBuffer,&base,sizeof(base));
 std::memcpy(packet.pBuffer+sizeof(base),&trailer,sizeof(trailer));
 auto* cle=ClientList::Instance()->FindCLEByCharacterID(character);
 if(cle && cle->Server()) cle->Server()->SendPacket(&packet);
}
std::optional<FireSharedCorrelation::Trailer> FireAdmissionOrigin(
 const FireSharedCorrelation::Trailer* origin,SharedTask& actual,uint32_t requester) {
 if(!origin) return std::nullopt;
 auto t=*origin;t.phase=FireSharedCorrelation::Admitted;t.run=actual.GetDbSharedTask().id;
 std::vector<uint32_t> ids;
 for(const auto& m:actual.GetMembers()) ids.push_back(m.character_id);
 std::sort(ids.begin(),ids.end());
 if(ids.empty() || ids.size()>FireSharedCorrelation::MaxMembers ||
  std::adjacent_find(ids.begin(),ids.end())!=ids.end() ||
  !std::binary_search(ids.begin(),ids.end(),requester)) return std::nullopt;
 t.count=static_cast<uint32_t>(ids.size());
 std::copy(ids.begin(),ids.end(),std::begin(t.members));return t;
}
void SendFireMissionResult(Database& db,SharedTask& actual,uint32_t requester,uint32_t giver,
 uint32_t accepted,FireSharedCorrelation::Trailer t) {
 ServerSharedTaskRequest_Struct base{};base.requested_character_id=requester;
 base.requested_task_id=920170;base.requested_npc_entity_id=giver;base.accept_time=accepted;
 t.phase=FireSharedCorrelation::Held;
 if(actual.dynamic_zone_ids.size()==1) {
  auto it=dynamic_zone_manager.dynamic_zone_cache.find(actual.dynamic_zone_ids.front());
  if(it!=dynamic_zone_manager.dynamic_zone_cache.end() && it->second) {
   const auto& dz=*it->second;
   t.dz=dz.GetID();t.instance=dz.GetInstanceID();
   std::vector<uint32_t> dz_ids;
   for(const auto& m:dz.GetMembers()) dz_ids.push_back(m.id);
   std::sort(dz_ids.begin(),dz_ids.end());
   auto admitted=FireSharedCorrelation::Roster(t,requester);
   if(admitted && dz_ids==*admitted && dz.GetType()==DynamicZoneType::Mission &&
    dz.GetZoneID()==490 && dz.GetZoneVersion()==1 && dz.IsValid() && !dz.IsExpired() &&
    FireSharedCorrelation::PersistedMissionReady(db,base,t)) t.phase=FireSharedCorrelation::Ready;
  }
 }
 SendFireSharedResponse(requester,giver,accepted,t);
}
// Brovil's prerequisites apply to creating a mission. Joining a native
// shared task keeps the ordinary join checks for that mission.
bool MeetsBrovilPrerequisites(Database& db, uint32_t task_id, const SharedTaskRequest& request)
{
	const auto normal_task = DodhHardVariant::NormalTask(task_id);
	switch (normal_task) {
	case 920228: {
		if (task_id == 920229 && request.level_total < 68 * request.character_ids.size()) {
			return false;
		}
		if (request.group_type != SharedTaskRequestGroupType::Group) {
			return false;
		}
		const auto receipt = db.QueryDatabase(fmt::format(
			"SELECT character_id FROM kithicor_poison_custody "
			"WHERE character_id IN ({}) AND recipe_kind = 4 AND recipe_context = X'444f44480103' "
			"AND shared_task_id = 0 AND phase = 0 AND chest = 0 AND instance_id = 0 "
			"AND npc_type_id = 365275 AND npc_spawn_id = 103414 "
			"AND physical = 1 AND settled = 1 AND abort_only = 0 "
			"GROUP BY character_id HAVING COUNT(*) = 1 LIMIT 1",
			Strings::Join(request.character_ids, ",")));
		return receipt.Success() && receipt.RowCount() == 1;
	}
	case 920230:
	case 920232:
	case 920234: {
		auto archive = db.QueryDatabase(fmt::format(
			"SELECT DISTINCT st.task_id FROM completed_shared_tasks st "
			"JOIN completed_shared_task_members m ON m.shared_task_id = st.id "
			"WHERE m.character_id = {} AND st.completion_time IS NOT NULL "
			"AND st.task_id BETWEEN 920228 AND 920233",
			request.leader_id));
		if (!archive.Success()) {
			return false;
		}
		std::set<uint32_t> completed;
		for (auto row : archive) {
			const auto archived_task = SharedTaskAdmission::Number(row[0]);
			if (!archived_task || *archived_task < 920228 || *archived_task > 920233) {
				return false;
			}
			completed.insert(DodhHardVariant::NormalTask(static_cast<uint32_t>(*archived_task)));
		}
		for (uint32_t prior = 920228; prior < normal_task; prior += 2) {
			if (!completed.count(prior)) {
				return false;
			}
		}
		return true;
	}
	default:
		return true;
	}
}
} // namespace
void SharedTaskManager::AttemptSharedTaskCreation(
	uint32 requested_task_id,
	uint32 requested_character_id,
	uint32 npc_type_id,
	const FireSharedCorrelation::Trailer* fire_origin,
	const UnderfootProgression::RequestProof *underfoot_origin,
	const SodAdmission::Proof* sod_origin
)
{
	if(fire_origin && (requested_task_id!=920170 || !FireSharedCorrelation::RequestShape(*fire_origin) ||
	 !FireSharedCorrelation::DeliveredSource(*m_database,requested_character_id,*fire_origin))) return;
	namespace Message=SodMessageAdmission;
	const bool message=Message::Task(requested_task_id);
	struct MessageTransaction {Database* db;bool active=false;~MessageTransaction(){if(active)db->TransactionRollbackStrict();}} message_tx{m_database};
	std::optional<Message::Attempt> message_attempt;
	if(message) {
		if(!sod_origin||sod_origin->task!=requested_task_id||sod_origin->requester!=requested_character_id||!SodAdmission::Shape(*sod_origin))return;
		if(!m_database->TransactionBeginStrict().Success())return;message_tx.active=true;
		try {
			message_attempt=Message::ForWorld(*m_database,*sod_origin,npc_type_id);
			if(!message_attempt)return; // No durable original-note nonce: no free request.
			const auto known=Message::S::ReadFinal(*m_database,message_attempt->key,message_attempt->context,true);
			if(known.state==Message::X::DecisionState::Known)return; // Same-key replay never allocates another run.
			auto available=Message::S::Q(*m_content_database,fmt::format("SELECT enabled,type,title FROM tasks WHERE id={}",requested_task_id));
			bool allowed=available.RowCount()==1;
			if(allowed){auto row=available.begin();allowed=row[2]&&Message::S::N(row[0])==1&&Message::S::N(row[1])==1&&std::string(row[2])==(requested_task_id==920200?"Raising Cabilis":"Sarnak Recovery");}
			auto live=Message::S::Q(*m_database,fmt::format("SELECT active FROM housing_inventory_sessions WHERE character_id={} FOR UPDATE",requested_character_id));
			auto* owner=ClientList::Instance()->FindCLEByCharacterID(requested_character_id);
			if(!allowed||!RuleB(SodProgression,EnableFieldOfScaleSlice)||!RuleB(TaskSystem,RecordCompletedTasks)||!SodAdmission::Fresh(*sod_origin)||
			 live.RowCount()!=1||Message::S::N(live.begin()[0])!=1||!owner||!owner->Server()||owner->Server()->GetZoneID()!=452||owner->Server()->GetInstanceID()!=0) {
				Message::RefuseSubmittedLocked(*m_database,*message_attempt,4);
				if(m_database->TransactionCommitStrict().Success())message_tx.active=false;
				return; // Actual World-serialized refusal, never guessed by a Zone timeout.
			}
			EQEmu::SharedCore::OriginalTradeCustody::ValidateWorldOutboxUnderTransaction(*m_database,message_attempt->key,message_attempt->context);
		}catch(...){return;} // SQL/commit ambiguity remains held for same-key readback.
	}
	// Proof is emitted by the trusted Zone native roster, never a client field.
	if(SodRewardQuote::Shared(requested_task_id)) {
		if(!sod_origin||sod_origin->task!=requested_task_id||sod_origin->requester!=requested_character_id||!SodAdmission::Shape(*sod_origin)||(!message&&!SodAdmission::Fresh(*sod_origin)))return;
		if(!message) { // Messages use the durable unique native nonce, not an ephemeral replay cache.
			static std::map<std::pair<uint32_t,uint64_t>,uint64_t> used;
			const auto now=SodAdmission::Milliseconds();
			for(auto i=used.begin();i!=used.end();)if(now-i->second>5000)i=used.erase(i);else ++i;
			if(!used.emplace(std::make_pair(requested_character_id,sod_origin->nonce),now).second)return;
			auto* cle=ClientList::Instance()->FindCLEByCharacterID(requested_character_id);
			if(!cle||!cle->Server()||cle->Server()->GetZoneID()!=sod_origin->zone||cle->Server()->GetInstanceID()!=sod_origin->instance)return;
		}
	}
	auto task = GetSharedTaskDataByTaskId(requested_task_id);
	if (task.id != 0 && task.type == TASK_TYPE_SHARED) {
		LogTasksDetail(
			"Found Shared Task ({}) [{}]",
			requested_task_id,
			task.title
		);
	}

	// shared task validation
	// todo: this should be online group/raid members only (avoid queries)
	auto request = SharedTask::GetRequestCharacters(*m_database, requested_character_id);
	if (DodhLongshadowAdmission::Managed(requested_task_id)) {
		const auto* requester = ClientList::Instance()->FindCLEByCharacterID(requested_character_id);
		if (!npc_type_id || requested_character_id != request.leader_id || !requester || !requester->Server() ||
			requester->Server()->GetZoneID() != DodhLongshadowAdmission::Stoneroot ||
			requester->Server()->GetInstanceID() != 0) return;
	}
	if (const auto *mission = UnderfootProgression::RequestRequiringProof(requested_task_id)) {
		const auto *leader = ClientList::Instance()->FindCLEByCharacterID(requested_character_id);
		const auto &templates = dynamic_zone_manager.GetTemplates();
		const auto tpl = templates.find(mission->task);
		if (!leader || !leader->Server() || leader->Server()->GetZoneID() != mission->zone ||
			leader->Server()->GetInstanceID() != 0 || task.id != mission->task ||
			task.type != TASK_TYPE_SHARED || task.dz_template_id != mission->task ||
			!underfoot_origin || !UnderfootProgression::MatchesRequest(*underfoot_origin, *mission,
				requested_character_id, npc_type_id) || requested_character_id != request.leader_id ||
			(request.group_type != SharedTaskRequestGroupType::Group &&
			 request.group_type != SharedTaskRequestGroupType::Solo) ||
			// EQS low-population fork: the six Underfoot missions may be requested solo
			// (the stock 3-6 group gate is relaxed to 1-6; content/DB min_players follows).
			request.members.size() < 1 || request.members.size() > 6 ||
			tpl == templates.end() || tpl->second.zone_id != mission->zone ||
			tpl->second.zone_version != mission->version ||
			(UnderfootProgression::Tier8(mission->zone) && RuleB(Underfoot, EnableTier8Progression) &&
			 UnderfootProgression::Mask(*m_database, requested_character_id) != UnderfootProgression::Complete) ||
			(mission->task == UnderfootProgression::KillTheHatchlings &&
			 ((RuleB(Underfoot, EnableTier8Progression) &&
			   UnderfootProgression::Mask(*m_database, requested_character_id) != UnderfootProgression::Complete) ||
			  (RuleB(Underfoot, EnableTier9Progression) &&
			   UnderfootProgression::Tier8Mask(*m_database, requested_character_id) != UnderfootProgression::CompleteTier8))) ||
			!UnderfootProgression::MayRequest(*m_database, requested_character_id, *mission)) {
			return;
		}
	}
	if (!CanRequestSharedTask(task.id, request, sod_origin)) {
		LogTasksDetail("Shared task validation failed");
		return;
	}
	// SoD progression activation for the new shared run. Fails closed while
	// the matching SodProgression rule is off.
	if (!SodProgression::MayStartOrJoinTask(*m_content_database, task.id, true)) {
		return;
	}

	for (auto& m: request.members) {
		LogTasksDetail("Request Members [{}]", m.character_name);
 	}

	std::optional<std::vector<DzLockout>> vergalid_inherited;
	if (requested_task_id == VergalidMission::End) {
		const auto template_it = dynamic_zone_manager.GetTemplates().find(task.dz_template_id);
		if (task.dz_template_id != VergalidMission::EndTemplate ||
			template_it == dynamic_zone_manager.GetTemplates().end() ||
			template_it->second.zone_id != VergalidMission::Zone || template_it->second.zone_version != 21 ||
			template_it->second.name != VergalidMission::Name) return;
		if (request.group_type == SharedTaskRequestGroupType::Raid) {
			auto leader = m_database->QueryDatabase(fmt::format(
				"SELECT raidid FROM raid_members WHERE charid={} AND israidleader=1 LIMIT 2", requested_character_id));
			if (!leader.Success() || leader.RowCount() != 1) return;
			const auto raid_id = SharedTaskAdmission::Number(leader.begin()[0]);
			if (!raid_id || !*raid_id) return;
			auto current = m_database->QueryDatabase(fmt::format(
				"SELECT charid FROM raid_members WHERE raidid={} ORDER BY charid", *raid_id));
			if (!current.Success()) return;
			std::vector<uint32_t> ids;
			for (auto row = current.begin(); row != current.end(); ++row) {
				const auto id = SharedTaskAdmission::Number(row[0]);
				if (!id || !*id || *id > UINT32_MAX) return;
				ids.push_back(static_cast<uint32_t>(*id));
			}
			auto requested = request.character_ids;
			std::sort(requested.begin(), requested.end());
			if (ids != requested || std::adjacent_find(ids.begin(), ids.end()) != ids.end()) return;
		}
		vergalid_inherited = VergalidMission::Inherit(*m_database, requested_character_id, request.character_ids);
		if (!vergalid_inherited) {
			ClientList::Instance()->SendCharacterMessage(requested_character_id, Chat::Red,
				"The raid's Vergalid event lockouts do not match the requester's.");
			return;
		}
	}

	// new shared task instance
	auto new_shared_task = SharedTask{};
	auto activities      = TaskActivitiesRepository::GetWhere(*m_content_database, fmt::format("taskid = {}", task.id));
	if (activities.empty()) {
		LogError("Unable to load shared task [{}] activities for admission", task.id);
		return;
	}
	if (!message && !m_database->TransactionBeginStrict().Success()) {
		LogError("Unable to begin shared task admission transaction");
		return;
	}

	// new shared task db object
	auto shared_task_entity = SharedTasksRepository::NewEntity();
	shared_task_entity.task_id       = (int) requested_task_id;
	shared_task_entity.accepted_time = static_cast<int>(std::time(nullptr));
	shared_task_entity.expire_time   = task.duration > 0 ? (std::time(nullptr) + task.duration) : 0;

	auto created_db_shared_task = SharedTasksRepository::InsertOne(*m_database, shared_task_entity);
	if (created_db_shared_task.id <= 0) {
		m_database->TransactionRollbackStrict();
		return;
	}

	// active record
	new_shared_task.SetDbSharedTask(created_db_shared_task);

	// request timer lockouts
	std::vector<CharacterTaskTimersRepository::CharacterTaskTimers> task_timers;
	task_timers.reserve(request.members.size());

	// persist members
	std::vector<SharedTaskMembersRepository::SharedTaskMembers> shared_task_db_members = {};
	shared_task_db_members.reserve(request.members.size());
	for (auto &m: request.members) {
		auto e = SharedTaskMembersRepository::NewEntity();

		e.character_id   = m.character_id;
		e.is_leader      = (m.is_leader ? 1 : 0);
		e.shared_task_id = new_shared_task.GetDbSharedTask().id;

		shared_task_db_members.emplace_back(e);

		new_shared_task.AddCharacterToMemberHistory(m.character_id); // memory member history

		if (task.request_timer_seconds > 0) {
			auto timer = CharacterTaskTimersRepository::NewEntity();
			timer.character_id = m.character_id;
			timer.task_id      = task.id;
			timer.timer_type   = static_cast<int>(TaskTimerType::Request);
			timer.timer_group  = task.request_timer_group;
			timer.expire_time  = shared_task_entity.accepted_time + task.request_timer_seconds;

			task_timers.emplace_back(timer);
		}
	}

	if (SharedTaskMembersRepository::InsertMany(*m_database, shared_task_db_members) != shared_task_db_members.size()) {
		m_database->TransactionRollbackStrict();
		return;
	}

	if (!task_timers.empty()) {
		if (CharacterTaskTimersRepository::InsertMany(*m_database, task_timers) != task_timers.size()) {
			m_database->TransactionRollbackStrict();
			return;
		}
	}

	// activity state (memory)
	std::vector<SharedTaskActivityStateEntry> shared_task_activity_state = {};
	shared_task_activity_state.reserve(activities.size());
	for (auto &a: activities) {

		// entry
		auto e = SharedTaskActivityStateEntry{};
		e.activity_id    = a.activityid;
		e.done_count     = 0;
		e.max_done_count = a.goalcount;
		e.step           = a.step;
		e.optional       = a.optional;
		e.req_activity_id = a.req_activity_id;
		e.activity_state = ActivityState::ActivityHidden;

		shared_task_activity_state.emplace_back(e);
	}

	// activity state (database)
	std::vector<SharedTaskActivityStateRepository::SharedTaskActivityState> shared_task_db_activities = {};
	shared_task_db_activities.reserve(activities.size());
	for (auto &a: activities) {

		// entry
		auto e = SharedTaskActivityStateRepository::NewEntity();
		e.shared_task_id = new_shared_task.GetDbSharedTask().id;
		e.activity_id    = a.activityid;
		e.done_count     = 0;

		shared_task_db_activities.emplace_back(e);
	}

	if (SharedTaskActivityStateRepository::InsertMany(*m_database, shared_task_db_activities) != shared_task_db_activities.size()) {
		m_database->TransactionRollbackStrict();
		return;
	}
	if (!SodProgression::MayStartOrJoinTask(*m_content_database, requested_task_id, true)) {
		m_database->TransactionRollbackStrict();
		return;
	}
	if (SodRewardQuote::Shared(requested_task_id) && (!sod_origin || !SodAdmission::Fresh(*sod_origin))) {
		m_database->TransactionRollbackStrict();
		return;
	}
	if (!SodRewardQuote::Freeze(*m_database, requested_task_id, 1, created_db_shared_task.id,
		static_cast<uint32_t>(shared_task_entity.accepted_time))) {
		m_database->TransactionRollbackStrict();
		return;
	}
	if(message) {
		try{Message::AcceptLocked(*m_database,*message_attempt,uint64_t(created_db_shared_task.id),uint32_t(shared_task_entity.accepted_time));}
		catch(...){return;}
	}
	if (!m_database->TransactionCommitStrict().Success()) {
		m_database->TransactionRollbackStrict();
		LogError("Unable to commit shared task admission; no member acceptance sent");
		return;
	}

	message_tx.active=false; // Known canonical admission/receipt commit completed together.
	// state
	new_shared_task.SetSharedTaskActivityState(shared_task_activity_state);

	// set database data in memory to make it easier for any later referencing
	new_shared_task.SetTaskData(task);
	new_shared_task.SetTaskActivityData(activities);
	new_shared_task.SetMembers(request.members);

	// add to shared tasks list
	auto& inserted = m_shared_tasks.emplace_back(new_shared_task);

	const auto fire_admission=FireAdmissionOrigin(fire_origin,inserted,requested_character_id);
	// send accept to members
	for (auto &m: request.members) {
		// only requester (leader) receives back the npc context to trigger task accept event
		uint32_t npc_context_id = m.character_id == requested_character_id ? npc_type_id : 0;
		if(fire_origin && m.character_id==requested_character_id) {
			auto reply=fire_admission ? *fire_admission : *fire_origin;
			ServerSharedTaskRequest_Struct base{};base.requested_character_id=requested_character_id;
			base.requested_task_id=920170;base.requested_npc_entity_id=npc_context_id;
			base.accept_time=shared_task_entity.accepted_time;
			if(!fire_admission || !FireSharedCorrelation::HeaderAndRoster(*m_database,base,reply))
				reply.phase=FireSharedCorrelation::Held;
			SendFireSharedResponse(m.character_id,npc_context_id,base.accept_time,reply);
		} else {
		SendAcceptNewSharedTaskPacket(
			m.character_id,
			requested_task_id,
			npc_context_id,
			shared_task_entity.accepted_time
		);
		}
	}
	SendSharedTaskMemberListToAllMembers(&new_shared_task);

	// check if task should immediately lock
	HandleCompletedActivities(&inserted);

	LoadDynamicZoneTemplate(&inserted, vergalid_inherited ? &*vergalid_inherited : nullptr);

	if(fire_admission) SendFireMissionResult(*m_database,inserted,requested_character_id,
		npc_type_id,shared_task_entity.accepted_time,*fire_admission);

	LogTasks(
		"shared_task_id [{}] created successfully | task_id [{}] member_count [{}] activity_count [{}] current tasks in state [{}]",
		new_shared_task.GetDbSharedTask().id,
		task.id,
		request.members.size(),
		shared_task_activity_state.size(),
		m_shared_tasks.size()
	);
}

void SharedTaskManager::AttemptSharedTaskCreation(uint32 requested_task_id, uint32 requested_character_id,
	uint32 npc_type_id, const FireSharedCorrelation::Trailer *fire_origin, const SodAdmission::Proof *sod_origin)
{
	// b827 shape (five arguments) kept for world/sod_original_transform_world.inc;
	// this tree added the Underfoot proof parameter between them.
	AttemptSharedTaskCreation(requested_task_id, requested_character_id, npc_type_id,
		fire_origin, nullptr, sod_origin);
}

void SharedTaskManager::RemoveMember(SharedTask* s, const SharedTaskMember& member, bool remove_from_db)
{
	if (!EnsureCompletionArchived(s)) {
		return;
	}

	LogTasksDetail("shared_task_id [{}] member [{}]", s->GetDbSharedTask().id, member.character_name);

	RemovePlayerFromSharedTask(s, member.character_id);
	SendRemovePlayerFromSharedTaskPacket(member.character_id, s->GetDbSharedTask().task_id, remove_from_db);

	SendSharedTaskMemberRemovedToAllMembers(s, member.character_name);

	ClientList::Instance()->SendCharacterMessageID(member.character_id, Chat::Yellow,
		TaskStr::PLAYER_REMOVED, {member.character_name, s->GetTaskData().title});

	if (member.is_leader) {
		ChooseNewLeader(s);
	}

	// todo: filter requirements
	if (s->GetMembers().size() < (SodRewardQuote::Shared(s->GetTaskData().id)?1:s->GetTaskData().min_players))
	{
		SendMembersMessageID(s, Chat::Red, TaskStr::MIN_PLAYERS);
		StartTerminateTimer(s);
	}
}

void SharedTaskManager::RemoveEveryoneFromSharedTask(SharedTask *t, uint32 requested_character_id)
{
	if (!EnsureCompletionArchived(t)) {
		return;
	}

	// caller validates leader
	LogTasksDetail("Leader [{}]", requested_character_id);

	// inform clients of removal
	for (auto &m: t->GetMembers()) {
		LogTasksDetail(
			"Sending removal to [{}] task_id [{}]",
			m.character_id,
			t->GetTaskData().id
		);

		SendRemovePlayerFromSharedTaskPacket(m.character_id, t->GetTaskData().id, true);

		ClientList::Instance()->SendCharacterMessageID(m.character_id, Chat::Yellow, TaskStr::YOU_REMOVED, {t->GetTaskData().title});
	}

	ClientList::Instance()->SendCharacterMessageID(requested_character_id, Chat::Red, TaskStr::PLAYER_REMOVED, {"Everyone", t->GetTaskData().title});

	RemoveAllMembersFromDynamicZones(t);

	// persistence
	DeleteSharedTask(t->GetDbSharedTask().id);

	PrintSharedTaskState();
}

void SharedTaskManager::Terminate(SharedTask& s, bool send_fail, bool erase)
{
	if (!EnsureCompletionArchived(&s)) {
		return;
	}

	LogTasksDetail("shared task [{}]", s.GetDbSharedTask().id);
	for (const auto& member : s.GetMembers())
	{
		if (send_fail)
		{
			SendSharedTaskFailed(member.character_id, s.GetTaskData().id);
		}
		SendRemovePlayerFromSharedTaskPacket(member.character_id, s.GetTaskData().id, true);
		ClientList::Instance()->SendCharacterMessageID(member.character_id, Chat::Yellow, TaskStr::HAS_ENDED, {s.GetTaskData().title});
	}

	RemoveAllMembersFromDynamicZones(&s);

	if (erase)
	{
		DeleteSharedTask(s.GetDbSharedTask().id);
	}
}

void SharedTaskManager::DeleteSharedTask(int64 shared_task_id)
{
	// A task already absent from the cache (for example the stale completed-row
	// cleanup in LoadSharedTaskState) can be deleted directly; a cached task must
	// archive first or keep its active rows for retry.
	auto task = FindSharedTaskById(shared_task_id);
	if (task && !EnsureCompletionArchived(task)) {
		return;
	}
	if (!m_database->TransactionBeginStrict().Success()) {
		return;
	}
	for (const auto *table : {"shared_task_members", "shared_task_activity_state", "shared_task_dynamic_zones"}) {
		if (!m_database->QueryDatabase(fmt::format(
			"DELETE FROM {} WHERE shared_task_id = {}", table, shared_task_id)).Success()) {
			m_database->TransactionRollbackStrict();
			return;
		}
	}
	if (!m_database->QueryDatabase(fmt::format("DELETE FROM shared_tasks WHERE id = {}", shared_task_id)).Success() ||
		!m_database->TransactionCommitStrict().Success()) {
		m_database->TransactionRollbackStrict();
		return;
	}
	// Cache is removed only after durable active-row cleanup. Archive and reward
	// mapping/selection/grant tables are deliberately not touched.
	m_shared_tasks.erase(std::remove_if(m_shared_tasks.begin(), m_shared_tasks.end(),
		[&](const SharedTask &s) { return s.GetDbSharedTask().id == shared_task_id; }), m_shared_tasks.end());
	m_archived_shared_tasks.erase(shared_task_id);
}

void SharedTaskManager::LoadSharedTaskState()
{
	LogTasksDetail("Restoring state from the database");

	// load shared tasks
	std::vector<SharedTask> shared_tasks = {};

	// eager load all activity state data
	auto shared_tasks_activity_state_data = SharedTaskActivityStateRepository::All(*m_database);

	// eager load all member state data
	auto shared_task_members_data = SharedTaskMembersRepository::All(*m_database);

	// load character data for member names
	std::vector<CharacterDataRepository::CharacterData> shared_task_character_data;
	if (!shared_task_members_data.empty()) {
		std::vector<uint32_t> character_ids;
		for (const auto       &m: shared_task_members_data) {
			character_ids.emplace_back(static_cast<uint32_t>(m.character_id));
		}

		shared_task_character_data = CharacterDataRepository::GetWhere(
			*m_database,
			fmt::format("id IN ({})", Strings::Join(character_ids, ","))
		);
	}

	auto shared_task_dynamic_zones_data = SharedTaskDynamicZonesRepository::All(*m_database);

	// A completed shared task should have been terminated when it completed; if the
	// process died first, clean up the stale active rows so they cannot block or
	// capture later requests (the completion archive is stored separately).
	auto stale_completed = SharedTasksRepository::GetWhere(*m_database, "completion_time IS NOT NULL");
	for (auto& s : stale_completed) {
		DeleteSharedTask(s.id);
	}

	// load shared tasks not already completed
	auto st = SharedTasksRepository::GetWhere(*m_database, "completion_time IS NULL");
	shared_tasks.reserve(st.size());
	for (auto &s: st) {
		SharedTask ns = {};

		LogTasksDetail(
			"Loading shared_task_id [{}] task_id [{}]",
			s.id,
			s.task_id
		);

		// shared task db data
		ns.SetDbSharedTask(s);

		// set database task data for internal referencing
		auto task_data = GetSharedTaskDataByTaskId(s.task_id);

		LogTasksDetail("[GetSharedTaskDataByTaskId] task_id [{}]", task_data.id);

		ns.SetTaskData(task_data);

		// set database task data for internal referencing
		auto activities_data = GetSharedTaskActivityDataByTaskId(s.task_id);
		ns.SetTaskActivityData(activities_data);

		// load activity state into memory
		std::vector<SharedTaskActivityStateEntry> shared_task_activity_state = {};

		// loop through shared task activity state data referencing from memory instead of
		// querying inside this loop each time
		for (auto &sta: shared_tasks_activity_state_data) {

			// filter by current shared task id
			if (sta.shared_task_id == s.id) {

				auto e = SharedTaskActivityStateEntry{};
				e.activity_id = sta.activity_id;
				e.done_count  = sta.done_count;

				// get max done count from activities data
				// loop through activities data in memory and grep on task_id, activity_id to pull goalcount
				for (auto &ad: activities_data) {
					if (ad.taskid == s.task_id && ad.activityid == sta.activity_id) {
						LogTasksDetail(
							"shared_task_id [{}] task_id [{}] activity_id [{}] done_count [{}] max_done_count (goalcount) [{}]",
							s.id,
							s.task_id,
							sta.activity_id,
							e.done_count,
							ad.goalcount
						);

						e.max_done_count = ad.goalcount;
						e.completed_time = sta.completed_time;
						e.updated_time   = sta.updated_time;
						e.step           = ad.step;
						e.optional       = ad.optional;
						e.req_activity_id = ad.req_activity_id;
						e.activity_state = sta.completed_time > 0 ? ActivityCompleted : ActivityHidden;
					}
				}

				shared_task_activity_state.emplace_back(e);
			}
		}

		ns.SetSharedTaskActivityState(shared_task_activity_state);

		// members
		std::vector<SharedTaskMember> shared_task_members = {};
		for (auto                     &m: shared_task_members_data) {
			if (m.shared_task_id == s.id) {
				SharedTaskMember member = {};
				member.character_id = m.character_id;
				member.is_leader    = (m.is_leader ? 1 : 0);

				auto it = std::find_if(
					shared_task_character_data.begin(), shared_task_character_data.end(),
					[&](const CharacterDataRepository::CharacterData &character) {
						return character.id == m.character_id;
					}
				);

				if (it != shared_task_character_data.end()) {
					member.character_name = it->name;
				}

				shared_task_members.emplace_back(member);

				LogTasksDetail(
					"shared_task_id [{}] adding member character_id [{}] character_name [{}] is_leader [{}]",
					s.id,
					member.character_id,
					member.character_name,
					member.is_leader
				);

				// add member to history (if restoring state from a world restart we lost real past member history)
				ns.AddCharacterToMemberHistory(m.character_id);
			}
		}

		ns.SetMembers(shared_task_members);

		// dynamic zones
		for (const auto &dz_entry : shared_task_dynamic_zones_data) {
			if (dz_entry.shared_task_id == s.id) {
				ns.dynamic_zone_ids.emplace_back(static_cast<uint32_t>(dz_entry.dynamic_zone_id));

				LogTasksDetail(
					"shared_task_id [{}] adding dynamic_zone_id [{}]",
					s.id,
					dz_entry.dynamic_zone_id
				);
			}
		}

		LogTasks(
			"Loaded shared task state | shared_task_id [{}] task_id [{}] task_title [{}] member_count [{}] state_activity_count [{}]",
			s.id,
			task_data.id,
			task_data.title,
			ns.GetMembers().size(),
			ns.GetActivityState().size()
		);

		shared_tasks.emplace_back(ns);
	}

	SetSharedTasks(shared_tasks);

	LogTasks(
		"Loaded [{}] shared tasks",
		m_shared_tasks.size()
	);

	PrintSharedTaskState();
}

SharedTaskManager *SharedTaskManager::LoadTaskData()
{
	m_task_data          = TasksRepository::GetWhere(*m_content_database, "enabled = 1");
	m_task_activity_data = TaskActivitiesRepository::All(*m_content_database);

	LogTasks("Loaded tasks [{}] activities [{}]", m_task_data.size(), m_task_activity_data.size());

	return this;
}

TasksRepository::Tasks SharedTaskManager::GetSharedTaskDataByTaskId(uint32 task_id)
{
	for (auto &t: m_task_data) {
		if (t.id == task_id && t.type == TASK_TYPE_SHARED) {
			return t;
		}
	}

	return TasksRepository::NewEntity();
}

std::vector<TaskActivitiesRepository::TaskActivities>
SharedTaskManager::GetSharedTaskActivityDataByTaskId(uint32 task_id)
{
	std::vector<TaskActivitiesRepository::TaskActivities> activities = {};

	for (auto &a: m_task_activity_data) {
		if (a.taskid == task_id) {
			activities.emplace_back(a);
		}
	}

	return activities;
}

void SharedTaskManager::SharedTaskActivityUpdate(
	uint32 source_character_id,
	uint32 task_id,
	uint32 activity_id,
	uint32 done_count,
	bool ignore_quest_update
)
{
	auto shared_task = FindSharedTaskByTaskIdAndCharacterId(task_id, source_character_id);
	if(task_id==920197) {
		// Finite physical deliveries0/1 originate ONLY from the durable kind3
		// original accept outbox. Generic optimistic packets cannot spend inputs.
		if(activity_id==0||activity_id==1)return;
		if(shared_task)try{if(SodOriginalTransform::RunPending(*m_database,shared_task->GetDbSharedTask().id))return;}catch(...){return;}
	}
	const bool longshadow_trade = DodhLongshadowOutbox::Policy::FindRoute(task_id, activity_id);
	const bool longshadow_source = DodhLongshadowOutbox::Policy::FindSourceActivity(task_id, activity_id) ||
		DodhLongshadowOutbox::Policy::DeathActivity(task_id, activity_id) ||
		DodhLongshadowTravel::OwnsActivity(task_id, activity_id);
	if (longshadow_trade || longshadow_source) {
		if (!shared_task) return;
		const DodhLongshadowOutbox::Pending record{
			uint64_t(shared_task->GetDbSharedTask().id), task_id, activity_id, source_character_id};
		if (!(longshadow_trade ? DodhLongshadowOutbox::Permits(*m_database, record)
		                       : DodhLongshadowOutbox::PermitsSource(*m_database, record))) return;
		const auto& states = shared_task->m_shared_task_activity_state;
		const auto active = Tasks::GetActiveElements(states, states, states.size());
		// The native selector returns vector indices. Stored flags track completion
		// in World but unfinished steps can still carry ActivityHidden.
		const auto active_step = std::any_of(active.active.begin(), active.active.end(), [&](int index) {
			const auto& state = states[index];
			return state.activity_id == activity_id && state.max_done_count == 1;
		});
		if (!active_step) return;
		done_count = 1;
	}
	if(shared_task&&!FungalInventory::WorldHold::Allows(shared_task->GetDbSharedTask().id))return;
	FungalItemWorldSource::NativeStage fungal_stage(*m_database,shared_task,source_character_id,task_id,activity_id,done_count);
	std::vector<SharedTaskActivityStateEntry> fungal_before;
	if(fungal_stage.Selected()){if(!fungal_stage.Ready())return;fungal_before=shared_task->m_shared_task_activity_state;}
	if (shared_task) {
		if (task_id==920193 && activity_id==10) {
			auto q=m_database->QueryDatabase(fmt::format("SELECT COUNT(*) FROM kithicor_mission_actions WHERE shared_task_id={} AND phase=0 AND action_id BETWEEN 1 AND 6 AND item_id=38504 AND status=1",shared_task->GetDbSharedTask().id));
			if (!q.Success() || q.RowCount()!=1) return;
			const auto count=SharedTaskAdmission::Number(q.begin()[0]);
			if (!count || *count>6) return;
			done_count=static_cast<uint32_t>(*count);
		}
		LogTasksDetail(
			"shared_task_id [{}] character_id [{}] task_id [{}] activity_id [{}] done_count [{}]",
			shared_task->GetDbSharedTask().id,
			source_character_id,
			task_id,
			activity_id,
			done_count
		);

		for (auto &a : shared_task->m_shared_task_activity_state) {
			if (a.activity_id == activity_id) {

				// discard updates out of bounds
				if (a.done_count == a.max_done_count) {
					LogTasksDetail(
						"done_count [{}] is greater than max [{}] discarding...",
						done_count,
						a.max_done_count
					);
					return;
				}

				// if we are progressing
				if (a.done_count < done_count) {
					LogTasksDetail(
						"Propagating update for shared_task_id [{}] character_id [{}] task_id [{}] activity_id [{}] old_done_count [{}] new_done_count [{}]",
						shared_task->GetDbSharedTask().id,
						source_character_id,
						task_id,
						activity_id,
						a.done_count,
						done_count
					);

					a.done_count   = done_count;
					a.updated_time = std::time(nullptr);

					// if the update came in larger than the max for whatever reason, clamp
					if (a.done_count > a.max_done_count) {
						a.done_count = a.max_done_count;
					}

					// if the activity is done, lets mark it as such
					if (a.done_count == a.max_done_count) {
						a.completed_time = std::time(nullptr);
						a.activity_state = ActivityState::ActivityCompleted;
					}

					// sync state as each update comes in (for now)
					SaveSharedTaskActivityState(
						shared_task->GetDbSharedTask().id,
						shared_task->m_shared_task_activity_state
					);
					if(fungal_stage.Selected()&&!fungal_stage.Committed()){
						shared_task->m_shared_task_activity_state=std::move(fungal_before);return;}

					shared_task->SetSharedTaskActivityState(shared_task->m_shared_task_activity_state);

					LogTasksDetail(
						"Debug done_count [{}]",
						a.done_count
					);

					// Send the absolute native activity update (with the SoD run
					// trailer, fungal ack and Fire origin trailers).
					SendActivityUpdate(shared_task, activity_id, done_count, ignore_quest_update);

					break;
				}

				LogTasksDetail(
					"Discarding duplicate update for shared_task_id [{}] character_id [{}] task_id [{}] activity_id [{}] done_count [{}] ignore_quest_update [{}]",
					shared_task->GetDbSharedTask().id,
					source_character_id,
					task_id,
					activity_id,
					done_count,
					(ignore_quest_update ? "true" : "false")
				);
			}
		}

		// handle task locking and completion
		bool is_shared_task_completed = HandleCompletedActivities(shared_task);
		if (is_shared_task_completed) {
			HandleCompletedTask(shared_task);
			// A completed shared task must end for its members: otherwise it stays
			// in world memory with its roster and blocks every future shared-task
			// request even though it is finished. The completion archive is already
			// written by HandleCompletedTask above.
			Terminate(*shared_task, false, true);
		}
	}
}

SharedTask *SharedTaskManager::FindSharedTaskByTaskIdAndCharacterId(uint32 task_id, uint32 character_id)
{
	for (auto &s: m_shared_tasks) {
		// A completed task that is still in memory (e.g. loaded from a previous
		// session) must not capture later activity updates for the same task id.
		if (s.GetDbSharedTask().completion_time > 0) {
			continue;
		}
		// grep for task
		if (s.GetTaskData().id == task_id) {
			// find member in shared task
			for (auto &m: s.GetMembers()) {
				if (m.character_id == character_id) {
					return &s;
				}
			}
		}
	}

	return nullptr;
}

void SharedTaskManager::SaveSharedTaskActivityState(
	int64 shared_task_id,
	std::vector<SharedTaskActivityStateEntry> activity_state
)
{
	// transfer from memory to database
	std::vector<SharedTaskActivityStateRepository::SharedTaskActivityState> shared_task_db_activities = {};
	shared_task_db_activities.reserve(activity_state.size());

	for (auto &a: activity_state) {

		// entry
		auto e = SharedTaskActivityStateRepository::NewEntity();
		e.shared_task_id = shared_task_id;
		e.activity_id    = (int) a.activity_id;
		e.done_count     = (int) a.done_count;
		e.completed_time = (int) a.completed_time;
		e.updated_time   = (int) a.updated_time;

		shared_task_db_activities.emplace_back(e);
	}

	if(FungalItemWorldSource::NativeStage::SelectedSave(shared_task_id)){
	 FungalItemWorldSource::NativeStage::CommitActualSave(*m_database,shared_task_id,shared_task_db_activities);return;}
	if(SodOriginalTransformWorld::Save::Selected(shared_task_id)){
	 SodOriginalTransformWorld::Save::CommitActualSave(*m_database,shared_task_id,shared_task_db_activities);return;}
	SharedTaskActivityStateRepository::DeleteWhere(*m_database, fmt::format("shared_task_id = {}", shared_task_id));
	SharedTaskActivityStateRepository::InsertMany(*m_database, shared_task_db_activities);
}

bool SharedTaskManager::IsSharedTaskLeader(SharedTask *s, uint32 character_id)
{
	for (auto &m: s->GetMembers()) {
		if (m.character_id == character_id && m.is_leader) {
			return true;
		}
	}

	return false;
}

void SharedTaskManager::SendAcceptNewSharedTaskPacket(
	uint32 character_id,
	uint32 task_id,
	uint32_t npc_context_id,
	int accept_time
)
{
	auto p = std::make_unique<ServerPacket>(
		ServerOP_SharedTaskAcceptNewTask,
		sizeof(ServerSharedTaskRequest_Struct)
	);

	auto d = reinterpret_cast<ServerSharedTaskRequest_Struct *>(p->pBuffer);
	d->requested_character_id   = character_id;
	d->requested_task_id        = task_id;
	d->requested_npc_entity_id  = npc_context_id;
	d->accept_time              = accept_time;

	// get requested character zone server
	ClientListEntry *cle = ClientList::Instance()->FindCLEByCharacterID(character_id);
	if (cle && cle->Server()) {
		cle->Server()->SendPacket(p.get());
	}
}

void SharedTaskManager::SendRemovePlayerFromSharedTaskPacket(
	uint32 character_id,
	uint32 task_id,
	bool remove_from_db
)
{
	// confirm shared task request: inform clients
	auto p = std::make_unique<ServerPacket>(ServerOP_SharedTaskQuit, sizeof(ServerSharedTaskQuit_Struct));

	auto d = reinterpret_cast<ServerSharedTaskQuit_Struct *>(p->pBuffer);
	d->requested_character_id = character_id;
	d->task_id                = task_id;
	d->remove_from_db         = remove_from_db;

	// get requested character zone server
	ClientListEntry *cle = ClientList::Instance()->FindCLEByCharacterID(character_id);
	if (cle && cle->Server()) {
		cle->Server()->SendPacket(p.get());
	}
}

void SharedTaskManager::SendSharedTaskFailed(uint32_t character_id, uint32_t task_id)
{
	ServerPacket pack(ServerOP_SharedTaskFailed, sizeof(ServerSharedTaskCharacterTask_Struct));
	auto buf = reinterpret_cast<ServerSharedTaskCharacterTask_Struct*>(pack.pBuffer);
	buf->character_id = character_id;
	buf->task_id = task_id;

	ClientListEntry* cle = ClientList::Instance()->FindCLEByCharacterID(character_id);
	if (cle && cle->Server())
	{
		cle->Server()->SendPacket(&pack);
	}
}

void SharedTaskManager::SendSharedTaskMemberList(uint32 character_id, const std::vector<SharedTaskMember> &members)
{
	EQ::Net::DynamicPacket dyn_pack;
	dyn_pack.PutSerialize(0, members);

	SendSharedTaskMemberList(character_id, dyn_pack);
}

void SharedTaskManager::SendSharedTaskMemberList(uint32 character_id, const EQ::Net::DynamicPacket &serialized_members)
{
	// send member list packet
	auto p = std::make_unique<ServerPacket>(
		ServerOP_SharedTaskMemberlist,
		sizeof(ServerSharedTaskMemberListPacket_Struct) + serialized_members.Length()
	);

	auto d = reinterpret_cast<ServerSharedTaskMemberListPacket_Struct *>(p->pBuffer);
	d->destination_character_id = character_id;
	d->cereal_size              = static_cast<uint32_t>(serialized_members.Length());
	memcpy(d->cereal_serialized_members, serialized_members.Data(), serialized_members.Length());

	// send memberlist
	ClientListEntry *cle = ClientList::Instance()->FindCLEByCharacterID(character_id);
	if (cle && cle->Server()) {
		cle->Server()->SendPacket(p.get());
	}
}

void SharedTaskManager::SendSharedTaskMemberChange(
	uint32 character_id,
	int64 shared_task_id,
	const std::string &player_name,
	bool removed
)
{
	uint32_t size = sizeof(ServerSharedTaskMemberChangePacket_Struct);
	auto     p    = std::make_unique<ServerPacket>(ServerOP_SharedTaskMemberChange, size);

	auto d = reinterpret_cast<ServerSharedTaskMemberChangePacket_Struct *>(p->pBuffer);
	d->destination_character_id = character_id;
	d->shared_task_id           = shared_task_id;
	d->removed                  = removed;
	strn0cpy(d->player_name, player_name.c_str(), sizeof(d->player_name));

	ClientListEntry *cle = ClientList::Instance()->FindCLEByCharacterID(character_id);
	if (cle && cle->Server()) {
		cle->Server()->SendPacket(p.get());
	}
}

void SharedTaskManager::RemovePlayerFromSharedTask(SharedTask *s, uint32 character_id)
{
	SharedTaskMembersRepository::DeleteWhere(
		*m_database,
		fmt::format(
			"shared_task_id = {} and character_id = {}",
			s->GetDbSharedTask().id,
			character_id
		)
	);

	// remove internally
	s->m_members.erase(
		std::remove_if(
			s->m_members.begin(),
			s->m_members.end(),
			[&](SharedTaskMember const &m) {
				return m.character_id == character_id;
			}
		),
		s->m_members.end()
	);

	for (const auto &dz_id : s->dynamic_zone_ids) {
		auto dz = DynamicZone::FindDynamicZoneByID(dz_id);
		if (dz) {
			dz->RemoveMember(character_id);
		}
	}
}

void SharedTaskManager::PrintSharedTaskState()
{
	for (auto &s: m_shared_tasks) {
		auto task = GetSharedTaskDataByTaskId(s.GetDbSharedTask().task_id);

		LogTasksDetail("# Shared Task");

		LogTasksDetail(
			"shared_task_id [{}] task_id [{}] task_title [{}] member_count [{}] state_activity_count [{}]",
			s.GetDbSharedTask().id,
			task.id,
			task.title,
			s.GetMembers().size(),
			s.GetActivityState().size()
		);

		LogTasksDetail("# Activities");

		// activity state
		for (auto &a: s.m_shared_task_activity_state) {
			LogTasksDetail(
				"-- activity_id [{}] done_count [{}] max_done_count [{}] completed_time [{}]",
				a.activity_id,
				a.done_count,
				a.max_done_count,
				a.completed_time
			);
		}

		LogTasksDetail("# Members");

		// members
		for (auto &m: s.m_members) {
			LogTasksDetail(
				"-- character_id [{}] is_leader [{}]",
				m.character_id,
				m.is_leader
			);
		}

		LogTasksDetail("# Dynamic Zones");

		for (auto &dz_id: s.dynamic_zone_ids) {
			LogTasksDetail(
				"-- dynamic_zone_id [{}]",
				dz_id
			);
		}
	}
}

void SharedTaskManager::SendSharedTaskMemberListToAllMembers(SharedTask *s)
{
	// serialize once so we don't re-serialize it for every member
	EQ::Net::DynamicPacket dyn_pack;
	dyn_pack.PutSerialize(0, s->GetMembers());

	for (auto &m: s->GetMembers()) {
		SendSharedTaskMemberList(
			m.character_id,
			dyn_pack
		);
	}
}

void SharedTaskManager::SendSharedTaskMemberAddedToAllMembers(SharedTask *s, const std::string &player_name)
{
	for (const auto &m : s->GetMembers()) {
		SendSharedTaskMemberChange(m.character_id, s->GetDbSharedTask().id, player_name, false);
	}
}

void SharedTaskManager::SendSharedTaskMemberRemovedToAllMembers(SharedTask *s, const std::string &player_name)
{
	for (const auto &m : s->GetMembers()) {
		SendSharedTaskMemberChange(m.character_id, s->GetDbSharedTask().id, player_name, true);
	}
}

void SharedTaskManager::MakeLeaderByPlayerName(SharedTask *s, const std::string &character_name)
{
	auto new_leader = s->FindMemberFromCharacterName(character_name);
	if (new_leader.character_id == 0) {
		SendLeaderMessageID(s, Chat::Red, TaskStr::IS_NOT_MEMBER, {character_name});
		return;
	}

	bool found_new_leader = false;

	std::vector<SharedTaskMember> members = s->GetMembers();
	for (auto                     &m: members) {
		LogTasksDetail(
			"character_id [{}] m.character_id [{}]",
			new_leader.character_id,
			m.character_id
		);

		m.is_leader = false;

		// destination character is in shared task, make swap
		if (new_leader.character_id == m.character_id) {
			found_new_leader = true;
			LogTasksDetail(
				"shared_task_id [{}] character_name [{}]",
				s->GetDbSharedTask().id,
				character_name
			);

			m.is_leader = true;
		}
	}

	if (found_new_leader) {
		s->SetMembers(members);
		SaveMembers(s, members);
		SendSharedTaskMemberListToAllMembers(s);
		SendMembersMessageID(s, Chat::Yellow, TaskStr::PLAYER_NOW_LEADER, {new_leader.character_name, s->GetTaskData().title});

		for (const auto &dz_id : s->dynamic_zone_ids) {
			auto dz = DynamicZone::FindDynamicZoneByID(dz_id);
			if (dz) {
				dz->SetNewLeader(static_cast<uint32_t>(new_leader.character_id));
			}
		}
	}
}

void SharedTaskManager::SaveMembers(SharedTask *s, std::vector<SharedTaskMember> members)
{
	std::vector<SharedTaskMembersRepository::SharedTaskMembers> dm = {};
	dm.reserve(members.size());
	for (auto &m: members) {
		auto e = SharedTaskMembersRepository::NewEntity();

		e.character_id   = m.character_id;
		e.is_leader      = (m.is_leader ? 1 : 0);
		e.shared_task_id = s->GetDbSharedTask().id;

		dm.emplace_back(e);
	}

	SharedTaskMembersRepository::DeleteWhere(*m_database, fmt::format("shared_task_id = {}", s->GetDbSharedTask().id));
	SharedTaskMembersRepository::InsertMany(*m_database, dm);
}

void SharedTaskManager::InvitePlayerByPlayerName(SharedTask *s, const std::string &player_name)
{
	auto character = CharacterDataRepository::GetWhere(
		*m_database,
		fmt::format("`name` = '{}' LIMIT 1", Strings::Escape(player_name))
	);

	auto character_id = !character.empty() ? character.front().id : 0;

	// we call validation even for an invalid player so error messages occur
	if (CanAddPlayer(s, character_id, player_name, false)) {
		// send dialogue window
		SendSharedTaskInvitePacket(s, character_id);

		// keep track of active invitations at world
		QueueActiveInvitation(s->GetDbSharedTask().id, character_id);
	}
}

void SharedTaskManager::SendSharedTaskInvitePacket(SharedTask *s, int64 invited_character_id)
{
	auto leader = s->GetLeader();

	// found leader
	if (leader.character_id > 0) {

		// init packet
		auto p = std::make_unique<ServerPacket>(
			ServerOP_SharedTaskInvitePlayer,
			sizeof(ServerSharedTaskInvitePlayer_Struct)
		);

		// fill
		auto d = reinterpret_cast<ServerSharedTaskInvitePlayer_Struct *>(p->pBuffer);
		d->requested_character_id = invited_character_id;
		d->invite_shared_task_id  = s->GetDbSharedTask().id;
		strn0cpy(d->inviter_name, leader.character_name.c_str(), sizeof(d->inviter_name));
		strn0cpy(d->task_name, s->GetTaskData().title.c_str(), sizeof(d->task_name));

		// get requested character zone server
		ClientListEntry *cle = ClientList::Instance()->FindCLEByCharacterID(invited_character_id);
		if (cle && cle->Server()) {
			SendLeaderMessageID(s, Chat::Yellow, TaskStr::SEND_INVITE_TO, {cle->name()});
			cle->Server()->SendPacket(p.get());
		}
	}
}

void SharedTaskManager::AddPlayerByCharacterIdAndName(
	SharedTask *s,
	int64 character_id,
	const std::string &character_name
)
{
	// fetch
	std::vector<SharedTaskMember> members = s->GetMembers();

	// create
	auto new_member = SharedTaskMember{};
	new_member.character_id   = character_id;
	new_member.character_name = character_name;

	bool does_member_exist = false;

	for (auto &m: s->GetMembers()) {
		if (m.character_id == character_id) {
			does_member_exist = true;
		}
	}

	if (!does_member_exist && CanAddPlayer(s, character_id, character_name, true)) {
		members.push_back(new_member);

		// add request timer (validation will prevent non-expired duplicates)
		if (s->GetTaskData().request_timer_seconds > 0) {
			auto expire_time = s->GetDbSharedTask().accepted_time + s->GetTaskData().request_timer_seconds;
			if (expire_time > std::time(nullptr)) // not already expired
			{
				auto timer = CharacterTaskTimersRepository::NewEntity();
				timer.character_id = character_id;
				timer.task_id      = s->GetDbSharedTask().task_id;
				timer.timer_type   = static_cast<int>(TaskTimerType::Request);
				timer.timer_group  = s->GetTaskData().request_timer_group;
				timer.expire_time  = expire_time;

				CharacterTaskTimersRepository::InsertOne(*m_database, timer);
			}
		}

		// inform client
		SendAcceptNewSharedTaskPacket(character_id, s->GetTaskData().id, 0, s->GetDbSharedTask().accepted_time);

		// add to shared task
		SendSharedTaskMemberAddedToAllMembers(s, character_name);
		s->SetMembers(members);
		SaveMembers(s, members);
		SendSharedTaskMemberList(character_id, s->GetMembers()); // new member gets full member list
		s->AddCharacterToMemberHistory(character_id);

		// min players should be the only thing to check, other failed reqs prevent player add
		if (s->GetMembers().size() >= (SodRewardQuote::Shared(s->GetTaskData().id)?1:s->GetTaskData().min_players))
		{
			s->terminate_timer.Disable();
		}

		// add to dzs tied to shared task
		for (const auto &dz_id : s->dynamic_zone_ids) {
			auto dz = DynamicZone::FindDynamicZoneByID(dz_id);
			if (dz) {
				auto status = DynamicZoneMemberStatus::Online;
				dz->AddMember({static_cast<uint32_t>(character_id), character_name, status});
			}
		}
	}
}

SharedTask *SharedTaskManager::FindSharedTaskById(int64 shared_task_id)
{
	for (auto &s: m_shared_tasks) {
		if (s.GetDbSharedTask().id == shared_task_id) {
			return &s;
		}
	}

	return nullptr;
}

SharedTask* SharedTaskManager::FindSharedTaskByDzId(uint32_t dz_id)
{
	for (auto& s: m_shared_tasks) {
		auto it = std::find(s.dynamic_zone_ids.begin(), s.dynamic_zone_ids.end(), dz_id);
		if (it != s.dynamic_zone_ids.end()) {
			return &s;
		}
	}

	return nullptr;
}

void SharedTaskManager::QueueActiveInvitation(int64 shared_task_id, int64 character_id)
{
	LogTasksDetail(
		"shared_task_id [{}] character_id [{}]",
		shared_task_id,
		character_id
	);

	auto active_invitation = SharedTaskActiveInvitation{};
	active_invitation.shared_task_id = shared_task_id;
	active_invitation.character_id   = character_id;

	m_active_invitations.emplace_back(active_invitation);
}

bool SharedTaskManager::IsInvitationActive(uint32 shared_task_id, uint32 character_id)
{
	LogTasksDetail(
		"shared_task_id [{}] character_id [{}]",
		shared_task_id,
		character_id
	);

	for (auto &i: m_active_invitations) {
		if (i.character_id == character_id && i.shared_task_id == shared_task_id) {
			return true;
		}
	}

	return false;
}

void SharedTaskManager::RemoveActiveInvitation(int64 shared_task_id, int64 character_id)
{
	LogTasksDetail(
		"shared_task_id [{}] character_id [{}] pre_removal_count [{}]",
		shared_task_id,
		character_id,
		m_active_invitations.size()
	);

	// remove internally
	m_active_invitations.erase(
		std::remove_if(
			m_active_invitations.begin(),
			m_active_invitations.end(),
			[&](SharedTaskActiveInvitation const &i) {
				return i.shared_task_id == shared_task_id && i.character_id == character_id;
			}
		),
		m_active_invitations.end()
	);

	LogTasksDetail(
		"shared_task_id [{}] character_id [{}] post_removal_count [{}]",
		shared_task_id,
		character_id,
		m_active_invitations.size()
	);
}

void SharedTaskManager::RemoveActiveInvitationByCharacterID(uint32_t character_id)
{
	m_active_invitations.erase(
		std::remove_if(
			m_active_invitations.begin(), m_active_invitations.end(),
			[&](SharedTaskActiveInvitation const &i) {
				return i.character_id == character_id;
			}
		), m_active_invitations.end()
	);
}

void SharedTaskManager::CreateDynamicZone(SharedTask *shared_task, DynamicZone &dz_request,
    const std::vector<DzLockout>* vergalid_inherited)
{
	if (shared_task && SodProgression::IsKithicorSharedTask(shared_task->GetTaskData().id)) {
		EnsureKithicorPhase(shared_task, dz_request);
		return;
	}
	const bool vergalid = shared_task && shared_task->GetTaskData().id == VergalidMission::End;
	if (vergalid) {
		if (!vergalid_inherited || !shared_task->dynamic_zone_ids.empty() ||
			dz_request.GetZoneID() != VergalidMission::Zone || dz_request.GetZoneVersion() != 21 ||
			dz_request.GetType() != DynamicZoneType::Mission || dz_request.GetName() != VergalidMission::Name)
			return;
	} else if (vergalid_inherited) {
		return;
	}

	std::vector<DynamicZoneMember> dz_members;
	for (const auto                &member : shared_task->GetMembers()) {
		dz_members.emplace_back(member.character_id, member.character_name);
		if (member.is_leader) {
			dz_request.SetLeader({member.character_id, member.character_name});
		}
	}

	auto new_dz = dynamic_zone_manager.TryCreate(dz_request, dz_members,
		vergalid_inherited, vergalid ? shared_task->GetDbSharedTask().id : 0);
	if (new_dz) {
		auto shared_task_dz = SharedTaskDynamicZonesRepository::NewEntity();
		shared_task_dz.shared_task_id  = shared_task->GetDbSharedTask().id;
		shared_task_dz.dynamic_zone_id = new_dz->GetID();

		if (!vergalid) SharedTaskDynamicZonesRepository::InsertOne(*m_database, shared_task_dz);

		shared_task->dynamic_zone_ids.emplace_back(new_dz->GetID());
	}
}

// Kithicor alone needs two separately journaled phases of one shared task.
// World processes these requests serially. An interrupted reservation is held
// unless a real, unique native association can be reconciled; it is not replayed.
void SharedTaskManager::EnsureKithicorPhase(SharedTask* shared, const DynamicZone& request)
{
	if (!shared || !RuleB(SodProgression, EnableKithicorSlice)) return;
	const auto& task=shared->GetTaskData();
	const auto& run=shared->GetDbSharedTask();
	const auto* phase=KithicorMission::Find(task.id,request.GetZoneID(),request.GetZoneVersion());
	const auto now=std::time(nullptr);
	if (!phase || run.completion_time>0 || run.expire_time<=now ||
		!KithicorMission::PriorSuccess(*m_database,run.id,*phase)) return;
	if (phase->required_activity>=0) {
		bool acknowledged=false;
		for (const auto& activity:shared->GetActivityState()) {
			if (activity.activity_id==static_cast<uint32_t>(phase->required_activity) &&
				activity.done_count>=activity.max_done_count && activity.max_done_count>0 && activity.completed_time>0) acknowledged=true;
		}
		if (!acknowledged) return;
		auto persisted=m_database->QueryDatabase(fmt::format(
			"SELECT done_count FROM shared_task_activity_state WHERE shared_task_id={} AND activity_id={} "
			"AND completed_time IS NOT NULL AND UNIX_TIMESTAMP(completed_time)>0",run.id,phase->required_activity));
		if (!persisted.Success() || persisted.RowCount()!=1) return;
		const auto count=SharedTaskAdmission::Number(persisted.begin()[0]);
		if (!count || *count<1) return;
	}
	auto templ=dynamic_zone_manager.GetTemplates().find(phase->template_id);
	if (templ==dynamic_zone_manager.GetTemplates().end() || templ->second.zone_id!=phase->zone ||
		templ->second.zone_version!=phase->version) return;
	std::vector<DynamicZoneMember> members;
	std::vector<uint32_t> ids;
	DynamicZone dz(DynamicZoneType::Mission);
	dz.LoadTemplate(templ->second); // Serialized request coordinates are never trusted.
	dz.SetMinPlayers(task.min_players);
	dz.SetMaxPlayers(task.max_players);
	for (const auto& member:shared->GetMembers()) {
		members.emplace_back(member.character_id,member.character_name);
		ids.push_back(member.character_id);
		if (member.is_leader) dz.SetLeader({member.character_id,member.character_name});
	}
	if (ids.empty() || !dz.GetLeader().id) return;
	std::sort(ids.begin(),ids.end());
	if (std::adjacent_find(ids.begin(),ids.end())!=ids.end()) return;

	// Scan actual persisted associations, not just a possibly stale cache/vector.
	auto links=m_database->QueryDatabase(fmt::format(
		"SELECT dz.id FROM shared_task_dynamic_zones sd JOIN dynamic_zones dz ON dz.id=sd.dynamic_zone_id "
		"JOIN instance_list i ON i.id=dz.instance_id WHERE sd.shared_task_id={} AND dz.type=4 AND i.zone={} AND i.version={}",
		run.id,phase->zone,phase->version));
	if (!links.Success() || links.RowCount()>1) return;
	DynamicZone* actual=nullptr;
	if (links.RowCount()==1) {
		const auto id=SharedTaskAdmission::Number(links.begin()[0]);
		if (!id || *id>UINT32_MAX) return;
		auto cached=dynamic_zone_manager.dynamic_zone_cache.find(static_cast<uint32_t>(*id));
		if (cached==dynamic_zone_manager.dynamic_zone_cache.end() || !cached->second) return;
		actual=cached->second.get();
	}
	auto claim=m_database->QueryDatabase(fmt::format(
		"INSERT IGNORE INTO kithicor_mission_phases "
		"(shared_task_id,phase,task_id,model_version,seed,updated_at) VALUES ({},{},{},{},SHA2(CONCAT({},':',{},':',{}),256),UNIX_TIMESTAMP())",
		run.id,phase->phase,task.id,KithicorMission::Model,run.id,phase->phase,KithicorMission::Model));
	if (!claim.Success()) return;
	if (!actual) {
		if (claim.RowsAffected()!=1) return; // Existing linkless intent cannot create again.
		const auto remaining=run.expire_time-std::time(nullptr);
		if (remaining<=1 || static_cast<uint64_t>(remaining)>UINT32_MAX) return;
		dz.SetDuration(static_cast<uint32_t>(remaining-1)); // Never exceed the original absolute deadline.
		actual=dynamic_zone_manager.TryCreate(dz,members);
		if (!actual) return;
		auto link=m_database->QueryDatabase(fmt::format(
			"INSERT INTO shared_task_dynamic_zones(shared_task_id,dynamic_zone_id) VALUES ({},{})",run.id,actual->GetID()));
		if (!link.Success() || link.RowsAffected()!=1) return;
	}
	if (!actual->IsValid() || actual->IsExpired() || actual->GetType()!=DynamicZoneType::Mission ||
		actual->GetZoneID()!=phase->zone || actual->GetZoneVersion()!=phase->version || actual->GetExpireTime()>static_cast<uint64_t>(run.expire_time)) return;
	const auto member_list=Strings::Join(ids,",");
	auto cached_ids=actual->GetMemberIds();
	std::sort(cached_ids.begin(),cached_ids.end());
	if (cached_ids!=ids) return;
	auto canonical_members=m_database->QueryDatabase(fmt::format("SELECT character_id FROM shared_task_members WHERE shared_task_id={} ORDER BY character_id",run.id));
	if (!canonical_members.Success() || canonical_members.RowCount()!=ids.size()) return;
	std::vector<uint32_t> persisted_ids;
	for (auto row:canonical_members) {
		const auto id=SharedTaskAdmission::Number(row[0]);
		if (!id || !*id || *id>UINT32_MAX) return;
		persisted_ids.push_back(static_cast<uint32_t>(*id));
	}
	if (persisted_ids!=ids) return;
	auto checked=m_database->QueryDatabase(fmt::format(
		"SELECT EXISTS(SELECT 1 FROM shared_task_dynamic_zones WHERE shared_task_id={} AND dynamic_zone_id={}),"
		"(SELECT COUNT(*) FROM dynamic_zone_members WHERE dynamic_zone_id={}),"
		"(SELECT COUNT(*) FROM dynamic_zone_members WHERE dynamic_zone_id={} AND character_id IN ({})),"
		"(SELECT COUNT(*) FROM shared_task_members WHERE shared_task_id={} AND character_id IN ({}))",
		run.id,actual->GetID(),actual->GetID(),actual->GetID(),member_list,run.id,member_list));
	if (!checked.Success() || checked.RowCount()!=1) return;
	auto row=checked.begin();
	const auto link=SharedTaskAdmission::Number(row[0]), all=SharedTaskAdmission::Number(row[1]);
	const auto matched=SharedTaskAdmission::Number(row[2]), canonical=SharedTaskAdmission::Number(row[3]);
	if (!link || *link!=1 || !all || *all!=ids.size() || !matched || *matched!=ids.size() || !canonical || *canonical!=ids.size()) return;
	auto ready=m_database->QueryDatabase(fmt::format(
		"UPDATE kithicor_mission_phases SET ready=1,dynamic_zone_id={},instance_id={},updated_at=UNIX_TIMESTAMP() "
		"WHERE shared_task_id={} AND phase={} AND task_id={} AND model_version={} AND scene_state<>3 "
		"AND ((ready=0 AND dynamic_zone_id=0 AND instance_id=0) OR (ready=1 AND dynamic_zone_id={} AND instance_id={}))",
		actual->GetID(),actual->GetInstanceID(),run.id,phase->phase,task.id,KithicorMission::Model,actual->GetID(),actual->GetInstanceID()));
	if (!ready.Success() || !KithicorMission::Ready(*m_database,run.id,*phase,actual->GetID(),actual->GetInstanceID())) return;
	if (std::find(shared->dynamic_zone_ids.begin(),shared->dynamic_zone_ids.end(),actual->GetID())==shared->dynamic_zone_ids.end())
		shared->dynamic_zone_ids.push_back(actual->GetID());
	// Generic creation broadcasts early; only this post-readback readiness is
	// consumable by Kithicor Zone travel and arrival checks.
	actual->SendCreationToZones();
}

void SharedTaskManager::LoadDynamicZoneTemplate(SharedTask* s, const std::vector<DzLockout>* vergalid_inherited)
{
	const auto& task = s->GetTaskData();
	if (task.dz_template_id != 0)
	{
		auto it = dynamic_zone_manager.GetTemplates().find(task.dz_template_id);
		if (it != dynamic_zone_manager.GetTemplates().end())
		{
			DynamicZone dz(DynamicZoneType::Mission);
			dz.LoadTemplate(it->second);
			dz.SetMinPlayers(task.min_players);
			dz.SetMaxPlayers(task.max_players);
			if (task.duration > dz.GetDuration())
			{
				dz.SetDuration(task.duration);
			}
			CreateDynamicZone(s, dz, vergalid_inherited);
		}
	}
}

void SharedTaskManager::SendLeaderMessage(SharedTask *shared_task, int chat_type, const std::string &message)
{
	if (!shared_task) {
		return;
	}

	for (const auto &member : shared_task->GetMembers()) {
		if (member.is_leader) {
			ClientList::Instance()->SendCharacterMessage(member.character_id, chat_type, message);
			break;
		}
	}
}

void SharedTaskManager::SendLeaderMessageID(
	SharedTask *shared_task, int chat_type,
	int eqstr_id, std::initializer_list<std::string> args
)
{
	if (!shared_task) {
		return;
	}

	for (const auto &member : shared_task->GetMembers()) {
		if (member.is_leader) {
			ClientList::Instance()->SendCharacterMessageID(member.character_id, chat_type, eqstr_id, args);
			break;
		}
	}
}

void SharedTaskManager::SendMembersMessage(SharedTask *shared_task, int chat_type, const std::string &message)
{
	if (!shared_task) {
		return;
	}

	for (const auto &member : shared_task->GetMembers()) {
		ClientList::Instance()->SendCharacterMessage(member.character_id, chat_type, message);
	}
}

void SharedTaskManager::SendMembersMessageID(
	SharedTask *shared_task,
	int chat_type,
	int eqstr_id,
	std::initializer_list<std::string> args
)
{
	if (!shared_task || shared_task->GetMembers().empty()) {
		return;
	}

	// serialize here since using client_list methods would re-serialize for every member
	SerializeBuffer serialized_args;
	for (const auto &arg : args) {
		serialized_args.WriteString(arg);
	}

	uint32_t args_size = static_cast<uint32_t>(serialized_args.size());
	uint32_t pack_size = sizeof(CZClientMessageString_Struct) + args_size;
	auto     pack      = std::make_unique<ServerPacket>(ServerOP_CZClientMessageString, pack_size);
	auto     buf       = reinterpret_cast<CZClientMessageString_Struct *>(pack->pBuffer);
	buf->string_id = eqstr_id;
	buf->chat_type = chat_type;
	buf->args_size = args_size;
	memcpy(buf->args, serialized_args.buffer(), serialized_args.size());

	for (const auto &member : shared_task->GetMembers()) {
		auto character = ClientList::Instance()->FindCLEByCharacterID(member.character_id);
		if (character && character->Server()) {
			strn0cpy(buf->client_name, character->name(), sizeof(buf->client_name));
			character->Server()->SendPacket(pack.get());
		}
	}
}

std::vector<CharacterTaskTimersRepository::CharacterTaskTimers> SharedTaskManager::GetCharacterTimers(
	const std::vector<uint32_t>& character_ids, const TasksRepository::Tasks& task)
{
	// todo: consider caching character timers in world and zone to avoid queries
	auto task_timers = CharacterTaskTimersRepository::GetWhere(*m_database, fmt::format(
		SQL(
			character_id IN ({})
			AND (task_id = {}
				OR (timer_group > 0 AND timer_type = {} AND timer_group = {})
				OR (timer_group > 0 AND timer_type = {} AND timer_group = {}))
			AND expire_time > NOW() ORDER BY timer_type ASC LIMIT 1
		),
		Strings::Join(character_ids, ","),
		task.id,
		static_cast<int>(TaskTimerType::Replay),
		task.replay_timer_group,
		static_cast<int>(TaskTimerType::Request),
		task.request_timer_group
	));

	return task_timers;
}

bool SharedTaskManager::CanRequestSharedTask(uint32_t task_id, const SharedTaskRequest& request, const SodAdmission::Proof* sod_origin)
{
	auto task = GetSharedTaskDataByTaskId(task_id);
	if (task.id == 0 || task.type != TASK_TYPE_SHARED || !request.leader_id ||
		request.members.empty() || request.character_ids.size() != request.members.size()) {
		return false;
	}
	// SoD activation applies to every NEW shared admission. Fails closed while
	// the matching SodProgression rule is off.
	if (!SodProgression::MayStartOrJoinTask(*m_content_database, task_id, true)) {
		return false;
	}
	if (SodProgression::FindVoidFTask(task_id) &&
		request.group_type == SharedTaskRequestGroupType::Raid) {
		return false;
	}
	if(task_id==920209) {
		// Original Lost and Found is a public Field of Scale scene: only one
		// group at a time, with the native fifteen-minute expiry. World admits
		// synchronously/serially and commits before another request is handled.
		// Do not create an invented DZ or a private progression flag for it.
		auto occupied=m_database->QueryDatabase(
			"SELECT COUNT(*) FROM shared_tasks WHERE task_id=920209 AND completion_time IS NULL "
			"AND (expire_time IS NULL OR expire_time>NOW())");
		if(!occupied.Success() || occupied.RowCount()!=1)return false;
		const auto count=SharedTaskAdmission::Number(occupied.begin()[0]);
		if(!count || *count!=0)return false;
	}

	// Authored Depths of Darkhollow earned prerequisites. These gates only
	// deny: a missing task, faction row, completion archive or unreadable
	// group level fails closed and cannot grant the mission.
	if (DodhLongshadowAdmission::Managed(task.id) &&
	    (request.group_type != SharedTaskRequestGroupType::Group ||
	     !DodhLongshadowAdmission::EarnedPrerequisites(*m_database, task.id, request.leader_id))) {
		ClientList::Instance()->SendCharacterMessage(
			request.leader_id, Chat::Red,
			"Dustspirit requires a group and the earlier completed Longshadow missions.");
		return false;
	}

	if (DodhBellfastAdmission::Managed(task.id) &&
	    (request.group_type != SharedTaskRequestGroupType::Group ||
	     request.character_ids.size() < 3 || request.character_ids.size() > 6 ||
	     !DodhBellfastAdmission::EarnedPrerequisites(*m_database, task.id, request.leader_id) ||
	     !DodhBellfastAdmission::MinimumAverageLevelMet(*m_database, request.character_ids))) {
		return false;
	}

	if (!MeetsBrovilPrerequisites(*m_database, task.id, request)) {
		ClientList::Instance()->SendCharacterMessage(
			request.leader_id, Chat::Red, "This group or requester does not meet Brovil's mission prerequisites.");
		return false;
	}

	if (task.id >= 920275 && task.id <= 920278) {
		auto archive = m_database->QueryDatabase(fmt::format(
			"SELECT COUNT(DISTINCT st.task_id) FROM completed_shared_tasks st "
			"JOIN completed_shared_task_members m ON m.shared_task_id = st.id "
			"WHERE m.character_id = {} AND st.completion_time IS NOT NULL "
			"AND st.task_id >= 920275 AND st.task_id < {}", request.leader_id, task.id));
		const auto completed = archive.Success() && archive.RowCount() == 1
			? SharedTaskAdmission::Number(archive.begin()[0]) : std::nullopt;
		if (request.group_type != SharedTaskRequestGroupType::Group ||
			!completed || *completed != task.id - 920275) {
			ClientList::Instance()->SendCharacterMessage(request.leader_id, Chat::Red,
				"Widdlethorpe requires a group and the earlier completed missions.");
			return false;
		}
	}

	const auto dodh_normal = DodhHardVariant::NormalTask(task.id);
	if (dodh_normal >= 920236 && dodh_normal <= 920245 &&
		request.group_type != SharedTaskRequestGroupType::Group) {
		ClientList::Instance()->SendCharacterMessage(
			request.leader_id, Chat::Red, "This Darkhollow mission requires a group.");
		return false;
	}

	if (dodh_normal > 920241 && dodh_normal <= 920245) {
		auto archive = m_database->QueryDatabase(fmt::format(
			"SELECT DISTINCT st.task_id FROM completed_shared_tasks st "
			"JOIN completed_shared_task_members m ON m.shared_task_id=st.id "
			"WHERE m.character_id={} AND st.completion_time IS NOT NULL "
			"AND st.task_id IN (920241,920242,920243,920244,920259,920260,920261)",
			request.leader_id));
		std::set<uint32_t> completed;
		if (archive.Success()) {
			for (auto row : archive) {
				const auto id = SharedTaskAdmission::Number(row[0]);
				if (id) {
					completed.insert(DodhHardVariant::NormalTask(static_cast<uint32_t>(*id)));
				}
			}
		}
		for (uint32_t prior = 920241; prior < dodh_normal; ++prior) {
			if (!completed.count(prior)) {
				ClientList::Instance()->SendCharacterMessage(
					request.leader_id, Chat::Red, "You must complete Jarzarrad's earlier missions before requesting this one.");
				return false;
			}
		}
	}

	// Both Flights tiers use the same public Undershore encounter lane.
	// World serializes creation before handling the next request.
	if (dodh_normal == 920244) {
		auto active = m_database->QueryDatabase(
			"SELECT COUNT(*) FROM shared_tasks WHERE task_id IN (920244,920261) AND completion_time IS NULL "
			"AND (expire_time IS NULL OR expire_time>NOW())");
		if (!active.Success() || active.RowCount() != 1 ||
			SharedTaskAdmission::Number(active.begin()[0]) != std::optional<uint64_t>(0)) {
			return false;
		}
	}

	// this attempts to follow live validation order

	// check if any party members are already in a shared task
	auto shared_task_members = FindCharactersInSharedTasks(request.character_ids);
	if (!shared_task_members.empty()) {
		// messages for every character already in a shared task
		for (const auto& it : shared_task_members) {
			if (it.character_id == request.leader_id) {
				ClientList::Instance()->SendCharacterMessageID(request.leader_id, Chat::Red, TaskStr::REQUEST_HAVE);
			}
			else if (request.group_type == SharedTaskRequestGroupType::Group) {
				ClientList::Instance()->SendCharacterMessageID(request.leader_id, Chat::Red, TaskStr::REQUEST_GROUP_HAS, {it.character_name});
			}
			else {
				ClientList::Instance()->SendCharacterMessageID(request.leader_id, Chat::Red, TaskStr::REQUEST_RAID_HAS, {it.character_name});
			}
		}

		return false;
	}

	const auto average = SharedTaskAdmission::ReadAveragePolicy(
		*m_content_database, task.id);
	if (!average.valid) {
		ClientList::Instance()->SendCharacterMessage(request.leader_id, Chat::Red,
			"Unable to verify shared task average-level policy. Please try again later.");
		return false;
	}
	if (average.minimum > 0) {
		const auto eligible = SharedTaskAdmission::CheckAverage(
			*m_database, average.minimum, request.character_ids);
		if (!eligible || !*eligible) {
			ClientList::Instance()->SendCharacterMessage(request.leader_id, Chat::Red,
				eligible ? "Your party's average level is too low for this task." :
				"Unable to verify your party's levels. Please try again later.");
			return false;
		}
	}

	// check if any party member's minimum level is too low (pre-2014 this was average level)
	if (task.min_level > 0 && request.lowest_level < task.min_level) {
		ClientList::Instance()->SendCharacterMessage(request.leader_id, Chat::Red, TaskStr::Get(TaskStr::LVL_TOO_LOW));
		return false;
	}

	// check if any party member's maximum level is too high (pre-2014 this was average level)
	if (task.max_level > 0 && request.highest_level > task.max_level) {
		ClientList::Instance()->SendCharacterMessage(request.leader_id, Chat::Red, TaskStr::Get(TaskStr::LVL_TOO_HIGH));
		return false;
	}

	// allow gm/dev bypass for minimum player count requirements
	auto requester = ClientList::Instance()->FindCLEByCharacterID(request.leader_id);
	bool is_gm     = (requester && requester->GetGM());

	if(SodRewardQuote::Shared(task_id)) {
		if(!sod_origin||!SodAdmission::Matches(*sod_origin,request.character_ids))return false;
		for(auto id:request.character_ids){auto* member=ClientList::Instance()->FindCLEByCharacterID(id);if(!member||!member->Server())return false;}
		if(request.lowest_level<65||request.highest_level-request.lowest_level>15)return false;
		if(!SodProgression::IsKithicorSharedTask(task_id)) {
			const auto avg=SharedTaskAdmission::CheckAverage(*m_database,75,request.character_ids);if(!avg||!*avg)return false;
		}
	}
	// check if party member count is below the minimum
	// EQS low-population fork: the proof-gated Underfoot missions (Tier 6/7, Tier 8
	// requests, Kill the Hatchlings and Fire) are solo-requestable even if a stale
	// world task cache still carries the stock 3-player minimum.
	if (!is_gm && task.min_players > 0 && (SodRewardQuote::Shared(task_id) ? sod_origin->player_count+sod_origin->merc_count : request.members.size()) < task.min_players &&
		!UnderfootProgression::IsProofMission(task_id)) {
		ClientList::Instance()->SendCharacterMessageID(request.leader_id, Chat::Red, TaskStr::MIN_PLAYERS);
		return false;
	}

	if (is_gm) {
		ClientList::Instance()->SendCharacterMessage(requester->CharID(), Chat::White, "Your GM flag allows you to bypass shared task minimum player requirements.");
	}

	// check if party member count is above the maximum
	// todo: live creates the shared task but truncates members if it exceeds max (sorted by leader and raid group numbers)
	if (task.max_players > 0 && (SodRewardQuote::Shared(task_id) ? sod_origin->player_count+sod_origin->merc_count : request.members.size()) > task.max_players) {
		ClientList::Instance()->SendCharacterMessageID(request.leader_id, Chat::Red, TaskStr::MAX_PLAYERS);
		return false;
	}

	// check if party level spread exceeds task's maximum
	if (task.level_spread > 0 && (request.highest_level - request.lowest_level) > task.level_spread) {
		ClientList::Instance()->SendCharacterMessageID(request.leader_id, Chat::Red, TaskStr::LVL_SPREAD_HIGH);
		return false;
	}

	// check if any party members have a replay or request timer for the task (limit 1, replay checked first)
	auto character_task_timers = GetCharacterTimers(request.character_ids, task);

	if (!character_task_timers.empty()) {
		auto timer_type = static_cast<TaskTimerType>(character_task_timers.front().timer_type);
		auto seconds    = character_task_timers.front().expire_time - std::time(nullptr);
		auto days       = fmt::format_int(seconds / 86400).str();
		auto hours      = fmt::format_int((seconds / 3600) % 24).str();
		auto mins       = fmt::format_int((seconds / 60) % 60).str();

		if (character_task_timers.front().character_id == request.leader_id) {
			if (timer_type == TaskTimerType::Replay) {
				ClientList::Instance()->SendCharacterMessageID(request.leader_id, Chat::Red, TaskStr::YOU_REPLAY_TIMER, {days, hours, mins});
			}
			else if (timer_type == TaskTimerType::Request) {
				ClientList::Instance()->SendCharacterMessage(request.leader_id, Chat::Red, fmt::format(
					TaskStr::Get(TaskStr::YOU_REQUEST_TIMER), days, hours, mins));
			}
		}
		else {
			auto it = std::find_if(request.members.begin(), request.members.end(),
				[&](const SharedTaskMember& member) {
					return member.character_id == character_task_timers.front().character_id;
				});

			if (it != request.members.end() && timer_type == TaskTimerType::Replay) {
				ClientList::Instance()->SendCharacterMessageID(request.leader_id, Chat::Red,
					TaskStr::PLAYER_REPLAY_TIMER, {it->character_name, days, hours, mins});
			}
			else if (it != request.members.end() && timer_type == TaskTimerType::Request) {
				ClientList::Instance()->SendCharacterMessage(request.leader_id, Chat::Red, fmt::format(
					TaskStr::Get(TaskStr::PLAYER_REQUEST_TIMER), it->character_name, days, hours, mins));
			}
		}

		return false;
	}

	return true;
}

bool SharedTaskManager::CanAddPlayer(SharedTask *s, uint32_t character_id, std::string player_name, bool accepted)
{
	if (!EnsureCompletionArchived(s)) {
		return false;
	}
	if (!s || !character_id) {
		return false;
	}
	if(SodRewardQuote::Shared(s->GetTaskData().id) && !SodProgression::IsKithicorSharedTask(s->GetTaskData().id)) {
		// FoS/Oceangreen/Rathe public mission scenes must still be at state 0
		// (not yet started/terminal) before a late native member can be added.
		auto state=m_database->QueryDatabase(fmt::format("SELECT state FROM sod_task_scene_runs WHERE shared_task_id={}",s->GetDbSharedTask().id));
		if(!state.Success()||state.RowCount()>1||(state.RowCount()==1&&SharedTaskAdmission::Number(state.begin()[0])!=std::optional<uint64_t>(0)))return false;
	}
	// SoD activation applies to every NEW membership add; earned completions and
	// existing members are never re-validated here. Fails closed while the
	// matching SodProgression rule is off.
	if (!SodProgression::MayStartOrJoinTask(*m_content_database, s->GetTaskData().id, true)) {
		return false;
	}
	if (!s->GetTaskData().repeatable) {
		const auto completed = SharedTaskAdmission::CompletedMember(*m_database,
			s->GetTaskData().id, {character_id});
		if (!completed || *completed) {
			SendLeaderMessage(s, Chat::Red, completed ?
				"That player has already completed this nonrepeatable task." :
				"Unable to verify shared task eligibility. Please try again later.");
			return false;
		}
	}
	if (s->GetTaskData().id == VergalidMission::End) {
		if (s->dynamic_zone_ids.size() != 1) return false;
		auto* dz = DynamicZone::FindDynamicZoneByID(s->dynamic_zone_ids.front());
		if (!dz || dz->GetType() != DynamicZoneType::Mission || dz->GetZoneID() != VergalidMission::Zone ||
			dz->GetZoneVersion() != 21 || dz->GetName() != VergalidMission::Name || dz->IsExpired()) return false;
		const auto locks = VergalidMission::ReadMemberLockouts(*m_database, {character_id});
		if (!locks) return false;
		const auto it = locks->find(character_id);
		if (it != locks->end() && !VergalidMission::Compatible(dz->GetLockouts(), it->second, dz->GetUUID()))
			return false;
	}

	// this attempts to follow live validation order

	bool allow_invite = true;

	// check if task is locked
	if (s->GetDbSharedTask().is_locked) {
		SendLeaderMessageID(s, Chat::Red, TaskStr::NOT_ALLOWING_PLAYERS);
		allow_invite = false;
	}

	// check if player is online and in cle (other checks require online)
	auto cle = ClientList::Instance()->FindCLEByCharacterID(character_id);
	if (!cle || !cle->Server()) {
		SendLeaderMessageID(s, Chat::Red, TaskStr::PLAYER_NOT_ONLINE, {player_name});
		SendLeaderMessageID(s, Chat::Red, TaskStr::COULD_NOT_BE_INVITED, {player_name});
		return false;
	}

	player_name = cle->name();

	// check if player is already in a shared task
	// todo: do a memory search instead of query here
	auto shared_task_members = SharedTaskMembersRepository::GetWhere(
		*m_database,
		fmt::format("character_id = {} LIMIT 1", character_id)
	);

	if (!shared_task_members.empty()) {
		auto shared_task_id = shared_task_members.front().shared_task_id;
		if (shared_task_id == s->GetDbSharedTask().id) {
			SendLeaderMessageID(s, Chat::Red, TaskStr::PLAYER_ALREADY_MEMBER, {player_name});
		}
		else {
			SendLeaderMessageID(s, Chat::Red, TaskStr::PLAYER_ALREADY_ASSIGNED, {player_name});
		}
		allow_invite = false;
	}

	// check if player has an outstanding invite
	for (const auto &invite : m_active_invitations) {
		if (invite.character_id == character_id) {
			if (invite.shared_task_id == s->GetDbSharedTask().id) {
				SendLeaderMessageID(s, Chat::Red, TaskStr::PLAYER_INVITED, {player_name});
			}
			else {
				SendLeaderMessageID(s, Chat::Red, TaskStr::PLAYER_INVITED_OTHER, {player_name});
			}
			allow_invite = false;
			break;
		}
	}

	// check if player has a replay or request timer lockout
	// todo: live allows characters with a request timer to be re-invited if they quit, but only until they zone? (investigate/edge case)
	auto task_timers = GetCharacterTimers({ character_id }, s->GetTaskData());

	if (!task_timers.empty()) {
		auto timer_type = static_cast<TaskTimerType>(task_timers.front().timer_type);
		auto seconds    = task_timers.front().expire_time - std::time(nullptr);
		auto days       = fmt::format_int(seconds / 86400).str();
		auto hours      = fmt::format_int((seconds / 3600) % 24).str();
		auto mins       = fmt::format_int((seconds / 60) % 60).str();

		if (timer_type == TaskTimerType::Replay) {
			SendLeaderMessageID(s, Chat::Red, TaskStr::CANT_ADD_PLAYER_REPLAY_TIMER, {player_name, days, hours, mins});
		}
		else {
			SendLeaderMessage(s, Chat::Red, fmt::format(
				TaskStr::Get(TaskStr::CANT_ADD_PLAYER_REQUEST_TIMER), player_name, days, hours, mins));
		}

		allow_invite = false;
	}

	// check if task has maximum players
	if (s->GetTaskData().max_players > 0 && s->GetMembers().size() >= s->GetTaskData().max_players) {
		auto max = fmt::format_int(s->GetTaskData().max_players).str();
		SendLeaderMessageID(s, Chat::Red, TaskStr::CANT_ADD_MAX_PLAYERS, {max});
		allow_invite = false;
	}

	// check if task would exceed max level spread
	// todo: cache low/high levels on SharedTask to avoid query for offline members (also usable by RemoveMember)
	if (s->GetTaskData().level_spread > 0) {
		auto characters = CharacterDataRepository::GetWhere(
			*m_database,
			fmt::format(
				"id IN (select character_id from shared_task_members where shared_task_id = {})",
				s->GetDbSharedTask().id
			)
		);

		auto lowest_level  = static_cast<uint32_t>(cle->level());
		auto highest_level = lowest_level;

		for (const auto &character : characters) {
			lowest_level  = std::min(lowest_level, character.level);
			highest_level = std::max(highest_level, character.level);
		}

		if ((highest_level - lowest_level) > s->GetTaskData().level_spread) {
			auto max_spread = fmt::format_int(s->GetTaskData().level_spread).str();
			SendLeaderMessageID(s, Chat::Red, TaskStr::CANT_ADD_LVL_SPREAD, {max_spread});
			allow_invite = false;
		}
	}

	const auto average = SharedTaskAdmission::ReadAveragePolicy(
		*m_content_database, s->GetTaskData().id);
	if (!average.valid) {
		SendLeaderMessage(s, Chat::Red, "Unable to verify shared task average-level policy.");
		return false;
	}
	if (average.minimum > 0 && !SodRewardQuote::Shared(s->GetTaskData().id)) {
		std::vector<uint32_t> member_ids;
		for (const auto &member : s->GetMembers()) {
			member_ids.push_back(member.character_id);
		}
		member_ids.push_back(character_id);
		const auto eligible = SharedTaskAdmission::CheckAverage(
			*m_database, average.minimum, member_ids);
		if (!eligible || !*eligible) {
			SendLeaderMessage(s, Chat::Red, eligible ?
				"That player would lower the party's average level below this task's requirement." :
				"Unable to verify the party's levels. Please try again later.");
			return false;
		}
	}

	// check if player is below minimum level of task (pre-2014 this was average level)
	if (s->GetTaskData().min_level > 0 && cle->level() < s->GetTaskData().min_level) {
		SendLeaderMessage(s, Chat::Red, TaskStr::Get(TaskStr::CANT_ADD_MIN_LEVEL));
		allow_invite = false;
	}

	// check if player is above maximum level of task (pre-2014 this was average level)
	if (s->GetTaskData().max_level > 0 && cle->level() > s->GetTaskData().max_level) {
		SendLeaderMessage(s, Chat::Red, TaskStr::Get(TaskStr::CANT_ADD_MAX_LEVEL));
		allow_invite = false;
	}

	if (!allow_invite) {
		if (!accepted) {
			SendLeaderMessageID(s, Chat::Red, TaskStr::COULD_NOT_BE_INVITED, {player_name});
		}
		else {
			SendLeaderMessageID(s, Chat::Red, TaskStr::COULD_NOT_JOIN, {player_name});
		}
	}

	return allow_invite;
}

std::optional<int64_t> SharedTaskManager::RecordSharedTaskCompletion(SharedTask *s, int64_t completion_time)
{
	// shared task
	auto& t  = s->GetDbSharedTask();

	SharedTaskCompletion::Header header{static_cast<uint64_t>(t.id), static_cast<uint32_t>(t.task_id),
		t.accepted_time, t.expire_time, completion_time};
	std::vector<SharedTaskCompletion::Member> members;
	for (const auto &m : s->GetMembers()) {
		members.push_back({m.character_id, m.is_leader});
	}
	std::vector<SharedTaskCompletion::Activity> activities;
	for (const auto &a : s->GetActivityState()) {
		activities.push_back({a.activity_id, a.done_count, a.updated_time, a.completed_time});
	}

	// Underfoot missions archive the native completion together with the World-side
	// physical attendance witness the next gate reads. The witness is rebuilt only
	// on the first committed completion; a replay rebuilds the ordinary archive
	// without inventing attendance.
	const auto *tier67_mission = UnderfootProgression::FindTier67(t.task_id);
	const auto *tier8_mission = UnderfootProgression::FindTier8Victory(t.task_id);
	const bool tier8 = tier8_mission && RuleB(Underfoot, EnableTier9Progression);
	const bool hatchlings = t.task_id == UnderfootProgression::KillTheHatchlings;
	if (hatchlings || tier8 || (tier67_mission && RuleB(Underfoot, EnableTier8Progression))) {
		const auto victory = hatchlings ? UnderfootProgression::HatchlingsVictory :
			tier8 ? *tier8_mission : UnderfootProgression::Victory{
			tier67_mission->task, tier67_mission->zone, tier67_mission->version, tier67_mission->title
		};
		auto prior = m_database->QueryDatabase(fmt::format(
			"SELECT COUNT(*) FROM completed_shared_tasks WHERE id={} AND task_id={} "
			"AND accepted_time <=> FROM_UNIXTIME({}) AND completion_time>0",
			t.id, t.task_id, t.accepted_time));
		if (!prior.Success() || prior.RowCount() != 1) {
			LogError("Unable to verify shared task [{}] completion archive", t.id);
			return std::nullopt;
		}
		if (SharedTaskAdmission::Number(prior.begin()[0]) == 1) {
			// Rebuild World's ordinary archive cache without reconstructing attendance
			// from the current location, including tasks won before this feature.
			const auto rebuilt = SharedTaskCompletion::Archive(*m_database, header, members, activities);
			if (!rebuilt) {
				LogError("Unable to rebuild shared task [{}] completion archive", t.id);
			}
			return rebuilt;
		}
		if (s->dynamic_zone_ids.size() != 1) {
			LogError("Unable to archive shared task [{}] without one mission dynamic zone", t.id);
			return std::nullopt;
		}
		const auto *dz = DynamicZone::FindDynamicZoneByID(s->dynamic_zone_ids.front());
		if (!dz || !dz->IsValid() || dz->IsExpired() || dz->GetType() != DynamicZoneType::Mission ||
			dz->GetZoneID() != victory.zone || dz->GetZoneVersion() != victory.version ||
			dz->GetName() != victory.title) {
			LogError("Unable to verify shared task [{}] mission dynamic zone", t.id);
			return std::nullopt;
		}
		const auto tier = hatchlings ? SharedTaskCompletion::UnderfootTier::Hatchlings :
			tier8 ? SharedTaskCompletion::UnderfootTier::Tier8 : SharedTaskCompletion::UnderfootTier::Tier67;
		SharedTaskCompletion::UnderfootAttendance attendance{dz->GetInstanceID(), {}, tier};
		for (const auto &member : members) {
			const auto *client = ClientList::Instance()->FindCLEByCharacterID(member.character_id);
			if (client && client->GetOnline() == CLE_Status::InZone && client->Server() &&
				client->Server()->GetZoneID() == victory.zone &&
				client->Server()->GetInstanceID() == attendance.instance_id &&
				dz->HasMember(member.character_id)) {
				attendance.characters.push_back(member.character_id);
			}
		}
		const auto archived = SharedTaskCompletion::Archive(*m_database, header, members, activities, &attendance);
		if (!archived) {
			LogError("Unable to archive shared task [{}] with Underfoot attendance", t.id);
		}
		return archived;
	}

	// Every other shared task (including SoD FoS/Oceangreen/Rathe) archives through
	// the single strict transaction, which also commits the terminal scene
	// receipt and the frozen reward-quote completion event.
	const auto archived = SharedTaskCompletion::Archive(*m_database, header, members, activities);
	if (!archived) {
		LogError("Unable to archive shared task [{}]", t.id);
	}
	return archived;
}

void SharedTaskManager::SendActivityUpdate(SharedTask *s, uint32_t activity_id, uint32_t done_count, bool ignore_quest_update)
{
	for (const auto &m : s->GetMembers()) {
		const bool fungal=FungalItemWire::Correlated(s->GetTaskData().id,activity_id);
		FungalItemWire::Trailer fungal_ack;
		if(fungal&&!FungalItemWorldSource::NativeStage::StampActualAck(s->GetDbSharedTask().id,activity_id,fungal_ack))return;
		const bool fire=s->GetTaskData().id==FireSharedActivityOrigin::Task;
		const bool sod=SodRewardQuote::Shared(s->GetTaskData().id);
		const uint64_t original_run=s->GetDbSharedTask().id;
		if(fire && !original_run) return;
		auto p = std::make_unique<ServerPacket>(ServerOP_SharedTaskUpdate,sizeof(ServerSharedTaskActivityUpdate_Struct)+
		 (fire?sizeof(FireSharedActivityOrigin::Trailer):0)+(fungal?sizeof(FungalItemWire::Trailer):0)+(sod?sizeof(SodSharedActivity::Trailer):0));
		auto d = reinterpret_cast<ServerSharedTaskActivityUpdate_Struct *>(p->pBuffer);
		d->source_character_id = m.character_id;
		d->task_id = s->GetTaskData().id;
		d->activity_id = activity_id;
		d->done_count = done_count;
		d->ignore_quest_update = ignore_quest_update;
		if(fire) FireSharedActivityOrigin::Write(p->pBuffer,original_run);
		if(sod)SodSharedActivity::Write(p->pBuffer,original_run);
		if(fungal)FungalItemWire::Write(p->pBuffer,sizeof(ServerSharedTaskActivityUpdate_Struct),fungal_ack);
		auto c = ClientList::Instance()->FindCLEByCharacterID(m.character_id);
		if (c && c->Server()) {
			c->Server()->SendPacket(p.get());
		}
	}
}

void SharedTaskManager::AddReplayTimers(SharedTask *s)
{
	if (s->GetTaskData().replay_timer_seconds > 0) {
		auto seconds     = s->GetTaskData().replay_timer_seconds;
		auto expire_time = std::time(nullptr) + seconds;

		std::vector<CharacterTaskTimersRepository::CharacterTaskTimers> task_timers;

		// on live past members of the shared task also receive lockouts (use member history)
		for (const auto &member_id : s->member_id_history) {
			auto timer = CharacterTaskTimersRepository::NewEntity();
			timer.character_id = member_id;
			timer.task_id      = s->GetTaskData().id;
			timer.timer_type   = static_cast<int>(TaskTimerType::Replay);
			timer.timer_group  = s->GetTaskData().replay_timer_group;
			timer.expire_time  = expire_time;

			task_timers.emplace_back(timer);

			ClientList::Instance()->SendCharacterMessage(
				member_id,
				Chat::Yellow,
				fmt::format(
					TaskStr::Get(TaskStr::RECEIVED_REPLAY_TIMER),
					s->GetTaskData().title,
					fmt::format_int(seconds / 86400).c_str(),       // days
					fmt::format_int((seconds / 3600) % 24).c_str(), // hours
					fmt::format_int((seconds / 60) % 60).c_str()    // minutes
				)
			);
		}

		if (!task_timers.empty()) {
			// replay timers replace any existing timer (even if it expires sooner)
			// this can occur if a player has a timer for being a past member of
			// a shared task but joined another before the first was completed
			CharacterTaskTimersRepository::DeleteWhere(*m_database, fmt::format(
				"(task_id = {} OR (timer_group > 0 AND timer_group = {})) AND timer_type = {} AND character_id IN ({})",
				s->GetTaskData().id,
				s->GetTaskData().replay_timer_group,
				static_cast<int>(TaskTimerType::Replay),
				Strings::Join(s->member_id_history, ",")
			));

			CharacterTaskTimersRepository::InsertMany(*m_database, task_timers);
		}
	}
}

// memory search
std::vector<SharedTaskMember> SharedTaskManager::FindCharactersInSharedTasks(const std::vector<uint32_t> &find_characters)
{
	std::vector<SharedTaskMember> characters = {};

	for (auto &s: m_shared_tasks) {
		// A completed shared task keeps its members in memory until it expires;
		// it must not block the character from requesting the next mission.
		if (s.GetDbSharedTask().completion_time > 0) {
			continue;
		}
		// loop through members
		for (auto &m: s.GetMembers()) {
			// compare members with requested characters
			for (auto &find_character_id: find_characters) {
				// found character, add to list
				if (find_character_id == m.character_id) {
					characters.emplace_back(m);
				}
			}
		}
	}

	return characters;
}

void SharedTaskManager::PurgeAllSharedTasks()
{
	for (auto &shared_task : m_shared_tasks) {
		RemoveAllMembersFromDynamicZones(&shared_task);
	}

	SharedTasksRepository::Truncate(*m_database);
	SharedTaskMembersRepository::Truncate(*m_database);
	SharedTaskActivityStateRepository::Truncate(*m_database);
	SharedTaskDynamicZonesRepository::Truncate(*m_database);
	CompletedSharedTasksRepository::Truncate(*m_database);
	CompletedSharedTaskMembersRepository::Truncate(*m_database);
	CompletedSharedTaskActivityStateRepository::Truncate(*m_database);

	LoadSharedTaskState();
}

void SharedTaskManager::RemoveAllMembersFromDynamicZones(SharedTask *s)
{
	for (const auto &dz_id : s->dynamic_zone_ids) {
		auto dz = DynamicZone::FindDynamicZoneByID(dz_id);
		if (dz) {
			dz->RemoveAllMembers();
		}
	}
}

void SharedTaskManager::ChooseNewLeader(SharedTask *s)
{
	// live doesn't prioritize choosing an online player here
	auto members = s->GetMembers();
	auto it      = std::find_if(
		members.begin(), members.end(),
		[&](const SharedTaskMember &member) {
			return !member.is_leader;
		}
	);

	if (it != members.end()) {
		MakeLeaderByPlayerName(s, it->character_name);
	}
}

const std::vector<SharedTask> &SharedTaskManager::GetSharedTasks() const
{
	return m_shared_tasks;
}

void SharedTaskManager::SetSharedTasks(const std::vector<SharedTask> &shared_tasks)
{
	m_archived_shared_tasks.clear();
	SharedTaskManager::m_shared_tasks = shared_tasks;
}

SharedTaskManager *SharedTaskManager::PurgeExpiredSharedTasks()
{
	std::vector<int64_t> delete_tasks;

	auto      now = std::time(nullptr);
	for (auto &s: m_shared_tasks) {
		if (s.GetDbSharedTask().expire_time > 0 && s.GetDbSharedTask().expire_time <= now) {
			LogTasksDetail("Deleting expired task [{}]", s.GetDbSharedTask().id);
			delete_tasks.push_back(s.GetDbSharedTask().id);
		}
	}

	for (int64_t shared_task_id : delete_tasks)
	{
		DeleteSharedTask(shared_task_id);
	}

	return this;
}

void SharedTaskManager::LockTask(SharedTask* s, bool lock)
{
	bool is_locked = (s->GetDbSharedTask().is_locked != 0);
	if (is_locked != lock)
	{
		auto db_task = s->GetDbSharedTask();
		db_task.is_locked = lock;
		SharedTasksRepository::UpdateOne(*m_database, db_task);
		s->SetDbSharedTask(db_task);

		if (lock)
		{
			SendLeaderMessageID(s, Chat::Yellow, TaskStr::TASK_LOCKED);
		}
	}
}

bool SharedTaskManager::HandleCompletedActivities(SharedTask* s)
{
	auto states = s->GetActivityState();

	// activity state holds both source data and current state
	auto res = Tasks::GetActiveElements(states, states, states.size());

	// completion locks are silent
	auto it = std::find(res.active.begin(), res.active.end(), s->GetTaskData().lock_activity_id);
	if (!res.is_task_complete && it != res.active.end())
	{
		LockTask(s, true);
	}

	return res.is_task_complete;
}

bool SharedTaskManager::HandleCompletedTask(SharedTask *s)
{
	auto db_task = s->GetDbSharedTask();
	if (m_archived_shared_tasks.count(db_task.id)) {
		return true;
	}
	const bool first_completion = db_task.completion_time <= 0;
	const auto completed = RecordSharedTaskCompletion(s,
		first_completion ? std::time(nullptr) : db_task.completion_time);
	if (!completed) {
		LogError("Unable to archive shared task [{}]; retaining run and members for retry", db_task.id);
		return false;
	}
	db_task.completion_time = *completed;
	db_task.is_locked = true;
	s->SetDbSharedTask(db_task);
	m_archived_shared_tasks.insert(db_task.id);
	if (first_completion) {
		AddReplayTimers(s);
	}
	return true;
}

bool SharedTaskManager::EnsureCompletionArchived(SharedTask *s)
{
	return s && ((s->GetDbSharedTask().completion_time <= 0 && !HandleCompletedActivities(s)) || HandleCompletedTask(s));
}

void SharedTaskManager::StartTerminateTimer(SharedTask* s)
{
	s->terminate_timer.Start(RuleI(TaskSystem, SharedTasksTerminateTimerMS));
	SendMembersMessageID(s, Chat::Red, TaskStr::REQS_TWO_MIN);
}

void SharedTaskManager::Process()
{
	if (!m_process_timer.Check())
	{
		return;
	}

	ProcessOriginalTransforms();
	ProcessOriginalMessageAdmissions();
	// Replay durable receipts for authored Longshadow and Bellfast missions.
	// Keep replay outside the active-run loop because completion can archive.
	const bool receipt_mission_active = std::any_of(m_shared_tasks.begin(), m_shared_tasks.end(), [](const auto& task) {
		return DodhLongshadowTravel::Find(task.GetTaskData().id) != nullptr;
	});
	if (receipt_mission_active) {
		const auto replay = [&](const auto& record, bool trade) {
			if (trade && DodhLongshadowOutbox::MarkObserved(*m_database, record)) return;
			auto* task = FindSharedTaskByTaskIdAndCharacterId(record.task, record.character);
			if (!task || uint64_t(task->GetDbSharedTask().id) != record.run ||
				!(trade ? DodhLongshadowOutbox::Permits(*m_database, record)
				        : DodhLongshadowOutbox::PermitsSource(*m_database, record))) return;
			const auto& states = task->m_shared_task_activity_state;
			const auto state = std::find_if(states.begin(), states.end(), [&](const auto& a) {
				return a.activity_id == record.activity;
			});
			if (state != states.end() && state->done_count == 1 &&
				state->activity_state == ActivityState::ActivityCompleted &&
				!HandleCompletedActivities(task)) {
				SaveSharedTaskActivityState(record.run, states);
			} else {
				SharedTaskActivityUpdate(record.character, record.task, record.activity, 1, false);
			}
			if (trade) DodhLongshadowOutbox::MarkObserved(*m_database, record);
		};
		for (const auto& record : DodhLongshadowOutbox::ReadPending(*m_database)) replay(record, true);
		for (const auto& record : DodhLongshadowOutbox::ReadPendingSources(*m_database)) replay(record, false);
	}
	std::vector<int64_t> delete_tasks;
	for (auto& shared_task : m_shared_tasks)
	{
		bool original_pending=false;
		if(shared_task.GetTaskData().id==920197)try{original_pending=SodOriginalTransform::RunPending(*m_database,shared_task.GetDbSharedTask().id);}catch(...){original_pending=true;}
		const bool needs_archive = !original_pending && !m_archived_shared_tasks.count(shared_task.GetDbSharedTask().id) &&
			(shared_task.GetDbSharedTask().completion_time > 0 || HandleCompletedActivities(&shared_task));
		if (needs_archive) {
			if (!HandleCompletedTask(&shared_task)) {
				continue;
			}
			// Native retry only; suppress custom EVENT_TASK_UPDATE replay. Native
			// activity/task completion and reward occurrence guards still run.
			for (const auto &a : shared_task.GetActivityState()) {
				if (a.completed_time > 0) {
					SendActivityUpdate(&shared_task, a.activity_id, a.done_count, true);
				}
			}
		}
		if (shared_task.GetMembers().empty() || shared_task.terminate_timer.Check() || shared_task.IsExpired())
		{
			Terminate(shared_task, false, false);

			// avoid erasing from m_shared_tasks while iterating it
			delete_tasks.push_back(shared_task.GetDbSharedTask().id);
		}
	}

	for (int64_t shared_task_id : delete_tasks)
	{
		DeleteSharedTask(shared_task_id);
	}
}

#include "fungal_item_world_source_impl.inc"

#include "sod_original_transform_world.inc"
