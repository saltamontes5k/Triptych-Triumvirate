-- items: 12102
function event_say(e)
	if e.message:findi("hail") then
		e.self:Say("Great!! I have fifty acres to seed and now I have visitors stopping by to waste my time!!");
	elseif e.message:findi("follower of Karana") then
		e.self:Say("Yes. I am a follower of Karana, the Rainkeeper. It is He who keeps the plains fertile.");
	elseif e.message:findi("blanket") then
		e.self:Say(string.format("With the frequent rains, I find my only need is a blanket to keep me warm during the long cold nights. Thank Karana the temple has begun to send young %s to deliver extra blankets.", e.other:GetClassName()));
	elseif e.message:findi("karana bandits") then
		e.self:Say("The Karana bandits are rogues who operate in the plains. I have heard there are bounties for the bandits. Within the Temple of Thunder in Qeynos, Cleric Gehna offers one for bandit spectacles and Paladin Chesgard offers one for bandit sashes.");
	elseif e.message:findi("help") and eq.is_content_flag_enabled("peq_halloween") then
		e.self:Say("The Nights of the Dead are upon us and my torches have gone dark! Carry four torches to Anderia, just over yonder, and she will see them lit.");
		eq.assign_task(620003);
		eq.update_task_activity(620003, 0, 1);
	elseif e.message:findi("pitchfork") or e.message:findi("scarecrow") then
		if eq.is_content_flag_enabled("peq_halloween") then
			if not e.other:IsTaskActive(620010) then
				e.self:Say("Those crazed scarecrows are a menace! Take this pitchfork and prod them back into the corral. Click it on a crazed scarecrow - and mind the hired hands.")
				eq.assign_task(620010);
				if e.other:IsTaskActive(620010) then
					e.other:SummonItem(49060);
				end
			elseif e.other:CountItem(49060) < 1 and e.other:CountItem(1049060) < 1 and e.other:CountItem(2049060) < 1 then
				e.other:SummonItem(49060);
				e.self:Say("Here is another pitchfork. Don't hold back - those pumpkin-headed chatterboxes could use some serious prodding.")
			else
				e.self:Say("Prod the crazed scarecrows into the corral with Rongol's Pitchfork.")
			end
		else
			e.self:Say("The scarecrows sleep... return during the Nights of the Dead.")
		end
	end
end

function event_trade(e)
	local item_lib = require("items");

	if item_lib.check_turn_in(e.trade, {item1 = 12102}) then
		e.self:Say("Thank you, protector of Karana. This will be handy when the cold rushes into the valley. Allow me to offer you some provisions for your journey. And, might I add, the [Karana bandits] have begun to operate much closer to Qeynos.");
		e.other:QuestReward(e.self, {exp = 10, copper = 12});
		e.other:Faction(345,1,0); -- Faction: Karana Residents
		e.other:Faction(262,1,0); -- Faction: Guards of Qeynos
		e.other:Faction(341,1,0); -- Faction: Priests of Life
		e.other:Faction(280,1,0); -- Faction: Knights of Thunder
	end
	item_lib.return_items(e.self, e.other, e.trade)
end
