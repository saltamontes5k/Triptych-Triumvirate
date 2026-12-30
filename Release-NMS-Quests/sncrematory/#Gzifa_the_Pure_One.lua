task_ids = require('task_ids')
sewers_progress = require('sewers_progress')

-- The four Deliver activities are credited by the task system when the remains
-- are handed in, but a shared task's completion is only applied when world
-- echoes the update back. Check the per-activity done counts so the ceremony
-- works both for one trade with all four remains and for piece-by-piece
-- hand-ins (the task system consumes each credited remain from the trade).
local function all_remains_delivered(client)
  if client:IsTaskCompleted(task_ids.crem_task) then
    return true
  end
  return client:GetTaskActivityDoneCount(task_ids.crem_task, 11) >= 1
     and client:GetTaskActivityDoneCount(task_ids.crem_task, 12) >= 1
     and client:GetTaskActivityDoneCount(task_ids.crem_task, 13) >= 1
     and client:GetTaskActivityDoneCount(task_ids.crem_task, 14) >= 1
end

local function trade_has_remains(trade)
  for i = 1, 4 do
    local inst = trade["item" .. i]
    if inst and inst.valid then
      local id = inst:GetID()
      if id == 55608 or id == 55609 or id == 55610 or id == 55611 then
        return true
      end
    end
  end
  return false
end

-- items: 55608, 55609, 55610, 55611
function event_spawn(e)
  e.self:SetSpecialAbility(SpecialAbility.immune_melee, 1)
  e.self:SetSpecialAbility(SpecialAbility.immune_magic, 1)
  e.self:SetSpecialAbility(SpecialAbility.immune_aggro, 1)
  e.self:SetSpecialAbility(SpecialAbility.immune_aggro_on, 1)
  e.self:SetSpecialAbility(SpecialAbility.no_harm_from_client, 1)

  eq.zone_emote(MT.Yellow, "A ghostly voice calls out, 'You have freed the spirits of the suffering.  Hurry now to the crystal room in the east.  There we shall complete the Ceremony.  Make haste, for time is short!")
  eq.set_timer("depop", eq.seconds("12m25s") * 1000)
end

function event_say(e)
  if e.message:findi("hail") then
    eq.get_entity_list():MessageClose(e.self, true, 100, MT.SayEcho, "Gzifa the Pure One says, 'You have destroyed the abominations that my brethren have become.  The invaders struck before the Ceremony of Kiruatuk could be completed.  Because of that their destiny was to wander these halls in undeath for forever more.  Faced with the prospect of living life as an abomination of their former selves, they were driven mad.  Now that you have separated their pure essence from their twisted, corrupted form, we can begin the Ceremony of Kiruatuk. Hand me the remains of Ngozi, Mabiki, Yogundi, and Talakoi and I shall begin the ceremony.'")
  end
end

function event_timer(e)
  if e.timer == "depop" then
    -- timers may be bugged on live so guessing intent here. this npc depops
    -- at 12m25s but zone emote and evil essences spawned at 50m
    eq.signal(288086, 1) -- NPC: a_ghostly_essence
    eq.zone_emote(MT.Yellow, "Gzifa the Pure shouts, 'You have failed to start the ceremony in time!  You shall now feel the wrath of my brethren!'")
    eq.depop()
  end
end

function event_trade(e)
  local item_lib = require("items")

  -- Items: Ngozi's Remains, Mabiki's Remains, Talakoi's Remains, Yogundi's Remains
  local turned_in_all = item_lib.check_turn_in(e.trade, {item1 = 55608, item2 = 55609, item3 = 55610, item4 = 55611})
  if turned_in_all or (trade_has_remains(e.trade) and all_remains_delivered(e.other)) then
    check_turnin(e)
  end
  item_lib.return_items(e.self, e.other, e.trade)
end

function check_turnin(e)
  eq.stop_timer("depop")
  eq.get_entity_list():MessageClose(e.self, true, 100, MT.SayEcho, "Gzifa the Pure One begins to chant in an unknown tongue.  The essences of the ghosts you destroyed merge with the crystal in the center of the room.  As they do so, a flash of magic erupts, briefly illuminating the crystal.  'It is complete.  Our time here is done.  We thank you for your good deed.  We bid you farewell.'")
  local client_list = eq.get_entity_list():GetClientList()
  for client in client_list.entries do
    if client.valid and all_remains_delivered(client) then
      client:UpdateTaskActivity(task_ids.sewers_task, 1, 1)
      sewers_progress.sync(client)
    end
  end
  eq.signal(288064, 1) -- Invisible NPC: "_" (for spell effect on blue crystal)
  eq.depop_all(288086) -- a_ghostly_essence
  eq.depop()
end
