-- "An Epic Request" (OoW epic ornamentation). Logic lives in lua_modules/epic_request.lua; see docs/changes-epic-request.md
local ER = require("epic_request")
function event_say(e) ER.rogue_hoard_say(e) end
function event_timer(e) ER.rogue_timer(e) end
