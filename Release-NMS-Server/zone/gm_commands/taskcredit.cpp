#include "../client.h"

/// Probe/testing helper: advance a task activity through the normal task system.
///
/// This exists because GM `#kill` and `#damage` call Mob::Kill() with no client
/// killer, so they bypass TaskManager::HandleUpdateTasksOnKill and never grant
/// task credit. It calls Client::UpdateTaskActivity directly, which is the same
/// entry point used by task.cpp's `#task update` but at GMAdmin status so the
/// headless probe character can drive progression without changing a player's
/// status. `unassign` is provided so test assignments can be cleaned up.
void command_taskcredit(Client *c, const Seperator *sep)
{
	if (!RuleB(TaskSystem, EnableTaskSystem)) {
		c->Message(Chat::White, "Task credit cannot be used while the Task system is disabled.");
		return;
	}

	Client *target = c;
	if (c->GetTarget() && c->GetTarget()->IsClient()) {
		target = c->GetTarget()->CastToClient();
	}

	if (sep->arg[1] && !strcasecmp(sep->arg[1], "summon")) {
		if (!sep->IsNumber(2)) {
			c->Message(Chat::White, "Usage: #taskcredit summon <item_id> [to_slot]");
			return;
		}
		const uint32 item_id = Strings::ToUnsignedInt(sep->arg[2]);
		uint16          to_slot = EQ::invslot::slotCursor;
		if (sep->IsNumber(3)) {
			to_slot = static_cast<uint16>(Strings::ToUnsignedInt(sep->arg[3]));
		}
		target->SummonItem(item_id, 1, 0, 0, 0, 0, 0, 0, false, to_slot);
		c->Message(
			Chat::White,
			fmt::format("Summoned item {} into slot {} for {}.", item_id, to_slot, c->GetTargetDescription(target)).c_str()
		);
		return;
	}

	if (sep->arg[1] && !strcasecmp(sep->arg[1], "assign")) {
		if (!sep->IsNumber(2)) {
			c->Message(Chat::White, "Usage: #taskcredit assign <task_id>");
			return;
		}
		const uint32 task_id = Strings::ToUnsignedInt(sep->arg[2]);
		target->AssignTask(task_id, 0, false);
		c->Message(
			Chat::White,
			fmt::format(
				"Assigned {} (ID {}) to {}.",
				TaskManager::Instance()->GetTaskName(task_id),
				task_id,
				c->GetTargetDescription(target)
			).c_str()
		);
		return;
	}

	if (sep->arg[1] && !strcasecmp(sep->arg[1], "shared")) {
		if (!sep->IsNumber(2) || !sep->IsNumber(3)) {
			c->Message(Chat::White, "Usage: #taskcredit shared <task_id> <npc_entity_id>");
			return;
		}
		const uint32 task_id      = Strings::ToUnsignedInt(sep->arg[2]);
		const int     npc_entity_id = Strings::ToInt(sep->arg[3]);
		if (!target->HasTaskState()) {
			c->Message(Chat::Red, "Task state is not loaded for %s.", c->GetTargetDescription(target).c_str());
			return;
		}
		// Quest NPCs hand out shared tasks through a selector window that the
		// headless probe cannot click. Call the same entry point the client's
		// OP_SharedTaskAcceptNew handler uses, so a real shared-task identity
		// and world coordination are created.
		target->GetTaskState()->AcceptNewTask(target, task_id, npc_entity_id, std::time(nullptr));
		c->Message(
			Chat::White,
			fmt::format(
				"Accepted shared task {} (ID {}) for {} from NPC entity {}.",
				TaskManager::Instance()->GetTaskName(task_id),
				task_id,
				c->GetTargetDescription(target),
				npc_entity_id
			).c_str()
		);
		return;
	}

	if (sep->arg[1] && !strcasecmp(sep->arg[1], "complete")) {
		if (!sep->IsNumber(2)) {
			c->Message(Chat::White, "Usage: #taskcredit complete <task_id>");
			return;
		}
		const uint32 task_id = Strings::ToUnsignedInt(sep->arg[2]);
		if (!target->IsTaskActive(task_id)) {
			c->Message(Chat::White, fmt::format("Task {} is not active for {}.", task_id, c->GetTargetDescription(target)).c_str());
			return;
		}
		const bool did_complete = target->CompleteTask(task_id);
		c->Message(
			Chat::White,
			fmt::format(
				"Completed {} (ID {}) for {}: {}.",
				TaskManager::Instance()->GetTaskName(task_id),
				task_id,
				c->GetTargetDescription(target),
				did_complete ? "ok" : "failed"
			).c_str()
		);
		return;
	}

	if (sep->arg[1] && !strcasecmp(sep->arg[1], "unassign")) {
		if (!sep->IsNumber(2)) {
			c->Message(Chat::White, "Usage: #taskcredit unassign <task_id>");
			return;
		}
		const uint32 task_id = Strings::ToUnsignedInt(sep->arg[2]);
		target->RemoveTaskByTaskID(task_id);
		c->Message(Chat::White, fmt::format("Removed task {} from {}.", task_id, c->GetTargetDescription(target)).c_str());
		return;
	}

	if (!sep->IsNumber(1) || !sep->IsNumber(2)) {
		c->Message(Chat::White, "Usage: #taskcredit <task_id> <activity_id> [count]");
		return;
	}

	const uint32 task_id     = Strings::ToUnsignedInt(sep->arg[1]);
	const uint32 activity_id = Strings::ToUnsignedInt(sep->arg[2]);
	int          count       = 1;
	if (sep->IsNumber(3)) {
		count = Strings::ToInt(sep->arg[3]);
		if (count <= 0) {
			count = 1;
		}
	}

	target->UpdateTaskActivity(task_id, activity_id, count);
	target->ShowClientTasks(c);

	c->Message(
		Chat::White,
		fmt::format(
			"Credited {} (ID {}), activity {} with a count of {} for {}.",
			TaskManager::Instance()->GetTaskName(task_id),
			task_id,
			activity_id,
			count,
			c->GetTargetDescription(target)
		).c_str()
	);
}
