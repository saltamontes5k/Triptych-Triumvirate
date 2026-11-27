-- Freeport Porter: carries adventurers to the Academy of Arcane Science in the
-- Prophecy of Ro remake of West Freeport (383). The old destination was the city
-- gate at (339, 12, -23); this one lands in the Academy hall by the greeter.
-- Ungated on purpose: freeportwest is already walk-in via the ungated East
-- Commonlands zone line; this porter is the convenience route from the classic city.
function event_say(e)
  if e.message:findi("hail") then
    eq.get_entity_list():MessageClose(e.self, true, 100, MT.SayEcho, "The Freeport Porter says, 'Past the harbor fog waits another Freeport, the city as the Prophecy of Ro remade it, and the Academy of Arcane Science stands there still. I can set you down in its halls, if you are [" .. eq.say_link("ready") .. "]. The way back lies open through the city gates.'")

  elseif e.message:findi("ready") then
    e.other:MovePC(383, -907, 158, -187.25, 300) -- Zone: freeportwest - Academy of Arcane Science hall
  end
end
