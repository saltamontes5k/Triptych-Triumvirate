local emblem=require("rof2_underfoot_emblem_admission")
function event_say(e)
    if emblem.say(e,"masked") then return end

end
