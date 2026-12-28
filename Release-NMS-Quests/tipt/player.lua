local task_ids = require('task_ids')

-- invWherePersonal | invWhereCursor (2 | 32). The server door check accepts a
-- key anywhere in possessions or on the cursor; the scripts must match it.
local INV_PERSONAL_OR_CURSOR = 2 + 32

function event_click_door(e)
  local door_id = e.door:GetDoorID()
  if door_id == 3 then -- Gate to Kyv Heartstriker area
    -- only someone with the Harshly Spiked Key in current inventory can open
    -- this gate, even if it's already been opened by someone else
    if e.self:GetInventory():HasItem(54083, 1, INV_PERSONAL_OR_CURSOR) ~= -1 then -- Harshly Spiked Key
      e.self:Message(MT.Red, "There is a grinding of stone as the way opens before you.")
    else
      e.self:Message(MT.Red, "Despite your efforts, the barricade is solid.")
    end
  elseif door_id == 4 then -- Riddler door
    if e.door:GetLockPick() == 0 then
      e.self:Message(MT.Red, "There is a grinding of stone as the way opens before you.")
    else
      e.self:Message(MT.Red, "Despite your efforts, the barricade is solid.")
      if e.self:GetInventory():HasItem(54083, 1, INV_PERSONAL_OR_CURSOR) ~= -1 then
        e.self:Message(MT.Yellow, "The Harshly Spiked Key does not fit this seal; Rikabi's riddle holds the door closed.")
      end
    end
  elseif door_id == 5 then -- obelisk zone out behind Master Stonespiritist Okkanu
    -- The obelisk answers anyone Okkanu has attuned. The old god_kodtaz_access
    -- qglobal and "<charid>-god_tipt" data key were never written by any script,
    -- so the stone refused every non-GM. Key off the account bucket and the
    -- tipt task that Okkanu actually sets instead.
    local has_kt_flag = (tonumber(e.self:GetAccountBucket("god.flags.kt")) or 0) == 1
    local has_okkanu_flag = (e.self:GetTaskActivityDoneCount(task_ids.tipt_task, 1) >= 1)
    local has_completed_task = e.self:IsTaskCompleted(task_ids.tipt_task)
    local is_gm = e.self:GetGM()

    if not has_kt_flag and not has_okkanu_flag and not has_completed_task and not is_gm then
      e.self:Message(MT.Yellow, "Master Stonespiritist Okkanu glares at you as you touch the strangely runed obelisk.")
      return 1 -- prevent zone out
    end
  end
end

function event_combine_success(e)
  if e.recipe_id == 10344 then -- Clockwork Scout Module
    e.self:Message(MT.Default, "With the final piece in place, the clockwork scout's eyes light up as it comes to life.");
    eq.spawn2(290059, 0, 0, e.self:GetX(), e.self:GetY(), e.self:GetZ(), e.self:GetHeading()) -- Clockwork Scout Model XIII
  end
end
