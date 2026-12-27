-- High Priest Diru Riwirn's Sewers of Nihilia progression task (26) tracks
-- four child tasks (27-30). The children are shared tasks, so a group member
-- can finish one before accepting the parent task; the parent's activities
-- only increment while it is active. Reconcile the parent from completed
-- children on dialogue and after mission completions so late acceptors do not
-- stay stuck at 0/4 (or skip an earlier activity forever).

local task_ids = require('task_ids')

local M = {}

local children = {
  { task_id = task_ids.plant_task, activity_id = 0 },
  { task_id = task_ids.crem_task,  activity_id = 1 },
  { task_id = task_ids.lair_task,  activity_id = 2 },
  { task_id = task_ids.pool_task,  activity_id = 3 },
}

function M.sync(client)
  if not client or not client.valid then
    return false
  end

  local completed = client:IsTaskCompleted(task_ids.sewers_task)
  if not completed and not client:IsTaskActive(task_ids.sewers_task) then
    return false
  end

  if not completed then
    for _, child in ipairs(children) do
      if client:IsTaskCompleted(child.task_id) and
         client:IsTaskActivityActive(task_ids.sewers_task, child.activity_id) then
        client:UpdateTaskActivity(task_ids.sewers_task, child.activity_id, 1)
      end
    end
  end

  completed = client:IsTaskCompleted(task_ids.sewers_task)
  if completed then
    local sewers_flag = tonumber(client:GetAccountBucket("god.flags.sewers")) or 0
    if sewers_flag == 0 then
      client:SetAccountBucket("god.flags.sewers", "1")
    end
  end

  return completed
end

return M
