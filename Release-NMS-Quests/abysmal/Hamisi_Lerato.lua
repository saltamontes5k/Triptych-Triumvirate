task_ids = require('task_ids')

local barindu_task = task_ids.bic_barindu
local poisoned_fruit = 64010 -- Chiaka hands this back when she refuses
local tattered_shawl = 64008
local serving_tray = 64009
local abenas_collar = 64018

local function has_item(client, item_id)
  return client:CountItem(item_id) > 0
end

local function at_hamisi_stage(client)
  -- Chiaka's refusal completes activity 10 and opens Hamisi (11); hailing
  -- Hamisi can already move the task on to the shawl hand-in (12).
  return client:IsTaskActivityActive(barindu_task, 11)
    or client:IsTaskActivityActive(barindu_task, 12)
    or client:GetTaskActivityDoneCount(barindu_task, 10) > 0
end

local function returned_fruit_proves_visit(client)
  -- Off-step hand-ins (for example a GM-assisted test that jumps to the
  -- Poisoned Fruit) leave the Barindu task earlier than activity 10. Chiaka
  -- still accepts and returns the fruit, so accept the returned 64010 as
  -- proof. Do not fire while activity 10 is open, or once the shawl chain
  -- has already produced its follow-up items.
  return client:IsTaskActive(barindu_task)
    and not client:IsTaskActivityActive(barindu_task, 10)
    and has_item(client, poisoned_fruit)
    and not has_item(client, tattered_shawl)
    and not has_item(client, serving_tray)
    and not has_item(client, abenas_collar)
end

function event_say(e)
  if e.message:findi('hail') then
    e.other:Message(MT.NPCQuestSay, "Hamisi Lerato looks despondent. 'I recently managed to escape from the city with my mother, but my sister is still stuck in there. She was too frightened to escape with us and now I fear she may be dead.'")
  end
  if e.message:findi('chiaka is alive')
      and (at_hamisi_stage(e.other) or returned_fruit_proves_visit(e.other))
      and not has_item(e.other, tattered_shawl) then
    e.other:Message(MT.NPCQuestSay, "A look of astonishment flashes across Hamisi's face. 'You've seen my sister? Is she ok? Where is she? Wait, there will be time to talk later. For now, you must return to her immediately. Our mother has been worrying herself to death and has grown very sick. I fear she won't last much longer. Please, take this shawl to my sister. It's our mother's. My sister will recognize it and know what it means. May the ocean speed your journey!'")
    e.other:SummonItem(64008)
  end
end
