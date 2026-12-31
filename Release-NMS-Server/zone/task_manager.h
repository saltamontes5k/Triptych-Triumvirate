#ifndef EQEMU_TASK_MANAGER_H
#define EQEMU_TASK_MANAGER_H

#include "tasks.h"
#include "task_client_state.h"
#include "reward_selection.h"
#include "../common/task_reward_progression.h"
#include "../common/task_spell_rewards.h"
#include "../common/types.h"
#include "../common/repositories/character_tasks_repository.h"
#include <list>
#include <vector>
#include <string>
#include <algorithm>

class Client;
class Mob;
class SharedTaskRequest;

class TaskManager {

public:
	int GetActivityCount(int task_id);
	bool LoadTasks(int single_task = 0);
	bool LoadTaskSets();
	bool LoadTaskRewardSets();
	bool LoadClientState(Client *client, ClientTaskState *cts);
	bool SaveClientState(Client *client, ClientTaskState *cts);
	void SendTaskSelector(Client* client, Mob* mob, const std::vector<int>& tasks);
	bool ValidateLevel(int task_id, int player_level);
	bool CanOfferOriginalMessage(Client*,Mob*,uint32_t task);
	std::string GetTaskName(uint32 task_id);
	TaskType GetTaskType(uint32 task_id);
	void TaskSetSelector(Client* client, Mob* mob, int task_set_id, bool ignore_cooldown);
	// task list provided by QuestManager (perl/lua)
	void TaskQuestSetSelector(Client* client, Mob* mob, const std::vector<int>& tasks, bool ignore_cooldown);
	void SharedTaskSelector(Client* client, Mob* mob, const std::vector<int>& tasks, bool ignore_cooldown);
	void SendActiveTasksToClient(Client *client, bool task_complete = false);
	void SendSingleActiveTaskToClient(
		Client *client,
		ClientTaskInformation &task_info,
		bool task_complete,
		bool bring_up_task_journal = false
	);
	void SendTaskActivityShort(Client *client, int task_id, int activity_id, int client_task_index);
	void SendTaskActivityLong(
		Client *client,
		int task_id,
		int activity_id,
		int client_task_index,
		bool task_complete = false
	);
	void SendCompletedTasksToClient(Client *c, ClientTaskState *cts);
	int FirstTaskInSet(int task_set);
	int LastTaskInSet(int task_set);
	int NextTaskInSet(int task_set, int task_id);
	bool IsTaskRepeatable(int task_id);
	bool IsActiveTaskComplete(ClientTaskInformation& client_task);
	int GetCurrentDzTaskID();
	void EndCurrentDzTask(bool send_fail);
	void EndSharedTask(Client& client, int task_id, bool send_fail);
	void EndSharedTask(uint32_t dz_id, bool send_fail);

	friend class ClientTaskState;

	// shared tasks
	void SyncClientSharedTaskState(Client *c, ClientTaskState *cts);

	void HandleUpdateTasksOnKill(Client* client, NPC* npc);

	const std::unordered_map<uint32_t, TaskInformation>& GetTaskData() const { return m_task_data; }
	TaskInformation* GetTaskData(int task_id)
	{
		auto it = m_task_data.find(task_id);
		return it != m_task_data.end() ? &it->second : nullptr;
	}
	const RewardSelectionSet* GetTaskRewardSet(uint32_t task_id) const
	{
		auto it = m_task_reward_sets.find(task_id);
		return it != m_task_reward_sets.end() ? &it->second : nullptr;
	}
	const Tasks::RewardProgressionPolicy *GetTaskRewardProgression(uint32_t task_id) const
	{
		const auto it = m_task_reward_progression.find(task_id);
		return it == m_task_reward_progression.end() ? nullptr : &it->second;
	}

	bool MeetsSpellExchangeRequirements(Client *client, uint32_t task_id) const;
	bool HideKnownSpellRewards(uint32_t task_id) const
	{
		const auto it = m_task_spell_policies.find(task_id);
		return it != m_task_spell_policies.end() && it->second.hide_known_spells;
	}

	static TaskManager* Instance()
	{
		static TaskManager instance;
		return &instance;
	}

private:
	std::vector<int>                              m_task_sets[MAXTASKSETS];
	std::unordered_map<uint32_t, TaskInformation> m_task_data;
	std::unordered_map<uint32_t, RewardSelectionSet> m_task_reward_sets;
	std::unordered_map<uint32_t, Tasks::RewardProgressionPolicy> m_task_reward_progression;
	std::unordered_map<uint32_t, EQ::SpellTask::Policy> m_task_spell_policies;
	bool LoadTaskSpellPolicies(const std::unordered_map<uint32_t, RewardSelectionSet> &sets,
		std::unordered_map<uint32_t, EQ::SpellTask::Policy> &policies);
	bool LoadTaskRewardProgression(
		const std::unordered_map<uint32_t, RewardSelectionSet> &sets,
		std::unordered_map<uint32_t, Tasks::RewardProgressionPolicy> &policies);
	void SendActiveTaskDescription(
		Client *client,
		int task_id,
		ClientTaskInformation &task_info,
		int start_time,
		int duration,
		bool bring_up_task_journal = false
	);

	void SendActiveTaskToClient(ClientTaskInformation *task, Client *client, int task_index, bool task_complete);

	// shared tasks
	bool CanOfferSharedTask(int task_id, const SharedTaskRequest& request);
	void SyncClientSharedTaskWithPersistedState(Client *c, ClientTaskState *cts);
	void SyncClientSharedTaskRemoveLocalIfNotExists(Client *c, ClientTaskState *cts);
	void SendSharedTaskSelector(Client* client, Mob* mob, const std::vector<int>& tasks);
	void SyncClientSharedTaskStateToLocal(Client *c);
};


#endif //EQEMU_TASK_MANAGER_H
