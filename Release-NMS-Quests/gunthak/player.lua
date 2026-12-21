function event_fish_success(e)
	if e.self:HasClassID(Class.PALADIN) and e.item:GetID() == 69914 then -- Paladin Only; Dark Fish's Scale
		local qglobals = eq.get_qglobals(e.self);
		if qglobals["paladin_epic"] == "3" then
			e.self:Message(MT.NPCQuestSay, "As you reel in the dark fish's scale, you notice a large fish in the water");
			eq.depop_all(224432);
			eq.spawn2(224432,0,0,-589.5,-134,-55.9,250); -- NPC: #A_Corrupted_Koalindl
		end
	end
end
