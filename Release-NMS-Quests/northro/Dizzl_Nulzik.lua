local take = {
  expedition = { name="Takish-Hiz: The Palace Grounds", min_players=1, max_players=54 },
  instance   = { zone="take", version=50, duration=eq.seconds("3h") },
  zonein     = { x=375, y=-406, z=19.125, h=0 },
  compass    = { zone="northro", x=-1187.608, y=5567.216, z=12.897 },
  safereturn = { zone="northro", x=-1252, y=5548, z=28.25, h=0 } -- made up, live uses northro
  -- compass    = { zone="northro", x=-1187.608, y=5567.216, z=12.897 },
  -- safereturn = { zone="northro", x=-1252, y=5548, z=28.25, h=0 }
}

local prog = require("nms_progression")

function event_say(e)
  -- NMS: enter your active expedition directly (like the Echo projections)
  if e.message:findi("ready") then
    local __dz = e.other:GetExpedition()
    if __dz.valid and __dz:GetZoneName() == "take" then
      e.other:MovePCDynamicZone(__dz:GetZoneID())
      return
    end
  end  if not prog.gate_stage(e.other, "DoN", "Dizzl Nulzik says, 'Oh my, not yet! The Wayfarers will open these ruins only to those who have toppled the elemental gods of the planes.'") then
    return
  end
  if e.message:findi("hail") then
    eq.get_entity_list():MessageClose(e.self, true, 100, MT.SayEcho, "Dizzl Nulzik bows to you.  'These are most exciting times for us!  Exploring the world with such great companions, there can be no greater occupation.  Well, maybe tinkering, but this is great. There are so many surprises around the bends of time, aren't there? Much to do, much to do!  In fact, I can see that you'd like to get involved, eh?  If you can rally the call of your friends perhaps you can help us with a serious [" .. eq.say_link("problem") .. "].'")
  elseif e.message:findi("problem") then
    eq.get_entity_list():MessageClose(e.self, true, 100, MT.SayEcho, "Dizzl Nulzik says, 'It seems the sand elves of Takish-Hiz are very disturbed by our presence. Now our scouts report that some Geomantic Compact masters aim to create a beast of sand to unleash on all who enter Takish-Hiz. This would impede our gathering of information and such, so we need you to stop them. You will need your best and bravest for this task.  Are you [" .. eq.say_link("interested") .. "]?'")
  elseif e.message:findi("interested") then
    eq.get_entity_list():MessageClose(e.self, true, 100, MT.SayEcho, ("Dizzl Nulzik says, 'Put the beast of sand to sleep if you must, %s.  We're counting on you.'"):format(e.other:GetCleanName()))
    e.other:CreateExpedition(take)
  end
end
