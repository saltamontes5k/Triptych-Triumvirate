task_ids = require('task_ids')
function event_trade(e)
	local item_lib = require("items");
	if item_lib.check_turn_in(e.trade, {item1 = 64010}) then --poisoned fruit
		e.self:Say("I know of your plot and I have no interest in being a part of it. It's too dangerous and more likely to get us all killed than set us free. I don't want anyone else getting hurt, so I won't tell the guards, but I will have no part in your plans.");
		e.other:SummonItem(64010); --poisoned fruit
  else
    -- Raspers Realm routes Abena's fruit through Proteri, who hands back 64007.
    -- Accept it on the Chiaka step too; activity 10 expects 64010, so advance
    -- it from the script here. A 64007 from Proteri's first hand-in (before
    -- Abena) must not skip the chain, so only accept 64007 while activity 10
    -- is active, once it is done, or when the player is not on the Barindu
    -- task at all.
    local chiaka_fruit = e.other:IsTaskActivityActive(task_ids.bic_barindu, 10)
      or e.other:GetTaskActivityDoneCount(task_ids.bic_barindu, 10) > 0
      or not e.other:IsTaskActive(task_ids.bic_barindu)
    if chiaka_fruit and item_lib.check_turn_in(e.trade, {item1 = 64007}) then
      e.self:Say("I know of your plot and I have no interest in being a part of it. It's too dangerous and more likely to get us all killed than set us free. I don't want anyone else getting hurt, so I won't tell the guards, but I will have no part in your plans.");
      e.other:SummonItem(64010); --poisoned fruit
      if e.other:IsTaskActivityActive(task_ids.bic_barindu, 10) then
        e.other:UpdateTaskActivity(task_ids.bic_barindu, 10, 1)
      end
    end
  end
  if item_lib.check_turn_in(e.trade, {item1 = 64008}) then --tattered shawl
    e.self:Say("How did you. . . Never mind. I'd know this shawl anywhere and it can only mean one thing. Mother needs me. I haven't heard from my brother or mother since they escaped and I thought they might be dead. I should have left with them when I had the chance. Fortunately, Hamisi told me of his plans. I should be able to use the same route he did to escape. Here, take this. I won't need it any more.");
    e.other:QuestReward(e.self,0,0,0,0,64009,10000); --Item: serving tray
    if e.other:IsTaskActivityActive(task_ids.bic_barindu, 12) then
      -- Activity 12 stores 64008/1064008/2064008 comma-separated, which
      -- the task matcher does not split; make the shawl turn-in advance it.
      e.other:UpdateTaskActivity(task_ids.bic_barindu, 12, 1)
    end
    eq.start(56);
	end
	item_lib.return_items(e.self, e.other, e.trade)
end

function event_say(e)
	if(e.message:findi("hail")) then
		e.self:Emote("ignores your attempts to talk to her.");
	end
end
