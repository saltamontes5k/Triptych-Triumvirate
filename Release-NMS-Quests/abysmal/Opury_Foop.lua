task_ids = require('task_ids')

local FULL_REPORT = "Opury Foop says 'What's this . . . Oh, you must be one of the adventurers helping us with our scout issue. Taminoa will be excited to see this. Talwin and Tam were really close before Talwin joined the brotherhood, but it is really not my place to give you any more details. I will leave that to him. Now, let me see. According to what Talwin has written here, the head slaver is a being known as Ixvet Pox who spends much of his time in the Stone Worker Yard. Apparently he forces the slaves to use their control over the stone workers to protect him. Sounds like that may be the best place to start looking for more Talwin clues. Wait a second. There are some more notes here on the second page. Seems Talwin was able to build a rapport with the head slave in the area. His name is Proterri and it says here that he was planning to poison the head slaver and try to start a slave revolt. While it seems you could easily go find the head slaver, I would suggest talking to Proterri first and asking him about Talwin. Either way, whatever information you find out regarding Talwin, please return it to Taminoa. I should have finished helping him get things in order by the time you return.'"

local function on_barindu_task(client)
  return client:IsTaskActive(task_ids.bic_barindu) or client:IsTaskCompleted(task_ids.bic_barindu)
end

local function handed_page(e, item_id)
  for i = 1, 4 do
    local inst = e.trade["item" .. i]
    if inst ~= nil and inst.valid and inst:GetID() % 1000000 == item_id then
      return true
    end
  end
  return false
end

function event_say(e)
  if e.message:findi('hail') then
    e.other:Message(MT.NPCQuestSay, "Opury Foop says 'My brother is an adventurer like you.  He left to explore the new continent a couple of days ago.  I hope he is okay.'")
  end
end

function event_trade(e)
  local item_lib = require("items")
  local active = on_barindu_task(e.other)
  -- UpdateTasksOnDeliver has already credited any active deliver activity for
  -- the items in this trade, so a completed activity means its page is in hand.
  local page1_done = e.other:GetTaskActivityDoneCount(task_ids.bic_barindu, 0) > 0
  local page2_done = e.other:GetTaskActivityDoneCount(task_ids.bic_barindu, 1) > 0

  if active and item_lib.check_turn_in(e.trade, {item1 = 67514, item2 = 67515}) then
    e.other:Message(MT.NPCQuestSay, FULL_REPORT)
  elseif active and item_lib.check_turn_in(e.trade, {item1 = 67514}) then
    if page2_done then
      e.other:Message(MT.NPCQuestSay, FULL_REPORT)
    else
      e.other:Message(MT.NPCQuestSay, "Opury Foop says 'This is the first page of Talwin's journal. Bring me the second page and I will see what he was trying to tell us.'")
    end
  elseif active and item_lib.check_turn_in(e.trade, {item1 = 67515}) then
    if page1_done then
      e.other:Message(MT.NPCQuestSay, FULL_REPORT)
    else
      e.other:Message(MT.NPCQuestSay, "Opury Foop says 'This is the second page of Talwin's journal. Bring me the first page and I will see what he was trying to tell us.'")
    end
  elseif not active and (handed_page(e, 67514) or handed_page(e, 67515)) then
    e.other:Message(MT.NPCQuestSay, "Opury Foop says 'These look like pages from Talwin's journal. Speak with Taminoa Bialu about Barindu first, then bring them back to me and I will see what I can make of them.'")
  end
  item_lib.return_items(e.self, e.other, e.trade)
end
