-- powar: Edmuund the Bold — the final test of Edmuund's Plight.
-- Defeat credits the test's taker: the challenger whose character id Edmuund
-- stored on this spawn (fork fix F27/F100, second pass), if that character is
-- in the zone. The top-damage client counts only for a Bold with no stored
-- challenger, and only if that client is waiting on this test (stage 5).
local P = require("powar_shared")

local function test_taker(e)
  local id = tonumber(e.self:GetEntityVariable("challenger")) or 0
  if id > 0 then
    local owner = eq.get_entity_list():GetClientByCharID(id)
    if owner.valid then return owner end
    return nil
  end
  local top = P.top_client(e)
  if top and P.get(top, "edmuund_stage") == "5" then return top end
  return nil
end

function event_death(e)
  local taker = test_taker(e)
  if taker then
    P.set(taker, "edmuund", "1")
    P.set(taker, "edmuund_stage", "0")
    taker:Message(MT.NPCQuestSay, "The Bold one kneels, laughing even as he falls. Somewhere, a giant names you worthy.")
    taker:QuestReward(e.self, 0, 0, 0, 0, 0, 75000)
  end
end

function event_spawn(e)
  e.self:Shout("SO THIS IS THE WORTHY ONE! COME THEN — EDMEUND THE BOLD ACCEPTS!")
end
