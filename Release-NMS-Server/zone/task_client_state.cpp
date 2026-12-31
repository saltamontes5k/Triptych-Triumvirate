#include "../common/global_define.h"
#include "../common/misc_functions.h"
#include "../common/repositories/character_activities_repository.h"
#include "../common/repositories/character_task_timers_repository.h"
#include "../common/repositories/character_tasks_repository.h"
#include "../common/repositories/completed_tasks_repository.h"
#include "../common/rulesys.h"
#include "client.h"
#include "queryserv.h"
#include "quest_parser_collection.h"
#include "task_client_state.h"
#include "zonedb.h"
#include "../common/shared_tasks.h"
#include "../common/dodh_bellfast_admission.h"
#include "../common/dodh_longshadow_admission.h"
#include "../common/dodh_longshadow_travel.h"
#include "../common/kithicor_mission.h"
#include "../common/sod_content_bindings.h"
#include "../common/sod_reward_quote.h"
#include "../common/sod_shared_activity.h"
#include "../common/task_reward_progression.h"
#include "../common/task_spell_rewards.h"
#include "../common/shared_core/dodh_longshadow_sources.h"
#include "dodh_longshadow_source.h"
#include "kithicor_poison_trade.h"
#include "sod_progression.h"
#include "sod_admission.h"
#include "sod_message_admission.h"
#include "../common/underfoot_progression.h"
#include "worldserver.h"
#include "dynamic_zone.h"
#include "string_ids.h"
#include "../common/events/player_event_logs.h"
#include "fire_shared_transform_use.h"
#include "fire_personal_successor_dispatch.h"
#include "fire_original_final_hail_frame.h"
#include "fire_original_construct_producer.h"
#include "fire_initial_admission.h"
#include "fire_native_item_custody.h"
#include "fire_shared_successor_native.h"
#include "../common/fire_shared_activity_origin.h"
#include "task_shared_reward_identity.h"
#include "../common/fungal_item_operation_wire.h"
#include "fungal_item_operation_source.h"

#include <cstdlib>
#include <cstring>
#include <limits>

#define EBON_CRYSTAL 40902
#define RADIANT_CRYSTAL 40903

extern WorldServer worldserver;
extern QueryServ   *QServ;

namespace {

// One synchronous native AssignTask call only. No client-owned pointer is
// dereferenced after TASK_ACCEPTED, and no state survives this dispatch frame.
enum class FirePersonalAdmissionOrigin { OriginalRewardSuccessor,ActualInitialProve };
struct FirePersonalAcceptanceFrame {
	Client* expected_client;
	FirePersonalOccurrenceSource::Handoff* original_handoff;
	uint32_t expected_character_id;
	uint32_t expected_task_id;
	int expected_giver_entity_id;
	uint64_t native_reserved_occurrence_id = 0;
	uint32_t native_reward_accepted_time = 0;
	bool acceptance_entered = false;
	bool completion_observed = false;
	bool recorded_before_callbacks = false;
	FirePersonalAdmissionOrigin origin=FirePersonalAdmissionOrigin::OriginalRewardSuccessor;
};

// This is a stack-scope pointer, not a retry/character/task registry.
thread_local FirePersonalAcceptanceFrame* fire_personal_acceptance_frame = nullptr;

class FirePersonalAcceptanceScope {
public:
	explicit FirePersonalAcceptanceScope(FirePersonalAcceptanceFrame& frame)
		: previous_(fire_personal_acceptance_frame)
	{
		fire_personal_acceptance_frame = &frame;
	}

	~FirePersonalAcceptanceScope()
	{
		// Do not touch Client, ClientTaskState, NPC or the handoff after callbacks.
		fire_personal_acceptance_frame = previous_;
	}

	FirePersonalAcceptanceScope(const FirePersonalAcceptanceScope&) = delete;
	FirePersonalAcceptanceScope& operator=(const FirePersonalAcceptanceScope&) = delete;

private:
	FirePersonalAcceptanceFrame* previous_;
};

FirePersonalAcceptanceFrame* ClaimFirePersonalAcceptance(
	Client* client,
	int task_id,
	int giver_entity_id
)
{
	auto* frame = fire_personal_acceptance_frame;
	if (!frame || frame->acceptance_entered || frame->expected_client != client ||
		frame->expected_task_id != static_cast<uint32_t>(task_id) ||
		frame->expected_giver_entity_id != giver_entity_id ||
		frame->expected_character_id != client->CharacterID()) {
		return nullptr;
	}
	// Only the actual direct acceptance invocation can own this receipt. A
	// re-entrant acceptance, even for the same task, cannot replace it.
	frame->acceptance_entered = true;
	return frame;
}

void RecordFirePersonalAcceptanceBeforeCallbacks(
	FirePersonalAcceptanceFrame* frame,
	Client* client,
	TaskType actual_type,
	const ClientTaskInformation& active_slot,
	bool actual_save_result
)
{
	if (!frame || frame->completion_observed) {
		return;
	}
	// Seal before the persisted-state read or any mutable task callbacks.
	frame->completion_observed = true;
	if (frame->expected_client != client || actual_type != TaskType::Quest ||
		active_slot.task_id != static_cast<int>(frame->expected_task_id) ||
		client->CharacterID() != frame->expected_character_id ||
		!frame->native_reserved_occurrence_id ||
		active_slot.accepted_time <= 0 ||
		static_cast<uint32_t>(active_slot.accepted_time) != frame->native_reward_accepted_time) {
		return;
	}

	const bool initial=frame->origin==FirePersonalAdmissionOrigin::ActualInitialProve;
	if((initial && (frame->expected_task_id!=920167 || frame->original_handoff)) ||
		(!initial && !frame->original_handoff)) return;
	const auto binding = FirePersonalOccurrenceSource::BindAccepted(
		database, client->CharacterID(), actual_type, active_slot,
		frame->native_reserved_occurrence_id, actual_save_result
	);
	if (binding) {
		// Initial origin has no preceding reward/handoff. Only this actual
		// successful native reservation+save+initial stage Bind can qualify it.
		frame->recorded_before_callbacks = initial ||
			FirePersonalOccurrenceSource::RecordActualPersonalAcceptance(
				*frame->original_handoff, *binding
			);
		if (frame->recorded_before_callbacks) {
			FirePersonalOccurrenceSource::NativeItemCustody::Accepted(*client, *binding);
		}
	}
}

} // namespace

namespace FirePersonalOccurrenceSource {

PersonalDispatchResult DispatchActualOriginalPersonalSuccessorOnce(
	Handoff& original_handoff,
	const Binding& actual_original_finish,
	Client& actual_client,
	NPC& actual_gotonur,
	uint32_t actual_zone,
	uint32_t actual_instance,
	uint32_t owner_selected_original_spawn
)
{
	// Nested private dispatches are held before consuming another R2 handoff.
	if (fire_personal_acceptance_frame ||
		(actual_original_finish.task_id != 920167 && actual_original_finish.task_id != 920168) ||
		actual_client.CharacterID() != actual_original_finish.character_id ||
		actual_zone != 490 || actual_instance != 0 || actual_gotonur.GetNPCTypeID() != 490061 ||
		!actual_gotonur.GetID() || !owner_selected_original_spawn ||
		actual_gotonur.GetSpawnPointID() != owner_selected_original_spawn) {
		return PersonalDispatchResult::Hold;
	}
	const uint32_t expected_next = NextTask(actual_original_finish.task_id);
	const auto* next = TaskManager::Instance()->GetTaskData(expected_next);
	if (!next || next->type != TaskType::Quest) {
		return PersonalDispatchResult::Hold;
	}
	const auto intent = TakeOriginalHandoffOnce(original_handoff);
	if (!intent || intent->next_type != TaskType::Quest || intent->next_task != expected_next ||
		!intent->pending_reward_id ||
		intent->finished.character_id != actual_original_finish.character_id ||
		intent->finished.task_id != actual_original_finish.task_id ||
		intent->finished.occurrence_id != actual_original_finish.occurrence_id ||
		intent->finished.slot != actual_original_finish.slot ||
		intent->finished.accepted_time != actual_original_finish.accepted_time) {
		return PersonalDispatchResult::Hold;
	}

	FirePersonalAcceptanceFrame frame{
		&actual_client, &original_handoff, intent->finished.character_id,
		intent->next_task, actual_gotonur.GetID()
	};
	FirePersonalAcceptanceScope scope(frame);
	actual_client.AssignTask(static_cast<int>(expected_next), frame.expected_giver_entity_id, true);
	// Read only our stack result. The callbacks may have destroyed/replaced
	// client-owned state, and neither its slot nor its mapping is queried here.
	return frame.recorded_before_callbacks
		? PersonalDispatchResult::AcceptedBeforeCallbacks
		: PersonalDispatchResult::SubmittedNotAccepted;
}

InitialAdmissionResult InitialAdmissionNative::Request(Client& client,NPC& giver,
 uint32_t actual_zone,uint32_t actual_instance,uint32_t selected_original_giver_spawn) {
 // Keyword "prove" is sourced; full original admission/catalog selection is
 // still an owner hold. No caller can turn this into a successful Boolean proof.
 constexpr bool original_initial_admission_selected=true; // selected LOCAL source policy; no serving authorization
 if(!original_initial_admission_selected || fire_personal_acceptance_frame ||
  actual_zone!=490 || actual_instance!=0 || !selected_original_giver_spawn ||
  !client.CharacterID() || client.GetTarget()!=&giver || !giver.GetID() ||
  giver.GetNPCTypeID()!=490061 || giver.GetSpawnPointID()!=selected_original_giver_spawn)
  return InitialAdmissionResult::Hold;
 const auto* task=TaskManager::Instance()->GetTaskData(920167);
 if(!task || task->type!=TaskType::Quest || task->reward_method!=METHODSELECT ||
  !task->has_reward_selection || task->min_level!=85 || task->max_level!=0 ||
  !task->repeatable || task->replay_timer_seconds!=21600 || task->request_timer_seconds!=0)
  return InitialAdmissionResult::Hold;
 FirePersonalAcceptanceFrame frame{&client,nullptr,client.CharacterID(),920167,giver.GetID()};
 frame.origin=FirePersonalAdmissionOrigin::ActualInitialProve;
 FirePersonalAcceptanceScope scope(frame);
 // Native level, capacity, active-task, repeatability and replay/request timer
 // admission remain authoritative. No custom task slot or occurrence is minted.
 client.AssignTask(920167,frame.expected_giver_entity_id,true);
 // Only stack receipt after TASK_ACCEPTED; no Client/NPC/slot access.
 return frame.recorded_before_callbacks ? InitialAdmissionResult::AcceptedBeforeCallbacks :
  InitialAdmissionResult::SubmittedNotAccepted;
}

} // namespace FirePersonalOccurrenceSource

namespace
{

enum class TaskRewardSelectionStatus : uint32_t {
	Pending   = 0,
	Delivered = 1,
	Retryable = 2,
	Ambiguous = 3
};

struct PersistedTaskRewardSelection {
	uint32_t                  pending_reward_id = 0;
	uint32_t                  task_id = 0;
	uint32_t                  accepted_time = 0;
	uint64_t                  source_instance_id = 0;
	uint32_t                  reward_set_id = 0;
	uint32_t                  selected_option_id = 0;
	TaskRewardSelectionStatus status = TaskRewardSelectionStatus::Pending;
	std::optional<uint32_t> progression_count;
	std::optional<bool> hide_known_spells = false;
};

uint64_t ParseTaskRewardUInt64(const char *value)
{
	return value ? std::strtoull(value, nullptr, 10) : 0;
}

uint32_t ParseTaskRewardUInt32(const char *value)
{
	const auto parsed = ParseTaskRewardUInt64(value);
	return parsed <= std::numeric_limits<uint32_t>::max()
		? static_cast<uint32_t>(parsed)
		: 0;
}

PersistedTaskRewardSelection ParseTaskRewardSelection(
	MySQLRequestRow &row
)
{
	PersistedTaskRewardSelection selection;
	selection.pending_reward_id = ParseTaskRewardUInt32(row[0]);
	selection.task_id = ParseTaskRewardUInt32(row[1]);
	selection.accepted_time = ParseTaskRewardUInt32(row[2]);
	selection.source_instance_id = ParseTaskRewardUInt64(row[3]);
	selection.reward_set_id = ParseTaskRewardUInt32(row[4]);
	selection.selected_option_id = ParseTaskRewardUInt32(row[5]);
	selection.status = static_cast<TaskRewardSelectionStatus>(
		ParseTaskRewardUInt32(row[6])
	);
	if (row[7]) {
		selection.progression_count = ParseTaskRewardUInt32(row[7]);
	}
	selection.hide_known_spells = row[8] && (std::string(row[8]) == "0" || std::string(row[8]) == "1")
		? std::optional<bool>(std::string(row[8]) == "1") : std::nullopt;
	return selection;
}

std::optional<uint64_t> ReserveTaskRewardInstance(
	uint32_t character_id,
	uint32_t task_id,
	uint32_t accepted_time
)
{
	auto reserved = database.QueryDatabase(fmt::format(
		"REPLACE INTO character_task_reward_instances "
		"(character_id, task_id, accepted_time) VALUES ({}, {}, {})",
		character_id,
		task_id,
		accepted_time
	));
	if (!reserved.Success()) {
		return std::nullopt;
	}

	const auto occurrence_id = reserved.LastInsertedID();
	return occurrence_id ? std::optional<uint64_t>(occurrence_id) : std::nullopt;
}

std::optional<uint64_t> EnsureTaskRewardInstance(
	uint32_t character_id,
	uint32_t task_id,
	uint32_t accepted_time,
	bool reuse_mismatched_time = false
)
{
	auto existing = database.QueryDatabase(fmt::format(
		"SELECT occurrence_id, accepted_time "
		"FROM character_task_reward_instances "
		"WHERE character_id = {} AND task_id = {} LIMIT 1",
		character_id,
		task_id
	));
	if (!existing.Success() || existing.RowCount() > 1) {
		return std::nullopt;
	}
	if (existing.RowCount() == 1) {
		auto row = existing.begin();
		const auto occurrence_id = ParseTaskRewardUInt64(row[0]);
		const auto persisted_accepted_time = ParseTaskRewardUInt32(row[1]);
		if (occurrence_id && persisted_accepted_time != accepted_time) {
			if (!reuse_mismatched_time) {
				return ReserveTaskRewardInstance(
					character_id,
					task_id,
					accepted_time
				);
			}
			// Shared-task world coordination can normalize the acceptance time
			// after the reservation is created. Keep the occurrence identity
			// stable and update only its diagnostic timestamp.
			database.QueryDatabase(fmt::format(
				"UPDATE character_task_reward_instances "
				"SET accepted_time = {} WHERE occurrence_id = {} "
				"AND character_id = {}",
				accepted_time,
				occurrence_id,
				character_id
			));
		}
		return occurrence_id
			? std::optional<uint64_t>(occurrence_id)
			: std::nullopt;
	}

	// Active tasks accepted before this migration have no reservation. Create
	// one lazily at completion without changing their gameplay timestamp.
	return ReserveTaskRewardInstance(character_id, task_id, accepted_time);
}

bool RewardSelectionsMatch(
	const RewardSelectionReward &left,
	const RewardSelectionReward &right
)
{
	return
		left.entry_id == right.entry_id &&
		left.type == right.type &&
		left.data_id == right.data_id &&
		left.amount == right.amount &&
		left.description == right.description;
}

std::optional<RewardSelectionSet> FilterSpellRewards(
	const RewardSelectionSet &set, Client *client,
	std::optional<bool> hide_known, uint32_t locked_option_id)
{
	return EQ::SpellTask::Filter(set, hide_known, client->GetClassesBits(), locked_option_id,
		[client](uint32_t item_id) {
			const auto item = database.GetItem(item_id);
			if (!item) return EQ::SpellTask::Learning::Invalid;
			const auto spell = item->Scroll.Effect;
			if (spell <= 0) return EQ::SpellTask::Learning::NotSpell;
			if (!IsValidSpell(spell)) return EQ::SpellTask::Learning::Invalid;
			return client->HasSpellScribed(spell) || client->HasDisciplineLearned(spell)
				? EQ::SpellTask::Learning::Known : EQ::SpellTask::Learning::Unknown;
		});
}

std::vector<RewardSelectionReward> ResolveTaskRewards(
	const RewardSelectionSet &reward_set,
	uint32_t selected_option_id,
	uint32_t character_classes
)
{
	auto eligible_reward_set = reward_set;
	std::erase_if(eligible_reward_set.options, [character_classes](const auto &option) {
		return !EQ::RewardSelection::OptionEligibleForClass(option, character_classes);
	});
	if (!EQ::RewardSelection::ValidCanonicalSelection(eligible_reward_set, selected_option_id)) {
		return {};
	}

	const RewardSelectionOption *selected_option = nullptr;
	std::vector<RewardSelectionReward> rewards;
	for (const auto &option : eligible_reward_set.options) {
		if (option.common_to_all) {
			rewards.insert(
				rewards.end(),
				option.rewards.begin(),
				option.rewards.end()
			);
		}
		else if (option.option_id == selected_option_id) {
			selected_option = &option;
		}
	}

	if (selected_option) {
		rewards.insert(
			rewards.end(),
			selected_option->rewards.begin(),
			selected_option->rewards.end()
		);
	}
	return rewards;
}

std::optional<RewardSelectionSession> BuildTaskRewardSelectionSession(
	const RewardSelectionSet &reward_set,
	uint32_t task_id,
	uint64_t source_instance_id,
	uint32_t pending_reward_id,
	RewardSelectionChannel channel,
	uint32_t character_classes,
	uint32_t selected_option_id = 0
)
{
	if (!task_id || !pending_reward_id) {
		return std::nullopt;
	}

	auto eligible_reward_set = reward_set;
	std::erase_if(eligible_reward_set.options, [character_classes](const auto &option) {
		return !EQ::RewardSelection::OptionEligibleForClass(option, character_classes);
	});
	RewardSelectionSession session;
	session.source.source = RewardSelectionSource::Task;
	session.source.source_id = task_id;
	session.source.source_instance_id = source_instance_id;
	session.channel = channel;
	session.pending_reward_id = pending_reward_id;
	session.reward_set.reward_set_id = reward_set.reward_set_id;
	session.reward_set.title = reward_set.title;

	bool found_selected_option = selected_option_id == 0 ||
		(selected_option_id == EQ::RewardSelection::CommonOnlySelection &&
		 EQ::RewardSelection::IsCommonOnly(eligible_reward_set));
	for (const auto &option : eligible_reward_set.options) {
		if (
			selected_option_id &&
			!option.common_to_all &&
			option.option_id != selected_option_id
		) {
			continue;
		}
		if (!option.common_to_all && option.option_id == selected_option_id) {
			found_selected_option = true;
		}
		session.reward_set.options.push_back(option);
	}

	if (!found_selected_option || session.reward_set.options.empty()) {
		return std::nullopt;
	}
	return session;
}

ResolvedRewardSelectionClaim CommonTaskRewardClaim(
	const RewardSelectionSession &session, uint32_t character_classes)
{
	ResolvedRewardSelectionClaim claim;
	claim.session = session;
	claim.selected_option_id = EQ::RewardSelection::CommonOnlySelection;
	claim.selected_wire_option_id = EQ::RewardSelection::CommonOnlySelection;
	claim.rewards = ResolveTaskRewards(
		session.reward_set, claim.selected_option_id, character_classes);
	return claim;
}

} // namespace

ClientTaskState::ClientTaskState()
{
	m_active_task_count          = 0;
	m_last_completed_task_loaded = 0;

	for (int i = 0; i < MAXACTIVEQUESTS; i++) {
		m_active_quests[i].slot    = i;
		m_active_quests[i].task_id = TASKSLOTEMPTY;
	}

	m_active_task = {};
	m_active_task.slot    = 0;
	m_active_task.task_id = TASKSLOTEMPTY;

	m_active_shared_task = {};
	m_active_shared_task.slot    = 0;
	m_active_shared_task.task_id = TASKSLOTEMPTY;
}

ClientTaskState::~ClientTaskState()
{
}

void ClientTaskState::SendTaskHistory(Client *client, int task_index)
{

	LogTasks("Task history requested for completed task index [{}]", task_index);

	// We only sent the most recent 50 completed tasks, so we need to offset the Index the client sent to us.

	int adjusted_task_index = task_index;
	if (m_completed_tasks.size() > 50) {
		adjusted_task_index += (m_completed_tasks.size() - 50);
	}

	if ((adjusted_task_index < 0) || (adjusted_task_index >= (int) m_completed_tasks.size())) {
		return;
	}

	int task_id = m_completed_tasks[adjusted_task_index].task_id;
	if (task_id < 0) {
		return;
	}

	const auto task_data = TaskManager::Instance()->GetTaskData(task_id);
	if (!task_data) {
		return;
	}

	TaskHistoryReplyHeader_Struct *task_history_reply;
	TaskHistoryReplyData1_Struct  *task_history_reply_data_1;
	TaskHistoryReplyData2_Struct  *task_history_reply_data_2;

	char *reply;

	int completed_activity_count = 0;
	int packet_length            = sizeof(TaskHistoryReplyHeader_Struct);

	for (int i = 0; i < task_data->activity_count; i++) {
		if (m_completed_tasks[adjusted_task_index].activity_done[i]) {
			completed_activity_count++;
			packet_length = packet_length + sizeof(TaskHistoryReplyData1_Struct) +
							task_data->activity_information[i].target_name.size() + 1 +
							task_data->activity_information[i].item_list.size() + 1 +
							sizeof(TaskHistoryReplyData2_Struct) +
							task_data->activity_information[i].description_override.size() + 1;
		}
	}

	auto outapp = new EQApplicationPacket(OP_TaskHistoryReply, packet_length);

	task_history_reply = (TaskHistoryReplyHeader_Struct *) outapp->pBuffer;

	// We use the TaskIndex the client sent in the request
	task_history_reply->TaskID        = task_index;
	task_history_reply->ActivityCount = completed_activity_count;

	reply = (char *) task_history_reply + sizeof(TaskHistoryReplyHeader_Struct);

	for (int i = 0; i < task_data->activity_count; i++) {
		if (m_completed_tasks[adjusted_task_index].activity_done[i]) {
			task_history_reply_data_1 = (TaskHistoryReplyData1_Struct *) reply;
			task_history_reply_data_1->ActivityType = static_cast<uint32_t>(task_data->activity_information[i].activity_type);
			reply = (char *) task_history_reply_data_1 + sizeof(TaskHistoryReplyData1_Struct);
			VARSTRUCT_ENCODE_STRING(reply, task_data->activity_information[i].target_name.c_str());
			VARSTRUCT_ENCODE_STRING(reply, task_data->activity_information[i].item_list.c_str());
			task_history_reply_data_2 = (TaskHistoryReplyData2_Struct *) reply;
			task_history_reply_data_2->GoalCount = task_data->activity_information[i].goal_count;
			task_history_reply_data_2->unknown04 = 0xffffffff;
			task_history_reply_data_2->unknown08 = 0xffffffff;
			task_history_reply_data_2->ZoneID    = task_data->activity_information[i].zone_ids.empty() ? 0
				: task_data->activity_information[i].zone_ids.front();
			task_history_reply_data_2->unknown16 = 0x00000000;
			reply = (char *) task_history_reply_data_2 + sizeof(TaskHistoryReplyData2_Struct);
			VARSTRUCT_ENCODE_STRING(reply, task_data->activity_information[i].description_override.c_str());
		}
	}

	client->QueuePacket(outapp);
	safe_delete(outapp);
}

void ClientTaskState::EnableTask(int character_id, int task_count, int *task_list)
{
	// Check if the Task is already enabled for this client
	std::vector<int> tasks_enabled;

	for (int i = 0; i < task_count; i++) {
		auto iterator = m_enabled_tasks.begin();
		bool add_task = true;

		while (iterator != m_enabled_tasks.end()) {
			// If this task is already enabled, stop looking
			if ((*iterator) == task_list[i]) {
				add_task = false;
				break;
			}
			// Our list of enabled tasks is sorted, so we can quit if we find a taskid higher than
			// the one we are looking for.
			if ((*iterator) > task_list[i]) {
				break;
			}
			++iterator;
		}

		if (add_task) {
			m_enabled_tasks.insert(iterator, task_list[i]);
			// Make a note of the task we enabled, for later SQL generation
			tasks_enabled.push_back(task_list[i]);
		}
	}

	LogTasksDetail("New enabled task list");
	for (int enabled_task : m_enabled_tasks) {
		LogTasksDetail("enabled [{}] character_id [{}]", enabled_task, character_id);
	}

	if (tasks_enabled.empty()) {
		return;
	}

	std::stringstream query_stream;
	query_stream << "REPLACE INTO character_enabledtasks (charid, taskid) VALUES ";
	for (unsigned int i = 0; i < tasks_enabled.size(); i++) {
		query_stream << (i ? ", " : "") << StringFormat("(%i, %i)", character_id, tasks_enabled[i]);
	}

	database.QueryDatabase(query_stream.str());
}

void ClientTaskState::DisableTask(int character_id, int task_count, int *task_list)
{

	// Check if the Task is enabled for this client
	std::vector<int> tasks_disabled;

	for (int task_id = 0; task_id < task_count; task_id++) {
		auto iterator   = m_enabled_tasks.begin();
		bool removeTask = false;

		while (iterator != m_enabled_tasks.end()) {
			if ((*iterator) == task_list[task_id]) {
				removeTask = true;
				break;
			}

			if ((*iterator) > task_list[task_id]) {
				break;
			}

			++iterator;
		}

		if (removeTask) {
			m_enabled_tasks.erase(iterator);
			tasks_disabled.push_back(task_list[task_id]);
		}
	}

	LogTasks("New enabled task list ");
	for (int enabled_task : m_enabled_tasks) {
		LogTasks("enabled_tasks [{}]", enabled_task);
	}

	if (tasks_disabled.empty()) {
		return;
	}

	std::stringstream queryStream;
	queryStream << StringFormat("DELETE FROM character_enabledtasks WHERE charid = %i AND (", character_id);

	for (unsigned int i = 0; i < tasks_disabled.size(); i++)
		queryStream
			<< (i ? StringFormat("taskid = %i ", tasks_disabled[i]) : StringFormat(
				"OR taskid = %i ",
				tasks_disabled[i]
			));

	queryStream << ")";

	database.QueryDatabase(queryStream.str());
}

bool ClientTaskState::IsTaskEnabled(int task_id)
{
	std::vector<int>::iterator iterator;

	iterator = m_enabled_tasks.begin();

	while (iterator != m_enabled_tasks.end()) {
		if ((*iterator) == task_id) { return true; }
		if ((*iterator) > task_id) { break; }
		++iterator;
	}

	return false;
}

int ClientTaskState::EnabledTaskCount(int task_set_id)
{

	// Return the number of tasks in TaskSet that this character is enabled for.

	unsigned int enabled_task_index = 0;
	unsigned int task_set_index     = 0;
	int          enabled_task_count = 0;

	if ((task_set_id <= 0) || (task_set_id >= MAXTASKSETS)) { return -1; }

	while ((enabled_task_index < m_enabled_tasks.size()) &&
		   (task_set_index < TaskManager::Instance()->m_task_sets[task_set_id].size())) {

		if (m_enabled_tasks[enabled_task_index] == TaskManager::Instance()->m_task_sets[task_set_id][task_set_index]) {
			enabled_task_count++;
			enabled_task_index++;
			task_set_index++;
			continue;
		}

		if (m_enabled_tasks[enabled_task_index] < TaskManager::Instance()->m_task_sets[task_set_id][task_set_index]) {
			enabled_task_index++;
		}
		else {
			task_set_index++;
		}

	}

	return enabled_task_count;
}

int ClientTaskState::ActiveTasksInSet(int task_set_id)
{
	if ((task_set_id <= 0) || (task_set_id >= MAXTASKSETS)) {
		return -1;
	}

	int active_task_in_set_count = 0;

	for (int task_id : TaskManager::Instance()->m_task_sets[task_set_id]) {
		if (IsTaskActive(task_id)) {
			active_task_in_set_count++;
		}
	}

	return active_task_in_set_count;
}

int ClientTaskState::CompletedTasksInSet(int task_set_id)
{
	if ((task_set_id <= 0) || (task_set_id >= MAXTASKSETS)) {
		return -1;
	}

	int completed_tasks_count = 0;

	for (int i : TaskManager::Instance()->m_task_sets[task_set_id]) {
		if (IsTaskCompleted(i)) {
			completed_tasks_count++;
		}
	}

	return completed_tasks_count;
}

bool ClientTaskState::HasSlotForTask(const TaskInformation* task)
{
	if (task == nullptr) {
		return false;
	}

	switch (task->type) {
		case TaskType::Task:
			return m_active_task.task_id == TASKSLOTEMPTY;
		case TaskType::Shared:
			return m_active_shared_task.task_id == TASKSLOTEMPTY;
		case TaskType::Quest:
			for (auto &active_quest : m_active_quests) {
				if (active_quest.task_id == TASKSLOTEMPTY) {
					return true;
				}
			}
		case TaskType::E:
			return false; // removed on live
	}

	return false;
}

int ClientTaskState::GetActiveTaskID(int index)
{
	// Return the task_id from the client's specified Active Task slot.
	if ((index < 0) || (index >= MAXACTIVEQUESTS)) {
		return 0;
	}

	return m_active_quests[index].task_id;
}

static void DeleteCompletedTaskFromDatabase(int character_id, int task_id)
{
	LogTasks("character_id [{}], task_id [{}]", character_id, task_id);

	CompletedTasksRepository::DeleteWhere(
		database,
		fmt::format("charid = {} and taskid = {}", character_id, task_id)
	);
}

bool ClientTaskState::UnlockActivities(Client* client, ClientTaskInformation& task_info)
{
	LogTasksDetail(
		"Fetching task info for character_id [{}] task [{}] slot [{}] accepted_time [{}] updated [{}]",
		client->CharacterID(),
		task_info.task_id,
		task_info.slot,
		task_info.accepted_time,
		task_info.updated
	);

	const auto task = TaskManager::Instance()->GetTaskData(task_info.task_id);
	if (!task)
	{
		return true;
	}

	for (int i = 0; i < task->activity_count; ++i)
	{
		if (task_info.activity[i].activity_id >= 0) {
			LogTasksDetail(
				"character_id [{}] task [{}] activity_id [{}] done_count [{}] activity_state [{}] updated [{}]",
				client->CharacterID(),
				task_info.task_id,
				task_info.activity[i].activity_id,
				task_info.activity[i].done_count,
				task_info.activity[i].activity_state,
				task_info.activity[i].updated
			);
		}
	}

	auto res = Tasks::GetActiveElements(task->activity_information, task_info.activity, task->activity_count);

	for (int activity_id : res.active)
	{
		ClientActivityInformation& client_activity = task_info.activity[activity_id];
		if (client_activity.activity_state == ActivityHidden)
		{
			LogTasksDetail("task [{}] activity [{}] (ActivityActive)", task_info.task_id, activity_id);
			client_activity.activity_state = ActivityActive;
			client_activity.updated = true;
		}
	}

	if (res.is_task_complete && RuleB(TaskSystem, RecordCompletedTasks))
	{
		RecordCompletedTask(client->CharacterID(), *task, task_info);
	}

	// check if client has an explore task in current zone to enable task explore processing
	m_has_explore_task = HasExploreTask(client);

	return res.is_task_complete;
}

void ClientTaskState::RecordCompletedTask(uint32_t character_id, const TaskInformation& task, const ClientTaskInformation& client_task)
{
	// If we are only keeping one completed record per task, and the player has done
	// the same task again, erase the previous completed entry for this task.
	if (RuleB(TasksSystem, KeepOneRecordPerCompletedTask))
	{
		size_t before = m_completed_tasks.size();
		const bool sod_history = SodProgression::IsBoundTask(client_task.task_id);
		const auto loaded_end = m_completed_tasks.begin() + std::min(m_completed_tasks.size(),
			static_cast<size_t>(std::max(0, m_last_completed_task_loaded)));
		const auto loaded_erased = std::count_if(m_completed_tasks.begin(), loaded_end,
			[&](const CompletedTaskInformation& c) { return c.task_id == client_task.task_id; });

		m_completed_tasks.erase(std::remove_if(m_completed_tasks.begin(), m_completed_tasks.end(),
			[&](const CompletedTaskInformation& completed) { return completed.task_id == client_task.task_id; }
		), m_completed_tasks.end());

		size_t erased = before - m_completed_tasks.size();

		LogTasksDetail("KeepOneRecord erased [{}] elements", erased);

		if (erased > 0)
		{
			if (sod_history) {
				// Pending failed replacements are not loaded DB records. Do not
				// underflow the cursor when replacing another pending attempt.
				m_last_completed_task_loaded -= loaded_erased;
			} else {
				m_last_completed_task_loaded -= erased;
				DeleteCompletedTaskFromDatabase(character_id, client_task.task_id);
			}
		}
	}

	if (task.type != TaskType::Shared)
	{
		CompletedTaskInformation completed{};
		completed.task_id = client_task.task_id;
		completed.completed_time = std::time(nullptr);

		for (int i = 0; i < task.activity_count; ++i)
		{
			completed.activity_done[i] = (client_task.activity[i].activity_state == ActivityCompleted);
		}

		LogTasksDetail("[{}] for character [{}]", client_task.task_id, character_id);
		m_completed_tasks.push_back(completed);
	}
}

const TaskInformation* ClientTaskState::GetTaskData(const ClientTaskInformation& client_task) const
{
	if (client_task.task_id == TASKSLOTEMPTY)
	{
		return nullptr;
	}

	return TaskManager::Instance()->GetTaskData(client_task.task_id);
}

bool ClientTaskState::CanUpdate(Client* client, const TaskUpdateFilter& filter, int task_id,
	const ActivityInformation& activity, const ClientActivityInformation& client_activity) const
{
	if (activity.goal_method == METHODQUEST && activity.goal_method != filter.method)
	{
		return false;
	}

	// todo: some tasks do allow hidden/unlocked elements to silently update
	if (client_activity.activity_state != ActivityActive)
	{
		return false;
	}

	if (activity.activity_type != filter.type)
	{
		return false;
	}

	if (activity.dz_switch_id != 0 && activity.dz_switch_id != filter.dz_switch_id)
	{
		return false;
	}

	if (!activity.CheckZone(zone->GetZoneID(), zone->GetInstanceVersion()))
	{
		LogTasks("client [{}] task [{}]-[{}] failed zone filter", client->GetName(), task_id, client_activity.activity_id);
		return false;
	}

	if (activity.has_area && !filter.ignore_area && RuleB(TaskSystem, EnableTaskProximity))
	{
		const glm::vec4& pos = filter.use_pos ? filter.pos : client->GetPosition();
		if (pos.x < activity.min_x || pos.x > activity.max_x ||
		    pos.y < activity.min_y || pos.y > activity.max_y ||
		    pos.z < activity.min_z || pos.z > activity.max_z)
		{
			LogTasksDetail("client [{}] task [{}]-[{}] failed area filter", client->GetName(), task_id, client_activity.activity_id);
			return false;
		}
	}

	// item is only checked for updates that provide an item to check (unlike npc which may be null for non-npcs)
	if (!activity.item_id_list.empty() && filter.item_id != 0 &&
	    !Tasks::IsInMatchList(activity.item_id_list, std::to_string(filter.item_id)))
	{
		LogTasks("client [{}] task [{}]-[{}] failed item match filter", client->GetName(), task_id, client_activity.activity_id);
		return false;
	}

	// npc filter supports both npc names and ids in match lists
	if (!activity.npc_match_list.empty() && (!filter.mob ||
	    (!Tasks::IsInMatchListPartial(activity.npc_match_list, filter.mob->GetName()) &&
	     !Tasks::IsInMatchListPartial(activity.npc_match_list, filter.mob->GetCleanName()) &&
	     !Tasks::IsInMatchList(activity.npc_match_list, std::to_string(filter.mob->GetNPCTypeID())))))
	{
		LogTasks("client [{}] task [{}]-[{}] failed npc match filter", client->GetName(), task_id, client_activity.activity_id);
		return false;
	}

	return true;
}

int ClientTaskState::UpdateTasks(Client* client, const TaskUpdateFilter& filter, int count)
{
	int max_updated = 0;

	for (const auto& client_task : m_active_tasks)
	{
		const auto task = GetTaskData(client_task);
		if (!task)
		{
			continue;
		}

		// Orders credit is emitted only by the exact acknowledged native loot save.
		if(filter.type==TaskActivityType::Loot && ((client_task.task_id==920183&&filter.item_id==17285)||(client_task.task_id==920182&&filter.item_id==17312)))continue;

		// legacy eqemu task update logic loops through group on kill of npc to update a single task
		// shared tasks only require one client to receive an update to propagate
		if (filter.type == TaskActivityType::Kill && task->type == TaskType::Shared && client != filter.exp_client)
		{
			continue;
		}

		for (const ClientActivityInformation& client_activity : client_task.activity)
		{
			const ActivityInformation& activity = task->activity_information[client_activity.activity_id];

			// These four house defenders reuse types elsewhere. Require the
			// actual reviewed source spawn, never a type-only match.
			if (client_task.task_id==920191 && client_activity.activity_id==14 && filter.type==TaskActivityType::Kill) {
				if (!filter.mob || !filter.mob->IsNPC() || zone->GetZoneID()!=456 ||
					zone->GetInstanceVersion()!=0 || zone->GetInstanceID()!=0) continue;
				auto* npc=filter.mob->CastToNPC();
				const auto spawn=npc->GetSpawnPointID(), type=npc->GetNPCTypeID();
				if (!((spawn==128274 && type==456140) || (spawn==128292 && type==456019) ||
					(spawn==128304 && type==456031) || (spawn==128305 && type==456116))) continue;
			}

			if (CanUpdate(client, filter, client_task.task_id, activity, client_activity))
			{
				if (parse->PlayerHasQuestSub(EVENT_TASK_BEFORE_UPDATE)) {
					const auto& export_string = fmt::format(
						"{} {} {}",
						count,
						client_activity.activity_id,
						client_task.task_id
					);

					if (parse->EventPlayer(EVENT_TASK_BEFORE_UPDATE, client, export_string, 0) != 0) {
						LogTasks(
							"client [{}] task [{}]-[{}] update prevented by quest",
							client->GetName(),
							client_task.task_id,
							client_activity.activity_id
						);

						continue;
					}
				}

				LogTasks(
					"client [{}] task [{}] activity [{}] increment [{}]",
					client->GetName(),
					client_task.task_id,
					client_activity.activity_id,
					count
				);

				int updated = IncrementDoneCount(client, task, client_task.slot, client_activity.activity_id, count);
				max_updated = std::max(max_updated, updated);

				if (RuleB(TaskSystem, UpdateOneElementPerTask))
				{
					break; // only one element updated per task, move to next task
				}
			}
		}
	}

	return max_updated;
}

std::pair<int, int> ClientTaskState::FindTask(Client* client, const TaskUpdateFilter& filter) const
{
	for (const auto& client_task : m_active_tasks)
	{
		const auto task = GetTaskData(client_task);
		if (!task || (filter.task_id != 0 && client_task.task_id != filter.task_id))
		{
			continue;
		}

		for (const ClientActivityInformation& client_activity : client_task.activity)
		{
			const ActivityInformation& activity = task->activity_information[client_activity.activity_id];
			if (CanUpdate(client, filter, client_task.task_id, activity, client_activity))
			{
				return std::make_pair(client_task.task_id, client_activity.activity_id);
			}
		}
	}

	return std::make_pair(0, 0);
}

bool ClientTaskState::HasExploreTask(Client* client) const
{
	TaskUpdateFilter filter{};
	filter.type = TaskActivityType::Explore;
	filter.ignore_area = true; // we don't care if client is currently in the explore area

	auto result = FindTask(client, filter);
	bool has_explore = result.first != 0;

	LogTasksDetail("client [{}] has explore task in current zone [{}]", client->GetName(), has_explore);
	return has_explore;
}

bool ClientTaskState::UpdateTasksOnSpeakWith(Client* client, NPC* npc)
{
	return UpdateTasksByNPC(client, TaskActivityType::SpeakWith, npc);
}

bool ClientTaskState::UpdateTasksByNPC(Client* client, TaskActivityType type, NPC* npc)
{
	TaskUpdateFilter filter{};
	filter.type = type;
	filter.mob = npc;

	return UpdateTasks(client, filter) > 0;
}

int ClientTaskState::ActiveSpeakTask(Client* client, NPC* npc)
{
	// This method is to be used from Perl quests only and returns the task_id of the first
	// active task found which has an active SpeakWith activity_information for this NPC.
	TaskUpdateFilter filter{};
	filter.type = TaskActivityType::SpeakWith;
	filter.mob = npc;
	filter.method = METHODQUEST;

	auto result = FindTask(client, filter);
	return result.first; // task id
}

int ClientTaskState::ActiveSpeakActivity(Client* client, NPC* npc, int task_id)
{
	// This method is to be used from Perl quests only and returns the activity_id of the first
	// active activity_information found in the specified task which is to SpeakWith this NPC.

	if (task_id <= 0)
	{
		return -1;
	}

	TaskUpdateFilter filter{};
	filter.type = TaskActivityType::SpeakWith;
	filter.mob = npc;
	filter.method = METHODQUEST;
	filter.task_id = task_id;

	auto result = FindTask(client, filter);
	return result.first != 0 ? result.second : -1; // activity id
}

void ClientTaskState::UpdateTasksForItem(Client* client, TaskActivityType type, int item_id, int count)
{

	// This method updates the client's task activities of the specified type which relate
	// to the specified item.
	//
	// Type should be one of ActivityTradeSkill, ActivityFish or ActivityForage

	LogTasks("activity_type [{}] item_id [{}] count [{}]", static_cast<int>(type), item_id, count);

	TaskUpdateFilter filter{};
	filter.type = type;
	filter.item_id = item_id;

	UpdateTasks(client, filter, count);
}

// True when a catch of item_id right now would credit a Fish activity on one of
// this client's active tasks in the current zone: the activity is open, its
// zone filter matches, the item is on its item list and any area filter is
// satisfied (the same CanUpdate gate the actual credit from
// UpdateTasksForItem goes through). LoadFishing uses this to weight an active
// quest's catch so the boost exists only while that activity is active.
bool ClientTaskState::IsActiveFishTaskItem(Client* client, uint32_t item_id) const
{
	if (!client || !item_id) {
		return false;
	}

	TaskUpdateFilter filter{};
	filter.type     = TaskActivityType::Fish;
	filter.item_id  = item_id;

	return FindTask(client, filter).first != 0;
}

void ClientTaskState::UpdateTasksOnLoot(Client* client, Corpse* corpse, int item_id, int count)
{
	// corpse may be null (script-driven loot credit). Activities without an npc_match_list
	// still match on item_id alone.
	LogTasks("corpse [{}] item_id [{}] count [{}]", corpse ? corpse->GetName() : "(none)", item_id, count);

	TaskUpdateFilter filter{};
	filter.type = TaskActivityType::Loot;
	filter.mob = corpse;
	filter.item_id = item_id;

	UpdateTasks(client, filter, count);
}

void ClientTaskState::UpdateTasksOnExplore(Client* client, const glm::vec4& pos)
{
	LogTasksDetail("client [{}]", client->GetName());

	TaskUpdateFilter filter{};
	filter.type = TaskActivityType::Explore;
	filter.pos = pos;
	filter.use_pos = true;

	UpdateTasks(client, filter);
}

bool ClientTaskState::UpdateTasksOnDeliver(Client* client, std::vector<EQ::ItemInstance*>& items, Trade& trade, NPC* npc)
{
	LogTasks("npc [{}]", npc->GetName());

	bool is_updated = false;

	TaskUpdateFilter filter{};
	filter.mob = npc;

	int cash = trade.cp + (trade.sp * 10) + (trade.gp * 100) + (trade.pp * 1000);
	if (cash != 0)
	{
		filter.type = TaskActivityType::GiveCash;
		int updated_count = UpdateTasks(client, filter, cash);
		if (updated_count > 0)
		{
			// todo: remove used coin and use Deliver with explicit coin fields instead of custom type
			is_updated = true;
		}
	}

	filter.type = TaskActivityType::Deliver;
	for (EQ::ItemInstance*& item : items)
	{
		// items may have gaps for unused trade slots
		if (!item)
		{
			continue;
		}

		// Poisoning is an actual item hand-in to six DISTINCT native chest
		// identities, not six repetitions on a single chest. Only the bounded
		// writer's actual post-COMMIT one-use callback can acknowledge debit.
		if (item->GetID()==38504 && m_active_shared_task.task_id==920193 && zone->GetZoneID()==457 && zone->GetInstanceVersion()==2) {
			const auto run=client->GetSharedTaskId();
			unsigned chest=0;
			for (unsigned n=1;n<=6;++n) {
				const auto role=SodContent::Role(content_db,920193,fmt::format("victual_{}",n));
				if (role && *role==npc->GetNPCTypeID()) { if(chest) { chest=0;break; } chest=n; }
			}
			if (!chest || run<=0 || !client->IsTaskActivityActive(920193,10)) continue;
			if (!KithicorPoisonTrade::ConsumeAcknowledgment(*client,*npc,*item)) continue;
			// The acknowledged writer owns this exact status0 reservation already.
			// Requiring a new INSERT would reject every legitimate hand-in.
			auto acknowledged=database.QueryDatabase(fmt::format(
				"UPDATE kithicor_mission_actions a "
				"JOIN kithicor_mission_phases p ON p.shared_task_id=a.shared_task_id AND p.phase=a.phase "
				"JOIN shared_task_dynamic_zones sd ON sd.shared_task_id=p.shared_task_id AND sd.dynamic_zone_id=p.dynamic_zone_id "
				"JOIN dynamic_zone_members dm ON dm.dynamic_zone_id=sd.dynamic_zone_id AND dm.character_id={} "
				"JOIN shared_tasks st ON st.id=p.shared_task_id AND st.task_id=920193 AND st.completion_time IS NULL AND st.expire_time>NOW() "
				"JOIN shared_task_members sm ON sm.shared_task_id=st.id AND sm.character_id=dm.character_id "
				"JOIN dynamic_zones dz ON dz.id=sd.dynamic_zone_id AND dz.instance_id=p.instance_id AND dz.type=4 "
				"JOIN instance_list i ON i.id=dz.instance_id AND i.zone=457 AND i.version=2 "
				"SET a.status=1,a.updated_at=UNIX_TIMESTAMP() "
				"WHERE a.shared_task_id={} AND a.phase=0 AND a.action_id={} AND a.character_id={} AND a.item_id=38504 AND a.status=0 "
				"AND p.task_id=920193 AND p.model_version={} AND p.ready=1 AND p.scene_state=1 AND p.instance_id={}",
				client->CharacterID(),run,chest,client->CharacterID(),KithicorMission::Model,zone->GetInstanceID()));
			if (!acknowledged.Success() || acknowledged.RowsAffected()!=1) continue;
			item->SetTaskDeliveredCount(1);
			is_updated=true;
			auto total=database.QueryDatabase(fmt::format("SELECT COUNT(*) FROM kithicor_mission_actions WHERE shared_task_id={} AND phase=0 AND action_id BETWEEN 1 AND 6 AND item_id=38504 AND status=1",run));
			if (total.Success() && total.RowCount()==1) {
				const auto count=SharedTaskAdmission::Number(total.begin()[0]);
				const auto current=m_active_shared_task.activity[10].done_count;
				if (count && *count<=6 && *count>static_cast<uint64_t>(current)) client->UpdateTaskActivity(920193,10,static_cast<int>(*count)-current);
			}
			continue;
		}
		filter.item_id = item->GetID();

		int count = item->IsStackable() ? item->GetCharges() : 1;
		if (((m_active_shared_task.task_id == 920275 && item->GetID() == 85024) ||
		     (m_active_shared_task.task_id == 920277 && item->GetID() >= 85026 && item->GetID() <= 85028)) &&
		    (!zone->IsZone(358, 0) || zone->GetInstanceVersion() != 0 ||
		     npc->GetNPCTypeID() != 358051 || npc->GetSpawnPointID() != 101854)) {
			continue;
		}
		int updated_count = UpdateTasks(client, filter, count);
		if (updated_count > 0)
		{
			item->SetTaskDeliveredCount(updated_count);
			is_updated = true;
		}
	}

	return is_updated;
}

void ClientTaskState::UpdateTasksOnTouch(Client *client, int dz_switch_id)
{
	LogTasks("dz switch [{}] ", dz_switch_id);

	TaskUpdateFilter filter{};
	filter.type = TaskActivityType::Touch;
	filter.dz_switch_id = dz_switch_id;

	UpdateTasks(client, filter);
}

void ClientTaskState::UpdateTasksOnKill(Client* client, Client* exp_client, NPC* npc)
{
	TaskUpdateFilter filter{};
	filter.type = TaskActivityType::Kill;
	filter.mob = npc;
	filter.pos = npc->GetPosition(); // or should areas be filtered by client position?
	filter.use_pos = true;
	filter.exp_client = exp_client;

	UpdateTasks(client, filter);
}

int ClientTaskState::IncrementDoneCount(
	Client *client,
	const TaskInformation* task_data,
	int task_index,
	int activity_id,
	int count,
	bool ignore_quest_update
)
{
	auto info = GetClientTaskInfo(task_data->type, task_index);
	if (info == nullptr) {
		return 0;
	}
	if(!FungalItemSource::NativeEvents::AllowPersonalProgress(client,info->task_id,activity_id))return 0;
	if(!client->m_shared_task_update&&FungalItemWire::Correlated(info->task_id,activity_id))return 0;
	auto* const fire_construct_death_update = FirePersonalOccurrenceSource::ClaimOriginalConstructDeathUpdate(
		client, task_data->type, *info, activity_id, count
	);
	auto* const fire_final_update = FirePersonalOccurrenceSource::ClaimOriginalFinalUpdate(
		client, task_data->type, *info, activity_id, count
	);

	LogTasks(
		"client [{}] task_id [{}] activity_id [{}] count [{}]",
		client->GetCleanName(),
		info->task_id,
		activity_id,
		count
	);

	int remaining = task_data->activity_information[activity_id].goal_count - info->activity[activity_id].done_count;
	count = std::min(count, remaining);

	// shared task shim
	// intercept and pass to world first before processing normally
	if (!client->m_shared_task_update && task_data->type == TaskType::Shared) {
		// Only the World outbox submits these physically settled hand-ins.
		if (EQEmu::SharedCore::DodhLongshadowCustody::FindRoute(info->task_id, activity_id) ||
			EQEmu::SharedCore::DodhLongshadowCustody::FindSourceActivity(info->task_id, activity_id) ||
			EQEmu::SharedCore::DodhLongshadowCustody::DeathActivity(info->task_id, activity_id) ||
			DodhLongshadowTravel::OwnsActivity(info->task_id, activity_id)) return 0;
		// Original door/owned helper providers submit their own real run-stamped native packet.
		if(info->task_id==920170&&(activity_id==3||activity_id==7||activity_id==14||activity_id==16||activity_id==17||activity_id==18))return 0;
		uint64_t fire_activity_run=0;
		if(info->task_id==FireSharedActivityOrigin::Task) {
			const auto actual=TaskSharedRewardIdentity::ReadRun(database,client->CharacterID(),info->task_id);
			if(!actual || client->GetSharedTaskId()<=0 ||
			 actual->id!=static_cast<uint64_t>(client->GetSharedTaskId()) ||
			 actual->accepted_time!=static_cast<uint32_t>(info->accepted_time)) return 0;
			fire_activity_run=actual->id;
		}
		uint64_t sod_activity_run=0;
		if(SodRewardQuote::Shared(info->task_id)) {
			const auto actual=TaskSharedRewardIdentity::ReadRun(database,client->CharacterID(),info->task_id);
			if(!actual||actual->id!=static_cast<uint64_t>(client->GetSharedTaskId())||
			 actual->accepted_time!=static_cast<uint32_t>(info->accepted_time))return 0;
			sod_activity_run=actual->id;
		}
		// Physical goal6/13 requires the SAME one-use post-COMMIT shared origin.
		// World echo follows its ordinary m_shared_task_update path and skips this shim.
		if(!FireSharedTransformSource::NativeSharedTransform::ClaimActualSubmission(
			*client,info->task_id,activity_id,fire_activity_run)) return 0;
		// Same one native update; stamp before optimistic local count synchronization/send.
		auto pack = new ServerPacket(ServerOP_SharedTaskUpdate,sizeof(ServerSharedTaskActivityUpdate_Struct)+
			(fire_activity_run?sizeof(FireSharedActivityOrigin::Trailer):0)+(sod_activity_run?sizeof(SodSharedActivity::Trailer):0));
		auto *r   = (ServerSharedTaskActivityUpdate_Struct *) pack->pBuffer;

		// fill
		r->source_character_id = client->CharacterID();
		r->task_id             = info->task_id;
		r->activity_id         = activity_id;
		r->done_count          = info->activity[activity_id].done_count + count;
		r->ignore_quest_update = ignore_quest_update;
		if(fire_activity_run) FireSharedActivityOrigin::Write(pack->pBuffer,fire_activity_run);
		if(sod_activity_run)SodSharedActivity::Write(pack->pBuffer,sod_activity_run);

		LogTasksDetail(
			"shared_task sending client [{}] task_id [{}] activity_id [{}] count [{}] ignore_quest_update [{}]",
			r->source_character_id,
			r->task_id,
			r->activity_id,
			r->done_count,
			(ignore_quest_update ? "true" : "false")
		);

		SyncSharedTaskZoneClientDoneCountState(
			client,
			task_data->type,
			task_index,
			activity_id,
			r->done_count
		);

		// send
		worldserver.SendPacket(pack);
		safe_delete(pack);

		return count;
	}

	info->activity[activity_id].done_count += count;

	if (!ignore_quest_update) {
		if (parse->PlayerHasQuestSub(EVENT_TASK_UPDATE)) {
			const auto& export_string = fmt::format(
				"{} {} {}",
				info->activity[activity_id].done_count,
				info->activity[activity_id].activity_id,
				info->task_id
			);

			parse->EventPlayer(EVENT_TASK_UPDATE, client, export_string, 0);
		}
	}

	if (task_data->type != TaskType::Shared) {
		// live messages for each increment of non-shared tasks
		auto activity_type = task_data->activity_information[activity_id].activity_type;
		int msg_count = 1;

		if (activity_type != TaskActivityType::GiveCash) {
			msg_count = std::min(count, RuleI(TaskSystem, MaxUpdateMessages));
		}

		for (int i = 0; i < msg_count; ++i) {
			client->MessageString(Chat::DefaultText, TASK_UPDATED, task_data->title.c_str());
		}
	}

	info->activity[activity_id].updated = true;
	uint32 achievement_task_id = 0;
	// Have we reached the goal count for this activity_information ?
	if (info->activity[activity_id].done_count >= task_data->activity_information[activity_id].goal_count) {
		LogTasks("done_count [{}] goal_count [{}] activity_id [{}]",
			info->activity[activity_id].done_count,
			task_data->activity_information[activity_id].goal_count,
			activity_id
		);

		// Flag the activity_information as complete
		info->activity[activity_id].activity_state = ActivityCompleted;
		// Unlock subsequent activities for this task
		bool task_complete = UnlockActivities(client, *info);
		LogTasks("task_complete is [{}]", task_complete);
		// shared tasks only send update messages on activity completion
		if (task_data->type == TaskType::Shared) {
			client->MessageString(Chat::DefaultText, TASK_UPDATED, task_data->title.c_str());
		}
		// and by the 'Task Stage Completed' message
		client->SendTaskActivityComplete(info->task_id, activity_id, task_index, task_data->type);
		// Send the updated task/activity_information list to the client
		TaskManager::Instance()->SendSingleActiveTaskToClient(client, *info, task_complete, false);

		if (!ignore_quest_update) {
			if (parse->PlayerHasQuestSub(EVENT_TASK_STAGE_COMPLETE)) {
				const auto& export_string = fmt::format(
					"{} {}",
					info->task_id,
					info->activity[activity_id].activity_id
				);

				parse->EventPlayer(EVENT_TASK_STAGE_COMPLETE, client, export_string, 0);
			}
		}

		// If this task is now complete, the Completed tasks will have been
		// updated in UnlockActivities. Send the completed task list to the
		// client. This is the same sequence the packets are sent on live.
		if (task_complete) {
			achievement_task_id = static_cast<uint32>(info->task_id);
			// world adds timers for shared tasks
			if (task_data->type != TaskType::Shared) {
				AddReplayTimer(client, *info, *task_data);
			}

			int event_res = DispatchEventTaskComplete(client, *info, activity_id);

			if (PlayerEventLogs::Instance()->IsEventEnabled(PlayerEvent::TASK_COMPLETE)) {
				auto e = PlayerEvent::TaskCompleteEvent{
					.task_id = static_cast<uint32>(info->task_id),
					.task_name = TaskManager::Instance()->GetTaskName(static_cast<uint32>(info->task_id)),
					.activity_id = static_cast<uint32>(info->activity[activity_id].activity_id),
					.done_count = static_cast<uint32>(info->activity[activity_id].done_count)
				};
				RecordPlayerEventLogWithClient(client, PlayerEvent::TASK_COMPLETE, e);
			}

			client->SendTaskActivityComplete(info->task_id, 0, task_index, task_data->type, 0);

			// If Experience and/or cash rewards are set, reward them from the task even if reward_method is METHODQUEST
			// do not reward client if EVENT_TASK_COMPLETE returns non-zero
			FirePersonalOccurrenceSource::ActualOriginalRewardCall fire_original_reward_call;
			bool reward_ready = true;
			if (event_res == 0)
			{
				fire_original_reward_call.executed = true;
				fire_original_reward_call.was_rewarded_before_call = info->was_rewarded;
				reward_ready = RewardTask(client, task_data, *info);
				fire_original_reward_call.result = reward_ready;
			}
			FirePersonalOccurrenceSource::ObserveOriginalRewardCall(
				fire_final_update, database, client, task_data->type, *info, fire_original_reward_call
			);
			//RemoveTask(c, TaskIndex);

			// shared tasks linger at the completion step and do not get removed from the task window unlike quests/task
			if (task_data->type != TaskType::Shared && reward_ready) {
				TaskManager::Instance()->SendCompletedTasksToClient(client, this);

				client->CancelTask(task_index, task_data->type);
			}

			client->LoadClientSharedCompletedTasks();
		}
	}
	else {
		// Send an updated packet for this single activity_information
		TaskManager::Instance()->SendTaskActivityLong(
			client,
			info->task_id,
			activity_id,
			task_index
		);

		if (PlayerEventLogs::Instance()->IsEventEnabled(PlayerEvent::TASK_UPDATE)) {
			auto e = PlayerEvent::TaskUpdateEvent{
				.task_id = static_cast<uint32>(info->task_id),
				.task_name = TaskManager::Instance()->GetTaskName(static_cast<uint32>(info->task_id)),
				.activity_id = static_cast<uint32>(info->activity[activity_id].activity_id),
				.done_count = static_cast<uint32>(info->activity[activity_id].done_count)
			};
			RecordPlayerEventLogWithClient(client, PlayerEvent::TASK_UPDATE, e);
		}
	}

	const bool fire_original_completion_saved = TaskManager::Instance()->SaveClientState(client, this);
	FungalItemSource::NativeEvents::ActualPersonalSave(client,info->task_id,activity_id,fire_original_completion_saved);
	FirePersonalOccurrenceSource::ObserveOriginalConstructDeathSave(
		fire_construct_death_update, database, client, task_data->type, *info, fire_original_completion_saved
	);
	FirePersonalOccurrenceSource::ObserveOriginalCompletionSave(fire_final_update, fire_original_completion_saved);
	if (
		fire_original_completion_saved &&
		achievement_task_id &&
		client->IsTaskCompleted(static_cast<int>(achievement_task_id))
	) {
		client->UpdateAchievementForTask(achievement_task_id);
	}

	// After all original task/achievement uses; the direct UpdateTaskActivity caller only returns.
	if (fire_final_update && fire_final_update->cleanup_ready && zone) {
		auto* const actual_gotonur = entity_list.GetNPCByID(fire_final_update->actor_entity);
		FirePersonalOccurrenceSource::DispatchAfterOriginalCompletion(
			fire_final_update, client, actual_gotonur, zone->GetZoneID(), zone->GetInstanceID()
		);
	}
	return count;
}

int ClientTaskState::DispatchEventTaskComplete(Client* client, ClientTaskInformation& info, int activity_id)
{
	if (parse->PlayerHasQuestSub(EVENT_TASK_COMPLETE)) {
		const auto& export_string = fmt::format(
			"{} {} {}",
			info.activity[activity_id].done_count,
			info.activity[activity_id].activity_id,
			info.task_id
		);

		return parse->EventPlayer(EVENT_TASK_COMPLETE, client, export_string, 0);
	}

	return 0;
}

static std::optional<uint64_t> SodFrozenExperience(Client& client,uint32 task,uint64 occurrence,bool create)
{
	if(create) {
		const auto amount=client.CalculateLevelBasedExp(SodRewardQuote::Shared(task)?2:1,80,RuleB(TaskSystem,ExpRewardsIgnoreLevelBasedEXPMods));
		if(amount>UINT32_MAX)return std::nullopt;
		if(!database.QueryDatabase(fmt::format("INSERT INTO sod_task_recipient_reward_inputs (character_id,task_id,occurrence_id,experience_amount) VALUES ({},{},{},{}) ON DUPLICATE KEY UPDATE occurrence_id=occurrence_id",client.CharacterID(),task,occurrence,amount)).Success())return std::nullopt;
	}
	auto r=database.QueryDatabase(fmt::format("SELECT experience_amount FROM sod_task_recipient_reward_inputs WHERE character_id={} AND task_id={} AND occurrence_id={}",client.CharacterID(),task,occurrence));
	if(!r.Success()||r.RowCount()!=1)return std::nullopt;
	auto amount=SharedTaskAdmission::Number(r.begin()[0]);return amount&&*amount<=UINT32_MAX?amount:std::nullopt;
}

static std::optional<RewardSelectionSet> ApplySodFrozenQuote(
	const RewardSelectionSet& original, Client* client, uint32 task, uint64 occurrence, bool preview=false)
{
	if(!SodRewardQuote::Range(task).maximum)return original;
	if(!client)return std::nullopt;
	auto q=preview&&!occurrence?SodRewardQuote::Preview(database,task):SodRewardQuote::ForRecipient(database,client->CharacterID(),task,occurrence);
	if(!q||!EQ::RewardSelection::IsCommonOnly(original))return std::nullopt;
	auto xp=SodFrozenExperience(*client,task,occurrence,false);
	if(!xp&&preview)xp=client->CalculateLevelBasedExp(SodRewardQuote::Shared(task)?2:1,80,RuleB(TaskSystem,ExpRewardsIgnoreLevelBasedEXPMods));
	if(!xp)return std::nullopt;
	auto set=original;uint32 count=0,xp_count=0;
	for(auto& option:set.options)for(auto& reward:option.rewards) {
		if(reward.type==RewardSelectionRewardType::AlternateCurrency&&reward.data_id==15){reward.amount=q->amount;++count;}
		if(reward.type==RewardSelectionRewardType::Experience){reward.amount=*xp;reward.data_id=static_cast<uint32>(RewardSelectionExperienceMode::NormalOnly);++xp_count;}
	}
	// A zero native EXP multiplier is a frozen zero award, not an invalid
	// catalogue/session entry and not a reason to block the other rewards.
	for(auto& option:set.options)option.rewards.erase(std::remove_if(option.rewards.begin(),option.rewards.end(),[](const auto& reward){return reward.type==RewardSelectionRewardType::Experience&&reward.amount==0;}),option.rewards.end());
	return count==1&&xp_count==1?std::optional<RewardSelectionSet>(set):std::nullopt;
}

bool ClientTaskState::RewardTask(
	Client *c,
	const TaskInformation *ti,
	ClientTaskInformation &client_task
)
{
	if (!ti || !c) {
		return false;
	}
	if (client_task.was_rewarded) {
		return true;
	}
	if (
		ti->reward_method == METHODSELECT &&
		c->ClientVersion() != EQ::versions::ClientVersion::RoF2
	) {
		LogError(
			"Task [{}] completed for character [{}] on unsupported client [{}]; "
			"leaving the completed task in place without granting rewards",
			client_task.task_id,
			c->CharacterID(),
			static_cast<int>(c->ClientVersion())
		);
		return false;
	}

	if (SodRewardQuote::Range(client_task.task_id).maximum &&
		(!RuleB(TaskSystem,RecordCompletedTasks)||!TaskManager::Instance()->SaveClientState(c, this))) return false;

	std::optional<RewardSelectionSession> task_reward_session;
	if (ti->reward_method == METHODSELECT) {
		const auto task_id = static_cast<uint32_t>(client_task.task_id);
		const auto reward_set = TaskManager::Instance()
			? TaskManager::Instance()->GetTaskRewardSet(task_id)
			: nullptr;
		if (!ti->has_reward_selection || !reward_set) {
			LogError(
				"Task [{}] completed for character [{}], but its selectable "
				"reward set is not available; leaving the completed task in place",
				task_id,
				c->CharacterID()
			);
			return false;
		}

		std::optional<uint32_t> progression_count;
		if (const auto policy = TaskManager::Instance()->GetTaskRewardProgression(task_id)) {
			if (!RuleB(TaskSystem, RecordCompletedTasks)) {
				LogError("Task [{}] progression requires completed task history", task_id);
				return false;
			}
			progression_count = Tasks::DistinctRewardCompletions(*policy,
				[&](uint32_t id) { return id == task_id || IsTaskCompleted(id); });
		}

		const auto accepted_time =
			static_cast<uint32_t>(std::max(client_task.accepted_time, 0));
		const auto shared_identity_matches = ti->type == TaskType::Shared
			? TaskSharedRewardIdentity::LocalMatches(database, c->CharacterID(), task_id, accepted_time)
			: std::optional<bool>(true);
		if (!shared_identity_matches || !*shared_identity_matches) {
			LogError("Shared selectable task [{}] has stale or unverifiable local identity for character [{}]", task_id, c->CharacterID());
			return false;
		}
		const auto source_instance_id = ti->type == TaskType::Shared
			? TaskSharedRewardIdentity::Ensure(database, c->CharacterID(), task_id, accepted_time)
			: EnsureTaskRewardInstance(c->CharacterID(), task_id, accepted_time);
		if (!source_instance_id) {
			LogError(
				"Failed to reserve or recover a selectable reward occurrence "
				"for task [{}], character [{}]",
				task_id,
				c->CharacterID()
			);
			return false;
		}

		if(SodRewardQuote::Range(task_id).maximum && !SodFrozenExperience(*c,task_id,*source_instance_id,true))return false;

		auto pending = database.QueryDatabase(fmt::format(
			"INSERT IGNORE INTO character_task_reward_selections "
			"(character_id, task_id, accepted_time, source_instance_id, "
			"reward_set_id, status, progression_count, hide_known_spells) "
			"VALUES ({}, {}, {}, {}, {}, 0, {}, {})",
			c->CharacterID(),
			task_id,
			accepted_time,
			*source_instance_id,
			reward_set->reward_set_id,
			progression_count ? std::to_string(*progression_count) : "NULL",
			TaskManager::Instance()->HideKnownSpellRewards(task_id) ? 1 : 0
		));
		if (!pending.Success()) {
			LogError(
				"Failed to create selectable reward for task [{}], character [{}]",
				task_id,
				c->CharacterID()
			);
			return false;
		}

		PersistedTaskRewardSelection persisted;
		if (pending.RowsAffected() != 0) {
			const auto pending_reward_id = pending.LastInsertedID();
			if (
				!pending_reward_id ||
				pending_reward_id > std::numeric_limits<uint32_t>::max()
			) {
				LogError(
					"Task [{}] created an invalid pending reward ID [{}] for "
					"character [{}]",
					task_id,
					pending_reward_id,
					c->CharacterID()
				);
				return false;
			}
			persisted.pending_reward_id =
				static_cast<uint32_t>(pending_reward_id);
			persisted.task_id = task_id;
			persisted.accepted_time = accepted_time;
			persisted.source_instance_id = *source_instance_id;
			persisted.reward_set_id = reward_set->reward_set_id;
			persisted.progression_count = progression_count;
			persisted.hide_known_spells = TaskManager::Instance()->HideKnownSpellRewards(task_id);
		}
		else {
			auto existing = database.QueryDatabase(fmt::format(
				"SELECT pending_reward_id, task_id, accepted_time, "
				"source_instance_id, reward_set_id, selected_option_id, status, progression_count, hide_known_spells "
				"FROM character_task_reward_selections "
				"WHERE character_id = {} AND source_instance_id = {} "
				"LIMIT 1",
				c->CharacterID(),
				*source_instance_id
			));
			if (!existing.Success() || existing.RowCount() != 1) {
				LogError(
					"Failed to recover selectable reward for task [{}], "
					"character [{}]",
					task_id,
					c->CharacterID()
				);
				return false;
			}
			persisted = ParseTaskRewardSelection(existing.begin());
		}

		if (
			persisted.reward_set_id != reward_set->reward_set_id ||
			persisted.task_id != task_id ||
			persisted.source_instance_id != *source_instance_id
		) {
			LogError(
				"Task [{}] pending reward [{}] no longer matches its configured "
				"reward set; refusing to replace the durable selection",
				task_id,
				persisted.pending_reward_id
			);
			return false;
		}

		auto eligible_set = Tasks::FilterRewardProgression(*reward_set,
			TaskManager::Instance()->GetTaskRewardProgression(task_id),
			persisted.progression_count);
		if (eligible_set) {
			eligible_set = FilterSpellRewards(*eligible_set, c,
				persisted.hide_known_spells, persisted.selected_option_id);
		}
		if (eligible_set) eligible_set = ApplySodFrozenQuote(*eligible_set, c, persisted.task_id, persisted.source_instance_id);
		if (!eligible_set) {
			LogError("Task reward [{}] has no valid progression snapshot",
				persisted.pending_reward_id);
			return false;
		}
		const bool can_present =
			(persisted.status == TaskRewardSelectionStatus::Pending &&
				!persisted.selected_option_id) ||
			persisted.status == TaskRewardSelectionStatus::Retryable;
		if (can_present) {
			task_reward_session = BuildTaskRewardSelectionSession(
				*eligible_set,
				persisted.task_id,
				persisted.source_instance_id,
				persisted.pending_reward_id,
				RewardSelectionChannel::Claimable,
				c->GetClassesBits(),
				persisted.selected_option_id
			);
			if (!task_reward_session) {
				LogTasks(
					"Selectable task reward [{}] for character [{}] was "
					"persisted but its session could not be constructed",
					persisted.pending_reward_id,
					c->CharacterID()
				);
			}
		}
	}

	// RoF2 has no task-choice page when no selectable rows remain. Deliver
	// common-only reward sets (every SoD/Kithicor set) through the same owned,
	// per-entry ledger instead of leaving an invisible pending reward.
	if (
		task_reward_session &&
		EQ::RewardSelection::IsCommonOnly(task_reward_session->reward_set)
	) {
		if (!c->ClientDataLoaded()) {
			return false;
		}
		const auto result = ClaimRewardSelection(
			c, CommonTaskRewardClaim(*task_reward_session, c->GetClassesBits()));
		if (result != RewardSelectionDeliveryResult::Delivered) {
			return false; // Keep the completed task for the existing retry path.
		}
		task_reward_session.reset();
	}
	client_task.was_rewarded = true;
	client_task.updated = true;

	if (!ti->completion_emote.empty()) {
		c->Message(Chat::Yellow, ti->completion_emote.c_str());
	}

	// TODO: this function should sometimes use QuestReward_Struct and CashReward_Struct
	// assumption is they use QuestReward_Struct when there is more than 1 thing getting rewarded
	if (
		ti->reward_method != METHODQUEST &&
		ti->reward_method != METHODSELECT
	) {
		for (const auto &i: Strings::Split(ti->reward_id_list, "|")) {
			// handle charges
			int16  charges = -1;
			uint32 item_id = Strings::IsNumber(i) ? Strings::ToInt(i) : 0;
			if (Strings::Contains(i, ",")) {
				auto s = Strings::Split(i, ",");
				if (!s.empty() && s.size() == 2) {
					item_id = Strings::IsNumber(s[0]) ? Strings::ToInt(s[0]) : 0;
					charges = Strings::IsNumber(s[1]) ? Strings::ToInt(s[1]) : 0;
				}
			}

			if (item_id > 0) {
				std::unique_ptr<EQ::ItemInstance> inst(database.CreateItem(item_id, charges));
				if (inst && inst->GetItem()) {
					if (ti->type == TaskType::Shared &&
					    (client_task.task_id == 920166 ||
					     (client_task.task_id >= 920275 && client_task.task_id <= 920278)) &&
					    (!(inst->GetItem()->Classes & GetPlayerClassBit(c->GetBaseClass())) ||
					     c->CheckLoreConflict(inst->GetItem()))) {
						continue;
					}
					c->CheckItemDiscoverability(item_id);
					bool stacked = c->TryStacking(inst.get());
					if (!stacked) {
						int16_t slot = c->GetInv().FindFreeSlot(inst->IsClassBag(), true, inst->GetItem()->Size);
						c->SummonItem(item_id, charges, 0, 0, 0, 0, 0, 0, false, slot);
					}
					c->MessageString(Chat::Yellow, YOU_HAVE_BEEN_GIVEN, inst->GetItem()->Name);
				}
			}
		}
	}

	// just use normal NPC faction ID stuff
	if (ti->faction_reward && ti->faction_amount == 0) {
		zone->LoadNPCFaction(ti->faction_reward);
		c->SetFactionLevel(
			c->CharacterID(),
			ti->faction_reward,
			c->GetBaseClass(),
			c->GetBaseRace(),
			c->GetDeity()
		);
	} else if (ti->faction_reward != 0 && ti->faction_amount != 0) {
		// faction_reward is a faction ID
		zone->LoadFactionAssociation(ti->faction_reward);
		c->RewardFaction(
			ti->faction_reward,
			ti->faction_amount
		);
	}

	if (ti->cash_reward) {
		int platinum, gold, silver, copper;

		copper = ti->cash_reward;

		platinum = copper / 1000;
		copper   = copper - (platinum * 1000);
		gold     = copper / 100;
		copper   = copper - (gold * 100);
		silver   = copper / 10;
		copper   = copper - (silver * 10);

		c->CashReward(copper, silver, gold, platinum);
	}

	auto experience_reward = ti->experience_reward;
	if (experience_reward > 0) {
		c->AddEXP(ExpSource::Task, experience_reward);
	} else if (experience_reward < 0) {
		uint32 pos_reward = experience_reward * -1;
		// Minimal Level Based Exp reward Setting is 101 (1% exp at level 1)
		if (pos_reward > 100 && pos_reward < 25700) {
			uint8 max_level   = pos_reward / 100;
			uint8 exp_percent = pos_reward - (max_level * 100);
			c->AddLevelBasedExp(ExpSource::Task, exp_percent, max_level, RuleB(TaskSystem, ExpRewardsIgnoreLevelBasedEXPMods));
		}
	}

	if (ti->reward_points > 0) {
		if (ti->reward_point_type == static_cast<int32_t>(zone->GetCurrencyID(RADIANT_CRYSTAL))) {
			c->AddRadiantCrystals(ti->reward_points);
		} else if (ti->reward_point_type == static_cast<int32_t>(zone->GetCurrencyID(EBON_CRYSTAL))) {
			c->AddEbonCrystals(ti->reward_points);
		} else {
			for (const auto& ac : zone->AlternateCurrencies) {
				if (ti->reward_point_type == ac.id) {
					const EQ::ItemData *item = database.GetItem(ac.item_id);
					if (item) {
						c->AddAlternateCurrencyValue(ti->reward_point_type, ti->reward_points);
						c->Message(Chat::Yellow, fmt::format("You have received ({}) {}!", ti->reward_points, item->Name).c_str());
					}
				}
			}
		}
	}

	if (task_reward_session) {
		auto &selection = c->GetRewardSelection();
		if (!selection.Open(*task_reward_session)) {
			LogTasks(
				"Selectable task reward [{}] for character [{}] was persisted "
				"but could not be displayed",
				task_reward_session->pending_reward_id,
				c->CharacterID()
			);
		}
	}

	return true;
}

void ClientTaskState::RetryCompletedSelectableRewards(
	Client *client,
	bool force
)
{
	if (
		!client ||
		!TaskManager::Instance() ||
		client->ClientVersion() != EQ::versions::ClientVersion::RoF2
	) {
		return;
	}
	if (
		!force &&
		m_reward_retry_timer.Enabled() &&
		!m_reward_retry_timer.Check(false)
	) {
		return;
	}
	m_reward_retry_timer.Start(5000);

	struct CompletedTaskRemoval {
		int      slot = 0;
		TaskType type = TaskType::Task;
	};
	std::vector<CompletedTaskRemoval> removals;
	bool shared_updated = false;

	const auto retry = [this, client, &removals, &shared_updated](
		ClientTaskInformation &task_info,
		int slot,
		TaskType type
	) {
		if (
			task_info.task_id == TASKSLOTEMPTY ||
			task_info.was_rewarded ||
			!TaskManager::Instance()->IsActiveTaskComplete(task_info)
		) {
			return;
		}

		const auto task = TaskManager::Instance()->GetTaskData(task_info.task_id);
		if (
			!task ||
			task->reward_method != METHODSELECT ||
			!task->has_reward_selection
		) {
			return;
		}
		if (!RewardTask(client, task, task_info)) {
			return;
		}

		if (type == TaskType::Shared) {
			shared_updated = true;
		}
		else {
			removals.push_back({slot, type});
		}
	};

	retry(m_active_task, TASKSLOTTASK, TaskType::Task);
	retry(m_active_shared_task, TASKSLOTSHAREDTASK, TaskType::Shared);
	for (int slot = 0; slot < MAXACTIVEQUESTS; ++slot) {
		retry(m_active_quests[slot], slot, TaskType::Quest);
	}

	if (!removals.empty()) {
		if (!force) {
			TaskManager::Instance()->SendCompletedTasksToClient(client, this);
		}
		for (const auto &removal : removals) {
			if (force) {
				RemoveTask(client, removal.slot, removal.type);
			}
			else {
				client->CancelTask(removal.slot, removal.type);
			}
		}
		if (force) {
			m_has_explore_task = HasExploreTask(client);
		}
	}
	if (shared_updated) {
		TaskManager::Instance()->SaveClientState(client, this);
	}
	if ((!removals.empty() || shared_updated) && !force) {
		RestorePendingRewardSelection(client);
	}
}

void ClientTaskState::SendRewardSelection(Client *client, uint32_t task_id)
{
	if (
		!client ||
		!TaskManager::Instance() ||
		!task_id ||
		client->ClientVersion() != EQ::versions::ClientVersion::RoF2
	) {
		return;
	}

	const auto task = TaskManager::Instance()->GetTaskData(static_cast<int>(task_id));
	const auto reward_set = TaskManager::Instance()->GetTaskRewardSet(task_id);
	if (
		!task ||
		task->reward_method != METHODSELECT ||
		!task->has_reward_selection ||
		!reward_set
	) {
		client->GetRewardSelection().Clear(RewardSelectionChannel::Preview);
		return;
	}

	std::optional<uint32_t> active_accepted_time;
	if (m_active_task.task_id == static_cast<int>(task_id)) {
		active_accepted_time = static_cast<uint32_t>(
			std::max(m_active_task.accepted_time, 0)
		);
	}
	else if (m_active_shared_task.task_id == static_cast<int>(task_id)) {
		active_accepted_time = static_cast<uint32_t>(
			std::max(m_active_shared_task.accepted_time, 0)
		);
	}
	else {
		for (const auto &active_quest : m_active_quests) {
			if (active_quest.task_id == static_cast<int>(task_id)) {
				active_accepted_time = static_cast<uint32_t>(
					std::max(active_quest.accepted_time, 0)
				);
				break;
			}
		}
	}

	std::optional<uint64_t> active_source_instance_id;
	if (active_accepted_time) {
		auto instance = database.QueryDatabase(fmt::format(
			"SELECT occurrence_id FROM character_task_reward_instances "
			"WHERE character_id = {} AND task_id = {} AND accepted_time = {} "
			"LIMIT 1",
			client->CharacterID(),
			task_id,
			*active_accepted_time
		));
		if (instance.Success() && instance.RowCount() == 1) {
			const auto occurrence_id = ParseTaskRewardUInt64(
				instance.begin()[0]
			);
			if (occurrence_id) {
				active_source_instance_id = occurrence_id;
			}
		}
	}

	PersistedTaskRewardSelection persisted;
	if (active_source_instance_id) {
		auto existing = database.QueryDatabase(fmt::format(
			"SELECT pending_reward_id, task_id, accepted_time, "
			"source_instance_id, reward_set_id, selected_option_id, status, progression_count, hide_known_spells "
			"FROM character_task_reward_selections WHERE character_id = {} "
			"AND task_id = {} AND source_instance_id = {} "
			"ORDER BY pending_reward_id DESC LIMIT 1",
			client->CharacterID(),
			task_id,
			*active_source_instance_id
		));
		if (existing.Success() && existing.RowCount() == 1) {
			persisted = ParseTaskRewardSelection(existing.begin());
		}
	}

	const auto source_instance_id = persisted.pending_reward_id
		? persisted.source_instance_id
		: active_source_instance_id.value_or(0);

	// A preview has no durable pending row. The task ID supplies a non-zero
	// protocol identity; ClaimRewardSelection still requires an owned row.
	const auto pending_reward_id = persisted.pending_reward_id
		? persisted.pending_reward_id
		: task_id;
	const auto selected_option_id =
		persisted.status == TaskRewardSelectionStatus::Delivered ||
		persisted.status == TaskRewardSelectionStatus::Retryable ||
		persisted.status == TaskRewardSelectionStatus::Ambiguous
			? persisted.selected_option_id
			: 0;
	const auto policy = TaskManager::Instance()->GetTaskRewardProgression(task_id);
	auto progression_count = persisted.progression_count;
	if (!persisted.pending_reward_id && policy && RuleB(TaskSystem, RecordCompletedTasks)) {
		// Preview the next completion; an owned pending occurrence always uses
		// its frozen count instead of current character progression.
		progression_count = Tasks::DistinctRewardCompletions(*policy,
			[&](uint32_t id) { return id == task_id || IsTaskCompleted(id); });
	}
	auto eligible_set = Tasks::FilterRewardProgression(*reward_set,
		policy, progression_count);
	if (eligible_set) {
		eligible_set = FilterSpellRewards(*eligible_set, client,
			(persisted.pending_reward_id ? persisted.hide_known_spells : std::optional(TaskManager::Instance()->HideKnownSpellRewards(task_id))), selected_option_id);
	}
	if (eligible_set) eligible_set = ApplySodFrozenQuote(*eligible_set, client, task_id, source_instance_id, true);
	if (!eligible_set) {
		client->GetRewardSelection().Clear(RewardSelectionChannel::Preview);
		return;
	}
	const auto session = BuildTaskRewardSelectionSession(
		*eligible_set,
		task_id,
		source_instance_id,
		pending_reward_id,
		RewardSelectionChannel::Preview,
		client->GetClassesBits(),
		selected_option_id
	);
	if (!session || !client->GetRewardSelection().Open(*session)) {
		client->GetRewardSelection().Clear(RewardSelectionChannel::Preview);
	}
}

// Recover only already-earned FoS and Rathe group entitlements. The immutable World
// archive and original per-member occurrence replace neither membership nor
// task/goal state; the existing pending selection and per-entry writer deliver.
static void RestoreArchivedFieldOfScaleSelections(Client& client)
{
	if (!client.ClientDataLoaded()) return;
	auto earned = database.QueryDatabase(fmt::format(
		"SELECT h.task_id,h.shared_task_id,h.occurrence_id,UNIX_TIMESTAMP(st.accepted_time) "
		"FROM character_shared_task_reward_instances h "
		"JOIN completed_shared_tasks st ON st.id=h.shared_task_id AND st.task_id=h.task_id "
		"JOIN completed_shared_task_members m ON m.shared_task_id=st.id AND m.character_id=h.character_id "
		"LEFT JOIN character_task_reward_selections r ON r.character_id=h.character_id AND r.source_instance_id=h.occurrence_id "
		"WHERE h.character_id={} AND (h.task_id BETWEEN 920211 AND 920215 OR h.task_id=920222) "
		"AND st.is_locked=1 AND st.completion_time IS NOT NULL AND st.completion_time>=st.accepted_time "
		"AND r.pending_reward_id IS NULL ORDER BY h.shared_task_id LIMIT 100", client.CharacterID()));
	if (!earned.Success()) return;
	for (auto row : earned) {
		const auto task_id=SharedTaskAdmission::Number(row[0]), run=SharedTaskAdmission::Number(row[1]),
			occurrence=SharedTaskAdmission::Number(row[2]), accepted=SharedTaskAdmission::Number(row[3]);
		if (!task_id || *task_id>UINT32_MAX || !SodProgression::IsTerminalSceneMission(static_cast<uint32>(*task_id)) || !run || !*run ||
			!occurrence || !*occurrence || !accepted || !*accepted || *accepted>UINT32_MAX) continue;
		const auto* task=TaskManager::Instance()->GetTaskData(static_cast<int>(*task_id));
		const auto* rewards=TaskManager::Instance()->GetTaskRewardSet(static_cast<uint32_t>(*task_id));
		if (!task || task->type!=TaskType::Shared || task->reward_method!=METHODSELECT ||
			!task->has_reward_selection || task->activity_count<=0 || !rewards ||
			rewards->reward_set_id!=*task_id || !EQ::RewardSelection::IsCommonOnly(*rewards) ||
			TaskManager::Instance()->GetTaskRewardProgression(static_cast<uint32_t>(*task_id))) continue;
		auto goals=database.QueryDatabase(fmt::format(
			"SELECT activity_id,done_count,UNIX_TIMESTAMP(completed_time) FROM completed_shared_task_activity_state "
			"WHERE shared_task_id={} ORDER BY activity_id", *run));
		if (!goals.Success() || goals.RowCount()!=static_cast<uint32_t>(task->activity_count)) continue;
		bool complete=true; int index=0;
		for (auto goal : goals) {
			const auto id=SharedTaskAdmission::Number(goal[0]), done=SharedTaskAdmission::Number(goal[1]),
				completed=SharedTaskAdmission::Number(goal[2]);
			const auto& definition=task->activity_information[index];
			if (!id || *id!=static_cast<uint32_t>(index) || !done ||
				(!definition.optional && (definition.goal_count<=0 || *done<static_cast<uint32_t>(definition.goal_count) ||
				 !completed || !*completed))) complete=false;
			++index;
		}
		if (!complete || !SodRewardQuote::ForRecipient(database,client.CharacterID(),static_cast<uint32_t>(*task_id),*occurrence) ||
			!SodFrozenExperience(client,static_cast<uint32_t>(*task_id),*occurrence,true)) continue;
		// Unique character/source occurrence is the existing idempotency key.
		// Recheck the immutable ownership proof in the insert; never overwrite
		// a selection or a paid component, and never mint another occurrence.
		auto queued=database.QueryDatabase(fmt::format(
			"INSERT IGNORE INTO character_task_reward_selections "
			"(character_id,task_id,accepted_time,source_instance_id,reward_set_id,status,progression_count,hide_known_spells) "
			"SELECT h.character_id,h.task_id,UNIX_TIMESTAMP(st.accepted_time),h.occurrence_id,{},0,NULL,{} "
			"FROM character_shared_task_reward_instances h "
			"JOIN completed_shared_tasks st ON st.id=h.shared_task_id AND st.task_id=h.task_id "
			"JOIN completed_shared_task_members m ON m.shared_task_id=st.id AND m.character_id=h.character_id "
			"WHERE h.character_id={} AND h.shared_task_id={} AND h.task_id={} AND h.occurrence_id={} "
			"AND UNIX_TIMESTAMP(st.accepted_time)={} AND st.is_locked=1 "
			"AND st.completion_time IS NOT NULL AND st.completion_time>=st.accepted_time",
			rewards->reward_set_id,TaskManager::Instance()->HideKnownSpellRewards(static_cast<uint32_t>(*task_id))?1:0,
			client.CharacterID(),*run,*task_id,*occurrence,*accepted));
		if (!queued.Success()) LogError("Unable to restore earned FoS reward for character [{}] run [{}]",client.CharacterID(),*run);
	}
}

void ClientTaskState::RestorePendingRewardSelection(Client *client)
{
	if (
		!client ||
		!TaskManager::Instance() ||
		client->ClientVersion() != EQ::versions::ClientVersion::RoF2
	) {
		return;
	}

	RestoreArchivedFieldOfScaleSelections(*client);

	auto &selection = client->GetRewardSelection();

	// A process can stop after the option is durably locked but before the
	// selection row receives its final status. An in-flight entry may already
	// have committed its grant, so quarantine that occurrence as ambiguous.
	// If no entry remains in flight, the per-entry ledger makes replay safe:
	// delivered entries are skipped and explicit failures are retried.
	auto interrupted_ambiguous = database.QueryDatabase(fmt::format(
		"UPDATE character_task_reward_selections AS selections "
		"SET status = 3, "
		"last_error = "
		"'interrupted delivery has an in-flight reward entry' "
		"WHERE selections.character_id = {} "
		"AND selections.status = 0 "
		"AND selections.selected_option_id <> 0 "
		"AND EXISTS ("
		"SELECT 1 FROM character_task_rewards AS entries "
		"WHERE entries.pending_reward_id = selections.pending_reward_id "
		"AND entries.character_id = selections.character_id "
		"AND entries.status = 0"
		")",
		client->CharacterID()
	));
	if (!interrupted_ambiguous.Success()) {
		LogError(
			"Failed to quarantine interrupted selectable task rewards for "
			"character [{}]",
			client->CharacterID()
		);
	}
	else {
		auto interrupted_retryable = database.QueryDatabase(fmt::format(
			"UPDATE character_task_reward_selections "
			"SET status = 2, "
			"last_error = 'resuming an interrupted ledger-safe delivery' "
			"WHERE character_id = {} AND status = 0 "
			"AND selected_option_id <> 0",
			client->CharacterID()
		));
		if (!interrupted_retryable.Success()) {
			LogError(
				"Failed to recover interrupted selectable task rewards for "
				"character [{}]",
				client->CharacterID()
			);
		}
	}

	auto pending = database.QueryDatabase(fmt::format(
		"SELECT pending_reward_id, task_id, accepted_time, source_instance_id, "
		"reward_set_id, selected_option_id, status, progression_count, hide_known_spells "
		"FROM character_task_reward_selections "
		"WHERE character_id = {} AND "
		"((status = 0 AND selected_option_id = 0) OR status = 2) "
		"ORDER BY pending_reward_id LIMIT 100",
		client->CharacterID()
	));
	std::vector<RewardSelectionSession> sessions;
	if (pending.Success()) {
		for (auto row : pending) {
			const auto persisted = ParseTaskRewardSelection(row);
			const auto task = TaskManager::Instance()->GetTaskData(
				static_cast<int>(persisted.task_id)
			);
			const auto reward_set = TaskManager::Instance()->GetTaskRewardSet(
				persisted.task_id
			);
			if (
				!task ||
				task->reward_method != METHODSELECT ||
				!task->has_reward_selection ||
				!reward_set ||
				reward_set->reward_set_id != persisted.reward_set_id
			) {
				LogError(
					"Pending task reward [{}] for character [{}] cannot be "
					"restored because its content definition is unavailable",
					persisted.pending_reward_id,
					client->CharacterID()
				);
				continue;
			}

			auto eligible_set = Tasks::FilterRewardProgression(*reward_set,
				TaskManager::Instance()->GetTaskRewardProgression(persisted.task_id),
				persisted.progression_count);
			if (eligible_set) {
				eligible_set = FilterSpellRewards(*eligible_set, client,
					persisted.hide_known_spells, persisted.selected_option_id);
			}
			if (eligible_set) eligible_set = ApplySodFrozenQuote(*eligible_set, client, persisted.task_id, persisted.source_instance_id);
			if (!eligible_set) {
				LogError("Pending task reward [{}] has no valid progression snapshot",
					persisted.pending_reward_id);
				continue;
			}
			const auto session = BuildTaskRewardSelectionSession(
				*eligible_set,
				persisted.task_id,
				persisted.source_instance_id,
				persisted.pending_reward_id,
				RewardSelectionChannel::Claimable,
				client->GetClassesBits(),
				persisted.selected_option_id
			);
			if (session) {
				if (EQ::RewardSelection::IsCommonOnly(session->reward_set)) {
					if (!client->ClientDataLoaded()) {
						continue;
					}
					const auto result = ClaimRewardSelection(
						client,
						CommonTaskRewardClaim(*session, client->GetClassesBits()));
					if (result != RewardSelectionDeliveryResult::Delivered) {
						LogError(
							"Common-only pending task reward [{}] could not be delivered",
							persisted.pending_reward_id
						);
					}
					continue;
				}
				sessions.push_back(std::move(*session));
				continue;
			}
			LogError(
				"Pending task reward [{}] for character [{}] could not be "
				"presented",
				persisted.pending_reward_id,
				client->CharacterID()
			);
		}
	}
	else {
		LogError(
			"Failed to restore selectable task rewards for character [{}]",
			client->CharacterID()
		);
	}

	selection.ClearSource(
		RewardSelectionChannel::Claimable,
		RewardSelectionSource::Task,
		0,
		sessions.empty()
	);
	if (!sessions.empty()) {
		selection.Open(sessions);
	}
}

RewardSelectionDeliveryResult ClientTaskState::ClaimRewardSelection(
	Client *client,
	const ResolvedRewardSelectionClaim &claim
)
{
	if (
		!client ||
		!TaskManager::Instance() ||
		!client->ClientDataLoaded() ||
		client->ClientVersion() != EQ::versions::ClientVersion::RoF2 ||
		claim.session.source.source != RewardSelectionSource::Task ||
		!claim.session.pending_reward_id ||
		!claim.session.source.source_id ||
		!claim.session.source.source_instance_id ||
		!claim.selected_option_id
	) {
		return RewardSelectionDeliveryResult::RetryableFailure;
	}

	auto selection_result = database.QueryDatabase(fmt::format(
		"SELECT pending_reward_id, task_id, accepted_time, source_instance_id, "
		"reward_set_id, selected_option_id, status, progression_count, hide_known_spells "
		"FROM character_task_reward_selections "
		"WHERE pending_reward_id = {} AND character_id = {} LIMIT 1",
		claim.session.pending_reward_id,
		client->CharacterID()
	));
	if (!selection_result.Success() || selection_result.RowCount() != 1) {
		return RewardSelectionDeliveryResult::RetryableFailure;
	}

	auto persisted = ParseTaskRewardSelection(selection_result.begin());
	if (
		persisted.task_id != claim.session.source.source_id ||
		persisted.source_instance_id !=
			claim.session.source.source_instance_id ||
		persisted.reward_set_id != claim.session.reward_set.reward_set_id
	) {
		return RewardSelectionDeliveryResult::RetryableFailure;
	}

	const auto task = TaskManager::Instance()->GetTaskData(
		static_cast<int>(persisted.task_id)
	);
	const auto reward_set = TaskManager::Instance()->GetTaskRewardSet(persisted.task_id);
	if (
		!task ||
		task->reward_method != METHODSELECT ||
		!task->has_reward_selection ||
		!reward_set ||
		reward_set->reward_set_id != persisted.reward_set_id
	) {
		return RewardSelectionDeliveryResult::RetryableFailure;
	}

	auto eligible_set = Tasks::FilterRewardProgression(*reward_set,
		TaskManager::Instance()->GetTaskRewardProgression(persisted.task_id),
		persisted.progression_count);
	if (eligible_set) {
		eligible_set = FilterSpellRewards(*eligible_set, client,
			persisted.hide_known_spells, persisted.selected_option_id);
	}
	if (eligible_set) eligible_set = ApplySodFrozenQuote(*eligible_set, client, persisted.task_id, persisted.source_instance_id);
	if (!eligible_set) {
		return RewardSelectionDeliveryResult::RetryableFailure;
	}
	const auto expected_rewards = ResolveTaskRewards(
		*eligible_set,
		claim.selected_option_id,
		client->GetClassesBits()
	);
	if (expected_rewards.empty() || expected_rewards.size() != claim.rewards.size()) {
		return RewardSelectionDeliveryResult::RetryableFailure;
	}
	for (size_t i = 0; i < expected_rewards.size(); ++i) {
		if (!RewardSelectionsMatch(expected_rewards[i], claim.rewards[i])) {
			return RewardSelectionDeliveryResult::RetryableFailure;
		}
	}

	if (
		persisted.selected_option_id &&
		persisted.selected_option_id != claim.selected_option_id
	) {
		return RewardSelectionDeliveryResult::RetryableFailure;
	}
	if (persisted.status == TaskRewardSelectionStatus::Delivered) {
		return persisted.selected_option_id == claim.selected_option_id
			? RewardSelectionDeliveryResult::Delivered
			: RewardSelectionDeliveryResult::RetryableFailure;
	}
	if (persisted.status == TaskRewardSelectionStatus::Ambiguous) {
		return RewardSelectionDeliveryResult::Ambiguous;
	}
	if (
		persisted.status == TaskRewardSelectionStatus::Pending &&
		persisted.selected_option_id
	) {
		// A previous process may have stopped after delivery began. Never
		// automatically redeliver a status-zero, already-selected claim.
		return RewardSelectionDeliveryResult::Ambiguous;
	}
	if (
		persisted.status != TaskRewardSelectionStatus::Pending &&
		persisted.status != TaskRewardSelectionStatus::Retryable
	) {
		return RewardSelectionDeliveryResult::RetryableFailure;
	}

	// Reject an owned lore reward before locking the choice or delivering any
	// common XP. A player can then choose another unlocked bone/cash option.
	// Locked retries use their per-entry delivery ledger instead: an item may
	// already have been granted successfully before another entry failed.
	if (!persisted.selected_option_id) {
		for (const auto &reward : expected_rewards) {
			if (reward.type != RewardSelectionRewardType::Item) {
				continue;
			}
			const auto item = database.GetItem(reward.data_id);
			if (!item || client->CheckLoreConflict(item)) {
				client->Message(Chat::Red, "You cannot claim an item you already own in its lore group. Please choose another reward.");
				return RewardSelectionDeliveryResult::RetryableFailure;
			}
		}
	}
	const auto now = static_cast<uint32_t>(std::time(nullptr));
	auto lock = database.QueryDatabase(fmt::format(
		"UPDATE character_task_reward_selections "
		"SET selected_option_id = {}, status = 0, "
		"attempt_count = attempt_count + 1, last_attempt_at = {}, "
		"last_error = '' "
		"WHERE pending_reward_id = {} AND character_id = {} "
		"AND reward_set_id = {} AND hide_known_spells = {} AND "
		"((selected_option_id = 0 AND status = 0) OR "
		"(selected_option_id = {} AND status = 2))",
		claim.selected_option_id,
		now,
		persisted.pending_reward_id,
		client->CharacterID(),
		persisted.reward_set_id,
		persisted.hide_known_spells.value_or(false) ? 1 : 0,
		claim.selected_option_id
	));
	if (!lock.Success() || lock.RowsAffected() == 0) {
		return RewardSelectionDeliveryResult::Ambiguous;
	}

	auto batch_result = RewardSelectionDeliveryResult::Delivered;
	const RewardSelectionDeliveryPolicy policy{
		.experience_source = ExpSource::Task,
		.require_experience_enabled = false,
		.require_quest_experience_rule = false
	};
	for (const auto &reward : expected_rewards) {
		const auto entry_now = static_cast<uint32_t>(std::time(nullptr));
		auto entry_claim = database.QueryDatabase(fmt::format(
			"INSERT IGNORE INTO character_task_rewards "
			"(character_id, pending_reward_id, reward_id, status, "
			"attempt_count, last_attempt_at) "
			"VALUES ({}, {}, {}, 0, 1, {})",
			client->CharacterID(),
			persisted.pending_reward_id,
			reward.entry_id,
			entry_now
		));
		if (!entry_claim.Success()) {
			if (batch_result == RewardSelectionDeliveryResult::Delivered) {
				batch_result = RewardSelectionDeliveryResult::RetryableFailure;
			}
			continue;
		}

		bool owns_entry = entry_claim.RowsAffected() != 0;
		if (!owns_entry) {
			auto existing_entry = database.QueryDatabase(fmt::format(
				"SELECT status FROM character_task_rewards "
				"WHERE character_id = {} AND pending_reward_id = {} "
				"AND reward_id = {} LIMIT 1",
				client->CharacterID(),
				persisted.pending_reward_id,
				reward.entry_id
			));
			if (!existing_entry.Success() || existing_entry.RowCount() != 1) {
				if (batch_result == RewardSelectionDeliveryResult::Delivered) {
					batch_result =
						RewardSelectionDeliveryResult::RetryableFailure;
				}
				continue;
			}

			const auto entry_status = ParseTaskRewardUInt32(
				existing_entry.begin()[0]
			);
			if (entry_status == 1) {
				continue;
			}
			if (entry_status == 0) {
				batch_result = RewardSelectionDeliveryResult::Ambiguous;
				continue;
			}
			if (entry_status != 2) {
				if (batch_result == RewardSelectionDeliveryResult::Delivered) {
					batch_result =
						RewardSelectionDeliveryResult::RetryableFailure;
				}
				continue;
			}

			auto retry_entry = database.QueryDatabase(fmt::format(
				"UPDATE character_task_rewards "
				"SET status = 0, attempt_count = attempt_count + 1, "
				"last_attempt_at = {}, last_error = '' "
				"WHERE character_id = {} AND pending_reward_id = {} "
				"AND reward_id = {} AND status = 2",
				entry_now,
				client->CharacterID(),
				persisted.pending_reward_id,
				reward.entry_id
			));
			owns_entry =
				retry_entry.Success() && retry_entry.RowsAffected() != 0;
			if (!owns_entry) {
				batch_result = RewardSelectionDeliveryResult::Ambiguous;
				continue;
			}
		}

		if (SodRewardQuote::Range(persisted.task_id).maximum &&
			((reward.type==RewardSelectionRewardType::AlternateCurrency && reward.data_id==15) || reward.type==RewardSelectionRewardType::Faction)) {
			const auto result=reward.type==RewardSelectionRewardType::Faction
				? client->GrantSodFaction(persisted.pending_reward_id,reward.entry_id,reward.data_id,static_cast<uint32>(reward.amount))
				: client->GrantSodChronobines(persisted.pending_reward_id,reward.entry_id,static_cast<uint32>(reward.amount));
			if(result==1)continue; // Receipt was committed WITH balance; no second finalization.
			if(result<0)batch_result=RewardSelectionDeliveryResult::Ambiguous;
			else {
				auto retry=database.QueryDatabase(fmt::format("UPDATE character_task_rewards SET status=2,last_error='atomic task reward not committed' WHERE character_id={} AND pending_reward_id={} AND reward_id={} AND status=0",client->CharacterID(),persisted.pending_reward_id,reward.entry_id));
				if(!retry.Success()||retry.RowsAffected()!=1)batch_result=RewardSelectionDeliveryResult::Ambiguous;
				else if(batch_result==RewardSelectionDeliveryResult::Delivered)batch_result=RewardSelectionDeliveryResult::RetryableFailure;
			}
			continue;
		}

		auto grant_result = SodRewardQuote::Range(persisted.task_id).maximum && reward.type==RewardSelectionRewardType::Experience && reward.amount==0
			? RewardSelectionDeliveryResult::Delivered : ClientRewardSelection::GrantReward(*client,reward,policy);
		if(SodRewardQuote::Range(persisted.task_id).maximum && reward.type==RewardSelectionRewardType::Experience && grant_result==RewardSelectionDeliveryResult::Delivered) {
			// Existing native SetEXP may persist level changes before its final
			// Save. Verify the actual character-data write, not Save's legacy
			// unconditional true. Any gap/lost acknowledgement stays ambiguous;
			// the existing owned status-zero receipt forbids automatic replay.
			auto ack=database.QueryDatabase(fmt::format("SELECT exp,aa_exp,aa_points,level FROM character_data WHERE id={}",client->CharacterID()));
			bool same=ack.Success()&&ack.RowCount()==1;
			if(same){auto row=ack.begin();same=SharedTaskAdmission::Number(row[0])==std::optional<uint64_t>(client->GetEXP())&&SharedTaskAdmission::Number(row[1])==std::optional<uint64_t>(client->GetAAXP())&&SharedTaskAdmission::Number(row[2])==std::optional<uint64_t>(client->GetAAPoints())&&SharedTaskAdmission::Number(row[3])==std::optional<uint64_t>(client->GetLevel());}
			if(!same)grant_result=RewardSelectionDeliveryResult::Ambiguous;
		}
		if (grant_result == RewardSelectionDeliveryResult::Delivered) {
			auto finalized = database.QueryDatabase(fmt::format(
				"UPDATE character_task_rewards "
				"SET status = 1, granted_at = {}, last_error = '' "
				"WHERE character_id = {} AND pending_reward_id = {} "
				"AND reward_id = {} AND status = 0",
				static_cast<uint32_t>(std::time(nullptr)),
				client->CharacterID(),
				persisted.pending_reward_id,
				reward.entry_id
			));
			if (!finalized.Success() || finalized.RowsAffected() == 0) {
				batch_result = RewardSelectionDeliveryResult::Ambiguous;
			}
		}
		else if (
			grant_result == RewardSelectionDeliveryResult::RetryableFailure
		) {
			auto failed = database.QueryDatabase(fmt::format(
				"UPDATE character_task_rewards "
				"SET status = 2, last_error = 'delivery API reported failure' "
				"WHERE character_id = {} AND pending_reward_id = {} "
				"AND reward_id = {} AND status = 0",
				client->CharacterID(),
				persisted.pending_reward_id,
				reward.entry_id
			));
			if (!failed.Success() || failed.RowsAffected() == 0) {
				batch_result = RewardSelectionDeliveryResult::Ambiguous;
			}
			else if (batch_result == RewardSelectionDeliveryResult::Delivered) {
				batch_result =
					RewardSelectionDeliveryResult::RetryableFailure;
			}
		}
		else {
			database.QueryDatabase(fmt::format(
				"UPDATE character_task_rewards "
				"SET last_error = 'delivery persistence result was ambiguous' "
				"WHERE character_id = {} AND pending_reward_id = {} "
				"AND reward_id = {} AND status = 0",
				client->CharacterID(),
				persisted.pending_reward_id,
				reward.entry_id
			));
			batch_result = RewardSelectionDeliveryResult::Ambiguous;
		}
	}

	uint32_t final_status =
		static_cast<uint32_t>(TaskRewardSelectionStatus::Delivered);
	const char *last_error = "";
	if (batch_result == RewardSelectionDeliveryResult::RetryableFailure) {
		final_status =
			static_cast<uint32_t>(TaskRewardSelectionStatus::Retryable);
		last_error = "one or more reward deliveries explicitly failed";
	}
	else if (batch_result == RewardSelectionDeliveryResult::Ambiguous) {
		final_status =
			static_cast<uint32_t>(TaskRewardSelectionStatus::Ambiguous);
		last_error = "one or more reward deliveries were ambiguous";
	}

	auto finalized_selection = database.QueryDatabase(fmt::format(
		"UPDATE character_task_reward_selections "
		"SET status = {}, claimed_at = {}, last_error = '{}' "
		"WHERE pending_reward_id = {} AND character_id = {} "
		"AND reward_set_id = {} AND selected_option_id = {} AND status = 0",
		final_status,
		final_status ==
			static_cast<uint32_t>(TaskRewardSelectionStatus::Delivered)
				? static_cast<uint32_t>(std::time(nullptr))
				: 0,
		last_error,
		persisted.pending_reward_id,
		client->CharacterID(),
		persisted.reward_set_id,
		claim.selected_option_id
	));
	if (
		!finalized_selection.Success() ||
		finalized_selection.RowsAffected() == 0
	) {
		return RewardSelectionDeliveryResult::Ambiguous;
	}
	return batch_result;
}

bool ClientTaskState::IsTaskActive(int task_id)
{
	if (m_active_task.task_id == task_id) {
		return true;
	}

	if (m_active_shared_task.task_id == task_id) {
		return true;
	}

	if (m_active_task_count == 0 || task_id == 0) {
		return false;
	}

	for (auto &active_quest : m_active_quests) {
		if (active_quest.task_id == task_id) {
			return true;
		}
	}

	return false;
}

void ClientTaskState::FailTask(Client *client, int task_id)
{
	LogTasks(
		"Failing task for character [{}] task_id [{}] task_count [{}]",
		client->GetCleanName(),
		task_id,
		m_active_task_count
	);


	// type: Task
	if (m_active_task.task_id == task_id) {
		client->SendTaskFailed(task_id, TASKSLOTTASK, TaskType::Task);
		// Remove the task from the client
		client->CancelTask(TASKSLOTTASK, TaskType::Task);
		return;
	}

	// type: Shared Task (failed via world for all members)
	if (m_active_shared_task.task_id == task_id) {
		TaskManager::Instance()->EndSharedTask(*client, task_id, true);
		return;
	}

	if (m_active_task_count == 0) {
		return;
	}

	for (int i = 0; i < MAXACTIVEQUESTS; i++) {
		if (m_active_quests[i].task_id == task_id) {
			client->SendTaskFailed(m_active_quests[i].task_id, i, TaskType::Quest);
			// Remove the task from the client
			client->CancelTask(i, TaskType::Quest);
			return;
		}
	}
}

bool ClientTaskState::IsTaskActivityActive(int task_id, int activity_id)
{
	LogTasks("task_id [{}] activity_id [{}]", task_id, activity_id);

	// Quick sanity check
	if (activity_id < 0) {
		return false;
	}
	if (m_active_task_count == 0 && m_active_task.task_id == TASKSLOTEMPTY &&
		m_active_shared_task.task_id == TASKSLOTEMPTY) {
		return false;
	}

	int  active_task_index = -1;
	auto task_type         = TaskType::Task;
	if (m_active_task.task_id == task_id) {
		active_task_index = TASKSLOTTASK;
	}
	if (m_active_shared_task.task_id == task_id) {
		task_type         = TaskType::Shared;
		active_task_index = TASKSLOTSHAREDTASK;
	}

	if (active_task_index == -1) {
		for (int i = 0; i < MAXACTIVEQUESTS; i++) {
			if (m_active_quests[i].task_id == task_id) {
				active_task_index = i;
				task_type         = TaskType::Quest;
				break;
			}
		}
	}

	// The client does not have this task
	if (active_task_index == -1) {
		return false;
	}

	auto info = GetClientTaskInfo(task_type, active_task_index);

	if (info == nullptr) {
		return false;
	}

	const auto task_data = TaskManager::Instance()->GetTaskData(info->task_id);
	if (!task_data) {
		return false;
	}

	// The activity_id is out of range
	if (activity_id >= task_data->activity_count) {
		return false;
	}

	LogTasks(
		"(Update) task_id [{}] activity_id [{}] activity_state [{}]",
		task_id,
		activity_id,
		info->activity[activity_id].activity_state
	);

	return (info->activity[activity_id].activity_state == ActivityActive);
}

void ClientTaskState::UpdateTaskActivity(
	Client *client,
	int task_id,
	int activity_id,
	int count,
	bool ignore_quest_update /*= false*/)
{
	LogTasks(
		"[UpdateTaskActivity] Increment done count (pre) on UpdateTaskActivity task_id [{}] activity_id [{}] count [{}]",
		task_id,
		activity_id,
		count
	);

	// Quick sanity check
	if (activity_id < 0 || (m_active_task_count == 0 && m_active_task.task_id == TASKSLOTEMPTY &&
							m_active_shared_task.task_id == TASKSLOTEMPTY)) {
		return;
	}

	int  active_task_index = -1;
	auto type              = TaskType::Task;

	if (m_active_task.task_id == task_id) {
		active_task_index = TASKSLOTTASK;
	}
	if (m_active_shared_task.task_id == task_id) {
		type              = TaskType::Shared;
		active_task_index = TASKSLOTSHAREDTASK;
	}

	if (active_task_index == -1) {
		for (int i = 0; i < MAXACTIVEQUESTS; i++) {
			if (m_active_quests[i].task_id == task_id) {
				active_task_index = i;
				type              = TaskType::Quest;
				break;
			}
		}
	}

	// The client does not have this task
	if (active_task_index == -1) {
		return;
	}

	auto info = GetClientTaskInfo(type, active_task_index);
	if (info == nullptr) {
		return;
	}

	const auto task_data = TaskManager::Instance()->GetTaskData(info->task_id);
	if (!task_data) {
		return;
	}

	// The activity_id is out of range
	if (activity_id >= task_data->activity_count) {
		return;
	}

	// The activity_information is not currently active
	if (info->activity[activity_id].activity_state == ActivityHidden) {
		return;
	}

	LogTasks(
		"[UpdateTaskActivity] Increment done count (done) on UpdateTaskActivity task_id [{}] activity_id [{}] count [{}]",
		task_id,
		activity_id,
		count
	);

	IncrementDoneCount(client, task_data, active_task_index, activity_id, count, ignore_quest_update);
}

void ClientTaskState::ResetTaskActivity(Client *client, int task_id, int activity_id)
{
	LogTasks(
		"[ResetTaskActivity] (pre) client [{}] task_id [{}] activity_id [{}]",
		client->GetCleanName(),
		task_id,
		activity_id
	);

	// Quick sanity check
	if (activity_id < 0 || (m_active_task_count == 0 && m_active_task.task_id == TASKSLOTEMPTY &&
							m_active_shared_task.task_id == TASKSLOTEMPTY)) {
		return;
	}

	int  active_task_index = -1;
	auto type              = TaskType::Task;
	if (m_active_task.task_id == task_id) {
		active_task_index = TASKSLOTTASK;
	}
	if (m_active_shared_task.task_id == task_id) {
		type              = TaskType::Shared;
		active_task_index = TASKSLOTSHAREDTASK;
	}

	if (active_task_index == -1) {
		for (int i = 0; i < MAXACTIVEQUESTS; i++) {
			if (m_active_quests[i].task_id == task_id) {
				active_task_index = i;
				type              = TaskType::Quest;
				break;
			}
		}
	}

	// The client does not have this task
	if (active_task_index == -1) {
		return;
	}

	auto info = GetClientTaskInfo(type, active_task_index);
	if (info == nullptr) {
		return;
	}

	const auto task_data = TaskManager::Instance()->GetTaskData(info->task_id);
	if (!task_data) {
		return;
	}

	// The activity_id is out of range
	if (activity_id >= task_data->activity_count) {
		return;
	}

	// The activity_information is not currently active
	if (info->activity[activity_id].activity_state == ActivityHidden) {
		return;
	}

	LogTasks(
		"[ResetTaskActivity] (IncrementDoneCount) client [{}] task_id [{}] activity_id [{}]",
		client->GetCleanName(),
		task_id,
		activity_id
	);

	IncrementDoneCount(
		client,
		task_data,
		active_task_index,
		activity_id,
		(info->activity[activity_id].done_count * -1),
		false
	);
}

bool ClientTaskState::CompleteTask(Client *c, uint32 task_id)
{
	const auto task_data = TaskManager::Instance()->GetTaskData(task_id);
	if (!task_data) {
		return false;
	}

	for (
		int activity_id = 0;
		activity_id < TaskManager::Instance()->GetActivityCount(task_id);
		activity_id++
	) {
		c->UpdateTaskActivity(
			task_id,
			activity_id,
			task_data->activity_information[activity_id].goal_count
		);
	}

	return true;
}

bool ClientTaskState::UncompleteTask(int task_id)
{
	return std::erase_if(
		m_completed_tasks,
		[&](const CompletedTaskInformation& task) {
			return task.task_id == task_id;
		}
	);
}

void ClientTaskState::ShowClientTaskInfoMessage(ClientTaskInformation *task, Client *c)
{
	const auto task_data = TaskManager::Instance()->GetTaskData(task->task_id);

	c->Message(Chat::White, "------------------------------------------------");
	c->Message(
		Chat::White,
		fmt::format(
			"Task {} | Title: {} ID: {} Type: {} | {}",
			task->slot,
			task_data->title,
			task->task_id,
			Tasks::GetTaskTypeDescription(task_data->type),
			Saylink::Create(
				fmt::format(
					"#task complete {}",
					task->task_id
				),
				false,
				"Complete"
			)
		).c_str()
	);
	c->Message(Chat::White, "------------------------------------------------");
	c->Message(
		Chat::White,
		fmt::format(
			"Description | {}",
			task_data->description
		).c_str()
	);

	for (int activity_id = 0; activity_id < TaskManager::Instance()->GetActivityCount(task->task_id); activity_id++) {
		std::vector<std::string> update_increments = { "1", "5", "10", "20", "50" };
		std::vector<std::string> update_saylinks;

		for (auto &increment: update_increments) {
			auto task_update_saylink = Saylink::Silent(
				fmt::format(
					"#task update {} {} {}",
					task->task_id,
					task->activity[activity_id].activity_id,
					increment
				),
				increment
			);

			update_saylinks.push_back(task_update_saylink);
		}

		c->Message(
			Chat::White,
			fmt::format(
				"Activity {} | Count: {} State: {} ({}) [{}]",
				task->activity[activity_id].activity_id,
				task->activity[activity_id].done_count,
				task->activity[activity_id].activity_state,
				Tasks::GetActivityStateDescription(task->activity[activity_id].activity_state),
				Strings::Implode(" | ", update_saylinks)
			).c_str()
		);
	}
}

void ClientTaskState::ShowClientTasks(Client* who, Client *to)
{
	to->SendChatLineBreak();

	to->Message(
		Chat::White,
		fmt::format(
			"Task Information for {}",
			to->GetTargetDescription(who, TargetDescriptionType::UCSelf)
		).c_str()
	);

	if (m_active_task.task_id != TASKSLOTEMPTY) {
		ShowClientTaskInfoMessage(&m_active_task, to);
	}

	if (m_active_shared_task.task_id != TASKSLOTEMPTY) {
		ShowClientTaskInfoMessage(&m_active_shared_task, to);
	}

	for (auto &active_quest : m_active_quests) {
		if (active_quest.task_id == TASKSLOTEMPTY) {
			continue;
		}

		ShowClientTaskInfoMessage(&active_quest, to);
	}

	to->SendChatLineBreak();
}

// TODO: Shared Task
int ClientTaskState::TaskTimeLeft(int task_id)
{

	// type "task"
	if (m_active_task.task_id == task_id) {
		int time_now = time(nullptr);

		const auto task_data = TaskManager::Instance()->GetTaskData(task_id);
		if (!task_data) {
			return -1;
		}

		if (!task_data->duration) {
			return -1;
		}

		int time_left = (m_active_task.accepted_time + task_data->duration - time_now);

		return (time_left > 0 ? time_left : 0);
	}

	// type "shared task"
	if (m_active_shared_task.task_id == task_id) {
		int time_now = time(nullptr);

		const auto task_data = TaskManager::Instance()->GetTaskData(task_id);
		if (!task_data) {
			return -1;
		}

		if (!task_data->duration) {
			return -1;
		}

		int time_left = (m_active_shared_task.accepted_time + task_data->duration - time_now);

		return (time_left > 0 ? time_left : 0);
	}

	if (m_active_task_count == 0) {
		return -1;
	}

	for (auto &active_quest : m_active_quests) {
		if (active_quest.task_id != task_id) {
			continue;
		}

		int time_now = time(nullptr);

		const auto task_data = TaskManager::Instance()->GetTaskData(active_quest.task_id);
		if (!task_data) {
			return -1;
		}

		if (!task_data->duration) {
			return -1;
		}

		int time_left = (active_quest.accepted_time + task_data->duration - time_now);

		// If Timeleft is negative, return 0, else return the number of seconds left

		return (time_left > 0 ? time_left : 0);
	}

	return -1;
}

bool ClientTaskState::IsTaskCompleted(int task_id, Client *c)
{
	if (!RuleB(TaskSystem, RecordCompletedTasks)) {
		return false;
	}

	for (const auto& e : m_completed_tasks) {
		LogTasks("Comparing completed task [{}] with [{}]", e.task_id, task_id);
		if (e.task_id == task_id) {
			return true;
		}
	}

	if (c) {
		for (auto &e: c->GetCompletedSharedTasks()) {
			if (e == task_id) {
				return true;
			}
		}
	}

	return false;
}

bool ClientTaskState::AreTasksCompleted(const std::vector<int>& task_ids)
{
	if (!RuleB(TaskSystem, RecordCompletedTasks)) {
		return false;
	}

	for (const auto& e : task_ids) {
		if (!IsTaskCompleted(e)) {
			return false;
		}
	}

	return true;
}

bool ClientTaskState::TaskOutOfTime(TaskType task_type, int index)
{
	// Returns true if the Task in the specified slot has a time limit that has been exceeded.
	auto info = GetClientTaskInfo(task_type, index);
	if (info == nullptr) {
		return false;
	}

	// make sure the task_id is at least maybe in our array
	if (info->task_id <= 0) {
		return false;
	}

	int time_now = time(nullptr);
	const auto task_data = TaskManager::Instance()->GetTaskData(info->task_id);
	if (!task_data) {
		return false;
	}

	return (task_data->duration && (info->accepted_time + task_data->duration <= time_now));
}

void ClientTaskState::TaskPeriodicChecks(Client *client)
{
	if (m_active_shared_task.task_id == 920251) DodhLongshadowSource::RetryPendingNote(*client);
	DodhLongshadowTravel::RecordArrival(*client);
	RetryCompletedSelectableRewards(client);

	// shared task expiration is handled by world

	// type "task"
	if (m_active_task.task_id != TASKSLOTEMPTY) {
		if (TaskOutOfTime(TaskType::Task, TASKSLOTTASK)) {
			// Send Red Task Failed Message
			client->SendTaskFailed(m_active_task.task_id, TASKSLOTTASK, TaskType::Task);
			// Remove the task from the client
			client->CancelTask(TASKSLOTTASK, TaskType::Task);
			// It is a conscious decision to only fail one task per call to this method,
			// otherwise the player will not see all the failed messages where multiple
			// tasks fail at the same time.
			return;
		}
	}

	if (m_active_task_count == 0) {
		return;
	}

	// Check for tasks that have failed because they have not been completed in the specified time
	//
	for (int task_index = 0; task_index < MAXACTIVEQUESTS; task_index++) {
		if (m_active_quests[task_index].task_id == TASKSLOTEMPTY) {
			continue;
		}

		if (TaskOutOfTime(TaskType::Quest, task_index)) {
			// Send Red Task Failed Message
			client->SendTaskFailed(m_active_quests[task_index].task_id, task_index, TaskType::Quest);
			// Remove the task from the client
			client->CancelTask(task_index, TaskType::Quest);
			// It is a conscious decision to only fail one task per call to this method,
			// otherwise the player will not see all the failed messages where multiple
			// tasks fail at the same time.
			break;
		}
	}
}

bool ClientTaskState::IsTaskActivityCompleted(TaskType task_type, int index, int activity_id)
{
	switch (task_type) {
		case TaskType::Task:
			if (index != TASKSLOTTASK) {
				return false;
			}
			return m_active_task.activity[activity_id].activity_state == ActivityCompleted;
		case TaskType::Shared:
			if (index != TASKSLOTSHAREDTASK) {
				return false;
			}
			return m_active_shared_task.activity[activity_id].activity_state == ActivityCompleted;
		case TaskType::Quest:
			if (index < MAXACTIVEQUESTS) {
				return m_active_quests[index].activity[activity_id].activity_state == ActivityCompleted;
			}
		default:
			return false;
	}

}

// should we be defaulting to hidden?
ActivityState ClientTaskState::GetTaskActivityState(TaskType task_type, int index, int activity_id)
{
	ActivityState return_state = ActivityHidden;
	switch (task_type) {
		case TaskType::Task:
			if (index != TASKSLOTTASK) {
				return_state = ActivityHidden;
				break;
			}
			return_state = m_active_task.activity[activity_id].activity_state;
			break;
		case TaskType::Shared:
			if (index != TASKSLOTSHAREDTASK) {
				return_state = ActivityHidden;
				break;
			}
			return_state = m_active_shared_task.activity[activity_id].activity_state;
			break;
		case TaskType::Quest:
			if (index < MAXACTIVEQUESTS) {
				return_state = m_active_quests[index].activity[activity_id].activity_state;
				break;
			}
			break;
		default:
			return_state = ActivityHidden;
	}

	LogTasksDetail(
		"-- task_type [{}] ({}) index [{}] activity_id [{}] activity_state [{}] ({})",
		Tasks::GetTaskTypeIdentifier(task_type),
		Tasks::GetTaskTypeDescription(task_type),
		index,
		activity_id,
		Tasks::GetActivityStateIdentifier(return_state),
		Tasks::GetActivityStateDescription(return_state)
	);

	return return_state;
}

int ClientTaskState::GetTaskActivityDoneCount(TaskType task_type, int index, int activity_id)
{
	switch (task_type) {
		case TaskType::Task:
			if (index != TASKSLOTTASK) {
				return 0;
			}
			return m_active_task.activity[activity_id].done_count;
		case TaskType::Shared:
			if (index != TASKSLOTSHAREDTASK) {
				return 0;
			}
			return m_active_shared_task.activity[activity_id].done_count;
		case TaskType::Quest:
			if (index < MAXACTIVEQUESTS) {
				return m_active_quests[index].activity[activity_id].done_count;
			}
		default:
			return 0;
	}
}

int ClientTaskState::GetTaskActivityDoneCountFromTaskID(int task_id, int activity_id)
{

	// type "task"
	if (m_active_task.task_id == task_id) {
		return m_active_task.activity[activity_id].done_count;
	}

	// type "shared"
	if (m_active_shared_task.task_id == task_id) {
		return m_active_shared_task.activity[activity_id].done_count;
	}

	int active_task_index = -1;

	for (int task_index = 0; task_index < MAXACTIVEQUESTS; task_index++) {
		if (m_active_quests[task_index].task_id == task_id) {
			active_task_index = task_index;
			break;
		}
	}

	if (active_task_index == -1) {
		return 0;
	}

	if (m_active_quests[active_task_index].activity[activity_id].done_count) {
		return m_active_quests[active_task_index].activity[activity_id].done_count;
	}
	else {
		return 0;
	}
}

int ClientTaskState::GetTaskStartTime(TaskType task_type, int index)
{
	switch (task_type) {
		case TaskType::Task:
			return m_active_task.accepted_time;
		case TaskType::Quest:
			return m_active_quests[index].accepted_time;
		case TaskType::Shared:
			return m_active_shared_task.accepted_time;
		default:
			return -1;
	}
}

void ClientTaskState::CancelAllTasks(Client *client)
{

	// This method exists solely to be called during #task reloadall
	// It removes tasks from the in-game client state ready for them to be
	// resent to the client, in case an updated task fails to load

	// task
	// these cancels lock up the client for some reason
	CancelTask(client, TASKSLOTTASK, TaskType::Task, false);
	m_active_task.task_id = TASKSLOTEMPTY;

	// shared task
	client->m_requested_shared_task_removal = true;
	CancelTask(client, TASKSLOTSHAREDTASK, TaskType::Shared, false);
	client->m_requested_shared_task_removal = false;
	m_active_shared_task.task_id = TASKSLOTEMPTY;

	// "quests"
	for (int task_index = 0; task_index < MAXACTIVEQUESTS; task_index++)
		if (m_active_quests[task_index].task_id != TASKSLOTEMPTY) {
			CancelTask(client, task_index, TaskType::Quest, false);
			m_active_quests[task_index].task_id = TASKSLOTEMPTY;
		}
}

void ClientTaskState::CancelTask(Client *c, int sequence_number, TaskType task_type, bool remove_from_db)
{
	LogTasks("CancelTask");

	// shared task middleware
	// intercept and pass to world first before processing normally
	if (!c->m_requested_shared_task_removal && task_type == TaskType::Shared && m_active_shared_task.task_id != 0) {

		// struct
		auto pack = new ServerPacket(ServerOP_SharedTaskQuit, sizeof(ServerSharedTaskQuit_Struct));
		auto *r   = (ServerSharedTaskQuit_Struct *) pack->pBuffer;

		// fill
		r->requested_character_id = c->CharacterID();
		r->task_id                = m_active_shared_task.task_id;
		r->remove_from_db         = remove_from_db;

		// send
		worldserver.SendPacket(pack);
		safe_delete(pack);

		return;
	}

	// packet
	auto outapp = new EQApplicationPacket(OP_CancelTask, sizeof(CancelTask_Struct));

	// fill
	auto *cts = (CancelTask_Struct *) outapp->pBuffer;
	cts->SequenceNumber = sequence_number;
	cts->type           = static_cast<uint32>(task_type);

	// send
	c->QueuePacket(outapp);
	safe_delete(outapp);

	// persistence
	if (remove_from_db) {
		RemoveTask(c, sequence_number, task_type);
		m_has_explore_task = HasExploreTask(c);
	}
}

void ClientTaskState::KickPlayersSharedTask(Client* client)
{
	uint32_t pack_size = sizeof(ServerSharedTaskKickPlayers_Struct);
	auto pack = std::make_unique<ServerPacket>(ServerOP_SharedTaskKickPlayers, pack_size);
	auto buf = reinterpret_cast<ServerSharedTaskKickPlayers_Struct*>(pack->pBuffer);

	buf->source_character_id = client->CharacterID();
	buf->task_id             = m_active_shared_task.task_id;

	worldserver.SendPacket(pack.get());
}

void ClientTaskState::RemoveTask(Client *client, int sequence_number, TaskType task_type)
{
	int character_id = client->CharacterID();
	Log(Logs::General, Logs::Tasks, "ClientTaskState Cancel Task %i ", sequence_number);

	int task_id = -1;
	switch (task_type) {
		case TaskType::Task:
			if (sequence_number == TASKSLOTTASK) {
				task_id = m_active_task.task_id;
			}
			break;
		case TaskType::Quest:
			if (sequence_number < MAXACTIVEQUESTS) {
				task_id = m_active_quests[sequence_number].task_id;
			}
			break;
		case TaskType::Shared:
			if (sequence_number == TASKSLOTSHAREDTASK) {
				task_id = m_active_shared_task.task_id;
			}
			break;
		default:
			break;
	}

	auto* const fire_removal = FirePersonalOccurrenceSource::ClaimOriginalRemoval(
		client, task_id, sequence_number, task_type
	);
	const auto fire_activities_removed = CharacterActivitiesRepository::DeleteWhere(
		database,
		fmt::format("charid = {} AND taskid = {}", character_id, task_id)
	);

	const auto fire_tasks_removed = CharacterTasksRepository::DeleteWhere(
		database,
		fmt::format("charid = {} AND taskid = {} AND type = {}", character_id, task_id, static_cast<int>(task_type))
	);

	const auto removed_task = TaskManager::Instance()
		? TaskManager::Instance()->GetTaskData(task_id)
		: nullptr;
	bool fire_pointer_removed = false;
	if (removed_task && removed_task->reward_method == METHODSELECT) {
		const auto fire_pointer_result = database.QueryDatabase(fmt::format(
			"DELETE FROM character_task_reward_instances "
			"WHERE character_id = {} AND task_id = {}",
			character_id,
			task_id
		));
		fire_pointer_removed = fire_pointer_result.Success() && fire_pointer_result.RowsAffected() == 1;
	}

	switch (task_type) {
		case TaskType::Task:
			m_active_task.task_id = TASKSLOTEMPTY;
			break;
		case TaskType::Shared:
			m_active_shared_task.task_id = TASKSLOTEMPTY;
			break;
		case TaskType::Quest:
			m_active_quests[sequence_number].task_id = TASKSLOTEMPTY;
			m_active_task_count--;
			break;
		default:
			break;
	}
	FirePersonalOccurrenceSource::ObserveOriginalRemoval(
		fire_removal, fire_activities_removed, fire_tasks_removed, fire_pointer_removed,
		fire_removal && task_type == TaskType::Quest && sequence_number >= 0 &&
		sequence_number < MAXACTIVEQUESTS && m_active_quests[sequence_number].task_id == TASKSLOTEMPTY
	);
}

void ClientTaskState::RemoveTaskByTaskID(Client *client, uint32 task_id)
{
	switch (TaskManager::Instance()->GetTaskType(task_id)) {
		case TaskType::Task: {
			if (m_active_task.task_id == task_id) {
				LogTasks("RemoveTaskByTaskID found Task [{}]", task_id);
				CancelTask(client, TASKSLOTTASK, TaskType::Task, true);
			}
			break;
		}
		case TaskType::Shared: {
			if (m_active_shared_task.task_id == task_id) {
				LogTasks("RemoveTaskByTaskID found Shared Task [{}]", task_id);
				CancelTask(client, TASKSLOTSHAREDTASK, TaskType::Shared, true);
			}
			break;
		}
		case TaskType::Quest: {
			for (int active_quest = 0; active_quest < MAXACTIVEQUESTS; active_quest++) {
				if (m_active_quests[active_quest].task_id == task_id) {
					LogTasks("RemoveTaskByTaskID found Quest [{}] at index [{}]", task_id, active_quest);
					CancelTask(client, active_quest, TaskType::Quest, true);
				}
			}
		}
		default: {
			break;
		}
	}
}

void ClientTaskState::AcceptNewTask(
	Client *client,
	int task_id,
	int npc_entity_id,
	time_t accept_time,
	bool enforce_level_requirement
)
{
	uint64_t fungal_actual_reserved_occurrence=0;
	auto* const fire_acceptance = ClaimFirePersonalAcceptance(client, task_id, npc_entity_id);
	if (task_id < 0) {
		client->Message(Chat::Red, "Task system not functioning, or task_id %i out of range.", task_id);
		return;
	}

	const auto task = TaskManager::Instance()->GetTaskData(task_id);
	if (!task) {
		client->Message(Chat::Red, "Invalid task_id %i", task_id);
		return;
	}
	if (
		task->reward_method == METHODSELECT &&
		(
			client->ClientVersion() !=
				EQ::versions::ClientVersion::RoF2 ||
			!task->has_reward_selection
		)
	) {
		LogTasks(
			"Client [{}] on client [{}] attempted to accept unavailable "
			"METHODSELECT task [{}] (valid reward set [{}])",
			client->GetName(),
			static_cast<int>(client->ClientVersion()),
			task_id,
			task->has_reward_selection
		);
		client->Message(
			Chat::Red,
			"This task's selectable rewards are not available."
		);
		return;
	}

	// SoD progression activation applies to every NEW request or admission,
	// never to an earned completion or existing membership reload. Fails closed
	// while the matching SodProgression rule is off.
	if (!SodProgression::MayStartOrJoinTask(content_db, task_id)) {
		return;
	}

	// Recheck the original requester's durable prerequisites before any shared
	// request is sent to World. World-confirmed participant delivery
	// deliberately does not inherit requester-only requirements.
	if (SodProgression::RequiresActivationGate(task_id) &&
		!(client->m_requesting_shared_task && task->type == TaskType::Shared)) {
		auto *giver = entity_list.GetNPCByID(npc_entity_id);
		if (!giver || !client->CanRequestSodTask(task_id, giver->GetNPCTypeID())) {
			return;
		}
	}
	if (UnderfootProgression::RequestRequiringProof(task_id) &&
		!client->m_requesting_shared_task &&
		!client->CanRequestUnderfootMission(task_id, entity_list.GetNPCByID(npc_entity_id))) {
		return;
	}

	if (
		task->reward_method == METHODSELECT &&
		task->type == TaskType::Shared &&
		!client->m_requesting_shared_task &&
		m_active_shared_task.task_id == TASKSLOTEMPTY
	) {
		const auto reward_accepted_time = static_cast<uint32_t>(
			std::max(static_cast<int>(accept_time), 0)
		);
		if (!ReserveTaskRewardInstance(
			client->CharacterID(),
			task_id,
			reward_accepted_time
		)) {
			LogError(
				"Failed to reserve selectable reward identity before shared "
				"task [{}] coordination for character [{}]",
				task_id,
				client->CharacterID()
			);
			client->Message(
				Chat::Red,
				"This task's selectable reward could not be prepared. Please try again."
			);
			return;
		}
	}

	// Authored Depths of Darkhollow requester gate. A managed task is only
	// offered by its exact authored giver, and only when the requester's
	// faction/completion prerequisites are proven. Missing givers, missing
	// rows and failed queries all deny. World->zone confirmations are exempt.
	if (!client->m_requesting_shared_task && task->type == TaskType::Shared) {
		auto *giver = entity_list.GetNPCByID(npc_entity_id);
		if (DodhLongshadowAdmission::Managed(task_id) &&
		    (!zone || !giver || giver->GetDepop() || giver->GetHP() <= 0 ||
		     !DodhLongshadowAdmission::Requester(zone->GetZoneID(), zone->GetInstanceVersion(),
		         zone->GetInstanceID(), giver->GetNPCTypeID(), giver->GetSpawnPointID()) ||
		     !DodhLongshadowAdmission::EarnedPrerequisites(database, task_id, client->CharacterID()))) {
			return;
		}
		if (DodhBellfastAdmission::Managed(task_id) &&
		    (!zone || !giver || giver->GetDepop() || giver->GetHP() <= 0 ||
		     client->IsSpiritShrouded() ||
		     !DodhBellfastAdmission::Requester(zone->GetZoneID(), zone->GetInstanceVersion(),
		         zone->GetInstanceID(), giver->GetNPCTypeID(), giver->GetSpawnPointID()) ||
		     !DodhBellfastAdmission::EarnedPrerequisites(database, task_id, client->CharacterID()))) {
			return;
		}
	}

	// shared task
	// intercept and pass to world first before processing normally
	if (!client->m_requesting_shared_task && task->type == TaskType::Shared) {
		LogTasksDetail(
			"Initiating shared_task request | task_id [{}] character_id [{}] name [{}]",
			task_id,
			client->CharacterID(),
			client->GetCleanName()
		);

		ServerSharedTaskRequest_Struct request{};
		request.requested_character_id = client->CharacterID();
		request.requested_task_id      = task_id;
		request.requested_npc_entity_id = static_cast<uint32_t>(npc_entity_id);
		// Proof-gated Underfoot missions carry a native request proof the Zone builds
		// from its own zone, instance and giver state; World revalidates it.
		if (UnderfootProgression::RequestRequiringProof(task_id)) {
			const auto *giver = entity_list.GetNPCByID(npc_entity_id);
			if (npc_entity_id <= 0 || !client->CanRequestUnderfootMission(task_id, giver)) {
				return;
			}
			const UnderfootProgression::RequestProof proof{
				static_cast<uint32_t>(task_id), client->CharacterID(), request.requested_npc_entity_id,
				giver->GetNPCTypeID(), giver->GetSpawnPointID(), zone->GetZoneID(),
				static_cast<uint32_t>(zone->GetInstanceVersion()), zone->GetInstanceID()
			};
			auto pack = new ServerPacket(ServerOP_SharedTaskRequest, sizeof(request) + sizeof(proof));
			std::memcpy(pack->pBuffer, &request, sizeof(request));
			std::memcpy(pack->pBuffer + sizeof(request), &proof, sizeof(proof));
			worldserver.SendPacket(pack);
			safe_delete(pack);
			return;
		}

		FireSharedCorrelation::Trailer fire_origin;
		if (!FirePersonalOccurrenceSource::SharedSuccessorNative::Stamp(*client,request,fire_origin)) return;
		const bool correlated=fire_origin.source_occurrence!=0;
		const auto sod=SodRewardQuote::Shared(task_id)?SodAdmission::Observe(*client,task_id):std::nullopt;
		if(SodRewardQuote::Shared(task_id)&&!sod){
			client->Message(Chat::Red,(task_id==920193||SodProgression::IsFieldOfScaleSharedTask(task_id))?"This task requires one to six eligible players and active mercenaries.":"This task requires three to six eligible players and active mercenaries.");
			return;
		}
		if(sod && !SodMessageAdmission::BindNonce(*client,*sod))return;
		// struct
		auto pack = new ServerPacket(ServerOP_SharedTaskRequest, sizeof(ServerSharedTaskRequest_Struct)+(correlated?sizeof(fire_origin):0)+(sod?sizeof(SodAdmission::Proof):0));
		auto *r   = (ServerSharedTaskRequest_Struct *) pack->pBuffer;

		// fill
		r->requested_character_id = client->CharacterID();
		r->requested_task_id      = task_id;
		r->requested_npc_entity_id  = npc_entity_id;
		if(correlated) std::memcpy(pack->pBuffer+sizeof(ServerSharedTaskRequest_Struct),&fire_origin,sizeof(fire_origin));
		if(sod) std::memcpy(pack->pBuffer+sizeof(ServerSharedTaskRequest_Struct)+(correlated?sizeof(fire_origin):0),&*sod,sizeof(*sod));

		// send
		worldserver.SendPacket(pack);
		safe_delete(pack);

		return;
	}

	const bool world_shared_confirmation = task->type == TaskType::Shared && client->m_requesting_shared_task;
	// A message requester still owns the original inventory hold when World
	// confirms admission. Its normal LoadClientTaskState reload is fenced, so
	// retain the canonical identity here without bypassing that inventory fence.
	std::optional<TaskSharedRewardIdentity::Run> message_admitted_run;
	if (world_shared_confirmation && SodMessageAdmission::Task(task_id)) {
		message_admitted_run = TaskSharedRewardIdentity::ReadRun(database, client->CharacterID(), task_id);
		if (!message_admitted_run || message_admitted_run->accepted_time != accept_time) {
			LogError("Unable to verify original message shared admission for character [{}] task [{}]", client->CharacterID(), task_id);
			return;
		}
	}

	bool max_tasks = false;

	switch (task->type) {
		case TaskType::Task:
			if (m_active_task.task_id != TASKSLOTEMPTY) {
				max_tasks = true;
			}
			break;
		case TaskType::Shared: // TODO: shared tasks
			if (m_active_shared_task.task_id != TASKSLOTEMPTY) {
				max_tasks = true;
			}
			break;
		case TaskType::Quest:
			if (m_active_task_count == MAXACTIVEQUESTS) {
				max_tasks = true;
			}
			break;
		default:
			break;
	}

	if (max_tasks) {
		client->MessageString(Chat::Yellow, MAX_ACTIVE_TASKS, ".", ".", client->GetName());
		return;
	}

	// only Quests can have more than one, so don't need to check others
	if (task->type == TaskType::Quest) {
		for (auto &active_quest : m_active_quests) {
			if (active_quest.task_id == task_id) {
				// live doesn't have an eqstr for it but this seems to be the string used for this scenario
				client->Message(Chat::Yellow, "You are already working on a task for this person, you must finish it before asking for another.");
				return;
			}
		}
	}

	if (!TaskManager::Instance()->MeetsSpellExchangeRequirements(client, task_id)) {
		client->Message(Chat::Red, "You do not meet this spell exchange's language or faction requirements.");
		return;
	}

	if (!world_shared_confirmation && enforce_level_requirement && !TaskManager::Instance()->ValidateLevel(task_id, client->GetLevel())) {
		client->MessageString(Chat::Yellow, TASK_NOT_RIGHT_LEVEL);
		return;
	}

	if (!TaskManager::Instance()->IsTaskRepeatable(task_id) && IsTaskCompleted(task_id)) {
		return;
	}

	// solo task timer lockout validation
	if (task->type != TaskType::Shared)
	{
		auto task_timers = CharacterTaskTimersRepository::GetWhere(database, fmt::format(
			SQL(
				character_id = {}
				AND (task_id = {}
					OR (timer_group > 0 AND timer_type = {} AND timer_group = {})
					OR (timer_group > 0 AND timer_type = {} AND timer_group = {}))
				AND expire_time > NOW() ORDER BY timer_type ASC LIMIT 1
			),
			client->CharacterID(),
			task_id,
			static_cast<int>(TaskTimerType::Replay),
			task->replay_timer_group,
			static_cast<int>(TaskTimerType::Request),
			task->request_timer_group
		));

		if (!task_timers.empty())
		{
			auto timer_type = static_cast<TaskTimerType>(task_timers.front().timer_type);
			auto seconds = task_timers.front().expire_time - std::time(nullptr);
			auto days  = fmt::format_int(seconds / 86400).str();
			auto hours = fmt::format_int((seconds / 3600) % 24).str();
			auto mins  = fmt::format_int((seconds / 60) % 60).str();

			// these solo task messages are in SharedTaskMessage for convenience
			if (timer_type == TaskTimerType::Replay)
			{
				client->MessageString(Chat::Red, TaskStr::ASSIGN_REPLAY_TIMER, days.c_str(), hours.c_str(), mins.c_str());
			}
			else if (timer_type == TaskTimerType::Request)
			{
				auto eqstr = TaskStr::Get(TaskStr::ASSIGN_REQUEST_TIMER);
				client->Message(Chat::Red, fmt::format(fmt::runtime(eqstr), days, hours, mins).c_str());
			}

			return;
		}
	}

	// We do it this way, because when the Client cancels a task, it retains the sequence number of the remaining
	// tasks in it's window, until something causes the TaskDescription packets to be sent again. We could just
	// resend all the active task data to the client when it cancels a task, but that could be construed as a
	// waste of bandwidth.
	//
	ClientTaskInformation *active_slot = nullptr;
	switch (task->type) {
		case TaskType::Task:
			active_slot = &m_active_task;
			break;

		case TaskType::Shared:
			active_slot = &m_active_shared_task;
			break;

		case TaskType::Quest:
			for (int task_index = 0; task_index < MAXACTIVEQUESTS; task_index++) {
				Log(Logs::General, Logs::Tasks,
					"ClientTaskState Looking for free slot in slot %i, found task_id of %i", task_index,
					m_active_quests[task_index].task_id);
				if (m_active_quests[task_index].task_id == 0) {
					active_slot = &m_active_quests[task_index];
					break;
				}
			}
			break;

		default:
			break;
	}

	// This shouldn't happen unless there is a bug in the handling of ActiveTaskCount somewhere
	if (active_slot == nullptr) {
		client->MessageString(Chat::Yellow, MAX_ACTIVE_TASKS, ".", ".", client->GetName());
		return;
	}

	if (task->reward_method == METHODSELECT && task->has_reward_selection) {
		const auto reward_accepted_time = static_cast<uint32_t>(
			std::max(static_cast<int>(accept_time), 0)
		);
		const auto occurrence_id =
			task->type == TaskType::Shared &&
				client->m_requesting_shared_task
				? EnsureTaskRewardInstance(
					client->CharacterID(),
					task_id,
					reward_accepted_time,
					true
				)
				: ReserveTaskRewardInstance(
					client->CharacterID(),
					task_id,
					reward_accepted_time
				);
		if (!occurrence_id) {
			LogError(
				"Failed to reserve a selectable reward identity for task [{}], "
				"character [{}]",
				task_id,
				client->CharacterID()
			);
			client->Message(
				Chat::Red,
				"This task's selectable reward could not be prepared. Please try again."
			);
			return;
		}
		if (
			SodRewardQuote::Range(task_id).maximum &&
			task->type != TaskType::Shared &&
			!SodRewardQuote::Freeze(
				database, task_id, 0, *occurrence_id, reward_accepted_time)
		) {
			client->Message(
				Chat::Red,
				"Unable to prepare this task reward. Please try again later.");
			return;
		}
		if(task_id==920141&&task->type==TaskType::Quest)fungal_actual_reserved_occurrence=*occurrence_id;
		if(task->type==TaskType::Shared) FirePersonalOccurrenceSource::SharedSuccessorNative::ObserveReservation(
			*client,task_id,reward_accepted_time,*occurrence_id);
		if (fire_acceptance && task->type == TaskType::Quest) {
			// Retain this SAME native reservation, before its locals go out of scope.
			fire_acceptance->native_reserved_occurrence_id = *occurrence_id;
			fire_acceptance->native_reward_accepted_time = reward_accepted_time;
		}
	}

	active_slot->task_id       = task_id;
	active_slot->accepted_time = static_cast<int>(accept_time);
	active_slot->updated       = true;
	active_slot->was_rewarded  = false;

	for (int activity_id = 0; activity_id < task->activity_count; activity_id++) {
		active_slot->activity[activity_id].activity_id    = activity_id;
		active_slot->activity[activity_id].done_count     = 0;
		active_slot->activity[activity_id].activity_state = ActivityHidden;
		active_slot->activity[activity_id].updated        = true;
	}

	UnlockActivities(client, *active_slot);

	if (task->type == TaskType::Quest) {
		m_active_task_count++;
	}

	// add request timer (shared task timers are added to members by world)
	if (task->request_timer_seconds > 0)
	{
		auto expire_time = active_slot->accepted_time + task->request_timer_seconds;

		auto seconds = expire_time - std::time(nullptr);
		if (seconds > 0) // not already expired
		{
			if (task->type != TaskType::Shared)
			{
				auto timer = CharacterTaskTimersRepository::NewEntity();
				timer.character_id = client->CharacterID();
				timer.task_id      = task_id;
				timer.timer_type   = static_cast<int>(TaskTimerType::Request);
				timer.timer_group  = task->request_timer_group;
				timer.expire_time  = expire_time;

				CharacterTaskTimersRepository::InsertOne(database, timer);
			}

			client->Message(Chat::Yellow, fmt::format(
				TaskStr::Get(TaskStr::RECEIVED_REQUEST_TIMER),
				task->title,
				fmt::format_int(seconds / 86400).c_str(),       // days
				fmt::format_int((seconds / 3600) % 24).c_str(), // hours
				fmt::format_int((seconds / 60) % 60).c_str()    // minutes
			).c_str());
		}
	}

	TaskManager::Instance()->SendSingleActiveTaskToClient(client, *active_slot, false, true);
	client->StartTaskRequestCooldownTimer();
	client->MessageString(Chat::DefaultText, YOU_ASSIGNED_TASK, task->title.c_str());

	const bool acceptance_saved = TaskManager::Instance()->SaveClientState(client, this);
	if (acceptance_saved && message_admitted_run) {
		client->SetSharedTaskId(message_admitted_run->id);
	}
	FungalItemSource::NativeEvents::Accepted(*client,fungal_actual_reserved_occurrence,acceptance_saved,*active_slot);
	RecordFirePersonalAcceptanceBeforeCallbacks(
		fire_acceptance, client, task->type, *active_slot, acceptance_saved
	);
	FirePersonalOccurrenceSource::SharedSuccessorNative::ObserveSave(
		*client,task->type,*active_slot,acceptance_saved,task->activity_count);

	NPC *npc = entity_list.GetNPCByID(npc_entity_id);
	if (npc) {
		if (PlayerEventLogs::Instance()->IsEventEnabled(PlayerEvent::TASK_ACCEPT)) {
			auto e = PlayerEvent::TaskAcceptEvent{
				.npc_id = npc->GetNPCTypeID(),
				.npc_name = npc->GetCleanName(),
				.task_id = static_cast<uint32>(task_id),
				.task_name = TaskManager::Instance()->GetTaskName(static_cast<uint32>(task_id)),
			};
			RecordPlayerEventLogWithClient(client, PlayerEvent::TASK_ACCEPT, e);
		}

		if (acceptance_saved) DodhLongshadowSource::Accepted(*client, *npc, task_id, uint32_t(active_slot->accepted_time));
		if (parse->HasQuestSub(npc->GetNPCTypeID(), EVENT_TASK_ACCEPTED)) {
			parse->EventNPC(EVENT_TASK_ACCEPTED, npc, client, std::to_string(task_id), 0);
		}
	} else {
		if (PlayerEventLogs::Instance()->IsEventEnabled(PlayerEvent::TASK_ACCEPT)) {
			auto e = PlayerEvent::TaskAcceptEvent{
				.npc_id = 0,
				.npc_name = "No NPC",
				.task_id = static_cast<uint32>(task_id),
				.task_name = TaskManager::Instance()->GetTaskName(static_cast<uint32>(task_id)),
			};
			RecordPlayerEventLogWithClient(client, PlayerEvent::TASK_ACCEPT, e);
		}
	}

	if (parse->PlayerHasQuestSub(EVENT_TASK_ACCEPTED)) {
		parse->EventPlayer(EVENT_TASK_ACCEPTED, client, std::to_string(task_id), 0);
	}
}

void ClientTaskState::ProcessTaskProximities(Client *client, float x, float y, float z)
{
	// NMS: do not gate the explore scan on the cached m_has_explore_task flag.
	// That flag is only refreshed from UnlockActivities/CancelTask, so an explore
	// element that becomes active while the player is already standing in its area
	// (or on the first zone-in that loads it) can stay invisible to this path.
	// Position changes are infrequent and UpdateTasks filters by type/state itself.
	float last_x = client->ProximityX();
	float last_y = client->ProximityY();
	float last_z = client->ProximityZ();

	if ((last_x == x) && (last_y == y) && (last_z == z)) {
		return;
	}

	UpdateTasksOnExplore(client, glm::vec4(x, y, z, 0.0f));
}

void ClientTaskState::SharedTaskIncrementDoneCount(
	Client *client,
	int task_id,
	int activity_id,
	int done_count,
	bool ignore_quest_update
)
{
	const auto t = TaskManager::Instance()->GetTaskData(task_id);

	auto info = GetClientTaskInfo(t->type, TASKSLOTSHAREDTASK);
	if (info == nullptr) {
		return;
	}

	// absolute value update
	info->activity[activity_id].done_count = done_count;

	LogTasksDetail(
		"Setting task_id [{}] to absolute done_count value of [{}] via increment [{}]",
		task_id,
		info->activity[activity_id].done_count,
		done_count
	);

	IncrementDoneCount(
		client,
		t,
		TASKSLOTSHAREDTASK,
		activity_id,
		0, // no op
		ignore_quest_update
	);
}

const ClientTaskInformation &ClientTaskState::GetActiveSharedTask() const
{
	return m_active_shared_task;
}

bool ClientTaskState::HasActiveSharedTask()
{
	return GetActiveSharedTask().task_id != 0;
}

void ClientTaskState::CreateTaskDynamicZone(Client* client, int task_id, DynamicZone& dz_request)
{
	const auto task = TaskManager::Instance()->GetTaskData(task_id);
	if (!task)
	{
		return;
	}

	// dz should be named the version-based zone name (used in choose zone window and dz window on live)
	auto zone_info = ZoneStore::Instance()->GetZoneWithFallback(dz_request.GetZoneID(), dz_request.GetZoneVersion());
	dz_request.SetName(zone_info && !zone_info->long_name.empty() ? zone_info->long_name : task->title);
	dz_request.SetMinPlayers(task->min_players);
	dz_request.SetMaxPlayers(task->max_players);

	// a task might create a dz from an element so override dz duration to time remaining
	std::chrono::seconds seconds(TaskTimeLeft(task_id));
	if (task->duration == 0 || seconds.count() < 0)
	{
		// cap unlimited duration tasks so instance isn't held indefinitely
		// expected behavior is to re-acquire any unlimited tasks that have an expired dz
		seconds = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::hours(24));
	}

	dz_request.SetDuration(static_cast<uint32_t>(seconds.count()));

	if (task->type == TaskType::Shared)
	{
		dz_request.SetType(DynamicZoneType::Mission);

		// shared task missions are created in world
		std::ostringstream ss = dz_request.GetSerialized();
		std::string_view sv = ss.view();

		auto pack_size = sizeof(ServerSharedTaskCreateDynamicZone_Struct) + sv.size();
		auto pack = std::make_unique<ServerPacket>(ServerOP_SharedTaskCreateDynamicZone, static_cast<uint32_t>(pack_size));
		auto buf = reinterpret_cast<ServerSharedTaskCreateDynamicZone_Struct*>(pack->pBuffer);
		buf->source_character_id = client->CharacterID();
		buf->task_id = task_id;
		buf->cereal_size = static_cast<uint32_t>(sv.size());
		memcpy(buf->cereal_data, sv.data(), sv.size());

		worldserver.SendPacket(pack.get());
	}

}

void ClientTaskState::ListTaskTimers(Client* client)
{
	LogTasksDetail("Client [{}]", client->GetCleanName());

	// this isn't live-like but we need to throttle query (alternative is caching timers)
	if (!client->m_list_task_timers_rate_limit.Check()) {
		client->Message(Chat::White, "Sending messages too fast");
		return;
	}

	auto character_task_timers = CharacterTaskTimersRepository::GetWhere(
		database, fmt::format(
			"character_id = {} AND expire_time > NOW()",
			client->CharacterID()
		)
	);

	for (const auto& task_timer : character_task_timers)
	{
		const auto task = TaskManager::Instance()->GetTaskData(task_timer.task_id);
		if (task)
		{
			auto timer_type = static_cast<TaskTimerType>(task_timer.timer_type);
			auto seconds = task_timer.expire_time - std::time(nullptr);
			auto days  = fmt::format_int(seconds / 86400).str();
			auto hours = fmt::format_int((seconds / 3600) % 24).str();
			auto mins  = fmt::format_int((seconds / 60) % 60).str();

			if (timer_type == TaskTimerType::Replay)
			{
				client->MessageString(Chat::Yellow, TaskStr::REPLAY_TIMER_REMAINING,
					task->title.c_str(), days.c_str(), hours.c_str(), mins.c_str());
			}
			else
			{
				auto eqstr = TaskStr::Get(TaskStr::REQUEST_TIMER_REMAINING);
				client->Message(Chat::Yellow, fmt::format(fmt::runtime(eqstr), task->title, days, hours, mins).c_str());
			}
		}
	}

	if (character_task_timers.empty()) {
		client->MessageString(Chat::Yellow, TaskStr::NO_REPLAY_TIMERS);
	}
}

void ClientTaskState::AddReplayTimer(Client* client, ClientTaskInformation& client_task, const TaskInformation& task)
{
	if (task.replay_timer_seconds > 0)
	{
		// solo task replay timers are based on completion time
		auto expire_time = std::time(nullptr) + task.replay_timer_seconds;

		auto timer = CharacterTaskTimersRepository::NewEntity();
		timer.character_id = client->CharacterID();
		timer.task_id      = client_task.task_id;
		timer.timer_type   = static_cast<int>(TaskTimerType::Replay);
		timer.timer_group  = task.replay_timer_group;
		timer.expire_time  = expire_time;

		// replace any existing replay timer
		CharacterTaskTimersRepository::DeleteWhere(database, fmt::format(
			"(task_id = {} OR (timer_group > 0 AND timer_group = {})) AND timer_type = {} AND character_id = {}",
			client_task.task_id,
			task.replay_timer_group,
			static_cast<int>(TaskTimerType::Replay),
			client->CharacterID()));

		CharacterTaskTimersRepository::InsertOne(database, timer);

		client->Message(Chat::Yellow, fmt::format(
			TaskStr::Get(TaskStr::RECEIVED_REPLAY_TIMER),
			task.title,
			fmt::format_int(task.replay_timer_seconds / 86400).c_str(),       // days
			fmt::format_int((task.replay_timer_seconds / 3600) % 24).c_str(), // hours
			fmt::format_int((task.replay_timer_seconds / 60) % 60).c_str()    // minutes
		).c_str());
	}
}

// Sync zone client donecount state
//
// World is always authoritative, but we still need to keep zone state in sync with reality and in this case we need
// to update zone since world hasn't had a chance to let clients at the zone level know it's ok to progress to the next
// donecount
//
// If we send updates too fast and world has not had a chance to confirm and then inform clients to set their
// absolute state we will miss and discard updates because each update sets the same donecount
//
// Example: say we have a 100 kill task and we kill 10 mobs in an AOE, world gets 10 updates at once but they are
// all from the same donecount so world only confirms 1 was actually killed and the task updates only 1 which is not
// intended behavior.
//
// In this case we need to ensure that clients at the zone level increment internally even if they aren't
// necessarily confirmed by world yet because any of them could inform world of the next donecount so we need to sync
// zone-level before sending updates to world
void ClientTaskState::SyncSharedTaskZoneClientDoneCountState(
	Client *p_client,
	TaskType type,
	int task_index,
	int activity_id,
	uint32 done_count
)
{
	for (auto &e : entity_list.GetClientList()) {
		auto c = e.second;
		if (c->GetSharedTaskId() == p_client->GetSharedTaskId()) {
			auto t = c->GetTaskState()->GetClientTaskInfo(type, task_index);
			if (t == nullptr) {
				continue;
			}

			LogTasksDetail(
				"Setting internally client [{}] to donecount [{}]",
				c->GetCleanName(),
				done_count
			);

			t->activity[activity_id].done_count = (int) done_count;
		}
	}
}

bool ClientTaskState::HasActiveTasks()
{
	if (m_active_task.task_id != TASKSLOTEMPTY) {
		return true;
	}

	if (m_active_shared_task.task_id != TASKSLOTEMPTY) {
		return true;
	}

	bool has_active_quest = false;
	for (auto &active_quest : m_active_quests) {
		if (active_quest.task_id == TASKSLOTEMPTY) {
			continue;
		}

		return true;
	}

	return false;
}

void ClientTaskState::LockSharedTask(Client* client, bool lock)
{
	if (m_active_shared_task.task_id != TASKSLOTEMPTY)
	{
		ServerPacket pack(ServerOP_SharedTaskLock, sizeof(ServerSharedTaskLock_Struct));
		auto buf = reinterpret_cast<ServerSharedTaskLock_Struct*>(pack.pBuffer);
		buf->source_character_id = client->CharacterID();
		buf->task_id = m_active_shared_task.task_id;
		buf->lock = lock;

		worldserver.SendPacket(&pack);
	}
}

void ClientTaskState::EndSharedTask(Client* client, bool send_fail)
{
	if (m_active_shared_task.task_id != TASKSLOTEMPTY)
	{
		TaskManager::Instance()->EndSharedTask(*client, m_active_shared_task.task_id, send_fail);
	}
}
bool ClientTaskState::CanAcceptNewTask(Client* client, int task_id, int npc_entity_id) const
{
	auto it = std::find_if(m_last_offers.begin(), m_last_offers.end(),
		[&](const TaskOffer& offer) { return offer.task_id == task_id; });

	if (it == m_last_offers.end())
	{
		LogTasks("Client [{}] accepted unoffered task [{}]", client->GetName(), task_id);
		return false;
	}

	if (npc_entity_id != it->npc_entity_id)
	{
		LogTasks("Client [{}] accepted task [{}] with wrong npc entity id [{}] vs offered [{}]",
			client->GetName(), task_id, npc_entity_id, it->npc_entity_id);
		return false;
	}

	// Client::TaskSelector legitimately issues self-sourced item/loot offers.
	// Resolve the entity before inspecting its type: a despawned NPC must not
	// be dereferenced, and a Client must never be downcast to NPC.
	Mob* giver = entity_list.GetMob(it->npc_entity_id);
	if (!giver || (!giver->IsNPC() && giver != client))
	{
		LogTasks("Client [{}] accepted task [{}] from missing or invalid giver", client->GetName(), task_id);
		return false;
	}

	if (SodProgression::RequiresActivationGate(task_id) &&
		(!giver->IsNPC() || !client->CanRequestSodTask(task_id, giver->GetNPCTypeID()))) return false;

	if (task_id >= 920236 && task_id <= 920245) {
		const bool kelliad = task_id <= 920240;
		auto* npc = giver->IsNPC() ? giver->CastToNPC() : nullptr;
		if (!npc || npc->GetDepop() || npc->GetHP() <= 0 || zone->GetInstanceID() != 0 ||
			zone->GetInstanceVersion() != 0 || zone->GetZoneID() != (kelliad ? 358 : 362) ||
			npc->GetNPCTypeID() != (kelliad ? 358020u : 362092u) ||
			npc->GetSpawnPointID() != (kelliad ? 101765u : 102581u)) {
			return false;
		}
		if (task_id == 920236 &&
			client->GetModCharacterFactionLevel(1055) < RuleI(Faction, ApprehensivelyFactionMinimum)) {
			return false;
		}
	}

	if (UnderfootProgression::RequestRequiringProof(task_id) &&
		(!giver->IsNPC() || !client->CanRequestUnderfootMission(task_id, giver->CastToNPC()))) return false;

	auto dist = giver->CalculateDistance(client->GetX(), client->GetY(), client->GetZ());
	if (dist > MAX_TASK_SELECT_DISTANCE)
	{
		LogTasks("Client [{}] accepted task [{}] from npc [{}] out of range [{}]",
			client->GetName(), task_id, giver->GetCleanName(), dist);
		return false;
	}

	return true;
}
