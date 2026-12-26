-- "An Epic Request" (OoW epic ornamentation). Logic lives in lua_modules/epic_request.lua; see docs/changes-epic-request.md
local ER = require("epic_request")
function event_say(e)
  if e.message:lower():find("hail") and ER.carolline_report(e) then return end
  ER.carolline_say(e)
end
