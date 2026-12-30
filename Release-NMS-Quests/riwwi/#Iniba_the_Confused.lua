-- zam comment needs confirmation: "You need Begging 151 and WARMLY faction with Yunjo Resistance to get key."

function event_say(e)
    if(e.message:findi("please")) then
        if (e.other:GetFaction(e.self) <= 3) then
            if (e.other:GetSkill(67) > 150) then --Begging skill
                e.other:Message(MT.NPCQuestSay, "Iniba the Confused says 'Here, take this. You have proven yourself most persuasive, and the Yunjo are grateful for allies such as you.'");
                e.other:SummonItem(52156); -- Item: Scored Silvery Key
            else
                e.other:Message(MT.NPCQuestSay, "Iniba the Confused says 'You will have to be far more persuasive than that. Work on your begging and return when you have honed the skill.'");
            end
        else
            e.other:Message(MT.NPCQuestSay, "Iniba the Confused shakes his head. 'I don't know you well enough to hand over what I carry. Prove yourself to the Yunjo first.'");
        end
    elseif(e.message:findi("hail")) then
        e.other:Message(MT.NPCQuestSay, "Iniba the Confused looks up at you with a muddled expression. 'You look like someone who might be able to persuade me out of what I carry... if you asked me nicely, please.'");
    end
end
