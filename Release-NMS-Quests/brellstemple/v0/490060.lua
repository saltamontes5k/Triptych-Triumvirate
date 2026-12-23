local amulet = require("rof2_underfoot_amulet_admission")
local passage = require("rof2_underfoot_audience_gate")
function event_say(e)
    if amulet.say(e,"audience") or amulet.say(e,"trials") or passage.font(e) then return end
    local c=e.other
    if c and c.valid then
        c:Message(15,"For the Trials, say "..eq.say_link("ready").." and then "..eq.say_link("time")..".")
        c:Message(15,"To seek an audience, ask for "..eq.say_link("the way").." and then "..eq.say_link("announce")..".")
        if passage.earned(c) then
            c:Message(15,"For the Convorteum expedition, say "..eq.say_link("open the passage")
                .." or "..eq.say_link("take the passage")..".")
        end
    end
end
