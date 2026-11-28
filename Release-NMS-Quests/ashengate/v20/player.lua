local raid = require("rof2_tss_ashengate_raids")
local east = require("rof2_tss_ashengate_layout").east

function event_enter_zone(e) raid.enter(e, east) end
function event_timer(e) raid.tick(e, east) end
function event_click_door(e) return raid.door(e, east) end


-- Ashengate marks: stamp every Mark looted in a wing instance with the owner,
-- event id and expedition identity. The fork did this in its native custody
-- writer; the stamp is what makes the item consumable by the owner only.
local mark_events = {
  [406938] = 1, [406948] = 2, [406953] = 3,
  [406961] = 4, [406972] = 5, [406979] = 6,
}

function event_loot(e)
  local item = e.item
  if not item or item:GetID() ~= 87292 then return end
  local corpse = e.corpse
  local npc_type = corpse and corpse.valid and corpse:GetNPCTypeID() or 0
  local event_id = mark_events[npc_type]
  if not event_id then return end
  local zone = eq.get_zone()
  local version = zone:GetInstanceVersion()
  if zone:GetZoneID() ~= 406 or (version ~= 20 and version ~= 21) then return end
  local dz = e.self:GetExpedition()
  local uuid = dz.valid and dz:GetUUID() or ''
  if #uuid ~= 36 then return end
  item:SetCustomData('tss_mark_owner', tostring(e.self:CharacterID()))
  item:SetCustomData('tss_mark_event', event_id)
  item:SetCustomData('tss_mark_dz', uuid)
  item:SetCustomData('tss_mark_inst', tostring(zone:GetInstanceID()))
end
