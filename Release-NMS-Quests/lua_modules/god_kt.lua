-- Kod'Taz (GoD) attunement shared by Vxed, Tipt and the Natimbi monolith.
-- god.flags.kt is the account-wide 'stonespiritist hailed' flag; zone flag
-- 293 is per character and is what zone.flag_needed enforces on Kod'Taz.
local task_ids = require('task_ids')

local M = {}

local KT_ZONE_ID = 293

-- Access already earned, even if the account bucket was never written (older
-- characters completed the shared Vxed/Tipt tasks before this flag existed).
local function has_attunement(client)
  if (tonumber(client:GetAccountBucket("god.flags.kt")) or 0) == 1 then
    return true
  end
  if client:IsTaskCompleted(task_ids.vxed_task)
     or client:IsTaskCompleted(task_ids.tipt_task)
     or client:IsTaskCompleted(task_ids.mountains_task) then
    return true
  end
  -- Legacy flags honoured by the old Natimbi/Vxed scripts.
  local qglobals = eq.get_qglobals(client)
  if qglobals.god_kodtaz_access == "1" or qglobals.god_tipt_access == "1" then
    return true
  end
  local cid = client:CharacterID()
  if eq.get_data(string.format("%s-god_vxed", cid)) ~= ""
     or eq.get_data(string.format("%s-god_tipt", cid)) ~= "" then
    return true
  end
  return false
end

-- Called by the stonespiritists in Vxed and Tipt. Reaching them is the
-- attunement step, so grant it on hail even when the personal Mountain
-- Passes task was never assigned or completed (shared task members, GM
-- summons). Returns true when the account flag was newly written.
function M.attune(client)
  if (tonumber(client:GetAccountBucket("god.flags.kt")) or 0) == 1 then
    return false
  end
  client:SetAccountBucket("god.flags.kt", "1")
  client:Message(MT.Yellow, "You feel the ancient magic of the stonespiritists settle over you. You are now flagged for Kod'Taz, Broken Trial Grounds -- touch the monolith in Natimbi to enter.")
  return true
end

-- Called from the Natimbi monolith (door 1). Returns false when the player
-- is not attuned so the door handler can refuse the click before the C++
-- flag_needed gate sends its misleading 'door is locked' message.
function M.click_monolith(client)
  if client:HasZoneFlag(KT_ZONE_ID) then
    return true
  end
  if not has_attunement(client) then
    client:Message(MT.Yellow, "The monolith is dormant. Hail the stonespiritists of Vxed or Tipt to attune yourself before touching it.")
    return false
  end
  if (tonumber(client:GetAccountBucket("god.flags.kt")) or 0) ~= 1 then
    client:SetAccountBucket("god.flags.kt", "1")
  end
  client:SetZoneFlag(KT_ZONE_ID)
  client:Message(MT.Yellow, "The monolith hums with ancient power and recognizes your attunement. Kod'Taz, Broken Trial Grounds is now open to you.")
  return true
end

return M
