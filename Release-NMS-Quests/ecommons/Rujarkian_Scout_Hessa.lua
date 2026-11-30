local rujg = {
  expedition = { name="The Rujarkian Hills: Hidden Vale of Deceit", min_players=1, max_players=54 },
  instance   = { zone="rujg", version=50, duration=eq.seconds("3h") },
  zonein     = { x=238, y=-1163, z=128.375, h=0 },
  compass    = { zone="sro", x=1346.18, y=-2099.33, z=-88.0377 },
  safereturn = { zone="sro", x=1349, y=-2161, z=-87, h=0 }
}

local prog = require("nms_progression")

function event_say(e)
  -- NMS: enter your active expedition directly (like the Echo projections)
  if e.message:findi("ready") then
    local __dz = e.other:GetExpedition()
    if __dz.valid and __dz:GetZoneName() == "rujg" then
      e.other:MovePCDynamicZone(__dz:GetZoneID())
      return
    end
  end  if not prog.gate_stage(e.other, "DoN", "Rujarkian Scout Hessa says, 'The Wayfarers will open these dungeons only to those who have toppled the elemental gods of the planes.'") then
    return
  end
  if e.message:findi("hail") then
    eq.get_entity_list():MessageClose(e.self, true, 100, MT.SayEcho, ("Rujarkian Scout Hessa says, 'Hail, %s. We have word of a hidden vale in the Rujarkian Hills where the orcs hoard their plunder.  If you can rally the call of your friends, perhaps you can help us with a serious [" .. eq.say_link("problem") .. "].'"):format(e.other:GetCleanName()))
  elseif e.message:findi("problem") then
    eq.get_entity_list():MessageClose(e.self, true, 100, MT.SayEcho, "Rujarkian Scout Hessa says, 'Our scout Nevlen found a vast stockpile of ill-gotten orcish treasure. We mean to take it before the orcs move it. Be ready, they may be waiting. Are you [" .. eq.say_link("interested") .. "]?'")
  elseif e.message:findi("interested") then
    eq.get_entity_list():MessageClose(e.self, true, 100, MT.SayEcho, ("Rujarkian Scout Hessa says, 'Splendid, %s!  Begin at once, and keep on your guard.'"):format(e.other:GetCleanName()))
    e.other:CreateExpedition(rujg)
  end
end
