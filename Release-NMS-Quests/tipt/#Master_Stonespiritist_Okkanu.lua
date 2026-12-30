local mountain_task = 31
local tipt_task = 33
local god_kt = require("god_kt")

function event_say(e)
  if e.message:findi("hail") then
    e.other:Message(MT.NPCQuestSay, "Okkanu tells you, 'You have walked the crags and crossed the bridge; the stonespiritists will trust you with our ancient magic.  Touch the monolith in Natimbi and it will carry you to Kod'Taz.'")
    e.other:UpdateTaskActivity(tipt_task, 1, 1)
    e.other:UpdateTaskActivity(mountain_task, 1, 1)
    -- Hailing Okkanu is the Tipt attunement step; do not require the personal
    -- Mountain Passes task, which shared-task members and summoned players can
    -- finish without ever receiving.
    god_kt.attune(e.other)
  end
end
