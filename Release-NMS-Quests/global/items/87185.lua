-- Ashen Incubator (item 87185) — EQS-native Ashengate public capture.
-- EQS refuses beneficial client->NPC spell landings, so the fork-style
-- spell-landing trigger cannot fire. EVENT_ITEM_CLICK_CAST runs before the
-- click cast is dispatched; returning 1 blocks the cast.
function event_item_click_cast(e)
  local client = e.owner
  if not client or not client.valid then return 0 end
  local target = client:GetTarget()
  if not target or not target.valid or not target:IsNPC() then return 0 end

  local zone = eq.get_zone()
  if zone:GetZoneID() ~= 406 or zone:GetInstanceID() ~= 0 or zone:GetInstanceVersion() ~= 0 then return 0 end
  if not client:IsTaskActive(920370) then return 0 end

  local npc_type = target:GetNPCTypeID()
  if (npc_type == 406013 or npc_type == 406015 or npc_type == 406034)
      and client:IsTaskActivityActive(920370, 0) then
    local x, y, z, h = target:GetX(), target:GetY(), target:GetZ(), target:GetHeading()
    target:Depop(false)
    local baby = eq.spawn2(406936, 0, 0, x, y, z, h)
    if baby.valid then
      baby:SetEntityVariable('tss_ashengate:baby_owner', tostring(client:CharacterID()))
    end
    client:UpdateTaskActivity(920370, 0, 1)
    return 1
  end

  if npc_type == 406936 and client:IsTaskActivityActive(920370, 1) then
    local owner = target:GetEntityVariable('tss_ashengate:baby_owner')
    if owner ~= '' and owner ~= tostring(client:CharacterID()) then return 0 end
    client:SummonItem(87187)
    target:Depop(false)
    client:UpdateTaskActivity(920370, 1, 1)
    return 1
  end

  return 0
end
