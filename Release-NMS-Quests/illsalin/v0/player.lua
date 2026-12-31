local doors = require("rof2_dodh_spell_arc_doors")

function event_click_door(e)
    return doors.illsalin(e)
end

-- EQS custom task 500302: retain the old player.pl enter-zone activity credit.
function event_enter_zone(e)
    if e.self:IsTaskActive(500302) and e.self:IsTaskActivityActive(500302, 0) then
        e.self:UpdateTaskActivity(500302, 0, 1)
        e.self:Message(15, "You descend into the Nargilor Pits of Illsalin.")
    end
end
