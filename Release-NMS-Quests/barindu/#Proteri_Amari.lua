task_ids = require('task_ids')

function event_say(e)
  local rep = e.other:GetFaction(e.self)

  if rep > 2 then
    e.other:Message(MT.NPCQuestSay, "Proteri Amari looks at you with fear visible in his eyes, and he shakes his head.  Perhaps he will speak to you further if you were to gain the trust of the Nihil somehow...")
  else
    if e.message:findi('hail') then
      e.other:Message(MT.NPCQuestSay, "Proteri Amari glances around nervously. 'Leave me be. I can't be seen talking to outsiders.'")
    end
    if e.message:findi('talwin') then
      e.other:Message(MT.NPCQuestSay, "Proteri Amari says 'Yes ... Talwin. He and I were becoming fast friends until Ixvet took him. I am not sure what has happend to him, but if you would be [" .. eq.say_link("interested") .. "] in helping me I may be able to assist you in return.'")
    end
    if e.message:findi('interested') then
      e.other:Message(MT.NPCQuestSay, "Proteri Amari says 'Good, good. As you may have noticed, the majority of these creatures are brutish types best suited for destruction. They are kept under control solely by strong [" .. eq.say_link("leadership") .. "].'")
    end
    if e.message:findi('leadership') then
      e.other:Message(MT.NPCQuestSay, "Proteri Amari says 'The one who controls this area of the city goes by the name Ixvet Pox. She's as cruel as the rest, but considerably more intelligent which makes her even more dangerous. Fortunately, she's grown complacent and that gives us an [" .. eq.say_link("opportunity") .. "]. If we can destroy Ixvet, it will throw this area into chaos and we should be able to escape before order is restored.'")
    end
    if e.message:findi('opportunity') then
      e.other:Message(MT.NPCQuestSay, "Proteri Amari says 'I've managed to get someone loyal to our cause placed within Ixvet Pox's entourage of personal servants and a skilled herbalist tends to her favorite fruits in the gardens. We will use this connection to poison the tyrant. Go talk with Kunimi Falade. You can find her working on the Hanging Gardens. Give her this ring as proof that you are there with my blessing and she will tell you what she needs.'")
      e.other:SummonItem(64001)
    end
  end
end

function event_trade(e)
  local rep = e.other:GetFaction(e.self)
  local item_lib = require("items")

  if rep > 2 then
    e.other:Message(MT.NPCQuestSay, "Proteri Amari shrinks away from the items you offer.  Perhaps he would be more receptive if you were to gain the trust of the Nihil?")
    item_lib.return_items(e.self, e.other, e.trade)
  else
    if item_lib.check_turn_in(e.trade, {item1 = 64006}) then
      e.other:Message(MT.NPCQuestSay, "Proteri Amari says 'I knew Kunimi would come through! Our day of escape is almost here. Take this to Abena Taifa. She is the servant who brings Ixvet his meals and is loyal to our cause.'")
      e.other:SummonItem(64007)
    elseif item_lib.check_turn_in(e.trade, {item1 = 64010}) then
      -- Raspers Realm has the player bring Abena's returned fruit back to
      -- Proteri. Live/PEQ send it straight to Chiaka; support both routes
      -- and hand back Proteri's fruit ID so the turn-in chain still swaps.
      e.other:Message(MT.NPCQuestSay, "Proteri Amari shakes his head and presses the fruit back into your hands. 'I can't be seen with this. Take it to Chiaka Lerato; she serves Ixvet now and she may be willing to help us.'")
      e.other:SummonItem(64007)
    elseif item_lib.check_turn_in(e.trade, {item1 = 64016}) then
      -- Njanu Dinari's Crude Stone Ring: Proteri awakens the magic in the stone.
      e.other:Message(MT.NPCQuestSay, "Proteri Amari says 'I heard what you did for Kayin and Njanu. When you help my brothers and sisters, you help me as well. You have my thanks. Njanu was correct about this ring. It holds magic deep within the rock.' Proteri Amari holds the ring between his hands and whispers to the stone. Glancing up, he says, 'It's all about knowing how to convince the stone that it wants to awaken.' When he opens his hands, the ring seems to glow from within. Proteri Amari says 'There you go. Again, thank you for your aid and take care with that ring. When the stone is freshly awakened, it tends to be a bit fragile.'")
      e.other:SummonItem(64017)
      e.other:Faction(1761, 10)
      e.other:AddEXP(200000)
    elseif item_lib.check_turn_in(e.trade, {item1 = 64012}) then
      -- Vasha Firaji's Engraved Stone Bracelet: Proteri awakens the magic in the stone.
      e.other:Message(MT.NPCQuestSay, "Proteri Amari says 'Vasha told me what you did for her and I extend you my thanks as well. The bracelet she gave you is special beyond its emotional value. I sensed some magic locked away within the stone ages ago.'")
      e.other:Message(MT.NPCQuestSay, "Proteri Amari holds the bracelet between his hands and whispers to the stone.")
      e.other:Message(MT.NPCQuestSay, "Proteri Amari says 'It's all about knowing how to convince the stone that it wants to awaken.' When he opens his hands, the bracelet seems to glow from within. Proteri Amari says 'There you are. Again, thank you for your aid and take care with that bracelet. When the stone is freshly awakened, it tends to be a bit fragile.'")
      e.other:SummonItem(64013)
      e.other:Faction(1761, 15)
      e.other:AddEXP(100000)
    end
  end
  item_lib.return_items(e.self, e.other, e.trade)
end
