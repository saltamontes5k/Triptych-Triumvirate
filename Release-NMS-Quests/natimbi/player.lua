local god_kt = require("god_kt")

function event_click_door(e)
  if e.door:GetDoorID() == 1 then -- Kod'Taz monolith
    if not god_kt.click_monolith(e.self) then
      return 1 -- keep the door from opening/teleporting without attunement
    end
  end
end

-- Ported from the shadowed natimbi/player.pl so these run again:
-- Ascendant: in a Planeshifter Tyrael instance, make the Cragbeast Queen
-- available (public natimbi keeps her 1am-3am game-time spawn condition
-- "CBQ" / 5-day respawn).
function event_enter_zone(e)
  local instance_id = eq.get_zone_instance_id()
  if instance_id > 0 then
    eq.spawn_condition("natimbi", instance_id, 1, 1)
  end
end

-- Druid 1.5: looting Energized Noc Blood on the right epic step spawns a chest.
-- (The old Perl handler returned 1 for every other item, which would have
-- blocked normal looting if it had ever been the loaded script.)
function event_loot(e)
  if e.item:GetID() == 62889 then -- Energized Noc Blood
    local qglobals = eq.get_qglobals(e.self)
    if qglobals.druid_epic and tonumber(qglobals.druid_epic) > 5
       and qglobals.druid_chest_natimbi == nil then
      eq.set_global("druid_chest_natimbi", "1", 5, "F")
      eq.spawn2(283157, 0, 0, e.self:GetX(), e.self:GetY(), e.self:GetZ(), 0) -- NPC: a_chest
    end
  end
end
